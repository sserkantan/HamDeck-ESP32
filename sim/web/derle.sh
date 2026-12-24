#!/bin/sh
# derle.sh : web simülatörünü derler ve site/web/ içine koyar (airradar.mjs, airradar.wasm).
#   Gereken: emscripten (denenen 4.0.23); em++ yolda olmalı ya da EMXX=/yol/em++ verilmeli. İlk derleme birkaç dakika sürer, sonrakiler kısadır.
set -e
W=$(cd "$(dirname "$0")" && pwd); S=$(dirname "$W"); R=$(dirname "$S"); C="$S/.cache"; O="$C/web"; SK="$R/EVBoard_AirRadar"
EMXX=${EMXX:-em++}; EMCC=$(dirname "$EMXX")/emcc; [ "$EMXX" = em++ ] && EMCC=emcc
EMAR=$(echo "$EMCC" | sed 's/emcc$/emar/')
sh "$S/kitaplik.sh" >/dev/null
L=$(sed -n 1p "$C/yollar.txt"); AJ=$(sed -n 2p "$C/yollar.txt")
mkdir -p "$O/o"
if [ ! -f "$O/lib.a" ]; then
  rm -f "$O"/o/*.o; P=
  for f in LGFXBase lgfx_fonts lgfx_v1 lgfx_v1_panel lgfx_v1_platforms lgfx_v1_touch; do
    "$EMXX" -c -O2 -w -std=gnu++17 -Uunix -D__linux__ -DLGFX_LINUX_FB -I "$W/sahte" -I "$L/src" "$L/src/lgfx/v1/$f.cpp" -o "$O/o/$f.o" & P="$P $!"; done
  for p in $P; do wait "$p"; done
  for f in lgfx_miniz lgfx_pngle lgfx_qoi lgfx_qrcode lgfx_tjpgd; do "$EMCC" -c -O2 -w -Uunix -D__linux__ -DLGFX_LINUX_FB -I "$W/sahte" -I "$L/src" "$L/src/lgfx/utility/$f.c" -o "$O/o/$f.o"; done
  "$EMCC" -c -w "$C/lgfx_o/fonts_stub.c" -o "$O/o/fonts_stub.o"
  for f in "$SK"/src/ambe/*.c; do "$EMCC" -c -O2 -w -I "$SK/src/ambe" "$f" -o "$O/o/$(basename "$f").o"; done
  for f in "$SK"/src/ambe/*.cpp; do "$EMXX" -c -O2 -w -std=gnu++17 -I "$SK/src/ambe" -I "$S/sahte" "$f" -o "$O/o/$(basename "$f").o"; done
  "$EMAR" rcs "$O/lib.a" "$O"/o/*.o
fi
python3 "$S/mkfull.py" "$SK" "$O"
python3 "$W/mkweb.py" "$O"
python3 "$W/ornek_uret.py" "$O/ornek"
"$EMXX" -c -O2 -w -std=gnu++17 -Uunix -D__linux__ -DLGFX_LINUX_FB -I "$W/sahte" '-DSIM_DIR="/ornek"' '-DREPO_DIR="/ornek"' -I "$S/sahte" -I "$W" -I "$S" -I "$R" -I "$SK" -I "$L/src" -I "$AJ/src" "$O/web.cpp" -o "$O/web.o"
"$EMXX" -O2 "$O/web.o" "$O/lib.a" -o "$O/airradar.mjs" -sMODULARIZE -sEXPORT_ES6 -sENVIRONMENT=web,worker,node -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=67108864 -sSTACK_SIZE=1048576 \
  -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 -sEXPORTED_RUNTIME_METHODS=UTF8ToString,HEAPU8 -sFORCE_FILESYSTEM --embed-file "$O/ornek@/ornek"
mkdir -p "$R/site/web"; cp "$O/airradar.mjs" "$O/airradar.wasm" "$R/site/web/"
ls -l "$R/site/web/airradar.wasm" | awk '{print "airradar.wasm: " $5 " bayt"}'
