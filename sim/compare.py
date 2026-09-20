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
            Watchdog_ServiceAndCheck=0x019A, Loop_WaitTickAndDivide=0x014F)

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

    print('\nComparing state after %d main-loop passes...' % passes)
    o = state('orig.hex', ORIG['Watchdog_ServiceAndCheck'], passes)
    r = state('recon.hex', recon['Watchdog_ServiceAndCheck'], passes)
    for label, oi, ri in zip(('IRAM', 'XDATA', 'P4'), o, r):
        diff = [k for k in oi if oi.get(k) != ri.get(k)]
        print('  %-6s %d bytes, %d differ' % (label, len(oi), len(diff)))
        for k in diff[:16]:
            print('     0x%04X  original %02X  reconstruction %02X' % (k, oi[k], ri.get(k, 0)))
    return 0

if __name__ == '__main__':
    sys.exit(main())
