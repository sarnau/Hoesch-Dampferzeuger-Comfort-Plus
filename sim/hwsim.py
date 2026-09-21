#!/usr/bin/env python3
"""Run both images against modelled peripherals and compare them.

Everything before this ran the firmware in a dead world: no I2C slave ever
acknowledged, the ADC was stuck at zero and the clock never moved. That is a
fair comparison, because it is the same dead world for both images, but it
leaves whole paths unexecuted - the key scan's success branch, the service
parameters, every carry in the clock.

hw.py models the parts; this attaches them to a live uCsim session. The
firmware is not patched and knows nothing about it.

    panel       PCF8574 key ports at 0x21 (bits 0-1) and 0x20 (bits 0-7).
                A key is pressed by pulling its pin low, the way a key does,
                instead of by writing the Keys variable behind the driver's
                back - so Panel_ReadKeys_PCF8574's own debounce, edge and
                hold logic is under test for the first time.
    EEPROM      a 24Cxx at 0x50 on P5, modelled at the PIN level: SCL P5.6,
                SDA P5.5, one wire for both directions.
    NTC         the firmware never polls BSY - it reads ADDAT and writes DAPR
                to start the next conversion - so the model reloads ADDAT on
                every DAPR write. 40 samples are summed and divided by 10, so
                a steady code gives Temp_Linearised = 4 * ADDAT before
                linearisation; hw.addat_for() inverts the whole curve.
    RTC         the M48T02 sits on the external memory bus, so its registers
                are already plain XDATA at 0x07F8. What is missing is that
                they advance. One main-loop pass is exactly 25 ms, so the
                model steps the clock one second every 40 passes and no
                assumption about the crystal is needed.

Why the panel is modelled at the byte level and the EEPROM at the pin level:

    uCsim has a wall at roughly 1.5 s of wall-clock time per session, after
    which a command costs about 111 ms instead of 2.8. It is the age of the
    process, not the work it has done - see sim/README.md. Decoding the panel
    bus pin by pin costs about 1100 stops per pass and hits that wall after
    twenty passes. So the two bit-bang primitives are short-circuited
    instead: at each I2C_Stop inside the key scan the model writes the byte
    the addressed slave would have returned into I2C_RxByte, and clears
    Panel_I2C_AckBit. That is about ten stops per pass.

    Nothing is lost by it. signals.py already compares the panel bus pin for
    pin, in both images, including the acknowledge framing - so the layer
    short-circuited here is the one layer that is verified elsewhere. The
    EEPROM runs once at start-up and is cheap, so it keeps its pin model.
"""
import re, sys, io
from coverage import Sim
from compare import symbols, ORIG
from scenario import KEY, NVRAM
import hw

P1, P5, DAPR, ADDAT = 0x90, 0xF8, 0xDA, 0xD9

EEPROM_IMAGE = {1: 20,      # pump dose time, 2.0 s
                2: 0,       # '#' does not toggle P4.2
                3: 5,       # P4.4 hysteresis
                4: 0}       # temperature trim, 0.0 C


def orig_symbols():
    d = {}
    for ln in io.open('/tmp/dg_symbols.txt'):
        sp, a, nm = ln.split(None, 2)
        d.setdefault(sp, {})[nm.strip()] = int(a, 16)
    return d

SYM = orig_symbols()
IRAM, XRAM = SYM['INTMEM'], SYM['EXTMEM']
NEED = ('ControlLoop', 'Panel_ReadKeys_PCF8574', 'I2C_Stop', 'Eep_Start_SendAddr',
        'Loop_WaitTickAndDivide', 'Watchdog_ServiceAndCheck')
ORIG_FN = dict(ORIG, **{n: SYM['FUNC'][n] for n in NEED if n in SYM['FUNC']})


class Machine:
    def __init__(self, hexfile, fn, temp_dC=450, clock=(7, 30, 0), nvram=None,
                 p1_low=0x03, eeprom=None, p3_low=0x00):
        """p1_low: the isolated inputs held LOW, which is what a made contact
        looks like - the debouncers take ~P1, so a closed contact reads 1.
        The default is this machine as it stands: P1.1 Muenz bridged by the
        red shorting link (FIRMWARE-ANALYSIS.md 28), which is what lets it
        make steam at all, and P1.0 Wasser, the safety chain, closed. With
        both open the scheduler returns at its first line and two thirds of
        the control code never runs."""
        self.s = Sim(hexfile)
        self.p1_low, self.p3_low = p1_low, p3_low
        self.fn = fn
        self.addat = hw.addat_for(temp_dC)
        self.pad = {0x20: hw.PCF8574(0x20), 0x21: hw.PCF8574(0x21)}
        self.eep = hw.EEPROM24C(image=eeprom or EEPROM_IMAGE)
        self.bus5 = hw.I2CBus([self.eep])
        self.rtc = hw.M48T02(*clock)
        self.master_sda5, self.forced5 = 1, None
        self.passes, self.scans, self.reads, self.in_scan = 0, 0, 0, False
        self.p5_bp = None
        self.on_pc = lambda pc: None    # branches.py hooks block coverage here

        seed = dict(nvram or NVRAM)
        r = self.rtc.regs()
        for i, v in enumerate(r):
            seed[hw.RTC_BASE + i] = v
        self.last_rtc = r
        boot = ['reset']
        # one command per contiguous run, to keep the round trips down
        run, base = [], None
        for a in sorted(seed):
            if base is not None and a == base + len(run):
                run.append(seed[a])
            else:
                if run:
                    boot.append('set mem xram 0x%04x %s'
                                % (base, ' '.join('0x%02x' % x for x in run)))
                base, run = a, [seed[a]]
        if run:
            boot.append('set mem xram 0x%04x %s'
                        % (base, ' '.join('0x%02x' % x for x in run)))
        boot += ['set mem sfr 0x%02x 0x%02x' % (ADDAT, self.addat),
                 'break sfr w 0x%02x' % DAPR]
        boot += ['break 0x%04x' % fn[n] for n in NEED]
        self.s.cmds(boot)

    # ---------------------------------------------------------------- helpers
    def _bp_on(self, addr):
        """Add an event breakpoint and return its number.

        'clear' removes only FIX breakpoints - uCsim says so in its own help
        and then silently does nothing for an event one - so an event
        breakpoint has to go by number with 'delete'."""
        self.s.cmd('break sfr w 0x%02x' % addr)
        num = None
        for ln in self.s.cmd('info breakpoints').splitlines():
            m = re.match(r'\s*(\d+)\s+event\s+\S+\s+\S+\s+\S+\s+0x0000%02x' % addr,
                         ln, re.I)
            if m:
                num = int(m.group(1))
        return num

    def peek(self, space, addr, n=1):
        out = self.s.cmd('d%s 0x%04x 0x%04x' % (space, addr, addr + n - 1))
        v = []
        for ln in out.splitlines():
            m = re.match(r'^0x[0-9a-f]{2,4} ((?:[0-9a-f]{2} )+)', ln)
            if m:
                v += [int(x, 16) for x in m.group(1).split()]
        return v[:n]

    def press(self, mask):
        self.pad[0x20].pins_low = mask & 0xFF
        self.pad[0x21].pins_low = (mask >> 8) & 0x03

    # ------------------------------------------------------------- peripherals
    def _key_byte(self):
        """the scan reads 0x21 first, then 0x20"""
        self.reads += 1
        pad = self.pad[0x21] if self.reads == 1 else self.pad[0x20]
        if self.reads >= 2:
            self.in_scan = False
        return pad.read()

    def _eep_step(self):
        out = self.s.cmd('ds 0x%02x 0x%02x' % (P5, P5))
        m = re.search(r'^0x[0-9a-f]+ ([0-9a-f]{2})', out, re.M)
        p5 = int(m.group(1), 16)
        scl, bit = bool(p5 & 0x40), bool(p5 & 0x20)
        # one wire for both directions, so the master's own intent has to be
        # tracked: a 0 on the pin while WE hold it down says nothing
        if bit:
            self.master_sda5 = 1
        elif self.forced5 != 0:
            self.master_sda5 = 0
        before = self.bus5.state
        self.bus5.step(scl, self.master_sda5 and self.bus5.sda())
        if before != hw.I2CBus.IDLE and self.bus5.state == hw.I2CBus.IDLE:
            if self.p5_bp is not None:
                self.s.cmd('delete %d' % self.p5_bp); self.p5_bp = None
        wire = self.master_sda5 and self.bus5.sda()
        if bit != bool(wire):
            self.s.cmd('set mem sfr 0x%02x 0x%02x'
                       % (P5, (p5 & ~0x20) | (0x20 if wire else 0)))
        self.forced5 = 0 if not wire else None

    def _pass_step(self):
        self.passes += 1
        if self.passes % 40:
            return
        r = self.peek('x', hw.RTC_BASE, 8)
        if len(r) < 8 or r[0] & 0xC0:          # READ or WRITE asserted
            return
        if r[1:4] != self.last_rtc[1:4]:       # the firmware has just set it
            self.rtc.adopt(r)
        self.rtc.tick()
        r = self.rtc.regs()
        self.s.cmd('set mem xram 0x%04x %s'
                   % (hw.RTC_BASE, ' '.join('0x%02x' % x for x in r)))
        self.last_rtc = r

    # --------------------------------------------------------------- the loop
    def run(self, passes, script=None, pokes=None, p1_script=None,
            p3_script=None, wpokes=None):
        """script: {pass: key mask}. pokes: {pass: [uCsim commands]}, for
        fast-forwarding a timer that would otherwise need thousands of passes.
        p1_script: {pass: new p1_low}, for opening and closing the isolated
        inputs part-way through."""
        script, pokes = script or {}, pokes or {}
        p1_script, p3_script = p1_script or {}, p3_script or {}
        # wpokes land at Watchdog_ServiceAndCheck, which is the only moment
        # between Outputs_UpdateP4 writing the relay shadow and the
        # plausibility check reading it back
        wpokes = wpokes or {}
        fn = self.fn
        while self.passes < passes:
            out = self.s.cmd('run')
            if 'sfr[0x%02x]' % P5 in out:
                self._eep_step(); continue
            if 'sfr[0x%02x]' % DAPR in out:
                self.s.cmd('set mem sfr 0x%02x 0x%02x' % (ADDAT, self.addat))
                continue
            m = re.search(r'Stop at 0x([0-9a-f]+)', out)
            if not m:
                break
            pc = int(m.group(1), 16)
            self.on_pc(pc)
            if pc == fn['I2C_Stop']:
                if self.in_scan:
                    self.s.cmds(['set mem iram 0x%02x 0x%02x'
                                 % (IRAM['I2C_RxByte'], self._key_byte()),
                                 'set mem iram 0x%02x 0x00'
                                 % IRAM['Panel_I2C_AckBit']])
            elif pc == fn['Panel_ReadKeys_PCF8574']:
                self.scans += 1
                self.reads, self.in_scan = 0, True
            elif pc == fn['Eep_Start_SendAddr']:
                if self.p5_bp is None:
                    self.p5_bp = self._bp_on(P5)
            elif pc == fn['Watchdog_ServiceAndCheck']:
                if self.passes in wpokes:
                    self.s.cmds(wpokes[self.passes])
            elif pc == fn['Loop_WaitTickAndDivide']:
                # The isolated inputs have to be driven HERE, at the end of
                # the pass: Watchdog_ServiceAndCheck has just done P1 |= 0x0F
                # to release them, and Inputs_SampleAll reads them at the top
                # of the next one. Driving them at ControlLoop is too late -
                # the sample for that pass has already been taken.
                if self.p1_low:
                    cur = self.s.cmd('ds 0x%02x 0x%02x' % (P1, P1))
                    mm = re.search(r'^0x[0-9a-f]+ ([0-9a-f]{2})', cur, re.M)
                    if mm:
                        v = int(mm.group(1), 16) & ~self.p1_low & 0xFF
                        self.s.cmd('set mem sfr 0x%02x 0x%02x' % (P1, v))
                if self.p3_low:                 # P3.4 low is the Service jumper
                    self.s.cmd('set mem sfr 0xb0 0x%02x' % (0xFF & ~self.p3_low))
            elif pc == fn['ControlLoop']:
                self._pass_step()
                if self.passes in script:
                    self.press(script[self.passes])
                if self.passes in p1_script:
                    self.p1_low = p1_script[self.passes]
                if self.passes in p3_script:
                    self.p3_low = p3_script[self.passes]
                if self.passes in pokes:
                    self.s.cmds(pokes[self.passes])
        return self

    def close(self):
        self.s.close()


# ------------------------------------------------------------------ scenarios

TAP, HOLD = 6, 100      # passes: 150 ms is a tap, 2.5 s is a long press

def tap(at, key):   return {at: key, at + TAP: 0}
def hold(at, key):  return {at: key, at + HOLD: 0}
def seq(*parts):
    out = {}
    for p in parts:
        out.update(p)
    return out

#   name                      script                       passes temp  clock
SCENARIOS = {
 'idle, 45.0 C':        ({},                                 150, 450, (7, 30, 0)),
 'idle, 15.0 C':        ({},                                 150, 150, (7, 30, 0)),
 'idle, sensor open':   ({},                                 150, 900, (7, 30, 0)),
 'clock crosses 08:00': ({},                                 200, 450, (7, 59, 57)),
 'light on, then off':  (seq(tap(40, KEY['LICHT']),
                             tap(100, KEY['LICHT'])),        160, 450, (7, 30, 0)),
 'fan on':              (tap(40, KEY['ABLUFT']),             120, 450, (7, 30, 0)),
 'manual mode':         (tap(40, KEY['HAND']),               160, 450, (7, 30, 0)),
 'setpoint editor':     (seq(hold(20, KEY['TEMPERATUR']),
                             tap(140, KEY['UP']),
                             tap(160, KEY['UP']),
                             tap(180, KEY['RAUTE'])),        210, 450, (7, 30, 0)),
}

WATCH = [('Temperature',  'i', IRAM['Temperature'],    2),
         ('Setpoint',     'i', IRAM['Setpoint'],       2),
         ('Keys',         'i', IRAM['Keys'],           2),
         ('KeysStable',   'i', IRAM['KeysStable'],     2),
         ('KeyHoldCount', 'i', IRAM['KeyHoldCount'],   2),
         ('UiState',      'i', IRAM['UiState'],        1),
         ('ScreenNum',    'i', IRAM['ScreenNum'],      1),
         ('ErrorCode',    'i', IRAM['ErrorCode'],      1),
         ('Opt_PumpDoseTime', 'x', XRAM['Opt_PumpDoseTime'], 1),
         ('TempCalTrim',  'x', XRAM['TempCalTrim'],    1),
         ('Disp_Digit',   'x', XRAM['Disp_Digit'],     4),
         ('Nvram_Setpoint', 'x', 0x07F0,               2)]


def val(v, be):
    if len(v) == 1:
        return '%02X' % v[0]
    if len(v) == 2:
        return '%d' % ((v[0] << 8 | v[1]) if be else (v[1] << 8 | v[0]))
    return ' '.join('%02X' % x for x in v)


def one(name, script, passes, temp, clock, recon):
    import time
    t = time.time()
    ms = [Machine(h, f, temp, clock).run(passes, script)
          for h, f in (('orig.hex', ORIG_FN), ('recon.hex', recon))]
    print('\n%s  (%d passes = %.1f s, NTC %.1f C, clock from %02d:%02d:%02d, %.0fs)'
          % (name, passes, passes * 0.025, temp / 10.0,
             clock[0], clock[1], clock[2], time.time() - t))
    bad = 0
    for label, space, addr, n in WATCH:
        a = val(ms[0].peek(space, addr, n), True)
        b = val(ms[1].peek(space, addr, n), space == 'x' and addr >= 0x0790)
        bad += a != b
        print('   %-18s %-14s %-14s %s'
              % (label, a, b, 'ok' if a == b else '<-- DIFFERS'))
    for label, f in (('key scans', lambda m: m.scans),
                     ('passes',    lambda m: m.passes)):
        a, b = f(ms[0]), f(ms[1])
        bad += a != b
        print('   %-18s %-14d %-14d %s'
              % (label, a, b, 'ok' if a == b else '<-- DIFFERS'))
    a = '%02d:%02d:%02d' % (ms[0].rtc.h, ms[0].rtc.m, ms[0].rtc.s)
    b = '%02d:%02d:%02d' % (ms[1].rtc.h, ms[1].rtc.m, ms[1].rtc.s)
    bad += a != b
    print('   %-18s %-14s %-14s %s' % ('clock', a, b, 'ok' if a == b else '<-- DIFFERS'))
    for m in ms:
        m.close()
    return bad


def main():
    only = sys.argv[1] if len(sys.argv) > 1 else None
    recon = symbols('../src/build/dgplus.map')
    print(__doc__.split('\n\n')[0])
    bad = 0
    for name, (script, passes, temp, clock) in SCENARIOS.items():
        if only and only not in name:
            continue
        bad += one(name, script, passes, temp, clock, recon)
    print('\n%s' % ('everything agrees' if not bad else '%d disagreements' % bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
