#!/usr/bin/env python3
"""Compare the SIGNALS the two images put on their pins, not just their memory.

compare.py and scenario.py both look at state: the bytes in RAM at a chosen
moment. That can agree while the wires disagree - a relay that pulses and
comes back, a display write with the digits in a different order, an EEPROM
transaction the reconstruction skips. What the machine actually does is what
leaves the chip.

So this samples the ports on every write to them and decodes the result the
way a logic analyser on the board would:

    panel bus   SCL = P1.6, SDA = P1.7, both INVERTED by the 74HCT540
                buffers, so the wire is the complement of the pin
    EEPROM bus  SCL = P5.6, SDA = P5.5, driven directly
    relays      P4, as a sequence of transitions

Nothing here knows how either build passes arguments or what its functions are
called. The two images are compared only through their pins, which is the one
interface that has to match for the hardware to behave the same.

uCsim has no I2C slaves, so every acknowledge reads back as NAK in both
images. The addresses, the byte values and the framing are still real.
"""
import re, subprocess, sys
from compare import symbols, ORIG, S51

P1, P4, P5 = 0x90, 0xE8, 0xF8

def trace(hexfile, sync, warmup, stops, nvram=None, setup=None, big_endian=True):
    """Run to the warmup'th hit of sync, then return the port snapshot after
    each of the next `stops` writes to P1, P4 or P5."""
    cmds = ['reset']
    if nvram:
        cmds += ['set mem xram 0x%04x 0x%02x' % kv for kv in sorted(nvram.items())]
    cmds += ['break 0x%04x' % sync] + ['run'] * warmup
    if setup:
        cmds += setup(big_endian)
    cmds += ['delete 0']
    cmds += ['break sfr w 0x%02x' % a for a in (P1, P4, P5)]
    cmds += ['echo @@GO@@']
    cmds += ['run', 'ds 0x90 0x90', 'ds 0xe8 0xf8'] * stops
    cmds += ['quit']
    out = subprocess.run([S51, '-t', '8052', hexfile], input='\n'.join(cmds) + '\n',
                         capture_output=True, text=True, timeout=900).stdout
    out = out.split('@@GO@@', 1)[-1]
    p1 = p4 = p5 = None
    snaps = []
    for ln in out.splitlines():
        m = re.match(r'^0x90 ([0-9a-f]{2}) ', ln)
        if m:
            p1 = int(m.group(1), 16); continue
        m = re.match(r'^0xe8 ([0-9a-f]{2}) ', ln)
        if m:
            p4 = int(m.group(1), 16); continue
        m = re.match(r'^0xf8 ([0-9a-f]{2})', ln)
        if m:
            p5 = int(m.group(1), 16)
            if None not in (p1, p4):
                snaps.append((p1, p4, p5))
    return snaps

def decode_i2c(levels):
    """levels: list of (scl, sda) as they appear on the WIRE, in write order."""
    ev, bits, prev = [], [], None
    for scl, sda in levels:
        if prev is not None:
            pscl, psda = prev
            if scl and pscl and psda and not sda:
                ev.append('START'); bits = []
            elif scl and pscl and not psda and sda:
                ev.append('STOP'); bits = []
            elif scl and not pscl:
                bits.append(1 if sda else 0)
                if len(bits) == 9:
                    v = sum(b << (7 - i) for i, b in enumerate(bits[:8]))
                    if ev and ev[-1] == 'START':
                        ev.append('ADDR %02X %s %s' % (v >> 1, 'R' if v & 1 else 'W',
                                                       'NAK' if bits[8] else 'ACK'))
                    else:
                        ev.append('%02X %s' % (v, 'NAK' if bits[8] else 'ACK'))
                    bits = []
        prev = (scl, sda)
    return ev

def buses(snaps):
    panel = decode_i2c([(not (p1 >> 6) & 1, not (p1 >> 7) & 1) for p1, _, _ in snaps])
    eep   = decode_i2c([(bool(p5 & 0x40), bool(p5 & 0x20)) for _, _, p5 in snaps])
    relay, last = [], None
    for _, p4, _ in snaps:
        if p4 != last:
            relay.append('%02X' % p4); last = p4
    return {'panel I2C': panel, 'EEPROM I2C': eep, 'P4 relays': relay}

def report(name, a, b, show):
    if a == b:
        print('   %-12s %5d events   identical' % (name, len(a)))
        if show and a:
            print('        ' + ' '.join(a[:show]) + (' ...' if len(a) > show else ''))
        return 0
    n = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), min(len(a), len(b)))
    print('   %-12s %5d / %-5d events  <-- DIVERGE at %d' % (name, len(a), len(b), n))
    print('        before     ' + ' '.join(a[max(0, n - 6):n]))
    print('        original   ' + ' '.join(a[n:n + 8]))
    print('        recon      ' + ' '.join(b[n:n + 8]))
    return 1

#        name            sync          warmup  stops
WINDOWS = [
    ('start-up',     'main',             1,  6000),
    ('steady state', 'ControlLoop',     12,  4000),
]

# ------------------------------------------------------------------ the jig
#
# The relay sequence cannot be reached by writing RunMode: TestMode_
# LoopbackDetect runs at the top of every pass and puts it straight back to 0.
# The only way in is the one the factory used - a strap from P3.1 to P3.0, and
# then a three-bit pattern on P1.0-2 to step the sequence on.
#
# So the harness plays the jig. At each pass, before Toggle_P3_1 runs, it
# writes P3 so that P3.0 will match P3.1 after the toggle, alternating; after
# four matching highs and four matching lows the firmware sets RunMode = 1 by
# itself. P1.0-2 then walk 111, 110, 101, 011 to advance the steps.
#
# P4 is sampled once per pass, which makes the relay waveform directly
# comparable - and it is the one signal that is the machine's actual output.

P1_STEPS = [7, 6, 5, 3, 7, 5, 3, 6]   # every pattern the ten cases ask for
HOLD     = 3                          # passes to hold each before moving on

def jig(hexfile, sync, passes, nvram, big_endian=True):
    cmds = ['reset']
    cmds += ['set mem xram 0x%04x 0x%02x' % kv for kv in sorted(nvram.items())]
    cmds += ['break 0x%04x' % sync, 'echo @@GO@@']
    for p in range(passes):
        cmds += ['run', 'ds 0xe8 0xe8', 'dx 0x0027 0x0028']
        # even pass -> drive both pins low, odd pass -> both high
        cmds.append('set mem sfr 0xb0 0x%02x' % (0xFE if p % 2 == 0 else 0xFD))
        cmds.append('set mem sfr 0x90 0x%02x'
                    % (0x08 | P1_STEPS[(p // HOLD) % len(P1_STEPS)]))
    cmds.append('quit')
    out = subprocess.run([S51, '-t', '8052', hexfile], input='\n'.join(cmds) + '\n',
                         capture_output=True, text=True, timeout=600).stdout
    out = out.split('@@GO@@', 1)[-1]
    seq, p4 = [], None
    for ln in out.splitlines():
        m = re.match(r'^0xe8 ([0-9a-f]{2}) ', ln)
        if m:
            p4 = int(m.group(1), 16); continue
        m = re.match(r'^0x0027 ([0-9a-f]{2}) ([0-9a-f]{2})', ln)
        if m and p4 is not None:
            # FactoryTest_Step is a 16-bit working variable, so each build
            # holds it in its own byte order; normalise before comparing
            hi, lo = int(m.group(1), 16), int(m.group(2), 16)
            step = (hi << 8 | lo) if big_endian else (lo << 8 | hi)
            seq.append('%02X/%d' % (p4, step))
    return seq

def main():
    import scenario
    recon = symbols('../src/build/dgplus.map')
    print(__doc__.split('\n\n')[0])
    bad = 0
    for name, sync, warmup, stops in WINDOWS:
        print('\n%s  (from hit %d of %s, %d port writes)\n' % (name, warmup, sync, stops))
        o = buses(trace('orig.hex',  ORIG[sync],  warmup, stops, scenario.NVRAM))
        r = buses(trace('recon.hex', recon[sync], warmup, stops, scenario.NVRAM))
        for k in ('panel I2C', 'EEPROM I2C', 'P4 relays'):
            bad += report(k, o[k], r[k], 14)

    print('\n factory jig  (P3.1->P3.0 strapped, P1.0-2 stepping; P4/step per pass)\n')
    bad += report('P4 waveform',
                  jig('orig.hex',  ORIG['ControlLoop'],  96, scenario.NVRAM, True),
                  jig('recon.hex', recon['ControlLoop'], 96, scenario.NVRAM, False), 16)
    print('\n%s' % ('the pins agree' if not bad else '%d bus(es) diverge' % bad))
    return 1 if bad else 0

if __name__ == '__main__':
    sys.exit(main())
