#!/usr/bin/env python3
"""Convert the raw ROM image to Intel HEX so uCsim can load it."""
import sys

src, dst = sys.argv[1], sys.argv[2]
data = open(src, 'rb').read()
out = []
for i in range(0, len(data), 16):
    chunk = data[i:i + 16]
    if i > 0x2790 and not any(chunk):       # skip the 0x00 padding
        continue
    rec = [len(chunk), (i >> 8) & 0xFF, i & 0xFF, 0] + list(chunk)
    out.append(':' + ''.join('%02X' % b for b in rec) + '%02X' % ((-sum(rec)) & 0xFF))
out.append(':00000001FF')
open(dst, 'w').write('\n'.join(out) + '\n')
print('%s -> %s, %d records' % (src, dst, len(out)))
