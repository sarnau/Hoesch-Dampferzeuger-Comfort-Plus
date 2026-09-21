#!/usr/bin/env python3
"""Which UiStateValue and ScreenNumValue states does the harness actually reach?

Block coverage says how much CODE ran; this says which STATES the two
dispatchers were ever asked to handle. They are not the same question: a
switch case can be entered from one predecessor and still leave most of its
body unexecuted, and a state can be reached without its case having any block
of its own.

So both variables are read where they are consumed - UiState at the entry to
Ui_Dispatch, ScreenNum at the entry to Panel_Update - over every scenario in
the repository. They sit at IRAM 0x58 and 0x5D, four bytes apart, so one dump
fetches both.
"""
import re, sys, collections
from coverage import Sim
from compare import ORIG
from scenario import SCENARIOS, SERVICE, NVRAM, HOLD_P3_4_LOW
import hwsim, branches

UI_STATE = {0x01: 'Normal', 0x02: 'ClockEdit', 0x03: 'SetpointEdit',
            0x04: 'ProgrammeEdit', 0x05: 'FragranceAmount', 0x06: 'DuftScreen',
            0x07: 'LoadingDefaults', 0xFF: 'ErrorDisplay'}
SCREEN = {0x00: 'Dashes', 0x01: 'Clock', 0x02: 'ClockBlink',
          0x03: 'Temperature', 0x04: 'TemperatureBlink', 0x05: 'Fault',
          0x06: 'Nibbles', 0x07: 'NibblesU', 0x08: 'Value',
          0x09: 'ProgFragranceOn', 0x0A: 'ProgFragranceOff', 0x0B: 'ValueBlink'}

UI_AT     = 0x11F0      # Ui_Dispatch
SCREEN_AT = 0x1658      # Panel_Update

ui   = collections.Counter()
scrn = collections.Counter()


def sample(s, pc):
    out = s.cmd('di 0x58 0x5d')
    m = re.search(r'^0x58 ((?:[0-9a-f]{2} ){6})', out, re.M)
    if not m:
        return
    b = [int(x, 16) for x in m.group(1).split()]
    if pc == UI_AT:
        ui[b[0]] += 1
    else:
        scrn[b[5]] += 1


def drive_dead(script, passes, post_at=None, post=None, budget=6000):
    s = Sim('orig.hex')
    s.cmds(['reset'] + ['set mem xram 0x%04x 0x%02x' % kv
                        for kv in sorted(NVRAM.items())])
    sync = ORIG['ControlLoop']
    s.cmds(['break 0x%04x' % a for a in (sync, UI_AT, SCREEN_AT)])
    if post_at:
        s.cmd('break 0x%04x' % ORIG[post_at])
    p, stops = 0, 0
    while p < passes and stops < budget:
        out = s.cmd('run'); stops += 1
        m = re.search(r'Stop at 0x([0-9a-f]+)', out)
        if not m:
            break
        pc = int(m.group(1), 16)
        if pc in (UI_AT, SCREEN_AT):
            sample(s, pc)
        elif post_at and pc == ORIG[post_at]:
            s.cmd(post)
        elif pc == sync:
            p += 1
            for act in script.get(p, []):
                s.cmd(act(True))
    s.close()


def drive_live(script, passes, temp, clock, **kw):
    m = hwsim.Machine('orig.hex', hwsim.ORIG_FN, temp, clock,
                      kw.get('nvram'), kw.get('p1_low', 0x03),
                      kw.get('eeprom'), kw.get('p3_low', 0x00))
    m.s.cmds(['break 0x%04x' % a for a in (UI_AT, SCREEN_AT)])
    def hook(pc):
        if pc in (UI_AT, SCREEN_AT):
            sample(m.s, pc)
    m.on_pc = hook
    try:
        m.run(passes, script, kw.get('pokes'), kw.get('p1_script'),
              kw.get('p3_script'), kw.get('wpokes'))
    except RuntimeError:
        pass                    # the deliberate watchdog spin
    m.close()


def main():
    print(__doc__.split('\n\n')[0])
    for name, (script, passes) in SCENARIOS.items():
        drive_dead(script, passes)
    for name, (script, passes) in SERVICE.items():
        drive_dead(script, passes, 'Loop_WaitTickAndDivide', HOLD_P3_4_LOW)
    for name, (script, passes, temp, clock) in hwsim.SCENARIOS.items():
        drive_live(script, passes, temp, clock)
    for name, passes, temp, clock, kw in branches.EXTRA:
        kw = dict(kw)
        drive_live(kw.pop('script', {}), passes, temp, clock, **kw)

    for title, table, seen in (('UiStateValue at Ui_Dispatch', UI_STATE, ui),
                               ('ScreenNumValue at Panel_Update', SCREEN, scrn)):
        miss = [v for v in table if v not in seen]
        print('\n%s  -  %d of %d reached'
              % (title, len(table) - len(miss), len(table)))
        for v in sorted(table):
            n = seen.get(v, 0)
            print('   0x%02X  %-18s %s' % (v, table[v],
                  '%8d' % n if n else '   NEVER'))
        stray = sorted(v for v in seen if v not in table)
        if stray:
            print('   values outside the enum: '
                  + ' '.join('0x%02X (%d)' % (v, seen[v]) for v in stray))
    return 0


if __name__ == '__main__':
    sys.exit(main())
