#!/usr/bin/env python3
"""Measure how much of the ORIGINAL firmware the comparison actually executes.

Coverage is measured on the original, not the reconstruction: the question is
what fraction of the real machine's code the scenarios exercise.

uCsim records no hit counts, and a breakpoint stops the run, so the simulator
is driven interactively - a breakpoint on every function entry plus one on the
scenario's synchronisation point. Each stop is read back, recorded, and
resumed; stops at the sync point advance the pass counter and trigger any key
injection scheduled for that pass. That keeps the scenario timing exact while
still seeing every function entry.

Granularity is per function. That is an optimistic measure: a function counts
as covered if it is entered even once, whatever branches inside it ran.
"""
import re, subprocess, io, sys, threading, queue
from scenario import SCENARIOS, SERVICE, NVRAM, HOLD_P3_4_LOW
from compare import ORIG

MARK = '@@K@@'

class Sim:
    def __init__(self, hexfile):
        # BINARY pipes, decoded with errors='replace'. uCsim prints an ASCII
        # column beside every memory dump and passes bytes >= 0x80 through
        # raw, which is not valid UTF-8. In text mode the reader dies on the
        # first such byte; its stdout pipe then fills, uCsim blocks writing,
        # stops reading its stdin, our writes block too, and both processes
        # sit at 0 % CPU for ever. It looks exactly like a firmware hang.
        self.p = subprocess.Popen(['s51', '-t', '8052', hexfile],
                                  stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  bufsize=0)
        self.q = queue.Queue()
        self.t = threading.Thread(target=self._reader, daemon=True)
        self.t.start()
        self.rd()                       # banner

    def _reader(self):
        try:
            for ln in self.p.stdout:
                self.q.put(ln.decode('utf-8', 'replace'))
        except Exception as e:                  # never die silently
            self.q.put('reader thread failed: %r\n' % e)
        self.q.put(None)

    def rd(self, timeout=60):
        # uCsim echoes each command line back before printing its output, so
        # the marker has to be matched on a line that is ONLY the marker -
        # otherwise the echoed 'echo @@K@@' ends the read immediately.
        #
        # The wait is bounded, and the lines arrive through a reader thread so
        # that the bound is real: a simulator spinning in firmware with no
        # breakpoint ahead of it, or a marker that has got out of step, would
        # otherwise block here for ever, which looks exactly like slow
        # progress and wastes a great deal of time.
        out = []
        self.p.stdin.write(('echo %s\n' % MARK).encode()); self.p.stdin.flush()
        while True:
            try:
                ln = self.q.get(timeout=timeout)
            except queue.Empty:
                raise RuntimeError('uCsim did not answer within %gs after %r'
                                   % (timeout, self.last))
            if ln is None:
                break
            if ln.strip() == MARK:
                break
            out.append(ln)
        return ''.join(out)

    last = '(none)'

    def cmd(self, c, timeout=60):
        self.last = c
        self.p.stdin.write((c + '\n').encode()); self.p.stdin.flush()
        return self.rd(timeout)

    def cmds(self, lines, timeout=60):
        """Several commands, one round trip.

        There is a wall at roughly 1.5 s of wall-clock time per s51 session,
        after which the cost of a command jumps from about 2.8 ms to about
        111 ms and never recovers. It is the AGE OF THE PROCESS, not the work
        it has done: an s51 left idle for six seconds before its first `run`
        is already at 111 ms, and `reset` does not clear it. It is not CPU
        contention - measured on an otherwise quiet machine - and neither
        `taskpolicy` nor `caffeinate` changes it. The defences are to need
        fewer round trips, so anything that can go together goes together,
        and to keep each scenario inside the first 1.5 s of a fresh
        process."""
        self.last = lines[0] if lines else '(empty)'
        self.p.stdin.write(('\n'.join(lines) + '\n').encode()); self.p.stdin.flush()
        return self.rd(timeout)

    def close(self):
        # kill rather than leak: an s51 left in `run` spins on a core for ever
        # and quietly slows every later measurement down
        try:
            self.p.stdin.write(b'quit\n'); self.p.stdin.flush(); self.p.wait(5)
        except Exception:
            pass
        if self.p.poll() is None:
            self.p.kill()
            try:
                self.p.wait(5)
            except Exception:
                pass

def ghidra_functions():
    """every ROM function except the Keil runtime, which is library code"""
    runtime = {'Keil_LoadViaGenericPtr', 'Keil_AddToViaGenericPtr', 'Keil_Mul16',
               'Keil_UDiv16', 'Keil_SDiv16', 'Keil_Add8To16AtDptr',
               'Keil_Store32Xdata', 'Keil_SwitchDispatch', 'Keil_SwitchDispatch16',
               '_RESET'}
    fn = {}
    for ln in io.open('/tmp/dg_symbols.txt'):
        sp, a, nm = ln.split(None, 2); nm = nm.strip()
        if sp == 'FUNC' and nm not in runtime:
            fn[int(a, 16)] = nm
    return fn

def cover(script, passes, sync, every=None, budget=4000,
          post_at=None, post=None):
    fn = ghidra_functions()
    s = Sim('orig.hex')
    s.cmd('reset')
    for a, v in sorted(NVRAM.items()):
        s.cmd('set mem xram 0x%04x 0x%02x' % (a, v))
    for a in fn:
        s.cmd('break 0x%04x' % a)
    keep = {ORIG[sync]}
    if ORIG[sync] not in fn:
        s.cmd('break 0x%04x' % ORIG[sync])
    if post_at:
        keep.add(ORIG[post_at])
        if ORIG[post_at] not in fn:
            s.cmd('break 0x%04x' % ORIG[post_at])
    seen, p, stops = set(), 0, 0
    while p < passes and stops < budget:
        out = s.cmd('run')
        m = re.search(r'Stop at 0x([0-9a-f]+)', out)
        if not m:
            break
        pc = int(m.group(1), 16)
        stops += 1
        if pc in fn:
            if pc not in seen:
                seen.add(pc)
                # drop the breakpoint once seen: after the first few passes
                # only the sync point still stops, which keeps this tractable
                if pc not in keep:      # the sync points must keep firing
                    s.cmd('clear 0x%04x' % pc)
        if post_at and pc == ORIG[post_at]:
            s.cmd(post)
        if pc == ORIG[sync]:
            p += 1
            if every:
                s.cmd(every)
            for act in script.get(p, []):
                s.cmd(act(True))
    s.close()
    return seen, fn, p, stops

if __name__ == '__main__':
    fn = ghidra_functions()
    total = set()
    runs = [(n, sc, ps, 'ControlLoop', None, None, None)
            for n, (sc, ps) in SCENARIOS.items()]
    runs += [(n, sc, ps, 'ControlLoop', None, 'Loop_WaitTickAndDivide',
              HOLD_P3_4_LOW) for n, (sc, ps) in SERVICE.items()]
    for name, script, passes, sync, every, post_at, post in runs:
        seen, fns, done, stops = cover(script, passes, sync, every,
                                       post_at=post_at, post=post)
        total |= seen
        print('  %-38s %3d/%d functions  (%d passes, %d stops)'
              % (name, len(seen), len(fns), done, stops))
    print('\n  UNION over all scenarios: %d of %d functions = %.0f%%'
          % (len(total), len(fn), 100.0 * len(total) / len(fn)))
    miss = sorted(fn[a] for a in fn if a not in total)
    print('\n  never executed (%d):' % len(miss))
    for m in miss:
        print('     ' + m)
