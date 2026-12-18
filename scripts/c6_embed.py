#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""C6 yazılımını S3 yazılımının içine gömer: EVBoard_AirRadar/src/c6_fw.h dosyasını üretir.

Kullanım (depo kökünden):
  python3 scripts/c6_embed.py YOL/HamDeckC6.ino.bin     derlenmiş C6 uygulamasını göm
  python3 scripts/c6_embed.py --empty                   gömülü yazılımı kaldır (boş başlık)
  python3 scripts/c6_embed.py --check                   başlığın kendi içinde tutarlı olduğunu denetle (CI)

.bin dosyası nereden gelir:
  - Arduino IDE: HamDeckC6 açıkken Sketch > Export Compiled Binary;
    HamDeckC6/build/esp32.esp32.esp32c6/HamDeckC6.ino.bin
  - arduino-cli compile --profile c6 --output-dir build/c6 HamDeckC6  ->  build/c6/HamDeckC6.ino.bin
  - GitHub'daki otomatik derlemenin "HamDeckC6" çıktısı
UYGULAMA dosyası gerekir (HamDeckC6.ino.bin); bootloader, partitions ya da merged dosyası DEĞİL.
Sürüm HamDeckC6/HamDeckC6.ino içindeki FW_VERSION satırından okunur.
"""
import hashlib
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "EVBoard_AirRadar", "src", "c6_fw.h")
INO = os.path.join(ROOT, "HamDeckC6", "HamDeckC6.ino")
SLOT = 0x140000          # varsayılan bölüm düzeninde bir uygulama bölümü (1.310.720 bayt)

HEAD = """// SPDX-License-Identifier: GPL-3.0-or-later
// Gömülü C6 yazılımı: BU DOSYAYI ELLE DÜZENLEMEYİN, scripts/c6_embed.py üretir.
// %s
#ifndef HAMDECK_C6_FW_H
#define HAMDECK_C6_FW_H
#include <stdint.h>
"""


def source_version():
    m = re.search(r'#define\s+FW_VERSION\s+"([^"]+)"', open(INO, encoding="utf-8").read())
    if not m:
        sys.exit("HamDeckC6.ino icinde FW_VERSION bulunamadi")
    return m.group(1)


def write_header(version, data):
    sha = hashlib.sha256(data).digest() if data else bytes(32)
    note = ("Kaynak: HamDeckC6 %s, %d bayt, SHA-256 %s" % (version, len(data), sha.hex())) if data else \
        'Şu an BOŞ: C6 yazılımı gömülmedi (C6 BOARD sayfası "no C6 firmware" der).'
    lines = [HEAD % note]
    lines.append('static const char     C6FW_VERSION[] = "%s";\n' % (version if data else ""))
    lines.append("static const uint32_t C6FW_SIZE = %d;\n" % len(data))
    lines.append("static const uint8_t  C6FW_SHA256[32] = {%s};\n" % ", ".join("0x%02x" % b for b in sha))
    if data:
        lines.append("static const uint8_t  C6FW_DATA[] = {\n")
        for i in range(0, len(data), 32):
            lines.append(",".join(str(b) for b in data[i:i + 32]) + ",\n")
        lines.append("};\n")
    else:
        lines.append("static const uint8_t  C6FW_DATA[] = {0};\n")
    lines.append("#endif\n")
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("".join(lines))


def read_header():
    t = open(OUT, encoding="utf-8").read()
    ver = re.search(r'C6FW_VERSION\[\] = "([^"]*)"', t).group(1)
    size = int(re.search(r"C6FW_SIZE = (\d+)", t).group(1))
    sha = bytes(int(x, 16) for x in re.search(r"C6FW_SHA256\[32\] = \{([^}]*)\}", t).group(1).split(","))
    body = re.search(r"C6FW_DATA\[\] = \{([^}]*)\}", t).group(1)
    data = bytes(int(x) for x in body.replace("\n", "").split(",") if x.strip() != "")
    return ver, size, sha, data


def check():
    ver, size, sha, data = read_header()
    if size == 0:
        if ver != "" or data != b"\x00":
            sys.exit("c6_fw.h: bos baslik tutarsiz")
        print("c6_fw.h: bos (gomulu C6 yazilimi yok)")
        return
    if len(data) != size:
        sys.exit("c6_fw.h: boyut %d ama %d bayt veri var" % (size, len(data)))
    if hashlib.sha256(data).digest() != sha:
        sys.exit("c6_fw.h: SHA-256 veriyle uyusmuyor")
    if data[0] != 0xE9 or size > SLOT:
        sys.exit("c6_fw.h: veri bir ESP uygulama dosyasina benzemiyor ya da bolume sigmiyor")
    src = source_version()
    print("c6_fw.h: %s, %d bayt, ozet dogru" % (ver, size))
    if ver != src:
        print("UYARI: gomulu surum %s, HamDeckC6 kaynagi %s. Yeni C6 yazilimini derleyip yeniden gomun." % (ver, src))


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    arg = sys.argv[1]
    if arg == "--check":
        check()
        return
    if arg == "--empty":
        write_header("", b"")
        print("c6_fw.h bosaltildi")
        return
    data = open(arg, "rb").read()
    if len(data) < 1024 or data[0] != 0xE9:
        sys.exit("Bu bir ESP uygulama dosyasi degil (ilk bayt 0xE9 olmali): %s" % arg)
    if len(data) > SLOT:
        sys.exit("Dosya %d bayt, bir uygulama bolumune (%d) sigmiyor. merged.bin degil, HamDeckC6.ino.bin gerekir." % (len(data), SLOT))
    if data[12:14] != b"\x0d\x00":
        sys.exit("Bu dosya ESP32-C6 icin derlenmemis (cip kimligi 13 degil): %s" % arg)
    ver = source_version()
    write_header(ver, data)
    check()
    print("Gomuldu: HamDeckC6 %s, %d bayt -> %s" % (ver, len(data), os.path.relpath(OUT, ROOT)))


if __name__ == "__main__":
    main()
