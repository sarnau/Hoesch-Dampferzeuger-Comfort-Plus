#!/usr/bin/env python3
"""Run a scripted scenario on both images and compare the outcome.

Two things this has to work around, both consequences of uCsim having no I2C
slaves:

  * the key scan always fails its acknowledge, so Keys is never updated by
    Panel_ReadKeys_PCF8574 - which means a value written into Keys persists,
    and can be used to drive the UI at the level it actually consumes;
  * KeyHoldCount is only incremented on a successful scan, so it has to be
    injected too when a scenario needs a long press.

Injecting the same values into both images at the same main-loop pass is a
fair comparison: both read Keys and KeyHoldCount from the same addresses.
"""
import re, subprocess, sys, io
from compare import symbols, ORIG, S51

KEY = dict(TEMPERATUR=0x0001, UHRZEIT=0x0002, UP=0x0004, DOWN=0x0008,
           LICHT=0x0010, DUFT=0x0020, ABLUFT=0x0040, RAUTE=0x0080,
           AUTOMATIK=0x0100, HAND=0x0200, EDGE=0x8000, NONE=0x0000)

# A plausible machine: automatic mode on, 48.0 C, dose 50, four non-overlapping
# programmes, and the clock at 07:30.
NVRAM = {
    0x0790: 0x01, 0x0791: 0x00,                     # auto mode on (complementary)
    0x07F0: 0x01, 0x07F1: 0xE0,                     # setpoint 480 = 48.0 C
    0x07C0: 0x00, 0x07C1: 0x32,                     # fragrance dose 50
    0x07A0: 0x01, 0x07A1: 0x68, 0x07A2: 0x01, 0x07A3: 0xF4, 0x07A4: 0x01,
    0x07A5: 0x02, 0x07A6: 0x58, 0x07A7: 0x02, 0x07A8: 0xBC, 0x07A9: 0x00,
    0x07AA: 0x03, 0x07AB: 0x20, 0x07AC: 0x03, 0x07AD: 0x84, 0x07AE: 0x01,
    0x07AF: 0x03, 0x07B0: 0xE8, 0x07B1: 0x04, 0x07B2: 0x4C, 0x07B3: 0x00,
    0x07F8: 0x00, 0x07F9: 0x00, 0x07FA: 0x30, 0x07FB: 0x07,   # ctrl,sec,min,hr BCD
}

def run(hexfile, watchdog, script, passes, dumps, big_endian=True, every=None):
    cmds = ['reset']
    cmds += ['set mem xram 0x%04x 0x%02x' % kv for kv in sorted(NVRAM.items())]
    cmds.append('break 0x%04x' % watchdog)
    for p in range(1, passes + 1):
        cmds.append('run')
        if every:
            cmds.append(every)
        for act in script.get(p, []):
            cmds.append(act(big_endian))
    # the 'set mem' echoes look exactly like dump output, so mark the sections
    marked = []
    for tag, d in zip(('IRAM', 'XDATA', 'SFR'), dumps):
        marked += ['echo @@%s@@' % tag, d]
    cmds += marked + ['quit']
    out = subprocess.run([S51, '-t', '8052', hexfile], input='\n'.join(cmds) + '\n',
                         capture_output=True, text=True, timeout=180).stdout
    sect, cur = {}, None
    for ln in out.splitlines():
        t = re.match(r'@@(\w+)@@\s*$', ln.strip())
        if t:
            cur = t.group(1); sect[cur] = {}; continue
        if cur is None:
            continue
        m = re.match(r'^0x([0-9a-f]{2,4})\s+((?:[0-9a-f]{2} )+)', ln)
        if not m:
            continue
        base = int(m.group(1), 16)
        for i, b in enumerate(m.group(2).split()):
            sect[cur][base + i] = int(b, 16)
    return [sect.get('IRAM', {}), sect.get('XDATA', {}), sect.get('SFR', {})]

def press(keys, hold=None):
    """Commands to make the firmware see a key state.

    Keys and KeyHoldCount are plain 16-bit working variables, so each build
    reads them in ITS OWN byte order - big-endian for the Keil original,
    little-endian for the SDCC reconstruction. Injecting the same bytes into
    both would feed them different values: 0x0001 written high-byte-first is
    the Temperatur key to one and the Automatik key to the other. So the
    injection is written in the target's order.
    """
    def build(big_endian):
        def w16(addr, v):
            hi, lo = (v >> 8) & 0xFF, v & 0xFF
            a, b = (hi, lo) if big_endian else (lo, hi)
            return 'set mem iram 0x%02x 0x%02x 0x%02x' % (addr, a, b)
        cmds = [w16(0x39, keys)]
        if hold is not None:
            cmds.append(w16(0x5b, hold))
        return '\n'.join(cmds)
    return [build]

HOLD_P3_4_LOW = 'set mem sfr 0xb0 0xef'      # P3.4 low, the Service jumper

SCENARIOS = {
  'boot with valid NVRAM': ({}, 60),

  'raise the setpoint and save': ({
      10: press(KEY['TEMPERATUR'], hold=80),        # 2 s hold -> setpoint editor
      12: press(KEY['NONE'], hold=0),
      14: press(KEY['EDGE'] | KEY['UP']),           # +0.5 C
      16: press(KEY['NONE']),
      18: press(KEY['EDGE'] | KEY['UP']),           # +0.5 C
      20: press(KEY['NONE']),
      22: press(KEY['EDGE'] | KEY['RAUTE']),        # '#' saves
      24: press(KEY['NONE']),
  }, 60),

  'lower the setpoint past its clamp': ({
      10: press(KEY['TEMPERATUR'], hold=80),
      12: press(KEY['NONE'], hold=0),
  }, 30),

  'toggle the light': ({
      10: press(KEY['EDGE'] | KEY['LICHT']),
      12: press(KEY['NONE']),
  }, 40),

  'toggle the fan': ({
      10: press(KEY['EDGE'] | KEY['ABLUFT']),
      12: press(KEY['NONE']),
  }, 40),

  # Automatik held for 2 s enters programming. Release with NONE rather than
  # EDGE, so Key_Automatik_ShortPress does not see a short press and toggle
  # automatic mode instead.
  'programme editor: set programme 1': ({
      10: press(KEY['AUTOMATIK'], hold=80),
      12: press(KEY['NONE'], hold=0),
      14: press(KEY['EDGE'] | KEY['UP']),        # ON time +1 h
      16: press(KEY['NONE']),
      18: press(KEY['EDGE'] | KEY['UP']),        # +1 h
      20: press(KEY['NONE']),
      22: press(KEY['EDGE'] | KEY['RAUTE']),     # accept -> OFF time
      24: press(KEY['NONE']),
      26: press(KEY['EDGE'] | KEY['UP']),        # OFF time +1 h
      28: press(KEY['NONE']),
      30: press(KEY['EDGE'] | KEY['RAUTE']),     # accept -> fragrance
      32: press(KEY['NONE']),
      34: press(KEY['EDGE'] | KEY['DUFT']),      # toggle fragrance
      36: press(KEY['NONE']),
      38: press(KEY['EDGE'] | KEY['RAUTE']),     # accept -> next programme
      40: press(KEY['NONE']),
  }, 60),
}

# scenarios that need a different synchronisation point, because what they
# drive is overwritten by the time the watchdog runs
SERVICE = {
  'service menu: walk the items': ({
      20: press(KEY['EDGE'] | KEY['RAUTE']),     # '#' advances the menu
      22: press(KEY['NONE']),
      26: press(KEY['EDGE'] | KEY['RAUTE']),
      28: press(KEY['NONE']),
      32: press(KEY['EDGE'] | KEY['UP']),        # raise the parameter
      34: press(KEY['NONE']),
  }, 50),
}

PROG_WATCH = [('Nvram_Prog1.on',  'XDATA', 0x07A0, 2),
              ('Nvram_Prog1.off', 'XDATA', 0x07A2, 2),
              ('Nvram_Prog1.frag','XDATA', 0x07A4, 1),
              ('Prog_EditIndex',  'XDATA', 0x0010, 1),
              ('Prog_EditStep',   'XDATA', 0x0011, 1),
              ('Prog_TimeFloor',  'XDATA', 0x0018, 2),
              ('UiState',         'IRAM',  0x58, 1),
              ('ScreenNum',       'IRAM',  0x5D, 1)]

SVC_WATCH = [('ServiceMenuIndex', 'IRAM',  0x2B, 1),
             ('In_ServiceMode',   'IRAM',  0x22, 1),
             ('Opt_PumpDoseTime', 'XDATA', 0x0008, 1),
             ('ScreenNum',        'IRAM',  0x5D, 1),
             ('DispValue',        'IRAM',  0x35, 2),
             ('P4',               'P4',    0xE8, 1)]

WATCH = [('Nvram_Setpoint', 'XDATA', 0x07F0, 2), ('Setpoint', 'IRAM', 0x4D, 2),
         ('Setpoint_EditBuf', 'XDATA', 0x0012, 2), ('UiState', 'IRAM', 0x58, 1),
         ('ScreenNum', 'IRAM', 0x5D, 1), ('SteamDemand+flags', 'IRAM', 0x20, 1),
         ('Want_Light/Abluft', 'IRAM', 0x21, 1), ('P4', 'P4', 0xE8, 1)]

def compare(name, script, passes, watch, sync, recon, every=None):
    dumps = ['di 0x00 0x7f', 'dx 0x0000 0x07ff', 'ds 0xe8 0xe8']
    o = run('orig.hex',  ORIG[sync],  script, passes, dumps, True,  every)
    r = run('recon.hex', recon[sync], script, passes, dumps, False, every)
    idx = {'IRAM': 0, 'XDATA': 1, 'P4': 2}
    print('\n%s  (%d passes, synced on %s)' % (name, passes, sync))
    bad = 0
    for label, space, addr, n in watch:
        ob = [o[idx[space]].get(addr + i) for i in range(n)]
        rb = [r[idx[space]].get(addr + i) for i in range(n)]
        if n == 2 and None not in ob + rb:
            ov = (ob[0] << 8) | ob[1]
            rv = ((rb[0] << 8) | rb[1]) if (space == 'XDATA' and addr >= 0x0790) \
                 else ((rb[1] << 8) | rb[0])
            same, shown = ov == rv, '%6d %6d' % (ov, rv)
        else:
            same = ob == rb
            shown = '%-6s %-6s' % (
                ' '.join('%02X' % x if x is not None else '--' for x in ob),
                ' '.join('%02X' % x if x is not None else '--' for x in rb))
        bad += not same
        print('   %-18s %-16s %s' % (label, shown, 'ok' if same else '<-- DIFFERS'))
    return bad

def main():
    recon = symbols('../src/build/dgplus.map')
    bad = 0
    for name, (script, passes) in SCENARIOS.items():
        w = PROG_WATCH if name.startswith('programme') else WATCH
        # Panel_ReadKeys_PCF8574 clears the edge bit at the top of every pass,
        # so an edge has to be injected after it has run - which means syncing
        # on ControlLoop, not on the watchdog at the end of the pass.
        bad += compare(name, script, passes, w, 'ControlLoop', recon)
    for name, (script, passes) in SERVICE.items():
        bad += compare(name, script, passes, SVC_WATCH, 'Inputs_SampleAll',
                       recon, every=HOLD_P3_4_LOW)
    print('\n%s' % ('all watched values agree' if not bad
                     else '%d disagreements' % bad))
    return 1 if bad else 0

if __name__ == '__main__':
    sys.exit(main())
