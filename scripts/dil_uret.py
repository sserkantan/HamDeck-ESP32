#!/usr/bin/env python3
# dil/tr.txt ("İngilizce => Türkçe" satırları) dosyasından EVBoard_AirRadar/src/dil_tr.h üretir ve denetler.
# Denetimler: yinelenen anahtar, % belirteçlerinin aynı ve aynı sırada olması, Türkçe harf kümesi (yazı tipinde olanlar),
# anahtarın kodda tr("...") içinde geçmesi (geçmiyorsa uyarı), İngilizcesinden uzun çeviriler (liste; sayfası gözle denetlenir).
# Kullanım: python3 scripts/dil_uret.py [KOK] [--uzun] [--check]   (KOK verilmezse betiğin bir üst klasörü; --check: yazmaz, dil_tr.h güncel değilse hata verir)
import re, sys, glob, os
_a = [a for a in sys.argv[1:] if not a.startswith('--')]
K = _a[0] if _a else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = ''.join(open(f, encoding='utf-8').read() for f in glob.glob(K + '/EVBoard_AirRadar/*.ino'))
used = set(re.findall(r'\btr\("((?:[^"\\]|\\.)*)"\)', src))
spec = re.compile(r'%[-+0#]*\d*(?:\.\d+)?(?:l|ll|h)?[diouxXfFeEgGcs%]')   # (boşluk bayrağı kodda kullanılmıyor; "5 % shorter" biçim değildir)
ok_chars = set('çÇğĞıİöÖşŞüÜ')
rows = []; seen = set(); err = 0; longer = []; dizi = False
for n, l in enumerate(open(K + '/dil/tr.txt', encoding='utf-8'), 1):
    l = l.rstrip('\n')
    if l == '#dizi': dizi = True              # buradan sonrası etiket dizilerindeki metinler: kodda tr(DIZI[i]) ile geçer
    if not l or l.startswith('#'): continue
    if ' => ' not in l: print(f'HATA satir {n}: " => " yok'); err += 1; continue
    en, tr = l.split(' => ', 1)
    if en in seen: print(f'HATA satir {n}: yinelenen anahtar: {en}'); err += 1; continue
    seen.add(en)
    if spec.findall(en) != spec.findall(tr): print(f'HATA satir {n}: % belirtecleri farkli: {en} | {tr}'); err += 1
    bad = [c for c in tr if ord(c) > 126 and c not in ok_chars]
    if bad or '"' in tr.replace('\\"', '') : print(f'HATA satir {n}: yazi tipinde olmayan harf {bad}: {tr}'); err += 1
    if en not in used and not dizi: print(f'uyari satir {n}: kodda tr("...") icinde yok: {en}')
    if len(tr) > len(en.replace('\\"', '"')): longer.append((len(tr) - len(en), en, tr))
    rows.append((en, tr))
if err: sys.exit(1)
out = '// HamDeck ESP32 - Türkçe çeviri tablosu; 82_dil.ino içine alınır. ELLE DÜZENLENMEZ: kaynağı dil/tr.txt, scripts/dil_uret.py üretir.\n' + ''.join('{ "%s", "%s" },\n' % r for r in rows)
H = K + '/EVBoard_AirRadar/src/dil_tr.h'
if '--check' in sys.argv:
    if open(H, encoding='utf-8').read() != out: print('HATA: src/dil_tr.h guncel degil; python3 scripts/dil_uret.py calistirin'); sys.exit(1)
else:
    open(H, 'w', encoding='utf-8').write(out)
print(f'{len(rows)} satir yazildi; {len(longer)} ceviri Ingilizcesinden uzun')
if '--uzun' in sys.argv:
    for d, en, tr in sorted(longer, reverse=True): print(f'  +{d}  {en}  ->  {tr}')
