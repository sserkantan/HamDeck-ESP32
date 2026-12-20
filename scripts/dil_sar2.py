#!/usr/bin/env python3
"""snprintf bicim metinlerini tr() ile sarar: yalniz dil/tr.txt'te anahtari olanlar.
80_web.ino'ya dokunmaz. Kullanim: dil_sar2.py KLASOR TR_TXT [--yaz]"""
import sys, re, glob, os
d, trp = sys.argv[1], sys.argv[2]
yaz = '--yaz' in sys.argv
keys = set()
for ln in open(trp, encoding='utf-8'):
    if ' => ' in ln and not ln.startswith('#'):
        keys.add(ln.rstrip('\n').split(' => ')[0])
pat = re.compile(r'(snprintf\s*\(\s*[^,;]+,\s*[^,;]+,\s*)("(?:[^"\\]|\\.)*")(\s*[,)])')
tot = 0
for f in sorted(glob.glob(os.path.join(d, '*.ino'))):
    if os.path.basename(f) == '80_web.ino':
        continue
    s = open(f, encoding='utf-8').read()
    def rep(m):
        global tot
        if m.group(2)[1:-1] in keys:
            tot += 1
            return m.group(1) + 'tr(' + m.group(2) + ')' + m.group(3)
        return m.group(0)
    n = pat.sub(rep, s)
    if n != s and yaz:
        open(f, 'w', encoding='utf-8').write(n)
print(tot, 'bicim sarildi' if yaz else 'bicim sarilacak')
