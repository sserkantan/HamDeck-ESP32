#!/bin/sh
# calistir.sh [CIZIM_KLASORU] : simülatörü derler ve bütün denetimleri çalıştırır.
#   Çizim klasörü verilmezse depodaki EVBoard_AirRadar. Çıktı: sim/cikti/run.log, sim/cikti/shots/*.ppm.
#   Son satır "checks passed=N failed=0" olmalı. Derleme hatası varsa eski ikili ÇALIŞTIRILMAZ.
set -e
S=$(cd "$(dirname "$0")" && pwd); R=$(dirname "$S"); C="$S/.cache"; O="$S/cikti"
SK=${1:-$R/EVBoard_AirRadar}
sh "$S/kitaplik.sh" >/dev/null
LGFX_SRC=$(sed -n 1p "$C/yollar.txt"); AJ_SRC=$(sed -n 2p "$C/yollar.txt")
mkdir -p "$O/shots"
python3 "$S/mkfull.py" "$SK" "$O"
rm -f "$O/fullsim.new"
g++ -O1 -w -std=gnu++17 -Uunix -DLGFX_LINUX_FB "-DSIM_DIR=\"$S\"" "-DREPO_DIR=\"$R\"" -I "$S/sahte" -I "$S" -I "$R" -I "$SK" -I "$LGFX_SRC/src" -I "$AJ_SRC/src" \
  "$O/full.cpp" "$C/liblgfx.a" "$C/libambe.a" -lpthread -o "$O/fullsim.new" 2>"$O/build.log" || true
if [ ! -f "$O/fullsim.new" ]; then echo "DERLEME HATASI:"; grep -E "error|undefined" "$O/build.log" | head -20; exit 2; fi
mv "$O/fullsim.new" "$O/fullsim"
cd "$O"
set +e
timeout 295 stdbuf -oL ./fullsim > run.log 2>&1; echo "exit $?"
set -e
grep -c "\[FAIL\]" run.log || true
tail -2 run.log | cut -c1-200
tail -1 run.log | grep -q "failed=0"
