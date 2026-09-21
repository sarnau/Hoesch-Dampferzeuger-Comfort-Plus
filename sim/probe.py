#!/usr/bin/env python3
"""Ask whether one scenario reaches a named set of blocks.

branches.py runs ninety scenarios and takes minutes; when chasing a single
block that is far too slow a loop. This arms breakpoints on just the blocks
in question, runs one scenario, and says which were hit.
"""
import re, sys
import hwsim

def hits(targets, passes, temp=450, clock=(7, 30, 0), **kw):
    m = hwsim.Machine('orig.hex', hwsim.ORIG_FN, temp, clock,
                      kw.get('nvram'), kw.get('p1_low', 0x03),
                      kw.get('eeprom'), kw.get('p3_low', 0x00))
    m.s.cmds(['break 0x%04x' % a for a in targets])
    seen = set()
    keep = set(hwsim.ORIG_FN[n] for n in hwsim.NEED)
    def hook(pc):
        if pc in targets and pc not in seen:
            seen.add(pc); m.s.cmd('clear 0x%04x' % pc)
    m.on_pc = hook
    try:
        m.run(passes, kw.get('script'), kw.get('pokes'),
              kw.get('p1_script'), kw.get('p3_script'), kw.get('wpokes'))
    except RuntimeError:
        pass
    m.close()
    return seen

if __name__ == '__main__':
    print(__doc__.split('\n')[0])
