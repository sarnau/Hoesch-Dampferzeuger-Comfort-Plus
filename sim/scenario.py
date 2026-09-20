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

def run(hexfile, watchdog, script, passes, dumps, big_endian=True):
    cmds = ['reset']
    cmds += ['set mem xram 0x%04x 0x%02x' % kv for kv in sorted(NVRAM.items())]
    cmds.append('break 0x%04x' % watchdog)
    for p in range(1, passes + 1):
        cmds.append('run')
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
}

WATCH = [('Nvram_Setpoint', 'XDATA', 0x07F0, 2), ('Setpoint', 'IRAM', 0x4D, 2),
         ('Setpoint_EditBuf', 'XDATA', 0x0012, 2), ('UiState', 'IRAM', 0x58, 1),
         ('ScreenNum', 'IRAM', 0x5D, 1), ('SteamDemand+flags', 'IRAM', 0x20, 1),
         ('Want_Light/Abluft', 'IRAM', 0x21, 1), ('P4', 'P4', 0xE8, 1)]

def main():
    recon = symbols('../src/build/dgplus.map')
    dumps = ['di 0x00 0x7f', 'dx 0x0000 0x07ff', 'ds 0xe8 0xe8']
    bad = 0
    for name, (script, passes) in SCENARIOS.items():
        o = run('orig.hex',  ORIG['Watchdog_ServiceAndCheck'], script, passes,
                dumps, big_endian=True)
        r = run('recon.hex', recon['Watchdog_ServiceAndCheck'], script, passes,
                dumps, big_endian=False)
        idx = {'IRAM': 0, 'XDATA': 1, 'P4': 2}
        print('\n%s  (%d passes)' % (name, passes))
        for label, space, addr, n in WATCH:
            ob = [o[idx[space]].get(addr + i) for i in range(n)]
            rb = [r[idx[space]].get(addr + i) for i in range(n)]
            # A 16-bit working variable is stored big-endian by the original
            # and little-endian by the reconstruction, deliberately - only the
            # persistent NVRAM fields are forced big-endian in both. So compare
            # the VALUE, not the bytes.
            if n == 2 and None not in ob + rb:
                ov, rv = (ob[0] << 8) | ob[1], (rb[1] << 8) | rb[0]
                if space == 'XDATA' and addr >= 0x0790:      # persistent: be16
                    rv = (rb[0] << 8) | rb[1]
                same, shown = ov == rv, '%5d  %5d' % (ov, rv)
            else:
                same = ob == rb
                shown = '%-6s %-6s' % (
                    ' '.join('%02X' % x if x is not None else '--' for x in ob),
                    ' '.join('%02X' % x if x is not None else '--' for x in rb))
            if not same:
                bad += 1
            print('   %-18s %-16s %s' % (label, shown, 'ok' if same else '<-- DIFFERS'))
    print('\n%s' % ('all watched values agree' if not bad else '%d disagreements' % bad))
    return 1 if bad else 0

if __name__ == '__main__':
    sys.exit(main())
