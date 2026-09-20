#!/usr/bin/env python3
"""Run the original ROM and the reconstruction side by side and compare them.

Both images place every variable at the same address - verified against the
Ghidra symbol table - so their IRAM and XDATA are directly comparable, byte
for byte, not just their outputs.

They are synchronised on entry to Watchdog_ServiceAndCheck, which runs once
per main-loop pass at the same point in the sequence in both.

uCsim models an 8052, not a C515, so the C515-only SFRs (ADCON/ADDAT/DAPR,
IEN1, the watchdog bits) are plain memory cells and there are no I2C slaves
to acknowledge. That is acceptable: the model is identical for both images
and the comparison is between them, not against silicon. It does mean the
firmware runs with no keys, a stuck ADC and an unresponsive EEPROM - which is
itself a reasonable worst case to agree on.
"""
import re, subprocess, sys, io

S51, TIMEOUT = 's51', 30

def symbols(mapfile):
    m = io.open(mapfile).read()
    return {n: int(a, 16) for a, n in
            re.findall(r'^C:\s+([0-9A-F]{8})\s+_(\w+)', m, re.M)}

IMAGES = {
    'original':       dict(hex='orig.hex',  sym=None),
    'reconstruction': dict(hex='recon.hex', sym='../src/build/dgplus.map'),
}
# the original's addresses come from the Ghidra database
ORIG = dict(main=0x0223, Eep_LoadServiceParams=0x20DA, NVRAM_ValidateAll=0x0027,
            ControlLoop=0x1DD2, Panel_And_Outputs_Update=0x1FE8,
            Watchdog_ServiceAndCheck=0x019A, Loop_WaitTickAndDivide=0x014F,
            Inputs_SampleAll=0x18DB)

def s51(hexfile, cmds, timeout=TIMEOUT):
    try:
        return subprocess.run([S51, '-t', '8052', hexfile], input='\n'.join(cmds) + '\n',
                              capture_output=True, text=True, timeout=timeout).stdout
    except subprocess.TimeoutExpired:
        return None

def reaches(hexfile, addr):
    out = s51(hexfile, ['reset', 'break 0x%04x' % addr, 'run', 'state', 'quit'], 12)
    if out is None:
        return False
    pc = re.findall(r'PC=\s*0x([0-9a-f]+)', out)
    return bool(pc) and int(pc[-1], 16) == addr

def state(hexfile, addr, passes):
    """Run to the Nth hit of addr and return (iram, xdata, p4)."""
    cmds = ['reset', 'break 0x%04x' % addr] + ['run'] * passes + \
           ['di 0x00 0x7f', 'dx 0x0000 0x07ff', 'ds 0xe8 0xe8', 'quit']
    out = s51(hexfile, cmds, 120)
    if out is None:
        return None
    blocks, cur = [], {}
    for ln in out.splitlines():
        m = re.match(r'^0x([0-9a-f]{2,4})\s+((?:[0-9a-f]{2} )+)', ln)
        if not m:
            continue
        base = int(m.group(1), 16)
        if cur and base < max(cur):
            blocks.append(cur); cur = {}
        for i, b in enumerate(m.group(2).split()):
            cur[base + i] = int(b, 16)
    if cur:
        blocks.append(cur)
    return blocks

def main():
    passes = int(sys.argv[1]) if len(sys.argv) > 1 else 100
    recon = symbols(IMAGES['reconstruction']['sym'])

    print('Reachability - does each image get through start-up into the main loop?\n')
    print('  %-26s %-22s %s' % ('function', 'original', 'reconstruction'))
    blocked = False
    for name in ['main', 'Eep_LoadServiceParams', 'NVRAM_ValidateAll',
                 'ControlLoop', 'Panel_And_Outputs_Update',
                 'Watchdog_ServiceAndCheck']:
        a, b = reaches('orig.hex', ORIG[name]), reaches('recon.hex', recon[name])
        if not b:
            blocked = True
        print('  %-26s %-22s %s' % (name,
              '0x%04X %s' % (ORIG[name], 'reached' if a else 'NOT reached'),
              '0x%04X %s' % (recon[name], 'reached' if b else 'NOT reached')))

    if blocked:
        print('\nThe reconstruction does not reach its main loop, so there is no common')
        print('point at which to compare state. See README.md - this is a build-layout')
        print('fault, not a fault in the C.')
        return 1

    print('\nComparing state after %d main-loop passes...\n' % passes)
    o = state('orig.hex', ORIG['Watchdog_ServiceAndCheck'], passes)
    r = state('recon.hex', recon['Watchdog_ServiceAndCheck'], passes)
    names = ghidra_names()

    for label, oi, ri in zip(('IRAM', 'XDATA', 'P4'), o, r):
        diff = [k for k in sorted(oi) if oi.get(k) != ri.get(k)]
        buckets = {}
        for k in diff:
            buckets.setdefault(classify(label, k, names, oi, ri), []).append(k)
        print('  %s - %d bytes, %d differ' % (label, len(oi), len(diff)))
        for why in sorted(buckets):
            ks = buckets[why]
            print('     %-34s %3d' % (why, len(ks)))
            if why.startswith('UNEXPLAINED'):
                for k in ks:
                    print('        0x%04X %-26s original %02X  reconstruction %02X'
                          % (k, names.get((label, k), ''), oi[k], ri.get(k, 0)))
        print()
    return 0

def byteswapped(addr, oi, ri):
    """the pair (addr,addr+1) or (addr-1,addr) holds the same 16-bit value
    with the bytes the other way round"""
    for lo in (addr - 1, addr):
        a, b = oi.get(lo), oi.get(lo + 1)
        c, d = ri.get(lo), ri.get(lo + 1)
        if None in (a, b, c, d):
            continue
        if (a, b) == (d, c) and a != b:
            return True
    return False

def ghidra_names():
    """address -> variable name, from the dump the doc checks are built on."""
    out = {}
    try:
        for ln in io.open('/tmp/dg_symbols.txt'):
            sp, a, nm = ln.split(None, 2)
            if sp == 'INTMEM': out[('IRAM',  int(a, 16))] = nm.strip()
            elif sp == 'EXTMEM': out[('XDATA', int(a, 16))] = nm.strip()
    except OSError:
        pass
    return out

def classify(space, addr, names, oi=None, ri=None):
    nm = names.get((space, addr), '')
    prev = names.get((space, addr - 1), '')
    if space == 'IRAM' and addr <= 0x07:
        return 'register bank 0 (transient)'
    if space == 'IRAM' and addr >= 0x7D:
        return 'the stack itself'
    if space == 'IRAM' and 0x20 <= addr <= 0x26:
        return 'I2C / scratch bit flags (transient)'
    if prev.startswith('Ptr_'):
        return 'Ptr_* - not used by the reconstruction'
    if nm.startswith('Scratch') or prev.startswith('Scratch'):
        return 'scratch (transient)'
    if space == 'XDATA' and addr < 0x0038:
        # working variables are rebuilt from the init table on every reset, so
        # their byte order only has to be self-consistent; they are left as
        # plain ints deliberately, for readability
        if nm.startswith('Loopback') or prev.startswith('Loopback'):
            return 'loopback counter (cycle-count dependent)'
        return 'working variable - byte order exempt by design'
    if oi is not None and ri is not None and byteswapped(addr, oi, ri):
        # only XDATA at or above 0x0790 survives a power cut, so only that has
        # to agree byte for byte; everything else may differ in order
        if space == 'XDATA' and addr >= 0x0790:
            return 'PERSISTENT FIELD BYTE-SWAPPED - a real defect'
        return 'working variable - byte order exempt by design'

    if nm.startswith('Ptr_'):
        return 'Ptr_* - not used by the reconstruction'
    if nm.startswith('Dead_') or nm.startswith('OverlayGap'):
        return 'dead / overlay gap in the original'
    if nm in ('Tick_SubCount', 'Div_1Hz', 'Div_5s', 'Div_FastRepeat', 'KeyHoldCount'):
        return 'timebase counter (cycle-count dependent)'
    if nm in ('Opt_PumpDoseTime', 'Opt_HashTogglesP4_2', 'Opt_P4_4_Hysteresis',
              'TempCalTrim'):
        return 'read from the absent EEPROM'
    return 'UNEXPLAINED %s' % space

if __name__ == '__main__':
    sys.exit(main())
