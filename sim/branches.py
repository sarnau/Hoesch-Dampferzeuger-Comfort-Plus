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
    # The sync points are kept armed, so they never enter `seen` by the
    # ordinary route - but they demonstrably execute, so record them here.
    # Without this ControlLoop's entry block is reported as never reached.
    # 0x0000 is the reset vector. It executes on every run, but uCsim will
    # not stop at a breakpoint on the PC it is already sitting at, so it can
    # never be observed - the same bookkeeping case as the sync points.
    seen, p, stops = set(keep) | {0x0000}, 0, 0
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


def run_live(script, passes, temp, clock, blocks, nvram=None, eeprom=None,
             pokes=None, p1_script=None, p1_low=0x03, p3_low=0x00,
             p3_script=None, wpokes=None):
    """a hwsim.py scenario, with the peripherals modelled"""
    m = hwsim.Machine('orig.hex', hwsim.ORIG_FN, temp, clock, nvram,
                      p1_low, eeprom, p3_low)
    arm(m.s, blocks)
    keep = set(hwsim.ORIG_FN[n] for n in hwsim.NEED)
    seen = set(keep) | {0x0000}         # see the note in run_dead
    def hook(pc):
        if pc not in keep and pc not in seen:
            seen.add(pc); m.s.cmd('clear 0x%04x' % pc)
    m.on_pc = hook
    try:
        m.run(passes, script, pokes, p1_script, p3_script, wpokes)
    except RuntimeError:
        # A scenario that corrupts the relay shadow is SUPPOSED to stop: the
        # firmware spins writing P4 = 0xFF and never refreshes the watchdog,
        # so on real silicon the part resets. Here it simply stops answering.
        # The blocks collected up to that point are the point of the run.
        pass
    m.close()
    return seen


JIG_WIDE = [7, 1, 2, 4, 6, 0, 5, 7, 3, 6, 2, 5, 1, 3, 4, 0]

# For each of the ten cases in turn: the pattern that passes its first two
# input tests and fails the THIRD, then the pattern that satisfies it. Those
# third-test rejections are the last reachable blocks in the relay test, and
# a pattern only reaches one if the sequence happens to be sitting on that
# case at the time - so the schedule is built per case rather than cycled.
#
#   gate 111 -> near miss 110      gate 101 -> near miss 100
#   gate 110 -> near miss 111      gate 011 -> near miss 010
JIG_GATES  = [7, 6, 5, 3, 6, 5, 3, 6, 5, 3]
JIG_MISSES = [6, 7, 4, 2, 7, 4, 2, 7, 4, 2]
JIG_NEARMISS = [p for i in range(10)
                for p in [JIG_MISSES[i]] * 3 + [JIG_GATES[i]] * 3]


def run_jig(blocks, passes=96, patterns=None, hold=None, pokes=None):
    """the factory relay test, entered the way the jig enters it (signals.py):
    P3.1 strapped to P3.0, and P1.0-2 stepping the ten cases"""
    import signals
    patterns = patterns or signals.P1_STEPS
    hold = hold or signals.HOLD
    pokes = pokes or {}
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
            c = ['set mem sfr 0xb0 0x%02x' % (0xFE if p % 2 == 0 else 0xFD),
                 'set mem sfr 0x90 0x%02x'
                 % (0x08 | patterns[(p // hold) % len(patterns)])]
            c += pokes.get(p, [])
            s.cmds(c)
            p += 1
        elif pc not in seen:
            seen.add(pc); s.cmd('clear 0x%04x' % pc)
    s.close()
    return seen


# Scenarios that only the modelled peripherals can reach, plus the ones that
# need a timer fast-forwarded. A poke here never fakes a decision - it only
# advances a counter the firmware would have reached on its own, given enough
# passes. Heat_CycleCount is the clearest case: the regulator recomputes every
# HEAT_PERIOD = 400 passes, which is ten seconds, and the uCsim session runs
# out of speed long before that.

K = hwsim.KEY
IR = hwsim.IRAM
XR = hwsim.XRAM

def iram16(name, v):
    a = IR[name]
    return 'set mem iram 0x%02x 0x%02x 0x%02x' % (a, (v >> 8) & 0xFF, v & 0xFF)

def xram16(addr, v):
    return 'set mem xram 0x%04x 0x%02x 0x%02x' % (addr, (v >> 8) & 0xFF, v & 0xFF)

def every(n, first, last, cmds):
    return {p: cmds for p in range(first, last, n)}

# a set of programmes that are all zero-length, which is the one case
# Auto_EvaluateSchedule treats as an error
NO_PROGRAMMES = dict(hwsim.NVRAM)
for base in (0x07A0, 0x07A5, 0x07AA, 0x07AF):
    for i, v in enumerate((0x01, 0x00, 0x01, 0x00, 0x00)):
        NO_PROGRAMMES[base + i] = v

# the clock inside programme 3 (0x0320 = 800 = 13:20 .. 0x0384 = 900 = 15:00)
# rather than programme 1, so the search loop runs more than one turn
LATER = dict(hwsim.NVRAM)

def nv(**kw):
    d = dict(hwsim.NVRAM)
    for k, v in kw.items():
        d[int(k[1:], 16)] = v
    return d

BROKEN_SETPOINT = dict(hwsim.NVRAM); BROKEN_SETPOINT[0x07F0] = 0xFF
BROKEN_AUTO     = dict(hwsim.NVRAM); BROKEN_AUTO[0x0791] = 0x01   # pair agrees
HYST_OFF        = {1: 20, 2: 0, 3: 0, 4: 0}
HASH_TOGGLES    = {1: 20, 2: 1, 3: 5, 4: 0}

EXTRA = [
 # name                     passes temp  clock          extra kwargs
 ('cold, heater runs',        220, 200, (7, 30, 0),  {}),
 ('hot, heater backs off',    220, 600, (7, 30, 0),  {}),
 ('schedule ends 08:20',      200, 450, (8, 19, 57), {}),
 ('schedule starts 06:00',    200, 450, (5, 59, 57), {}),
 ('manual steam, cold',       220, 200, (7, 30, 0),  dict(script=hwsim.tap(40, K['HAND']))),
 ('fragrance prime',          200, 450, (7, 30, 0),  dict(script=hwsim.hold(40, K['DUFT']))),
 ('idle, 5.0 C',              150,  50, (7, 30, 0),  {}),
 ('idle, 70.0 C',             150, 700, (7, 30, 0),  {}),

 # the regulator, with the ten-second period fast-forwarded so it recomputes
 # every twenty passes instead of every four hundred
 ('regulator, below setpoint', 220, 200, (7, 30, 0),
     dict(pokes=every(20, 60, 220, [iram16('Heat_CycleCount', 399)]))),
 ('regulator, above setpoint', 220, 600, (7, 30, 0),
     dict(pokes=every(20, 60, 220, [iram16('Heat_CycleCount', 399)]))),
 ('regulator, integral wound', 220, 200, (7, 30, 0),
     dict(pokes=every(20, 60, 220, [iram16('Heat_CycleCount', 399),
                                    iram16('Heat_Integral', 50)]))),
 ('regulator, overshoot stop', 220, 620, (7, 30, 0),
     dict(pokes=every(20, 60, 220, [iram16('Heat_CycleCount', 399),
                                    iram16('Heat_Integral', 0)]))),
 ('regulator, no hysteresis',  220, 200, (7, 30, 0),
     dict(eeprom=HYST_OFF,
          pokes=every(20, 60, 220, [iram16('Heat_CycleCount', 399)]))),
 ('safety chain opens',        220, 200, (7, 30, 0),
     dict(p1_script={120: 0x02})),          # P1.0 released mid-run

 # the scheduler's error path, and its search running past programme 1
 ('no programmes at all',      200, 450, (7, 30, 0),  dict(nvram=NO_PROGRAMMES)),
 ('schedule, programme 3',     200, 450, (13, 19, 57), {}),
 ('schedule, nothing running', 200, 450, (23, 30, 0),  {}),

 # service options that are off by default
 ("'#' toggles P4.2",          200, 450, (7, 30, 0),
     dict(eeprom=HASH_TOGGLES, script=hwsim.tap(60, K['RAUTE']))),

 # the external light switch on P1.2, which XORs into the light output
 ('external light switch',     200, 450, (7, 30, 0),
     dict(p1_script={60: 0x07, 100: 0x03, 140: 0x07})),

 # NVRAM that does not validate
 ('NVRAM: bad setpoint',       120, 450, (7, 30, 0),  dict(nvram=BROKEN_SETPOINT)),
 ('NVRAM: auto pair agrees',   120, 450, (7, 30, 0),  dict(nvram=BROKEN_AUTO)),

 # the factory-defaults loader runs for 120 passes from UiState 7, so it
 # needs a scenario long enough to see it through
 ('defaults loader, complete',  260, 450, (7, 30, 0),
     dict(pokes={20: ['set mem iram 0x58 0x07']})),

 # the fragrance amount editor, driven to its clamp
 ('fragrance amount, hold up',  300, 450, (7, 30, 0),
     dict(script=hwsim.seq({40: K['UP'], 260: 0}))),
 ('fragrance amount, hold down', 300, 450, (7, 30, 0),
     dict(script=hwsim.seq({40: K['DOWN'], 260: 0}))),

 # The fan run-on timers count to 7200 and 24000 passes - three and ten
 # minutes - so they are seeded just below each threshold and allowed to
 # cross it. 0x1BFF and 0x5DBC are chosen so the low byte wraps on the way,
 # which is a block of its own.
 ('fan run-on, steam limit',   240, 450, (7, 30, 0),
     dict(pokes=every(10, 60, 240, [iram16('AbluftRunOnA', 0x1BFF)]))),
 ('fan run-on, idle limit',    240, 450, (23, 30, 0),
     dict(script=hwsim.seq(hwsim.tap(40, K['ABLUFT']),
                           hwsim.tap(80, K['ABLUFT'])),
          pokes={120: [iram16('AbluftRunOnB', 0x5DBC)],
                 160: [iram16('AbluftRunOnB', 0x5DBC)]})),

 # manual mode: with automatic off, the Hand key toggles steam directly,
 # which is the other half of Auto_EvaluateSchedule
 ('hand key toggles steam',    240, 450, (7, 30, 0),
     dict(nvram=nv(x0790=0x00, x0791=0x01),
          script=hwsim.seq(hwsim.tap(60, K['HAND']),
                           hwsim.tap(140, K['HAND']),
                           hwsim.tap(200, K['HAND'])))),

 # the editors time out and return to the normal screen if left alone
 ('setpoint editor times out', 320, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['TEMPERATUR'], 110: 0},
                           hwsim.tap(130, K['UP'])))),
 ('clock editor times out',    320, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['UHRZEIT'], 110: 0},
                           hwsim.tap(130, K['UP'])))),

 # the heater's integral term, driven to both of its limits
 ('regulator, integral clamps', 260, 200, (7, 30, 0),
     dict(pokes=every(20, 40, 140, [iram16('Heat_CycleCount', 399),
                                    iram16('Heat_Integral', 0x00FF)])
              | every(20, 140, 260, [iram16('Heat_CycleCount', 399),
                                     iram16('Heat_Integral', 0x0000)]))),

 # --- the long tail -------------------------------------------------------
 #
 # These all need either a timeout the harness cannot sit through - fifteen
 # seconds is six hundred passes - or a counter seeded near its limit. The
 # pokes advance KeyHoldCount and the edit buffers; they never press a key or
 # take a branch on the firmware's behalf.

 # the editors' fifteen-second idle timeout, and the fragrance autosave at five
 ('setpoint editor times out',  260, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['TEMPERATUR'], 110: 0}),
          pokes=every(10, 150, 260, [iram16('KeyHoldCount', 601)]))),
 ('clock editor times out',     260, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['UHRZEIT'], 110: 0}),
          pokes=every(10, 150, 260, [iram16('KeyHoldCount', 601)]))),
 ('fragrance amount autosaves', 260, 450, (7, 30, 0),
     dict(script=hwsim.tap(40, K['UP']),
          pokes=every(10, 120, 260, [iram16('KeyHoldCount', 250)]))),

 # a DOWN tap inside the fragrance editor, which is the only caller of
 # Fragrance_Plus1
 ('fragrance amount, taps',     260, 450, (7, 30, 0),
     dict(script=hwsim.seq(hwsim.tap(40, K['UP']),
                           hwsim.tap(80, K['DOWN']),
                           hwsim.tap(110, K['DOWN']),
                           hwsim.tap(140, K['UP'])))),

 # the clock editor crossing midnight, from both directions
 ('clock editor wraps midnight', 300, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['UHRZEIT'], 110: 0},
                           hwsim.tap(160, K['DOWN']),
                           hwsim.tap(200, K['DOWN']),
                           hwsim.tap(240, K['UP'])),
          pokes={130: [xram16(0x0014, 1439)],
                 180: [xram16(0x0014, 1439)],
                 220: [xram16(0x0014, 1439)]})),

 # manual mode with the Duft key enabling dosing, and a fragrance amount
 # small enough that the dose period - amount x 40 passes - actually wraps
 ('manual dosing, short period', 300, 450, (7, 30, 0),
     dict(nvram=nv(x0790=0x00, x0791=0x01, x07C0=0x00, x07C1=0x02),
          script=hwsim.seq(hwsim.tap(60, K['HAND']),
                           hwsim.tap(120, K['DUFT']),
                           hwsim.tap(220, K['DUFT'])))),

 # '#' with both arrows held on the NORMAL screen - the same combination the
 # service menu uses for its reset, but here it only flashes the matrix
 ('reset combination, normal',  240, 450, (7, 30, 0),
     dict(script={40: K['RAUTE'] | K['UP'] | K['DOWN'], 200: 0})),

 # an hours register the RTC driver cannot turn into a valid time, which is
 # the minutes > 1440 branch
 ('RTC hours out of range',     160, 450, (7, 30, 0),
     dict(pokes=every(20, 40, 160, ['set mem xram 0x07fb 0x99']))),

 # --- 16-bit counters whose HIGH byte is only touched when the low one
 # wraps. Each carry is a block of its own, and none of these counters gets
 # anywhere near 256 in a scenario of a few hundred passes, so they are
 # seeded at xxFF and allowed to tick over.
 ('carry: AutoKeyHold',        200, 450, (7, 30, 0),
     dict(script={40: K['AUTOMATIK'], 190: 0},
          pokes=every(10, 60, 200, [iram16('AutoKeyHold', 0x00FF)]))),
 ('carry: AbluftRunOnB',       200, 450, (23, 30, 0),
     dict(pokes=every(10, 40, 200, [iram16('AbluftRunOnB', 0x5CFF)]))),
 ('carry: PumpDoseCount',      240, 450, (7, 30, 0),
     dict(nvram=nv(x07C0=0x00, x07C1=0x02),
          pokes=every(10, 60, 240, [iram16('PumpDoseCount', 0x00FF)]))),

 # the five-second alternator's own reset, at Div_5s > 10 - eleven seconds,
 # 440 passes, so it is seeded instead
 ('five-second alternator',    200, 450, (7, 30, 0),
     dict(pokes=every(20, 40, 200, ['set mem iram 0x29 0x0a']))),

 # the integral term decremented when it is already zero
 ('regulator, integral floor', 220, 620, (7, 30, 0),
     dict(pokes=every(20, 40, 220, [iram16('Heat_CycleCount', 399),
                                    iram16('Heat_Integral', 0)]))),

 # an hours register that cannot be a time at all: 0x39 reads as 39 hours,
 # which is the minutes > 1440 branch
 ('RTC hours impossible',      160, 450, (7, 30, 0),
     dict(pokes=every(20, 40, 160, ['set mem xram 0x07fb 0x39']))),

 # a service output left armed for the full 120-pass timeout
 ('service output times out',  340, 450, (7, 30, 0),
     dict(p3_low=0x10,
          script=hwsim.seq(*([hwsim.tap(20 + 20 * i, K['RAUTE'])
                              for i in range(5)]
                             + [hwsim.tap(120, K['DOWN']),
                                hwsim.tap(150, K['UP'])])))),

 # a service parameter driven past its maximum - the pump dose stops at 30
 ('service parameter clamps',  340, 450, (7, 30, 0),
     dict(p3_low=0x10,
          script=hwsim.seq(hwsim.tap(20, K['RAUTE']),
                           {60: K['UP'], 300: 0}))),

 # --- the last cluster. These are all carries and clamps, and which key
 # sequence happens to land on one is hard to predict, so the edit buffer is
 # seeded AT the boundary on every few passes while the editor is open and
 # the key is held. The firmware still does the arithmetic and still takes
 # the branch; only the starting value is chosen.

 # Clock_EditBuf++ with the low byte at 0xFF, in both inlined copies of
 # Clock_AddMinute - the tap path and the fast-repeat path
 ('clock minute carry',        300, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['UHRZEIT'], 110: 0},
                           {130: K['DOWN'], 280: 0}),
          pokes=every(6, 130, 300, [xram16(0x0014, 255)]))),
 ('clock minute carry, taps',  300, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['UHRZEIT'], 110: 0},
                           *[hwsim.tap(140 + 20 * i, K['DOWN'])
                             for i in range(7)]),
          pokes=every(20, 135, 300, [xram16(0x0014, 255)]))),

 # Fragrance_EditBuf++ with the low byte at 0xFF
 ('fragrance buffer carry',    260, 450, (7, 30, 0),
     dict(script=hwsim.seq(hwsim.tap(40, K['UP']),
                           *[hwsim.tap(80 + 20 * i, K['DOWN'])
                             for i in range(7)]),
          pokes=every(20, 75, 260, [xram16(0x001A, 255)]))),

 # PumpDoseCount++ with the low byte at 0xFF, while dosing is actually on
 ('dose count carry',          300, 450, (7, 30, 0),
     dict(nvram=nv(x0790=0x00, x0791=0x01, x07C0=0x00, x07C1=0x02),
          script=hwsim.seq(hwsim.tap(60, K['HAND']),
                           hwsim.tap(120, K['DUFT'])),
          pokes=every(6, 160, 300, [iram16('PumpDoseCount', 0x00FF)]))),

 # the setpoint editor driven hard against both of its limits
 ('setpoint clamp, high',      300, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['TEMPERATUR'], 110: 0},
                           {130: K['UP'], 280: 0}),
          pokes=every(6, 130, 300, [xram16(0x0012, 0x02FF)]))),
 ('setpoint clamp, low',       300, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['TEMPERATUR'], 110: 0},
                           {130: K['DOWN'], 280: 0}),
          pokes=every(6, 130, 300, [xram16(0x0012, 0x0000)]))),

 # the programme editor's OFF time pushed below the ON time, which is the
 # floor it clamps to, and a walk through all four programmes so the editor
 # runs off the end
 ('programme off below floor', 340, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           hwsim.tap(130, K['RAUTE']),
                           {150: K['DOWN'], 320: 0}),
          pokes=every(6, 150, 340, [xram16(0x0018, 600)]))),
 ('programme editor, all four', 360, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           *[hwsim.tap(130 + 18 * i, K['RAUTE'])
                             for i in range(13)]))),

 # NVRAM whose individual checks fail one at a time
 ('NVRAM: setpoint too high',  120, 450, (7, 30, 0),
     dict(nvram=nv(x07F0=0x7F, x07F1=0xFF))),
 ('NVRAM: programme reversed', 120, 450, (7, 30, 0),
     dict(nvram=nv(x07A0=0x05, x07A1=0xDC, x07A2=0x00, x07A3=0x0A))),
 ('NVRAM: fragrance absurd',   120, 450, (7, 30, 0),
     dict(nvram=nv(x07C0=0x7F, x07C1=0xFF))),

 # --- the last thirteen, each located with probe.py rather than guessed.
 # Several earlier attempts failed for reasons worth recording: a poke that
 # forces a value every pass PREVENTS the arithmetic that was supposed to
 # overflow; PumpDoseCount only counts while it is below FragrancePeriod, so
 # shrinking the period stops it; and a clamp that fires on DECREMENT is not
 # reached by pressing UP.

 ('prog fragrance toggled twice', 340, 450, (7, 30, 0),
     dict(nvram=nv(x07A4=0x00),
          script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           hwsim.tap(130, K['RAUTE']), hwsim.tap(160, K['RAUTE']),
                           hwsim.tap(190, K['DUFT']), hwsim.tap(220, K['DUFT']),
                           hwsim.tap(250, K['DUFT'])))),
 # the integral must be 1, not 0: the decrement happens BEFORE the test, so
 # seeding 0 leaves 0xFFFF behind and the clamp is skipped
 ('regulator, integral to zero', 220, 620, (7, 30, 0),
     dict(pokes=every(20, 40, 220, [iram16('Heat_CycleCount', 399),
                                    iram16('Heat_Integral', 1)]))),
 ('clock minute crosses an hour', 300, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['UHRZEIT'], 110: 0},
                           {130: K['DOWN'], 280: 0}),
          pokes=every(30, 135, 300, [xram16(0x0014, 479)]))),
 ('dose count carry, full period', 300, 450, (7, 30, 0),
     dict(pokes=every(5, 120, 300, [iram16('PumpDoseCount', 0x00FF)]))),
 ('prog on time crosses an hour', 320, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           *[hwsim.tap(140 + 20 * i, K['DOWN']) for i in range(8)]),
          pokes=every(20, 135, 320, [xram16(0x07A0, 419)]))),
 ('prog off time crosses an hour', 340, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           hwsim.tap(130, K['RAUTE']),
                           *[hwsim.tap(160 + 20 * i, K['DOWN']) for i in range(8)]),
          pokes=every(20, 155, 340, [xram16(0x07A2, 539)]))),
 ('fragrance buffer carry',      300, 450, (7, 30, 0),
     dict(script=hwsim.seq(hwsim.tap(40, K['UP']),
                           *[hwsim.tap(80 + 16 * i, K['DOWN']) for i in range(12)]),
          pokes=every(4, 70, 300, [xram16(0x001A, 255)]))),
 ('service parameter decrement', 300, 450, (7, 30, 0),
     dict(p3_low=0x10,
          script=hwsim.seq(hwsim.tap(20, K['RAUTE']),
                           *[hwsim.tap(60 + 20 * i, K['DOWN']) for i in range(10)]))),
 ('NVRAM: programmes descending', 140, 450, (7, 30, 0),
     dict(nvram=nv(x07A0=0x02, x07A1=0x58, x07A2=0x02, x07A3=0xBC, x07A4=0x00,
                   x07A5=0x00, x07A6=0x64, x07A7=0x00, x07A8=0xC8, x07A9=0x00,
                   x07AA=0x00, x07AB=0x32, x07AC=0x00, x07AD=0x3C, x07AE=0x00,
                   x07AF=0x00, x07B0=0x0A, x07B1=0x00, x07B2=0x14, x07B3=0x00))),
 # Prog_ClampToFloor, the on-time editor's clamp at 0E70. It runs on every
 # pass at the end of Prog_EditOnTime, so no key is needed once the editor is
 # on the ON-time step - only a value out of range. One scenario per side of
 # its `v > MINUTES_IN_DAY || v < Prog_TimeFloor`, so both tests are taken
 # and not merely the body they share.
 ('prog on time past midnight', 200, 450, (7, 30, 0),
     dict(script={20: K['AUTOMATIK'], 110: 0},
          pokes=every(10, 125, 200, [xram16(0x07A0, 2000)]))),
 ('prog on time below its floor', 200, 450, (7, 30, 0),
     dict(script={20: K['AUTOMATIK'], 110: 0},
          pokes=every(10, 125, 200, [xram16(0x0018, 600)]))),
 ('NVRAM: last prog past midnight', 140, 450, (7, 30, 0),
     dict(nvram=nv(x07AF=0x07, x07B0=0x00, x07B1=0x07, x07B2=0xD0, x07B3=0x00))),

 # the two linearisation segments the earlier temperatures skipped: the
 # segment is chosen by the RAW code, so these are picked by ADC band
 ('idle, 36.0 C',             150, 360, (7, 30, 0),  {}),
 ('idle, 24.0 C',             150, 240, (7, 30, 0),  {}),
 ('idle, 7.5 C',              150,  75, (7, 30, 0),  {}),

 # the editors, driven by HOLDING a key so the fast repeat runs them to
 # their clamps and wraps - which is the only way to reach the arithmetic
 ('setpoint editor, hold up',   300, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['TEMPERATUR'], 110: 0},
                           {130: K['UP'], 280: 0}))),
 ('setpoint editor, hold down', 300, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['TEMPERATUR'], 110: 0},
                           {130: K['DOWN'], 280: 0}))),
 ('clock editor, hold minutes', 320, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['UHRZEIT'], 110: 0},
                           {130: K['DOWN'], 300: 0}))),
 ('clock editor, hold hours',   320, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['UHRZEIT'], 110: 0},
                           {130: K['UP'], 300: 0}))),
 ('programme editor, on time',  320, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           {130: K['UP'], 300: 0}))),
 ('programme editor, off time', 340, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           hwsim.tap(130, K['RAUTE']),
                           {150: K['DOWN'], 320: 0}))),
 ('programme editor, walk',     340, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           hwsim.tap(130, K['RAUTE']),
                           hwsim.tap(150, K['RAUTE']),
                           hwsim.tap(170, K['DUFT']),
                           hwsim.tap(190, K['RAUTE']),
                           hwsim.tap(210, K['RAUTE']),
                           hwsim.tap(230, K['RAUTE']),
                           hwsim.tap(250, K['RAUTE']),
                           hwsim.tap(270, K['RAUTE']),
                           hwsim.tap(290, K['RAUTE']),
                           hwsim.tap(310, K['RAUTE'])))),

 # service mode: the P3.4 jumper, walked with '#' and edited with the arrows
 ('service menu, walked',       340, 450, (7, 30, 0),
     dict(p3_low=0x10,
          script=hwsim.seq(*[hwsim.tap(20 + 20 * i, K['RAUTE'])
                             for i in range(12)]))),
 ('service menu, edited',       320, 450, (7, 30, 0),
     dict(p3_low=0x10,
          script=hwsim.seq(hwsim.tap(20, K['RAUTE']),
                           {40: K['UP'], 140: 0},
                           hwsim.tap(160, K['RAUTE']),
                           {180: K['DOWN'], 280: 0},
                           hwsim.tap(300, K['RAUTE'])))),

 # the fan run-on timer, fast-forwarded
 ('fan run-on expires',         240, 450, (7, 30, 0),
     dict(script=hwsim.seq(hwsim.tap(40, K['ABLUFT']),
                           hwsim.tap(120, K['ABLUFT'])),
          pokes=every(10, 140, 240, [iram16('AbluftRunOnA', 0xFFF0),
                                     iram16('AbluftRunOnB', 0xFFF0)]))),

 # the IEC 60730 plausibility check failing: a relay shadow that does not
 # match its inverse. The firmware then spins writing P4 = 0xFF and never
 # refreshes the watchdog, which on real silicon resets it.
 # The shadow has to be corrupted at the watchdog itself: Outputs_UpdateP4
 # rewrites both copies from the request bits earlier in the same pass.
 ('relay shadow corrupted',     200, 450, (7, 30, 0),
     dict(wpokes={150: ['set mem xram 0x0000 0x5a']})),
 ('relay pair corrupted',       200, 450, (7, 30, 0),
     dict(wpokes={150: ['set mem iram 0x20 0x00', 'set mem iram 0x21 0x00',
                        'set mem iram 0x22 0x00', 'set mem iram 0x23 0x00',
                        'set mem iram 0x24 0x00', 'set mem iram 0x25 0x00']})),

 # Automatik tapped with automatic mode on, and again with it off
 ('automatik tapped, auto on',  200, 450, (7, 30, 0),
     dict(script=hwsim.seq(hwsim.tap(60, K['AUTOMATIK']),
                           hwsim.tap(120, K['AUTOMATIK']),
                           hwsim.tap(170, K['AUTOMATIK'])))),
 ('automatik tapped, auto off', 200, 450, (7, 30, 0),
     dict(nvram=nv(x0790=0x00, x0791=0x01),
          script=hwsim.seq(hwsim.tap(60, K['AUTOMATIK']),
                           hwsim.tap(120, K['AUTOMATIK'])))),

 # service mode with the output flags set, which is what Out_DirectFromFlags
 # exists for
 # The service menu's output tests. Five '#' walk 0 -> 1 -> 2 -> 3 -> 4 -> 9,
 # an arrow drops from the summary into the output section at 0x5B, and then
 # each item needs an arrow to arm its output and a '#' to move on. Arming
 # every one of the six is what puts Out_DirectFromFlags through both arms of
 # each of its six ternaries.
 ('service menu, output tests', 340, 450, (7, 30, 0),
     dict(p3_low=0x10,
          script=hwsim.seq(*([hwsim.tap(20 + 20 * i, K['RAUTE'])
                              for i in range(5)]
                             + [hwsim.tap(120, K['DOWN'])]
                             + [hwsim.tap(140 + 30 * i, K['UP'])
                                for i in range(6)]
                             + [hwsim.tap(155 + 30 * i, K['RAUTE'])
                                for i in range(6)])))),

 # '#' with both arrows, held two seconds at the version item, is the
 # service-parameter reset
 ('service parameters reset', 260, 450, (7, 30, 0),
     dict(p3_low=0x10,
          script={40: K['RAUTE'] | K['UP'] | K['DOWN'], 220: 0})),

 # the temperature trim, item 4, moved in both directions
 ('service menu, trim edited', 340, 450, (7, 30, 0),
     dict(p3_low=0x10,
          script=hwsim.seq(*([hwsim.tap(20 + 20 * i, K['RAUTE'])
                              for i in range(4)]
                             + [{120: K['UP'], 200: 0},
                                {220: K['DOWN'], 300: 0},
                                hwsim.tap(320, K['RAUTE'])])))),

 # a programme whose fragrance byte is 0 rather than 1, and one that is
 # neither, which is the case the scheduler's two ifs both decline
 ('schedule, fragrance off',   200, 450, (7, 30, 0),
     dict(nvram=nv(x07A4=0x00))),
 ('schedule, fragrance junk',  200, 450, (7, 30, 0),
     dict(nvram=nv(x07A4=0x07))),
 ('programme editor, on down',  320, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           {130: K['DOWN'], 300: 0}))),
 ('programme editor, off up',   340, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['AUTOMATIK'], 110: 0},
                           hwsim.tap(130, K['RAUTE']),
                           {150: K['UP'], 320: 0}))),
 ('clock editor, minutes wrap', 420, 450, (7, 30, 0),
     dict(script=hwsim.seq({20: K['UHRZEIT'], 110: 0},
                           {130: K['DOWN'], 400: 0}))),

 ('service mode, flags driven', 260, 450, (7, 30, 0),
     dict(p3_low=0x10,
          pokes=every(20, 40, 260, ['set mem iram 0x20 0xff',
                                    'set mem iram 0x21 0xff',
                                    'set mem iram 0x22 0xff',
                                    'set mem iram 0x23 0xff']))),
]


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
    for name, (script, passes, temp, clock) in hwsim.SCENARIOS.items():
        got = run_live(script, passes, temp, clock, addrs)
        total |= got
        print('  %-38s %4d blocks  (modelled peripherals)' % (name, len(got)))
    for name, passes, temp, clock, kw in EXTRA:
        kw = dict(kw)
        got = run_live(kw.pop('script', {}), passes, temp, clock, addrs, **kw)
        total |= got
        print('  %-38s %4d blocks  (modelled peripherals)' % (name, len(got)))
    for label, kw in (('factory relay test, jig driven', {}),
                      ('factory jig, every input pattern',
                       dict(passes=200, patterns=JIG_WIDE, hold=4)),
                      ('factory jig, one pass per pattern',
                       dict(passes=260, patterns=JIG_WIDE, hold=1)),
                      ('factory jig, near misses per case',
                       dict(passes=140, patterns=JIG_NEARMISS, hold=1)),
                      ('factory jig, step out of range',
                       dict(passes=120,
                            pokes={60: ['set mem xram 0x0027 0x01 0x00'],
                                   80: ['set mem xram 0x0027 0x00 0x0b']}))):
        got = run_jig(addrs, **kw)
        total |= got
        print('  %-38s %4d blocks  (factory jig)' % (label, len(got)))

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
    with io.open('/tmp/dg_missed.txt', 'w') as f:
        for a in addrs:
            if a not in total:
                f.write('%04x %d %s\n' % (a, blocks[a][0], blocks[a][1]))
    print('\n  (missed blocks listed in /tmp/dg_missed.txt)')

    print('\n  conditional branches that ran but only ever went one way: %d'
          % len(one))
    for at, fn, which in one[:20]:
        print('     CODE:%04X  %-34s %s never taken' % (at, fn, which))
    if len(one) > 20:
        print('     ... and %d more' % (len(one) - 20))
    return 0


if __name__ == '__main__':
    sys.exit(main())
