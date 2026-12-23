#!/usr/bin/env python3
"""surum_paketi.py PAKET_KLASORU CIKTI_KLASORU

GitHub Releases için dosyaları hazırlar: ci_paket.sh'ın üç paketini (EVBoard_AirRadar-sub2,
EVBoard_AirRadar-sub3, HamDeckC6) LICENSE ile birlikte birer zip yapar, SHA256SUMS.txt ve
sürüm notunu (NOTLAR.md, CHANGELOG.md'nin ilgili bölümünden) yazar. Ağa dokunmaz.
"""
import hashlib
import os
import re
import sys
import zipfile

KOK = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

GIRIS = """\
**Türkçe:** Bu dosyalar, üzerinde HamDeck kurulu bir kartı günceller; adresler zip içindeki `YUKLEME.txt` dosyasındadır. \
`0x0` adresine hiçbir şey yazmayın: cihazdaki ayarlar silinir. Boş karta ilk kurulum README'deki gibi yapılır.

**English:** These files update a board that already runs HamDeck; the addresses are in `YUKLEME.txt` inside each zip. \
Do not write anything to address `0x0`: it erases the settings on the device. For the first install on an empty board, follow the README.

| Dosya / File | Kart / Board |
|---|---|
| `{s3_2}` | HamDeck S3, SUB2 (480×480) |
| `{s3_3}` | HamDeck S3, SUB3 (800×480); yalnızca derlendi, kartta denenmedi / compiled only, not tested on a board |
| `{c6}` | HamDeck C6 {c6v} (yardımcı kart / helper board) |

"""


def dur(ileti):
    sys.exit("HATA: " + ileti)


def oku(yol):
    with open(os.path.join(KOK, yol), encoding="utf-8") as f:
        return f.read()


def surum(yol):
    m = re.search(r'^#define FW_VERSION "([0-9.]+)"', oku(yol), re.M)
    return m.group(1) if m else dur("FW_VERSION bulunamadi: " + yol)


def degisiklikler(v):
    m = re.search(r"^## %s[ \t]*\n(.*?)(?=^## |\Z)" % re.escape(v), oku("CHANGELOG.md"), re.M | re.S)
    if not m or not m.group(1).strip():
        dur("CHANGELOG.md'de %s bolumu yok" % v)
    return m.group(1).strip()


def main():
    if len(sys.argv) != 3:
        dur("kullanim: surum_paketi.py PAKET_KLASORU CIKTI_KLASORU")
    paket, cikti = sys.argv[1:]
    v = surum("EVBoard_AirRadar/EVBoard_AirRadar.ino")
    c6v = surum("HamDeckC6/HamDeckC6.ino")
    notlar = degisiklikler(v)
    adlar = {
        "s3_2": "HamDeck-S3-SUB2-v%s.zip" % v,
        "s3_3": "HamDeck-S3-SUB3-v%s.zip" % v,
        "c6": "HamDeck-C6-v%s.zip" % c6v,
    }
    kaynak = {
        "s3_2": ("EVBoard_AirRadar-sub2", v),
        "s3_3": ("EVBoard_AirRadar-sub3", v),
        "c6": ("HamDeckC6", c6v),
    }
    os.makedirs(cikti, exist_ok=True)
    if os.listdir(cikti):
        dur("cikti klasoru bos degil: " + cikti)
    ozet = []
    for k, ad in adlar.items():
        klasor, kv = kaynak[k]
        klasor = os.path.join(paket, klasor)
        dosyalar = sorted(os.listdir(klasor)) if os.path.isdir(klasor) else []
        uygulama = [d for d in dosyalar if d.endswith("-v%s-uygulama-0x10000.bin" % kv)]
        # ci_paket.sh'ın güvencesi burada da aranır: birleşik dosya / bootloader yayına giremez
        if len(uygulama) != 1 or set(dosyalar) != {uygulama[0], "boot_app0-0xe000.bin", "YUKLEME.txt"}:
            dur("%s: beklenen uc dosya yok (%s): %s" % (klasor, kv, dosyalar))
        hedef = os.path.join(cikti, ad)
        with zipfile.ZipFile(hedef, "w", zipfile.ZIP_DEFLATED) as z:
            for d in dosyalar:
                z.write(os.path.join(klasor, d), d)
            z.write(os.path.join(KOK, "LICENSE"), "LICENSE")
        with open(hedef, "rb") as f:
            ozet.append("%s  %s\n" % (hashlib.sha256(f.read()).hexdigest(), ad))
    with open(os.path.join(cikti, "SHA256SUMS.txt"), "w", encoding="utf-8") as f:
        f.writelines(ozet)
    with open(os.path.join(cikti, "NOTLAR.md"), "w", encoding="utf-8") as f:
        f.write(GIRIS.format(c6v=c6v, **adlar) + "## Değişiklikler\n\n" + notlar + "\n")
    print("surum v%s, dosyalar: %s" % (v, ", ".join(sorted(os.listdir(cikti)))))


main()
