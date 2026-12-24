# mkweb.py : simülatörün full.cpp dosyasından web kaynağını (web.cpp) üretir. Kullanım: python3 mkweb.py KLASOR
#   Denetimler (main) atılır, yerine web_ana.inc gelir. İş parçacıkları emscripten "fiber"larına çevrilir: tarayıcıda ek başlık istemesin.
#   Yapılan her değişiklik bir kez bulunmak zorundadır; sim_impl.inc değişip biri bulunamazsa derleme burada durur.
import os, re, sys
OUT = sys.argv[1]; HERE = os.path.dirname(os.path.abspath(__file__))
t = open(os.path.join(OUT, 'full.cpp'), encoding='utf-8').read()
cut = t.index('\nint main(int argc, char** argv) {')
t = t[:cut] + '\n'

def sub(a, b, n=1):
    global t
    if t.count(a) != n: sys.exit('mkweb.py: %d kez bulundu (beklenen %d): %s' % (t.count(a), n, a[:90]))
    t = t.replace(a, b)

def block(start, end, new):
    global t
    if t.count(start) != 1: sys.exit('mkweb.py: bulunamadi: ' + start[:90])
    i = t.index(start); j = t.index(end, i)
    t = t[:i] + new + t[j:]

sub('#include "src/c6_fw.h"', '#include "c6_fw_web.h"')                     # gömülü C6 yazılımı tarayıcıda gereksiz (370 kB)
sub('#define time(x) sim_time(x)\n', '#include "web_on.h"\n#define time(x) sim_time(x)\n#define localtime_r(t, r) webLocaltime(t, r)\n')
sub(' (c) OpenStreetMap contributors ', ' Natural Earth ', t.count(' (c) OpenStreetMap contributors '))      # web haritası Natural Earth'ten çizilir
# görev düzeni
block('void simTaskWait(', 'void simYield()', 'void simTaskWait(const std::function<bool()>& ready) { SimTask* t = tlsTask; t->ready = ready; t->parked = true; webToMain(t); t->parked = false; t->ready = nullptr; }\n')
block('void simYield()', 'void delay(uint32_t ms) {', '''void simYield() { if (tlsTask) return;
  for (;;) { SimTask* next = nullptr; for (SimTask* t : sim::tasks) if (!t->dead && t->parked && (!t->ready || t->ready())) { next = t; break; }
    if (!next) return; tlsTask = next; webToTask(next); tlsTask = nullptr; } }
''')
block('void vTaskDelete(void* t) {', 'BaseType_t xTaskCreatePinnedToCore', 'void vTaskDelete(void* t) { if (t == nullptr) { tlsTask->dead = true; webToMain(tlsTask); } }\n')
block('BaseType_t xTaskCreatePinnedToCore', '// ---- I2C:', '''BaseType_t xTaskCreatePinnedToCore(void (*fn)(void*), const char* name, uint32_t, void* arg, int, TaskHandle_t* out, int) { SimTask* t = new SimTask(); t->name = name; if (out) *out = t; if (!strcmp(name, "audio")) return 1;
  webTaskNew(t, fn, arg); sim::tasks.push_back(t); return 1; }
''')
# saat: örneklerin günü web_ana.inc'teki WEB_T0
sub('long timeBase = 1788018602 + 7200;', 'long timeBase = WEB_T0;')
t = t.replace('2026-08-29', '2026-12-20'); sub('2026-08-%02d', '2026-12-%02d', 2); sub('26 + i / 8', '17 + i / 8', 2)
t = t.replace(' 061220Z', ' 201420Z').replace('LTAC 061100Z 0612/0712', 'LTAC 201100Z 2012/2112').replace('0614/0618', '2014/2018').replace('0700/0702', '2100/2102')
# servisler
sub('else if (_url.find("tile.openstreetmap") != std::string::npos) { sim::tiles++; _code = 404; }', 'else if (_url.find("tile.openstreetmap") != std::string::npos) { _body = webTile(_url); _code = _body.empty() ? 404 : 200; }')
sub('sim::us += 400000; return _code; }', 'sim::us += 20000; return _code; }')
sub('while (sim::dxcConn && sim::dxcT0 && sim::dxcFeedPos < 7 && sim::us - sim::dxcT0 > (sim::dxcFeedPos + 2) * 1000000ull) sim::dxcRx += std::string(DXC_FEED[sim::dxcFeedPos++]) + "\\r\\n";', 'webDxc();')
sub('strstr(s, "TA6SST\\r\\n")', 'strstr(s, WEB_CALL "\\r\\n")')
sub('"\\r\\nHello TA6SST, this is SIM cluster\\r\\nTA6SST de SIM 06-Dec-2026 1922Z >\\r\\n"', '"\\r\\nHello " WEB_CALL "\\r\\n" WEB_CALL " de DEMO >\\r\\n"')
i = t.index('if (strstr(s, "sh/dx"))'); j = t.index('return strlen(s);', i); t = t[:i] + 'if (strstr(s, "sh/dx")) sim::dxcRx += webDxcHist();\n    ' + t[j:]
i = t.index('while (sim::aprsConn && sim::aprsFeedPos < 3'); j = t.index('return (int)sim::aprsRx.size();', i); t = t[:i] + 'webAprs(); ' + t[j:]
i = t.index('_body = R"J({"ac":['); j = t.index('"total":4})J";', i) + len('"total":4})J";'); t = t[:i] + '_body = webPlanes();' + t[j:]
# DMR: BrandMeister akışı yerine örnek konuşmalar
sub('sim::tlsAttempts++; sim::us += 500000; return false; }', 'if (strstr(host, "brandmeister")) { webDmrOpen(); sws = true; sim::swsConn = true; return true; } return false; }')
sub('int WiFiClientSecure::read(uint8_t*, size_t) { return 0; }', 'int WiFiClientSecure::read(uint8_t* b, size_t n) { size_t k = 0; while (k < n && available() > 0) b[k++] = (uint8_t)read(); return (int)k; }')
ana = open(os.path.join(HERE, 'web_ana.inc'), encoding='utf-8').read()
open(os.path.join(OUT, 'web.cpp'), 'w', encoding='utf-8').write(t + '\n#line 1 "web_ana.inc"\n' + ana)
