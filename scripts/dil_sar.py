#!/usr/bin/env python3
# Arayüz çizim çağrılarındaki sabit metinleri tr("...") ile sarar (5.60, dil seçimi). Yinelenebilir: sarılmış olanı atlar.
# Kullanım: python3 dil_sar.py KLASOR [--yaz]      (--yaz verilmezse yalnızca sayar)
# Sarılan: aşağıdaki işlevlerin bağımsız değişkenlerindeki, en az iki harf içeren metin sabitleri; iç içe başka bir
# İŞLEV çağrısının içindekiler (strcmp(x, "A") gibi) sarılmaz, yalnızca gruplama parantezi ve ?: içindekiler sarılır.
import re, sys, glob, os
FN = ['uiTitle', 'uiButton', 'tileBox', 'drawValueRow', 'uiCenterText', 'drawString', 'textWidth', 'showMessage']
call = re.compile(r'\b(' + '|'.join(FN) + r')\(')
def lit_end(s, i):                       # s[i] == '"'
    j = i + 1
    while s[j] != '"':
        j += 2 if s[j] == '\\' else 1
    return j + 1
def process(s):
    out = []; pos = 0; n = 0
    for m in call.finditer(s):
        if m.start() < pos: continue
        # tanım satırı mı (static void uiTitle(const char* ...)?
        ls = s.rfind('\n', 0, m.start()) + 1
        if re.match(r'\s*(static\s+)?(void|int|bool|const\s+char\s*\*)\s+\w+\($', s[ls:m.end()]): continue
        i = m.end(); stack = []          # her açık parantez için: işlev çağrısı mı
        buf = []; last = i
        while True:
            c = s[i]
            if c == '"':
                e = lit_end(s, i)
                # bitişik sabitleri birleştir
                while True:
                    k = e
                    while s[k] in ' \t': k += 1
                    if s[k] == '"': e = lit_end(s, k)
                    else: break
                text = s[i:e]
                ok = not any(stack) and re.search(r'[A-Za-z]{2}', text) and not s[:i].rstrip().endswith('tr(')
                k = e
                while s[k] in ' \t': k += 1
                if re.match(r'[A-Za-z_]', s[k]) or re.search(r'[A-Za-z0-9_]\s*$', s[max(0, i - 40):i]): ok = False   # bitişik makro ("x" FW_VERSION)
                if ok:
                    buf.append(s[last:i] + 'tr(' + text + ')'); last = e; n += 1
                i = e; continue
            if c == "'":
                i += 3 if s[i + 1] != '\\' else 4; continue
            if c == '(':
                stack.append(bool(re.search(r'[A-Za-z0-9_\]]\s*$', s[max(0, i - 40):i]))); 
            elif c == ')':
                if not stack: break
                stack.pop()
            i += 1
        buf.append(s[last:i])
        out.append(s[pos:m.end()] + ''.join(buf)); pos = i
    out.append(s[pos:])
    return ''.join(out), n
d = sys.argv[1]; write = '--yaz' in sys.argv; total = 0
for f in sorted(glob.glob(os.path.join(d, '*.ino'))):
    if os.path.basename(f) == '82_dil.ino': continue
    s = open(f, encoding='utf-8').read()
    t, n = process(s); total += n
    if n: print(f'{os.path.basename(f)}: {n}')
    if write and t != s: open(f, 'w', encoding='utf-8').write(t)
print('toplam', total)
