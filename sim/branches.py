#!/usr/bin/env python3
"""Block coverage - the honest version of the number coverage.py reports.

coverage.py counts a function as covered the moment it is entered, whatever
happened inside it. Panel_Update counts after one of its twelve screens has
rendered. This counts BASIC BLOCKS instead: every straight-line run of
instructions between one branch target and the next. A conditional whose two
arms were never both taken shows up here and cannot show up there.

The blocks come from Ghidra (ghidra_scripts/DgBlocks.java writes
/tmp/dg_blocks.txt using its BasicBlockModel), and are measured on the
ORIGINAL - the question is what fraction of the real machine the harness
exercises. The Keil runtime is excluded, exactly as in coverage.py: it is
library code that came with the compiler.

Both scenario sets are run and unioned: the thirteen in scenario.py, which
drive the UI in the dead world, and the eight in hwsim.py, which drive it with
the I2C slaves, NTC and RTC modelled. They reach different code.

Each breakpoint is cleared the first time it is hit, which is what keeps this
tractable - without it a block inside the key scan stops the simulator a
hundred times a second.
"""
import re, io, sys, bisect, collections
from coverage import Sim
from compare import ORIG
from scenario import SCENARIOS, SERVICE, NVRAM, HOLD_P3_4_LOW
import hwsim

RUNTIME = ('Keil_', '_RESET')


def load():
    blocks, conds = {}, []
    for ln in io.open('/tmp/dg_blocks.txt'):
        p = ln.split()
        if p[0] == 'BLOCK':
            a, size, fn = int(p[1], 16), int(p[2]), p[3]
            if any(fn.startswith(r) for r in RUNTIME):
                continue
            blocks[a] = (size, fn)
        elif p[0] == 'COND':
            conds.append((int(p[1], 16),
                          int(p[2].split('=')[1], 16),
                          int(p[3].split('=')[1], 16), p[4]))
    return blocks, conds


def attribute(blocks):
    """Ghidra leaves the switch-case bodies outside any function, because the
    jump through the dispatch table is indirect. Give each of them the
    nearest named function before it, so the report reads sensibly."""
    out, last = {}, '-'
    for a in sorted(blocks):
        size, fn = blocks[a]
        if fn == '-':
            fn = last + ' (case bodies)' if last != '-' else '(unattributed)'
        else:
            last = fn
        out[a] = (size, fn)
    return out


def arm(s, blocks):
    for i in range(0, len(blocks), 200):
        s.cmds(['break 0x%04x' % a for a in blocks[i:i + 200]])


def run_dead(script, passes, blocks, post_at=None, post=None, budget=6000):
    """a scenario.py scenario, driven the way coverage.py drives it"""
    s = Sim('orig.hex')
    s.cmds(['reset'] + ['set mem xram 0x%04x 0x%02x' % kv
                        for kv in sorted(NVRAM.items())])
    arm(s, blocks)
    sync = ORIG['ControlLoop']
    keep = {sync}
    s.cmd('break 0x%04x' % sync)
    if post_at:
        keep.add(ORIG[post_at]); s.cmd('break 0x%04x' % ORIG[post_at])
    seen, p, stops = set(), 0, 0
    while p < passes and stops < budget:
        out = s.cmd('run'); stops += 1
        m = re.search(r'Stop at 0x([0-9a-f]+)', out)
        if not m:
            break
        pc = int(m.group(1), 16)
        if pc not in keep:
            if pc not in seen:
                seen.add(pc); s.cmd('clear 0x%04x' % pc)
        if post_at and pc == ORIG[post_at]:
            s.cmd(post)
        if pc == sync:
            p += 1
            for act in script.get(p, []):
                s.cmd(act(True))
    s.close()
    return seen


def run_live(script, passes, temp, clock, blocks):
    """a hwsim.py scenario, with the peripherals modelled"""
    m = hwsim.Machine('orig.hex', hwsim.ORIG_FN, temp, clock)
    arm(m.s, blocks)
    seen, keep = set(), set(hwsim.ORIG_FN[n] for n in hwsim.NEED)
    def hook(pc):
        if pc not in keep and pc not in seen:
            seen.add(pc); m.s.cmd('clear 0x%04x' % pc)
    m.on_pc = hook
    m.run(passes, script)
    m.close()
    return seen


def run_jig(blocks, passes=96):
    """the factory relay test, entered the way the jig enters it (signals.py):
    P3.1 strapped to P3.0, and P1.0-2 stepping the ten cases"""
    import signals
    s = Sim('orig.hex')
    s.cmds(['reset'] + ['set mem xram 0x%04x 0x%02x' % kv
                        for kv in sorted(NVRAM.items())])
    arm(s, blocks)
    sync = ORIG['ControlLoop']
    s.cmd('break 0x%04x' % sync)
    seen, p, stops = set(), 0, 0
    while p < passes and stops < 6000:
        out = s.cmd('run'); stops += 1
        m = re.search(r'Stop at 0x([0-9a-f]+)', out)
        if not m:
            break
        pc = int(m.group(1), 16)
        if pc == sync:
            s.cmds(['set mem sfr 0xb0 0x%02x' % (0xFE if p % 2 == 0 else 0xFD),
                    'set mem sfr 0x90 0x%02x'
                    % (0x08 | signals.P1_STEPS[(p // signals.HOLD)
                                               % len(signals.P1_STEPS)])])
            p += 1
        elif pc not in seen:
            seen.add(pc); s.cmd('clear 0x%04x' % pc)
    s.close()
    return seen


# Scenarios that only the modelled peripherals can reach: the regulator needs
# a temperature that actually moves relative to the setpoint, and the
# scheduler needs a clock that crosses a programme boundary.
EXTRA = {
 'cold, heater runs':     ({}, 220, 200, (7, 30, 0)),
 'hot, heater backs off': ({}, 220, 600, (7, 30, 0)),
 'schedule ends 08:20':   ({}, 200, 450, (8, 19, 57)),
 'schedule starts 06:00': ({}, 200, 450, (5, 59, 57)),
 'manual steam, cold':    (hwsim.tap(40, hwsim.KEY['HAND']), 220, 200, (7, 30, 0)),
 'fragrance prime':       (hwsim.hold(40, hwsim.KEY['DUFT']), 200, 450, (7, 30, 0)),
 # the linearisation is four straight segments; these span them
 'idle, 5.0 C':           ({}, 150,  50, (7, 30, 0)),
 'idle, 70.0 C':          ({}, 150, 700, (7, 30, 0)),
}


def main():
    blocks, conds = load()
    blocks = attribute(blocks)
    addrs = sorted(blocks)
    total = set()

    print(__doc__.split('\n\n')[0])
    print('\n%d basic blocks, %d conditional branches, Keil runtime excluded\n'
          % (len(addrs), len(conds)))

    for name, (script, passes) in SCENARIOS.items():
        got = run_dead(script, passes, addrs)
        total |= got
        print('  %-38s %4d blocks' % (name, len(got)))
    for name, (script, passes) in SERVICE.items():
        got = run_dead(script, passes, addrs, 'Loop_WaitTickAndDivide',
                       HOLD_P3_4_LOW)
        total |= got
        print('  %-38s %4d blocks' % (name, len(got)))
    for name, (script, passes, temp, clock) in list(hwsim.SCENARIOS.items()) \
            + list(EXTRA.items()):
        got = run_live(script, passes, temp, clock, addrs)
        total |= got
        print('  %-38s %4d blocks  (modelled peripherals)' % (name, len(got)))
    got = run_jig(addrs)
    total |= got
    print('  %-38s %4d blocks  (factory jig)' % ('factory relay test, jig driven', len(got)))

    total &= set(addrs)
    print('\n  UNION: %d of %d blocks = %.0f%%'
          % (len(total), len(addrs), 100.0 * len(total) / len(addrs)))

    per = collections.defaultdict(lambda: [0, 0, 0])   # hit, all, bytes missed
    for a in addrs:
        size, fn = blocks[a]
        per[fn][1] += 1
        if a in total:
            per[fn][0] += 1
        else:
            per[fn][2] += size
    worst = sorted(per.items(), key=lambda kv: (kv[1][0] - kv[1][1], -kv[1][2]))
    print('\n  least covered (blocks hit / blocks, bytes never executed):')
    for fn, (h, n, b) in worst[:18]:
        if h == n:
            continue
        print('     %-40s %3d/%-3d  %4d bytes' % (fn, h, n, b))

    # A conditional is "one-sided" when its own block ran but one of its two
    # successors never did. That is a direction that was definitely never
    # taken. It says nothing about conditionals in code that never ran at all.
    starts = sorted(addrs)
    def block_of(a):
        i = bisect.bisect_right(starts, a) - 1
        return starts[i] if i >= 0 else None
    one = []
    for at, taken, fall, fn in conds:
        b = block_of(at)
        if b is None or b not in total:
            continue
        miss = []
        if taken in blocks and taken not in total:
            miss.append('taken')
        if fall in blocks and fall not in total:
            miss.append('fall-through')
        if miss:
            one.append((at, fn, '+'.join(miss)))
    print('\n  conditional branches that ran but only ever went one way: %d'
          % len(one))
    for at, fn, which in one[:20]:
        print('     CODE:%04X  %-34s %s never taken' % (at, fn, which))
    if len(one) > 20:
        print('     ... and %d more' % (len(one) - 20))
    return 0


if __name__ == '__main__':
    sys.exit(main())
