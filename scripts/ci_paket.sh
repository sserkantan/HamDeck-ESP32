#!/bin/sh
# ci_paket.sh DERLEME_KLASORU CIKTI_KLASORU AD SURUM
# GitHub Actions'ın yükleyeceği paketi hazırlar: uygulama dosyası ve boot_app0 (adlarında yazılacakları adresle), YUKLEME.txt.
# boot_app0 (0xe000) kartı birinci uygulama bölümünden başlatır: kart daha önce web panelinden ya da bağlantıdan
# güncellendiyse ikinci bölümden açılıyor olabilir ve 0x10000'e yazılan yeni uygulama hiç çalışmaz. Ayarlara dokunmaz.
# Birleşik (merged / factory) dosya, bootloader ve bölüm tablosu pakete GİRMEZ: birleşik dosya 0x0'a yazılır ve
# 0x9000'deki ayarları (NVS) siler; ESP32-S3 ve C6'da bootloader'ın adresi de 0x0'dır (AGENTS.md, kural 2026-12-18).
set -e
B=$1; O=$2; AD=$3; V=$4
echo "--- derleme klasorundeki dosyalar ($B):"; ls -l "$B"
APP=$(ls "$B"/*.ino.bin)
[ "$(echo "$APP" | wc -l)" = 1 ] || { echo "HATA: tek bir .ino.bin bekleniyordu"; exit 1; }
rm -rf "$O" && mkdir -p "$O"
F="$AD-v$V-uygulama-0x10000.bin"
cp "$APP" "$O/$F"
BA=$(find "$HOME/.arduino15" -path "*/tools/partitions/boot_app0.bin" 2>/dev/null | head -1)   # profil derlemesinde çekirdek .arduino15/internal altındadır
[ -n "$BA" ] || { echo "HATA: boot_app0.bin bulunamadi"; exit 1; }
G="boot_app0-0xe000.bin"
cp "$BA" "$O/$G"
# metin kabukta degil Python'da doldurulur: dash, here-document icindeki Turkce harfleri bozuyor
python3 - "$O/YUKLEME.txt" "$AD" "$V" "$F" "$G" <<'PY'
import sys, os
t = open(os.path.join("scripts", "YUKLEME.sablon.txt"), encoding="utf-8").read()
open(sys.argv[1], "w", encoding="utf-8").write(t.format(ad=sys.argv[2], v=sys.argv[3], f=sys.argv[4], g=sys.argv[5]))
PY
echo "--- paket ($O):"; ls -l "$O"
if ls "$O" | grep -qi "merged\|factory\|bootloader\|partitions"; then echo "HATA: pakette birlesik / bootloader / bolum dosyasi var"; exit 1; fi
[ "$(ls "$O" | wc -l)" = 3 ] || { echo "HATA: pakette tam uc dosya olmali"; exit 1; }
