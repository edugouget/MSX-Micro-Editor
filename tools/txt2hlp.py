#!/usr/bin/env python3
"""Convert a UTF-8 text to a MICRO help file (MSX character set, CR LF).
usage: tools/txt2hlp.py IN.TXT OUT.HLP
Characters the MSX set lacks lose their accent (NFD base letter)."""
import re, sys, unicodedata, os
src = open(os.path.join(os.path.dirname(__file__), '..', 'src', 'micro.c')).read()
m = re.search(r'msx_uni\[128\] = \{(.*?)\};', src, re.S)
inv = {}
for i, v in enumerate(int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]+', m.group(1))):
    inv.setdefault(v, 0x80 + i)
text = open(sys.argv[1], encoding='utf-8').read()
out, folded = bytearray(), set()
for ch in text:
    c = ord(ch)
    if c < 128: out.append(c)
    elif c in inv: out.append(inv[c])
    else:
        folded.add(ch); out.append(ord(unicodedata.normalize('NFD', ch)[0]) & 0x7F)
longest = max(len(l) for l in text.split('\n'))
if longest > 85: sys.exit(f'line too long: {longest} > 85')
open(sys.argv[2], 'wb').write(bytes(out).replace(b'\n', b'\r\n'))
if folded: print('accent dropped:', ' '.join(sorted(folded)))
