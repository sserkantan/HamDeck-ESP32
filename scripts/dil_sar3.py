#!/usr/bin/env python3
"""snprintf satirlarindaki (uclu secim, %s argumani) sarilmamis tablo anahtarlarini tr() ile sarar.
80_web.ino'ya dokunmaz. Kullanim: dil_sar3.py KLASOR TR_TXT [--yaz]"""
import sys, re, glob, os
d, trp = sys.argv[1], sys.argv[2]
yaz = '--yaz' in sys.argv
keys = set()
for ln in open(trp, encoding='utf-8'):
    if ' => ' in ln and not ln.startswith('#'):
        keys.add(ln.rstrip('\n').split(' => ')[0])
lit = re.compile(r'(tr\(\s*)?("(?:[^"\\]|\\.)*")')
for f in sorted(glob.glob(os.path.join(d, '*.ino'))):
    if os.path.basename(f) == '80_web.ino':
        continue
    out = []
    ch = False
    for i, ln in enumerate(open(f, encoding='utf-8').read().split('\n')):
        if 'snprintf' in ln and 'Serial' not in ln and 'dil:yok' not in ln:
            start = ln.index('snprintf')
            def rep(m):
                if m.group(1) or m.group(2)[1:-1] not in keys:
                    return m.group(0)
                return 'tr(' + m.group(2) + ')'
            n = ln[:start] + lit.sub(rep, ln[start:])
            if n != ln:
                print('%s:%d: %s' % (os.path.basename(f), i + 1, n.strip()[:230]))
                ch = True
                ln = n
        out.append(ln)
    if ch and yaz:
        open(f, 'w', encoding='utf-8').write('\n'.join(out))
