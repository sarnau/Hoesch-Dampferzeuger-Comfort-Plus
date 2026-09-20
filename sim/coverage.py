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
import re, subprocess, io, sys
from scenario import SCENARIOS, SERVICE, NVRAM, HOLD_P3_4_LOW
from compare import ORIG

MARK = '@@K@@'

class Sim:
    def __init__(self, hexfile):
        self.p = subprocess.Popen(['s51', '-t', '8052', hexfile],
                                  stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  text=True, bufsize=1)
        self.rd()                       # banner

    def rd(self):
        # uCsim echoes each command line back before printing its output, so
        # the marker has to be matched on a line that is ONLY the marker -
        # otherwise the echoed 'echo @@K@@' ends the read immediately.
        out = []
        self.p.stdin.write('echo %s\n' % MARK); self.p.stdin.flush()
        while True:
            ln = self.p.stdout.readline()
            if not ln:
                break
            if ln.strip() == MARK:
                break
            out.append(ln)
        return ''.join(out)

    def cmd(self, c):
        self.p.stdin.write(c + '\n'); self.p.stdin.flush()
        return self.rd()

    def close(self):
        try:
            self.p.stdin.write('quit\n'); self.p.stdin.flush(); self.p.wait(5)
        except Exception:
            self.p.kill()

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
