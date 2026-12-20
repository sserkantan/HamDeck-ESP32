# full.cpp üretir: simülatör girişi + çizim (ekran sınıfı bellekteki bir tuvalle değiştirilir) + sim_impl.inc (sahte servisler ve denetimler).
# Kullanım: python3 mkfull.py CIZIM_KLASORU CIKTI_KLASORU
import re, os, sys, subprocess
SK, OUT = sys.argv[1], sys.argv[2]
HERE = os.path.dirname(os.path.abspath(__file__))
# Arduino gibi: ana .ino, ardından öteki .ino dosyaları ada göre sıralı, tek dosyada birleştirilir
main = 'EVBoard_AirRadar.ino'
tabs = sorted(f for f in os.listdir(SK) if f.endswith('.ino') and f != main)
src = ''.join(open(os.path.join(SK, f), encoding='utf-8').read().rstrip('\n') + '\n' for f in [main] + tabs)
src = src.replace('#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>', '').replace('#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>', '')
i = src.index('class LGFX_EVBoard : public lgfx::LGFX_Device {'); j = src.index('\n};', i) + 3
lines_removed = src[i:j].count('\n')
src = src[:i] + 'struct LGFX_EVBoard : public LGFX_Sprite { void configure(int, int) {} bool init() { setColorDepth(16); return createSprite(480, 480) != nullptr; } static inline void (*textHook)(LGFX_Sprite*, const char*, int, int) = nullptr; using LGFX_Sprite::drawString; size_t drawString(const char* s, int32_t x, int32_t y) { if (textHook) textHook(this, s, x, y); return LGFX_Sprite::drawString(s, x, y); } };' + '\n' * lines_removed + src[j:]
open(os.path.join(OUT, 'tmp.ino'), 'w', encoding='utf-8').write(src)
subprocess.run([sys.executable, os.path.join(HERE, 'mk_sketch_cpp.py'), os.path.join(OUT, 'tmp.ino'), os.path.join(OUT, 'tmp.cpp')], check=True, capture_output=True)   # Arduino derlemesiyle aynı otomatik prototipler
src = open(os.path.join(OUT, 'tmp.cpp'), encoding='utf-8').read().replace('#include <Arduino.h>\n', '', 1).replace('"sketch.ino"', '"EVBoard_AirRadar.ino"')
open(os.path.join(OUT, 'full.cpp'), 'w', encoding='utf-8').write('#include "Arduino.h"\n#define time(x) sim_time(x)\n#define settimeofday(tv, tz) sim_settimeofday(tv)\n' + src + '\n#line 1 "sim_impl.inc"\n' + open(os.path.join(HERE, 'sim_impl.inc'), encoding='utf-8').read())
