#!/bin/sh
# kitaplik.sh : simülatörün gereksindiği kitaplıkları indirir ve derler (bir kez; sonuç sim/.cache altında kalır).
#   LovyanGFX 1.3.1 ve ArduinoJson 7.4.3 GitHub'dan (sketch.yaml'daki sürümler), AMBE çözücü depodaki src/ambe'den.
#   Hazır kaynak varsa: LGFX_SRC=/yol/LovyanGFX AJ_SRC=/yol/ArduinoJson sh sim/kitaplik.sh
set -e
S=$(cd "$(dirname "$0")" && pwd); R=$(dirname "$S"); C="$S/.cache"
mkdir -p "$C"
if [ -z "$LGFX_SRC" ]; then
  LGFX_SRC="$C/LovyanGFX"
  [ -d "$LGFX_SRC/src" ] || git clone -q --depth 1 --branch 1.3.1 https://github.com/lovyan03/LovyanGFX "$LGFX_SRC"
fi
if [ -z "$AJ_SRC" ]; then
  AJ_SRC="$C/ArduinoJson"
  [ -d "$AJ_SRC/src" ] || git clone -q --depth 1 --branch v7.4.3 https://github.com/bblanchon/ArduinoJson "$AJ_SRC"
fi
printf '%s\n%s\n' "$LGFX_SRC" "$AJ_SRC" > "$C/yollar.txt"
if [ ! -f "$C/liblgfx.a" ]; then
  O="$C/lgfx_o"; rm -rf "$O"; mkdir -p "$O"
  for f in LGFXBase lgfx_fonts lgfx_v1 lgfx_v1_panel lgfx_v1_platforms lgfx_v1_touch; do
    g++ -c -O1 -w -std=gnu++17 -Uunix -DLGFX_LINUX_FB -I "$LGFX_SRC/src" "$LGFX_SRC/src/lgfx/v1/$f.cpp" -o "$O/$f.o"
  done
  for f in lgfx_miniz lgfx_pngle lgfx_qoi lgfx_qrcode lgfx_tjpgd; do
    gcc -c -O1 -w -Uunix -DLGFX_LINUX_FB -I "$LGFX_SRC/src" "$LGFX_SRC/src/lgfx/utility/$f.c" -o "$O/$f.o"
  done
  # Büyük Asya yazı tipleri (efont) derlenmez: yalnızca adları tanımlanır, çizim kullanmıyor
  nm "$O"/*.o | awk 'NF==3 && $3 ~ /^lgfx_/ {print $3}' | sort -u > "$O/var.txt"
  nm "$O"/*.o | awk '$1=="U" && $2 ~ /^lgfx_/ {print $2}' | sort -u | comm -23 - "$O/var.txt" | awk '{print "const unsigned char " $1 "[4] = {0};"}' > "$O/fonts_stub.c"
  gcc -c -w "$O/fonts_stub.c" -o "$O/fonts_stub.o"
  ar rcs "$C/liblgfx.a" "$O"/*.o
fi
if [ ! -f "$C/libambe.a" ]; then
  O="$C/ambe_o"; rm -rf "$O"; mkdir -p "$O"; A="$R/EVBoard_AirRadar/src/ambe"
  for f in "$A"/*.c; do gcc -c -O1 -w -I "$A" "$f" -o "$O/$(basename "$f").o"; done
  for f in "$A"/*.cpp; do g++ -c -O1 -w -std=gnu++17 -I "$A" -I "$S/sahte" "$f" -o "$O/$(basename "$f").o"; done
  ar rcs "$C/libambe.a" "$O"/*.o
fi
echo "kitapliklar hazir: $C"
