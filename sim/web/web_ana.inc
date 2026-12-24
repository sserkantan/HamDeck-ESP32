// web_ana.inc : web simülatörünün tarayıcı tarafı. mkweb.py bunu sim_impl.inc'in sahte servislerinin ardına ekler (denetimlerin yerine).
// Tarayıcı (site/web/sim-worker.mjs) web_init, web_step(ms), web_touch, web_boot, web_home, web_pixels, web_view, web_sample_count çağırır.
// Gösterilen çağrı işaretleri, mesajlar ve uçaklar uydurmadır; ağ bağlantısı yoktur.
#include <emscripten.h>
#include <emscripten/fiber.h>

// ---- görevler: her biri bir fiber; aynı anda yalnızca biri çalışır (sim_impl.inc'teki düzenin aynısı)
struct WebFiber { emscripten_fiber_t f; void (*fn)(void*); void* arg; };
static std::map<SimTask*, WebFiber*> webFibers;
static emscripten_fiber_t webMain;
static char webMainStack[65536];
static void webFiberRun(void* p) { WebFiber* w = (WebFiber*)p; w->fn(w->arg); vTaskDelete(nullptr); }
void webTaskNew(SimTask* t, void (*fn)(void*), void* arg) {
  const size_t C = 256 * 1024, A = 64 * 1024;
  WebFiber* w = new WebFiber(); w->fn = fn; w->arg = arg; webFibers[t] = w;
  emscripten_fiber_init(&w->f, webFiberRun, w, aligned_alloc(16, C), C, aligned_alloc(16, A), A);
}
void webToTask(SimTask* t) { emscripten_fiber_swap(&webMain, &webFibers[t]->f); }
void webToMain(SimTask* t) { emscripten_fiber_swap(&webFibers[t]->f, &webMain); }

// ---- yerel saat: emscripten TZ değişkenine bakmaz, tarayıcının saat dilimini verir; burada cihazın seçtiği dilim uygulanır ("<+03>-3")
#undef localtime_r
struct tm* webLocaltime(const time_t* t, struct tm* r) {
  const char* z = getenv("TZ"); long off = 0;
  if (z) {
    if (*z == '<') { while (*z && *z != '>') z++; if (*z) z++; } else while (isalpha((unsigned char)*z)) z++;
    int h = 0, m = 0; const bool neg = *z == '-'; if (*z == '-' || *z == '+') z++;
    if (sscanf(z, "%d:%d", &h, &m) >= 1) off = (neg ? 1 : -1) * (h * 3600L + m * 60L);
  }
  const time_t u = *t + off; return gmtime_r(&u, r);
}

UpdateClass Update;                                        // (denetimlerde main'den sonra tanımlı)
static std::string webFile(const char* name) { std::ifstream in(std::string(SIM_DIR "/veri/") + name, std::ios::binary); std::stringstream ss; ss << in.rdbuf(); return ss.str(); }
static double webSec() { return sim::us / 1e6; }
static uint32_t webUnix() { return (uint32_t)sim_time(nullptr); }

// ---- harita karosu: Natural Earth çizgilerinden 256 x 256, 4 bit paletli PNG (cihazın kendi PNG yolu çözer)
struct WebLine { uint8_t kind; std::vector<std::pair<float, float>> p; float x0, x1, y0, y1; };      // p: dünya oranı (0..1), mercator
static std::vector<WebLine> webLines;
static void webMapLoad() {
  const std::string d = webFile("harita.bin");
  for (size_t i = 0; i + 5 <= d.size();) {
    WebLine l; uint32_t n; l.kind = (uint8_t)d[i]; memcpy(&n, &d[i + 1], 4); i += 5; l.x0 = l.y0 = 2; l.x1 = l.y1 = -1;
    for (uint32_t k = 0; k < n && i + 8 <= d.size(); k++, i += 8) {
      int32_t v[2]; memcpy(v, &d[i], 8); const double la = v[1] / 1e5 * M_PI / 180;
      const float x = (float)((v[0] / 1e5 + 180) / 360), y = (float)((1 - log(tan(la) + 1 / cos(la)) / M_PI) / 2);
      l.p.push_back({x, y}); l.x0 = std::min(l.x0, x); l.x1 = std::max(l.x1, x); l.y0 = std::min(l.y0, y); l.y1 = std::max(l.y1, y);
    }
    webLines.push_back(l);
  }
}
static uint32_t webCrc(const std::string& s) { uint32_t c = ~0u; for (unsigned char ch : s) { c ^= ch; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; } return ~c; }
static std::string webBe(uint32_t v) { const char b[4] = {(char)(v >> 24), (char)(v >> 16), (char)(v >> 8), (char)v}; return std::string(b, 4); }
static std::string webChunk(const std::string& type, const std::string& d) { return webBe((uint32_t)d.size()) + type + d + webBe(webCrc(type + d)); }
std::string webTile(const std::string& url) {
  int z = 0, tx = 0, ty = 0; const size_t at = url.find(".org/");
  if (at == std::string::npos || sscanf(url.c_str() + at + 5, "%d/%d/%d", &z, &tx, &ty) != 3 || z < 0 || z > 19) return "";
  static uint8_t px[256][256]; memset(px, 0, sizeof(px));
  const double s = 256.0 * (double)(1L << z), ox = tx * 256.0, oy = ty * 256.0;
  for (int kind = 0; kind < 2; kind++) {                  // 0 kara, 1 göl: tek-çift kuralı
    std::vector<float> cut[256];
    for (const WebLine& l : webLines) {
      if (l.kind != kind || l.y1 * s < oy || l.y0 * s > oy + 256) continue;
      for (size_t i = 0, j = l.p.size() - 1; i < l.p.size(); j = i++) {
        double xa = l.p[j].first * s - ox, ya = l.p[j].second * s - oy, xb = l.p[i].first * s - ox, yb = l.p[i].second * s - oy;
        if (ya > yb) { std::swap(xa, xb); std::swap(ya, yb); }
        for (int y = std::max(0, (int)ceil(ya - 0.5)); y < 256 && y + 0.5 < yb; y++) cut[y].push_back((float)(xa + (y + 0.5 - ya) / (yb - ya) * (xb - xa)));
      }
    }
    for (int y = 0; y < 256; y++) {
      std::sort(cut[y].begin(), cut[y].end());
      for (size_t k = 0; k + 1 < cut[y].size(); k += 2) for (int x = std::max(0, (int)ceil(cut[y][k] - 0.5f)); x < 256 && x + 0.5f < cut[y][k + 1]; x++) px[y][x] = kind == 0 ? 1 : 0;
    }
  }
  for (const WebLine& l : webLines) {                     // 2: ülke sınırı
    if (l.kind != 2 || l.y1 * s < oy || l.y0 * s > oy + 256 || l.x1 * s < ox || l.x0 * s > ox + 256) continue;
    for (size_t i = 1; i < l.p.size(); i++) {
      const double xa = l.p[i - 1].first * s - ox, ya = l.p[i - 1].second * s - oy, xb = l.p[i].first * s - ox, yb = l.p[i].second * s - oy;
      if (std::max(xa, xb) < 0 || std::min(xa, xb) > 256 || std::max(ya, yb) < 0 || std::min(ya, yb) > 256) continue;
      const int n = 1 + (int)std::max(fabs(xb - xa), fabs(yb - ya));
      for (int k = 0; k <= n; k++) { const int x = (int)(xa + (xb - xa) * k / n), y = (int)(ya + (yb - ya) * k / n); if (x >= 0 && x < 256 && y >= 0 && y < 256) px[y][x] = 2; }
    }
  }
  std::string raw; raw.reserve(129 * 256);
  for (int y = 0; y < 256; y++) { raw += '\0'; for (int x = 0; x < 256; x += 2) raw += (char)(px[y][x] << 4 | px[y][x + 1]); }
  uint32_t a = 1, b = 0; for (unsigned char c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
  std::string zs("\x78\x01\x01", 3); const uint16_t n = (uint16_t)raw.size(); zs += (char)n; zs += (char)(n >> 8); zs += (char)~n; zs += (char)(~n >> 8); zs += raw + webBe(b << 16 | a);      // sıkıştırılmamış tek blok
  return std::string("\x89PNG\r\n\x1a\n", 8) + webChunk("IHDR", webBe(256) + webBe(256) + std::string("\x04\x03\x00\x00\x00", 5)) + webChunk("PLTE", std::string("\xaa\xd3\xdf\xf2\xef\xe9\xa0\x80\xa8", 9)) + webChunk("IDAT", zs) + webChunk("IEND", "");
}

// ---- uçaklar: kendi yönlerinde uçar, alandan çıkınca başa döner
std::string webPlanes() {
  struct P { const char *hex, *flight, *reg, *type, *desc; double lat, lon, kt, trk; int alt; };
  static const P A[] = {{"4b0001", "DEMO1", "TC-AAA", "A21N", "AIRBUS A-321neo", 41.12, 28.08, 274, 84, 9225}, {"4b0002", "DEMO2", "TC-BBB", "B738", "BOEING 737-800", 40.59, 29.45, 330, 300, 13375}, {"4b0003", "DEMO3", "TC-CCC", "B77W", "BOEING 777-300ER", 41.60, 28.38, 470, 135, 34975},
    {"4b0004", "DEMO4", "TC-DDD", "A333", "AIRBUS A-330-300", 40.70, 28.30, 415, 40, 31000}, {"4b0005", "DEMO5", "TC-EEE", "C172", "CESSNA 172", 41.05, 28.70, 95, 200, 2400}, {"4b0006", "DEMO6", "TC-HHH", "H60", "SIKORSKY S-70", 41.15, 29.20, 120, 265, 1500}};
  std::string o = "{\"ac\":["; char b[420];
  for (size_t i = 0; i < sizeof(A) / sizeof(A[0]); i++) {
    const P& p = A[i]; const double nm = fmod(p.kt * webSec() / 3600, 70.0), r = p.trk * M_PI / 180;
    snprintf(b, sizeof(b), "%s{\"hex\":\"%s\",\"flight\":\"%-8s\",\"r\":\"%s\",\"t\":\"%s\",\"desc\":\"%s\",\"alt_baro\":%d,\"gs\":%.1f,\"track\":%.1f,\"lat\":%.6f,\"lon\":%.6f,\"seen_pos\":0.3,\"seen\":0.2,\"category\":\"%s\",\"squawk\":\"%d\"}", i ? "," : "", p.hex, p.flight, p.reg, p.type, p.desc, p.alt, p.kt, p.trk,
             p.lat + nm / 60 * cos(r), p.lon + nm / 60 * sin(r) / cos(p.lat * M_PI / 180), i == 5 ? "A7" : i == 4 ? "A1" : "A3", 2000 + (int)i);
    o += b;
  }
  return o + "],\"msg\":\"No error\",\"total\":6}";
}

// ---- APRS-IS akışı
void webAprs() {
  static uint64_t t0 = 0; static int n = 0; if (!sim::aprsConn) return;
  if (t0 != sim::aprsT0) { t0 = sim::aprsT0; n = 0; }
  while (sim::us - sim::aprsT0 > (n < 12 ? n * 250000ull + 300000ull : (n - 9) * 2500000ull)) {
    char b[200] = ""; auto pos = [](double la, double lo, char tab, char sym) { char q[40]; snprintf(q, sizeof(q), "!%02d%05.2fN%c%03d%05.2fE%c", (int)la, (la - (int)la) * 60, tab, (int)lo, (lo - (int)lo) * 60, sym); return std::string(q); };
    const double w = webSec() / 240; const int k = n < 12 ? n : 8 + n % 4;
    switch (k) {
      case 0: snprintf(b, sizeof(b), "TA1HOME>APRS,TCPIP*,qAC,DEMO:%sQTH", pos(41.08, 28.7533, '/', '-').c_str()); break;
      case 1: snprintf(b, sizeof(b), "N0WX>APRS,TCPIP*,qAC,DEMO:%s180/005g010t045r000p000P000h85b10132 WX", pos(40.9222, 29.3358, '/', '_').c_str()); break;
      case 2: snprintf(b, sizeof(b), "N0DIGI>APRS,qAR,N0IGAT:%sPHG5130 Demo digipeater", pos(41.12, 29.12, '/', '#').c_str()); break;
      case 3: snprintf(b, sizeof(b), "N0IGAT>APRS,TCPIP*,qAC,DEMO:%sDemo iGate", pos(40.98, 28.92, '/', '&').c_str()); break;
      case 4: snprintf(b, sizeof(b), "N0SEA-8>APRS,TCPIP*,qAC,DEMO:%s090/006Demo tekne", pos(40.85, 28.85, '/', 's').c_str()); break;
      case 5: snprintf(b, sizeof(b), "N0DEMO-9>APRS,TCPIP*,qAC,DEMO::%-9s:Merhaba, bu bir ornek mesaj{01", WEB_CALL); break;
      case 6: snprintf(b, sizeof(b), "N0FAR>APRS,TCPIP*,qAC,DEMO:%s", pos(40.40, 29.05, '/', '-').c_str()); break;
      case 7: snprintf(b, sizeof(b), "N0BIKE-7>APRS,N0DIGI*,qAR,N0IGAT:%s", pos(41.03, 29.02, '/', '[').c_str()); break;
      default: { const double p = w + (k - 8) * 1.6, la = 40.98 + 0.05 * k - 0.38 + 0.06 * sin(p), lo = 28.75 + 0.13 * (k - 8) + 0.10 * cos(p); const int crs = ((int)(atan2(-0.10 * sin(p) * 0.755, 0.06 * cos(p)) * 180 / M_PI) + 360) % 360;
        snprintf(b, sizeof(b), "N0CAR-%d>APRS,N0DIGI*,qAR,N0IGAT:%s%03d/036Demo mobil", k, pos(la, lo, '/', '>').c_str(), crs); }
    }
    sim::aprsRx += std::string(b) + "\r\n"; n++;
  }
}

// ---- DX kümesi: saat, simülasyonun o anki saatidir
struct WebSpot { const char *by, *khz, *dx, *text; };
static const WebSpot WEB_SPOT[] = {{"SP5XYZ-#", "14025.0", "JA1ABC", "CW 25 dB 28 WPM CQ"}, {"DL1AAA", "18100.0", "VK2DEF", "FT8 -12 dB"}, {"TA1ABC", "7074.0", "TA2XYZ", "FT8 nice signal"}, {"G4ABC", "50313.0", "ZS6XYZ", "FT8 TEP"}, {"OH2ABC-#", "3510.2", "EA8ZZZ", "CW 12 dB 22 WPM CQ"}, {"K1ABC", "14250.0", "VP8ABC", "SSB"},
  {"IK2AAA", "21074.0", "PY2XYZ", "FT8 -08 dB"}, {"SP5XYZ-#", "7020.0", "UA9ABC", "CW 18 dB 25 WPM CQ"}, {"DL1AAA", "28450.0", "ZL1XYZ", "SSB 59"}, {"TA3AAA", "3750.0", "TA4BBB", "SSB"}, {"G4ABC", "10116.0", "OX3XYZ", "CW"}, {"IK2AAA", "24915.0", "HS0ABC", "FT8"}};
static const int WEB_SPOTS = sizeof(WEB_SPOT) / sizeof(WEB_SPOT[0]);
void webDxc() {
  while (sim::dxcConn && sim::dxcT0 && sim::us - sim::dxcT0 > (sim::dxcFeedPos < 6 ? (sim::dxcFeedPos + 1) * 700000ull : (sim::dxcFeedPos - 5) * 9000000ull)) {
    const WebSpot& s = WEB_SPOT[sim::dxcFeedPos++ % WEB_SPOTS]; const time_t t = webUnix(); struct tm g; gmtime_r(&t, &g);
    char b[120], de[16]; snprintf(de, sizeof(de), "%s:", s.by); snprintf(b, sizeof(b), "DX de %-10s%8s  %-13s%-31s%02d%02dZ\r\n", de, s.khz, s.dx, s.text, g.tm_hour, g.tm_min); sim::dxcRx += b;
  }
}
std::string webDxcHist() {
  std::string o; for (int i = 0; i < 4; i++) { const WebSpot& s = WEB_SPOT[6 + i]; const time_t t = webUnix() - 240 * (i + 1); struct tm g; gmtime_r(&t, &g); char b[120], d[16]; strftime(d, sizeof(d), "%b-%Y", &g);
    snprintf(b, sizeof(b), "%9s  %-12s%2d-%s %02d%02dZ  %-30s<%s>\r\n", s.khz, s.dx, g.tm_mday, d, g.tm_hour, g.tm_min, s.text, s.by); o += b; }
  return o;
}

// ---- DMR: BrandMeister'ın "Last Heard" akışına benzeyen örnek konuşmalar
static uint64_t webDmrNext = 0; static int webDmrN = 0; static uint32_t webDmrStart = 0; static bool webDmrOn = false;
static void webDmrText(const std::string& s) { std::string f = "\x81"; if (s.size() < 126) f += (char)s.size(); else { f += (char)126; f += (char)(s.size() >> 8); f += (char)s.size(); } sim::swsRx += f + s; }
void webDmrOpen() { sim::swsRx.clear(); sim::swsTx.clear(); sim::swsRaw.clear(); webDmrOn = true; webDmrNext = 0; webDmrN = 0; }
static void webDmr() {
  if (!webDmrOn || appMode != MODE_DMR || dmrState != DMR_ONLINE || sim::us < webDmrNext) return;
  if (webDmrNext == 0) { webDmrText("0{\"sid\":\"demo\"}"); webDmrText("40{\"sid\":\"demo\"}"); webDmrNext = sim::us + 500000; return; }
  static const struct { uint32_t id; const char *call, *name; uint32_t tg; const char* tgn; } C[] = {{2860001, "TA1ABC", "Ornek 1", 286, "Turkey"}, {2860002, "TA2XYZ", "Ornek 2", 28642, "TR Local"}, {2860003, "TA3AAA", "Ornek 3", 286, "Turkey"}, {2620001, "DL1AAA", "Beispiel", 286, "Turkey"}, {2860004, "TA4BBB", "Ornek 4", 28634, "TR Istanbul"}, {2860005, "TA7BBB", "Ornek 5", 286, "Turkey"}};
  auto send = [&](int i, uint32_t a, uint32_t b) { char q[600]; snprintf(q, sizeof(q), "42[\"mqtt\",{\"topic\":\"LH\",\"payload\":\"{\\\"DestinationID\\\":%u,\\\"SessionID\\\":\\\"demo-%d\\\",\\\"Event\\\":\\\"Session-%s\\\",\\\"CallTypes\\\":[\\\"Group\\\",\\\"Voice\\\"],\\\"SourceID\\\":%u,\\\"SourceCall\\\":\\\"%s\\\",\\\"SourceName\\\":\\\"%s\\\",\\\"DestinationName\\\":\\\"%s\\\",\\\"Start\\\":%u,\\\"Stop\\\":%u}\"}]",
      C[i % 6].tg, i, b ? "Stop" : "Start", C[i % 6].id, C[i % 6].call, C[i % 6].name, C[i % 6].tgn, a, b); webDmrText(q); };
  if (webDmrN == 0) { for (int i = 0; i < 5; i++) send(i, webUnix() - 300 + i * 55, webUnix() - 300 + i * 55 + 9 + i * 5); webDmrN = 10; webDmrNext = sim::us + 1000000; return; }      // önceki konuşmalar
  if (webDmrStart == 0) { webDmrStart = webUnix(); send(webDmrN / 2, webDmrStart, 0); webDmrNext = sim::us + 7000000; }
  else { send(webDmrN / 2, webDmrStart, webUnix()); webDmrStart = 0; webDmrN += 2; webDmrNext = sim::us + 6000000; }
}

// ---- MESH: abone olununca gelen paketler (şifresiz protobuf)
static std::string webMesh() {
  auto vi = [](uint64_t v) { std::string o; do { uint8_t c = v & 127; v >>= 7; if (v) c |= 128; o += (char)c; } while (v); return o; };
  auto fv = [&](int n, uint64_t v) { return vi((uint64_t)n << 3) + vi(v); }; auto fb = [&](int n, const std::string& b) { return vi(((uint64_t)n << 3) | 2) + vi(b.size()) + b; };
  auto f32 = [&](int n, uint32_t v) { return vi(((uint64_t)n << 3) | 5) + std::string((const char*)&v, 4); }; auto ff = [&](int n, float f) { uint32_t u; memcpy(&u, &f, 4); return f32(n, u); };
  static uint32_t id = 100;
  auto env = [&](uint32_t from, int port, const std::string& pay) { const std::string gw = "!0000d3a0", topic = std::string(meshRoot) + "/2/e/" + meshChan + "/" + gw, pkt = f32(1, from) + f32(2, 0xffffffffu) + fb(4, fv(1, port) + fb(2, pay)) + f32(6, ++id) + ff(8, 6.5f) + fv(9, 3) + fv(12, (uint64_t)(int64_t)-97), pl = fb(1, pkt) + fb(2, meshChan) + fb(3, gw);
    const std::string v = std::string(1, (char)(topic.size() >> 8)) + (char)topic.size() + topic + pl; return std::string("\x30") + vi(v.size()) + v; };
  static const struct { uint32_t id; const char *lng, *shrt; double la, lo; int bat; const char* text; } N[] = {{0x0000d001, "İstanbul Örnek", "IST", 41.02, 28.95, 92, "Merhaba, İstanbul'dan 73!"}, {0x0000d002, "Kocaeli Örnek", "KOC", 40.77, 29.92, 78, "Kocaeli örnek düğümü çalışıyor."}, {0x0000d003, "Bursa Örnek", "BUR", 40.19, 29.06, 64, "Uludağ'dan sinyal çok iyi."}, {0x0000d004, "Yalova Örnek", "YAL", 40.65, 29.27, 55, nullptr}};
  std::string o; for (auto& n : N) { char h[12]; snprintf(h, sizeof(h), "!%08x", (unsigned)n.id); o += env(n.id, 4, fb(1, h) + fb(2, n.lng) + fb(3, n.shrt) + fv(5, 43)); o += env(n.id, 3, f32(1, (uint32_t)(int32_t)(n.la * 1e7)) + f32(2, (uint32_t)(int32_t)(n.lo * 1e7)) + fv(3, 120));
    o += env(n.id, 67, f32(1, webUnix()) + fb(2, fv(1, n.bat) + ff(2, 4.02f) + ff(3, 5.5f))); }
  for (auto& n : N) if (n.text) o += env(n.id, 1, n.text);
  return o;
}

// ---- yardımcı kart (C6): gerçek C6 kodu; bağlı telsizde arada bir konuşma, GPS'te sabit konum
static C6Core webC6; static std::string webToS3, webFromS3; static uint32_t webMicLast = 0, webMicOwed = 0; static double webMicPh = 0;
static void webC6Begin() {
  Serial2.in = &webToS3; Serial2.out = &webFromS3; webC6.fwVersion = "0.7.0"; webC6.boardName = "ESP32-C6-DevKitC-1";
  webC6.write = [](const uint8_t* d, size_t n, void*) { webToS3.append((const char*)d, n); };
  webC6.micStart = [](void*) { webMicLast = millis(); webMicOwed = 0; return true; }; webC6.micStop = [](void*) {};
  webC6.micRead = [](int16_t* out, int maxN, void*) { const uint32_t now = millis(); webMicOwed = std::min<uint32_t>(webMicOwed + (now - webMicLast) * 16, 3200); webMicLast = now; int n = 0; const double s = fmod(webSec(), 24);
    const double amp = s > 4 && s < 11 ? 3500 * (0.55 + 0.45 * sin(webSec() * 11)) : 60; while (n < maxN && webMicOwed > 0) { out[n++] = (int16_t)(amp * sin(webMicPh)); webMicPh += 2 * M_PI * (420 + 90 * sin(webSec() * 5)) / 16000; webMicOwed--; } return n; };
  webC6.radioSet = [](uint8_t, bool, void*) { return true; }; webC6.txWrite = [](const int16_t*, int n, void*) { return n; }; webC6.gpsSetBaud = [](uint32_t, void*) {};
  webC6.begin(millis()); webC6.gpsOpen(millis());
}
static void webC6Tick() {
  static uint32_t gpsMs = 0;
  if (millis() - gpsMs >= 1000) { gpsMs = millis(); const time_t t = webUnix(); struct tm g; gmtime_r(&t, &g); char b[100], ln[120];
    auto nmea = [&](const char* s) { uint8_t x = 0; for (const char* c = s; *c; c++) x ^= (uint8_t)*c; snprintf(ln, sizeof(ln), "$%s*%02X\r\n", s, x); for (const char* c = ln; *c; c++) webC6.gpsByte((uint8_t)*c, millis()); };
    snprintf(b, sizeof(b), "GNRMC,%02d%02d%02d.00,A,4100.4800,N,02858.6800,E,0.0,,%02d%02d%02d,,,A", g.tm_hour, g.tm_min, g.tm_sec, g.tm_mday, g.tm_mon + 1, g.tm_year % 100); nmea(b);
    snprintf(b, sizeof(b), "GNGGA,%02d%02d%02d.00,4100.4800,N,02858.6800,E,1,08,0.9,98.0,M,30.0,M,,", g.tm_hour, g.tm_min, g.tm_sec); nmea(b);
    nmea("GPGSV,2,1,08,02,65,120,42,05,48,210,39,12,30,060,35,15,22,300,31"); nmea("GPGSV,2,2,08,18,75,020,44,21,15,150,28,25,38,260,37,29,12,340,25"); }
  for (size_t i = 0; i < webFromS3.size(); i++) webC6.onByte((uint8_t)webFromS3[i], millis());
  webFromS3.clear(); webC6.tick(millis());
}

// ---- planörler ve balonlar (RADAR > GLIDERS): kullanıcı açınca
static void webOgn() {
  static uint64_t next = 0; if (!sim::ognConn || sim::us < next) return; next = sim::us + 10000000ull;
  const time_t t = webUnix(); struct tm g; gmtime_r(&t, &g); char b[260];
  snprintf(b, sizeof(b), "FLRDD0001>OGFLR,qAS,DEMO:/%02d%02d%02dh4103.00N/02906.00E'260/072/A=004921 !W10! id06DD0001 +198fpm -0.8rot 7.0dB 0e +0.7kHz\r\nFLRDD0002>OGFLR,qAS,DEMO:/%02d%02d%02dh4106.00N/02854.00E'090/055/A=003300 id06DD0002 +010fpm +0.0rot 9.0dB 0e +0.1kHz\r\n", g.tm_hour, g.tm_min, g.tm_sec, g.tm_hour, g.tm_min, g.tm_sec);
  sim::ognRx += b;
}

static uint8_t webRgba[480 * 480 * 4]; static uint32_t webLut[65536];
extern "C" {
EMSCRIPTEN_KEEPALIVE void web_init() {
  static char as[65536]; emscripten_fiber_init_from_current_context(&webMain, as, sizeof(as)); (void)webMainStack;
  for (uint32_t c = 0; c < 65536; c++) { const uint32_t r = ((c >> 11) & 31) * 255 / 31, g = ((c >> 5) & 63) * 255 / 63, b = (c & 31) * 255 / 31; webLut[(c >> 8 | c << 8) & 65535] = r | g << 8 | b << 16 | 0xFF000000u; }
  webMapLoad(); sim::fsTotal = 9000000; sim::ssid = "HamDeck Demo";
  auto nv = [](const char* k, const char* v) { sim::nvs[std::string("airradar/") + k] = v; };
  nv("ssid", "HamDeck Demo"); nv("pass", "demo"); nv("call", WEB_CALL); nv("name", "ISTANBUL"); nv("mhost", "mqtt.example.org"); nv("c6on", "1"); nv("gps", "1"); nv("quake", "0");
  sim::rptBody = webFile("repeaters.csv"); sim::ntBody = webFile("cevrimler.csv"); sim::swBody = webFile("yayinlar.csv"); sim::ctBody = webFile("yarisma.xml"); sim::qkBody = webFile("deprem.json"); sim::kiwiListBody = webFile("kiwi.js"); sim::openKN = webFile("acilis_kn.atom");
  { const time_t t = WEB_T0 - 120; struct tm g; gmtime_r(&t, &g); char d[40]; strftime(d, sizeof(d), "%Y-%m-%dT%H:%M:%S.000000Z", &g);
    sim::sondeBody = std::string("{\"D0000001\":{\"serial\":\"D0000001\",\"type\":\"RS41\",\"subtype\":\"RS41-SGP\",\"lat\":41.30,\"lon\":29.40,\"alt\":18450.3,\"vel_v\":5.2,\"vel_h\":12.0,\"heading\":95.0,\"frequency\":404.0,\"datetime\":\"") + d + "\"}}"; }
  sim::ddbBody = "{\"devices\":[{\"device_type\":\"F\",\"device_id\":\"DD0001\",\"aircraft_model\":\"ASK-21\",\"registration\":\"TC-PAA\",\"cn\":\"AA\",\"tracked\":\"Y\",\"identified\":\"Y\",\"aircraft_type\":\"1\"},{\"device_type\":\"F\",\"device_id\":\"DD0002\",\"aircraft_model\":\"Discus\",\"registration\":\"TC-PBB\",\"cn\":\"BB\",\"tracked\":\"Y\",\"identified\":\"Y\",\"aircraft_type\":\"1\"}]}";
  sim::siteNear = "{\"v\":1,\"zaman\":1,\"bulunan\":1,\"ist\":[{\"ad\":\"N0SITE\",\"lat\":41.2,\"lon\":28.6,\"tab\":\"/\",\"sim\":\"-\",\"yon\":null,\"hiz\":null,\"irt\":null,\"yazi\":\"ornek\",\"hedef\":\"APRS\",\"nesne\":0,\"sahip\":null,\"once_s\":400,\"km\":38}]}";
  sim::siteTrack = "{\"v\":1,\"bilinen\":false,\"nokta_sayisi\":0,\"nokta\":[]}"; sim::siteHeard = "{\"v\":1,\"ad\":\"" WEB_CALL "\",\"bilinen\":false,\"en_uzak_dogrudan\":null,\"duyan\":[]}";
  webC6Begin(); setup(); sim::meshFeed = webMesh();
}
EMSCRIPTEN_KEEPALIVE void web_step(int ms) {
  const uint64_t end = sim::us + (uint64_t)std::min(std::max(ms, 0), 250) * 1000;      // sekme arkadayken biriken süre atlanır
  while (sim::us < end) {
    const uint32_t m0 = millis(); loop(); sim::us += 5000; webC6Tick(); webDmr(); webOgn(); simYield();
    audioTail = audioTail + std::min<uint32_t>(audioHead - audioTail, (millis() - m0) * 16);      // hoparlör yok: ses gerçek zamanda tüketilir
  }
  if (sim::serialLog.size() > 2000) sim::serialLog.clear();
  if (sim::reqLog.size() > 500) sim::reqLog.clear();
  if (sim::kiwiCmds.size() > 500) sim::kiwiCmds.clear();
}
EMSCRIPTEN_KEEPALIVE void web_touch(int x, int y, int down) { sim::touchX = x; sim::touchY = y; sim::touchDown = down != 0; }
EMSCRIPTEN_KEEPALIVE void web_boot(int down) { sim::bootBtn = down; }
EMSCRIPTEN_KEEPALIVE void web_home() { setMode(MODE_HOME); }
EMSCRIPTEN_KEEPALIVE uint8_t* web_pixels() { const uint16_t* s = (const uint16_t*)lcd.getBuffer(); uint32_t* d = (uint32_t*)webRgba; for (int i = 0; i < 480 * 480; i++) d[i] = webLut[s[i]]; return webRgba; }
EMSCRIPTEN_KEEPALIVE const char* web_view() { static char b[12]; snprintf(b, sizeof(b), "s%d", screen); return b; }
EMSCRIPTEN_KEEPALIVE int web_sample_count() { return 0; }
}
