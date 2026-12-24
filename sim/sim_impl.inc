#include <functional>
// ===== simulator implementation and scripted test =====
#include <fstream>
#include <sstream>
#undef time
namespace sim { std::string meshRx, meshTx, meshFeed, meshSub; bool meshConn = false, meshSawConnect = false, meshAcked = false; int meshConnects = 0, meshRc = 0, meshPings = 0; size_t fsTotal = 10000000; std::string rptBody; uint64_t us = 1000000; std::map<std::string, std::string> nvs, files; int bootBtn = 0; long timeBase = 1788018602 + 7200; std::vector<std::string> serialLog; bool fsFormatted = false, restarted = false, wifiUp = true;
  std::string ssid = "HomeNet"; int touchX = 0, touchY = 0; bool touchDown = false; std::vector<std::string> reqLog; int adsb = 0, celestrak = 0, celestrakCat = 0, celestrakCode = 200, rptReq = 0, rptCode = 200, swpcReq = 0, swpcCode = 200, potaReq = 0, potaCode = 200, openReq = 0, openCode = 200; bool swsConn = false, swsFail = false; int swsConnects = 0, swsUrlReq = 0, swsUrlCode = 200, swsMqttConnects = 0, swsPings = 0; std::string swsRx, swsTx, swsRaw, swsTopic, swsUrl = "wss://ws-reader.v2.sondehub.org/mqtt?X-Amz-Algorithm=AWS4-HMAC-SHA256&X-Amz-Credential=TEST%2F20261214&X-Amz-Signature=0123abcd"; bool ognConn = false, ognFail = false; int ognConnects = 0, ddbReq = 0, ddbCode = 200, sondeReq = 0, sondeCode = 200; std::string ognRx, ognTx, ddbBody = "{\"devices\":[]}", ddbUrl, sondeBody = "{}", sondeAmaBody = "{}", sondeUrl; int predReq = 0, predCode = 200; std::string predBody = "[]", predUrl; int ctReq = 0, ctCode = 200; std::string ctBody, ctUrl; int ntReq = 0, ntCode = 200; std::string ntBody; int swReq = 0, swCode = 200; std::string swBody; int qkReq = 0, qkCode = 200; bool qkRedirect = false; std::string qkBody = "[]", qkUrl; bool openKmOff = false; std::string openKN = "<feed></feed>", acSquawk, metarBody = "LTAC 061220Z 24008G18KT 200V260 9999 -SHRA FEW030CB BKN080 08/M02 Q1021 NOSIG", tafBody = "TAF LTAC 061100Z 0612/0712 24010KT 9999 SCT030\n      TEMPO 0614/0618 4000 SHRA BKN020CB\n      BECMG 0700/0702 VRB03KT"; int metarReq = 0, aptStnReq = 0, aptMetarReq = 0, aptMetarFail = 0; std::string metarIds; std::vector<std::string> openGridLog; int dummyOpen = 0, swpcFmt = 1, tiles = 0, routes = 0, aprsConnects = 0, tlsAttempts = 0, wifiErase = 0;
  uint8_t tca[4] = {0xFF, 0xFF, 0, 0xFF}, esReg[256], micReg[256]; std::string gpsIn; size_t heapFree = 80000, heapBlock = 60000; void* (*tlsCalloc)(size_t, size_t) = nullptr; uint8_t txAddr = 0; std::vector<uint8_t> tx; std::map<int, int> ptr; std::deque<uint8_t> rx; bool aprsConn = false; std::string aprsRx; uint64_t aprsT0 = 0; size_t aprsFeedPos = 0; }
HardwareSerial Serial, Serial1, Serial2; EspClass ESP; TwoWire Wire; WiFiClass WiFi; F_Fat FFat;
#include "HamDeckC6/src/c6_core.h"   // the fake C6 of the tests is the real C6 logic
void EspClass::restart() { sim::restarted = true; }
uint32_t millis() { return (uint32_t)(sim::us / 1000); } uint32_t micros() { return (uint32_t)sim::us; }
void delayMicroseconds(uint32_t u) { sim::us += u; }   // (delay() is with the task scheduler below)
namespace sim { std::vector<uint32_t> ledLog; int ledPin = -1; }
void rgbLedWrite(uint8_t pin, uint8_t r, uint8_t g, uint8_t b) { sim::ledPin = pin; sim::ledLog.push_back(((uint32_t)r << 16) | ((uint32_t)g << 8) | b); }
void pinMode(int, int) {} void digitalWrite(int, int) {} int digitalRead(int pin) { return pin == 0 ? (sim::bootBtn ? LOW : HIGH) : HIGH; }
void configTzTime(const char* tz, const char*, const char*, const char*) { setenv("TZ", tz, 1); tzset(); }
namespace sim { int auroraReq = 0; double auroraKp = 2.33; }
long sim_time(void*) { return sim::timeBase + (long)(sim::us / 1000000); }
namespace sim { int clockSets = 0; bool fsMountFail = false, fsBlank = false; }
int sim_settimeofday(const struct timeval* tv) { sim::timeBase = (long)tv->tv_sec - (long)(sim::us / 1000000); sim::clockSets++; return 0; }
void* ps_malloc(size_t n) { return malloc(n); } void* heap_caps_malloc(size_t n, int) { return malloc(n); } void* heap_caps_realloc(void* p, size_t n, int) { return realloc(p, n); } void heap_caps_free(void* p) { free(p); }
// ---- Tasks, mutexes and the clock: deterministic scheduling (5.33) ----
// The firmware's tasks (the download task, the AMBE decoder) are real threads, but only ONE thread runs at a time.
// A task runs only while the main (test) thread waits at a barrier - simYield(): after every loop() in run(), in the
// main thread's delay(), while it waits for a mutex - and only until the task waits again (notification, queue,
// delay, mutex). Only the main thread moves the clock: a task's delay() waits until the main thread has advanced it.
// Before this, every waiting thread moved the shared clock by an amount that depended on real thread timing, so no
// two runs had the same clock and a download could land on a different step of the script each time.
static thread_local SimTask* tlsTask = nullptr;
namespace sim { std::mutex schedM; std::condition_variable schedCv; std::vector<SimTask*> tasks; int running = 0; }
bool simInTask() { return tlsTask != nullptr; }
void simTaskWait(const std::function<bool()>& ready) {   // task thread: hand over and wait until ready() holds at a barrier
  SimTask* t = tlsTask; std::unique_lock<std::mutex> lk(sim::schedM);
  t->ready = ready; t->parked = true; sim::running--; sim::schedCv.notify_all();
  sim::schedCv.wait(lk, [t] { return t->granted; });
  t->granted = false; t->parked = false; t->ready = nullptr; }
void simYield() {                                         // main thread: let every task that can run do so, one at a time, until all wait
  if (tlsTask) return;
  std::unique_lock<std::mutex> lk(sim::schedM);
  for (;;) { sim::schedCv.wait(lk, [] { return sim::running == 0; });
    SimTask* next = nullptr; for (SimTask* t : sim::tasks) if (!t->dead && t->parked && !t->granted && (!t->ready || t->ready())) { next = t; break; }
    if (!next) break;
    next->granted = true; sim::running++; sim::schedCv.notify_all(); } }
void delay(uint32_t ms) {
  if (tlsTask) { const uint64_t wake = sim::us + (uint64_t)ms * 1000; simTaskWait([wake] { return sim::us >= wake; }); return; }
  sim::us += (uint64_t)ms * 1000; simYield(); }
SemaphoreHandle_t xSemaphoreCreateMutex() { return new SimSem(); } SemaphoreHandle_t xSemaphoreCreateRecursiveMutex() { return new SimSem(); }
static BaseType_t simSemTake(SimSem* s, TickType_t ticks) { void* me = tlsTask ? (void*)tlsTask : (void*)&sim::schedM; const uint64_t t0 = sim::us, deadline = ticks == portMAX_DELAY ? UINT64_MAX : sim::us + (uint64_t)ticks * 1000;
  for (;;) { if (s->depth == 0 || s->owner == me) { s->owner = me; s->depth++; return 1; }
    if (sim::us >= deadline) return 0;
    if (tlsTask) simTaskWait([s, deadline] { return s->depth == 0 || sim::us >= deadline; });
    else { if (sim::us - t0 > 600ull * 1000000ull) { printf("SIM: main thread waited 10 minutes for a mutex held by a waiting task\n"); fflush(stdout); abort(); } sim::us += 1000; simYield(); } } }   // (the holder is a waiting task: let time pass until it gives the mutex back)
static BaseType_t simSemGive(SimSem* s) { if (s->depth > 0 && --s->depth == 0) s->owner = nullptr; return 1; }
BaseType_t xSemaphoreTakeRecursive(SemaphoreHandle_t s, TickType_t t) { return simSemTake(s, t); } BaseType_t xSemaphoreGiveRecursive(SemaphoreHandle_t s) { return simSemGive(s); } BaseType_t xSemaphoreTake(SemaphoreHandle_t s, TickType_t t) { return simSemTake(s, t); } BaseType_t xSemaphoreGive(SemaphoreHandle_t s) { return simSemGive(s); }
uint32_t ulTaskNotifyTake(BaseType_t, TickType_t) { SimTask* t = tlsTask; for (;;) { { std::lock_guard<std::mutex> lk(sim::schedM); if (t->count > 0) { t->count = 0; return 1; } } simTaskWait([t] { return t->count > 0; }); } }
BaseType_t xTaskNotifyGive(TaskHandle_t t) { std::lock_guard<std::mutex> lk(sim::schedM); t->count++; return 1; }   // (the task starts at the next barrier)
void vTaskDelete(void* t) { if (t == nullptr) { { std::lock_guard<std::mutex> lk(sim::schedM); tlsTask->dead = true; tlsTask->parked = true; sim::running--; sim::schedCv.notify_all(); } pthread_exit(nullptr); } }
BaseType_t xTaskCreatePinnedToCore(void (*fn)(void*), const char* name, uint32_t, void* arg, int, TaskHandle_t* out, int) { SimTask* t = new SimTask(); t->name = name; if (out) *out = t; if (!strcmp(name, "audio")) return 1;
  { std::lock_guard<std::mutex> lk(sim::schedM); sim::tasks.push_back(t); }                             // waiting, with no condition: it starts at the next barrier
  std::thread([=] { tlsTask = t; { std::unique_lock<std::mutex> lk(sim::schedM); sim::schedCv.wait(lk, [t] { return t->granted; }); t->granted = false; t->parked = false; } fn(arg); vTaskDelete(nullptr); }).detach(); return 1; }
// ---- I2C: IO expander (0x20), touch controller (0x38), audio codec (0x18)
bool TwoWire::begin(int sda, int, uint32_t) { return sda == 47 || sda == -1; } void TwoWire::end() {}
void TwoWire::beginTransmission(uint8_t a) { sim::txAddr = a; sim::tx.clear(); } size_t TwoWire::write(uint8_t b) { sim::tx.push_back(b); return 1; }
uint8_t TwoWire::endTransmission(bool) { uint8_t a = sim::txAddr; if (a != 0x20 && a != 0x38 && a != 0x18 && a != 0x41) return 2; if (a == 0x41 && sim::tx.size() >= 2) sim::micReg[sim::tx[0]] = sim::tx[1]; if (!sim::tx.empty()) { sim::ptr[a] = sim::tx[0]; if (a == 0x20 && sim::tx.size() >= 2 && sim::tx[0] < 4) sim::tca[sim::tx[0]] = sim::tx[1]; if (a == 0x18 && sim::tx.size() >= 2) sim::esReg[sim::tx[0]] = sim::tx[1]; } return 0; }
uint8_t TwoWire::requestFrom(int a, int n) { sim::rx.clear(); for (int i = 0; i < n; i++) { int reg = sim::ptr[a] + i; uint8_t v = 0;
    if (a == 0x20) v = sim::tca[reg & 3]; else if (a == 0x18) v = sim::esReg[reg & 255];
    else if (a == 0x38) { if (reg == 2) v = sim::touchDown ? 1 : 0; else if (reg == 3) v = (sim::touchX >> 8) & 0x0F; else if (reg == 4) v = sim::touchX & 255; else if (reg == 5) v = (sim::touchY >> 8) & 0x0F; else if (reg == 6) v = sim::touchY & 255; }
    sim::rx.push_back(v); } return (uint8_t)n; }
int TwoWire::available() { return (int)sim::rx.size(); } int TwoWire::read() { if (sim::rx.empty()) return -1; int v = sim::rx.front(); sim::rx.pop_front(); return v; }
// ---- WiFi
// WiFi modeli: sim::air doluysa (ad, sinyal) yalnızca oradaki ağlara bağlanılabilir; boşken eski davranış (hep bağlı)
namespace sim { std::vector<std::pair<std::string, int>> air; std::vector<std::string> begins; int scans = 0; std::string wrongPass; }
static bool simInAir(const std::string& s) { for (auto& a : sim::air) if (a.first == s) return true; return false; }
int WiFiClass::status() { return sim::wifiUp ? WL_CONNECTED : WL_DISCONNECTED; }
void WiFiClass::begin(const char* s, const char* p) { sim::begins.push_back(s); if (sim::air.empty()) { sim::ssid = s; return; } if (simInAir(s) && !(p && !sim::wrongPass.empty() && sim::wrongPass == p)) { sim::ssid = s; sim::wifiUp = true; } else sim::wifiUp = false; }
bool WiFiClass::disconnect(bool, bool erase) { if (erase) sim::wifiErase++; if (!sim::air.empty()) sim::wifiUp = false; return true; }
String WiFiClass::SSID() { return sim::ssid; } String WiFiClass::SSID(int i) { if (!sim::air.empty()) return i < (int)sim::air.size() ? sim::air[i].first.c_str() : ""; return i == 0 ? "HomeNet" : i == 1 ? "Neighbour" : "Cafe"; } int WiFiClass::RSSI() { return -52; } int WiFiClass::RSSI(int i) { if (!sim::air.empty()) return i < (int)sim::air.size() ? sim::air[i].second : -100; return -50 - 10 * i; } int WiFiClass::encryptionType(int i) { return i == 2 ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK; }
int WiFiClass::scanNetworks(bool, bool) { sim::scans++; return sim::air.empty() ? 3 : (int)sim::air.size(); } int WiFiClass::scanComplete() { return sim::air.empty() ? 3 : (int)sim::air.size(); } int WiFiClass::hostByName(const char*, IPAddress&) { return 1; }
// ---- HTTP: aircraft networks, CelesTrak, map tiles, route database
namespace sim { bool pskrConn = false, pskrFail = false, wxDuct = false; std::string pskrRx, pskrTx, pskrSub, pskrId; int pskrConnects = 0, pskrPings = 0, wxReq = 0, wxCode = 200; std::string wxUrl;
  void pskrPub(const std::string& topic, const std::string& json) { std::string b; b += (char)(topic.size() >> 8); b += (char)(topic.size() & 255); b += topic; b += json; std::string h = "\x30"; size_t n = b.size(); do { uint8_t c = n & 0x7F; n >>= 7; if (n) c |= 0x80; h += (char)c; } while (n); pskrRx += h + b; }
  std::string wxBody() { const uint32_t nowU = (uint32_t)sim_time(nullptr), t0 = nowU / 86400 * 86400;   /* like the real API: from 00:00 UTC today */ auto near = [=](int i) { const int32_t d = (int32_t)(t0 + i * 3600) - (int32_t)nowU; return d > -4 * 3600 && d < 12 * 3600; }; static const int LV[8] = {1000, 975, 950, 925, 900, 850, 800, 700}; static const float Z[8] = {120, 335, 555, 780, 1010, 1480, 1975, 3050};
    auto arr = [&](const char* key, std::function<float(int)> f) { std::string o = std::string("\"") + key + "\":["; char b[24]; for (int i = 0; i < 72; i++) { snprintf(b, sizeof(b), "%s%.1f", i ? "," : "", f(i)); o += b; } return o + "]"; };
    std::string o = "{\"latitude\":41.0,\"longitude\":28.9,\"elevation\":50.0,\"hourly\":{\"time\":["; char b[24]; for (int i = 0; i < 72; i++) { snprintf(b, sizeof(b), "%s%lu", i ? "," : "", (unsigned long)(t0 + i * 3600)); o += b; } o += "],";
    o += arr("temperature_2m", [](int) { return 19.7f; }) + "," + arr("relative_humidity_2m", [](int) { return 60.0f; }) + "," + arr("surface_pressure", [](int) { return 1008.0f; });
    for (int l = 0; l < 8; l++) { char k[40]; const bool hot = l == 1; snprintf(k, sizeof(k), "temperature_%dhPa", LV[l]); o += "," + arr(k, [=](int i) { return (wxDuct && hot && near(i)) ? 26.0f : 20.0f - 0.0065f * Z[l]; });
      snprintf(k, sizeof(k), "relative_humidity_%dhPa", LV[l]); o += "," + arr(k, [=](int i) { return (wxDuct && hot && near(i)) ? 15.0f : 60.0f - l * 2.0f; }); snprintf(k, sizeof(k), "geopotential_height_%dhPa", LV[l]); o += "," + arr(k, [=](int) { return Z[l]; }); }
    return o + "}}"; } }
namespace sim { int altReq = 0, altCode = 200; double altElev = 137.0; std::string altUrl; }
// 5.34: GOES X-ray flare file (NOAA SWPC) and the ionosonde station file (prop.kc2g.com); the field names are those of real answers (2026-12-12)
namespace sim { int xrReq = 0, xrCode = 200, xrAgeMin = 4, xrMaxAgeMin = 540; std::string xrNow = "B4.6", xrMax = "C9.7";
  std::string iso(long unixT, bool z) { time_t t = (time_t)unixT; struct tm g; gmtime_r(&t, &g); char b[32]; snprintf(b, sizeof b, "%04d-%02d-%02dT%02d:%02d:%02d%s", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec, z ? "Z" : ""); return b; }
  std::string xrBody() { const long now = sim_time(nullptr), tag = now - xrAgeMin * 60L, mx = now - xrMaxAgeMin * 60L;
    return "[{\"time_tag\":\"" + iso(tag, true) + "\",\"satellite\":18,\"current_class\":\"" + xrNow + "\",\"current_ratio\":0.023168143007511896,\"current_int_xrlong\":0.015841636806726456,\"begin_time\":\"" + iso(mx - 1620, true) + "\",\"begin_class\":\"B4.8\",\"max_time\":\"" + iso(mx, true) + "\",\"max_class\":\"" + xrMax + "\",\"max_xrlong\":9.70520432019839e-06,\"end_time\":\"" + iso(mx + 1200, true) + "\",\"max_ratio_time\":\"" + iso(mx - 290, true) + "\",\"max_ratio\":0.1569956984748194,\"end_class\":\"C5.0\"}]"; }
  struct IonoMock { const char* name; const char* code; double lat, lonE, fof2, mufd, hmf2; int ageMin; double cs; };
  const IonoMock IONO[] = { {"Austin, TX, USA", "AU930", 30.4, 262.3, 8.6, 28.827, 241.8, 5, 100}, {"Roquetes, Spain", "EB040", 40.8, 0.5, 2.85, 8.73, 302.7, 300, 100},       // far; stale (5 h)
    {"Rome, Italy", "RO041", 41.9, 12.5, 6.0, 20.1, 250.0, 12, 100}, {"Athens, Greece", "AT138", 38.0, 23.5, 6.6, 22.1, 262.0, 10, 100}, {"Moscow, Russia", "MO155", 55.5, 37.3, 4.4, 15.1, 240.0, 18, 100},
    {"Lowconf, Test", "LC001", 41.5, 29.5, 15.0, 40.0, 300.0, 5, 20}, {"Nullsonde, Test", "NU001", 41.2, 29.2, -1, -1, -1, 5, 100},                                       // low confidence; fof2 null
    {"Nicosia, Cyprus", "NI135", 35.0, 33.2, 7.2, 24.0, 270.0, 20, 90}, {"San Vito, Italy", "VT139", 40.6, 17.8, 6.2, 20.9, 255.0, 15, 100}, {"Sopron, Hungary", "SO148", 47.6, 16.7, 5.4, 18.2, 248.0, 25, 80},
    {"Juliusruh, Germany", "JR055", 54.6, 13.4, 5.0, 16.8, 244.0, 22, -1} };
  int ionoReq = 0, ionoCode = 200, ionoMode = 0; std::string ionoUrl;      // ionoMode 1: only the far station is fresh, 2: none is
  std::string ionoBody() { const long now = sim_time(nullptr); std::string o = "["; char b[640]; int id = 1;
    for (const IonoMock& m : IONO) { const bool farOne = !strcmp(m.code, "AU930"); int age = m.ageMin; if ((ionoMode == 1 && !farOne) || ionoMode == 2) age = 300; char f[24], mu[24], hm[24];
      if (m.fof2 < 0) { strcpy(f, "null"); strcpy(mu, "null"); strcpy(hm, "null"); } else { snprintf(f, sizeof f, "%.2f", m.fof2); snprintf(mu, sizeof mu, "%.3f", m.mufd); snprintf(hm, sizeof hm, "%.1f", m.hmf2); }
      snprintf(b, sizeof b, "%s{\"yf1\": null, \"scalef2\": 38.14, \"id\": %d, \"md\": \"3.352\", \"tec\": null, \"foes\": null, \"fof2\": %s, \"fbes\": null, \"foe\": null, \"cs\": %.1f, \"station\": {\"name\": \"%s\", \"code\": \"%s\", \"latitude\": \"%.1f\", \"id\": %d, \"longitude\": \"%.1f\"}, \"hmf1\": null, \"time\": \"%s\", \"mufd\": %s, \"fof1\": null, \"hf2\": null, \"hmf2\": %s, \"hme\": 106.1, \"he\": 90.0, \"source\": \"giro\", \"yf2\": 63.001}",
               id > 1 ? ", " : "", 22008538 + id, f, m.cs, m.name, m.code, m.lat, id, m.lonE, iso(now - age * 60L, false).c_str(), mu, hm); o += b; id++; }
    return o + "]"; } }
// 5.32: Open-Meteo forecast for the weather page (76_hava.ino). fcStormAt: hour offset of a thunderstorm (-1 none), fcHail: code 99
namespace sim { int fcReq = 0, fcCode = 200, fcStormAt = -1; bool fcHail = false; std::string fcUrl;
  std::string fcBody() { const uint32_t nowU = (uint32_t)sim_time(nullptr), t0 = (nowU + 10800) / 86400 * 86400 - 10800;   /* local (UTC+3) midnight, like timezone=auto */
    const uint32_t hNow = nowU / 3600 * 3600; auto code = [&](uint32_t t) { if (fcStormAt >= 0 && t == hNow + (uint32_t)fcStormAt * 3600) return fcHail ? 99 : 95; return (int)((t / 3600) % 5 == 0 ? 61 : 3); };
    char b[96]; std::string o = "{\"latitude\":41.0,\"longitude\":28.9,\"utc_offset_seconds\":10800,\"timezone\":\"Europe/Istanbul\",\"current\":{\"time\":" + std::to_string(nowU / 900 * 900) + ",\"interval\":900,\"temperature_2m\":12.4,\"relative_humidity_2m\":71,\"apparent_temperature\":10.2,\"is_day\":1,\"weather_code\":" + std::to_string(fcStormAt == 0 ? (fcHail ? 99 : 95) : 3) + ",\"pressure_msl\":1016.3,\"wind_speed_10m\":14.8,\"wind_direction_10m\":315,\"wind_gusts_10m\":31.0},";
    o += "\"hourly\":{\"time\":["; for (int i = 0; i < 96; i++) { snprintf(b, sizeof b, "%s%lu", i ? "," : "", (unsigned long)(t0 + i * 3600)); o += b; }
    o += "],\"temperature_2m\":["; for (int i = 0; i < 96; i++) { snprintf(b, sizeof b, "%s%.1f", i ? "," : "", 8.0 + (i % 24) * 0.5); o += b; }
    o += "],\"weather_code\":["; for (int i = 0; i < 96; i++) { snprintf(b, sizeof b, "%s%d", i ? "," : "", code(t0 + i * 3600)); o += b; }
    o += "],\"precipitation_probability\":["; for (int i = 0; i < 96; i++) { snprintf(b, sizeof b, "%s%d", i ? "," : "", (i * 7) % 100); o += b; }
    o += "]},\"daily\":{\"time\":[" + std::to_string(t0) + "," + std::to_string(t0 + 86400) + "," + std::to_string(t0 + 172800) + "," + std::to_string(t0 + 259200) + "],\"weather_code\":[3,61,0,95],\"temperature_2m_max\":[14.2,11.0,16.5,18.1],\"temperature_2m_min\":[6.1,5.0,4.8,9.9],\"precipitation_probability_max\":[20,80,0,65],\"wind_speed_10m_max\":[22.0,35.5,9.0,28.0]}}";
    return o; } }
namespace sim { int losReq = 0, losCode = 200, losPoints = 0; double losHill = 0; std::string losUrl; std::string dxcRx, dxcTx, dxcHost; bool dxcConn = false; int dxcConnects = 0, dxcPort = 0, dxcFeedPos = 0; uint64_t dxcT0 = 0; bool dxcFail = false; }
// 5.62: the project's own site (81_site.ino); the answers follow site/hdapi/api.php
namespace sim { int siteReq = 0, siteCode = 200; std::string siteUrl, siteNear, siteTrack, siteHeard; std::vector<std::string> siteUrls; }
namespace sim { extern int kiwiListReq, kiwiListCode; extern std::string kiwiListBody; }
int HTTPClient::GET() { char b[300]; _body.clear();
  if (_url.find("hamdeck.serkantan.com.tr/hdapi/") != std::string::npos) { sim::siteReq++; sim::siteUrl = _url; sim::siteUrls.push_back(_url); _code = sim::siteCode;
    _body = _code != 200 ? std::string("{\"hata\":\"x\"}") : _url.find("q=yakin") != std::string::npos ? sim::siteNear : _url.find("q=iz") != std::string::npos ? sim::siteTrack : sim::siteHeard; return _code; }
  if (_url.find("services.swpc.noaa.gov/json/goes/primary/xray-flares-latest.json") != std::string::npos) { sim::xrReq++; _code = sim::xrCode; _body = _code == 200 ? sim::xrBody() : "error"; return _code; }
  else if (_url.find("prop.kc2g.com/") != std::string::npos) { sim::ionoReq++; sim::ionoUrl = _url; _code = sim::ionoCode; _body = _code == 200 ? sim::ionoBody() : "error"; return _code; }
  else if (_url.find("services.swpc.noaa.gov") != std::string::npos) { sim::swpcReq++; _code = sim::swpcCode; const bool nw = sim::swpcFmt == 1;      // 1: new format (objects, bare numbers), 0: old (header row, quoted)
    if (_code != 200) _body = "error";
    else if (_url.find("planetary_k_index_1m") != std::string::npos) { sim::auroraReq++; char e[200]; _body = "[";
      for (int i = 0; i < 5; i++) { snprintf(e, sizeof e, "%s{\"time_tag\":\"2026-08-29T20:%02d:00\",\"kp_index\":%d,\"estimated_kp\":%.2f,\"kp\":\"%dM\"}", i ? "," : "", 7 + i, (int)sim::auroraKp, i == 4 ? sim::auroraKp : 1.0, (int)sim::auroraKp); _body += e; } _body += "]"; }
    else if (_url.find("k-index") != std::string::npos) { _body = "["; if (!nw) _body += "[\"time_tag\",\"Kp\",\"a_running\",\"station_count\"],"; for (int i = 0; i < 30; i++) { char e[160]; const double kp = i == 29 ? 5.33 : 1.0 + (i % 7) * 0.67;
        if (nw) snprintf(e, sizeof(e), "{\"time_tag\":\"2026-08-%02dT%02d:00:00\",\"Kp\":%.2f,\"a_running\":12,\"station_count\":8}", 26 + i / 8, (i % 8) * 3, kp); else snprintf(e, sizeof(e), "[\"2026-08-%02d %02d:00:00.000\",\"%.2f\",\"12\",\"8\"]", 26 + i / 8, (i % 8) * 3, kp);
        _body += e; if (i < 29) _body += ","; } _body += "]"; }
    else if (_url.find("10cm-flux") != std::string::npos) _body = nw ? "[{\"flux\":148,\"time_tag\":\"2026-08-29T20:00:00\"}]" : "{\"Flux\":\"148\",\"TimeStamp\":\"2026-08-29 20:00:00.000\"}";
    else if (_url.find("solar-wind-speed") != std::string::npos) _body = nw ? "[{\"proton_speed\":512.4,\"time_tag\":\"2026-08-29T20:40:00\"}]" : "{\"WindSpeed\":\"512\",\"TimeStamp\":\"2026-08-29 20:40:00.000\"}";
    else if (_url.find("mag-field") != std::string::npos) _body = nw ? "[{\"bt\":14.2,\"bz_gsm\":-11.6,\"time_tag\":\"2026-08-29T20:40:00\"}]" : "{\"Bt\":\"14\",\"Bz\":\"-12\",\"TimeStamp\":\"2026-08-29 20:40:00.000\"}";
    else _code = 404;
    return _code; }
  if (_url.find("ddb.glidernet.org/download") != std::string::npos) { sim::ddbReq++; sim::ddbUrl = _url; _code = sim::ddbCode; _body = _code == 200 ? sim::ddbBody : std::string("error"); return _code; }
  if (_url.find("api.v2.sondehub.org/sondes/websocket") != std::string::npos) { sim::swsUrlReq++; _code = sim::swsUrlCode; _body = _code == 200 ? sim::swsUrl : std::string("error"); return _code; }
  if (_url.find("contestcalendar.com/") != std::string::npos) { sim::ctReq++; sim::ctUrl = _url; _code = sim::ctCode; _body = _code == 200 ? sim::ctBody : std::string("error"); return _code; }   /* v5.44: contest calendar RSS */
  if (_url.find("api.v2.sondehub.org/predictions?") != std::string::npos || _url.find("api.v2.sondehub.org/amateur/predictions?") != std::string::npos) { sim::predReq++; sim::predUrl = _url; _code = sim::predCode; _body = _code == 200 ? sim::predBody : std::string("error"); return _code; }   /* v5.42: SondeHub's own landing prediction (the body may be gzip) */
  if (_url.find("api.v2.sondehub.org/") != std::string::npos) { sim::sondeReq++; sim::sondeUrl = _url; _code = sim::sondeCode; _body = _code == 200 ? (_url.find("/amateur?") != std::string::npos ? sim::sondeAmaBody : sim::sondeBody) : std::string("error"); return _code; }
  if (_url.find("map.aprsagent.com/feed/prop.atom") != std::string::npos) { sim::openReq++; const size_t gp = _url.find("grid="); const std::string g = gp != std::string::npos ? _url.substr(gp + 5, 2) : ""; sim::openGridLog.push_back(g); _code = sim::openCode; _body = "error";
    if (_code == 200) { if (g == "KM" && sim::openKmOff) _body = "<feed></feed>"; else if (g == "KM") { FILE* f = fopen(SIM_DIR "/veri/prop_km.atom", "rb"); _body.clear(); if (f) { char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof(buf), f)) > 0) _body.append(buf, n); fclose(f); } } else _body = sim::openKN; } return _code; }
  if (_url.find("api.pota.app") != std::string::npos) { sim::potaReq++; _code = sim::potaCode; _body = "error"; if (_code == 200) { FILE* f = fopen(SIM_DIR "/veri/pota.json", "rb"); _body.clear(); if (f) { char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof(buf), f)) > 0) _body.append(buf, n); fclose(f); } } return _code; }
  if (_url.find("afad.gov.tr/") != std::string::npos) { sim::qkReq++; sim::qkUrl = _url; if (sim::qkRedirect && _url.find("deprem.afad.gov.tr") != std::string::npos) { _code = 302; _body = ""; return _code; } _code = sim::qkCode; _body = _code == 200 ? sim::qkBody : std::string("error"); return _code; }   /* v5.47: AFAD earthquake service */
  if (_url.find("rx.linkfanel.net/kiwisdr_com.js") != std::string::npos) { sim::kiwiListReq++; _code = sim::kiwiListCode; _body = _code == 200 ? sim::kiwiListBody : std::string("error"); return _code; }   /* v5.67: KiwiSDR receivers */
  if (_url.find("/Code/yayinlar.csv") != std::string::npos) { sim::swReq++; _code = sim::swCode; _body = _code == 200 ? sim::swBody : std::string("404: Not Found"); return _code; }   /* v5.48: Turkish broadcasts */
  if (_url.find("/Code/cevrimler.csv") != std::string::npos) { sim::ntReq++; _code = sim::ntCode; _body = _code == 200 ? sim::ntBody : std::string("404: Not Found"); return _code; }   /* v5.45: nets list from the project repository */
  if (_url.find("raw.githubusercontent.com") != std::string::npos) { sim::rptReq++; _code = sim::rptCode; _body = _code == 200 ? sim::rptBody : std::string("404: Not Found"); return _code; }
  if (_url.find("celestrak.org") != std::string::npos) { const bool grp = _url.find("GROUP=amateur") != std::string::npos; if (grp) sim::celestrak++; else sim::celestrakCat++; _code = sim::celestrakCode;
    if (_code != 200) _body = "403 - Forbidden: GP data has not updated since your last successful download";
    else if (grp) _body = R"J([{"OBJECT_NAME":"OSCAR 7 (AO-7)","OBJECT_ID":"2000-001A","EPOCH":"2026-08-29T15:50:02.012064","MEAN_MOTION":12.53,"ECCENTRICITY":0.0012,"INCLINATION":101.9,"RA_OF_ASC_NODE":10.0,"ARG_OF_PERICENTER":20.0,"MEAN_ANOMALY":30.0,"EPHEMERIS_TYPE":0,"CLASSIFICATION_TYPE":"U","NORAD_CAT_ID":7530,"ELEMENT_SET_NO":999,"REV_AT_EPOCH":58314,"BSTAR":-2e-7,"MEAN_MOTION_DOT":5.709e-05,"MEAN_MOTION_DDOT":0},
{"OBJECT_NAME":"ISS (ZARYA)","OBJECT_ID":"2000-001A","EPOCH":"2026-08-29T15:50:02.012064","MEAN_MOTION":15.48929126,"ECCENTRICITY":0.0004994,"INCLINATION":51.6318,"RA_OF_ASC_NODE":296.4399,"ARG_OF_PERICENTER":88.0334,"MEAN_ANOMALY":272.1226,"EPHEMERIS_TYPE":0,"CLASSIFICATION_TYPE":"U","NORAD_CAT_ID":25544,"ELEMENT_SET_NO":999,"REV_AT_EPOCH":58314,"BSTAR":0.00011198,"MEAN_MOTION_DOT":5.709e-05,"MEAN_MOTION_DDOT":0},
{"OBJECT_NAME":"SAUDISAT 1C (SO-50)","OBJECT_ID":"2000-001A","EPOCH":"2026-08-29T15:50:02.012064","MEAN_MOTION":14.7745,"ECCENTRICITY":0.0028,"INCLINATION":64.5547,"RA_OF_ASC_NODE":120.1,"ARG_OF_PERICENTER":250.3,"MEAN_ANOMALY":109.5,"EPHEMERIS_TYPE":0,"CLASSIFICATION_TYPE":"U","NORAD_CAT_ID":27607,"ELEMENT_SET_NO":999,"REV_AT_EPOCH":58314,"BSTAR":0.00021,"MEAN_MOTION_DOT":5.709e-05,"MEAN_MOTION_DDOT":0},
{"OBJECT_NAME":"ES'HAIL 2 (QO-100)","OBJECT_ID":"2000-001A","EPOCH":"2026-08-29T15:50:02.012064","MEAN_MOTION":1.00271,"ECCENTRICITY":0.0002,"INCLINATION":0.02,"RA_OF_ASC_NODE":80.0,"ARG_OF_PERICENTER":10.0,"MEAN_ANOMALY":200.0,"EPHEMERIS_TYPE":0,"CLASSIFICATION_TYPE":"U","NORAD_CAT_ID":43700,"ELEMENT_SET_NO":999,"REV_AT_EPOCH":58314,"BSTAR":0,"MEAN_MOTION_DOT":5.709e-05,"MEAN_MOTION_DDOT":0},
{"OBJECT_NAME":"FOX-1B (AO-91)","OBJECT_ID":"2000-001A","EPOCH":"2026-08-29T15:50:02.012064","MEAN_MOTION":14.95,"ECCENTRICITY":0.019,"INCLINATION":97.45,"RA_OF_ASC_NODE":310.2,"ARG_OF_PERICENTER":40.1,"MEAN_ANOMALY":321.2,"EPHEMERIS_TYPE":0,"CLASSIFICATION_TYPE":"U","NORAD_CAT_ID":43017,"ELEMENT_SET_NO":999,"REV_AT_EPOCH":58314,"BSTAR":0.0003,"MEAN_MOTION_DOT":5.709e-05,"MEAN_MOTION_DDOT":0},
{"OBJECT_NAME":"DOSAAF-85 (RS-44)","OBJECT_ID":"2000-001A","EPOCH":"2026-08-29T15:50:02.012064","MEAN_MOTION":11.3551,"ECCENTRICITY":0.0217,"INCLINATION":82.52,"RA_OF_ASC_NODE":200.7,"ARG_OF_PERICENTER":150.2,"MEAN_ANOMALY":211.1,"EPHEMERIS_TYPE":0,"CLASSIFICATION_TYPE":"U","NORAD_CAT_ID":44909,"ELEMENT_SET_NO":999,"REV_AT_EPOCH":58314,"BSTAR":0.00001,"MEAN_MOTION_DOT":5.709e-05,"MEAN_MOTION_DDOT":0}])J";
    else if (_url.find("CATNR=24278") != std::string::npos) _body = R"J([{"OBJECT_NAME":"JAS-2 (FO-29)","OBJECT_ID":"2000-001A","EPOCH":"2026-08-29T15:50:02.012064","MEAN_MOTION":13.531,"ECCENTRICITY":0.035,"INCLINATION":98.57,"RA_OF_ASC_NODE":20.5,"ARG_OF_PERICENTER":95.0,"MEAN_ANOMALY":269.1,"EPHEMERIS_TYPE":0,"CLASSIFICATION_TYPE":"U","NORAD_CAT_ID":24278,"ELEMENT_SET_NO":999,"REV_AT_EPOCH":58314,"BSTAR":0.00005,"MEAN_MOTION_DOT":5.709e-05,"MEAN_MOTION_DDOT":0}])J";
    else _body = "No GP data found"; }

  else if (_url.find("adsb.fi") != std::string::npos || _url.find("adsb.lol") != std::string::npos) { sim::adsb++; _code = 200;
    _body = R"J({"ac":[{"hex":"4bb27a","flight":"THY3KC  ","r":"TC-LSZ","t":"A21N","desc":"AIRBUS A-321neo","alt_baro":9225,"gs":273.8,"track":83.5,"lat":41.121872,"lon":28.082703,"seen_pos":0.5,"seen":0.4,"category":"A3","squawk":"1224"},
{"hex":"a49ae3","flight":"UPS269  ","r":"N396UP","t":"B763","desc":"BOEING 767-300","alt_baro":18475,"gs":415.9,"track":340.4,"lat":41.604813,"lon":28.379995,"seen_pos":0.2,"seen":0.1,"category":"A5"},
{"hex":"86e79a","flight":"ANA216  ","r":"JA872A","t":"B789","desc":"BOEING 787-9 Dreamliner","alt_baro":34975,"gs":500.8,"track":122.3,"lat":41.820296,"lon":29.321168,"seen_pos":0.7,"seen":0.8,"category":"A5"},
{"hex":"4bc8d2","flight":"PGT77X  ","r":"TC-RFR","t":"A21N","alt_baro":13375,"gs":375.1,"track":107.8,"lat":40.590479,"lon":29.452723,"seen_pos":0.4,"seen":0.1,"category":"A3"}],"msg":"No error","total":4})J"; }
  else if (_url.find("aviationweather.gov/api/data/stationinfo?bbox=") != std::string::npos) { sim::aptStnReq++; _code = 200;
    _body = R"J([{"id":"LTFM","icaoId":"LTFM","iataId":"IST","site":"Istanbul Airport","lat":41.2753,"lon":28.7519,"elev":99,"state":"","country":"TR","priority":1,"siteType":["METAR","TAF"]},
{"id":"LTBA","icaoId":"LTBA","site":"Istanbul/Ataturk","lat":40.9769,"lon":28.8146,"elev":50,"country":"TR","siteType":["METAR","TAF"]},
{"id":"LTFJ","icaoId":"LTFJ","site":"Istanbul/Sabiha Gokcen Intl","lat":40.8986,"lon":29.3092,"elev":95,"country":"TR","siteType":["METAR","TAF"]},
{"id":"LTBU","icaoId":"LTBU","site":"Tekirdag/Corlu","lat":41.138,"lon":27.919,"elev":174,"country":"TR","siteType":["METAR"]},
{"id":"LTAC","icaoId":"LTAC","site":"Ankara/Esenboga","lat":40.128,"lon":32.995,"elev":953,"country":"TR","siteType":["METAR","TAF"]},
{"id":"LTXX","icaoId":"LTXX","site":"Forecast only","lat":41.1,"lon":29.1,"country":"TR","siteType":["TAF"]},
{"id":"LTCG","icaoId":"LTCG","site":"Trabzon","lat":40.995,"lon":39.789,"country":"TR","siteType":["METAR","TAF"]}])J"; }
  else if (_url.find("aviationweather.gov/api/data/metar?bbox=") != std::string::npos && sim::aptMetarFail > 0) { sim::aptMetarReq++; sim::aptMetarFail--; _code = -1; _body = ""; }
  else if (_url.find("aviationweather.gov/api/data/metar?bbox=") != std::string::npos) { sim::aptMetarReq++; _code = 200;
    _body = "LTFM 061220Z 03010KT CAVOK 10/02 Q1020 NOSIG\nLTBA 061220Z 04008KT 9999 FEW030 11/03 Q1020\nMETAR LTFJ 061220Z 05012G22KT 4000 -RA BKN012 09/07 Q1019\nLTAC 061220Z 24008G18KT 200V260 9999 -SHRA FEW030CB BKN080 08/M02 Q1021 NOSIG\n"; }
  else if (_url.find("aviationweather.gov/api/data/") != std::string::npos) { sim::metarReq++; _code = 200; const size_t ip = _url.find("ids="); sim::metarIds = ip != std::string::npos ? _url.substr(ip + 4, 4) : ""; const bool known = sim::metarIds == "LTAC" || sim::metarIds == "LTFM";
    _body = !known ? std::string("") : sim::metarIds == "LTFM" ? (_url.find("/metar?") != std::string::npos ? std::string("LTFM 061220Z 03010KT CAVOK 10/02 Q1020 NOSIG\n") : std::string("")) : _url.find("/metar?") != std::string::npos ? sim::metarBody + "\n" : sim::tafBody + "\n"; }
  else if (_url.find("api.open-meteo.com/v1/forecast?current=") != std::string::npos) { sim::fcReq++; sim::fcUrl = _url; _code = sim::fcCode; _body = _code == 200 ? sim::fcBody() : "error"; }
  else if (_url.find("api.open-meteo.com/v1/forecast?latitude=") != std::string::npos) { sim::wxReq++; sim::wxUrl = _url; _code = sim::wxCode; _body = _code == 200 ? sim::wxBody() : "error"; }
  else if (_url.find("api.open-meteo.com/v1/elevation?latitude=") != std::string::npos && _url.find(',') == std::string::npos) { sim::altReq++; _code = sim::altCode; sim::altUrl = _url;
    if (_code == 200) { char e[64]; snprintf(e, sizeof e, "{\"elevation\":[%.1f]}", sim::altElev); _body = e; } else _body = "{\"error\":true}"; }
  else if (_url.find("api.open-meteo.com/v1/elevation?latitude=") != std::string::npos) { sim::losReq++; _code = sim::losCode; sim::losUrl = _url;
    int n = 1; const size_t lp = _url.find("&longitude="); for (size_t i = 0; i < lp; i++) if (_url[i] == ',') n++; sim::losPoints = n;
    if (_code == 200) { _body = "{\"latitude\":0,\"elevation\":["; for (int i = 0; i < n; i++) { const double t = n > 1 ? (double)i / (n - 1) : 0; const double h = 100.0 + 1100.0 * t * t + sim::losHill * exp(-pow((t - 0.5) / 0.08, 2)); char e[24]; snprintf(e, sizeof e, "%s%.1f", i ? "," : "", h); _body += e; } _body += "]}"; } else _body = "{\"error\":true}"; }
  else if (_url.find("tile.openstreetmap") != std::string::npos) { sim::tiles++; _code = 404; }
  else { sim::routes++; _code = 404; _body = "{\"response\":\"unknown\"}"; }
  if (!sim::acSquawk.empty() && (_url.find("adsb.fi") != std::string::npos || _url.find("adsb.lol") != std::string::npos)) { const size_t q = _body.find("\"squawk\":\"1224\""); if (q != std::string::npos) _body.replace(q, 15, "\"squawk\":\"" + sim::acSquawk + "\""); }
  snprintf(b, sizeof b, "t=%6.1fs %d %s", sim::us / 1e6, _code, _url.c_str()); sim::reqLog.push_back(b); sim::us += 400000; return _code; }
// v5.67: a KiwiSDR receiver (plain WebSocket). The test writes frames with kiwiMsg / kiwiSnd; kiwiAuto answers like the real server and streams sound
namespace sim { int kiwiListReq = 0, kiwiListCode = 200, kiwiConnects = 0, kiwiPort = 0, kiwiStatus = 101, kiwiKeep = 0; std::string kiwiListBody, kiwiHost, kiwiReq, kiwiRx, kiwiTx; std::vector<std::string> kiwiCmds; bool kiwiConn = false, kiwiFail = false, kiwiAuto = true, kiwiUp = false, kiwiPlay = false, kiwiHold = false, kiwiSlow = false; uint64_t kiwiT0 = 0; uint32_t kiwiSeq = 0; int kiwiIdx = 0, kiwiPrev = 0, kiwiFlag = 0, kiwiPong = 0, kiwiBye = 0; double kiwiPh = 0, kiwiTone = 1000; int kiwiDbm = -67, kiwiRaw = 0;
  void kiwiFrame(int op, const std::string& d, bool fin = true) { std::string f; f += (char)((fin ? 0x80 : 0) | op); if (d.size() < 126) f += (char)d.size(); else if (d.size() < 65536) { f += (char)126; f += (char)(d.size() >> 8); f += (char)d.size(); } else { f += (char)127; for (int i = 7; i >= 0; i--) f += (char)((uint64_t)d.size() >> (8 * i)); } kiwiRx += f + d; }
  void kiwiMsg(const std::string& s) { kiwiFrame(2, "MSG " + s); }
  int kiwiEnc(int s) { static const int ix[8] = {-1, -1, -1, -1, 2, 4, 6, 8}; static int stp[89]; static bool init = false; if (!init) { init = true; static const int T[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767}; memcpy(stp, T, sizeof T); }
    const int st = stp[kiwiIdx]; int d = s - kiwiPrev, n = 0; if (d < 0) { n = 8; d = -d; } int v = st >> 3; if (d >= st) { n |= 4; d -= st; v += st; } if (d >= st >> 1) { n |= 2; d -= st >> 1; v += st >> 1; } if (d >= st >> 2) { n |= 1; v += st >> 2; }
    kiwiPrev += n & 8 ? -v : v; kiwiPrev = std::max(-32768, std::min(32767, kiwiPrev)); kiwiIdx = std::max(0, std::min(88, kiwiIdx + ix[n & 7])); return n; }
  std::string kiwiSnd() { std::string d = "SND"; if (kiwiFlag & 0x20) kiwiIdx = kiwiPrev = 0; d += (char)((kiwiRaw ? 0 : 0x10) | kiwiFlag); kiwiFlag = 0; for (int i = 0; i < 4; i++) d += (char)(kiwiSeq >> (8 * i)); kiwiSeq++; const int sm = (kiwiDbm + 127) * 10; d += (char)(sm >> 8); d += (char)sm;
    for (int i = 0; i < 1024; i++) { int v[2]; for (int k = 0; k < (kiwiRaw ? 1 : 2); k++) { if (kiwiRaw && (i & 1)) continue; v[k] = (int)(8000 * sin(kiwiPh)); kiwiPh += 2 * M_PI * kiwiTone / 12000; } if (kiwiRaw) { static int last; if (!(i & 1)) { last = v[0]; d += (char)(last >> 8); } else d += (char)last; } else { const int a = kiwiEnc(v[0]), b = kiwiEnc(v[1]); d += (char)(a | b << 4); } } return d; }
  std::string kiwiLast(const char* start) { for (int i = (int)kiwiCmds.size() - 1; i >= 0; i--) if (kiwiCmds[i].rfind(start, 0) == 0) return kiwiCmds[i]; return ""; }
  int kiwiCount(const char* start) { int n = 0; for (auto& c : kiwiCmds) n += c.rfind(start, 0) == 0; return n; }
  void kiwiSaid(const std::string& s) { kiwiCmds.push_back(s); if (s == "SET keepalive") kiwiKeep++; if (s == "SET reinit") kiwiFlag = 0x20; if (!kiwiAuto) return;
    if (s == "SET keepalive" && kiwiCount("SET keepalive") > 4 && (!kiwiCount("SET AR OK") || !kiwiCount("SET mod=") || !kiwiCount("SET agc="))) { kiwiFrame(8, "\x03\xe8"); return; }   /* v5.67.1: rx_sound.cpp connection_hang */
    if (kiwiSlow && s.rfind("SET auth", 0) == 0) { kiwiMsg("sample_rate=11998.895009"); kiwiMsg("badp=0"); return; }
    if (s.rfind("SET auth", 0) == 0) { kiwiMsg("sample_rate=11998.895009"); kiwiMsg("badp=0"); kiwiMsg("version_maj=1 version_min=902 debian=11"); kiwiMsg("load_cfg=" + std::string(70000, 'x') + " audio_rate=1"); kiwiMsg("audio_init=0 audio_rate=12000"); }
    if (s.rfind("SET mod=", 0) == 0 && !kiwiPlay && !kiwiHold) { kiwiPlay = true; kiwiT0 = us; } }
  void kiwiTick() { if (kiwiPlay && !kiwiHold) while (us >= kiwiT0) { kiwiFrame(2, kiwiSnd()); kiwiT0 += 2048 * 1000000ull / 11999; } }
  void kiwiGot(const char* b, size_t n) { kiwiTx.append(b, n); if (!kiwiUp) { const size_t e = kiwiTx.find("\r\n\r\n"); if (e == std::string::npos) return; kiwiReq = kiwiTx.substr(0, e + 4); kiwiTx.erase(0, e + 4); kiwiUp = true; if (kiwiStatus == 0) return; kiwiRx += kiwiStatus == 101 ? "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n\r\n" : "HTTP/1.1 " + std::to_string(kiwiStatus) + " X\r\n\r\n"; return; }
    while (kiwiTx.size() >= 6) { const size_t l = (unsigned char)kiwiTx[1] & 127; if (!((unsigned char)kiwiTx[1] & 128) || kiwiTx.size() < 6 + l) return; std::string d; for (size_t i = 0; i < l; i++) d += (char)(kiwiTx[6 + i] ^ kiwiTx[2 + (i & 3)]); const int op = kiwiTx[0] & 15; kiwiTx.erase(0, 6 + l); if (op == 1) kiwiSaid(d); else if (op == 10) kiwiPong++; else if (op == 8) kiwiBye++; } }
}
// ---- APRS-IS (plain TCP): banner, login response, three packets
static const char* DXC_FEED[] = {
  "DX de SP5XYZ-#:  14025.0  JA1ABC       CW 25 dB 28 WPM CQ             1923Z",
  "DX de DL1AAA:    18100.0  VK2DEF       FT8 -12 dB                     1923Z JO40",
  "DX de SP5XYZ-#:  14025.1  JA1ABC       CW 27 dB 28 WPM CQ             1924Z",
  "DX de TA1QRP:     7074.0  TA6SST       FT8 nice signal                1924Z",
  "DX de G4ABC:     50313.0  ZS6XYZ       FT8 TEP                        1925Z",
  "DX de OH2BH-#:    3510.2  EA8ZZZ       CW 12 dB 22 WPM CQ             1925Z",
  "DX de K1TTT:     14250.0  VP8LP        SSB Falklands                  1926Z",
};
bool WiFiClient::connect(const char* host, uint16_t port, int32_t) { kiwi = false; if (strstr(host, "kiwi")) { kiwi = true; ogn = pskr = dxc = mesh = false; sim::kiwiConnects++; sim::kiwiHost = host; sim::kiwiPort = port; sim::kiwiRx.clear(); sim::kiwiTx.clear(); sim::kiwiCmds.clear(); sim::kiwiReq.clear(); sim::kiwiUp = sim::kiwiPlay = false; sim::kiwiIdx = sim::kiwiPrev = 0; sim::kiwiSeq = 7; if (sim::kiwiFail) return false; sim::kiwiConn = true; return true; } ogn = false; if (strstr(host, "glidernet")) { ogn = true; pskr = dxc = mesh = false; sim::ognConnects++; sim::ognRx.clear(); sim::ognTx.clear(); if (sim::ognFail) return false; sim::ognConn = true; return true; } pskr = false; if (strstr(host, "pskreporter")) { pskr = true; dxc = mesh = false; sim::pskrConnects++; sim::pskrRx.clear(); sim::pskrTx.clear(); if (sim::pskrFail) return false; sim::pskrConn = true; return true; } if (port == 7300 || port == 8000 || port == 23) { dxc = true; mesh = false; sim::dxcConnects++; sim::dxcHost = host; sim::dxcPort = port; if (sim::dxcFail) return false; sim::dxcConn = true; sim::dxcTx.clear(); sim::dxcRx = std::string("\xff\xfb\x01", 3) + "Welcome to the SIM DX cluster\r\nPlease enter your call: "; sim::dxcT0 = 0; sim::dxcFeedPos = 0; return true; } dxc = false; if (port == 1883) { mesh = true; sim::meshConnects++; sim::meshConn = true; sim::meshRx.clear(); sim::meshTx.clear(); sim::meshAcked = false; sim::meshSawConnect = false; return true; } mesh = false; sim::aprsConnects++; sim::aprsConn = true; sim::aprsRx = "# aprsc sim\r\n"; sim::aprsT0 = sim::us; sim::aprsFeedPos = 0; return true; }
// ---- web paneli modeli: sim::webIn kuyruğa alınan istek, sim::webOut yanıt
namespace sim { std::string webIn, webOut; bool webListening = false, webPending = false; }
void WiFiServer::begin(uint16_t) { sim::webListening = true; } void WiFiServer::end() { sim::webListening = false; }
WiFiClient WiFiServer::accept() { WiFiClient c; if (sim::webListening && sim::webPending) { sim::webPending = false; c.web = true; } else c.none = true; return c; }
void WiFiClient::stop() { if (web || none) return; if (kiwi) { sim::kiwiConn = false; sim::kiwiRx.clear(); return; } if (ogn) { sim::ognConn = false; sim::ognRx.clear(); return; } if (pskr) { sim::pskrConn = false; sim::pskrRx.clear(); return; } if (dxc) { sim::dxcConn = false; sim::dxcRx.clear(); return; } if (mesh) { sim::meshConn = false; sim::meshRx.clear(); return; } sim::aprsConn = false; sim::aprsRx.clear(); } bool WiFiClient::connected() { if (web) return true; if (none) return false; if (kiwi) return sim::kiwiConn; if (ogn) return sim::ognConn; if (pskr) return sim::pskrConn; if (dxc) return sim::dxcConn; return mesh ? sim::meshConn : sim::aprsConn; }
// ---- Meshtastic MQTT model: answers CONNECT, then on SUBSCRIBE sends the prepared feed
size_t WiFiClient::write(const uint8_t* b, size_t n) { if (kiwi) { sim::kiwiGot((const char*)b, n); return n; } if (web) { sim::webOut.append((const char*)b, n); return n; } if (ogn) { sim::ognTx.append((const char*)b, n); return n; }
  if (pskr) { if (n == 0) return 0; sim::pskrTx.append((const char*)b, n); if (b[0] == 0x10) { sim::pskrId.assign((const char*)b + 14, n - 14); sim::pskrRx += std::string("\x20\x02\x00\x00", 4); } if (b[0] == 0x82) { sim::pskrSub.assign((const char*)b, n); sim::pskrRx += std::string("\x90\x03\x00\x01\x00", 5); } if (b[0] == 0xC0) { sim::pskrPings++; sim::pskrRx += std::string("\xD0\x00", 2); } return n; } if (!mesh || n == 0) return n; sim::meshTx.append((const char*)b, n);
  if (b[0] == 0x10) sim::meshSawConnect = true;
  if (sim::meshSawConnect && sim::meshTx.size() > 12 && !sim::meshAcked) { sim::meshAcked = true; sim::meshRx += std::string("\x20\x02\x00", 3) + (char)sim::meshRc; }
  if (b[0] == 0x82) { sim::meshSub.assign((const char*)b + 6, n - 7); sim::meshRx += std::string("\x90\x03\x00\x01\x00", 5); sim::meshRx += sim::meshFeed; }
  if (b[0] == 0xC0) { sim::meshPings++; sim::meshRx += std::string("\xD0\x00", 2); }
  return n; }
size_t WiFiClient::print(const char* s) { if (kiwi) { sim::kiwiGot(s, strlen(s)); return strlen(s); } if (ogn) { sim::ognTx += s; if (strstr(s, "user ")) sim::ognRx += "# aprsc 2.1.19 SIM\r\n# logresp HDSIM unverified, server SIMOGN\r\n"; return strlen(s); } if (dxc) { sim::dxcTx += s; if (strstr(s, "TA6SST\r\n") && sim::dxcT0 == 0) { sim::dxcRx += "\r\nHello TA6SST, this is SIM cluster\r\nTA6SST de SIM 06-Dec-2026 1922Z >\r\n"; sim::dxcT0 = sim::us; }
    if (strstr(s, "sh/dx")) sim::dxcRx += "  21074.0  PY2XYZ      6-Dec-2026 1920Z  FT8 -08 dB                    <IK2AAA>\r\n   7020.0  UA9ABC      6-Dec-2026 1918Z  CW                            <SP5XYZ-#>\r\n  14074.0  VK2DEF      6-Dec-2026 1915Z  FT8                           <DL1AAA>\r\n";
    return strlen(s); } if (strstr(s, "user ")) sim::aprsRx += "# logresp TEST verified, server SIM\r\n"; return strlen(s); }
int WiFiClient::available() { if (httpBody) return (int)(httpBody->size() - hp); if (kiwi) { sim::kiwiTick(); return (int)sim::kiwiRx.size(); } if (ogn) return (int)sim::ognRx.size(); if (pskr) return (int)sim::pskrRx.size(); if (web) return (int)sim::webIn.size(); if (dxc) { while (sim::dxcConn && sim::dxcT0 && sim::dxcFeedPos < 7 && sim::us - sim::dxcT0 > (sim::dxcFeedPos + 2) * 1000000ull) sim::dxcRx += std::string(DXC_FEED[sim::dxcFeedPos++]) + "\r\n"; return (int)sim::dxcRx.size(); } if (mesh) return (int)sim::meshRx.size(); static const char* FEED[3] = {"TA1HOME>APRS,TCPIP*:!4104.80N/02845.20E-QTH", "YM2KDZ>APRS,TCPIP*:@291234z4055.32N/02920.15E_180/005g010t045r000p000P000h85b10132 WX", "TA1ABC-9>APDR16,TCPIP*:=4101.25N/02858.80E>085/045 mobile"};
  while (sim::aprsConn && sim::aprsFeedPos < 3 && sim::us - sim::aprsT0 > (sim::aprsFeedPos + 1) * 1000000ull) sim::aprsRx += std::string(FEED[sim::aprsFeedPos++]) + "\r\n"; return (int)sim::aprsRx.size(); }
int WiFiClient::read() { if (httpBody) { if (hp >= httpBody->size()) return -1; return (unsigned char)(*httpBody)[hp++]; } if (kiwi) { if (sim::kiwiRx.empty()) return -1; int c = (unsigned char)sim::kiwiRx[0]; sim::kiwiRx.erase(0, 1); return c; } if (ogn) { if (sim::ognRx.empty()) return -1; int c = (unsigned char)sim::ognRx[0]; sim::ognRx.erase(0, 1); return c; } if (pskr) { if (sim::pskrRx.empty()) return -1; int c = (unsigned char)sim::pskrRx[0]; sim::pskrRx.erase(0, 1); return c; } if (dxc) { if (sim::dxcRx.empty()) return -1; int c = (unsigned char)sim::dxcRx[0]; sim::dxcRx.erase(0, 1); return c; } if (web) { if (sim::webIn.empty()) return -1; int c = (unsigned char)sim::webIn[0]; sim::webIn.erase(0, 1); return c; } if (mesh) { if (sim::meshRx.empty()) return -1; int c = (unsigned char)sim::meshRx[0]; sim::meshRx.erase(0, 1); return c; } if (sim::aprsRx.empty()) return -1; int c = (unsigned char)sim::aprsRx[0]; sim::aprsRx.erase(0, 1); return c; }
// ---- TLS socket (DMR Last Heard): unreachable in this simulation
// (v5.40) SondeHub's live stream is modelled: WebSocket upgrade, then MQTT CONNECT / SUBSCRIBE / PINGREQ answered; the test pushes PUBLISH frames into sim::swsRx
bool WiFiClientSecure::connect(const char* host, uint16_t) { sws = false; if (strstr(host, "sondehub")) { sim::swsConnects++; sim::swsRx.clear(); sim::swsTx.clear(); sim::swsRaw.clear(); if (sim::swsFail) return false; sws = true; sim::swsConn = true; return true; } sim::tlsAttempts++; sim::us += 500000; return false; }
void WiFiClientSecure::stop() { if (sws) { sim::swsConn = false; sim::swsRx.clear(); } } bool WiFiClientSecure::connected() { return sws && sim::swsConn; } int WiFiClientSecure::available() { return sws && sim::swsConn ? (int)sim::swsRx.size() : 0; }
int WiFiClientSecure::read() { if (!sws || sim::swsRx.empty()) return -1; int c = (unsigned char)sim::swsRx[0]; sim::swsRx.erase(0, 1); return c; }
int WiFiClientSecure::read(uint8_t*, size_t) { return 0; }
size_t WiFiClientSecure::print(const char* s) { if (sws) { sim::swsTx += s; if (strstr(s, "\r\n\r\n") && sim::swsTx.find("Upgrade: websocket") != std::string::npos) sim::swsRx += "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: sim\r\nSec-WebSocket-Protocol: mqtt\r\n\r\n"; } return strlen(s); }
size_t WiFiClientSecure::write(const uint8_t* b, size_t n) { if (!sws) return n; sim::swsRaw.append((const char*)b, n);
  for (;;) { const std::string& r = sim::swsRaw; if (r.size() < 2) break; size_t len = (unsigned char)r[1] & 0x7F, hn = 2; if (len == 126) { if (r.size() < 4) break; len = ((unsigned char)r[2] << 8) | (unsigned char)r[3]; hn = 4; } const bool masked = ((unsigned char)r[1] & 0x80) != 0; if (r.size() < hn + (masked ? 4 : 0) + len) break;
    std::string pl = r.substr(hn + (masked ? 4 : 0), len); if (masked) for (size_t i = 0; i < pl.size(); i++) pl[i] ^= r[hn + (i & 3)]; const int op = (unsigned char)r[0] & 0x0F; sim::swsRaw.erase(0, hn + (masked ? 4 : 0) + len);
    if (op != 0x2 || pl.empty() || !masked) continue; const int type = (unsigned char)pl[0] >> 4;
    if (type == 1) { sim::swsMqttConnects++; sim::swsRx += std::string("\x82\x04\x20\x02\x00\x00", 6); }
    else if (type == 8 && pl.size() > 7) { const size_t tl = ((unsigned char)pl[4] << 8) | (unsigned char)pl[5]; sim::swsTopic = pl.substr(6, tl); sim::swsRx += std::string("\x82\x05\x90\x03", 4) + pl[2] + pl[3] + std::string("\x00", 1); }
    else if (type == 12) { sim::swsPings++; sim::swsRx += std::string("\x82\x02\xD0\x00", 4); } }
  return n; }

// ===== scripted test =====
static int passed = 0, failed = 0;
static void check(bool ok, const char* what) { if (ok) passed++; else { failed++; printf("  [FAIL] %s\n", what); } }
static void run(double ms) { uint64_t end = sim::us + (uint64_t)(ms * 1000); do { loop(); sim::us += 5000; simYield(); } while (sim::us < end); }   // (after every loop(): the tasks that have work run until they wait again)
// (benzetim: indirme görevindeki beklemeler ortak saati ilerletir; konum yüksekliği sorgusu sürerken yapılan dokunuş kaçabilir)
static void altSettle() { if (altLoaded && distanceKm(homeLat, homeLon, altRefLat, altRefLon) > ALT_MOVE_KM) run(10); for (int k = 0; k < 100 && altBusy; k++) run(50);
  simYield(); }
static void tap(int x, int y) { altSettle(); sim::touchX = x; sim::touchY = y; sim::touchDown = true; run(60); sim::touchDown = false; run(120); }
static void pressBoot(double ms = 120) { sim::bootBtn = 1; run(ms); sim::bootBtn = 0; run(120); }
static void shot(const char* name) { char fn[160]; snprintf(fn, sizeof fn, "shots/%s.ppm", name); FILE* f = fopen(fn, "wb"); fprintf(f, "P6\n480 480\n255\n");
  for (int y = 0; y < 480; y++) for (int x = 0; x < 480; x++) { uint16_t c = lcd.readPixel(x, y); uint8_t p[3] = {(uint8_t)(((c >> 11) & 31) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31)}; fwrite(p, 1, 3, f); } fclose(f); }
static void tapKeyCode(int code);
static bool tapChar(int c) { for (int k = 0; k < KB_KEYS; k++) if (kbKeyCode(k) == c) { int x, y, w, h; kbKeyRect(k, x, y, w, h); tap(x + w / 2, y + h / 2); return true; } return false; }
// types like a person would: looks for the key on the current layout, otherwise switches layout (123 / #+= / ABC) and looks again
static void typeText(const char* t) { for (; *t; t++) { const int c = (unsigned char)*t; bool done = false;
    for (int tries = 0; tries < 4 && !done; tries++) { done = tapChar(c) || tapChar(toupper(c)) || tapChar(tolower(c)); if (!done) tapKeyCode(KEY_MODE); } } }
static void tapKeyCode(int code) { for (int k = 0; k < KB_KEYS; k++) if (kbKeyCode(k) == code) { int x, y, w, h; kbKeyRect(k, x, y, w, h); tap(x + w / 2, y + h / 2); return; } }
static int nvsCount() { int n = 0; for (auto& kv : sim::nvs) if (kv.first.rfind("airradar/", 0) == 0) n++; return n; }
static void tapHome(int row) { const int t = row == 6 ? HT_SETTINGS : row; tap(homeTileX(t) + HOME_W / 2, homeTileY(t) + HOME_H / 2); }      // row: old menu order (6 = SETTINGS)
static void tapHamTile(int t) { tap(hamTileX(t) + HAM_W / 2, hamTileY(t) + HAM_H / 2); }
// i: the menu order before v5.49 (1 BEACONS, 2 BAND PLAN, 3 REPEATERS, 4 PROPAGATION, 5 TOOLS, 6 LOGBOOK, 7 POTA, 8 EMERGENCY, 9 DX CLUSTER); walks the v5.49 menus
static void tapHam(int i) {
  if (i == 1) { tapHamTile(HM_PROP); tapHamTile(2); }
  else if (i == 2) tapHamTile(HM_BAND);
  else if (i == 3) tapHamTile(HM_RPT);
  else if (i == 4) tapHamTile(HM_PROP);
  else if (i == 5) tapHamTile(HM_TOOLS);
  else if (i == 6) { tapHamTile(HM_DX); tapHamTile(2); }
  else if (i == 7) { tapHamTile(HM_DX); tapHamTile(1); }
  else if (i == 8) tapHamTile(HM_EMG);
  else             { tapHamTile(HM_DX); tapHamTile(0); }
}
static void tapCtNext() { const int want = (ctView + 1) % 3; for (int t = 0; t < 3; t++) if (CTT_VIEW[t] == want) { tap(CTT_X[t] + 60, CTT_Y + 16); return; } }      // the old view button: contests -> nets -> SWL      // i: old menu order (1 = BEACONS ... 5 = TOOLS)
static int msY(int row) { return MSE_Y0 + row * MSE_DY + MSE_H / 2; }   // v5.20: MORSE sayfasının kendi satır ızgarası
static int setY(int row) { if (screen == SCR_SETTINGS && settingRowCount() > SET_ROWS) { const int pg = row / SET_ROWS; if (pg != settingsPage) { settingsPage = pg; drawSettings(); } row %= SET_ROWS; } return SET_Y0 + row * SET_DY + SET_H / 2; }   // v5.20: ayar sayfaları 7 satırda bölünür (sayfa düğmesi yerine doğrudan)
// v5.24: menus are tile grids. tapMenu(i): i-th entry of menuItems() (BACK is the button below); tapTile(t, y0): t-th tile
static void tapTile(int t, int y0) { tap(hamTileX(t) + HAM_W / 2, y0 + (t / HAM_COLS) * HAM_DY + HAM_H / 2); }
static void tapMenu(int i) { int ids[6]; const int n = menuItems(ids); if (i >= n) return; if (ids[i] == MI_BACK) { tap(SET_BACK_X + 60, SET_BACK_Y + 30); return; } int t = 0; for (int k = 0; k < i; k++) if (ids[k] != MI_BACK) t++; tapTile(t, MT_Y0); }
static void tapCommon(int cset) { tapTile(cset, HAM_Y0); }

int main(int argc, char** argv) {
  sim::serialLog.reserve(500000);                     // (görevler yazarken test okur: yer değiştirmesin)

  (void)argc; (void)argv; system("mkdir -p shots");
  sim::nvs["airradar/ssid"] = "HomeNet"; sim::nvs["airradar/pass"] = "secret";
  setup();
  printf("boot: board v1.%d SUB%d, screen=%d mode=%d\n", boardRev - 10, subBoard, screen, (int)appMode);
  // ---- HOME
  check(screen == SCR_HOME && appMode == MODE_HOME, "boots to the HOME screen"); run(12000); check(sim::adsb == 0 && sim::celestrak == 0 && sim::aprsConnects == 0 && sim::tlsAttempts == 0, "nothing is fetched while on HOME"); shot("01_home");
  pressBoot(); check(screen == SCR_HOME, "BOOT on HOME does nothing");
  // ---- radar
  tapHome(0); check(screen == SCR_RADAR && appMode == MODE_RADAR, "HOME > AIRCRAFT RADAR"); run(8000); check(apiOk && planeCount == 4, "aircraft data arrives in radar mode"); shot("02_radar");
  pressBoot(); check(screen == SCR_LIST, "BOOT: radar -> list"); tap(LB_MENU_X + 40, LB_Y + 20); check(screen == SCR_MENU, "MENU from the aircraft list"); shot("03_radar_menu");
  { int ids[6]; check(menuItems(ids) == 5 && ids[0] == MI_HOME && ids[1] == MI_SETTINGS && ids[2] == MI_METAR && ids[3] == MI_BACK && ids[4] == MI_XTRA, "radar menu: HOME, RADAR SETTINGS, AIRPORT WEATHER, BACK and (v5.39) GLIDERS"); }
  tapMenu(1); check(screen == SCR_SETTINGS && settingRowCount() == 6, "radar settings: six rows (v5.20: FILTER, LOCAL URL)"); shot("04_radar_settings");
  { int r0 = rangeIdx; tap(240, setY(SET_RANGE)); check(rangeIdx == (r0 + 1) % RANGE_STEPS, "RANGE row"); uint8_t l0 = labelMode; tap(240, setY(SET_LABELS)); check(labelMode == (l0 + 1) % 3, "LABELS row"); bool t0 = showTrails; tap(240, setY(SET_TRAILS)); check(showTrails != t0, "TRAILS row"); bool m0 = smoothMotion; tap(240, setY(SET_MOTION)); check(smoothMotion != m0, "MOTION row");
    tap(240, SET_Y0 + 6 * SET_DY + SET_H / 2); check(screen == SCR_SETTINGS, "empty row below does nothing"); }
  tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_MENU, "settings BACK -> menu"); tapMenu(3); check(screen == SCR_RADAR, "menu BACK -> radar");
  pressBoot(); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(0); check(screen == SCR_HOME && appMode == MODE_HOME, "menu HOME -> HOME screen"); { int a0 = sim::adsb; run(40000); check(sim::adsb == a0, "aircraft requests stop on HOME"); }
  // ---- APRS
  tapHome(1); check(screen == SCR_APRS && appMode == MODE_APRS, "HOME > APRS MAP"); run(3000); shot("05_aprs"); check(sim::aprsConnects == 0, "no callsign yet: no APRS-IS connection");
  tap(LB_MENU_X + 40, LB_Y + 20); check(screen == SCR_MENU, "APRS menu"); shot("06_aprs_menu"); { int ids[6]; check(menuItems(ids) == 6 && ids[1] == MI_SETTINGS && ids[2] == MI_MESSAGES && ids[3] == MI_AFSK && ids[4] == MI_RFLINKS && ids[5] == MI_BACK, "APRS menu: HOME, APRS SETTINGS, MESSAGES, RF DECODER, RF LINKS, BACK (v5.28.1)"); }
  tapMenu(4); check(screen == SCR_APRS_NET && axView == AXV_HUB, "APRS menu > NETWORK (v5.29)"); tapTile(0, HAM_Y0); check(screen == SCR_RF_LINKS, "NETWORK > RF LINKS"); tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_APRS_NET, "RF LINKS BACK -> NETWORK (opened from the APRS side)"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_MENU, "NETWORK BACK -> APRS menu");
  tapMenu(2); check(screen == SCR_MESSAGES, "menu > MESSAGES");
  { const int m0 = messageCount; msgAdd("TA1ABC-7", "This is a long test message that needs more than one line on the page ok", "07", false); msgAdd("WXBOT", "Samsun: clear, 12C", "", false); drawMessages(); shot("50_messages");
    tap(240, MSG_Y0 + 10); check(screen == SCR_MSG_VIEW && msgSel == messageCount - 1 && messages[msgSel].state == MSG_READ, "tap a message -> its page, marked read"); shot("51_message_view"); tap(MV_BACK_X + 40, MSG_BTN_Y + 30); tap(240, MSG_Y0 + MSG_ROW_H + 10); check(screen == SCR_MSG_VIEW && !strcmp(messages[msgSel].peer, "TA1ABC-7"), "second row -> the long message"); shot("51b_message_view_long");
    check(sim::nvs.count("airradar/msgs") == 1, "messages stored when the screen changes"); tap(MV_DEL_X + 40, MSG_BTN_Y + 30); check(screen == SCR_MESSAGES && messageCount == m0 + 1 && !strcmp(messages[messageCount - 1].peer, "WXBOT"), "DELETE removes that message");
    tap(240, MSG_Y0 + 10); tap(MV_REPLY_X + 40, MSG_BTN_Y + 30); check(screen == SCR_MSG_QUICK && quickMode == 1 && !strcmp(msgTo, "WXBOT"), "REPLY -> quick texts for that station"); shot("52_quick_texts");
    tap(240, QK_Y0 + QK_DY + 10); check(screen == SCR_KEYBOARD && kbPurpose == KB_MSG_TEXT && !strcmp(kbText, "QSL, thanks"), "a quick text opens in the keyboard for a last look"); tapKeyCode(KEY_OK); check(screen == SCR_MESSAGES && messageCount == m0 + 2 && messages[messageCount - 1].out == 1 && !strcmp(messages[messageCount - 1].text, "QSL, thanks") && !strcmp(messages[messageCount - 1].peer, "WXBOT"), "OK queues it");
    tap(MSG_NEW_X + 40, MSG_BTN_Y + 30); check(screen == SCR_MSG_QUICK && quickMode == 0 && !strcmp(quickTo[0].call, "WTSAPP"), "NEW -> quick stations (WTSAPP example present)"); shot("53_quick_stations"); tap(240, QK_Y0 + 10); check(quickMode == 1 && !strcmp(msgTo, "WTSAPP") && !strcmp(msgPrefix, "@alias "), "choose WTSAPP: its prefix is remembered");
    tap(240, QK_Y0 + 2 * QK_DY + 10); check(kbPurpose == KB_MSG_TEXT && !strcmp(kbText, "@alias On my way"), "prefix + quick text"); tapKeyCode(KEY_CANCEL); check(screen == SCR_MESSAGES, "CANCEL sends nothing"); check(messageCount == m0 + 2, "nothing added");
    tap(MSG_NEW_X + 40, MSG_BTN_Y + 30); tap(240, QK_Y0 + 2 * QK_DY + 10); check(kbPurpose == KB_QUICK_CALL, "empty row -> add a station"); typeText("ta1xyz"); tapKeyCode(KEY_OK); check(kbPurpose == KB_QUICK_PREFIX, "then an optional prefix"); tapKeyCode(KEY_OK); check(screen == SCR_MSG_QUICK && !strcasecmp(quickTo[2].call, "TA1XYZ") && !quickTo[2].prefix[0] && sim::nvs.count("airradar/mqr"), "station added and stored");
    tap(465 - QK_DEL_W / 2, QK_Y0 + 2 * QK_DY + 10); check(!quickTo[2].call[0], "X removes a quick station"); tap(100, MSG_BTN_Y + 30); check(kbPurpose == KB_MSG_TO, "TYPE CALLSIGN"); typeText("ta2abc"); tapKeyCode(KEY_OK); check(screen == SCR_MSG_QUICK && quickMode == 1 && !strcasecmp(msgTo, "TA2ABC") && !msgPrefix[0], "typed callsign -> quick texts, no prefix");
    tap(240, QK_Y0 + 4 * QK_DY + 10); check(kbPurpose == KB_QUICK_TEXT, "empty row -> add a text"); typeText("test 123"); tapKeyCode(KEY_OK); check(!strcasecmp(quickText[4], "test 123"), "quick text added"); tap(465 - QK_DEL_W / 2, QK_Y0 + 4 * QK_DY + 10); check(!quickText[4][0], "X removes it"); tap(100, MSG_BTN_Y + 30); check(kbPurpose == KB_MSG_TEXT && !kbText[0], "TYPE TEXT: empty keyboard"); tapKeyCode(KEY_CANCEL);
    // persistence: what is stored comes back, pending messages become NO ACK
    const int n = messageCount; showScreen(SCR_MESSAGES); AprsMessage copy[MAX_MESSAGES]; memcpy(copy, messages, sizeof(copy)); messageCount = 0; memset(messages, 0, (sizeof(AprsMessage) * (MAX_MESSAGES))); msgLoad();
    bool same = messageCount == n; for (int i = 0; i < n && same; i++) if (strcmp(copy[i].text, messages[i].text) || strcmp(copy[i].peer, messages[i].peer) || copy[i].unixTime != messages[i].unixTime || copy[i].out != messages[i].out) same = false; check(same, "after a restart the stored messages are back, with their times");
    check(messages[n - 1].out && messages[n - 1].state == MSG_FAILED, "a message still on its way at power-off is shown as NO ACK, not resent"); check(messages[0].unixTime > 1700000000u, "messages carry a real timestamp");
    msgAdd("TA9ZZ", "arrives while the map is shown", "11", false); showScreen(SCR_APRS); const size_t before = sim::nvs["airradar/msgs"].size(); msgAdd("TA9ZZ", "second", "12", false); run(30000); check(sim::nvs["airradar/msgs"].size() == before, "an arriving message is not written at once"); run(40000); check(sim::nvs["airradar/msgs"].size() > before && screen == SCR_APRS, "it is stored within about a minute, same screen");
    tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(2); }
  tap(MSG_BACK_X + 40, MSG_BTN_Y + 30); check(screen == SCR_APRS, "messages BACK -> map");
  tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(1); check(screen == SCR_SETTINGS && settingRowCount() == 11, "APRS settings: eleven rows (v5.20: SERVER, PORT; v5.28: RF LINKS ON MAP; v5.62: SITE DATA)"); { const int n = messageCount; tap(240, setY(ASET_CLEARMSG)); check(messageCount == n && n > 0, "CLEAR MESSAGES: the first tap only asks"); shot("54_aprs_settings"); tap(240, setY(ASET_CLEARMSG)); check(messageCount == 0 && screen == SCR_SETTINGS && !sim::nvs.count("airradar/msgs"), "second tap erases them, also from storage");
    tap(240, setY(ASET_CLEARMSG)); sim::us += 6000000ull; run(200); tap(240, setY(ASET_CLEARMSG)); check(aprsConfirmMs[0] != 0, "the confirmation times out after five seconds"); sim::us += 6000000ull;
    sim::files["/t/9/1/2.png"] = "x"; sim::fsFormatted = false; tap(240, setY(ASET_MAPCACHE)); check(!sim::fsFormatted, "CLEAR MAP CACHE: first tap asks"); { const std::string keepQ = sim::files.count("/qso.dat") ? sim::files["/qso.dat"] : std::string("Q"); sim::files["/qso.dat"] = keepQ; sim::files["/sstv.bmp"] = "BMx"; sim::files["/wx.dat"] = "W"; sim::files["/mesh.dat"] = "M"; sim::files["/repeaters.csv"] = "R"; sim::files["/t/12/5/6.png"] = "y";
      tap(240, setY(ASET_MAPCACHE)); int tiles = 0; for (auto& e : sim::files) if (e.first.rfind("/t/", 0) == 0) tiles++;
      check(!sim::fsFormatted && tiles == 0 && sim::files.count("/qso.dat") && sim::files.count("/sstv.bmp") && sim::files.count("/wx.dat") && sim::files.count("/mesh.dat") && sim::files.count("/repeaters.csv") && screen == SCR_SETTINGS,
            "v5.18.1: second tap deletes only the map tiles; logbook, SSTV picture, weather, messages and repeater list stay"); sim::files.erase("/sstv.bmp"); sim::files.erase("/wx.dat"); sim::files.erase("/mesh.dat"); sim::fsFormatted = false; } }; shot("07_aprs_settings");
  tap(240, setY(ASET_BEACON)); check(screen == SCR_BEACON, "BEACON row"); tap(BCN_BACK_X + 60, BCN_BTN_Y + 30); check(screen == SCR_SETTINGS, "beacon BACK -> APRS settings");
  { uint8_t d0 = mapDimIdx; tap(240, setY(ASET_BRIGHT)); check(mapDimIdx == ((d0 + 1) & 3), "MAP BRIGHTNESS row"); bool l0 = aprsLabels; tap(240, setY(ASET_LABELS)); check(aprsLabels != l0, "CALLSIGN LABELS row"); uint8_t k0 = aprsKeepIdx; tap(240, setY(ASET_KEEP)); check(aprsKeepIdx == ((k0 + 1) & 3), "KEEP STATIONS row"); }
  pressBoot(); check(screen == SCR_APRS, "BOOT -> map"); tap(LB_RADAR_X + 40, LB_Y + 20); check(screen == SCR_HOME && appMode == MODE_HOME, "HOME button on the map");
  // ---- DMR
  tapHome(2); check(screen == SCR_DMR && appMode == MODE_DMR, "HOME > DMR MONITOR"); run(3000); shot("08_dmr"); check(sim::tlsAttempts >= 1, "DMR connection attempted");
  { check(!strcmp(DMR_COUNTRIES[dmrCountryIndex(2861234)].iso, "TR") && !strcmp(DMR_COUNTRIES[dmrCountryIndex(2621234)].name, "Germany") && !strcmp(DMR_COUNTRIES[dmrCountryIndex(3141592)].iso, "US") && !strcmp(DMR_COUNTRIES[dmrCountryIndex(286123401)].iso, "TR") && !strcmp(DMR_COUNTRIES[dmrCountryIndex(286053)].iso, "TR"), "country from the DMR ID: user, hotspot and repeater numbers");
    check(dmrCountryIndex(9990001) == -1 && dmrCountryIndex(0) == -1 && dmrCountryIndex(4000) == -1, "unknown or short numbers give no country");
    const uint32_t ids[5] = {2861234, 2621234, 3141592, 2341234, 9990001}; const int saved = dmrCallCount; for (int i = 0; i < 20; i++) { DmrCall& c = dmrCalls[i]; memset(&c, 0, sizeof(c)); c.srcId = ids[i % 5]; c.tg = i % 3 == 1 ? 28642 : 286; snprintf(c.call, sizeof(c.call), "TA%dTST", i % 10); snprintf(c.name, sizeof(c.name), "Test%d", i); snprintf(c.tgName, sizeof(c.tgName), i % 3 == 1 ? "TR Local" : "Turkey"); c.start = (uint32_t)sim_time(0) - 60 * i - 8; c.stop = i ? c.start + 20 : 0; c.active = i == 0; }
    dmrCallCount = 20; dmrPage = 0; drawDmrNow(); drawDmrList(); shot("08b_dmr_calls"); check(dmrListenTg == 286, "listened TG defaults to 286 (Turkey on, no groups typed)");
    tap(DMR_PG_NEXT_X + 20, DMR_PG_Y + 10); check(dmrPage == 1, "DMR list: > -> older calls"); tap(DMR_PG_NEXT_X + 20, DMR_PG_Y + 10); tap(DMR_PG_NEXT_X + 20, DMR_PG_Y + 10); check(dmrPage == 2, "paging stops at the last page"); shot("08c_dmr_page3"); tap(DMR_PG_PREV_X + 20, DMR_PG_Y + 10); check(dmrPage == 1, "< -> newer calls"); tap(DMR_PG_PREV_X + 20, DMR_PG_Y + 10);
    { const uint32_t sig0 = otGroupSig(); tap(240, DMR_LIST_Y + 1 * DMR_ROW_H + DMR_ROW_H / 2); check(dmrListenTg == 28642 && sim::nvs.count("airradar/dlt") && otGroupSig() != sig0, "tap a row: its TG (28642) is listened to and stored; audio subscription changes"); shot("08d_dmr_tg_selected");
      tap(240, DMR_LIST_Y + 0 * DMR_ROW_H + DMR_ROW_H / 2); check(dmrListenTg == 286, "another row: back to TG 286"); otSubscribeAll(false); check(otSubCount == 1, "audio is requested for one talkgroup only"); }
    tap(240, DMR_LIST_Y + 10); tap(240, DMR_LIST_Y + 10); tap(240, DMR_LIST_Y + 10); check(dmrPage == 0, "upper half -> newer calls"); dmrCallCount = saved; dmrPage = 0; drawDmrNow(); drawDmrList(); }
  tap(LB_MENU_X + 40, LB_Y + 20); { int ids[6]; check(menuItems(ids) == 3, "DMR menu: three items"); } tapMenu(1); check(screen == SCR_SETTINGS && settingRowCount() == 7, "DMR settings: seven rows"); shot("09_dmr_settings");
  tap(240, setY(DSET_ACCOUNT)); check(screen == SCR_DMR_ACCOUNT, "ACCOUNT row"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_SETTINGS, "account BACK"); { bool t0 = dmrTurkey; tap(240, setY(DSET_TURKEY)); check(dmrTurkey != t0, "TURKEY row"); tap(240, setY(DSET_TURKEY)); }
  tap(240, setY(DSET_TG1)); check(screen == SCR_KEYBOARD && kbPurpose == KB_DMR_TG, "GROUP row opens the keyboard"); typeText("91"); tapKeyCode(KEY_OK); check(screen == SCR_SETTINGS && dmrTg[0] == 91, "talkgroup stored, back on DMR settings");
  tap(SET_BACK_X + 60, SET_BACK_Y + 30); tapMenu(0); check(screen == SCR_HOME, "DMR menu HOME"); { int t0 = sim::tlsAttempts; run(70000); check(sim::tlsAttempts == t0, "DMR connection attempts stop on HOME"); }
  // ---- satellites
  const uint16_t SIMMASK = 0xC7;   // the model serves ISS, SO-50, AO-91, RS-44 (group) and FO-29 (by number); PO-101, AO-123, CAS-3H have no data
  tapHome(3); check(screen == SCR_SAT && appMode == MODE_SAT, "HOME > SATELLITES"); shot("10_sat_loading"); run(8000);
  check(sim::celestrak == 1 && sim::celestrakCat == 4, "one group download, then one request per satellite missing from the group"); check(satHaveMask == SIMMASK && satHttp == 0, "orbit data taken for exactly the listed satellites that were served");
  printf("  passes: %d; first: %s rises in %ld s, max %.0f deg\n", satPassCount, satPassCount ? SAT_LIST[satPasses[0].sat].name : "-", satPassCount ? (long)satPasses[0].aos - sim_time(0) : 0, satPassCount ? satPasses[0].maxElDeg : 0);
  { bool ordered = true, okSat = true, okEl = true; int per[16] = {0}; for (int i = 0; i < satPassCount; i++) { if (i && satPasses[i].aos < satPasses[i - 1].aos) ordered = false; if (!((SIMMASK >> satPasses[i].sat) & 1)) okSat = false; if (satPasses[i].maxElDeg < 5.0f) okEl = false; per[satPasses[i].sat]++; }
    check(satPassCount >= 25 && satPassCount < SAT_MAX_PASSES, "pass list computed for several satellites"); check(ordered, "one list in rise-time order"); check(okSat && okEl, "only served satellites, only passes above the minimum"); check(per[0] && per[1] && per[2] && per[6] && per[7], "every satellite with data has passes in 48 h");
    printf("  per satellite:"); for (int k = 0; k < SAT_COUNT; k++) printf(" %s %d", SAT_LIST[k].name, per[k]); printf("\n"); }
  check(sim::nvs.count("airradar/sorbs") == 1 && sim::nvs.count("airradar/sfetch") == 1, "orbit data stored on the device"); shot("11_sat_list");
  tap(LB_NEXT_X + 20, LB_Y + 20); check(satListPage == 1, "list: next page"); shot("11b_sat_list_p2"); tap(LB_NEXT_X + 20, LB_Y + 20); tap(LB_NEXT_X + 20, LB_Y + 20); tap(LB_NEXT_X + 20, LB_Y + 20); tap(LB_NEXT_X + 20, LB_Y + 20); tap(LB_NEXT_X + 20, LB_Y + 20); tap(LB_NEXT_X + 20, LB_Y + 20); tap(LB_NEXT_X + 20, LB_Y + 20); tap(LB_NEXT_X + 20, LB_Y + 20);
  check(satListPage == satListPages((uint32_t)sim_time(0)) - 1, "list: paging stops at the last page"); shot("11c_sat_list_last"); for (int i = 0; i < 12; i++) tap(LB_PREV_X + 20, LB_Y + 20); check(satListPage == 0, "list: back to the first page");
  { const int firstSat = satPasses[satNth(0, -1, (uint32_t)sim_time(0))].sat; tap(240, SATL_Y0 + 10); check(screen == SCR_SAT_INFO && satSelSat == firstSat, "tap a row -> that satellite's page"); run(1500); shot("12_sat_info");
    const int n = satCountFor(firstSat, (uint32_t)sim_time(0)); tap(SATB_NEXT_X + 30, SATB_Y + 30); check(satInfoPage == (n > SATI_ROWS ? 1 : 0), "satellite page: next page of passes"); tap(SATB_PREV_X + 30, SATB_Y + 30); check(satInfoPage == 0, "satellite page: previous page");
    tap(240, SATI_Y0 + 10); check(screen == SCR_SAT_PASS && satSelSat == firstSat && satArcN == SATP_ARC + 1, "tap a pass -> pass page with the sky track"); check(satSelRrAos < -1.0 && satSelRrLos > 1.0, "approaching at rise, receding at set (Doppler)"); run(1500); shot("13_sat_pass");
    printf("  pass: %s max %.0f deg, range rate %.2f > %.2f km/s; listen %.4f > %.4f MHz\n", SAT_LIST[satSelSat].name, satSelPass.maxElDeg, satSelRrAos, satSelRrLos, SAT_LIST[satSelSat].downKHz * (1 - satSelRrAos / 299792.458) / 1000, SAT_LIST[satSelSat].downKHz * (1 - satSelRrLos / 299792.458) / 1000);
    tap(SP3_ALARM_X + 60, SATB_Y + 30); check(satAlarmFind(satSelSat, satSelPass.aos) >= 0, "ALARM arms this pass"); tap(SP3_ALARM_X + 60, SATB_Y + 30); check(satAlarmFind(satSelSat, satSelPass.aos) < 0, "ALARM again disarms"); tap(SP3_ALARM_X + 60, SATB_Y + 30); shot("13b_sat_pass_alarm");
    // Doppler step table (v4.9)
    { tap(SP3_DOP_X + 60, SATB_Y + 30); check(screen == SCR_SAT_DOPPLER && dopCount >= 3 && dopCount <= DOP_ROWS, "DOPPLER opens the step table"); shot("13e_sat_doppler"); const SatInfo& s = SAT_LIST[satSelSat]; bool ok5 = true, mono = true;
      for (int i = 0; i < dopCount; i++) { if ((dopRows[i].down100Hz / 10) % 5 != 0 || (dopRows[i].up100Hz / 10) % 5 != 0) ok5 = false; if (i > 0 && ((dopRows[i].down100Hz / 10) > (dopRows[i - 1].down100Hz / 10) || (dopRows[i].up100Hz / 10) < (dopRows[i - 1].up100Hz / 10) || dopRows[i].unixTime <= dopRows[i - 1].unixTime)) mono = false; }
      printf("  doppler rows %d: listen %d > %d kHz (nominal %.1f), send %d > %d\n", dopCount, (int)(dopRows[0].down100Hz / 10), (int)(dopRows[dopCount - 1].down100Hz / 10), (double)s.downKHz, (int)(dopRows[0].up100Hz / 10), (int)(dopRows[dopCount - 1].up100Hz / 10));
      check(ok5, "every row is on a 5 kHz step"); check(mono, "listening frequency only falls and sending frequency only rises through the pass");
      check(dopRows[0].unixTime == satSelPass.aos && (dopRows[0].down100Hz / 10) >= s.downKHz && (dopRows[dopCount - 1].down100Hz / 10) <= s.downKHz && (dopRows[0].down100Hz / 10) - (dopRows[dopCount - 1].down100Hz / 10) >= 5 && (dopRows[0].down100Hz / 10) - (dopRows[dopCount - 1].down100Hz / 10) <= 25, "starts at the rise above the nominal frequency and ends below it, by a plausible amount");
      tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SAT_PASS, "Doppler BACK -> pass page"); }
    auto logged = [](const char* what) { int n = 0; for (auto& l : sim::serialLog) if (l.find(what) != std::string::npos) n++; return n; };
    long wait = (long)satSelPass.aos - sim_time(0); if (wait > 400) { sim::us += (uint64_t)(wait - 300) * 1000000ull; run(3000); } check(logged("sonra doguyor") == 0, "five minutes before: no alarm yet (lead is 2 min)");
    wait = (long)satSelPass.aos - sim_time(0); sim::us += (uint64_t)(wait - 100) * 1000000ull; run(3000); check(logged("sonra doguyor") == 1, "alarm sounds two minutes before the rise"); run(5000); check(logged("sonra doguyor") == 1, "and only once");
    wait = (long)satSelPass.aos - sim_time(0); sim::us += (uint64_t)(wait + 2) * 1000000ull; run(3000); check(logged("dogdu") == 1 && satAlarmFind(satSelSat, satSelPass.aos) < 0, "second sound at the rise; alarm cleared");
    sim::us += (uint64_t)((satSelPass.tca - satSelPass.aos)) * 1000000ull; run(3000); { SatLook k; satLookAt(satOrbits[satSelSat], (double)sim_time(0), homeLat, homeLon, 0, k); check(k.elDeg > 0 && fabs(k.elDeg - satSelPass.maxElDeg) < 1.0, "at the listed peak time the satellite is at the listed elevation"); } shot("13c_sat_pass_live");
    { tap(SP3_DOP_X + 60, SATB_Y + 30); run(1500); shot("13f_sat_doppler_live"); SatLook k; const uint32_t u = (uint32_t)sim_time(0); satLookAt(satOrbits[satSelSat], (double)u, homeLat, homeLon, 0, k); const SatInfo& s = SAT_LIST[satSelSat]; int cur = -1; for (int i = 0; i < dopCount; i++) if (u >= dopRows[i].unixTime) cur = i;
      const long want = lround(s.downKHz * (1.0 - k.rangeRateKmS / 299792.458) / 5.0) * 5; check(cur >= 0 && labs((long)(dopRows[cur].down100Hz / 10) - want) <= 5, "the row for the current time matches the Doppler-corrected frequency rounded to 5 kHz"); tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SAT_PASS, "back on the pass page"); }
    sim::us += (uint64_t)(satSelPass.los - satSelPass.tca + 30) * 1000000ull; run(3000); shot("13d_sat_pass_ended"); tap(SP3_ALARM_X + 60, SATB_Y + 30); check(satAlarmFind(satSelSat, satSelPass.aos) < 0, "ALARM does nothing once the pass has started");
    tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SAT_INFO, "pass BACK -> satellite page"); tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SAT, "satellite BACK -> pass list"); run(1500);
    check((long)satPasses[satNth(0, -1, (uint32_t)sim_time(0))].los > sim_time(0), "the finished pass has left the list"); }
  { // ---- 5.27: uydu haritası, kapsama alanı, karşı istasyon, güneş (42_uydu_harita.ino) ----
      tap(240, SATL_Y0 + 10); tap(240, SATI_Y0 + 10); check(screen == SCR_SAT_PASS, "(a pass page for the map tests)");
      { uint32_t rise = 0, set = 0; const double noon = (double)sim_time(0); double az, el;
        if (sunRiseSet(noon, homeLat, homeLon, rise, set)) { sunAzEl((double)rise, homeLat, homeLon, az, el); const bool r = fabs(el + 0.83) < 1.3 && az > 40 && az < 140; sunAzEl((double)set, homeLat, homeLon, az, el); check(r && fabs(el + 0.83) < 1.3 && az > 220 && az < 320, "sun direction: on the horizon in the east at sunrise and in the west at sunset"); }
        double decl, sl; sunPosition(noon, decl, sl); sunAzEl(noon, decl, sl, az, el); check(el > 89.5, "sun direction: overhead at the sub-solar point"); }
      { SatLook k, e; const uint32_t u = satSelPass.tca; satLookAt(satOrbits[satSelSat], (double)u, homeLat, homeLon, 0, k);
        const double psi = acos(6371.0 / (6371.0 + k.altKm)), la = k.subLatDeg * M_PI / 180; bool ok = true; double worst = 0;
        for (int b = 0; b < 360; b += 45) { const double br = b * M_PI / 180, la2 = asin(sin(la) * cos(psi) + cos(la) * sin(psi) * cos(br)), lo2 = k.subLonDeg + atan2(sin(br) * sin(psi) * cos(la), cos(psi) - sin(la) * sin(la2)) * 180 / M_PI;
          satLookAt(satOrbits[satSelSat], (double)u, la2 * 180 / M_PI, lo2, 0, e); if (fabs(e.elDeg) > worst) worst = fabs(e.elDeg); if (fabs(e.elDeg) > 1.0) ok = false; }
        printf("  footprint: radius %.0f km at %.0f km height; elevation on the line within %.2f deg of the horizon\n", psi * 6371.0, k.altKm, worst); check(ok, "footprint line: the satellite is on the horizon for a station standing on it"); }
      const SatPass sp0 = satSelPass; const int sat0 = satSelSat;
      tap(120, 170); { const uint32_t u = (uint32_t)sim_time(0); const bool live = u >= sp0.aos && u <= sp0.los; check(screen == SCR_SAT_MAP && satMapFromPass && satMapPeak == !live, "tap on the sky drawing opens the MAP at the peak of the pass"); if (live) { tap(SP3_ALARM_X + 60, SATB_Y + 30); } } shot("14_sat_map_peak");
      { int n = 0; for (int y = SM_Y; y < SM_Y + WORLD_H; y++) for (int x = SM_X; x < SM_X + WORLD_W; x++) if (lcd.readPixel(x, y) == (uint16_t)TFT_YELLOW) n++; check(n > 150, "map: the footprint line and the pass track are drawn"); }
      tap(SP3_ALARM_X + 60, SATB_Y + 30); check(!satMapPeak, "SHOW NOW switches the map to the present time"); { const uint32_t d0 = satMapDrawnUnix; sim::us += 20000000ull; run(1500); check(satMapDrawnUnix > d0, "NOW: the map follows the satellite (redrawn every 15 s)"); } shot("14b_sat_map_now");
      tap(SP3_ALARM_X + 60, SATB_Y + 30); check(satMapPeak, "SHOW PEAK switches back"); { const uint32_t d0 = satMapDrawnUnix; sim::us += 20000000ull; run(1500); check(satMapDrawnUnix == d0, "PEAK: a fixed picture, not redrawn"); }
      // karşı istasyon
      tap(SP3_DOP_X + 60, SATB_Y + 30); check(screen == SCR_KEYBOARD && kbPurpose == KB_SAT_DX, "DX LOC opens the keyboard"); typeText("XX"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "an invalid locator is refused"); tapKeyCode(KEY_CANCEL);
      { char g[8]; maidenhead(homeLat, homeLon, g); g[4] = 0; tap(SP3_DOP_X + 60, SATB_Y + 30); typeText(g); tapKeyCode(KEY_OK);
        check(screen == SCR_SAT_MAP && satDxSet && sim::nvs["airradar/satdx"] == g, "DX locator stored");
        check(satMutSelHave && satMutSelA <= sp0.aos + 60 && satMutSelB + 60 >= sp0.los, "a station in our own square shares (nearly) the whole pass"); shot("14c_sat_map_dx_near"); }
      tap(SP3_DOP_X + 60, SATB_Y + 30); for (int i = 0; i < 6; i++) tapKeyCode(KEY_DEL); typeText("QF56"); tapKeyCode(KEY_OK); check(satDxSet && satMutTooFar && !satMutSelHave && satMutNextIdx < 0, "Sydney: too far for any common view"); shot("14d_sat_map_dx_far");
      // orta uzaklık: bildirilen aralığın uçları gerçekten ortak görüşün uçları mı
      { double la, lo; gridToLatLon("IO91", la, lo); snprintf(satDxGrid, sizeof satDxGrid, "IO91"); satDxLat = la; satDxLon = lo; satDxSet = true; int found = 0, good = 0;
        for (int i = 0; i < satPassCount; i++) { if (satPasses[i].sat != sat0) continue; if (!satMutualScan(sat0, satPasses[i].aos, satPasses[i].los)) continue; found++; SatLook k;
          bool ok = satMutA >= satPasses[i].aos && satMutB <= satPasses[i].los; satLookAt(satOrbits[sat0], (double)satMutA, la, lo, 0, k); ok = ok && k.elDeg > 0; satLookAt(satOrbits[sat0], (double)satMutB, la, lo, 0, k); ok = ok && k.elDeg > 0;
          if (satMutA >= satPasses[i].aos + 20) { satLookAt(satOrbits[sat0], (double)satMutA - 20, la, lo, 0, k); ok = ok && k.elDeg <= 0.3; }
          if (satMutB + 20 <= satPasses[i].los) { satLookAt(satOrbits[sat0], (double)satMutB + 20, la, lo, 0, k); ok = ok && k.elDeg <= 0.3; }
          satLookAt(satOrbits[sat0], (double)satMutElUnix, la, lo, 0, k); ok = ok && fabs(k.elDeg - satMutEl) < 0.01; if (ok) good++; }
        printf("  London (IO91, %.0f km): common view in %d of this satellite's passes\n", distanceKm(homeLat, homeLon, la, lo), found); check(found > 0 && good == found, "common window: both ends and the other station's highest point agree with a direct calculation");
        satMutualCompute(); showScreen(SCR_SAT_MAP); shot("14e_sat_map_dx_london"); }
      tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SAT_PASS && satSelPass.aos == sp0.aos, "MAP BACK -> the same pass page"); shot("13_sat_pass_ctcss");
      // uydu sayfasından: şu an + ilk ortak geçiş
      tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SAT_INFO, "(pass BACK)"); tap(240, 168); check(screen == SCR_SAT_MAP && !satMapFromPass && !satMapPeak, "satellite page: the NOW box opens the live MAP"); shot("14f_sat_map_live");
      if (satMutNextIdx >= 0) { const int ni = satMutNextIdx; const uint32_t na = satPasses[ni].aos; check(satPasses[ni].sat == sat0 && satMutNextA >= na && satMutNextB <= satPasses[ni].los && satMutNextB - satMutNextA >= 30, "NEXT: the first listed pass with a common window"); tap(240, 350); check(screen == SCR_SAT_PASS && satSelPass.aos == na, "tap on NEXT opens that pass"); tap(SP3_BACK_X + 60, SATB_Y + 30); tap(240, 168); }
      else check(false, "NEXT: a common pass with London was expected in the list");
      tap(SP3_DOP_X + 60, SATB_Y + 30); for (int i = 0; i < 6; i++) tapKeyCode(KEY_DEL); tapKeyCode(KEY_OK); check(screen == SCR_SAT_MAP && !satDxSet && sim::nvs["airradar/satdx"] == "", "an empty locator removes the other station"); shot("14g_sat_map_nodx");
      tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SAT_INFO, "MAP BACK -> satellite page");
      // özel uydunun CTCSS tonu
      { satCustom[0].toneDHz = 885; satSyncTable(); saveSettings(); check(SAT_LIST[SAT_FIXED_COUNT].toneDHz == 885 && sim::nvs["airradar/stn0"] == "885", "custom satellite: CTCSS tone kept and saved"); satCustom[0].toneDHz = 0; satSyncTable(); saveSettings(); }
      tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SAT, "(back on the pass list)"); }
  tap(LB_MENU_X + 40, LB_Y + 20); { int ids[6]; check(menuItems(ids) == 3 && ids[0] == MI_HOME && ids[1] == MI_SETTINGS && ids[2] == MI_BACK, "satellite menu: HOME, SATELLITE SETTINGS, BACK"); } shot("13e_sat_menu");
  tapMenu(1); check(screen == SCR_SETTINGS && settingRowCount() == 6, "satellite settings: six rows (v5.20: DOPPLER STEP, 2 custom)"); shot("13f_sat_settings");
  { const int n0 = satPassCount; tap(240, setY(SSET_MINEL)); check(satMinElIdx == 1, "LOWEST PASS SHOWN row"); run(8000); bool ok = true; for (int i = 0; i < satPassCount; i++) if (satPasses[i].maxElDeg < 10.0f) ok = false; check(ok && satPassCount < n0 && satPassCount > 5, "passes recalculated for the new minimum"); printf("  passes above 5 deg: %d, above 10 deg: %d\n", n0, satPassCount);
    tap(240, setY(SSET_ALARM)); check(satAlarmIdx == 2, "ALARM row"); tap(240, setY(SSET_SATS)); check(screen == SCR_SAT_PICK, "SATELLITES row opens the picker"); shot("13g_sat_pick");
    tap(240, setY(0)); check(!(satEnabled & 1) && sim::nvs.count("airradar/smask") == 1, "picker: ISS switched off and stored"); run(8000); ok = true; for (int i = 0; i < satPassCount; i++) if (satPasses[i].sat == 0) ok = false; check(ok && satPassCount > 3, "its passes are gone from the list");
    tap(SATB_NEXT_X + 30, SATB_Y + 30); check(satPickPage == 1, "picker: second page"); shot("13h_sat_pick_p2"); tap(240, setY(3)); check(satEnabled == 0xFFFE, "picker: empty rows do nothing"); tap(SATB_PREV_X + 30, SATB_Y + 30); tap(240, setY(0)); check(satEnabled == 0xFFFF, "ISS back on");
    tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SETTINGS, "picker BACK -> settings"); tap(240, setY(SSET_MINEL)); tap(240, setY(SSET_MINEL)); tap(240, setY(SSET_MINEL)); check(satMinElIdx == 0, "minimum back to 5 deg"); }
  tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_MENU, "settings BACK -> menu"); tapMenu(2); check(screen == SCR_SAT, "menu BACK -> pass list"); run(8000);
  tap(240, SATL_Y0 + 10); pressBoot(); check(screen == SCR_SAT, "BOOT on a satellite page -> pass list");
  tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(0); check(screen == SCR_HOME, "satellite menu HOME"); tapHome(3); run(4000); check(sim::celestrak == 1 && sim::celestrakCat == 4, "second visit: no new download (data is fresh)"); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(0);
  { sim::celestrakCode = 403; sim::us += 13ull * 3600 * 1000000ull; tapHome(3); run(6000); check(sim::celestrak == 2 && sim::celestrakCat == 4 && satHttp == 403, "after 13 h a refresh is tried; on an error nothing else is requested"); check(satPassCount > 10 && satHaveMask == SIMMASK, "the stored orbit data stays in use"); shot("13i_sat_error");
    sim::us += 3ull * 3600 * 1000000ull; run(6000); check(sim::celestrak == 2, "no retry for six hours after an error"); sim::celestrakCode = 200; sim::us += 4ull * 3600 * 1000000ull; run(8000); check(sim::celestrak == 3 && satHttp == 0, "then it tries again and recovers"); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(0); check(screen == SCR_HOME, "back on HOME"); }
  // ---- common settings
  // ---- ham radio
  tapHome(5); check(screen == SCR_HAM && appMode == MODE_HOME, "HOME > HAM RADIO (not a mode)"); shot("20_ham");
  { char loc[8]; maidenhead(41.0082, 28.9784, loc); check(!strcmp(loc, "KN41la"), "locator of Istanbul is KN41la"); maidenhead(40.65, 35.78, loc); check(!strcmp(loc, "KN70vp"), "locator KN70vp"); maidenhead(-33.87, 151.21, loc); check(!strcmp(loc, "QF56od"), "locator of Sydney is QF56od");
    uint32_t r = 0, s = 0; bool ok = sunRiseSet(1782032400.0, 41.0082, 28.9784, r, s); printf("  Istanbul 21 Jun: rise %+ld s, set %+ld s from the almanac; ", (long)r - 1782009120L, (long)s - 1782063540L); check(ok && labs((long)r - 1782009120L) < 180 && labs((long)s - 1782063540L) < 180, "sunrise and sunset, Istanbul 21 June (within 3 min of 05:32 / 20:39)");
    ok = sunRiseSet(1797843600.0, 41.0082, 28.9784, r, s); printf("21 Dec: rise %+ld s, set %+ld s\n", (long)r - 1797830700L, (long)s - 1797863760L); check(ok && labs((long)r - 1797830700L) < 180 && labs((long)s - 1797863760L) < 180, "sunrise and sunset, Istanbul 21 December (within 3 min of 08:25 / 17:36)");
    check(!sunRiseSet(1782032400.0, 78.0, 15.0, r, s), "no sunrise or sunset in the polar day");
    double decl, sub; sunPosition(1782032400.0, decl, sub); check(fabs(decl - 23.43) < 0.1, "sun declination at the June solstice"); sunPosition(1774017960.0, decl, sub); check(fabs(decl) < 0.1, "declination zero at the March equinox");
    sunPosition(1793707200.0, decl, sub); printf("  3 Nov 12:00 UTC: sun over longitude %.2f (almanac about -4.1)\n", sub); check(fabs(sub + 4.1) < 0.3, "sub-solar longitude includes the equation of time");
    double km, brg; greatCircle(41.0082, 28.9784, 40.75, -73.97, km, brg); check(fabs(km - 8070) < 60 && fabs(brg - 309) < 3, "distance and bearing Istanbul > New York"); }
  // HAM TOOLS (v4.9)
  { check(screen == SCR_HAM, "on the HAM RADIO menu"); tapHam(5); check(screen == SCR_HAM_TOOLS, "HAM RADIO > TOOLS"); shot("20b_ham_tools");
    double la, lo; check(gridToLatLon("JO62", la, lo) && fabs(la - 52.5) < 1e-9 && fabs(lo - 13.0) < 1e-9, "JO62 -> centre 52.5 N 13.0 E"); check(gridToLatLon("km68ab", la, lo) && fabs(la - 38.0625) < 1e-6 && fabs(lo - 32.041667) < 1e-5, "KM68ab -> 38.0625 N 32.0417 E");
    check(!gridToLatLon("ZZ99", la, lo) && !gridToLatLon("JO6", la, lo) && !gridToLatLon("JO62zz", la, lo) && !gridToLatLon("J062", la, lo), "invalid locators are rejected");
    { char me[8]; maidenhead(52.5, 13.0, me); check(!strncmp(me, "JO62", 4), "consistent with the locator the device shows for a position"); }
    tap(hamTileX(0) + 73, hamTileY(0) + 54); check(screen == SCR_HAM_GRID, "GRID & BEARING"); tap(240, setY(2) + 20); check(screen == SCR_KEYBOARD && kbPurpose == KB_GRID, "TARGET LOCATOR opens the keyboard"); typeText("zz99"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "an invalid locator stays on the keyboard"); for (int k = 0; k < 4; k++) tapKeyCode(KEY_DEL);
    typeText("jo62"); tapKeyCode(KEY_OK); check(screen == SCR_HAM_GRID && !strcmp(gridTarget, "JO62"), "locator accepted and shown in capitals"); shot("20c_ham_grid");
    { double km, brg; greatCircle(homeLat, homeLon, 52.5, 13.0, km, brg); printf("  home -> JO62: %.0f km, %.0f deg; long path %.0f km\n", km, brg, 2 * M_PI * 6371.0 - km); check(km > 1500 && km < 1900 && brg > 300 && brg < 335, "Istanbul to Berlin: about 1700 km to the north-west"); }
    tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM_TOOLS, "grid BACK -> tools");
    tap(hamTileX(1) + 73, hamTileY(1) + 54); check(screen == SCR_HAM_CALC && calcFreqMHz == 145.0, "ANTENNA & RF CALCULATOR"); shot("20d_ham_calc"); tap(240, setY(0) + 20); check(kbPurpose == KB_CALC_FREQ, "FREQUENCY row"); typeText("0"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "0 MHz is refused"); tapKeyCode(KEY_DEL); typeText("14,2"); tapKeyCode(KEY_OK); check(screen == SCR_HAM_CALC && fabs(calcFreqMHz - 14.2) < 1e-9, "14,2 is read as 14.2 MHz");
    tap(240, setY(1) + 20); typeText("100"); tapKeyCode(KEY_OK); check(calcPowerW == 100.0, "power 100 W"); tap(240, setY(2) + 20); typeText("2"); tapKeyCode(KEY_OK); check(calcSwr == 2.0 && screen == SCR_HAM_CALC, "SWR 2"); shot("20e_ham_calc_set");
    tap(240, setY(2) + 20); typeText("0.5"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "SWR below 1 is refused"); tapKeyCode(KEY_CANCEL); check(screen == SCR_HAM_CALC && calcSwr == 2.0, "cancel keeps the value"); calcFreqMHz = 145.0; calcPowerW = 5.0; calcSwr = 1.5;
    tap(SET_BACK_X + 60, SET_BACK_Y + 30); tap(hamTileX(2) + 73, hamTileY(2) + 54); check(screen == SCR_HAM_REF && refPage == 0, "PHONETIC ALPHABET"); shot("20f_ham_phonetic"); tap(SATB_NEXT_X + 20, SATB_Y + 30); check(refPage == 1, "> Q codes"); shot("20g_ham_qcodes"); tap(SATB_NEXT_X + 20, SATB_Y + 30); check(refPage == 2, "> RST"); shot("20h_ham_rst"); tap(SATB_NEXT_X + 20, SATB_Y + 30); check(refPage == 0, "wraps round");
    tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_HAM_TOOLS, "reference BACK -> tools"); tapHamTile(TL_REF); check(screen == SCR_HAM_REF && refPage == 0, "v5.49: REFERENCE opens on the phonetic page again"); tap(SET_BACK_X + 60, SATB_Y + 30); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM, "tools BACK -> HAM RADIO"); }
  // ---- v5.2: LOGBOOK
  { auto wipe = [](int n) { for (int k = 0; k < n; k++) tapKeyCode(KEY_DEL); }; char rec[448];
    tapHam(6); check(screen == SCR_LOG && qsoCount == 0 && appMode == MODE_HOME, "HAM RADIO > LOGBOOK: empty at first"); shot("27_log_empty");
    tap(LOG_NEW_X + 30, LOG_BTN_Y + 30); check(screen == SCR_KEYBOARD && kbPurpose == KB_LOG_CALL, "NEW asks for the callsign"); typeText("x"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD && qsoCount == 0, "a callsign that is too short is refused"); tapKeyCode(KEY_CANCEL); check(screen == SCR_LOG && qsoCount == 0, "cancel: nothing added");
    tap(LOG_NEW_X + 30, LOG_BTN_Y + 30); typeText("ta1abc"); tapKeyCode(KEY_OK);
    check(screen == SCR_LOG_QSO && qsoCount == 1 && qsoSel == 0 && !strcmp(qsoLog[0].call, "TA1ABC") && qsoLog[0].freqHz == 145500000 && qsoLog[0].mode == 0 && !strcmp(qsoLog[0].rstS, "59") && !strcmp(qsoLog[0].rstR, "59") && labs((long)qsoLog[0].utc - sim_time(0)) <= 1, "the contact is added with the time of now, 145.500 FM, 59 / 59");
    check(sim::files.count("/qso.dat") && sim::files["/qso.dat"].size() == FS_CRC_HEADER_SIZE + sizeof(Qso) && !qsoDirty, "and stored in a file at once");
    tap(240, setY(LQ_MODE)); tap(240, setY(LQ_MODE)); check(qsoLog[0].mode == 2 && !strcmp(qsoLog[0].rstS, "599") && !strcmp(qsoLog[0].rstR, "599"), "MODE steps to CW: untouched reports become 599");
    tap(240, setY(LQ_FREQ)); check(kbPurpose == KB_LOG_FREQ && !strcmp(kbText, "145.5000"), "FREQUENCY opens with the current value"); wipe(8); typeText("9999"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "9999 MHz is refused"); wipe(4); typeText("7,030"); tapKeyCode(KEY_OK); check(screen == SCR_LOG_QSO && qsoLog[0].freqHz == 7030000, "7,030 is read as 7.030 MHz");
    tap(240, setY(LQ_RSTR)); wipe(3); typeText("579"); tapKeyCode(KEY_OK); check(!strcmp(qsoLog[0].rstR, "579"), "REPORT RECEIVED 579"); tap(240, setY(LQ_RSTS)); wipe(3); typeText("5x"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "letters in a report are refused"); tapKeyCode(KEY_CANCEL);
    tap(240, setY(LQ_NOTE)); typeText("park"); tapKeyCode(KEY_OK); check(!strcmp(qsoLog[0].note, "park") && screen == SCR_LOG_QSO, "NOTE"); tap(240, setY(LQ_TIME)); check(screen == SCR_KEYBOARD && kbPurpose == KB_LOG_TIME, "v5.20: TIME row opens the UTC editor"); tapKeyCode(KEY_CANCEL); check(screen == SCR_LOG_QSO, "cancel: back on the contact"); shot("27b_log_contact");
    { const size_t n = qsoAdif(0, rec, sizeof(rec)); std::string a(rec, n); auto has = [&](const char* w) { return a.find(w) != std::string::npos; };
      check(has("<CALL:6>TA1ABC ") && has("<BAND:3>40m ") && has("<FREQ:6>7.0300 ") && has("<MODE:2>CW ") && has("<RST_SENT:3>599 ") && has("<RST_RCVD:3>579 ") && has("<COMMENT:4>park ") && has("<QSO_DATE:8>20") && has("<TIME_ON:6>") && has("<MY_GRIDSQUARE:6>KN41") && a.rfind("<EOR>\r\n") == a.size() - 7, "ADIF record: call, band from the frequency, mode, reports, comment, date, time, own locator");
      qsoLog[0].mode = 4; a.assign(rec, qsoAdif(0, rec, sizeof(rec))); check(has("<MODE:12>DIGITALVOICE <SUBMODE:3>DMR "), "DMR is written as DIGITALVOICE / DMR"); qsoLog[0].mode = 8; a.assign(rec, qsoAdif(0, rec, sizeof(rec))); check(has("<MODE:4>MFSK <SUBMODE:3>FT4 "), "FT4 as MFSK / FT4"); qsoLog[0].freqHz = 150000000; a.assign(rec, qsoAdif(0, rec, sizeof(rec))); check(!has("<BAND"), "outside the amateur bands: no BAND field"); qsoLog[0].freqHz = 7030000; qsoLog[0].mode = 2;
      a.assign(rec, qsoAdif(-1, rec, sizeof(rec))); check(has("<ADIF_VER:5>3.1.4 ") && has("<PROGRAMID:13>HamDeck ESP32 ") && has("<EOH>"), "ADIF header"); }
    tap(LQ_BACK_X + 60, LOG_BTN_Y + 30); check(screen == SCR_LOG, "contact BACK -> list");
    for (int k = 0; k < 9; k++) { char cs[12]; snprintf(cs, sizeof(cs), "dl%dxyz", k); tap(LOG_NEW_X + 30, LOG_BTN_Y + 30); typeText(cs); tapKeyCode(KEY_OK); tap(LQ_BACK_X + 60, LOG_BTN_Y + 30); }
    check(qsoCount == 10 && qsoLog[9].freqHz == 7030000 && qsoLog[9].mode == 2 && !strcmp(qsoLog[9].rstS, "599"), "a new contact takes frequency and mode from the one before"); shot("27c_log_list");
    tap(LOG_NEXT_X + 30, LOG_BTN_Y + 30); check(qsoPage == 1, "> next page"); tap(LOG_NEXT_X + 30, LOG_BTN_Y + 30); check(qsoPage == 1, "no page after the last"); tap(240, LOG_VY0 + 2 * LOG_VH + 10); check(screen == SCR_LOG_QSO && qsoSel == 0, "page 2, third row is the oldest contact (7 rows a page)");
    tap(LQ_DEL_X + 60, LOG_BTN_Y + 30); check(qsoCount == 10 && screen == SCR_LOG_QSO, "DELETE: first tap asks"); tap(LQ_DEL_X + 60, LOG_BTN_Y + 30); check(qsoCount == 9 && screen == SCR_LOG && !strcmp(qsoLog[0].call, "DL0XYZ"), "second tap deletes it");
    tap(LOG_PREV_X + 30, LOG_BTN_Y + 30); check(qsoPage == 0, "< previous page"); tap(240, LOG_VY0 + 10); check(qsoSel == 8 && !strcmp(qsoLog[qsoSel].call, "DL8XYZ"), "first row is the newest"); tap(LQ_DEL_X + 60, LOG_BTN_Y + 30); sim::us += 5000000ull; tap(LQ_DEL_X + 60, LOG_BTN_Y + 30); check(qsoCount == 9, "a second tap after 4 seconds asks again"); tap(LQ_BACK_X + 60, LOG_BTN_Y + 30);
    qsoLoaded = false; qsoCount = 0; qsoLoad(); check(qsoCount == 9 && !strcmp(qsoLog[8].call, "DL8XYZ") && qsoLog[8].freqHz == 7030000, "the logbook is read back from the file (as after a restart)");
    { const int c0 = qsoCount; qsoCount = QSO_MAX; char e[64] = ""; check(qsoAdd("TA1FUL", 145.5, 0, "59", "59", "", e, sizeof(e)) < 0 && strstr(e, "full"), "a full logbook refuses new contacts instead of dropping old ones"); qsoCount = c0; qsoDirty = false; }
    pressBoot(); check(screen == SCR_HOME, "BOOT on the logbook -> HOME"); tapHome(5); } tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HOME, "HAM RADIO HOME button"); tap(homeTileX(HT_CLOCK) + 70, homeTileY(HT_CLOCK) + 50); check(screen == SCR_HAM_CLOCK && appMode == MODE_HOME, "HOME > CLOCK"); run(1500); shot("21_ham_clock"); tap(240, 440); check(screen == SCR_HOME, "clock BACK -> HOME"); tapHome(5);
  // ---- v5.3: PREFIX LOOKUP and MORSE TRAINER
  { char blk[12]; auto is = [&](const char* call, const char* want) { const char* n = pfxLookup(call, blk, sizeof(blk)); const bool ok = want ? (n && !strcmp(n, want)) : n == nullptr; if (!ok) printf("    prefix %s -> %s\n", call, n ? n : "(none)"); return ok; };
    check(screen == SCR_HAM, "on the HAM RADIO menu"); tapHam(5); check(screen == SCR_HAM_TOOLS, "TOOLS"); shot("20b_ham_tools"); check(TOOL_ITEMS == 7, "v5.50: TOOLS has seven tiles"); showScreen(SCR_DX_MENU); tapHamTile(3); check(screen == SCR_HAM_PREFIX, "v5.49: DX & LOG > PREFIX LOOKUP"); shot("20i_prefix_empty");
    check(is("TA1ABC", "Turkey") && !strcmp(blk, "TA - TC") && is("YM3KA", "Turkey") && !strcmp(blk, "YM") && is("ta6sst-7", "Turkey") && is("TA1ABC/P", "Turkey") && is("TA1ABC/MM", "Turkey") && is("DL/TA1ABC", "Germany") && is("TA1ABC/DL", "Germany"), "Turkey; SSID and /P are ignored; DL/TA1ABC is Germany");
    check(is("DL1ABC", "Germany") && is("G4ABC", "England (United Kingdom)") && is("GM3XYZ", "Scotland") && is("MW0AAA", "Wales") && is("2E0AAA", "United Kingdom") && is("F5ABC", "France") && is("TK5AB", "Corsica (France)") && is("I2ABC", "Italy") && is("IS0ABC", "Sardinia (Italy)") && is("EA3ABC", "Spain") && is("EA8ABC", "Canary Islands (Spain)") && is("SV1ABC", "Greece") && is("SV9ABC", "Crete (Greece)") && is("OH2AB", "Finland") && is("OH0AB", "Aland Islands (Finland)") && is("HB9ABC", "Switzerland") && is("HB0ABC", "Liechtenstein") && is("9A1A", "Croatia") && is("LZ1AB", "Bulgaria") && is("YO3AB", "Romania") && is("5B4AB", "Cyprus") && is("1B1AB", "Northern Cyprus (unofficial)") && is("ZB2AB", "Gibraltar") && is("ZD9AB", "United Kingdom (overseas)"), "Europe, with the regions amateurs count separately");
    check(is("K1ABC", "United States") && is("W1AW", "United States") && is("N0AX", "United States") && is("AA1A", "United States") && is("KH6AB", "Hawaii (USA)") && is("KL7AB", "Alaska (USA)") && is("KP4AB", "Puerto Rico") && is("VE3ABC", "Canada") && is("XE1AB", "Mexico") && is("PY2AB", "Brazil") && is("LU1AB", "Argentina") && is("JA1ABC", "Japan") && is("7K1AB", "Japan") && is("BY1AB", "China") && is("BV2AB", "Taiwan") && is("VK2AB", "Australia") && is("ZL1AB", "New Zealand") && is("ZS6AB", "South Africa") && is("4X1AB", "Israel") && is("A61AB", "United Arab Emirates") && is("UA3ABC", "Russia") && is("UA9ABC", "Russia (Asiatic)") && is("R9AB", "Russia (Asiatic)") && is("R3AB", "Russia") && is("UR5AB", "Ukraine") && is("3DA0AB", "Eswatini") && is("3D2AB", "Fiji") && is("ST2AB", "Sudan") && is("SU1AB", "Egypt"), "the rest of the world, including the split 3D and SS-ST blocks");
    check(is("QA1AB", nullptr) && is("", nullptr) && is("TA", "Turkey") && is("9", nullptr) && is("G", "England (United Kingdom)"), "unallocated series give nothing; a bare prefix works");
    { int bad = 0; char lo[4], hi[4]; for (int i = 0; i < PFX_COUNT; i++) { snprintf(lo, 4, "%s", PFX[i].from); snprintf(hi, 4, "%s", PFX[i].to); if (strlen(PFX[i].from) != strlen(PFX[i].to) || strcmp(lo, hi) > 0 || !PFX[i].name[0] || strlen(PFX[i].name) > 38) { bad++; printf("    bad row %s-%s\n", lo, hi); } } check(bad == 0 && PFX_COUNT > 300, "every row of the prefix table is well formed"); }
    tap(240, setY(0)); check(screen == SCR_KEYBOARD && kbPurpose == KB_PREFIX, "the row opens the keyboard"); typeText("ta1abc"); tapKeyCode(KEY_OK); check(screen == SCR_HAM_PREFIX && !strcmp(pfxInput, "TA1ABC"), "typed callsign is looked up"); shot("20j_prefix");
    tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_DX_MENU, "v5.49: prefix BACK -> DX & LOG"); showScreen(SCR_HAM_TOOLS); tapHamTile(TL_MORSE); check(screen == SCR_HAM_MORSE && !morsePlaying && morseText[0] == 0 && morseSpeedIdx == 2 && morseToneIdx == 1 && morseContent == 0, "TOOLS > MORSE TRAINER: 15 WPM, 600 Hz, letters"); shot("20k_morse");
    check(!strcmp(morseCode('a'), ".-") && !strcmp(morseCode('Q'), "--.-") && !strcmp(morseCode('0'), "-----") && !strcmp(morseCode('5'), ".....") && !strcmp(morseCode('/'), "-..-.") && !strcmp(morseCode('?'), "..--..") && morseCode(' ') == nullptr, "Morse table");
    auto play = [](const char* t, int speedIdx) { snprintf(morseText, sizeof(morseText), "%s", t); morseSpeedIdx = (uint8_t)speedIdx; if (!morseStart()) return 0u; for (int k = 0; k < 4000 && morsePlaying; k++) { audioTail = audioHead; morseService(); } return (unsigned)morseSamples; };
    check(play("PARIS", 4) == 46u * 960u && !morsePlaying, "PARIS at 20 WPM: 46 units of 60 ms (the word minus its trailing word space)"); check(play("E E", 4) == 12u * 960u, "a word space is 7 units"); check(play("E", 0) == 4u * 1920u, "10 WPM: the unit is 120 ms");
    { const uint8_t v0 = sndVol; sndVol = 0; check(play("E", 4) == 0u && !morsePlaying, "muted: nothing is played"); sndVol = v0; } morseSpeedIdx = 2; morseText[0] = 0;
    tap(MB_NEW_X + 30, MB_Y + 30); check(strlen(morseText) == 5 && morsePlaying && !morseShown, "NEW: five random letters, playing, hidden"); { bool letters = true; for (const char* c = morseText; *c; c++) if (!isupper((unsigned char)*c)) letters = false; check(letters, "letters only"); } shot("20l_morse_hidden");
    { char t0[28]; strcpy(t0, morseText); tap(MB_SHOW_X + 30, MB_Y + 30); check(morseShown && !strcmp(t0, morseText), "SHOW reveals the same text"); shot("20m_morse_shown"); tap(MB_REP_X + 30, MB_Y + 30); check(morsePlaying && !strcmp(t0, morseText) && morseSamples < 4000, "REPEAT plays it again from the start"); }
    tap(240, msY(MSE_SPEED)); check(morseSpeedIdx == 3 && sim::nvs["airradar/mwpm"] == "3" && !morsePlaying, "SPEED: next step, stored; playing stops"); tap(240, msY(MSE_TONE)); check(morseToneIdx == 2 && sim::nvs["airradar/mhz"] == "2", "TONE"); tap(240, msY(MSE_CONTENT)); tap(240, msY(MSE_CONTENT)); tap(240, msY(MSE_CONTENT)); check(morseContent == 3 && sim::nvs["airradar/mcon"] == "3", "PRACTICE: callsigns");
    tap(MB_NEW_X + 30, MB_Y + 30); { int d = 0; for (const char* c = morseText; *c; c++) if (isdigit((unsigned char)*c)) d++; check(d == 1 && strlen(morseText) >= 4 && strlen(morseText) <= 6 && !morseShown, "a random callsign has one digit"); }
    tap(240, msY(MSE_CONTENT)); tap(MB_NEW_X + 30, MB_Y + 30); check(strchr(morseText, ' ') != nullptr, "words: two abbreviations");
    tap(120, msY(MSE_IO)); check(screen == SCR_KEYBOARD && kbPurpose == KB_MORSE_TEXT, "PLAY YOUR OWN TEXT opens the keyboard"); typeText("cq de ta6sst"); tapKeyCode(KEY_OK); check(screen == SCR_HAM_MORSE && !strcmp(morseText, "CQ DE TA6SST") && morseShown && morsePlaying, "typed text is played and shown"); shot("20n_morse_text");
    // ---- v5.4: Morse decoder (microphone)
    { srand(7); auto feed = [](const char* text, int unit, int jitter, int amp) { auto seg = [&](bool on, int units) { const int n = units * unit + (jitter ? (rand() % (2 * jitter + 1)) - jitter : 0); for (int i = 0; i < n; i++) cwBlock(on ? amp + rand() % 200 : 30 + rand() % 40, on ? true : (rand() % 10 == 0)); };
        for (const char* c = text; *c; c++) { const char* code = morseCode(*c); if (!code) { seg(false, 4); continue; } for (const char* e = code; *e; e++) { seg(true, *e == '-' ? 3 : 1); if (e[1]) seg(false, 1); } seg(false, 3); } seg(false, 10); };
      auto got = [](const char* want, const char* what) { const bool ok = !strcmp(cwText, want); if (!ok) printf("    decoder: got \"%s\", wanted \"%s\"\n", cwText, want); check(ok, what); };
      cwReset(); feed("CQ CQ DE TA6SST K", 15, 0, 3000); got("CQ CQ DE TA6SST K", "decoder, clean keying at 20 WPM"); check((int)lroundf(300.0f / cwDit) == 20, "and it reports 20 WPM");
      cwReset(); feed("PARIS PARIS 5NN TU", 8, 1, 2500); got("PARIS PARIS 5NN TU", "37 WPM with timing jitter");
      cwReset(); feed("VVV DE TA1ABC/P = 73", 30, 2, 1500); got("VVV DE TA1ABC/P = 73", "10 WPM, with / and =");
      cwReset(); feed("TEST DE TA6SST", 12, 1, 4000); got("TEST DE TA6SST", "a text that starts with a dash (speed not known yet)");
      cwReset(); feed("CQ TEST", 15, 0, 3000); feed("DE TA6SST TA6SST K", 9, 0, 3000); check(strstr(cwText, "CQ TEST") == cwText && strstr(cwText, "TA6SST K") != nullptr, "a second, faster sender is followed after a few characters"); printf("    speed change: \"%s\"\n", cwText); check(strstr(cwText, "CQ TEST DE TA6SST") != nullptr, "v5.20.1: the word gap is kept when the sender speeds up");
      { auto farn = [](const char* text, int unit, int cg, int wg) { auto seg = [&](bool on, int n) { for (int i = 0; i < n; i++) cwBlock(on ? 3000 + rand() % 200 : 30 + rand() % 40, on); };
          for (const char* c = text; *c; c++) { const char* code = morseCode(*c); if (!code) { seg(false, wg - cg); continue; } for (const char* e = code; *e; e++) { seg(true, *e == '-' ? 3 * unit : unit); if (e[1]) seg(false, unit); } seg(false, cg); } seg(false, 3 * wg); };
        cwReset(); farn("CQ CQ DE TA6SST TA6SST K", 15, 110, 260); printf("    farnsworth 20/8: \"%s\"\n", cwText); { const size_t L = strlen(cwText); check(L >= 18 && !strcmp(cwText + L - 18, "DE TA6SST TA6SST K"), "v5.20: Farnsworth spacing (20 WPM letters, long gaps): once a few letter gaps are learned they are not read as word gaps"); } }
      cwReset(); for (int i = 0; i < 3000; i++) cwBlock(30 + rand() % 60, rand() % 6 == 0); check(cwLen == 0, "room noise alone decodes nothing");
      // the whole chain on samples: tone + noise -> Goertzel blocks -> text
      auto audio = [](const char* text, int hz, int amp, int noise) { static int16_t buf[320]; int n = 0; double ph = 0; auto seg = [&](bool on, int units) { for (int i = 0; i < units * 960; i++) { ph += 2 * M_PI * hz / 16000.0; buf[n++] = (int16_t)((on ? sin(ph) * amp : 0) + (noise ? (rand() % (2 * noise + 1)) - noise : 0)); if (n == 320) { micProcess(buf, n); n = 0; cwDrain(); } } };
        for (const char* c = text; *c; c++) { const char* code = morseCode(*c); if (!code) { seg(false, 4); continue; } for (const char* e = code; *e; e++) { seg(true, *e == '-' ? 3 : 1); if (e[1]) seg(false, 1); } seg(false, 3); } seg(false, 10); };
      micTail = micHead; cwReset(); audio("CQ DE TA6SST", 700, 3000, 300); got("CQ DE TA6SST", "samples: 700 Hz tone in noise is decoded");
      cwReset(); audio("SOS K", 480, 1500, 200); got("SOS K", "a 480 Hz tone"); cwReset(); audio("SOS K", 1040, 1500, 200); got("SOS K", "a 1040 Hz tone");
      cwReset(); audio("SOS", 700, 0, 3000); check(cwLen == 0, "loud noise without a tone decodes nothing"); cwReset(); audio("SOS", 2500, 3000, 100); check(cwLen == 0, "a 2500 Hz tone is outside the range and ignored");
      cwReset(); audio("SOS K", 1600, 1500, 200); got("SOS K", "a 1600 Hz tone (range widened to 1750 Hz)");
      // v5.4.2: recordings from the board (serial diagnostics): "73" played from a phone; quiet clicks came first
      { auto replay = [](const char* path) { FILE* f = fopen(path, "r"); if (!f) return false; char ln[400]; cwReset(); while (fgets(ln, sizeof(ln), f)) { const char* c = strstr(ln, "CW a="); if (!c) continue; const char* pk = strstr(c, "pk="); const char* pat = strstr(c, "dit="); if (!pk || !pat) continue; const int peak = atoi(pk + 3); pat += 7; for (const char* q = pat; *q == '#' || *q == '-' || *q == '.' || *q == '+'; q++) { if (*q == '#') cwBlock(peak < 1000 ? 250 : 4000, true); else if (*q == '-') cwBlock(peak < 1000 ? 30 : 300, true); else cwBlock(20, false); } } fclose(f); for (int i = 0; i < 400; i++) cwBlock(20, false); return true; };
        check(replay(SIM_DIR "/veri/cw1.txt"), "(first recording found)"); got("73", "board recording 1: clicks before the signal no longer spoil the speed; 73 is read");
        check(replay(SIM_DIR "/veri/cw2.txt"), "(second recording found)"); got("73", "board recording 2: 73"); }
      // the input delivers both microphones in turn (32000 samples a second): detected, one channel is used
      { static int16_t st[320]; audioTail = audioHead; audioLastPushMs = 0; micStride = 0; for (int k = 0; k < 130; k++) { micFeed(st, 320); sim::us += 10000; } check(micStride == 2 && micRate > 30000 && micRate < 34000, "32000 samples a second: two channels in turn");
        auto audio2 = [](const char* text, int hz) { static int16_t buf[320]; int n = 0; double ph = 0; auto seg = [&](bool on, int units) { for (int i = 0; i < units * 960; i++) { ph += 2 * M_PI * hz / 16000.0; const int16_t v = (int16_t)((on ? sin(ph) * 2000 : 0) + (rand() % 301) - 150); buf[n++] = v; buf[n++] = (int16_t)(v / 2); if (n == 320) { micFeed(buf, n); n = 0; cwDrain(); } } };
          for (const char* c = text; *c; c++) { const char* code = morseCode(*c); if (!code) { seg(false, 4); continue; } for (const char* e = code; *e; e++) { seg(true, *e == '-' ? 3 : 1); if (e[1]) seg(false, 1); } seg(false, 3); } seg(false, 10); };
        micTail = micHead; cwReset(); audio2("CQ 73", 700); got("CQ 73", "two-channel input: text, speed and tone are right"); check((int)lroundf(300.0f / cwDit) == 20, "and the speed reads 20 WPM, not 10");
        audioTail = audioHead; audioLastPushMs = 0; micStride = 0; for (int k = 0; k < 70; k++) { micFeed(st, 320); sim::us += 20000; } check(micStride == 1 && micRate > 15000 && micRate < 17000, "16000 samples a second: one channel, used as it is"); }
      // the page
      tap(360, msY(MSE_IO)); check(screen == SCR_HAM_CWRX && micReady && micOn && micAddr == 0x41, "DECODER row opens the page and starts the microphone");
      check(sim::micReg[0x11] == 0x60 && sim::micReg[0x12] == 0x00 && sim::micReg[0x02] == 0xC1 && sim::micReg[0x07] == 0x20 && sim::micReg[0x04] == 0x01 && sim::micReg[0x43] == 0x1A && sim::micReg[0x41] == 0x70 && sim::micReg[0x4B] == 0x0F && sim::micReg[0x00] == 0x41, "ES7210 set up as in the Espressif driver: I2S 16 bit, 16 kHz from MCLK, 30 dB gain"); run(400); shot("20o_cw_listen");
      tap(MB_REP_X + 30, CWB_Y + 30); check(micGainIdx == 3 && sim::micReg[0x43] == 0x1D && sim::micReg[0x46] == 0x1D && sim::nvs["airradar/mgain"] == "3", "GAIN: next step, written to the chip, stored"); tap(MB_REP_X + 30, CWB_Y + 30); tap(MB_REP_X + 30, CWB_Y + 30); tap(MB_REP_X + 30, CWB_Y + 30); check(micGainIdx == 2, "gain goes round");
      // TEST: loop the speaker samples back into the microphone path
      audioTail = audioHead; tap(MB_NEW_X + 30, CWB_Y + 30); check(morsePlaying && !strcmp(morseText, "CQ TEST"), "TEST plays CQ TEST");
      { static int16_t one[1]; for (int k = 0; k < 200000 && (morsePlaying || audioHead != audioTail); k++) { while (audioTail != audioHead) { one[0] = (int16_t)(audioRing[audioTail & (AUDIO_RING - 1)] / 3); audioTail = audioTail + 1; micProcess(one, 1); } morseService(); cwDrain(); } static int16_t z[320]; for (int k = 0; k < 60; k++) { micProcess(z, 320); cwDrain(); } }
      got("CQ TEST", "what the encoder plays, the decoder reads back"); run(500); shot("20p_cw_text");
      tap(MB_SHOW_X + 30, CWB_Y + 30); check(cwLen == 0, "CLEAR empties the text"); { sleepIdx = 1; lastActivityMs = millis(); sim::us += 90ull * 1000000ull; run(300); check(screen == SCR_HAM_CWRX, "the screen does not turn off while decoding"); sleepIdx = 0; }
      tap(MB_BACK_X + 30, CWB_Y + 30); check(screen == SCR_HAM_MORSE && !micOn, "BACK returns to the Morse page and stops listening"); shot("20k_morse"); morseText[0] = 0; }
    tap(MB_BACK_X + 30, MB_Y + 30); check(screen == SCR_HAM_TOOLS && !morsePlaying, "BACK stops the playing"); morseSpeedIdx = 2; morseToneIdx = 1; morseContent = 0; morseSave(); morseText[0] = 0; audioTail = audioHead;
    tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM, "tools BACK -> HAM RADIO"); }
  // ---- v5.5: APRS weather history and graph
  { const int c0 = stationCount; char ln[200]; const int scr0 = screen;
    aprsHandleLine("TA6WX>APRS,TCPIP*,qAC,T2TEST:!4039.00N/03551.00E_090/005g010t050r000p000P000h40b10100", millis());
    { const int i = aprsFindStation("TA6WX"); check(i >= 0 && stations[i].hasWx && wxFind("TA6WX") >= 0 && wxHist[wxFind("TA6WX")].count == 1, "a weather packet starts a history for the station"); selStation = stations[i]; showScreen(SCR_STATION); shot("47_wx_station"); tap(stnBtnX(1, 3) + 20, DET_BTN_Y + 30); check(screen == SCR_APRS_WX, "a weather station has a GRAPH button"); shot("47b_wx_collecting"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_STATION, "graph BACK -> station"); }
    for (int k = 1; k < 30; k++) { sim::us += 10ull * 60 * 1000000ull; snprintf(ln, sizeof(ln), "TA6WX>APRS,TCPIP*,qAC,T2TEST:!4039.00N/03551.00E_090/%03dg%03dt%03dr000p000P000h%02db%05d", 5 + (k * 3) % 11, 12 + (k * 5) % 13, 50 + (k < 15 ? k : 30 - k), 40 + k, 10100 + k * 3); aprsHandleLine(ln, millis()); }
    { const int h = wxFind("TA6WX"); check(h >= 0 && wxHist[h].count == 30, "one point every 10 minutes: 30 points"); const WxPoint& q = wxHist[h].pt[29]; check(q.t10 == (int)lroundf((51 - 32) / 1.8f * 10) && q.p10 == 10187 && q.hum == 69 && q.wind == (int)lroundf((5 + 87 % 11) * 1.609344f), "the last point holds temperature, pressure, humidity and wind");
      sim::us += 2ull * 60 * 1000000ull; aprsHandleLine("TA6WX>APRS,TCPIP*,qAC,T2TEST:!4039.00N/03551.00E_090/004g008t060r000p000P000h50b10200", millis()); check(wxHist[h].count == 30 && wxHist[h].pt[29].p10 == 10200, "a packet within 10 minutes updates the last point instead of adding one"); }
    { const int h = wxFind("TA6WX"); wxSave(); check(sim::files.count("/wx.dat") && sim::files["/wx.dat"].size() == FS_CRC_HEADER_SIZE + sizeof(WxHist) * WX_STN && !wxDirty, "v5.17: weather history stored in /wx.dat");
      const uint32_t lastMin = wxHist[h].pt[29].min; memset(wxHist, 0, sizeof(WxHist) * WX_STN); wxLoaded = false; wxLoad(); const int h2 = wxFind("TA6WX");
      check(h2 >= 0 && wxHist[h2].count == 30 && wxHist[h2].pt[29].min == lastMin && wxHist[h2].pt[29].p10 == 10200, "after a restart the history is read back");
      check(lastMin > 29000000u && (uint32_t)(sim_time(nullptr) / 60) - lastMin <= 5, "points carry wall-clock minutes");
      wxDirty = true; const uint32_t s0 = (uint32_t)sim::files["/wx.dat"].size(); (void)s0; wxSavedMs = millis(); run(500); check(wxDirty, "not written again within two hours while the screen is on"); }
    { const int i = aprsFindStation("TA6WX"); selStation = stations[i]; showScreen(SCR_STATION); tap(stnBtnX(1, 3) + 20, DET_BTN_Y + 30); check(screen == SCR_APRS_WX, "GRAPH"); shot("47c_wx_graph"); sim::us += 61ull * 1000000ull; run(300); check(screen == SCR_APRS_WX, "the graph refreshes by itself"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); tap(stnBtnX(0, 3) + 20, DET_BTN_Y + 30); check(screen != SCR_STATION && !strcmp(msgTo, "TA6WX"), "MESSAGE still works on a weather station"); showScreen(SCR_STATION); tap(stnBtnX(2, 3) + 20, DET_BTN_Y + 30); check(screen == SCR_STATIONS || screen == SCR_APRS, "BACK leaves the station page"); }
    for (int k = 0; k < 7; k++) { sim::us += 60ull * 1000000ull; snprintf(ln, sizeof(ln), "WXS%d>APRS,TCPIP*,qAC,T2TEST:!4039.00N/03551.00E_090/005g010t050r000p000P000h40b10100", k); aprsHandleLine(ln, millis()); } check(wxFind("TA6WX") >= 0 && wxFind("WXS6") >= 0, "eight weather stations are kept");
    sim::us += 60ull * 1000000ull; aprsHandleLine("WXS9>APRS,TCPIP*,qAC,T2TEST:!4039.00N/03551.00E_090/005g010t050r000p000P000h40b10100", millis()); check(wxFind("WXS9") >= 0 && wxFind("TA6WX") < 0, "a ninth one replaces the station that has been silent longest");
    stationCount = c0; lastActivityMs = millis(); showScreen(scr0); check(screen == SCR_HAM, "(back on the HAM RADIO menu)"); }
  { check(sim::tlsCalloc != nullptr, "v5.8.2: TLS memory is redirected (to PSRAM on the board) before the first HTTPS connection"); void* p = sim::tlsCalloc(4, 4096); check(p != nullptr && ((uint8_t*)p)[100] == 0, "the TLS allocator returns zeroed memory"); free(p); }
  // ---- v5.8: DMR AMBE+2 decoder (packets recorded from BrandMeister on the board)
  { std::vector<std::vector<uint8_t>> pk; { FILE* f = fopen(SIM_DIR "/veri/ambe_frames.txt", "r"); char ln[128]; while (f && fgets(ln, sizeof(ln), f)) { std::vector<uint8_t> p(27); for (int k = 0; k < 27; k++) { unsigned v; sscanf(ln + 2 * k, "%2x", &v); p[k] = (uint8_t)v; } pk.push_back(p); } if (f) fclose(f); }
    std::vector<int16_t> ref; { FILE* w = fopen(SIM_DIR "/veri/ambe_ref.wav", "rb"); if (w) { fseek(w, 0, SEEK_END); const long n = (ftell(w) - 44) / 2; ref.resize(n); fseek(w, 44, SEEK_SET); if (fread(ref.data(), 2, n, w) != (size_t)n) ref.clear(); fclose(w); } }
    check(pk.size() == 99 && ref.size() == 99 * 480, "(recording and reference audio found)");
    audioStart(); check(ambeStart() && ambeOk && ambeTaskHandle != nullptr, "the AMBE decoder starts: tables allocated, decoding task running");
    auto play = [&](size_t from, size_t to, std::vector<int16_t>& got) { got.clear(); audioTail = audioHead; const uint32_t d0 = ambeDecoded;
      for (size_t i = from; i < to; i++) { AmbeItem it; it.kind = 0; memcpy(it.data, pk[i].data(), 27); while (xQueueSend(ambeQueue, &it, 0) != pdTRUE) simYield();
        for (int t = 0; t < 4000 && ambeDecoded < d0 + (i - from + 1); t++) { simYield(); }
        while (audioTail != audioHead) { got.push_back(audioRing[audioTail & (AUDIO_RING - 1)]); audioTail = audioTail + 1; } }
      return ambeDecoded - d0; };
    std::vector<int16_t> got; ambeTalkEnd(); simYield();
    check(play(19, 99, got) == 80 && got.size() == 80u * 960u, "80 packets of the second transmission: 960 samples each at 16 kHz (3 frames of 20 ms)");
    // v5.20: 8 -> 16 kHz is an 11-tap half-band filter (4 output samples of delay), so the 16 kHz stream is compared by correlation; the 8 kHz decode itself must equal the PC reference

    { double e = 0; for (size_t k = 0; k < got.size(); k++) e += (double)got[k] * got[k]; check(sqrt(e / got.size()) > 500, "and it is loud speech, not silence"); }
    { const uint32_t errs16 = ambeErrs; dmrAmbeReset(); double num = 0, den = 0; int errSum = 0; std::vector<int16_t> d8; for (size_t i = 19; i < 99; i++) for (int f = 0; f < 3; f++) { int16_t pcm[160]; errSum += dmrAmbeDecodeAir(pk[i].data() + 9 * f, pcm); d8.insert(d8.end(), pcm, pcm + 160); }
      for (size_t k = 0; k < d8.size(); k++) { const double d = d8[k] - ref[19 * 480 + k]; num += d * d; den += (double)ref[19 * 480 + k] * ref[19 * 480 + k]; }
      double best = 0; int bl = 0; for (int lag = -12; lag <= 12; lag++) { double xy = 0, xx = 0, yy = 0; for (size_t k = 20; k + 20 < d8.size(); k++) { const double a2 = got[2 * k + 1 + lag], b2 = ref[19 * 480 + k]; xy += a2 * b2; xx += a2 * a2; yy += b2 * b2; } const double c = xy / sqrt(xx * yy + 1e-9); if (c > best) { best = c; bl = lag; } }
      printf("    decoder vs PC reference: 8 kHz error/signal %.2e; 16 kHz correlation %.4f at %d samples; corrected bit errors %d\n", num / den, best, bl, errSum);
      check(num / den < 1e-6, "the 8 kHz decode equals the reference decode made on the PC from the same packets (rounding aside)");
      check(best > 0.999 && bl == 4, "v5.20: the 16 kHz output is the same speech through the half-band filter (4 samples late)");
      check(errSum == (int)errs16 && errSum <= 10, "v5.20: the few bit errors the Golay code corrects in the recording are counted (C0 + C1), same on the board path"); dmrAmbeReset(); }
    { const size_t n0 = sim::serialLog.size(); ambeTalkEnd(); simYield(); bool said = false; for (size_t k = n0; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find("konusma cozuldu, 80 paket") != std::string::npos) said = true; check(said && ambeDecoded == 0, "end of a talk: decode times are reported on the serial port and the counters reset"); }
    std::vector<int16_t> again; play(19, 30, again); { int same = 0; for (size_t k = 0; k < again.size(); k++) if (again[k] == got[k]) same++; check(again.size() == 11u * 960u && same == (int)again.size(), "after the reset the next talk decodes from a clean state"); }
    ambeTalkEnd(); simYield(); audioTail = audioHead;
    ambeStop(); check(!ambeOk && !ambeTried && ambeQueue == nullptr && ambeTaskDone, "listening stops: the decoding task ends and its memory is released");
    check(ambeStart() && ambeOk && ambeQueue != nullptr, "listening again: the decoder starts once more");
    std::vector<int16_t> third; play(19, 30, third); { double e = 0, c = 0, g = 0; for (size_t k = 0; k < third.size() && k < got.size(); k++) { e += (double)third[k] * third[k]; g += (double)got[k] * got[k]; c += (double)third[k] * got[k]; } const double r = (e > 0 && g > 0) ? c / sqrt(e * g) : 0; printf("  restart: correlation with the first decode %.3f\n", r); check(third.size() == 11u * 960u && r > 0.9, "after a restart the decoder gives the same speech"); }
    ambeTalkEnd(); simYield(); ambeStop(); audioTail = audioHead; }
  tapHam(1); check(screen == SCR_HAM_BEACONS && hamBeaconSlot == (int)((sim_time(0) % 180) / 10), "BEACONS: slot follows the UTC clock"); run(1500); shot("22_ham_beacons");
  { const long t = sim_time(0); sim::us += (uint64_t)(180 - t % 180) * 1000000ull; run(1500); check(hamBeaconSlot == 0, "at the start of a 3-minute cycle slot 0: 4U1UN on 14.100"); sim::us += 10ull * 1000000ull; run(1500); check(hamBeaconSlot == 1, "ten seconds later the next beacon"); shot("22b_ham_beacons_next"); }
  tap(240, 440); check(screen == SCR_PROP_MENU, "v5.49: beacons BACK -> PROPAGATION"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); tapHam(2); check(screen == SCR_HAM_BAND && bpBand == 0, "BAND PLAN opens on VHF"); shot("23_ham_band_vhf");
  for (int b = 0; b < 2; b++) { bpBand = b; bool ok = true; for (int i = 0; i < bpSegCount(); i++) { const BandSeg& g = bpSegAt(i); if (g.lo >= g.hi || (i && g.lo < bpSegAt(i - 1).hi)) ok = false; } check(ok && bpSegAt(0).lo == (b ? 430000000u : 144000000u) && bpSegAt(bpSegCount() - 1).hi == (b ? 440000000u : 146000000u), b ? "UHF segments ordered, 430-440" : "VHF segments ordered, 144-146"); } bpBand = 0;
  { bool ok = BP_BANDS == 15; for (int b = 2; b < BP_BANDS; b++) { const BandDef& d = BANDS[b]; if (d.segs[0].lo != d.lo || d.segs[d.nSegs - 1].hi != d.hi) ok = false;
      for (int i = 0; i < d.nSegs; i++) { if (d.segs[i].lo >= d.segs[i].hi || (i && d.segs[i].lo != d.segs[i - 1].hi)) ok = false; }
      for (int i = 0; i < d.nSpots; i++) if (d.spots[i].hz < d.lo || d.spots[i].hz > d.hi) ok = false;
      if (b > 2 && BANDS[BP_ORDER[b - 2]].lo <= BANDS[BP_ORDER[b - 3]].lo) ok = false; }
    check(ok, "IARU R1 bands: 13 bands, segments contiguous and cover each band, spots inside, picker in frequency order"); }
  { char ln[64]; tap(SATB_NEXT_X + 30, SATB_Y + 30); check(bpPage == 1, "band plan: next page"); tap(240, BP_Y0 + 2 * BP_H + 10); check(screen == SCR_HAM_SEG && bpSeg == 11 && bpSegLineCount() == 16, "tap REPEATER OUTPUT: 16 channels"); shot("24_ham_seg_rpt");
    bpSegLine(0, ln, sizeof(ln)); check(!strcmp(ln, "RV48  listen 145.600 send 145.000"), "RV48 = 145.600 / 145.000"); bpSegLine(15, ln, sizeof(ln)); check(!strcmp(ln, "RV63  listen 145.7875 send 145.1875"), "RV63 = 145.7875 / 145.1875");
    tap(SATB_NEXT_X + 30, SATB_Y + 30); check(bpSegPage == 1, "segment: next page"); tap(SATB_NEXT_X + 30, SATB_Y + 30); check(bpSegPage == 1, "paging stops at the end"); tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_HAM_BAND, "segment BACK");
    tap(20 + (int)(440 * (145.500 - 144.0) / 2.0), BP_BAR_Y + 10); check(screen == SCR_HAM_SEG && bpSegAt(bpSeg).kind == BK_SIMPLEX && bpSegLineCount() == 29, "tap the bar at 145.5 MHz: SIMPLEX, 29 channels"); bpSegLine(23, ln, sizeof(ln)); check(strstr(ln, "V40") && strstr(ln, "145.500") && strstr(ln, "FM calling"), "V40 = 145.500 FM calling"); bpSegLine(0, ln, sizeof(ln)); check(strstr(ln, "V17") && strstr(ln, "145.2125"), "V17 = 145.2125"); bpSegLine(28, ln, sizeof(ln)); check(strstr(ln, "V45") && strstr(ln, "145.5625"), "V45 = 145.5625");
    tap(SET_BACK_X + 60, SATB_Y + 30); tap(240, BP_TAB_Y + 20); check(bpPick, "band name opens the band picker"); shot("25a_ham_band_pick"); tap(20 + 4 * BP_PICK_DX + 40, BP_PICK_Y + 2 * BP_PICK_DY + 30); check(bpBand == 1 && bpPage == 0 && !bpPick, "picker: 70cm"); shot("25_ham_band_uhf"); tap(240, BP_Y0 + 10); check(screen == SCR_HAM_SEG && bpSegAt(bpSeg).kind == BK_CLOSED && bpSegLineCount() == 0, "a closed segment has no channels"); shot("25b_ham_seg_closed"); tap(SET_BACK_X + 60, SATB_Y + 30);
    tap(20 + (int)(440 * (439.3 - 430.0) / 10.0), BP_BAR_Y + 10); check(bpSegAt(bpSeg).kind == BK_RPT_OUT && bpSegLineCount() == 23, "UHF repeater output: 23 channels"); bpSegLine(0, ln, sizeof(ln)); check(!strcmp(ln, "RU732 listen 439.150 send 431.550"), "RU732 = 439.150 / 431.550"); bpSegLine(22, ln, sizeof(ln)); check(!strcmp(ln, "RU754 listen 439.425 send 431.825"), "RU754 = 439.425 / 431.825"); shot("26_ham_seg_uhf_rpt");
    tap(SET_BACK_X + 60, SATB_Y + 30); tap(20 + (int)(440 * (433.5 - 430.0) / 10.0), BP_BAR_Y + 10); check(bpSegAt(bpSeg).kind == BK_SIMPLEX && bpSegLineCount() == 15, "UHF simplex: 15 channels"); bpSegLine(8, ln, sizeof(ln)); check(strstr(ln, "U280") && strstr(ln, "433.500") && strstr(ln, "FM calling"), "U280 = 433.500 FM calling");
    tap(SET_BACK_X + 60, SATB_Y + 30); tap(BP_NEXT_X + 30, BP_TAB_Y + 20); check(bpBand == 2, "> after 70cm wraps to 2200m"); tap(30, BP_TAB_Y + 20); check(bpBand == 1, "< goes back to 70cm");
    tap(240, BP_TAB_Y + 20); tap(20 + 3 * BP_PICK_DX + 40, BP_PICK_Y + 30); check(bpBand == 5 && !strcmp(BANDS[bpBand].tab, "80m"), "picker: 80m"); shot("27_ham_band_80m");
    tap(20 + (int)(440 * (3.760 - 3.5) / 0.3), BP_BAR_Y + 10); check(screen == SCR_HAM_SEG && bpSegAt(bpSeg).kind == BK_PHONE, "80 m bar at 3.760: SSB segment");
    { bool em = false; for (int i = 0; i < bpSegLineCount(); i++) { bpSegLine(i, ln, sizeof(ln)); if (strstr(ln, "3.760") && strstr(ln, "emergency")) em = true; } check(em, "3.760 Region 1 emergency centre listed"); } shot("28_ham_seg_80m");
    tap(SET_BACK_X + 60, SATB_Y + 30); tap(240, BP_TAB_Y + 20); tap(20 + 2 * BP_PICK_DX + 40, BP_PICK_Y + BP_PICK_DY + 30); check(!strcmp(BANDS[bpBand].tab, "20m"), "picker: 20m");
    tap(20 + (int)(440 * (14.074 - 14.0) / 0.35), BP_BAR_Y + 10); check(bpSegAt(bpSeg).kind == BK_DIGI && bpSegLineCount() >= 1, "20 m bar at 14.074: narrow digital"); bpSegLine(0, ln, sizeof(ln)); check(strstr(ln, "14.074") && strstr(ln, "FT8"), "14.074 FT8");
    tap(SET_BACK_X + 60, SATB_Y + 30); tap(240, BP_TAB_Y + 20); tap(20 + 2 * BP_PICK_DX + 40, BP_PICK_Y + 2 * BP_PICK_DY + 30); check(!strcmp(BANDS[bpBand].tab, "6m"), "picker: 6m"); shot("29_ham_band_6m");
    tap(20 + (int)(440 * (51.85 - 50.0) / 2.0), BP_BAR_Y + 10); check(bpSegAt(bpSeg).kind == BK_RPT_OUT && bpSegLineCount() == 0, "6 m repeater output: no TR channel list"); tap(SET_BACK_X + 60, SATB_Y + 30);
    tap(240, BP_TAB_Y + 20); tap(20 + 3 * BP_PICK_DX + 40, BP_PICK_Y + 2 * BP_PICK_DY + 30); check(bpBand == 0, "picker: back to 2m Turkey");
    pressBoot(); check(screen == SCR_HOME, "BOOT on a HAM RADIO page -> HOME"); tapHome(5); tap(240, SET_BACK_Y + 30); check(screen == SCR_HOME, "HAM RADIO menu HOME button"); }
  // ---- repeaters
  { std::ifstream in(SIM_DIR "/veri/repeaters_v1.csv", std::ios::binary); std::stringstream ss; ss << in.rdbuf(); sim::rptBody = ss.str(); const std::string good = sim::rptBody;
    char t1[] = "a,\"b, \"\"c\"\"\",d,,e"; char* f[8]; check(rptSplit(t1, f, 8) == 5 && !strcmp(f[1], "b, \"c\"") && !strcmp(f[2], "d") && !f[3][0] && !strcmp(f[4], "e"), "CSV fields: quotes, escaped quotes, empty fields");
    char fo[32]; rptFold(fo, sizeof(fo), "Çığ İşÖÜ ğüşöç"); check(!strcmp(fo, "Cig IsOU gusoc"), "Turkish letters folded to ASCII for the screen font");
    tapHome(5); tapHam(3); check(screen == SCR_HAM_RPT, "HAM RADIO > REPEATERS"); run(4000);
    check(sim::rptReq == 1 && rptHttp == 0 && rptCount == 643, "list downloaded from GitHub: 643 repeaters (the one row without a frequency is skipped)"); check(sim::files.count(RPT_FILE) && sim::files[RPT_FILE] == good && sim::nvs.count("airradar/rptt"), "list stored on the device with its date");
    bool ordered = true, ascii = true; for (int k = 1; k < rptShown; k++) if (rpts[rptOrder[k]].distKm < rpts[rptOrder[k - 1]].distKm) ordered = false; for (int i = 0; i < rptCount; i++) { const Rpt& r = rpts[i]; for (const char* s : {r.city, r.district, r.place, r.call, r.mode, r.op, r.note}) for (const char* c = s; *c; c++) if ((uint8_t)*c >= 0x80) ascii = false; }
    check(rptShown == 643 && ordered, "all shown, nearest first"); check(ascii, "every text field is plain ASCII"); printf("  nearest: %s %s %.0f km; %s %.0f km\n", rpts[rptOrder[0]].city, rpts[rptOrder[0]].place, rpts[rptOrder[0]].distKm, rpts[rptOrder[1]].place, rpts[rptOrder[1]].distKm);
    int ky = -1, maint = 0, passive = 0, noloc = 0, noprov = 0; for (int i = 0; i < rptCount; i++) { const Rpt& r = rpts[i]; if (r.rxHz == 145737500u && !strcmp(r.call, "YM1KYA")) ky = i; maint += r.status == RST_MAINT; passive += r.status == RST_PASSIVE; noloc += !r.loc; noprov += r.prov < 0; }
    check(ky >= 0 && rpts[ky].txHz == 145137500u && rpts[ky].toneD == 1109 && rpts[ky].toneDir == 2 && !strcmp(rpts[ky].mode, "FM+DMR") && rpts[ky].dmrId == 286343 && rpts[ky].loc == 'A' && !strcmp(TR_PROV_NAME[rpts[ky].prov], "ISTANBUL"), "a known row (YM1KYA Buyukada) read correctly");
    check(maint == 3 && passive == 16 && noprov == 0, "status values read; every city found in the province table"); printf("  without position (province centre used): %d\n", noloc); shot("31_rpt_list");
    tap(240, RL_Y0 + 10); check(screen == SCR_HAM_RPTINFO && rptSel == rptOrder[0], "tap a row -> detail"); shot("32_rpt_info"); rptSel = ky; showScreen(SCR_HAM_RPTINFO); shot("32b_rpt_info_dmr"); tap(SATP_BACK_X + 60, SATB_Y + 30); run(3000); check(appMode == MODE_APRS && screen == SCR_APRS && mapPeek && fabs(mapBuiltLat - rpts[ky].lat) < 1e-4 && fabs(mapBuiltLon - rpts[ky].lon) < 1e-4, "ON MAP: the APRS map opens centred on the repeater"); shot("32c_rpt_on_map");
    setMode(MODE_HOME); tapHome(1); run(3000); check(appMode == MODE_APRS && !mapPeek && fabs(mapBuiltLat - homeLat) < 1e-9, "opening APRS normally shows the home location again"); setMode(MODE_HOME); tapHome(5); tapHam(3); rptSel = ky; showScreen(SCR_HAM_RPTINFO); tap(RI_B3_X + 60, 440); check(screen == SCR_HAM_RPT, "detail BACK");
    { rptSel = ky; showScreen(SCR_HAM_RPTINFO); shot("32d_rpt_info_path"); const int l0 = sim::losReq; tap(RI_B2_X + 60, SATB_Y + 30); run(3000);
      check(screen == SCR_HAM_LOS && sim::losReq == l0 + 1 && sim::losPoints == 100 && losCurrent(), "PATH: 100 terrain points from Open-Meteo");
      char want[32]; snprintf(want, sizeof want, "latitude=%.4f,", homeLat); check(sim::losUrl.find(want) != std::string::npos && sim::losUrl.find("&longitude=") != std::string::npos, "the path starts at the home location");
      float km, mc, mk, fr, fk, fcp; losCompute(rpts[ky].rxHz / 1e6f, km, mc, mk, fr, fk, fcp); check(mc > 0 && fr > 0 && fabs(km - distanceKm(homeLat, homeLon, rpts[ky].lat, rpts[ky].lon)) < 0.01, "valley path: clear line of sight and Fresnel zone"); shot("60_rpt_path_clear");
      const uint8_t m0 = losMyIdx; tap(60, LOS_BTN_Y + 20); check(losMyIdx == (m0 + 1) % LOS_MY_N && sim::nvs["airradar/losm"] == std::to_string(losMyIdx) && sim::losReq == l0 + 1, "ME antenna height: saved, no new download");
      tap(300, LOS_BTN_Y + 20); check(sim::nvs["airradar/losr"] == std::to_string(losRptIdx), "REPEATER antenna height saved");
      tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_HAM_RPTINFO, "PATH BACK"); tap(RI_B2_X + 60, SATB_Y + 30); run(1000); check(screen == SCR_HAM_LOS && sim::losReq == l0 + 1, "reopened: the profile is reused");
      sim::losHill = 3000; losHave = false; tap(SET_BACK_X + 60, SATB_Y + 30); tap(RI_B2_X + 60, SATB_Y + 30); run(3000); losCompute(rpts[ky].rxHz / 1e6f, km, mc, mk, fr, fk, fcp);
      check(mc < 0 && fabs(mk - km / 2) < km * 0.08f, "a mountain half way: BLOCKED near the middle"); shot("61_rpt_path_blocked"); sim::losHill = 0;
      sim::losCode = 503; losHave = false; tap(SET_BACK_X + 60, SATB_Y + 30); tap(RI_B2_X + 60, SATB_Y + 30); run(3000); check(losHttp == 503 && !losCurrent() && screen == SCR_HAM_LOS, "download error shown"); sim::losCode = 200;
      tap(SET_BACK_X + 60, SATB_Y + 30); tap(RI_B2_X + 60, SATB_Y + 30); run(3000); check(losCurrent() && losHttp == 0, "retried on reopening"); tap(SET_BACK_X + 60, SATB_Y + 30); tap(RI_B3_X + 60, SATB_Y + 30); check(screen == SCR_HAM_RPT, "BACK from the detail (third button)"); }
    tap(SATB_NEXT_X + 30, SATB_Y + 30); check(rptPage == 1, "list: next page"); tap(SATB_PREV_X + 30, SATB_Y + 30);
    tap(RL_BAND_X + 30, RL_BTN_Y + 20); bool ok = rptBandF == 1 && rptShown > 50; for (int k = 0; k < rptShown; k++) if (rpts[rptOrder[k]].rxHz > 200000000u) ok = false; check(ok, "BAND filter: VHF only"); tap(RL_BAND_X + 30, RL_BTN_Y + 20); ok = rptBandF == 2 && rptShown > 50; for (int k = 0; k < rptShown; k++) if (rpts[rptOrder[k]].rxHz < 200000000u) ok = false; check(ok, "BAND filter: UHF only"); tap(RL_BAND_X + 30, RL_BTN_Y + 20);
    tap(RL_MODE_X + 30, RL_BTN_Y + 20); ok = rptModeF == 1; for (int k = 0; k < rptShown; k++) if (strncmp(rpts[rptOrder[k]].mode, "FM", 2)) ok = false; check(ok && rptShown > 300, "MODE filter: FM"); tap(RL_MODE_X + 30, RL_BTN_Y + 20); printf("  FM %d, ", rptShown); ok = rptShown > 60; for (int k = 0; k < rptShown; k++) if (!strcmp(rpts[rptOrder[k]].mode, "FM") || !strcmp(rpts[rptOrder[k]].mode, "APRS")) ok = false; check(ok, "MODE filter: digital voice"); shot("33_rpt_digital");
    printf("digital %d, ", rptShown); tap(RL_MODE_X + 30, RL_BTN_Y + 20); check(rptShown == 100, "MODE filter: APRS (100)"); tap(RL_MODE_X + 30, RL_BTN_Y + 20); printf("EchoLink %d\n", rptShown); check(rptShown == 54, "MODE filter: EchoLink (54)"); tap(RL_MODE_X + 30, RL_BTN_Y + 20); { bool cr = rptModeF == 5; for (int k = 0; k < rptShown; k++) if (!strstr(rpts[rptOrder[k]].mode, "CROSS")) cr = false; printf("  CROSS %d\n", rptShown); check(cr, "v5.20: MODE filter: CROSS (cross-band links)"); } tap(RL_MODE_X + 30, RL_BTN_Y + 20); check(rptModeF == 0 && rptShown == 643, "filters off again");
    tap(RL_MAP_X + 30, RL_BTN_Y + 20); check(screen == SCR_HAM_RPTMAP, "MAP"); shot("34_rpt_map"); int self = 0, sams = -1, ank = -1; for (int p = 0; p < TR_PROVS; p++) { if (rptProvAt(pgm_read_word(&TR_PROV_X[p]), pgm_read_byte(&TR_PROV_Y[p])) == p) self++; if (!strcmp(TR_PROV_NAME[p], "SAMSUN")) sams = p; if (!strcmp(TR_PROV_NAME[p], "ANKARA")) ank = p; }
    printf("  provinces whose centre point falls inside their own outline: %d of %d\n", self, TR_PROVS); check(self >= 76, "tapping the middle of a province selects that province"); check(rptProvAt(2, 2) == -1, "a tap outside Turkey selects nothing");
    { int x, y; rptMapXY(39.93f, 32.86f, x, y); check(rptProvAt(x - RM_X, y - RM_Y) == ank, "Ankara city is inside the Ankara outline"); rptMapXY(41.29f, 36.33f, x, y); check(rptProvAt(x - RM_X, y - RM_Y) == sams, "Samsun city is inside the Samsun outline"); tap(x, y); check(screen == SCR_HAM_RPTMAP && rptZoom == RM_ZOOM, "first tap zooms in around the touched point"); shot("34b_rpt_map_zoom");
      int zx, zy; rptViewXY((float)(x - RM_X), (float)(y - RM_Y), zx, zy); check(abs(zx - 240) < 4 && zy >= RM_Y && zy < RM_Y + RM_VIEW_H, "the touched point is centred left-right and inside the zoomed view"); const float vx0 = rptViewX; tap(RM_X + 10, RM_Y + 150); check(rptZoom == RM_ZOOM && rptViewX < vx0 && screen == SCR_HAM_RPTMAP, "tap near the left edge moves the map west"); tap(RM_X + TR_W - 10, RM_Y + 150); tap(RM_X + TR_W - 10, RM_Y + 150);
      tap(SATP_BACK_X + 60, SATB_Y + 30); check(rptZoom == 1 && screen == SCR_HAM_RPTMAP, "ZOOM OUT returns to the whole map"); tap(x, y); rptViewXY((float)(x - RM_X), (float)(y - RM_Y), zx, zy); tap(zx, zy); }
    int ns = 0; for (int i = 0; i < rptCount; i++) ns += rpts[i].prov == sams; ok = true; for (int k = 0; k < rptShown; k++) if (rpts[rptOrder[k]].prov != sams) ok = false; check(screen == SCR_HAM_RPT && rptProvF == sams && rptShown == ns && ns >= 5 && ok, "tap Samsun on the map: only Samsun's repeaters"); shot("35_rpt_samsun"); tap(RL_MAP_X + 30, RL_BTN_Y + 20); check(rptZoom == 1, "the map opens zoomed out again"); shot("35b_rpt_map_samsun"); tap(SATP_BACK_X + 60, SATB_Y + 30); check(screen == SCR_HAM_RPT && rptProvF == -1 && rptShown == 643, "ALL TURKEY clears the province");
    tap(RL_UPD_X + 30, RL_BTN_Y + 20); run(4000); check(sim::rptReq == 2 && rptCount == 643, "UPDATE downloads again"); sim::rptBody = "<html>not the list</html>" + std::string(200, ' '); tap(RL_UPD_X + 30, RL_BTN_Y + 20); run(4000); check(sim::rptReq == 3 && rptHttp == -2 && rptCount == 643 && sim::files[RPT_FILE] == good, "a wrong file is rejected: stored list kept"); shot("36_rpt_badfile");
    sim::rptCode = 404; tap(RL_UPD_X + 30, RL_BTN_Y + 20); run(4000); check(rptHttp == 404 && rptCount == 643, "download error: list kept, error shown"); sim::rptCode = 200; sim::rptBody = good; run(20000); check(sim::rptReq == 4, "no automatic retry right after an error");
    rptLoaded = false; rptCount = 0; tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_HAM, "list BACK -> HAM RADIO"); tapHam(3); check(rptCount == 643 && sim::rptReq == 4, "after a restart the stored list is read, nothing downloaded");
    sim::us += 8ull * 24 * 3600 * 1000000ull; run(4000); check(sim::rptReq == 5 && rptHttp == 0 && rptCount == 643, "a list older than a week is refreshed by itself"); pressBoot(); check(screen == SCR_HOME, "BOOT -> HOME"); }
  // ---- propagation and own repeaters
  { tapHome(5); tapHam(4); check(screen == SCR_PROP_MENU, "HAM RADIO > PROPAGATION: the tile page (v5.24)"); shot("86_prop_menu"); tapTile(1, HAM_Y0); check(screen == SCR_HAM_PROP, "PROPAGATION > INDICES"); run(4000);
    check(sim::swpcReq == 4 && propGot == 4 && propHttp == 0, "four small files read from NOAA (new format: objects, bare numbers)"); check(fabs(propSfi - 148) < 0.1 && fabs(propWind - 512.4) < 0.1 && fabs(propBz + 11.6) < 0.1 && fabs(propBt - 14.2) < 0.1, "flux, wind speed, Bz and Bt values");
    check(propKpCount == 24 && fabs(propKp[23] - 5.33) < 0.01 && fabs(propKp[22] - (1.0 + (28 % 7) * 0.67)) < 0.01 && !strncmp(propKpTime, "2026-08-29T15:00", 16), "last 24 Kp values, newest last, with its time"); shot("40_propagation");
    run(30000); check(sim::swpcReq == 4, "no repeated download while the data is fresh"); tap(MB_NEW_X + 50, SATB_Y + 30); run(3000); check(sim::swpcReq == 4, "UPDATE is limited to once a minute");
    sim::swpcFmt = 0; sim::us += 61ull * 1000000ull; tap(MB_NEW_X + 50, SATB_Y + 30); run(4000); check(sim::swpcReq == 8 && propGot == 4 && fabs(propSfi - 148) < 0.1 && fabs(propWind - 512) < 0.1 && fabs(propBz + 12) < 0.1 && propKpCount == 24 && fabs(propKp[23] - 5.33) < 0.01, "the old format (header row, quoted numbers) is read too");
    sim::swpcCode = 503; sim::us += 61ull * 1000000ull; tap(MB_NEW_X + 50, SATB_Y + 30); run(4000); check(propHttp == 503 && fabs(propSfi - 148) < 0.1, "download error: last values stay on screen, error shown"); shot("40b_propagation_error"); sim::swpcCode = 200; sim::swpcFmt = 1;
    sim::us += 31ull * 60 * 1000000ull; run(4000); check(sim::swpcReq == 16 && propHttp == 0, "refreshed by itself after 30 minutes");
    // ---- v5.10: VHF/UHF openings (APRS-Agent feed; KM file is a real answer)
    (showScreen(SCR_PROP_MENU), tapTile(3, HAM_Y0)); check(screen == SCR_HAM_OPEN, "PROPAGATION > OPENINGS"); run(4000);
    check(!strcmp(openGrids, "KN KM") && sim::openGridLog.size() >= 2 && sim::openGridLog[sim::openGridLog.size() - 2] == "KN" && sim::openGridLog.back() == "KM", "home grid KN and, being near its edge, KM are read");
    check(openCount == 6 && openHttp == 0 && openEvts[0].id == 1796446347u && openEvts[5].id == 1796136383u, "six openings, newest first");
    { const OpenEvt& e = openEvts[0]; check(!strcmp(e.sq, "KM55") && e.nPaths == 2 && !strcmp(e.p[0].from, "YM4SRC") && !strcmp(e.p[0].to, "5B4CY-1") && e.p[0].km == 292 && !strcmp(e.p[1].from, "OD5RI-10") && e.p[1].km == 283 && e.maxKm == 292 && !strcmp(e.kind, "tropo/medium"), "an opening: square, paths, distances, type"); printf("  KM55 from home: %u km\n", (unsigned)e.distKm); check(e.distKm > 500 && e.distKm < 800, "distance from home to the square"); }
    check(!strcmp(openEvts[5].sq, "KM39") && !strcmp(openEvts[5].p[0].from, "YML") && openEvts[5].p[0].km == 345, "the oldest one"); { const OpenEvt& e = openEvts[0]; printf("  KM55: bearing %u, province %d\n", (unsigned)e.bearing, (int)e.prov); check(e.bearing > 140 && e.bearing < 200, "direction from home to the square (south)"); } shot("40c_openings");
    { const int r0 = sim::openReq; run(20000); check(sim::openReq == r0, "no new download within 30 minutes"); tap(OPB_UPD_X + 50, SATB_Y + 30); run(3000); check(sim::openReq == r0, "UPDATE: at most every 2 minutes");
      const time_t now = (time_t)sim_time(0) - 600; struct tm tmv; gmtime_r(&now, &tmv); char iso[32]; strftime(iso, sizeof(iso), "%Y-%m-%dT%H:%M:%SZ", &tmv);
      sim::openKN = std::string("<feed><entry>\n<id>tag:aprsagent.com,2026:prop/KN/1797000001</id>\n<updated>") + iso + "</updated>\n<link href=\"https://map.aprsagent.com/?q=KN41\"/>\n<summary>TA1ABC &#8594; TA2XYZ-10 410 km. AI reading (automated): [es/high] test</summary>\n</entry></feed>";
      const size_t n0 = sim::serialLog.size(); sim::us += 121ull * 1000000ull; tap(OPB_UPD_X + 50, SATB_Y + 30); run(4000);
      bool said = false; for (size_t k = n0; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find("Yayilim acilisi: KN41, TA1ABC > TA2XYZ-10 410 km") != std::string::npos) said = true;
            { bool has = false; for (int q = 0; q < openCount; q++) if (openEvts[q].id == 1797000001u && !strcmp(openEvts[q].sq, "KN41") && openEvts[q].distKm < 100 && !strcmp(openEvts[q].p[0].to, "TA2XYZ-10")) has = true; for (int q = 0; q < openCount; q++) if (openEvts[q].id == 1797000001u) check(openEvts[q].prov >= 0 && !strcmp(TR_PROV_NAME[openEvts[q].prov], "ISTANBUL"), "KN41: centred near Istanbul"); check(openCount == 7 && has && said && openRecentNear(), "a new opening near home: alert (sound) and noted on the serial port"); } shot("40d_openings_new");
      const size_t n1 = sim::serialLog.size(); sim::us += 31ull * 60 * 1000000ull; run(4000); bool again = false; for (size_t k = n1; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find("Yayilim acilisi") != std::string::npos) again = true;
      check(sim::openReq >= r0 + 4 && !again, "refreshed after 30 minutes; the same opening does not ring twice"); }
    tap(OPB_ALERT_X + 60, SATB_Y + 30); check(openAlert == 2 && sim::nvs.count("airradar/opal"), "ALERT: 300 km -> 1000 km, stored"); tap(OPB_ALERT_X + 60, SATB_Y + 30); tap(OPB_ALERT_X + 60, SATB_Y + 30); check(openAlert == 0, "... ANY, OFF");
    tap(OPB_BACK_X + 40, SATB_Y + 30); check(screen == SCR_PROP_MENU, "openings BACK -> PROPAGATION tiles");
    { // v5.17: AURORA
      const double hla = homeLat, hlo = homeLon; const int a0 = sim::auroraReq; (showScreen(SCR_PROP_MENU), tapTile(5, HAM_Y0)); check(screen == SCR_HAM_AURORA, "PROPAGATION > AURORA"); run(4000);
      check(sim::auroraReq == a0 + 1 && fabs(auroraKp - 2.33f) < 0.01f && !strcmp(auroraTime, "2026-08-29T20:11") && auroraLevelFor(auroraKp, auroraGeomagLat(homeLat, homeLon)) == 0, "1-minute Kp read (newest entry, estimated_kp): no aurora here");
      const float gm = auroraGeomagLat(39.92, 32.85); check(gm > 35.0f && gm < 38.5f, "Ankara is near 37 deg geomagnetic"); check(fabsf(auroraEdge(5) - 60) < 0.01f && fabsf(auroraEdge(9) - 40) < 0.01f && auroraEdge(1) == 67.0f, "oval edge follows the NOAA G scale");
      shot("41_aurora_quiet");
      tap(SP3_BACK_X + 60, SATB_Y + 30); check(auroraAlert == 1 && sim::nvs["airradar/aual"] == "1", "ALERT VHF, stored");
      showScreen(SCR_HAM); sim::auroraKp = 8.0; const int r1 = sim::auroraReq; auto logs = [](const char* w) { int n = 0; for (auto& l : sim::serialLog) if (l.find(w) != std::string::npos) n++; return n; }; const int l0 = logs("Aurora uyarisi");
      sim::us += 16ull * 60 * 1000000ull; run(4000); check(sim::auroraReq == r1 + 1 && logs("Aurora uyarisi") == l0 + 1, "in the background: Kp 8 here means VHF aurora, the alert sounds once");
      sim::us += 16ull * 60 * 1000000ull; run(4000); check(sim::auroraReq == r1 + 2 && logs("Aurora uyarisi") == l0 + 1, "same level: no second alert");
      showScreen(SCR_HAM_AURORA); shot("41b_aurora_vhf"); sim::auroraKp = 9.0; applyLocation(52.0, 10.0); sim::us += 11ull * 60 * 1000000ull; run(4000); check(auroraLevel == 2, "Kp 9 in northern Germany: may be visible"); shot("41c_aurora_visible"); applyLocation(hla, hlo);
      run(3000); tap(SP3_BACK_X + 60, SATB_Y + 30); tap(SP3_BACK_X + 60, SATB_Y + 30); check(auroraAlert == 0, "ALERT SEEN, OFF"); sim::auroraKp = 2.33;
      showScreen(SCR_HAM); const int r2 = sim::auroraReq; sim::us += 20ull * 60 * 1000000ull; run(3000); check(sim::auroraReq == r2, "alert off: no background download"); showScreen(SCR_HAM_PROP); }
    tap(PRB_BACK_X + 50, SATB_Y + 30); check(screen == SCR_PROP_MENU, "indices BACK -> PROPAGATION tiles"); shot("86b_prop_menu_live"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM, "propagation BACK -> HAM RADIO"); shot("40e_ham_opening_hint");
    { const int r1 = sim::openReq; sim::us += 31ull * 60 * 1000000ull; run(3000); check(sim::openReq == r1, "alert off and page closed: nothing is downloaded"); }
    openAlert = 1;
    tapHam(3); run(2000); const int base = rptCount; tap(RL_ADD_X + 20, RL_BTN_Y + 20); check(screen == SCR_KEYBOARD && kbPurpose == KB_RPT_NAME, "REPEATERS > ADD asks for a name"); typeText("my hill"); tapKeyCode(KEY_OK);
    check(kbPurpose == KB_RPT_FREQ, "then the frequency"); typeText("150.1"); tapKeyCode(KEY_OK); check(kbPurpose == KB_RPT_FREQ && screen == SCR_KEYBOARD, "a frequency outside the bands is refused"); for (int i = 0; i < 6; i++) tapKeyCode(KEY_DEL); typeText("439.2875"); tapKeyCode(KEY_OK);
    check(kbPurpose == KB_RPT_TONE, "then the tone"); typeText("88.5"); tapKeyCode(KEY_OK); check(screen == SCR_HAM_RPT && rptCount == base + 1 && rptUserCount == 1 && sim::nvs.count("airradar/rptu"), "own repeater added and stored");
    int ui = 0; for (int k = 0; k < 6; k++) if (rpts[rptOrder[k]].user == 1) ui = k; const Rpt& u = rpts[rptOrder[ui]]; printf("  own entry: row %d, user %d, rx %u tx %u tone %d dist %.2f place '%s' city '%s'\n", ui, u.user, u.rxHz, u.txHz, u.toneD, u.distKm, u.place, u.city); check(u.user == 1 && u.rxHz == 439287500u && u.txHz == 431687500u && u.toneD == 885 && u.distKm < 1.0f && !strcasecmp(u.place, "my hill") && !strcmp(u.city, "ISTANBUL"), "it is at the top of the list: standard shift, tone, here, province found"); shot("41_rpt_own");
    tap(RL_UPD_X + 30, RL_BTN_Y + 20); run(4000); { int uk = -1; for (int k = 0; k < 6; k++) if (rpts[rptOrder[k]].user == 1) uk = k; check(rptCount == base + 1 && uk >= 0, "it survives a list update"); tap(240, RL_Y0 + uk * RL_H + 10); } check(screen == SCR_HAM_RPTINFO && rpts[rptSel].user == 1, "its detail page"); shot("41b_rpt_own_info");
    tap(SATP_BACK_X + 60, SATB_Y + 30); check(screen == SCR_HAM_RPT && rptCount == base && rptUserCount == 0 && !sim::nvs.count("airradar/rptu"), "DELETE removes it"); tap(RL_ADD_X + 20, RL_BTN_Y + 20); typeText("x"); tapKeyCode(KEY_OK); typeText("145.5"); tapKeyCode(KEY_OK); tapKeyCode(KEY_OK);
    { int uk = 0; for (int k = 0; k < 6; k++) if (rpts[rptOrder[k]].user == 1) uk = k; check(rptUserCount == 1 && rpts[rptOrder[uk]].txHz == 145500000u && rpts[rptOrder[uk]].toneD == 0, "a simplex frequency gets no shift; the tone may be left empty"); tap(240, RL_Y0 + uk * RL_H + 10); } tap(SATP_BACK_X + 60, SATB_Y + 30); check(rptUserCount == 0, "deleted again"); pressBoot(); check(screen == SCR_HOME, "BOOT -> HOME"); }
  // ---- map storage: prune instead of wiping everything
  { auto saved = sim::files; sim::files.clear(); sim::fsFormatted = false; const std::string tile(20000, 'x'); char pth[64]; int homeN = 0, farN = 0; mapPeek = false; tileZ = 9;
    const long hx = tileIndexX(homeLon, 9), hy = tileIndexY(homeLat, 9), hx7 = tileIndexX(homeLon, 7), hy7 = tileIndexY(homeLat, 7);
    for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) { snprintf(pth, sizeof(pth), "/t/9/%ld/%ld.png", hx + dx, hy + dy); sim::files[pth] = tile; snprintf(pth, sizeof(pth), "/t/7/%ld/%ld.png", hx7 + dx, hy7 + dy); sim::files[pth] = tile; homeN += 2; }
    for (int i = 0; i < 40; i++) { snprintf(pth, sizeof(pth), "/t/9/%ld/%ld.png", hx + 20 + i % 5, hy + 7 + i / 5); sim::files[pth] = tile; farN++; } sim::files["/repeaters.csv"] = "keep me";
    sim::fsTotal = FFat.usedBytes() + 30000; const size_t freeBefore = FFat.freeBytes(); int removed = tilePrune(200000); int homeLeft = 0, farLeft = 0; for (auto& e : sim::files) { if (e.first.find("/t/") != 0) continue; long z, x, y; sscanf(e.first.c_str(), "/t/%ld/%ld/%ld", &z, &x, &y); if (labs(x - (z == 9 ? hx : hx7)) <= 1 && labs(y - (z == 9 ? hy : hy7)) <= 1) homeLeft++; else farLeft++; }
    printf("  prune: free %zu -> %zu, removed %d; home tiles %d of %d kept, far tiles %d of %d left\n", freeBefore, FFat.freeBytes(), removed, homeLeft, homeN, farLeft, farN);
    check(removed >= 9 && removed < farN && FFat.freeBytes() >= 200000, "storage low: only as many tiles as needed are removed"); check(homeLeft == homeN, "tiles around the home location are kept at every zoom"); check(sim::files.count("/repeaters.csv") && !sim::fsFormatted, "the repeater list survives; nothing is formatted");
    { sim::files["/qso.dat"] = std::string(5000, 'q'); const size_t tot = sim::fsTotal; sim::fsTotal = FFat.usedBytes() + 1000; tileLen = 20000; tileOp = TILE_SAVE; tileZ = 9; tileX = hx; tileY = hy; tileRun();
      check(!sim::fsFormatted && sim::files.count("/qso.dat") && sim::files["/qso.dat"].size() == 5000, "v5.18.1: storage full even after pruning: the tile is not saved and nothing is formatted (logbook kept)"); sim::fsTotal = tot; sim::files.erase("/qso.dat"); }
    removed = tilePrune(100000000); homeLeft = 0; farLeft = 0; int cur = 0; for (auto& e : sim::files) { if (e.first.find("/t/9/") == 0) cur++; else if (e.first.find("/t/7/") == 0) homeLeft++; }
    check(cur == 9 && homeLeft == 0, "if that is not enough, everything except the map being drawn goes"); check(sim::files.count("/repeaters.csv") == 1, "the repeater list is still there");
    mapPeek = true; mapPeekLat = 37.0; mapPeekLon = 35.3; snprintf(pth, sizeof(pth), "/t/9/%ld/%ld.png", tileIndexX(35.3, 9), tileIndexY(37.0, 9)); sim::files[pth] = tile; tilePrune(100000000); check(sim::files.count(pth) == 1, "while looking at a repeater, that map's tiles are the ones kept"); mapPeek = false; sim::fsTotal = 10000000; sim::files = saved; }
  // ---- MESH (Meshtastic over MQTT)
  { auto vi = [](uint64_t v) { std::string o; do { uint8_t c = v & 127; v >>= 7; if (v) c |= 128; o += (char)c; } while (v); return o; };
    auto fv = [&](int n, uint64_t v) { return vi((uint64_t)n << 3) + vi(v); }; auto fb = [&](int n, const std::string& b) { return vi(((uint64_t)n << 3) | 2) + vi(b.size()) + b; };
    auto f32 = [&](int n, uint32_t v) { return vi(((uint64_t)n << 3) | 5) + std::string((const char*)&v, 4); }; auto ff = [&](int n, float f) { uint32_t u; memcpy(&u, &f, 4); return vi(((uint64_t)n << 3) | 5) + std::string((const char*)&u, 4); };
    auto pub = [&](const std::string& topic, const std::string& payload) { std::string v = std::string(1, (char)(topic.size() >> 8)) + (char)(topic.size() & 255) + topic + payload; return std::string(1, (char)0x30) + vi(v.size()) + v; };
    auto env = [&](uint32_t from, uint32_t to, uint32_t id, int port, const std::string& payload, const char* gw) { std::string data = fv(1, port) + fb(2, payload); std::string pkt = f32(1, from) + f32(2, to) + fb(4, data) + f32(6, id) + ff(8, 6.5f) + fv(9, 3) + fv(12, (uint64_t)(int64_t)-97); return pub(std::string("msh/2/e/TA_Mesh/") + gw, fb(1, pkt) + fb(2, "TA_Mesh") + fb(3, gw)); };
    const uint32_t N1 = 0xa1b2c3d4, N2 = 0x0badcafe, ALL = 0xffffffff; std::string feed;
    feed += env(N1, ALL, 101, 4, fb(1, "!a1b2c3d4") + fb(2, "TA6SST Samsun \303\207ar\305\237\304\261") + fb(3, "SST1") + fv(5, 43), "!11112222");
    feed += env(N1, ALL, 102, 3, f32(1, (uint32_t)(int32_t)412900000) + f32(2, (uint32_t)(int32_t)363300000) + fv(3, 120), "!11112222");
    feed += env(N1, ALL, 103, 67, f32(1, 1788000000u) + fb(2, fv(1, 87) + ff(2, 4.02f) + ff(3, 5.5f)), "!11112222");
    feed += env(N1, ALL, 104, 1, "Merhaba TA Mesh, bu bir deneme mesaj\304\261d\304\261r ve iki sat\304\261ra s\304\261\304\237mayacak kadar uzun yaz\304\261lm\304\261\305\237t\304\261r 73", "!11112222");
    feed += env(N1, ALL, 104, 1, "duplicate from another gateway", "!33334444");
    feed += env(N2, N1, 201, 1, "QSL 73", "!33334444");
    feed += pub("msh/2/e/Private/!33334444", fb(1, f32(1, 0x77777777) + f32(2, ALL) + fb(5, std::string(24, 'z')) + f32(6, 301)) + fb(2, "Private") + fb(3, "!33334444"));
    feed += pub("msh/2/e/TA_Mesh/!33334444", std::string(1500, 'j'));                       // oversized packet: must be skipped, stream stays in sync
    feed += env(N2, ALL, 202, 67, fb(3, ff(1, 21.5f) + ff(2, 40.0f)), "!33334444");
    feed += env(N2, ALL, 203, 1, "after the big one", "!33334444"); sim::meshFeed = feed;

    tapHome(4); check(appMode == MODE_MESH && screen == SCR_MESH, "HOME > MESH"); run(3000); check(sim::meshConnects == 0, "no connection attempt before an account is set"); shot("60_mesh_noaccount");
    tap(LB_MENU_X + 40, LB_Y + 20); { int ids[6]; check(menuItems(ids) == 4 && ids[1] == MI_SETTINGS && ids[2] == MI_PACKETS, "mesh menu: HOME, MESH SETTINGS, PACKET LOG, BACK"); } tapMenu(1); check(screen == SCR_SETTINGS && settingRowCount() == 11 && meshPosMode == 0 && !bgMesh && !bgAprs, "mesh settings: eleven rows (v5.20: PORT, TLS, PSK), position sharing and background connection off by default"); shot("61_mesh_settings");
    sim::meshRc = 5; tap(240, setY(MSET_USER)); check(kbPurpose == KB_MESH_USER, "USER NAME row"); typeText("ta6sst"); tapKeyCode(KEY_OK); tap(240, setY(MSET_PASS)); typeText("secret1"); tapKeyCode(KEY_OK); check(!strcasecmp(meshUser, "ta6sst") && !strcasecmp(meshPass, "secret1") && sim::nvs.count("airradar/muser") && sim::nvs.count("airradar/mpass"), "account stored");
    check(!strcmp(meshHost, "mqtt.tamesh.org") && !strcmp(meshRoot, "msh"), "server and root topic have their defaults"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); tapMenu(3); check(screen == SCR_MESH, "back on the mesh screen"); run(4000);
    const int c0 = sim::meshConnects; check(c0 >= 1 && meshRefused == 5 && meshState == MESH_OFF, "wrong password: the server's refusal is shown"); shot("62_mesh_refused"); run(30000); check(sim::meshConnects == c0, "no hammering after a refusal");
    sim::meshRc = 0; sim::meshAcked = false; sim::meshSawConnect = false; sim::meshTx.clear(); sim::us += 301ull * 1000000ull; run(5000); check(sim::meshConnects == c0 + 1 && meshState == MESH_ONLINE && sim::meshSub == "msh/2/e/#", "login accepted: subscribed to msh/2/e/#");
    { const std::string& t = sim::meshTx; check(t.size() > 30 && (uint8_t)t[0] == 0x10 && t.find("MQTT") != std::string::npos && t.find("evb-") != std::string::npos && (t.find("ta6sst") != std::string::npos || t.find("TA6SST") != std::string::npos), "CONNECT packet carries protocol name, client id and user name"); check(t.size() > (size_t)(uint8_t)t[1] + 2 && (uint8_t)t[2 + (uint8_t)t[1]] == 0x82 && (uint8_t)t[9] == 0xC2 && (uint8_t)t[11] == 60, "CONNECT length, flags (clean session, user, password) and keep-alive"); }
    check(meshNodeCount == 3 && meshMsgCount == 3 && meshEncrypted == 1, "packets decoded: 3 nodes, 3 messages, 1 encrypted packet counted"); printf("  mesh: %lu packets, nodes %d, messages %d\n", (unsigned long)meshPackets, meshNodeCount, meshMsgCount);
    const int i1 = meshNodeIndex(N1, false), i2 = meshNodeIndex(N2, false); check(i1 >= 0 && !strcmp(meshNodes[i1].shortName, "SST1") && !strcmp(meshNodes[i1].longName, "TA6SST Samsun Carsi"), "node info: names, Turkish letters folded");
    check(meshNodes[i1].hasPos && fabs(meshNodes[i1].lat - 41.29) < 1e-4 && fabs(meshNodes[i1].lon - 36.33) < 1e-4 && meshNodes[i1].altM == 120, "position"); check(meshNodes[i1].battery == 87 && fabs(meshNodes[i1].voltage - 4.02) < 0.01 && meshNodes[i1].hasSnr && fabs(meshNodes[i1].snr - 6.5) < 0.01 && !strcmp(meshNodes[i1].gateway, "!11112222"), "battery, voltage, SNR, gateway");
    check(i2 >= 0 && meshNodes[i2].hasTemp && fabs(meshNodes[i2].tempC - 21.5) < 0.01 && !meshNodes[i2].hasPos, "environment telemetry"); check(!strncmp(meshMsgs[0].text, "Merhaba TA Mesh, bu bir deneme mesajidir", 40) && meshMsgs[0].from == N1 && !strcmp(meshMsgs[0].chan, "TA_Mesh"), "text message, sender and channel");
    check(!strcmp(meshMsgs[1].text, "QSL 73") && meshMsgs[1].to == N1, "direct message keeps its destination"); check(!strcmp(meshMsgs[2].text, "after the big one"), "an oversized packet is skipped without losing the following ones"); shot("63_mesh_messages");
    tap(240, MM_Y0 + 2 * MM_H + 10); check(screen == SCR_MESH_MSG && meshSelMsg == 0, "tap a message -> full text"); shot("64_mesh_message"); tap(240, 440); tap(MM_NODES_X + 40, LB_Y + 20); check(screen == SCR_MESH_NODES, "NODES"); shot("65_mesh_nodes");
    int row = -1; for (int k = 0; k < meshNodeCount; k++) if (meshOrder[k] == i1) row = k; tap(240, MN_Y0 + row * MN_H + 10); check(screen == SCR_MESH_NODE && meshSelNode == i1, "tap a node -> details"); shot("66_mesh_node"); tap(240, 440); check(screen == SCR_MESH_NODES, "node BACK"); tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_MESH, "nodes BACK");
    tap(MM_MAP_X + 30, LB_Y + 20); check(screen == SCR_MESH_MAP && rptZoom == 1, "MAP: nodes on the outline map"); shot("67_mesh_map"); { int mx, my, zx, zy; rptMapXY(41.29f, 36.33f, mx, my); tap(mx, my); check(rptZoom == RM_ZOOM, "tap zooms in"); shot("67b_mesh_map_zoom"); rptViewXY((float)(mx - RM_X), (float)(my - RM_Y), zx, zy); tap(zx + 3, zy + 2); check(screen == SCR_MESH_NODE && meshSelNode == i1, "tap a node on the map -> its details"); tap(240, 440); check(screen == SCR_MESH_MAP, "node BACK returns to the map"); }
    tap(SATP_BACK_X + 60, SATB_Y + 30); check(rptZoom == 1 && screen == SCR_MESH_MAP, "ZOOM OUT"); tap(SATP_BACK_X + 60, SATB_Y + 30); check(screen == SCR_MESH_NODES, "NODE LIST"); tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_MESH, "back on the mesh screen");
    // sending: what is published must be readable by the same decoder (and by the test's own reader of topic and length)
    { auto published = [&](std::vector<std::string>& topics) { std::vector<std::string> pl; const std::string& t = sim::meshTx; size_t i = 0; while (i + 2 <= t.size()) { const uint8_t type = (uint8_t)t[i]; size_t rem = 0, k = i + 1; for (int sh = 0;; sh += 7) { const uint8_t d = (uint8_t)t[k++]; rem |= (size_t)(d & 127) << sh; if (d < 128) break; } if (type == 0x30) { const size_t tl = ((uint8_t)t[k] << 8) | (uint8_t)t[k + 1]; topics.push_back(t.substr(k + 2, tl)); pl.push_back(t.substr(k + 2 + tl, rem - 2 - tl)); if (FILE* df = fopen("mesh_pub.bin", "ab")) { const std::string& s = pl.back(); const uint16_t n = (uint16_t)s.size(); fwrite(&n, 2, 1, df); fwrite(s.data(), 1, n, df); fclose(df); } } i = k + rem; } return pl; };
      const int m0 = meshMsgCount; sim::meshTx.clear(); tap(MM_WRITE_X + 60, MSG_BTN_Y + 30); check(screen == SCR_KEYBOARD && kbPurpose == KB_MESH_TEXT, "WRITE TO CHANNEL opens the keyboard"); typeText("merhaba 73"); tapKeyCode(KEY_OK); check(screen == SCR_MESH && meshSent == 1, "OK publishes the message");
      std::vector<std::string> topics; std::vector<std::string> pl = published(topics); char want[40]; snprintf(want, sizeof(want), "msh/2/e/TA_Mesh/!%08lx", (unsigned long)meshNodeId()); check(pl.size() == 2 && topics[0] == want && topics[1] == want && meshNodeId() == 0x28abcdefu, "two packets on msh/2/e/TA_Mesh/!<our node>: who we are, then the text");
      for (auto& x : pl) meshEnvelope((const uint8_t*)x.data(), x.size()); const int me = meshNodeIndex(meshNodeId(), false); check(me >= 0 && strstr(meshNodes[me].longName, "EVB") != nullptr && meshNodes[me].shortName[0], "our node info decodes: name and short name"); printf("  our node: !%08lx '%s' / '%s'\n", (unsigned long)meshNodeId(), meshNodes[me].longName, meshNodes[me].shortName);
      check(meshMsgCount == m0 + 1 && meshMsgs[meshMsgCount - 1].from == meshNodeId() && meshMsgs[meshMsgCount - 1].to == 0xffffffffu && !strcasecmp(meshMsgs[meshMsgCount - 1].text, "merhaba 73") && !strcmp(meshMsgs[meshMsgCount - 1].chan, "TA_Mesh"), "our text decodes: from us, to everyone, on the channel"); drawMeshRows(); shot("68_mesh_sent");
      sim::meshTx.clear(); int rowQ = -1; for (int r = 0; r < MM_ROWS; r++) { const int idx = meshMsgCount - 1 - r; if (idx >= 0 && !strcmp(meshMsgs[idx].text, "QSL 73")) rowQ = r; } tap(240, MM_Y0 + rowQ * MM_H + 10); check(screen == SCR_MESH_MSG, "open a received message"); tap(SATP_BACK_X + 60, SATB_Y + 30); check(kbPurpose == KB_MESH_TEXT && meshReplyTo == N2, "REPLY (DIRECT) addresses its sender"); typeText("ok"); tapKeyCode(KEY_OK);
      topics.clear(); pl = published(topics); check(pl.size() == 1, "node info is not repeated within the hour"); meshEnvelope((const uint8_t*)pl[0].data(), pl[0].size()); check(meshMsgs[meshMsgCount - 1].to == N2 && !strcasecmp(meshMsgs[meshMsgCount - 1].text, "ok"), "the reply is addressed to that node only");
      // position sharing
      auto onTopic = [&](const char* part) { std::vector<std::string> tp, all = published(tp), out; for (size_t i = 0; i < all.size(); i++) if (tp[i].find(part) != std::string::npos) out.push_back(all[i]); return out; };
      const int me2 = meshNodeIndex(meshNodeId(), false); sim::meshTx.clear(); check(!meshSendPosition(), "position sharing off: nothing is sent"); topics.clear(); check(published(topics).empty(), "no packet at all");
      meshPosMode = 1; meshSavePosMode(); check(sim::nvs["airradar/mpos"] == "1", "setting stored"); sim::meshTx.clear(); check(meshSendPosition(), "approximate position sent"); pl = onTopic("/2/e/"); { auto mp = onTopic("msh/2/map/"); check(mp.size() == 1 && mp[0].find(fv(1, 73)) != std::string::npos && mp[0].find(fv(12, 13)) != std::string::npos && mp[0].find(fv(14, 1)) != std::string::npos && mp[0].find("HamDeck-ESP32") != std::string::npos, "a map report goes to msh/2/map/ like a real device, 13-bit precision"); check(mp[0].find(f32(9, (uint32_t)(int32_t)lround(homeLat * 1e7))) == std::string::npos, "the map report does not carry the exact latitude"); } meshEnvelope((const uint8_t*)pl.back().data(), pl.back().size());
      { double km, brg; greatCircle(homeLat, homeLon, meshNodes[me2].lat, meshNodes[me2].lon, km, brg); printf("  approximate position: %.4f %.4f, %.2f km from the real one\n", meshNodes[me2].lat, meshNodes[me2].lon, km); check(meshNodes[me2].hasPos && km > 0.05 && km < 3.5, "the approximate position is a coarse grid point within about 3 km, not the real location");
        bool hasBits = false; for (size_t i = 0; i + 2 < pl.back().size(); i++) if ((uint8_t)pl.back()[i] == 0xb8 && (uint8_t)pl.back()[i + 1] == 0x01 && (uint8_t)pl.back()[i + 2] == 13) hasBits = true; check(hasBits, "the packet states its precision (13 bits)");
        meshPosMode = 2; meshSavePosMode(); sim::meshTx.clear(); meshSendPosition(); pl = onTopic("/2/e/"); { auto mp = onTopic("msh/2/map/"); check(mp.size() == 1 && mp[0].find(fv(12, 15)) != std::string::npos && mp[0].find(f32(9, (uint32_t)(int32_t)lround(homeLat * 1e7))) == std::string::npos, "exact mode: the map report still stays at 15 bits (firmware limit)"); } meshEnvelope((const uint8_t*)pl.back().data(), pl.back().size()); greatCircle(homeLat, homeLon, meshNodes[me2].lat, meshNodes[me2].lon, km, brg); check(km < 0.01, "exact mode sends the configured location"); }
      meshPosMode = 1; meshSavePosMode(); { const int am = appMode; appMode = MODE_HOME; meshPositionService(1); appMode = am; } sim::meshTx.clear(); meshPositionService(100000); meshPositionService(120000); topics.clear(); check(published(topics).empty(), "after connecting it waits half a minute"); meshPositionService(131000); check(onTopic("/2/e/").size() == 1, "then sends the position once");
      meshPositionService(131000 + 899000); check(onTopic("/2/e/").size() == 1, "nothing more for 15 minutes"); meshPositionService(131000 + 900000); check(onTopic("/2/e/").size() == 2 && onTopic("/2/map/").size() == 2, "then the next one, with its map report");
      { char o[40]; const char* s1 = "\360\237\221\213"; meshCopyText(o, sizeof(o), (const uint8_t*)s1, 4); check(!strcmp(o, "(wave)"), "a single emoji is no longer shown as ????"); const char* s2 = "selam \360\237\221\215\360\237\217\274 73 \360\237\233\260\357\270\217"; meshCopyText(o, sizeof(o), (const uint8_t*)s2, strlen(s2)); printf("  emoji text: [%s]\n", o); check(!strcmp(o, "selam (+1) 73 *"), "emoji with modifiers: short stand-ins, unknown ones as *"); const char* s3 = "\303\247ok g\303\274zel \342\200\246 \377"; meshCopyText(o, sizeof(o), (const uint8_t*)s3, strlen(s3)); printf("  turkish text: [%s]\n", o); check(strstr(o, "ok g") && strstr(o, "zel ...") && !strchr(o, '?'), "Turkish letters still fold, broken bytes are dropped"); }
      // behave like a real node: acknowledge direct messages, answer name and position requests
      { const uint32_t me = meshNodeId(); uint32_t t = millis() + 200000; auto raw = [&](uint32_t from, uint32_t to, uint32_t id, const std::string& data, bool wantAck) { std::string pkt = f32(1, from) + f32(2, to) + fb(4, data) + f32(6, id) + (wantAck ? fv(10, 1) : std::string()); std::string e = fb(1, pkt) + fb(2, "TA_Mesh") + fb(3, "!a1b2c3d4"); meshEnvelope((const uint8_t*)e.data(), e.size()); };
        const std::string usr = fb(1, "!a1b2c3d4") + fb(2, "Node One") + fb(3, "N1");
        sim::meshTx.clear(); raw(N1, me, 777, fv(1, 1) + fb(2, "direct hi"), true); meshReplyService(t += 1000); pl = onTopic("/2/e/"); check(pl.size() == 1 && pl[0].find(f32(2, N1)) != std::string::npos && pl[0].find(fv(1, 5) + fb(2, std::string("\030\000", 2)) + f32(6, 777)) != std::string::npos, "a direct message asking for an ack gets a routing ack naming its packet id");
        sim::meshTx.clear(); raw(N1, ALL, 780, fv(1, 1) + fb(2, "to all"), true); meshReplyService(t += 1000); check(onTopic("/2/").empty(), "broadcasts are not acknowledged");
        sim::meshTx.clear(); raw(N1, me, 778, fv(1, 4) + fb(2, usr) + fv(3, 1), false); meshReplyService(t += 10000); pl = onTopic("/2/e/"); check(pl.size() == 1 && pl[0].find(f32(2, N1)) != std::string::npos && pl[0].find(fv(1, 4)) != std::string::npos && pl[0].find(f32(6, 778)) != std::string::npos && pl[0].find("EVB") != std::string::npos, "a node asking who we are gets our node info, addressed to it");
        sim::meshTx.clear(); raw(N1, me, 779, fv(1, 3) + fv(3, 1), false); meshReplyService(t += 1000); pl = onTopic("/2/e/"); check(pl.size() == 1 && pl[0].find(f32(2, N1)) != std::string::npos && pl[0].find(f32(6, 779)) != std::string::npos && onTopic("/2/map/").empty(), "a position request is answered to that node while sharing is on");
        meshPosMode = 0; meshSavePosMode(); sim::meshTx.clear(); raw(N1, me, 781, fv(1, 3) + fv(3, 1), false); meshReplyService(t += 1000); check(onTopic("/2/").empty(), "and not answered while sharing is off");
        // licensed (ham) networks: firmware ignores node info whose is_licensed differs from its own
        check(!meshInfoLicensed, "node info starts without the licensed flag"); { const uint16_t y0 = meshLicYes, n0 = meshLicNo; meshLicYes = 2; meshLicNo = 1; sim::meshTx.clear(); meshReplyService(t += 70000); check(onTopic("/2/").empty() && !meshNetLicensed(), "three node infos (2 licensed, 1 not) are not enough to switch"); meshLicYes = 12; meshLicNo = 9; meshReplyService(t += 70000); check(onTopic("/2/").empty() && !meshNetLicensed(), "a mixed network (12 to 9) keeps the current value"); meshLicYes = y0; meshLicNo = n0; }
        const int need = (meshLicNo * 2 > 10 ? meshLicNo * 2 : 10) + 1; sim::meshTx.clear(); for (int i = 0; i < need; i++) raw(0x70000000u + i, ALL, 900 + i, fv(1, 4) + fb(2, usr + fv(6, 1)), false);
        meshReplyService(t += 70000); pl = onTopic("/2/e/"); check(pl.size() == 1 && pl[0].find(fv(1, 4)) != std::string::npos && pl[0].find("EVB") != std::string::npos && meshInfoLicensed, "when the network runs licensed, our node info is announced again with the flag"); { bool flag = false; for (size_t i = 0; i + 1 < pl[0].size(); i++) if ((uint8_t)pl[0][i] == 0x30 && pl[0][i + 1] == 1) flag = true; check(flag, "is_licensed field present"); }
        sim::meshTx.clear(); meshReplyService(t += 70000); check(onTopic("/2/").empty(), "and only once");
        // delivery confirmation for direct messages (v4.6)
        { sim::meshTx.clear(); meshReplyTo = N1; check(meshSendText("are you there"), "direct text sent"); pl = onTopic("/2/e/"); std::string e = pl.back(); meshEnvelope((const uint8_t*)e.data(), e.size()); const int mi = meshMsgCount - 1; const uint32_t mid = meshMsgs[mi].id;
          check(meshMsgs[mi].from == me && meshMsgs[mi].to == N1 && mid != 0 && meshMsgs[mi].state == MESH_ACK_WAIT && !strcmp(meshAckText(mi), "waiting"), "a direct message asks for an ack and shows as waiting");
          raw(N2, me, 990, fv(1, 5) + fb(2, std::string("\030\000", 2)) + f32(6, mid), false); check(meshMsgs[mi].state == MESH_ACK_WAIT, "an ack from some other node does not count");
          raw(N1, me, 991, fv(1, 5) + fb(2, std::string("\030\000", 2)) + f32(6, mid + 2), false); check(meshMsgs[mi].state == MESH_ACK_WAIT, "nor an ack for another packet");
          raw(N1, me, 992, fv(1, 5) + fb(2, std::string("\030\000", 2)) + f32(6, mid), false); check(meshMsgs[mi].state == MESH_ACK_OK && !strcmp(meshAckText(mi), "DELIVERED"), "the recipient's ack marks it DELIVERED"); meshSelMsg = mi; showScreen(SCR_MESH_MSG); shot("68b_mesh_delivered"); showScreen(SCR_MESH); shot("68c_mesh_rows_ack");
          sim::meshTx.clear(); meshReplyTo = N1; meshSendText("second try"); pl = onTopic("/2/e/"); e = pl.back(); meshEnvelope((const uint8_t*)e.data(), e.size()); const int m2 = meshMsgCount - 1; raw(N2, me, 993, fv(1, 5) + fb(2, std::string("\030\005", 2)) + f32(6, meshMsgs[m2].id), false); check(meshMsgs[m2].state == MESH_ACK_FAIL, "an error report from the network marks it FAILED");
          sim::meshTx.clear(); meshReplyTo = N1; meshSendText("third"); pl = onTopic("/2/e/"); e = pl.back(); meshEnvelope((const uint8_t*)e.data(), e.size()); const int m3 = meshMsgCount - 1; meshMsgs[m3].unixTime -= 200; check(!strcmp(meshAckText(m3), "NO ACK"), "no ack within two minutes: NO ACK");
          sim::meshTx.clear(); meshReplyTo = ALL; meshSendText("to the channel"); pl = onTopic("/2/e/"); e = pl.back(); meshEnvelope((const uint8_t*)e.data(), e.size()); check(meshMsgs[meshMsgCount - 1].state == MESH_ACK_NONE && meshMsgs[meshMsgCount - 1].to == ALL, "channel messages carry no ack request"); } meshLicYes = 0; meshLicNo = 5; meshInfoLicensed = false; } }
    const int p0 = sim::meshPings; sim::us += 40ull * 1000000ull; run(3000); check(sim::meshPings == p0 + 1 && meshState == MESH_ONLINE, "keep-alive ping every 30 s"); sim::us += 130ull * 1000000ull; run(1000); check(meshState == MESH_ONLINE || sim::meshConnects >= 2, "silence leads to a reconnect, not a hang");
    pressBoot(); check(screen == SCR_MESH, "BOOT -> mesh main screen"); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(0); check(screen == SCR_HOME && appMode == MODE_HOME, "mesh menu HOME"); run(1500); check(!sim::meshConn, "leaving the mode closes the connection");
    // background connections (v4.4)
    tapHome(4); run(25000); check(meshState == MESH_ONLINE, "back in MESH: online again"); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(1); tap(240, setY(MSET_BG)); check(bgMesh && sim::nvs["airradar/bgm"] == "1", "STAY CONNECTED row turns the background connection on and stores it"); shot("61b_mesh_settings_bg");
    tap(SET_BACK_X + 60, SET_BACK_Y + 30); tapMenu(0); check(screen == SCR_HOME && appMode == MODE_HOME, "to HOME"); run(3000); check(sim::meshConn && meshState == MESH_ONLINE, "with the setting on, leaving MESH keeps the connection");
    { const int c0 = meshMsgCount; sim::meshRx += env(N1, ALL, 5001, 1, "anyone on 433?", "!a1b2c3d4"); sim::meshRx += env(N2, N1, 5002, 1, "private to someone else", "!a1b2c3d4"); run(1500); check(meshMsgCount == c0 + 2 && meshUnread == 1, "a channel message arriving on HOME is stored and counted; other people's direct messages are not counted"); shot("69_home_new");
      sim::meshRx += env(N1, meshNodeId(), 5003, 1, "hello TA6SST", "!a1b2c3d4"); run(1500); check(meshUnread == 2, "a direct message to us counts too");
      tapHome(0); check(appMode == MODE_RADAR, "HOME > RADAR"); run(4000); check(sim::meshConn && meshState == MESH_ONLINE, "still connected in radar mode"); shot("69b_radar_new");
      const uint32_t s0 = meshSent; const int mc0 = sim::meshConnects, pg0 = sim::meshPings; for (int k = 0; k < 8; k++) { sim::us += 25ull * 1000000ull; run(1500); } check(meshState == MESH_ONLINE && sim::meshConnects == mc0 && sim::meshPings >= pg0 + 4, "keep-alive pings continue in another mode; no reconnect");
      pressBoot(); tap(LB_MENU_X + 40, LB_Y + 20); run(800); check(screen == SCR_MENU && uiTitledScreen == SCR_MENU, "radar menu (a titled page)"); shot("69c_menu_new"); tapMenu(0); check(screen == SCR_HOME, "menu HOME");
      strcpy(cfgCall, "TA6SST");
      { const int c0 = messageCount; aprsHandleLine("OK1TNT-14>APRS,TCPIP*,qAC,T2TEST::TA6SST   :rej\312", millis()); aprsHandleLine("HP1CDW-2>APRS,TCPIP*,qAC,T2TEST::TA6SST   :rej\357\277\275", millis()); aprsHandleLine("N0CALL>APRS,TCPIP*,qAC,T2TEST::TA6SST   :ack\3121}", millis()); check(messageCount == c0, "ack/rej packets with odd bytes in the number are control packets, not shown as messages (v4.7.1)");
        aprsHandleLine("N0CALL>APRS,TCPIP*,qAC,T2TEST::TA6SST   :rejoin us at 8", millis()); check(messageCount == c0 + 1, "ordinary text starting with rej is still a message"); messageCount = c0; }
      // APRS emergency alarm (v4.9): Mic-E status "Emergency" = the first three destination characters are digits
      { const int c0 = stationCount; auto logs = [](const char* w) { int n = 0; for (auto& l : sim::serialLog) if (l.find(w) != std::string::npos) n++; return n; }; auto red = []() { for (uint32_t v : sim::ledLog) if (v == 0x180000) return true; return false; };
        check(emgAlarmOn && !emgActive, "emergency alarm is on by default, nothing active"); aprsHandleLine("TA1ENR-9>TQ0P00,TCPIP*,qAC,T2TEST:`9XNl 0>/on the road", millis()); { const int i = aprsFindStation("TA1ENR-9"); check(i >= 0 && !stations[i].emergency && !emgActive && fabs(stations[i].lat - 41.0) < 0.01 && fabs(stations[i].lon - 29.008) < 0.01, "an ordinary Mic-E packet (En Route) is placed on the map and raises no alarm"); }
        aprsHandleLine("TA6SST>410P00,TCPIP*,qAC,T2TEST:`9XNl 0>/own packet", millis()); check(!emgActive, "our own callsign never raises the alarm");
        const int l0 = logs("APRS ACIL DURUM"); aprsHandleLine("TA1EMG-9>410P00,TCPIP*,qAC,T2TEST:`9XNl 0>/emergency test", millis()); { const int i = aprsFindStation("TA1EMG-9"); check(i >= 0 && stations[i].emergency && emgActive && !strcmp(emgCall, "TA1EMG-9") && logs("APRS ACIL DURUM") == l0 + 1, "a Mic-E Emergency packet raises the alarm for that station"); }
        sim::ledLog.clear(); run(1500); check(red(), "the LED flashes red"); shot("69h_home_sos"); aprsHandleLine("TA1EMG-9>410P00,TCPIP*,qAC,T2TEST:`9XNl 0>/emergency test", millis()); check(logs("APRS ACIL DURUM") == l0 + 1, "repeats from the same station do not sound again");
        showScreen(SCR_COMMON); run(800); shot("69i_settings_sos"); { const int i = aprsFindStation("TA1EMG-9"); selStation = stations[i]; showScreen(SCR_STATION); shot("69j_station_emergency"); run(300); check(!emgActive, "opening the station's page silences the alarm"); }
        aprsHandleLine("TA1EMG-9>410P00,TCPIP*,qAC,T2TEST:`9XNl 0>/emergency test", millis()); check(!emgActive, "and it stays quiet for that station for half an hour");
        emgAlarmOn = false; aprsHandleLine("TA1EMX-7>410P00,TCPIP*,qAC,T2TEST:`9XNl 0>/emergency test", millis()); check(!emgActive, "EMERGENCY ALARM off: no alarm"); emgAlarmOn = true;
        aprsHandleLine("TA1EMY-7>410P00,TCPIP*,qAC,T2TEST:`9XNl 0>/emergency test", millis()); check(emgActive, "another station does raise it"); sim::us += 601ull * 1000000ull; run(1500); check(!emgActive, "and it stops by itself after ten minutes"); run(30000);
        stationCount = c0; emgCall[0] = 0; emgStartMs = 0; showScreen(SCR_HOME); }
      bgAprs = true; bgSave(); check(sim::nvs["airradar/bga"] == "1", "APRS background setting stored"); const int a0 = sim::aprsConnects, aSave = sim::aprsConnects; run(8000); check(appMode == MODE_HOME && sim::aprsConnects == a0 + 1 && aprsState == APRS_ONLINE, "APRS-IS connects from HOME when its background setting is on");
      { const int ac = sim::aprsConnects; tapHome(2); check(appMode == MODE_DMR, "HOME > DMR"); run(2500); check(sim::meshConn && meshState == MESH_ONLINE && aprsState == APRS_ONLINE && sim::aprsConn && sim::aprsConnects == ac, "v5.8.1: both background connections stay up in DMR mode (no reconnect)");
        screenSleep(); run(1500); screenWake(); run(1500); check(sim::aprsConnects == ac && aprsState == APRS_ONLINE && meshState == MESH_ONLINE, "screen off and on in DMR mode: no reconnect");
        sim::heapFree = 20000; run(2500); check(bgLowMem && !sim::meshConn && meshState == MESH_OFF && aprsState != APRS_ONLINE, "low internal memory in DMR mode: both are held back"); sim::heapFree = 80000; run(3000); check(bgLowMem && meshState == MESH_OFF, "and stay held back for the rest of DMR mode (no flapping)"); }
      pressBoot(); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(0); check(screen == SCR_HOME, "DMR menu HOME"); run(25000); check(meshState == MESH_ONLINE && aprsState == APRS_ONLINE, "both come back after DMR"); shot("69d_home_both");
      tapHome(4); run(1500); check(screen == SCR_MESH && meshUnread == 0 && meshMsgCount == c0 + 3, "opening MESH shows the messages and clears the count"); shot("69e_mesh_after");
      // packet log (v4.5)
      tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(2); check(screen == SCR_MESH_FEED && meshPktCount > 3, "mesh menu > PACKET LOG"); shot("69f_mesh_packets"); check(meshPkts[meshPktCount - 1].port == 1 && meshPkts[meshPktCount - 1].to == meshNodeId() && meshPkts[meshPktCount - 1].from == N1, "newest row is the direct text to us");
      tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_MESH, "packet log BACK");
      // messages and nodes survive a restart (v4.5)
      check(sim::files.count("/meshmsg.dat") == 1, "messages were written to the file during a page change");
      { meshStoreSavedMs = 0; meshStoreDirty = true; showScreen(SCR_MESH); meshNodesSave(); const int mc = meshMsgCount, nc = meshNodeCount; char last[248]; strcpy(last, meshMsgs[mc - 1].text); const uint32_t n0 = meshNodes[0].id;
        meshMsgCount = meshNodeCount = 0; memset(meshMsgs, 0, sizeof(MeshMsg) * MESH_MSGS); memset(meshNodes, 0, sizeof(MeshNode) * MESH_NODES); meshStoreLoad(); check(meshMsgCount == mc && meshNodeCount == nc && !strcmp(meshMsgs[mc - 1].text, last) && meshNodes[0].id == n0, "after a restart messages and nodes come back from the file");
        const std::string before = sim::files["/meshmsg.dat"]; sim::meshRx += env(N1, ALL, 5010, 1, "one more", "!a1b2c3d4"); run(1500); showScreen(SCR_MESH); check(sim::files["/meshmsg.dat"] == before && meshStoreDirty, "no second flash write within a minute");
        sim::us += 61ull * 1000000ull; run(500); showScreen(SCR_MESH); check(sim::files["/meshmsg.dat"] != before && !meshStoreDirty, "written at the next page change after a minute");
        const std::string b2 = sim::files["/meshmsg.dat"]; sim::meshRx += env(N1, ALL, 5011, 1, "and another", "!a1b2c3d4"); run(3000); check(sim::files["/meshmsg.dat"] == b2, "nothing written while the page stays open"); sim::us += 605ull * 1000000ull; run(6000); check(sim::files["/meshmsg.dat"] != b2, "after ten minutes without a page change it is saved anyway"); run(30000);
        const std::string keep = sim::files["/meshmsg.dat"], keepN = sim::files["/mesh.dat"]; meshNodesSave(); const std::string keepN2 = sim::files["/mesh.dat"]; const int mc2 = meshMsgCount, nc2 = meshNodeCount;
        sim::files["/mesh.dat"] = keepN2.substr(0, 100); meshMsgCount = meshNodeCount = 0; meshStoreLoad(); check(meshNodeCount == 0 && meshMsgCount == mc2, "a damaged node file is ignored; the messages, in their own file, still load"); sim::files["/mesh.dat"] = keepN2; meshStoreLoad(); check(meshMsgCount == mc2 && meshNodeCount == nc2, "and the good one loads again"); }
      // sound on a new message (v4.5)
      showScreen(SCR_MESH); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(1); check(bgMesh == 1 && sim::nvs["airradar/bgm"] == "1" && sndMesh == 2, "STAY CONNECTED has two states now; the message tone lives in SETTINGS > SOUND"); shot("61c_mesh_settings_sound"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); tapMenu(0); check(screen == SCR_HOME, "HOME"); run(26000); check(meshState == MESH_ONLINE, "online on HOME");
      { auto logged = [](const char* what) { int n = 0; for (auto& l : sim::serialLog) if (l.find(what) != std::string::npos) n++; return n; }; const int l0 = logged("Mesaj uyarisi"); sim::meshRx += env(N1, ALL, 5020, 1, "beep?", "!a1b2c3d4"); run(1500); check(logged("Mesaj uyarisi") == l0 + 1, "a new message plays its tone"); tapHome(3); check(appMode == MODE_SAT, "HOME > SATELLITES"); run(4000); shot("69g_sat_new"); pressBoot(); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(0); check(screen == SCR_HOME, "sat menu HOME"); }
      tapHome(4); run(500); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(1); tap(240, setY(MSET_BG)); check(!bgMesh, "second tap: off again"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); tapMenu(0); run(1500); check(!sim::meshConn, "off: leaving closes the connection as before");
      bgAprs = false; bgSave(); run(1500); check(aprsState != APRS_ONLINE, "APRS background off: disconnected outside its mode"); cfgCall[0] = 0; (void)s0; sim::aprsConnects = aSave; sim::aprsFeedPos = 0; stationCount = 0; aprsNextTryMs = millis(); aprsPackets = 0; } }
  tapHome(6); check(screen == SCR_COMMON && appMode == MODE_HOME, "HOME > SETTINGS"); shot("14_settings");
  // saved WiFi networks (v4.8)
  { check(wifiNetCount == 1 && !strcmp(wifiNets[0].ssid, cfgSsid), "the network from the previous version is carried over as the first saved network");
    tapCommon(CSET_WIFI); check(screen == SCR_WIFI && wifiSetupActive, "WIFI row opens the saved-networks page"); shot("15_wifi_page");
    tap(12 + 40, WL_BTN_Y + 20); check(screen == SCR_WIFI_LIST, "ADD opens the scan list"); shot("15_wifi_list");
    // add a second network: Cafe is open in the scan model
    tap(240, WL_ROW_Y0 + 2 * WL_ROW_H + 20); check(screen == SCR_WIFI_RESULT && wifiResultOk && wifiNetCount == 2 && !strcmp(cfgSsid, "Cafe"), "choosing an open network connects and saves it as the second network"); tap(240, RES_BTN_Y + 20); check(screen == SCR_WIFI, "OK returns to the WIFI page");
    // hidden network with a typed name
    tap(12 + 40, WL_BTN_Y + 20); tap(240, WL_ROW_Y0 + 3 * WL_ROW_H + 20); check(screen == SCR_KEYBOARD && kbPurpose == KB_WIFI_SSID, "last row of the list: HIDDEN NETWORK asks for the name"); typeText("office"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD && kbPurpose == KB_WIFI_PASS, "then the password"); typeText("secret123"); tapKeyCode(KEY_OK);
    check(wifiResultOk && wifiNetCount == 3 && wifiNetFind("office") >= 0 && (wifiNets[wifiNetFind("office")].flags & WN_HIDDEN) && !strcmp(wifiNets[wifiNetFind("office")].pass, "secret123"), "hidden network saved with its password"); tap(240, RES_BTN_Y + 20); shot("15b_wifi_three");
    // a fourth pushes out the least recently used one (HomeNet is the oldest)
    { const std::string first = wifiNets[0].ssid; snprintf(selSsid, sizeof(selSsid), "Phone"); selOpen = false; selHidden = false; wifiConnectSelected("hotspot1"); check(wifiNetCount == 3 && wifiNetFind("Phone") >= 0 && wifiNetFind(first.c_str()) < 0, "a fourth network replaces the least recently used one"); tap(240, RES_BTN_Y + 20); }
    // options page
    { const int ph = wifiNetFind("Phone"); tap(240, WN_ROW_Y0 + ph * WN_ROW_H + 20); check(screen == SCR_WIFI_NET && wifiSelNet == ph, "tapping a saved network opens its options");
      tap(240, setY(WNR_SAVER)); check((wifiNets[ph].flags & WN_METERED) && wifiMetered, "DATA SAVER on for the connected network takes effect at once"); check(tileRequest(TILE_NET, 10, 1, 1) == -103, "data saver: no map tile downloads");
      tap(240, setY(WNR_PRIORITY)); check(wifiNets[ph].flags & WN_FIRST, "PRIORITY: FIRST"); { const int cf = wifiNetFind("Cafe"); wifiNets[cf].flags |= WN_FIRST; wifiSelNet = cf; wifiNetTap(WNR_PRIORITY); check(!(wifiNets[cf].flags & WN_FIRST), "tapping FIRST again clears it"); wifiNetTap(WNR_PRIORITY); check((wifiNets[cf].flags & WN_FIRST) && !(wifiNets[ph].flags & WN_FIRST), "only one network can be FIRST"); wifiNetTap(WNR_PRIORITY); wifiSelNet = ph; }
      const double lat0 = homeLat, lon0 = homeLon; char name0[17]; strcpy(name0, homeName);
      tap(240, setY(WNR_LOC)); check((wifiNets[ph].flags & WN_LOC) && !strcmp(wifiNets[ph].locName, homeName) && wifiNets[ph].lat == homeLat, "LOCATION HERE remembers the current location for this network"); showScreen(SCR_WIFI_NET); shot("15c_wifi_net");
      // another network gets another location; switching networks switches the location
      const int cf = wifiNetFind("Cafe"); wifiNets[cf].flags |= WN_LOC; strcpy(wifiNets[cf].locName, "WORK"); wifiNets[cf].lat = 39.92; wifiNets[cf].lon = 32.85; wifiNetApply(cf); check(!strcmp(homeName, "WORK") && fabs(homeLat - 39.92) < 1e-9 && !wifiMetered && !strcmp(cfgSsid, "Cafe"), "connecting to a network with a location selects that location; data saver follows the network too");
      wifiNetApply(ph); check(!strcmp(homeName, name0) && homeLat == lat0 && homeLon == lon0 && wifiMetered, "and back again with the other network");
      // editing LOCATION while connected updates that network's location
      applyLocation(41.5, 29.5); saveSettings(); wifiNetLocSync(); check(wifiNets[ph].lat == 41.5 && wifiNets[cf].lat == 39.92, "changing LOCATION updates the connected network's remembered location only"); applyLocation(lat0, lon0); saveSettings(); wifiNetLocSync();
      // stored and reloaded
      wifiNetsLoad(); check(wifiNetCount == 3 && (wifiNets[wifiNetFind("Phone")].flags & (WN_METERED | WN_LOC)) == (WN_METERED | WN_LOC) && !strcmp(wifiNets[wifiNetFind("office")].pass, "secret123"), "networks, options and passwords survive a restart");
      // forget needs two taps
      wifiSelNet = wifiNetFind("office"); showScreen(SCR_WIFI_NET); tap(240, setY(WNR_FORGET)); check(wifiNetCount == 3 && screen == SCR_WIFI_NET, "FORGET: first tap only asks"); tap(240, setY(WNR_FORGET)); check(wifiNetCount == 2 && wifiNetFind("office") < 0 && screen == SCR_WIFI, "second tap removes the network"); }
    // roaming with the radio model: leave home, arrive at work
    { sim::air = {{"Phone", -70}, {"Neighbour", -40}}; sim::wifiUp = true; sim::ssid = "Phone"; tap(WP_BACK_X + 40, WL_BTN_Y + 20); check(screen == SCR_COMMON && !wifiSetupActive, "WIFI page BACK -> settings"); run(1000); check(wifiCurNet == wifiNetFind("Phone"), "connected network recognised");
      const uint32_t d0 = wifiDrops; sim::air = {{"Neighbour", -40}, {"Cafe", -66}}; sim::wifiUp = false; sim::begins.clear(); sim::scans = 0; run(5000); check(wifiDrops == d0 + 1 && sim::scans == 0, "connection lost: counted, no scan yet"); sim::us += 12ull * 1000000ull; run(3000);
      check(sim::scans >= 1 && sim::wifiUp && sim::ssid == "Cafe" && wifiCurNet == wifiNetFind("Cafe") && !strcmp(homeName, "WORK") && !wifiMetered, "after 15 s it scans, joins the saved network in range and applies its location and data-saver setting");
      // both in range: FIRST wins over the stronger signal
      wifiNets[wifiNetFind("Phone")].flags |= WN_FIRST; sim::air = {{"Cafe", -45}, {"Phone", -80}}; sim::wifiUp = false; run(1000); sim::us += 40ull * 1000000ull; run(3000); check(sim::ssid == "Phone" && sim::wifiUp, "two saved networks in range: the FIRST one is chosen although weaker"); wifiNets[wifiNetFind("Phone")].flags &= ~WN_FIRST;
      sim::wifiUp = false; run(1000); sim::us += 40ull * 1000000ull; run(3000); check(sim::ssid == "Cafe", "without FIRST the stronger signal wins");
      // nothing in range: keeps looking, no setup screen
      sim::air = {{"Neighbour", -40}}; sim::wifiUp = false; const int s0 = sim::scans; run(1000); for (int k = 0; k < 4; k++) { sim::us += 35ull * 1000000ull; run(2000); } check(!sim::wifiUp && sim::scans >= s0 + 3 && screen == SCR_COMMON, "no saved network in range: it keeps scanning every 30 s and stays on the current page");
      sim::air = {{"Phone", -60}}; sim::us += 35ull * 1000000ull; run(3000); check(sim::wifiUp && sim::ssid == "Phone", "and connects when one appears");
      // back to the plain model used by the rest of the scenario
      sim::air.clear(); sim::wifiUp = true; { const int ph = wifiNetFind("Phone"); wifiNets[ph].flags &= ~(WN_METERED | WN_LOC); wifiNets[wifiNetFind("Cafe")].flags &= ~WN_LOC; wifiNetsSave(); wifiNetApply(ph); } check(!wifiMetered, "data saver off again"); }
    check(screen == SCR_COMMON, "still in common settings");
    // web setup panel (v5.0)
    { const std::string npos_guard; auto http = [](const std::string& req) { sim::webOut.clear(); sim::webIn = req; sim::webPending = true; run(300); return sim::webOut; };
      auto bodyOf = [](const std::string& r) { const size_t k = r.find("\r\n\r\n"); return k == std::string::npos ? std::string() : r.substr(k + 4); };
      auto get = [&](const std::string& path, const std::string& tok) { return http("GET " + path + " HTTP/1.1\r\nHost: 192.168.1.50\r\n" + (tok.empty() ? "" : "X-Token: " + tok + "\r\n") + "\r\n"); };
      auto post = [&](const std::string& path, const std::string& tok, const std::string& b) { return http("POST " + path + " HTTP/1.1\r\nHost: 192.168.1.50\r\nContent-Length: " + std::to_string(b.size()) + "\r\n" + (tok.empty() ? "" : "x-token: " + tok + "\r\n") + "\r\n" + b); };
      auto has = [](const std::string& s, const char* w) { return s.find(w) != std::string::npos; };
      // remember what the test changes
      const double lat0 = homeLat, lon0 = homeLon; char name0[17], call0[10]; strcpy(name0, homeName); strcpy(call0, cfgCall); const bool tr0 = dmrTurkey; uint32_t tg0[DMR_TG_SLOTS]; memcpy(tg0, dmrTg, sizeof(tg0)); if (!quickLoaded) quickLoad(); QuickTo to0[QK_SLOTS]; char tx0[QK_SLOTS][44]; memcpy(to0, quickTo, sizeof(to0)); memcpy(tx0, quickText, sizeof(tx0)); char cm0[37], st0[41], mu0[32]; strcpy(cm0, beaconComment); strcpy(st0, beaconStatus); strcpy(mu0, meshUser);
      tapCommon(CSET_WIFI); check(screen == SCR_WIFI && !webOn && !sim::webListening, "WIFI page; the web panel is not running"); shot("15e_wifi_page_web"); tap(WP_WEB_X + 40, WL_BTN_Y + 20); check(screen == SCR_WEB && webOn && sim::webListening && strlen(webPin) == 6, "WEB starts the panel and shows a 6-digit PIN"); shot("15f_web_setup");
      std::string r = get("/", ""); { const std::string b = bodyOf(r); check(has(r, "HTTP/1.1 200") && has(b, "web setup") && has(r, ("Content-Length: " + std::to_string(b.size()) + "\r\n").c_str()) && b.size() > 4000, "GET / serves the page with a correct length"); check(!has(b, webPin), "the page does not contain the PIN"); }
      check(has(get("/api/config", ""), "HTTP/1.1 401") && has(get("/api/config", "0123456789abcdef"), "HTTP/1.1 401"), "settings need a sign-in"); check(has(post("/api/config", "", "{\"callsign\":\"TA1HAK\"}"), "401") && !strcmp(cfgCall, call0), "and cannot be changed without it");
      { std::string wrong = "111111"; if (wrong == webPin) wrong = "222222"; r = post("/api/login", "", wrong); check(has(r, "HTTP/1.1 403") && webFails == 1 && webToken[0] == 0, "a wrong PIN is refused and counted"); }
      r = post("/api/login", "", webPin); const std::string tok = webToken; check(has(r, "HTTP/1.1 200") && tok.size() == 16 && has(r, tok.c_str()) && webFails == 0, "the PIN on the screen signs in and returns a session token");
      { const std::string cfg = bodyOf(get("/api/config", tok)); printf("  web config: %zu bytes\n", cfg.size()); check(has(cfg, (std::string("\"callsign\":\"") + call0 + "\"").c_str()) && has(cfg, "\"name\":\"ISTANBUL\"") && has(cfg, "\"quickText\"") && has(cfg, "\"repeaterSlots\":12") && has(cfg, "\"wifi\":["), "GET /api/config returns the editable settings");
        bool leak = has(cfg, "mpass") || has(cfg, "pass"); for (int i = 0; i < wifiNetCount; i++) if (wifiNets[i].pass[0] && has(cfg, wifiNets[i].pass)) leak = true; if (meshPass[0] && has(cfg, meshPass)) leak = true; check(!leak && has(cfg, wifiNets[0].ssid), "no password of any kind is in it; WiFi networks appear by name only"); }
      r = post("/api/config", tok, "{\"location\":{\"name\":\"ANKARA\",\"lat\":39.92,\"lon\":32.85},\"callsign\":\"ta6sst-7\",\"beacon\":{\"comment\":\"web test\",\"status\":\"\"},\"quickTo\":[{\"call\":\"wxbot\",\"prefix\":\"\"},{\"call\":\"WTSAPP\",\"prefix\":\"@ali \"}],\"quickText\":[\"73\",\"QRV on 145.500\"],\"dmr\":{\"turkey\":false,\"groups\":[28601,91,0,0,0]},\"repeaters\":[{\"name\":\"MY RPT\",\"rx\":439.4,\"tone\":88.5}],\"mesh\":{\"host\":\"mqtt.tamesh.org\",\"user\":\"u1\",\"root\":\"msh\",\"channel\":\"TA_Mesh\"}}");
      check(has(r, "HTTP/1.1 200") && has(r, "\"ok\":true") && webSaves == 1, "POST /api/config accepts a full set of changes");
      check(!strcmp(homeName, "ANKARA") && fabs(homeLat - 39.92) < 1e-9 && fabs(homeLon - 32.85) < 1e-9 && !strcmp(cfgCall, "TA6SST-7") && !strcmp(beaconComment, "web test"), "location, callsign (normalised to capitals) and beacon text applied");
      check(!strcmp(quickTo[0].call, "WXBOT") && !strcmp(quickTo[1].prefix, "@ali ") && quickTo[2].call[0] == 0 && !strcmp(quickText[1], "QRV on 145.500") && quickText[2][0] == 0, "quick recipients (prefix keeps its trailing space) and quick texts replaced");
      check(!dmrTurkey && dmrTg[0] == 28601 && dmrTg[1] == 91 && rptUserCount == 1 && rptUser[0].rxHz == 439400000UL && rptUser[0].toneD == 885 && !strcmp(rptUser[0].name, "MY RPT") && !strcmp(meshUser, "u1"), "DMR groups, own repeater and mesh user applied");
      { const std::string pass0 = sim::nvs["airradar/mpass"]; quickLoaded = false; quickLoad(); rptUserLoaded = false; rptUserCount = 0; rptUserLoad(); check(!strcmp(quickText[1], "QRV on 145.500") && rptUserCount == 1 && sim::nvs["airradar/muser"] == "u1" && sim::nvs["airradar/mpass"] == pass0, "the changes are stored on the device; the stored MQTT password is untouched"); }
      shot("15g_web_saved");
      r = post("/api/config", tok, "{\"location\":{\"name\":\"X\",\"lat\":95,\"lon\":0},\"callsign\":\"TA1ZZZ\"}"); check(has(r, "HTTP/1.1 400") && has(r, "location") && !strcmp(cfgCall, "TA6SST-7") && !strcmp(homeName, "ANKARA"), "one invalid field refuses the whole request; nothing changes");
      check(has(post("/api/config", tok, "{\"callsign\":\"NOT A CALL!\"}"), "400") && has(post("/api/config", tok, "{oops"), "not valid JSON") && has(post("/api/config", tok, "{\"foo\":1}"), "not a settings file"), "bad callsign, broken JSON and unrelated files are refused");
      check(has(post("/api/config", tok, "{\"repeaters\":[{\"name\":\"OUT\",\"rx\":150.0}]}"), "144-146") && rptUserCount == 1, "a repeater outside the amateur bands is refused");
      { const int w0 = webSaves; r = post("/api/config", tok, "{\"sat\":{\"custom\":[{\"catnr\":0,\"name\":\"\",\"downKHz\":436500,\"upKHz\":145900,\"toneHz\":88.5}]}}"); check(has(r, "\"ok\":true") && satCustom[0].toneDHz == 885 && SAT_LIST[SAT_FIXED_COUNT].toneDHz == 885 && has(bodyOf(get("/api/config", tok)), "\"toneHz\":88.5"), "v5.27: web panel sets the CTCSS tone of a custom satellite");
        check(has(post("/api/config", tok, "{\"sat\":{\"custom\":[{\"catnr\":0,\"name\":\"\",\"downKHz\":436500,\"upKHz\":145900,\"toneHz\":30}]}}"), "CTCSS") && satCustom[0].toneDHz == 885, "a tone outside 60-260 Hz is refused");
        r = post("/api/config", tok, "{\"sat\":{\"custom\":[{\"catnr\":0,\"name\":\"\",\"downKHz\":436500,\"upKHz\":145900}]}}"); check(satCustom[0].toneDHz == 885, "an older settings file without the tone leaves it as it is");
        r = post("/api/config", tok, "{\"sat\":{\"custom\":[{\"catnr\":0,\"name\":\"\",\"downKHz\":0,\"upKHz\":0,\"toneHz\":0}]}}"); check(satCustom[0].toneDHz == 0 && satCustom[0].downKHz == 0, "(custom satellite cleared again)"); webSaves = w0; }
      check(has(http("POST /api/config HTTP/1.1\r\nContent-Length: 20000\r\nX-Token: " + tok + "\r\n\r\n"), "HTTP/1.1 413"), "oversized requests are refused");
      { r = get("/api/backup?t=" + tok, ""); const std::string bk = bodyOf(r); check(has(r, "HTTP/1.1 200") && has(r, "attachment; filename=\"hamdeck-backup.json\"") && has(bk, "\"schema\": 2") && !has(bk, "pass") && !has(bk, "psk"), "the backup (schema 2) downloads as a file and holds no passwords and no MESH channel key");
        snprintf(quickText[1], sizeof(quickText[1]), "changed later"); dmrTg[0] = 5; r = post("/api/config", tok, bk); check(has(r, "\"ok\":true") && !strcmp(quickText[1], "QRV on 145.500") && dmrTg[0] == 28601, "posting the backup file back restores the settings"); }
      // ---- v5.2: sound settings and the logbook on the web panel
      { r = bodyOf(get("/api/config", tok)); check(has(r, "\"sound\":{\"volume\":4,\"aprs\":1,\"mesh\":2,\"satellite\":true,\"emergency\":1,\"click\":false,\"quiet\":0}") && has(r, "\"log\":{\"count\":9,\"max\":500") && has(r, "\"call\":\"DL8XYZ\""), "the settings carry the sound section and a summary of the logbook");
        r = post("/api/config", tok, "{\"sound\":{\"volume\":2,\"aprs\":3,\"satellite\":false,\"emergency\":2,\"quiet\":1}}"); check(has(r, "\"ok\":true") && sndVol == 2 && sndAprs == 3 && sndMesh == 2 && !sndSat && emgAlarmOn && emgInQuiet && sndQuiet == 1 && !sndClick && sim::nvs["airradar/svol"] == "2" && sim::nvs["airradar/emg"] == "2", "sound settings are applied and stored; fields left out stay as they are");
        r = post("/api/config", tok, "{\"sound\":{\"volume\":9,\"aprs\":0}}"); check(has(r, "HTTP/1.1 400") && has(r, "sound volume") && sndVol == 2 && sndAprs == 3, "an invalid volume refuses the request");
        r = bodyOf(get("/api/backup?t=" + tok, "")); check(has(r, "\"sound\"") && !has(r, "\"log\""), "the backup holds the sound settings but not the logbook");
        sndVol = 4; sndAprs = 1; sndSat = true; emgInQuiet = false; sndQuiet = 0; sndSave();
        const int n0 = qsoCount; r = post("/api/log", tok, "{\"call\":\"ja1abc\",\"freq\":14.074,\"mode\":7,\"sent\":\"-12\",\"rcvd\":\"-08\",\"note\":\"web test\"}");
        check(has(r, "\"ok\":true") && qsoCount == n0 + 1 && !strcmp(qsoLog[n0].call, "JA1ABC") && qsoLog[n0].freqHz == 14074000 && qsoLog[n0].mode == 7 && !strcmp(qsoLog[n0].rstS, "-12") && !strcmp(qsoLog[n0].note, "web test") && sim::files["/qso.dat"].size() == FS_CRC_HEADER_SIZE + sizeof(Qso) * (size_t)qsoCount && screen == SCR_WEB, "a contact added from the web page is stored");
        check(has(post("/api/log", tok, "{\"call\":\"x\",\"freq\":14.074,\"mode\":7,\"sent\":\"59\",\"rcvd\":\"59\"}"), "callsign") && has(post("/api/log", tok, "{\"call\":\"JA1ABC\",\"mode\":0,\"sent\":\"59\",\"rcvd\":\"59\"}"), "frequency") && has(post("/api/log", tok, "{\"call\":\"JA1ABC\",\"freq\":7.1,\"mode\":44,\"sent\":\"59\",\"rcvd\":\"59\"}"), "mode") && has(post("/api/log", "", "{}"), "401") && qsoCount == n0 + 1, "bad callsign, missing frequency, unknown mode and a missing sign-in are refused");
        r = get("/api/log.adi?t=" + tok, ""); { const std::string a = bodyOf(r); int eor = 0; for (size_t k = a.find("<EOR>"); k != std::string::npos; k = a.find("<EOR>", k + 1)) eor++;
          check(has(r, "HTTP/1.1 200") && has(r, "attachment; filename=\"hamdeck-log.adi\"") && has(r, ("Content-Length: " + std::to_string(a.size()) + "\r\n").c_str()) && has(a, "<EOH>") && eor == qsoCount, "the ADIF download has a header and every contact");
          check(has(a, "<CALL:6>JA1ABC <QSO_DATE:8>") && has(a, "<BAND:3>20m <FREQ:7>14.0740 <MODE:3>FT8 <RST_SENT:3>-12 <RST_RCVD:3>-08 <COMMENT:8>web test <STATION_CALLSIGN:6>TA6SST <MY_GRIDSQUARE:6>"), "with band, mode, reports, comment and the own callsign without SSID"); }
        check(has(get("/api/log.adi", ""), "401"), "the logbook needs the sign-in too");
        check(has(post("/api/log/clear", tok, "yes"), "not confirmed") && qsoCount == n0 + 1, "clearing needs the confirmation word"); r = post("/api/log/clear", tok, "CLEAR"); check(has(r, "\"ok\":true") && qsoCount == 0 && sim::files["/qso.dat"].size() == FS_CRC_HEADER_SIZE, "CLEAR LOGBOOK empties it"); shot("15i_web_log"); }
      check(has(get("/nope", tok), "HTTP/1.1 404"), "unknown paths: 404");
      // lock after five wrong PINs
      { std::string wrong = "111111"; if (wrong == webPin) wrong = "222222"; for (int k = 0; k < 5; k++) r = post("/api/login", "", wrong); check(webLocked && has(r, "Too many wrong PINs") && has(get("/api/config", tok), "401") && has(post("/api/login", "", webPin), "HTTP/1.1 423"), "five wrong PINs lock the panel, end the session and even the right PIN is refused"); shot("15h_web_locked"); }
      { const std::string oldPin = webPin; tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_WIFI && !webOn && !sim::webListening, "BACK stops the panel"); sim::webOut.clear(); sim::webIn = "GET / HTTP/1.1\r\n\r\n"; sim::webPending = true; run(300); check(sim::webOut.empty(), "nothing answers while the page is closed"); sim::webPending = false; sim::webIn.clear();
        tap(WP_WEB_X + 40, WL_BTN_Y + 20); check(webOn && !webLocked && oldPin != webPin && webToken[0] == 0, "opening it again gives a new PIN and a fresh session"); check(has(get("/api/config", tok), "401"), "the old session token no longer works"); }
      pressBoot(); run(300); check(screen == SCR_HOME && !webOn && !sim::webListening, "leaving with BOOT also stops the panel");
      { sim::us += 200ull * 1000000ull; sleepIdx = 1; tapHome(6); tapCommon(CSET_WIFI); tap(WP_WEB_X + 40, WL_BTN_Y + 20); for (int k = 0; k < 9; k++) { sim::us += 10ull * 1000000ull; run(300); } check(screen == SCR_WEB && webOn, "the screen does not go to sleep while the web panel is open"); sleepIdx = 0; tap(SET_BACK_X + 60, SET_BACK_Y + 30); tap(WP_BACK_X + 40, WL_BTN_Y + 20); check(screen == SCR_COMMON, "back in common settings"); }
      // put everything back
      snprintf(homeName, sizeof(homeName), "%s", name0); applyLocation(lat0, lon0); strcpy(cfgCall, call0); dmrTurkey = tr0; memcpy(dmrTg, tg0, sizeof(tg0)); strcpy(beaconComment, cm0); strcpy(beaconStatus, st0); saveSettings(); memcpy(quickTo, to0, sizeof(to0)); memcpy(quickText, tx0, sizeof(tx0)); quickSave(); rptUserCount = 0; rptUserSave(); strcpy(meshUser, mu0); { Preferences pf; pf.begin("airradar", false); pf.putString("muser", meshUser); pf.end(); } wifiNetLocSync(); run(3000); } }
  tapCommon(CSET_LOCATION); check(screen == SCR_LOCATION, "LOCATION row"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_COMMON, "location BACK -> settings");
  { // ---- 5.26: konum yüksekliği (48_konum.ino) ----
    run(3000);
    check(sim::altReq >= 1 && homeAltSrc == ALT_TERRAIN && fabsf(homeAltM - 137.0f) < 0.6f, "altitude: looked up from the terrain model"); const int q0 = sim::altReq;
    { char want[48]; snprintf(want, sizeof want, "latitude=%.5f&longitude=%.5f", homeLat, homeLon); check(sim::altUrl.find(want) != std::string::npos, "altitude: the request is for the home location, one point"); }
    check(fabs(siteAltM() - 137.0) < 0.6 && sim::nvs["airradar/halts"] == "1", "altitude: used as station altitude and saved");
    sim::us += 3600ull * 1000000ull; run(3000); check(sim::altReq == q0, "altitude: not asked again while the location is the same");
    tapCommon(CSET_LOCATION); shot("05b_location_altitude");
    // elle giriş
    tap(SET_X + 100, SET_Y0 + LOC_ALT * SET_DY + 20); check(screen == SCR_KEYBOARD && kbPurpose == KB_LOC_ALT, "ALTITUDE row opens the keyboard");
    typeText("99999"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "altitude: out of range refused");
    tapKeyCode(KEY_CANCEL); tap(SET_X + 100, SET_Y0 + LOC_ALT * SET_DY + 20); typeText("865"); tapKeyCode(KEY_OK);
    check(screen == SCR_LOCATION && homeAltSrc == ALT_MANUAL && homeAltM == 865.0f && siteAltM() == 865.0 && sim::nvs["airradar/halts"] == "3", "altitude: manual value kept and saved");
    shot("05c_location_altitude_manual");
    run(3000); check(sim::altReq == q0 && homeAltSrc == ALT_MANUAL, "altitude: manual is not overwritten");
    // GPS yakındayken elle girileni ezmez
    {
      // elle -> otomatik: aynı satıra dokun
      tap(SET_X + 100, SET_Y0 + LOC_ALT * SET_DY + 20); check(screen == SCR_LOCATION && homeAltSrc != ALT_MANUAL, "altitude: tap on MANUAL returns to automatic");
      run(3000); check(sim::altReq == q0 + 1 && homeAltSrc == ALT_TERRAIN, "altitude: automatic looks it up again");
      // konum değişince yeniden
      const double hla = homeLat, hlo = homeLon; sim::altElev = 1520.0;
      applyLocation(homeLat + 0.5, homeLon + 0.5); run(3000);
      check(sim::altReq == q0 + 2 && homeAltSrc == ALT_TERRAIN && fabsf(homeAltM - 1520.0f) < 0.6f, "altitude: new location, new lookup");
      applyLocation(homeLat + 0.0005, homeLon); run(3000); check(sim::altReq == q0 + 2, "altitude: a move of 55 m keeps the altitude");
      { const uint32_t d0 = altDistCount; run(3000); altService(millis() - 7); altService(millis() - 7); check(altDistCount <= d0 + 2 && sim::altReq == q0 + 2 && homeAltSrc == ALT_TERRAIN, "v5.60.2: location unchanged: the altitude service does not work out the distance on every loop turn; altService(now - 7) triggers nothing"); }
      // hata: 10 dakikada bir yeniden dener
      sim::altCode = 500; applyLocation(hla, hlo); altService(millis()); check(homeAltSrc == ALT_NONE && isnan(homeAltM), "v5.60.2: a move of more than ALT_MOVE_KM is seen on the next turn"); run(3000);
      check(sim::altReq == q0 + 3 && homeAltSrc == ALT_NONE && siteAltM() == gpsAltitudeM(), "altitude: lookup failed, unknown (falls back to live GPS or 0)");
      run(60000); check(sim::altReq == q0 + 3, "altitude: no retry storm after a failure");
      sim::altCode = 200; sim::altElev = 137.0; sim::us += 600ull * 1000000ull; run(3000);
      check(sim::altReq == q0 + 4 && homeAltSrc == ALT_TERRAIN, "altitude: retried after 10 minutes");
    }
    tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_COMMON, "location BACK after altitude tests");
  }
  tapCommon(CSET_CALLSIGN); check(screen == SCR_ACCOUNTS, "v5.56: the CALLSIGN tile is now ACCOUNTS"); tap(SET_X + 40, SET_Y0 + 20); check(screen == SCR_KEYBOARD && kbPurpose == KB_CALLSIGN, "CALLSIGN row opens the keyboard"); typeText("ta6sst"); tapKeyCode(KEY_OK); check(screen == SCR_ACCOUNTS && !strcmp(cfgCall, "TA6SST"), "callsign stored, back on ACCOUNTS"); tap(SET_BACK_X + 40, SET_BACK_Y + 20); check(screen == SCR_COMMON, "ACCOUNTS BACK -> SETTINGS");
  { int u0 = unitPreset(); tapCommon(CSET_UNITS); check(unitPreset() == (u0 + 1) % UNIT_PRESETS, "UNITS row"); tapCommon(CSET_UNITS); tapCommon(CSET_UNITS); check(unitPreset() == u0, "units cycle round"); }
  // ---- v5.1: HOME tiles, SOUND page
  { auto logs = [](const char* w) { int n = 0; for (auto& l : sim::serialLog) if (l.find(w) != std::string::npos) n++; return n; };
    tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HOME, "settings BACK -> HOME");
    // ---- v5.6: POTA spots (the list is a real answer of api.pota.app, 88 spots)
    { // ---- v5.7: GPS on IO19
      { Serial1.in = &sim::gpsIn; auto nmea = [](const char* body) { uint8_t x = 0; for (const char* c = body; *c; c++) x ^= (uint8_t)*c; char ln[120]; snprintf(ln, sizeof(ln), "$%s*%02X\r\n", body, x); sim::gpsIn += ln; };
        const double lat0 = homeLat, lon0 = homeLon; char name0[17]; strcpy(name0, homeName); const long tb0 = sim::timeBase; const uint64_t us0 = sim::us;
        check(!gpsOn && !Serial1.open, "GPS receiver is off by default: IO19 is left alone"); tap(homeTileX(HT_RADIO) + 70, homeTileY(HT_RADIO) + 50); check(screen == SCR_RADIO, "v5.66: the old GPS tile is RADIO"); showScreen(SCR_HOME); tap(homeTileX(HT_CLOCK) + 70, homeTileY(HT_CLOCK) + 50); tap(STN_GPS_X + 40, 430); check(screen == SCR_GPS, "v5.49: HOME > STATION > GPS"); shot("91_gps_off");
        tap(240, setY(GSET_USE)); check(gpsAuto && !strcmp(gpsNote, "AUTO, NO FIX") && sim::nvs["airradar/gpsauto"] == "1", "v5.16: MY LOCATION FROM GPS -> AUTO, waits for a fix"); shot("91a_gps_auto_wait"); tap(240, setY(GSET_USE)); check(!gpsAuto && sim::nvs["airradar/gpsauto"] == "0", "and back to OFF");
        tap(240, setY(GSET_RX)); check(gpsOn && Serial1.open && Serial1.baud == 9600 && Serial1.rxPin == 19 && sim::nvs["airradar/gps"] == "1", "RECEIVER on: serial input on IO19 at 9600 baud, stored"); run(1500); shot("91b_gps_nodata");
        nmea("GPGGA,190211.00,,,,,0,03,99.9,,M,,M,,"); nmea("GPRMC,190211.00,V,,,,,,,041226,,,N"); run(1500); check(gpsSentences == 2 && !gpsHasFix() && gpsSats == 3 && !strcmp(gpsUtc, "2026-12-04 19:02:11"), "searching: satellites in view and the time are read, no position yet"); shot("91c_gps_search");
        nmea("GNRMC,190215.00,A,4039.0000,N,03551.0000,E,10.0,123.4,041226,,,A"); nmea("GNGGA,190215.00,4039.0000,N,03551.0000,E,1,09,0.9,412.3,M,30.0,M,,"); sim::gpsIn += "$GPRMC,190215.00,A,0000.0000,N,00000.0000,E,0,0,041226,,,A*00\r\n"; sim::gpsIn += "garbage without a dollar\r\n"; run(1500);
        { const long want = (long)(gpsDaysFromCivil(2026, 12, 4) * 86400 + 19 * 3600 + 2 * 60 + 15); check(gpsClockSet && sim::clockSets >= 1 && labs(sim_time(nullptr) - want) <= 2, "v5.16: the clock is set from the first valid RMC (it was 2+ s off)"); }
        check(gpsHasFix() && fabs(gpsLat - 40.65) < 1e-6 && fabs(gpsLon - 35.85) < 1e-6 && gpsSats == 9 && fabs(gpsAltM - 412.3f) < 0.01f && fabs(gpsKmh - 18.52f) < 0.01f && fabs(gpsCourse - 123.4f) < 0.01f, "fix: position, satellites, altitude, speed (knots to km/h) and course; any talker prefix (GN, GP)"); check(gpsBad == 2 && gpsSentences == 4, "a wrong checksum and a line without $ are dropped"); shot("91d_gps_fix");
        nmea("GPRMC,190216.00,A,3345.5000,S,07030.2500,W,0.0,,041226,,,A"); run(1200); check(fabs(gpsLat + 33.758333) < 1e-5 && fabs(gpsLon + 70.504167) < 1e-5, "south and west are negative"); nmea("GNRMC,190217.00,A,4039.0000,N,03551.0000,E,0.0,,041226,,,A"); run(1200);
        { const int cs = sim::clockSets; nmea("GNRMC,190218.00,A,4039.0000,N,03551.0000,E,0.0,,041226,,,A"); run(1200); check(sim::clockSets == cs, "a clock within 2 s is left alone"); }
        tap(240, setY(GSET_USE)); check(gpsAuto && fabs(homeLat - 40.65) < 1e-6 && fabs(homeLon - 35.85) < 1e-6 && !strcmp(homeName, "GPS") && !strcmp(gpsNote, "AUTO, SET") && screen == SCR_GPS && sim::nvs["airradar/gpsauto"] == "1", "AUTO with a fix copies it into the device location at once"); shot("91f_gps_auto");
        { char g[8]; maidenhead(40.65, 35.85, g); char err[64]; const int qi = qsoAdd("TA1ABC", 145.5, 0, "59", "59", "", err, sizeof err); check(qi >= 0 && qsoLog[qi].mySrc == 2 && !strcmp(qsoLog[qi].myGrid, g) && qsoLog[qi].myLat == 4065000 && qsoLog[qi].myLon == 3585000, "v5.16: a new QSO keeps my GPS position and locator");
          char ad[700]; qsoAdif(qi, ad, sizeof ad); check(strstr(ad, "<MY_LAT:11>N040 39.000") && strstr(ad, "<MY_LON:11>E035 51.000") && strstr(ad, "<MY_GRIDSQUARE:6>") , "ADIF: MY_GRIDSQUARE, MY_LAT, MY_LON in ADIF location format");
          qsoSel = qi; showScreen(SCR_LOG_QSO); shot("91g_qso_mypos"); qsoCount = qi; qsoDirty = true; showScreen(SCR_GPS); }
        for (int k = 0; k < 3; k++) { nmea("GNRMC,190219.00,A,4039.0600,N,03551.0000,E,0.0,,041226,,,A"); run(400); } check(fabs(homeLat - 40.65) < 1e-6, "a 100 m move does not change my location");
        sim::us += 31000000ull; for (int k = 0; k < 3; k++) { nmea("GNRMC,190251.00,A,4039.6000,N,03551.0000,E,0.0,,041226,,,A"); run(400); } check(fabs(homeLat - 40.66) < 1e-6 && !strcmp(homeName, "GPS") && sim::nvs["airradar/gpsauto"] == "1", "a 1.1 km move: my location follows the GPS (30 s apart at most)");
        { nmea("GPGSV,3,1,10,14,69,047,40,15,36,307,38,20,67,284,33,05,10,120,"); nmea("GPGSV,3,2,10,13,45,200,25,24,05,330,,30,20,090,41,02,80,010,44"); nmea("GPGSV,3,3,10,07,15,250,,33,30,190,30,1");
          nmea("GLGSV,1,1,02,65,40,100,30,66,12,280,"); nmea("GPGSA,A,3,14,15,20,30,02,,,,,,,,1.8,0.9,1.5"); run(1200);
          int g14 = -1, gl = 0; for (int i = 0; i < gpsSkyN; i++) { if (gpsSky[i].prn == 14 && gpsSky[i].sys == 0) g14 = i; if (gpsSky[i].sys == 1) gl++; }
          check(gpsSkyN == 12 && gl == 2 && g14 >= 0 && gpsSky[g14].el == 69 && gpsSky[g14].az == 47 && gpsSky[g14].snr == 40, "GSV: GPS (3 messages, 10 sats) and GLONASS kept side by side; NMEA 4.1 signal id not read as a satellite");
          check(gpsUsedN == 5 && gpsSatUsed(0, 30) && !gpsSatUsed(0, 13) && gpsFixType == 3, "GSA: satellites used for the fix, 3D");
          tap(GSKY_BTN_X + 60, SET_BACK_Y + 30); check(screen == SCR_GPS_SKY, "SKY opens the sky view"); shot("92_gps_sky");
          nmea("GPGSV,1,1,01,14,70,048,41"); run(1500); { int gp = 0; for (int i = 0; i < gpsSkyN; i++) if (gpsSky[i].sys == 0) gp++; check(gp == 1 && gpsSkyN == 3, "a new GPS cycle replaces only the GPS satellites"); }
          tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_GPS, "sky BACK -> GPS"); }
        tap(240, setY(GSET_USE)); check(!gpsAuto && sim::nvs["airradar/gpsauto"] == "0", "MY LOCATION FROM GPS back to OFF"); nmea("GNRMC,190260.00,A,4039.0000,N,03551.0000,E,0.0,,041226,,,A"); run(1200); tap(240, setY(GSET_USE)); tap(240, setY(GSET_USE)); check(!gpsAuto && fabs(homeLat - 40.65) < 1e-6 && !strcmp(gpsNote, ""), "(AUTO and OFF again: location set from the fix)");
        sim::us += 6000000ull; run(1200); check(!gpsHasFix(), "the fix expires 5 seconds after the last valid sentence"); { char err[64]; const int qi = qsoAdd("TA1ABC", 145.5, 0, "59", "59", "", err, sizeof err); check(qi >= 0 && qsoLog[qi].mySrc == 1 && qsoLog[qi].myLat == (int32_t)lround(homeLat * 1e5), "without a fix a QSO keeps the location setting"); qsoCount = qi; qsoDirty = true; }
        // v5.7.1: automatic speed, sentences on the serial console
        { auto logs = [](const char* w) { int n = 0; for (auto& l : sim::serialLog) if (l.find(w) != std::string::npos) n++; return n; };
          check(gpsLocked && gpsBaudIdx == 0 && logs("NMEA ") == 0 && logs("GPS: okunamayan veri") == 0 && logs("baud, 2.5 s") == 0 && logs("GPS: alici acildi") >= 1 && logs("Saat GPS") >= 1, "v5.16.1: no NMEA, raw-byte or speed-search lines on the serial console; only events");
          Serial1.goodBaud = 38400; for (int k = 0; k < 6 && !(gpsLocked && gpsBaudIdx == 1); k++) { for (int j = 0; j < 3; j++) nmea("GNRMC,190220.00,A,4039.0000,N,03551.0000,E,0.0,,041226,,,A"); run(1500); if (k == 3) check(!gpsLocked || gpsBaudIdx == 1, "(unreadable data unlocks the speed after 6 seconds)"); }
          check(gpsLocked && gpsBaudIdx == 1 && Serial1.baud == 38400 && sim::nvs["airradar/gpsbd"] == "1", "a module that talks at 38400 baud is found by itself and the speed is remembered"); shot("91e_gps_38400");
          Serial1.goodBaud = 115200; for (int k = 0; k < 12 && !(gpsLocked && gpsBaudIdx == 2); k++) { for (int j = 0; j < 3; j++) nmea("GNRMC,190230.00,A,4039.0000,N,03551.0000,E,0.0,,041226,,,A"); run(1500); } check(gpsLocked && Serial1.baud == 115200, "115200 baud too");
          { const bool l0 = gpsLocked; gpsLocked = true; { const uint32_t n = millis(); gpsLastByteMs = n; gpsGoodMs = n + 3; gpsService(n); } check(gpsLocked, "v5.15.2: a sentence read after the loop time stamp does not unlock the speed"); gpsLocked = l0; }
          sim::gpsIn.clear(); { const long b0 = Serial1.baud; sim::us += 20000000ull; run(3000); check(Serial1.baud == b0, "no data at all: the speed is not changed"); }
          Serial1.goodBaud = 0; gpsBaudIdx = 0; gpsOpen(); nmea("GNRMC,190240.00,A,4039.0000,N,03551.0000,E,0.0,,041226,,,A"); run(1200); check(gpsLocked && gpsBaudIdx == 0, "(back at 9600 for the rest of the tests)"); }
      // GPS ayarlı konumdayken: ölçtüğü yüksekliğin ortalaması arazi modelinin yerine geçer
      { run(3000); const int r0 = sim::altReq; check(homeAltSrc == ALT_TERRAIN, "(altitude known from the terrain model before the GPS test)"); altGpsN = 0;
        auto nm2 = [](const char* body) { uint8_t x = 0; for (const char* c = body; *c; c++) x ^= (uint8_t)*c; char ln[140]; snprintf(ln, sizeof(ln), "$%s*%02X\r\n", body, x); sim::gpsIn += ln; };
        auto fix = [&](double la, double lo, double alt) { char b[130]; const double ala = fabs(la), alo = fabs(lo);
          snprintf(b, sizeof b, "GNGGA,190300.00,%02d%07.4f,%c,%03d%07.4f,%c,1,09,0.9,%.1f,M,30.0,M,,", (int)ala, (ala - (int)ala) * 60.0, la >= 0 ? 'N' : 'S', (int)alo, (alo - (int)alo) * 60.0, lo >= 0 ? 'E' : 'W', alt); nm2(b);
          snprintf(b, sizeof b, "GNRMC,190300.00,A,%02d%07.4f,%c,%03d%07.4f,%c,0.0,0.0,041226,,,A", (int)ala, (ala - (int)ala) * 60.0, la >= 0 ? 'N' : 'S', (int)alo, (alo - (int)alo) * 60.0, lo >= 0 ? 'E' : 'W'); nm2(b); };
        for (int i = 0; i < 10; i++) { fix(homeLat, homeLon, 900.0 + (i % 2 ? 8 : -8)); run(1100); }
        check(homeAltSrc == ALT_TERRAIN, "altitude: ten GPS samples are not enough to replace the terrain value");
        for (int i = 0; i < 40; i++) { fix(homeLat, homeLon, 900.0 + (i % 2 ? 8 : -8)); run(1100); }
        check(homeAltSrc == ALT_GPS && fabsf(homeAltM - 900.0f) <= 2.0f && sim::nvs["airradar/halts"] == "2" && sim::altReq == r0, "altitude: averaged GPS altitude takes over at the home location");
        { const int sc = screen; showScreen(SCR_LOCATION); shot("05d_location_altitude_gps"); showScreen(sc); }
        // GPS başka yerdeyken ev yüksekliğine karışmaz
        const float h0 = homeAltM; for (int i = 0; i < 40; i++) { fix(homeLat + 0.05, homeLon, 2500.0); run(1100); }
        check(homeAltM == h0, "altitude: a GPS away from the home location does not change it");
        sim::gpsIn.clear(); sim::us += 30000000ull; run(2000);
        check(!gpsHasFix() && homeAltSrc == ALT_GPS && siteAltM() == (double)h0, "altitude: kept after the GPS fix is lost");
        homeAltSrc = ALT_NONE; homeAltM = NAN; altTriedMs = 0; altGpsN = 0; run(3000); check(homeAltSrc == ALT_TERRAIN, "altitude: back to the terrain model for the rest of the tests"); }
        tap(240, setY(GSET_RX)); check(!gpsOn && !Serial1.open && sim::nvs["airradar/gps"] == "0", "RECEIVER off closes the input");
        tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM_CLOCK, "v5.49: GPS BACK -> STATION"); tap(240, 440); check(screen == SCR_HOME, "STATION BACK -> HOME"); snprintf(homeName, sizeof(homeName), "%s", name0); applyLocation(lat0, lon0); saveSettings(); sim::gpsIn.clear(); sim::timeBase = tb0; (void)us0; gpsClockSet = false; }
      tapHome(5); tapHam(9); check(screen == SCR_DXC, "v5.49: HAM RADIO > DX & LOG > DX CLUSTER"); tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_DX_MENU, "v5.49: DX CLUSTER BACK -> DX & LOG"); shot("20r_dx_menu"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM, "v5.49: DX & LOG BACK -> HAM RADIO"); shot("20_ham"); tapHam(8); check(screen == SCR_HAM_EMG, "v5.9: HAM RADIO > EMERGENCY"); shot("20q_emergency"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM, "emergency BACK -> HAM RADIO"); tapHam(7); check(screen == SCR_SPOTS && appMode == MODE_HOME, "HAM RADIO > POTA"); run(4000);
      check(sim::potaReq == 1 && potaCount == 69 && potaHttp == 0, "the list is downloaded when the page opens: 88 spots, 19 QRT dropped (v5.20)"); { bool sorted = true; for (int i = 1; i < potaCount; i++) if (potaSpots[i - 1].unix < potaSpots[i].unix) sorted = false; check(sorted, "newest first"); }
      { int q = 0, f = -1, c = -1; for (int i = 0; i < potaCount; i++) { if (potaSpots[i].qrt) q++; if (!strcmp(potaSpots[i].act, "F4FSZ")) f = i; if (!strcmp(potaSpots[i].act, "BH9FPK")) c = i; }
        check(q == 0 && potaViewCount == 69, "spots whose comment says QRT are not shown"); check(spotIsQrt("qrt 2-fer: US-7937 US-4579") && spotIsQrt("QRT. Thanks all!") && !spotIsQrt("QRT in 15 min") && !spotIsQrt("QRT 1800z") && !spotIsQrt("qrt 15 min") && !spotIsQrt("NOT QRT yet") && !spotIsQrt("QRTX"), "v5.20.1: QRT as a word; a time or minutes after it means not yet"); check(f >= 0 && potaSpots[f].freqHz == 7023000 && !strcmp(potaSpots[f].mode, "CW") && !strcmp(potaSpots[f].ref, "FR-16791") && !strncmp(potaSpots[f].name, "voge et bassigny", 16) && !strcmp(potaSpots[f].loc, "FR-GES") && potaSpots[f].distKm > 1500 && potaSpots[f].distKm < 2700 && potaSpots[f].unix > 1796000000u, "a spot: frequency, mode, park, region, distance from home, time");
        check(c >= 0 && !strcmp(potaSpots[c].name, "Regional Park"), "letters the screen cannot show are dropped from the park name"); }
      shot("90_pota_list"); run(30000); check(sim::potaReq == 1, "no new download within 3 minutes"); sim::us += 181ull * 1000000ull; run(4000); check(sim::potaReq == 2 && potaCount == 69, "refreshed after 3 minutes while the page is open");
      shot("90_pota_list"); tap(LOG_NEW_X + 30, LOG_BTN_Y + 30); check(potaFilter == PF_NEAR && potaViewCount >= 2 && potaViewCount < 10, "FILTER: NEAR keeps the spots within 3000 km"); { bool ok = true; for (int k = 0; k < potaViewCount; k++) if (potaSpots[potaView[k]].distKm > 3000) ok = false; check(ok, "all of them are near"); } shot("90b_pota_near");
      tap(LOG_NEW_X + 30, LOG_BTN_Y + 30); { bool ok = potaFilter == PF_CW && potaViewCount > 10; for (int k = 0; k < potaViewCount; k++) if (strcmp(potaSpots[potaView[k]].mode, "CW")) ok = false; check(ok, "CW only"); } tap(LOG_NEW_X + 30, LOG_BTN_Y + 30); check(potaFilter == PF_PHONE && potaViewCount > 10, "SSB (phone)"); tap(LOG_NEW_X + 30, LOG_BTN_Y + 30); { bool ok = potaFilter == PF_DIGI; for (int k = 0; k < potaViewCount; k++) if (strncmp(potaSpots[potaView[k]].mode, "FT", 2)) ok = false; check(ok, "DIGITAL"); } tap(LOG_NEW_X + 30, LOG_BTN_Y + 30); check(potaFilter == PF_ALL, "and ALL again");
      tap(LOG_NEXT_X + 30, LOG_BTN_Y + 30); check(potaPage == 1, "next page"); tap(LOG_PREV_X + 30, LOG_BTN_Y + 30); check(potaPage == 0, "previous page");
      sim::potaCode = 503; sim::us += 181ull * 1000000ull; run(4000); check(sim::potaReq == 3 && potaHttp == 503 && potaCount == 69, "a failed download keeps the last list"); shot("90e_pota_failed"); run(10000); check(sim::potaReq == 3, "no retry in the first 20 seconds"); sim::potaCode = -1; sim::us += 21ull * 1000000ull; run(6000); check(sim::potaReq == 5 && potaHttp == -1, "a connection error (-1) is tried twice in a row, 20 seconds after the failure"); sim::potaCode = 200; sim::us += 21ull * 1000000ull; run(4000); check(sim::potaReq == 6 && potaHttp == 0 && potaCount == 69, "and the next try 20 seconds later succeeds");
      tap(240, SPOT_Y0 + 10); check(screen == SCR_SPOT && potaSel == potaView[0], "a row opens the spot"); shot("90c_pota_spot"); { char act[12], ref[10]; strcpy(act, potaSpots[potaSel].act); strcpy(ref, potaSpots[potaSel].ref); const uint32_t hz = potaSpots[potaSel].freqHz; const int n0 = qsoCount;
        sim::us += 181ull * 1000000ull; run(4000); check(sim::potaReq == 7 && screen == SCR_SPOT && !strcmp(potaSpots[potaSel].act, act), "a refresh keeps the open spot");
        tap(DET_BACK_X + 60, DET_BTN_Y + 30); check(screen == SCR_LOG_QSO && qsoCount == n0 + 1 && !strcmp(qsoLog[qsoSel].call, act) && qsoLog[qsoSel].freqHz == hz && !strncmp(qsoLog[qsoSel].note, "POTA ", 5) && !strcmp(qsoLog[qsoSel].note + 5, ref), "LOG IT writes the contact into the logbook: call, frequency, mode, park as note"); shot("90d_pota_logged"); qsoCount = n0; qsoSel = -1; qsoSave(); }
      showScreen(SCR_SPOT); tap(DET_TRACK_X + 60, DET_BTN_Y + 30); check(screen == SCR_SPOTS, "spot BACK -> list"); const int r0 = sim::potaReq; tap(LOG_BACK_X + 30, LOG_BTN_Y + 30); check(screen == SCR_DX_MENU, "v5.49: list BACK -> DX & LOG"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); sim::us += 400ull * 1000000ull; run(3000); check(sim::potaReq == r0, "nothing is downloaded when the page is closed"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HOME, "HAM RADIO HOME button"); lastActivityMs = millis(); }
    tap(homeTileX(1) - 4, homeTileY(1) + 50); check(screen == SCR_HOME, "the gap between two tiles does nothing");
    meshUnread = 3; run(1200); shot("01b_home_badge"); meshUnread = 0; run(1200);
    tapHome(6); check(screen == SCR_COMMON, "SETTINGS tile (bottom right)");
    tapCommon(CSET_SOUND); check(screen == SCR_SOUND && sndVol == 4 && sndAprs == 1 && sndMesh == 2 && sndSat && !sndClick && sndQuiet == 0 && emgAlarmOn && !emgInQuiet, "SOUND row opens the page; defaults: volume 4, APRS double, MESH single, satellite on, click off, no quiet hours"); shot("16d_sound");
    tap(240, setY(NSET_VOL)); check(sndVol == 5 && sim::nvs["airradar/svol"] == "5" && sim::esReg[0x32] == DMR_VOL[4], "VOLUME: next step, stored, written to the codec");
    tap(240, setY(NSET_VOL)); tap(240, setY(NSET_VOL)); check(sndVol == 0 && !sndBegin(), "after 6 comes MUTED: nothing plays");
    { const int l0 = logs("Mesaj uyarisi"); meshUnread++; run(1200); check(logs("Mesaj uyarisi") == l0, "muted: a new message makes no sound"); meshUnread = 0; run(1200); }
    tap(240, setY(NSET_VOL)); check(sndVol == 1 && sim::esReg[0x32] == DMR_VOL[0], "and round to 1"); sndVol = 4; sndSave();
    tap(240, setY(NSET_APRS)); check(sndAprs == 2 && sim::nvs["airradar/sapr"] == "2", "APRS MESSAGE: next tone, stored"); tap(240, setY(NSET_APRS)); tap(240, setY(NSET_APRS)); check(sndAprs == 0, "... TRIPLE, then OFF"); tap(240, setY(NSET_APRS)); check(sndAprs == 1, "and DOUBLE again");
    tap(240, setY(NSET_MESH)); check(sndMesh == 3 && sim::nvs["airradar/smsh"] == "3", "MESH MESSAGE has its own tone");
    tap(240, setY(NSET_SAT)); check(!sndSat && sim::nvs["airradar/ssat"] == "0", "SATELLITE ALARM sound off"); tap(240, setY(NSET_SAT)); check(sndSat, "and on");
    tap(240, setY(NSET_EMG)); check(emgAlarmOn && emgInQuiet && sim::nvs["airradar/emg"] == "2", "EMERGENCY ALARM: ON + QUIET HRS"); tap(240, setY(NSET_EMG)); check(!emgAlarmOn && sim::nvs["airradar/emg"] == "0", "then OFF"); tap(240, setY(NSET_EMG)); check(emgAlarmOn && !emgInQuiet && sim::nvs["airradar/emg"] == "1", "then ON");
    tap(240, setY(NSET_CLICK)); check(sndClick && sim::nvs["airradar/sclk"] == "1", "KEY CLICK on"); tap(240, 30); tap(240, setY(NSET_CLICK)); check(!sndClick, "and off");
    tap(240, setY(NSET_QUIET)); check(sndQuiet == 1 && sim::nvs["airradar/sqh"] == "1" && sndQuietAt(22) && sndQuietAt(23) && sndQuietAt(0) && sndQuietAt(6) && !sndQuietAt(7) && !sndQuietAt(12) && !sndQuietAt(21), "QUIET HOURS 22:00 - 07:00 wraps over midnight");
    sndQuiet = 3; check(sndQuietAt(0) && sndQuietAt(7) && !sndQuietAt(8) && !sndQuietAt(23), "00:00 - 08:00"); sndQuiet = 0; check(!sndQuietAt(3) && !sndQuietNow(), "OFF: never quiet");
    // move the clock to 23:xx local time
    { time_t t = sim_time(0); struct tm v; localtime_r(&t, &v); const int ahead = ((23 - v.tm_hour) + 24) % 24; sim::us += (uint64_t)ahead * 3600ull * 1000000ull; lastActivityMs = millis(); t = sim_time(0); localtime_r(&t, &v); check(v.tm_hour == 23, "(clock moved to 23h)"); }
    sndQuiet = 1; sndSave(); drawSound(); shot("16e_sound_quiet"); check(sndQuietNow(), "23h is inside the quiet hours");
    { run(1500); const int l0 = logs("Mesaj uyarisi"); meshUnread++; run(1200); check(logs("Mesaj uyarisi") == l0, "quiet hours: a new message makes no sound"); check(unreadMesh() >= 1, "(the message still counts as unread)");
      sndQuiet = 0; meshUnread++; run(1200); check(logs("MESH, ton 3") >= 1 && logs("Mesaj uyarisi") == l0 + 1, "outside quiet hours it plays the MESH tone"); meshUnread = 0; run(1200); sndQuiet = 1; }
    { const int c0 = stationCount, q0 = logs("sessiz saat"); emgActive = false; aprsHandleLine("TA1QHA-9>410P00,TCPIP*,qAC,T2TEST:`9XNl 0>/emergency test", millis()); check(emgActive && logs("sessiz saat") == q0 + 1, "emergency in quiet hours with plain ON: alarm on screen and LED, but silent");
      emgActive = false; emgInQuiet = true; aprsHandleLine("TA1QHB-9>410P00,TCPIP*,qAC,T2TEST:`9XNl 0>/emergency test", millis()); check(emgActive && logs("sessiz saat") == q0 + 1, "with ON + QUIET HRS it sounds at night too");
      emgActive = false; emgInQuiet = false; emgCall[0] = 0; emgStartMs = 0; stationCount = c0; uiBadgeKey = -1; }
    sndQuiet = 0; sndMesh = 2; sndSave(); showScreen(SCR_SOUND);
    // settings of 5.0 and earlier: "ALL MODES + SOUND" becomes connection + tone, plain "IN ALL MODES" stays silent
    { const uint8_t a0 = bgAprs, m0 = bgMesh; sim::nvs["airradar/bga"] = "2"; sim::nvs["airradar/bgm"] = "1"; sim::nvs.erase("airradar/sapr"); sim::nvs.erase("airradar/smsh"); meshLoadSettings();
      check(bgAprs == 1 && sndAprs == 1 && bgMesh == 1 && sndMesh == 0, "5.0 settings: + SOUND keeps its sound, the silent choice stays silent");
      bgAprs = a0; bgMesh = m0; sndAprs = 1; sndMesh = 2; bgSave(); check(sim::nvs["airradar/smsh"] == "2" && sim::nvs["airradar/bga"] == (a0 ? "1" : "0"), "saving the connection setting also stores the tones"); }
    tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_COMMON, "sound BACK -> settings"); }
  // screen sleep and status LED (v4.7)
  { auto sawLed = [](uint32_t c) { for (uint32_t v : sim::ledLog) if (v == c) return true; return false; };
    auto allBlack = []() { for (int y = 0; y < 480; y += 3) for (int x = 0; x < 480; x += 3) if (lcd.readPixel(x, y) != 0) return false; return true; };
    auto idle = [](int seconds) { for (int k = 0; k < seconds; k += 10) { sim::us += 10ull * 1000000ull; run(300); } };
    tapCommon(CSET_TOUCH); check(screen == SCR_SCREEN_LED && sleepIdx == 0 && ledStatus && ledMsg && ledBright == 0, "SCREEN & LED row; screen sleep off, both LEDs on, low brightness by default"); shot("16b_screen_led");
    tap(240, setY(XSET_TOUCH)); check(screen == SCR_TOUCH_TEST, "TOUCH TEST moved to this page"); tap(240, 436); check(screen == SCR_COMMON, "touch test exit -> settings"); tapCommon(CSET_TOUCH);
    tap(240, setY(XSET_ROT)); check(displayRotation == 1 && screen == SCR_SCREEN_LED, "ROTATION row moved to SCREEN & LED"); displayRotation = 0; applyRotation(); showScreen(SCR_SCREEN_LED);
    sim::ledLog.clear(); run(11000); check(sim::ledPin == 4 && sawLed(0x000600) && sawLed(0) && !sawLed(0x060000), "status LED on GPIO4: short dim green flashes while WiFi is connected, with the screen on too");
    idle(300); check(screen == SCR_SCREEN_LED, "with SCREEN OFF AFTER: NEVER the screen stays on");
    tap(240, setY(XSET_SLEEP)); check(sleepIdx == 1 && sim::nvs["airradar/slp"] == "1", "first tap: 1 MIN, stored"); shot("16c_screen_led_set");
    tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_COMMON, "BACK"); idle(50); check(screen == SCR_COMMON, "50 s: still on"); idle(20); check(screen == SCR_SLEEP && allBlack(), "after a minute without touch the screen goes black");
    idle(120); run(3000); check(screen == SCR_SLEEP && allBlack(), "and stays black (nothing draws while asleep)");
    tap(CBTN_RST_X + CBTN_W / 2, CBTN_Y + CBTN_H / 2); check(screen == SCR_COMMON, "a touch wakes the screen on the same page and is not taken as a tap"); tap(CBTN_RST_X + CBTN_W / 2, CBTN_Y + CBTN_H / 2); check(screen == SCR_RESET, "the next touch works normally"); tap(RST_CANCEL_X + 40, RST_BTN_Y + 20);
    idle(70); check(screen == SCR_SLEEP, "asleep again"); pressBoot(); check(screen == SCR_COMMON, "BOOT wakes without going back");
    tapCommon(CSET_CALLSIGN); tap(SET_X + 40, SET_Y0 + 20); check(screen == SCR_KEYBOARD, "keyboard"); idle(200); check(screen == SCR_KEYBOARD, "the screen does not turn off while typing"); tapKeyCode(KEY_CANCEL); tap(SET_BACK_X + 40, SET_BACK_Y + 20);
    // message LED
    meshUnread = 2; sim::ledLog.clear(); run(4000); check(sawLed(0x000006) && !sawLed(0x000600), "unread MESH message: blue flashes instead of the green heartbeat"); idle(70); check(screen == SCR_SLEEP, "asleep with an unread message"); sim::ledLog.clear(); run(4000); check(sawLed(0x000006) && allBlack(), "the LED keeps flashing with the screen off; the screen stays off");
    ledMsg = false; sim::ledLog.clear(); run(11000); check(!sawLed(0x000006) && sawLed(0x000600), "MESSAGE LED off: only the heartbeat"); ledMsg = true; ledBright = 2; sim::ledLog.clear(); run(3000); check(sawLed(0x000050), "HIGH brightness"); ledBright = 0; meshUnread = 0;
    ledStatus = false; sim::ledLog.clear(); run(11000); check(!sawLed(0x000600), "STATUS LED off: dark"); ledStatus = true;
    // radar pauses while asleep
    pressBoot(); showScreen(SCR_HOME); tapHome(0); check(appMode == MODE_RADAR, "radar"); run(8000); { const int q0 = sim::adsb; idle(70); check(screen == SCR_SLEEP, "radar: asleep"); const int q1 = sim::adsb; idle(120); run(5000); check(sim::adsb == q1, "no ADS-B requests while the screen is off"); tap(240, 240); check(screen == SCR_RADAR, "wakes on the radar"); run(6000); check(sim::adsb > q1, "and data is fetched again"); (void)q0; }
    sleepIdx = 0; screenLedSave(); pressBoot(); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(0); tapHome(6); check(screen == SCR_COMMON && appMode == MODE_HOME, "back in common settings, sleep off again"); }
  shot("16_settings_set");
  pressBoot(1800); check(screen == SCR_TOUCH_TEST, "holding BOOT opens the touch test"); pressBoot(); check(screen == SCR_HOME, "BOOT -> HOME");
  // the callsign entered in the common settings is used by APRS
  tapHome(1); run(4000); check(sim::aprsConnects == 1 && aprsState == APRS_ONLINE, "APRS connects with the common callsign"); run(4000); check(stationCount == 3, "stations received"); shot("17_aprs_online"); tap(LB_RADAR_X + 40, LB_Y + 20); run(500); check(!sim::aprsConn, "leaving to HOME closes the APRS connection");
  // ---- factory reset
  tapHome(6); tap(CBTN_RST_X + CBTN_W / 2, CBTN_Y + CBTN_H / 2); check(screen == SCR_RESET, "FACTORY RESET row opens the confirmation page"); shot("18_reset"); tap(RST_CANCEL_X + 60, RST_BTN_Y + 30); check(screen == SCR_COMMON && nvsCount() > 5 && !sim::restarted, "CANCEL keeps everything");
  sim::files["/t/9/1/1.png"] = "x"; tap(CBTN_RST_X + CBTN_W / 2, CBTN_Y + CBTN_H / 2); tap(RST_ERASE_X + 60, RST_BTN_Y + 30);
  check(nvsCount() == 0, "ERASE ALL: every stored setting is gone"); check(sim::fsFormatted && sim::files.empty(), "map tile storage formatted"); check(sim::wifiErase == 1, "WiFi credentials erased from the radio as well"); check(sim::restarted, "device restarts");

  // ---- v5.11: emergency squawk alarm, DTMF, airport weather (METAR / TAF)
  {
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    sleepIdx = 0; sndVol = 3; sndQuiet = 0; pressBoot(); showScreen(SCR_HOME); tapHome(0); check(appMode == MODE_RADAR, "radar for the squawk test"); run(8000);
    check(!acEmgActive && planeCount > 0, "ordinary squawks: no alarm");
    { const size_t n0 = sim::serialLog.size(); audioTail = audioHead; const uint32_t a0 = audioHead; sim::acSquawk = "7700"; run(9000);
      check(acEmgActive && !strcmp(acEmgText, "7700 THY3KC") && said(n0, "RADAR ACIL DURUM: THY3KC (squawk 7700") == 1 && audioHead != a0, "7700 in range: alarm, sound and a serial line"); shot("50_radar_7700");
      run(9000); check(said(n0, "RADAR ACIL DURUM") == 1, "the same aircraft rings once");
      sim::us += 11ull * 60 * 1000000ull; run(6000); check(!acEmgActive && said(n0, "RADAR ACIL DURUM") == 1, "after 10 minutes it goes quiet and does not ring again within 30 minutes"); }
    { emgAlarmOn = false; sim::acSquawk = "7600"; const size_t n0 = sim::serialLog.size(); sim::us += 31ull * 60 * 1000000ull; run(9000); check(!acEmgActive && said(n0, "RADAR ACIL DURUM") == 0, "EMERGENCY ALARM off: no alarm"); emgAlarmOn = true; run(20000); check(acEmgActive && !strncmp(acEmgText, "7600", 4), "on again: 7600 rings"); sim::acSquawk.clear(); }
    { int idx = -1; for (int i = 0; i < planeCount; i++) if (!strcmp(planes[i].hex, acEmgHex)) idx = i; run(9000); for (int i = 0; i < planeCount; i++) if (!strcmp(planes[i].hex, acEmgHex)) idx = i; if (idx >= 0) openDetail(idx, true); run(500); check(!acEmgActive, "opening the aircraft's page silences the alarm"); }

    // DTMF decoder on synthetic audio
    { auto tones = [](const char* keys, int amp, int noise, int onMs, int offMs) { static int16_t buf[320]; int n = 0; double t = 0; dtmfTail = dtmfHead; for (const char* k = keys; *k; k++) { int r = -1, c = -1; for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) if (DTMF_KEYS[i][j] == *k) { r = i; c = j; }
          for (int i = 0; i < (onMs + offMs) * 16; i++) { const bool on = i < onMs * 16 && r >= 0; t += 1.0 / 16000; buf[n++] = (int16_t)((on ? (sin(2 * M_PI * DTMF_HZ[r] * t) + 0.8 * sin(2 * M_PI * DTMF_HZ[4 + c] * t)) * amp : 0) + (noise ? (rand() % (2 * noise + 1)) - noise : 0)); if (n == 320) { dtmfProcess(buf, n); n = 0; } } }
        std::string got; while (dtmfTail != dtmfHead) got += dtmfRing[dtmfTail++ & 31]; return got; };
      srand(11);
      check(tones("0123456789ABCD*#", 2000, 0, 80, 60) == "0123456789ABCD*#", "all 16 keys decoded");
      check(tones("5551212", 1500, 600, 60, 50) == "5551212", "repeated keys with noise (60 ms tones)");
      check(tones("9", 1500, 300, 30, 60) == "", "a 30 ms blip is not a key");
      { static int16_t buf[320]; double t = 0; dtmfTail = dtmfHead; for (int i = 0; i < 16000; i++) { t += 1.0 / 16000; buf[i % 320] = (int16_t)(sin(2 * M_PI * 1000 * t) * 3000 + sin(2 * M_PI * 697 * t) * 600); if (i % 320 == 319) dtmfProcess(buf, 320); } check(dtmfTail == dtmfHead, "a single tone (1000 Hz) is not a key"); }
      { static int16_t buf[320]; dtmfTail = dtmfHead; for (int i = 0; i < 32000; i++) { buf[i % 320] = (int16_t)((rand() % 6001) - 3000); if (i % 320 == 319) dtmfProcess(buf, 320); } check(dtmfTail == dtmfHead, "noise is not a key"); } }
    // DTMF page: keypad plays, microphone loop decodes
    sndVol = 3; pressBoot(); showScreen(SCR_HAM_TOOLS); shot("51_tools_8"); tapHamTile(TL_DTMF); check(screen == SCR_HAM_DTMF && dtmfOn, "TOOLS > DTMF");
    { audioTail = audioHead; const uint32_t h0 = audioHead; tap(DK_X0 + 1 * DK_DX + 40, DK_Y0 + 1 * DK_DY + 27); const uint32_t h1 = audioHead; check(!strcmp(dtmfTx, "5") && h1 - h0 >= 3600, "key 5: tone on the speaker, shown as sent");
      static int16_t buf[320]; int n = 0; dtmfTail = dtmfHead; for (uint32_t k = h0; k < h1; k++) { buf[n++] = audioRing[k & (AUDIO_RING - 1)]; if (n == 320) { dtmfProcess(buf, n); n = 0; } } for (int k = 0; k < 3200; k++) { buf[n++] = 0; if (n == 320) { dtmfProcess(buf, n); n = 0; } }
      run(300); check(!strcmp(dtmfRx, "5"), "the played tone fed back through the decoder: heard 5"); shot("52_dtmf"); }
    tap(SP3_ALARM_X + 60, SATB_Y + 30); check(!dtmfRx[0] && !dtmfTx[0], "CLEAR"); tap(SP3_BACK_X + 60, SATB_Y + 30); run(200); check(screen == SCR_HAM_TOOLS && !dtmfOn && !micOn, "BACK: listening stops");

    // METAR decoder
    metarDecode("KJFK 061251Z 31015G25KT 1 1/2SM BR OVC004 M01/M03 A2992 RMK AO2");
    { uint16_t c; check(!strcmp(metarInfo.wind, "310 deg 15 kt G25") && fabsf(metarInfo.visSm - 1.5f) < 0.01f && metarInfo.ceilFt == 400 && !strcmp(metarInfo.wx, "mist") && !strcmp(metarInfo.temp, "-1 C / dew point -3 C") && !strcmp(metarInfo.press, "QNH 1013 hPa (29.92 inHg)") && !strcmp(metarCategory(c), "LIFR"), "US report: gusts, 1 1/2 SM, overcast 400 ft, A2992 -> LIFR"); printf("  vis: %s | clouds: %s\n", metarInfo.vis, metarInfo.clouds); }
    metarDecode("LTFM 061220Z VRB02KT CAVOK 12/05 Q1018");
    { uint16_t c; check(!strcmp(metarInfo.wind, "variable 2 kt") && metarInfo.cavok && !strcmp(metarInfo.vis, "10 km or more") && !strcmp(metarCategory(c), "VFR"), "CAVOK, variable wind -> VFR"); }
    metarDecode("LTBA 061220Z 18012KT 3000 +TSRA BR SCT015 BKN025CB 15/14 Q1004");
    { uint16_t c; check(!strcmp(metarInfo.wx, "heavy thunderstorm with rain, mist") && metarInfo.ceilFt == 2500 && !strcmp(metarInfo.clouds, "SCT 1500, BKN 2500 CB") && !strcmp(metarCategory(c), "IFR"), "+TSRA, ceiling 2500 ft, 3 km -> IFR"); printf("  wx: %s\n", metarInfo.wx); }
    // AIRPORT WEATHER page
    pressBoot(); showScreen(SCR_HOME); tapHome(0); run(3000); showScreen(SCR_MENU); { int ids[6]; check(menuItems(ids) == 5 && ids[2] == MI_METAR, "RADAR MENU has AIRPORT WEATHER"); } shot("53_radar_menu");
    tapMenu(2); check(screen == SCR_METAR_LIST, "AIRPORT WEATHER: list of nearby airports"); run(4000);
    check(sim::aptStnReq == 1 && sim::aptMetarReq == 1 && sim::metarReq == 0, "stations and their METARs: two requests");
    check(aptCount == 5 && !strcmp(apts[0].icao, "LTBA") && !strcmp(apts[4].icao, "LTAC") && apts[0].km < apts[1].km && apts[3].km < apts[4].km, "five airports with METAR within 400 km, nearest first (forecast-only and far ones left out)");
    { int fj = -1, bu = -1; for (int i = 0; i < aptCount; i++) { if (!strcmp(apts[i].icao, "LTFJ")) fj = i; if (!strcmp(apts[i].icao, "LTBU")) bu = i; }
      check(fj >= 0 && !strncmp(apts[fj].raw, "LTFJ 061220Z", 12) && !strcmp(aptCat[fj], "IFR") && !strcmp(aptWind[fj], "050/12G22") && !strcmp(aptTemp[fj], "9C"), "a row: METAR prefix dropped, IFR, wind 050/12G22, 9C");
      check(bu >= 0 && !apts[bu].raw[0] && !strcmp(apts[0].name, "Istanbul/Ataturk") && !strcmp(aptCat[0], "VFR"), "an airport without a report shows no category"); }
    shot("56_metar_list");
    run(60000); check(sim::aptMetarReq == 1, "no new download within 10 minutes"); sim::us += 11ull * 60 * 1000000ull; run(4000); check(sim::aptMetarReq == 2 && sim::aptStnReq == 1, "METARs refreshed after 10 minutes; the station list is kept");
    { sim::aptMetarFail = 1; sim::us += 61ull * 1000000ull; tap(MB_BACK_X + 50, SATB_Y + 30); run(4000); check(sim::aptMetarReq == 4 && aptHttp == 0 && apts[0].raw[0], "a failed connection is tried once more at once");
      sim::aptMetarFail = 2; sim::us += 61ull * 1000000ull; tap(MB_BACK_X + 50, SATB_Y + 30); run(4000); check(sim::aptMetarReq == 6 && aptHttp == -1 && aptCount == 5, "METAR still failing: the airport list stays, status says failed"); shot("56b_metar_list_failed");
      sim::us += 121ull * 1000000ull; run(4000); check(sim::aptMetarReq == 7 && aptHttp == 0, "and it tries again after 2 minutes"); }
    { int r = -1; for (int i = 0; i < aptCount; i++) if (!strcmp(apts[i].icao, "LTFM")) r = i; const int q0 = sim::metarReq; tap(240, APT_Y0 + r * APT_DY + 12); run(4000); check(screen == SCR_METAR && !strcmp(metarIcao, "LTFM") && sim::metarReq == q0 + 2 && metarInfo.cavok && !sim::nvs.count("airradar/metar"), "tap a row: that airport's report (the choice is not written to flash)"); }
    tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_METAR_LIST, "detail BACK -> list");
    tap(MB_REP_X + 50, SATB_Y + 30); check(screen == SCR_KEYBOARD && kbPurpose == KB_METAR, "CODE opens the keyboard"); tapKeyCode(KEY_CANCEL); check(screen == SCR_METAR_LIST, "CANCEL returns to the list");
    tap(MB_REP_X + 50, SATB_Y + 30); check(screen == SCR_KEYBOARD && kbPurpose == KB_METAR, "CODE again"); typeText("lta"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "3 letters are refused");
    const int rq0 = sim::metarReq; typeText("c"); tapKeyCode(KEY_OK); check(screen == SCR_METAR && !strcmp(metarIcao, "LTAC") && sim::nvs.count("airradar/metar"), "LTAC stored");
    { const int r0 = rq0; run(4000); check(sim::metarReq == r0 + 2 && sim::metarIds == "LTAC", "METAR and TAF downloaded");
      check(!strcmp(metarRaw, "LTAC 061220Z 24008G18KT 200V260 9999 -SHRA FEW030CB BKN080 08/M02 Q1021 NOSIG") && !strncmp(tafRaw, "TAF LTAC 061100Z", 16) && strstr(tafRaw, " TEMPO 0614/0618") && !strchr(tafRaw, '\n'), "raw report and forecast kept (forecast on one line)");
      uint16_t c; check(!strcmp(metarInfo.wind, "240 deg 8 kt G18 (200-260)") && !strcmp(metarInfo.vis, "10 km or more") && !strcmp(metarInfo.wx, "light rain showers") && !strcmp(metarInfo.clouds, "FEW 3000 CB, BKN 8000") && !strcmp(metarInfo.temp, "8 C / dew point -2 C") && !strcmp(metarInfo.press, "QNH 1021 hPa (30.15 inHg)") && !strcmp(metarInfo.time, "06 12:20") && !strcmp(metarCategory(c), "VFR"), "decoded rows"); shot("54_metar");
      run(60000); check(sim::metarReq == r0 + 2, "no new download within 10 minutes"); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(3000); check(sim::metarReq == r0 + 4, "UPDATE after a minute"); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(3000); check(sim::metarReq == r0 + 4, "UPDATE: at most once a minute");
      sim::us += 11ull * 60 * 1000000ull; run(4000); check(sim::metarReq == r0 + 6, "refreshed by itself after 10 minutes"); }
    tap(SP3_DOP_X + 60, SATB_Y + 30); for (int k = 0; k < 4; k++) tapKeyCode(KEY_DEL); typeText("zzzz"); tapKeyCode(KEY_OK); run(4000); check(!strcmp(metarIcao, "ZZZZ") && !metarRaw[0] && metarHttp == 0, "unknown airport: no report"); shot("55_metar_none");
    tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_METAR_LIST, "BACK to the list"); tap(MB_NEW_X + 40, SATB_Y + 30); check(screen == SCR_MENU, "list BACK to the radar menu"); { const int r0 = sim::metarReq; sim::us += 11ull * 60 * 1000000ull; run(3000); check(sim::metarReq == r0, "page closed: nothing is downloaded"); }
    showScreen(SCR_HOME);
    { const uint8_t si = sleepIdx; sleepIdx = 1; showScreen(SCR_METAR_LIST); screenSleep(); check(screen == SCR_SLEEP, "asleep on the airport list");
      const uint32_t n0 = millis(); sim::us += 3000; screenWake(); sleepService(n0); check(screen == SCR_METAR_LIST, "woken by one touch it stays on (the loop's earlier time stamp does not put it back to sleep)"); sleepIdx = si; showScreen(SCR_HOME); }
  }
  { // DX CLUSTER
    strcpy(cfgCall, "TA6SST"); setMode(MODE_HOME); showScreen(SCR_HAM); shot("62_ham_9"); const int c0 = sim::dxcConnects; tapHam(9); check(screen == SCR_DXC, "HAM RADIO > DX CLUSTER");
    run(1500); check(sim::dxcConnects == c0 + 1 && sim::dxcHost == "dxmaps.com" && sim::dxcPort == 7300, "connects to dxmaps.com:7300");
    check(sim::dxcTx.rfind("TA6SST\r\n", 0) == 0 && dxcState == DXC_ONLINE, "logs in with the callsign at the prompt (telnet option bytes skipped)");
    run(4000); check(sim::dxcTx.find("unset/skimmer\r\n") != std::string::npos && sim::dxcTx.find("sh/dx 30\r\n") != std::string::npos, "RBN off by default; asks for the last 30 spots");
    run(12000); check(dxcCount == 9, "7 live lines (one repeat) + 3 from history = 9 spots");
    check(!strcmp(dxcSpots[0].call, "VP8LP") && dxcSpots[0].hz == 14250000u && !strcmp(dxcSpots[0].hhmm, "1926") && !strcmp(dxcSpots[0].comment, "SSB Falklands") && !strcmp(dxcSpots[0].spotter, "K1TTT"), "newest live spot on top, fields parsed");
    { int j = -1, u = -1, py = -1; for (int i = 0; i < dxcCount; i++) { if (!strcmp(dxcSpots[i].call, "JA1ABC")) j = i; if (!strcmp(dxcSpots[i].call, "UA9ABC")) u = i; if (!strcmp(dxcSpots[i].call, "PY2XYZ")) py = i; }
      check(j >= 0 && dxcSpots[j].seen == 2 && dxcSpots[j].rbn && dxcSpots[j].hz == 14025100u && !strcmp(dxcSpots[j].comment, "CW 27 dB 28 WPM CQ"), "RBN repeat within 1 kHz updates the spot (seen 2)");
      check(u >= 6 && dxcSpots[u].rbn && !strcmp(dxcSpots[u].spotter, "SP5XYZ-#") && !strcmp(dxcSpots[u].hhmm, "1918") && !strcmp(dxcSpots[u].comment, "CW"), "sh/dx line: spotter in <>, time, comment; kept below the live spots");
      check(py >= 6 && !strcmp(dxcSpots[py].comment, "FT8 -08 dB") && dxcModeOf(dxcSpots[py]) == DXM_DIGI, "FT8 is a digital spot");
      check(dxcModeOf(dxcSpots[0]) == DXM_PHONE && dxcModeOf(dxcSpots[j]) == DXM_CW, "SSB is phone, WPM is CW"); }
    shot("63_dxc_list");
    for (int k = 0; k < 8; k++) tap(DXC_BAND_X + 50, DXC_BTN_Y + 20); check(dxcBandF >= 0 && !strcmp(BANDS[dxcBandF].tab, "20m") && dxcShownN == 3, "band filter 20m: 3 spots");
    tap(DXC_MODE_X + 50, DXC_BTN_Y + 20); check(dxcModeF == DXM_CW && dxcShownN == 1, "and CW: 1 spot"); shot("64_dxc_20m_cw");
    for (int k = 0; k < 8; k++) tap(DXC_BAND_X + 50, DXC_BTN_Y + 20); check(dxcBandF == -1, "band filter back to ALL after 6m, 2m, 70cm"); for (int k = 0; k < 3; k++) tap(DXC_MODE_X + 50, DXC_BTN_Y + 20); check(dxcModeF == DXM_ALL && dxcShownN == 9, "mode filter back to ALL");
    tap(240, DXC_Y0 + 10); check(screen == SCR_DXC_SPOT && dxcSel == 0, "tap a spot: details"); shot("65_dxc_spot");
    { const int q0 = qsoCount; tap(SATP_BACK_X + 60, SATB_Y + 30); check(screen == SCR_LOG_QSO && qsoCount == q0 + 1 && !strcmp(qsoLog[qsoSel].call, "VP8LP") && qsoLog[qsoSel].freqHz == 14250000u && qsoLog[qsoSel].mode == 1, "LOG QSO: call, frequency, SSB"); }
    showScreen(SCR_DXC); run(5000); check(sim::dxcConn && dxcSetupSent, "back on the page: connected again"); sim::dxcTx.clear(); tap(DXC_RBN_X + 50, DXC_BTN_Y + 20); check(dxcRbn && sim::nvs["airradar/dxcr"] == "1" && sim::dxcTx.find("set/skimmer\r\n") != std::string::npos, "RBN ON: saved and sent to the cluster");
    tap(DXC_HOST_X + 50, DXC_BTN_Y + 20); check(screen == SCR_KEYBOARD && kbPurpose == KB_DXC_HOST, "HOST opens the keyboard"); for (int k = 0; k < 40; k++) tapKeyCode(KEY_DEL); typeText("nohost"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "host without a port is refused");
    for (int k = 0; k < 10; k++) tapKeyCode(KEY_DEL); typeText("dx.example.org:8000"); tapKeyCode(KEY_OK); run(3000); check(screen == SCR_DXC && !strcmp(dxcHost, "dx.example.org:8000") && sim::nvs["airradar/dxch"] == "dx.example.org:8000" && sim::dxcPort == 8000 && sim::dxcHost == "dx.example.org", "another cluster: saved, reconnected");
    tap(DXC_HOST_X + 50, DXC_BTN_Y + 20); for (int k = 0; k < 40; k++) tapKeyCode(KEY_DEL); tapKeyCode(KEY_OK); check(!strcmp(dxcHost, "dxmaps.com:7300"), "empty host: back to the default");
    showScreen(SCR_HAM); run(500); check(!sim::dxcConn && dxcState == DXC_OFF, "leaving the page closes the connection");
    sim::dxcFail = true; const int c1 = sim::dxcConnects; showScreen(SCR_DXC); run(2000); check(sim::dxcConnects == c1 + 1 && dxcState == DXC_FAILED, "no connection: shown"); run(10000); check(sim::dxcConnects == c1 + 1, "no retry within 30 s"); shot("66_dxc_failed");
    sim::dxcFail = false; run(25000); check(sim::dxcConnects == c1 + 2 && dxcState == DXC_ONLINE, "retried after 30 s");
    showScreen(SCR_HAM); run(500); cfgCall[0] = 0; const int c2 = sim::dxcConnects; showScreen(SCR_DXC); run(3000); check(sim::dxcConnects == c2, "no callsign: no connection"); shot("67_dxc_nocall"); showScreen(SCR_HAM); run(300);

    // ===== v5.21: VHF DX (PSK Reporter MQTT + tropo index + APRS direct) =====
    { strcpy(cfgCall, "TA6SST"); setMode(MODE_HOME); showScreen(SCR_HAM_PROP); shot("71_prop_indices");
      check(fabsf(vhfRefractivity(15.0f, 60.0f, 1013.25f) - 318.7f) < 3.0f, "v5.21: refractivity of the standard atmosphere at sea level is about 319 N");
      check(vhfTropoIndex(-40) == 0 && fabsf(vhfTropoIndex(-79) - 3) < 0.01f && fabsf(vhfTropoIndex(-157) - 7) < 0.01f && vhfTropoIndex(-400) == 10 && vhfTropoIndex(-20) == 0, "tropo index: -40 N/km is 0, -79 is 3, -157 (duct) is 7, capped at 10");
      const int c0 = sim::pskrConnects, w0 = sim::wxReq; sim::wxDuct = false;
      (showScreen(SCR_PROP_MENU), tapTile(4, HAM_Y0)); check(screen == SCR_HAM_VHFDX, "PROPAGATION > VHF DX"); run(3000);
      char own[8]; maidenhead(homeLat, homeLon, own); own[4] = 0;
      check(sim::pskrConnects == c0 + 1 && vhfState == VHF_ONLINE, "connects to mqtt.pskreporter.info and subscribes");
      check(sim::pskrId.rfind("HamDeckESP32-TA6SST-", 0) == 0, "client id: program name and callsign");
      { const std::string a = std::string("pskr/filter/v2/6m/+/+/+/") + own + "/#", b = std::string("pskr/filter/v2/2m/+/+/+/+/") + own + "/#";
        check(vhfGridN == 9 && sim::pskrSub.find(a) != std::string::npos && sim::pskrSub.find(b) != std::string::npos && sim::pskrSub.find("/20m/") == std::string::npos && sim::pskrSub.find("v2/#") == std::string::npos, "subscribes only to 6 m and 2 m, own square and its 8 neighbours, as sender or receiver"); }
      check(sim::wxReq == w0 + 1 && sim::wxUrl.find("temperature_975hPa") != std::string::npos && sim::wxUrl.find("geopotential_height_850hPa") != std::string::npos, "asks Open-Meteo for pressure-level temperature, humidity and height");
      check(vhfTropoNow() >= 0 && vhfTropoNow() < 2.0f, "normal atmosphere: index below 2"); shot("72_vhfdx_quiet");
      auto pub = [&](const char* band, const char* md, const char* sc, const char* sl, const char* rc, const char* rl, int rp) { char j[240]; snprintf(j, sizeof(j), "{\"sq\":1,\"f\":%s,\"md\":\"%s\",\"rp\":%d,\"t\":%lu,\"sc\":\"%s\",\"sl\":\"%s\",\"rc\":\"%s\",\"rl\":\"%s\",\"sa\":1,\"ra\":390,\"b\":\"%s\"}", !strcmp(band, "6m") ? "50313500" : "144174000", md, rp, (unsigned long)sim_time(nullptr), sc, sl, rc, rl, band); sim::pskrPub(std::string("pskr/filter/v2/") + band + "/" + md + "/" + sc + "/" + rc + "/x/y/1/390", j); };
      char mine[8]; snprintf(mine, sizeof(mine), "%sAA", own);
      pub("6m", "FT8", "TA1LOC", mine, "TA1XYZ", mine, -5); pub("6m", "FT8", "I1ABC", "JN61", "TA1XYZ", mine, -12); run(2500);
      check(vhfCount == 2 && vhfLevel[0] == 1 && vhfFarN[0] == 1 && vhfFarMax[0] > 1000 && vhfFarMax[0] < 1800, "one far 6 m signal (Italy): ACTIVE; the local one (0 km, both in our squares) is listed apart"  ) ;
      pub("6m", "FT8", "DL1ABC", "JO62", "TA1XYZ", mine, -15); pub("6m", "FT8", "TA1XYZ", mine, "RA3ABC", "KO85uu", -9); pub("6m", "FT4", "F1ABC", "JN18", "TA1QQ", mine, -18); pub("6m", "FT8", "I1ABC", "JN61", "TA1XYZ", mine, -3); run(2500);
      check(vhfLevel[0] == 2 && vhfFarN[0] == 4, "four far signals from four distant stations: 6 m OPEN (a repeat of the same pair is not counted twice)");
      check(vhfSpots[0].snr == -3 && !strcmp(vhfSpots[0].tx, "I1ABC") && !strcmp(vhfSpots[0].txLoc, "JN61"), "newest report on top, fields read");
      pub("2m", "MSK144", "OK1ABC", "JN79", "TA1XYZ", mine, 3); run(2000); check(vhfLevel[1] == 0, "meteor scatter (MSK144) is not an opening");
      pub("2m", "FT8", "LZ1ABC", "KN22", "TA1XYZ", mine, -14); pub("2m", "Q65", "W1ABC", "FN42", "TA1XYZ", mine, -25); pub("20m", "FT8", "W1ABC", "FN42", "TA1XYZ", mine, -5); run(2000);
      check(vhfLevel[1] == 1 && vhfFarN[1] == 1 && !strcmp(vhfPathGuess(VHF_B2, vhfFarMax[1], false), "tropo?"), "2 m: 300-800 km is shown as possible tropo; a 7000 km path (EME) and other bands are not counted"); shot("73_vhfdx_open");
      // APRS direct
      const int a0 = vhfAprsCount; aprsHandleLine("TA6IGT>APRS,TCPIP*:!4100.00N/03600.00E#igate", millis()); aprsHandleLine("TA1FAR-9>APRS,WIDE1-1,qAR,TA6IGT:!4100.00N/03200.00E>test", millis());
      check(vhfAprsCount == a0 + 1 && vhfAprs[0].km > 300 && vhfAprs[0].km < 360 && !strcmp(vhfAprs[0].igate, "TA6IGT"), "APRS packet heard directly by a gate 336 km away: counted as a tropo sign");
      aprsHandleLine("TA1DIG-9>APRS,TA6DIG*,WIDE2-1,qAR,TA6IGT:!4100.00N/03200.00E>test", millis()); aprsHandleLine("TA1NEAR>APRS,qAR,TA6IGT:!4100.00N/03530.00E>test", millis()); aprsHandleLine("TA1BAL>APRS,qAR,TA6IGT:!4100.00N/03200.00EOballoon", millis());
      check(vhfAprsCount == a0 + 1, "through a digipeater, nearer than 200 km or from a balloon: not counted"); run(2000); shot("74_vhfdx_aprs");
      // alert and background
      tap(SP3_ALARM_X + 50, SATB_Y + 30); check(screen == SCR_PROP_MENU, "BACK -> PROPAGATION tiles"); run(500); check(!sim::pskrConn && vhfState == VHF_OFF, "alert off: leaving the page closes the connection");
      showScreen(SCR_HAM_VHFDX); run(3000); tap(SP3_BACK_X + 50, SATB_Y + 30); check(vhfAlert == 1 && sim::nvs["airradar/vhfal"] == "1", "ALERT ON is stored"); showScreen(SCR_HAM); run(2000); check(sim::pskrConn && vhfState == VHF_ONLINE, "alert on: stays connected in the background");
      { const bool m0 = wifiMetered; wifiMetered = true; run(1000); check(!sim::pskrConn, "DATA SAVER network: no background connection"); wifiMetered = m0; run(8000); check(sim::pskrConn, "back on a normal network: connected again"); }
      { const int p0 = sim::pskrPings; run(100000); check(sim::pskrPings >= p0 + 2 && vhfState == VHF_ONLINE, "keep-alive ping every 45 s"); }
      { const uint32_t c0 = vhfCalcCount; pub("6m", "FT8", "TA1LOC", mine, "TA1XYZ", mine, -7); run(3000); check(screen != SCR_HAM_VHFDX && vhfCalcCount == c0 + 1, "v5.60.2: page closed, a new report: the levels are worked out once, not on every loop turn"); }
      sim::us += 16ull * 60 * 1000000ull; run(3000); check(vhfLevel[0] == 0 && vhfLevel[1] == 0, "after 15 minutes without far signals the bands are QUIET again");
      // ducting forecast
      sim::wxDuct = true; showScreen(SCR_HAM_VHFDX); run(1500); vhfWxTriedUnix = 0; run(3000); check(vhfTropoNow() >= 7.0f && !strcmp(vhfTropoWord(vhfTropoNow()), "DUCTING") && vhfWxBase[0] < 20, "warm dry air over moist surface air: index 7 or more, DUCTING, layer at the ground"); shot("75_vhfdx_duct"); sim::wxDuct = false;
      { sim::wxCode = 500; vhfWxTriedUnix = 0; run(3000); check(vhfWxHttp == 500 && vhfTropoNow() >= 7.0f, "download error: shown, the last index is kept"); sim::wxCode = 200; }
      // connection failure and backoff
      tap(SP3_BACK_X + 50, SATB_Y + 30); check(vhfAlert == 0, "ALERT OFF"); showScreen(SCR_HAM); run(500); sim::pskrFail = true; const int c1 = sim::pskrConnects; showScreen(SCR_HAM_VHFDX); run(2000); check(sim::pskrConnects == c1 + 1 && vhfState == VHF_FAILED, "no connection: shown");
      run(2000); check(sim::pskrConnects == c1 + 1, "no immediate retry (waits, backing off up to 2 minutes)"); sim::pskrFail = false; run(30000); check(vhfState == VHF_ONLINE, "retried and connected"); showScreen(SCR_HAM); run(500); }

    // ===== v5.22: APRS RF decoder (1200 baud AFSK from the microphone) =====
    { setMode(MODE_APRS); run(500); showScreen(SCR_MENU); shot("76_aprs_menu_rf"); tapMenu(3); check(screen == SCR_APRS_RF && afskOn && micOn, "APRS MENU > RF DECODER: the microphone listens"); shot("77_aprsrf_empty");
      auto mk = [](std::vector<uint8_t>& f, const char* src, int ssid, const char* digi, bool used, const char* info) { auto ad = [&](const char* c, int sid, bool last, bool h) { for (int k = 0; k < 6; k++) f.push_back((uint8_t)((k < (int)strlen(c) ? c[k] : ' ') << 1)); f.push_back((uint8_t)(0x60 | (sid << 1) | (last ? 1 : 0) | (h ? 0x80 : 0))); };
        f.clear(); ad("APRS", 0, false, false); ad(src, ssid, digi == nullptr, false); if (digi) ad(digi, 1, true, used); f.push_back(0x03); f.push_back(0xF0); for (const char* c = info; *c; c++) f.push_back((uint8_t)*c); const uint16_t fcs = (uint16_t)~afskCrc(f.data(), (int)f.size()); f.push_back(fcs & 255); f.push_back(fcs >> 8); };
      auto play = [](const std::vector<uint8_t>& f, double fs, float amp, float spaceRel, float noise, int flipBit) { std::vector<uint8_t> bits; auto flag = [&]() { for (int k = 0; k < 8; k++) bits.push_back((0x7E >> k) & 1); }; for (int k = 0; k < 40; k++) flag();
        int ones = 0, nb = 0; for (uint8_t b : f) for (int k = 0; k < 8; k++) { int bit = (b >> k) & 1; if (nb++ == flipBit) bit ^= 1; bits.push_back(bit); if (bit) { if (++ones == 5) { bits.push_back(0); ones = 0; } } else ones = 0; } for (int k = 0; k < 3; k++) flag();
        std::vector<int16_t> pcm(4000, 0); double ph = 0, t = 0; bool mark = true; size_t bi = 0; const double bitLen = fs / 1200.0; double next = bitLen; if (!bits[0]) mark = !mark;
        while (bi < bits.size()) { const double fr = mark ? 1200.0 : 2200.0; ph += 2 * M_PI * fr / fs; float v = (float)sin(ph) * amp * (mark ? 1.0f : spaceRel); v += noise * ((rand() % 2001) - 1000) / 1000.0f; pcm.push_back((int16_t)v); t += 1.0; if (t >= next) { next += bitLen; if (++bi < bits.size() && !bits[bi]) mark = !mark; } }
        pcm.insert(pcm.end(), 4000, 0); for (size_t k = 0; k < pcm.size(); k += 320) afskProcess(pcm.data() + k, (int)std::min<size_t>(320, pcm.size() - k)); };
      std::vector<uint8_t> f; srand(7);
      mk(f, "TA6SST", 9, "WIDE1", false, "!4100.00N/03600.00E>rf test one"); play(f, 16000, 6000, 1.0f, 0, -1); run(300);
      check(afskGood == 1 && afskRowN == 1 && !strcmp(afskRows[0].head, "TA6SST-9>APRS,WIDE1-1") && !strcmp(afskRows[0].info, "!4100.00N/03600.00E>rf test one"), "a clean packet is decoded: source, path and text exact");
      check(afskRows[0].km > 300 && aprsFindStation("TA6SST-9") >= 0, "position packets get a distance and the station joins the APRS list and map");
      mk(f, "TA7ABC", 0, "TA7DIG", true, ">status heard through a digipeater"); play(f, 16000, 3000, 1.0f, 2000, -1); run(300);
      check(afskGood == 2 && !strcmp(afskRows[0].head, "TA7ABC>APRS,TA7DIG-1*") && afskRows[0].km < 0, "with noise at two thirds of the signal level: decoded; a used digipeater is marked with *");
      mk(f, "TA1AAA", 5, nullptr, false, "!4000.00N/03000.00E-weak space tone"); play(f, 16000, 6000, 0.3f, 300, -1); run(300);
      check(afskGood == 3 && !strcmp(afskRows[0].head, "TA1AAA-5>APRS"), "space tone 10 dB weaker (speaker, de-emphasis): decoded by a boosted comparator");
      mk(f, "TA1BBB", 0, nullptr, false, "!4000.00N/03000.00E-weak mark tone"); play(f, 16000, 2500, 2.2f, 300, -1); run(300); check(afskGood == 4, "mark tone 7 dB weaker: decoded");
      mk(f, "TA1CCC", 0, "WIDE2", false, "!4000.00N/03000.00E-fast clock"); play(f, 16000 * 1.015, 6000, 1.0f, 300, -1); run(300); check(afskGood == 5, "sender 1.5% slow (sound card clocks differ): decoded");
      mk(f, "TA1DDD", 0, "WIDE2", false, "!4000.00N/03000.00E-slow clock"); play(f, 16000 / 1.015, 6000, 1.0f, 300, -1); run(300); check(afskGood == 6, "sender 1.5% fast: decoded");
      { const uint32_t b0 = afskBad; mk(f, "TA1EEE", 0, nullptr, false, "!4000.00N/03000.00E-one bit damaged"); play(f, 16000, 6000, 1.0f, 0, 100); run(300); check(afskGood == 6 && afskBad == b0 + 1 && aprsFindStation("TA1EEE") < 0, "one wrong bit: the checksum rejects the packet, nothing is shown"); }
      mk(f, "TA1FFF", 0, nullptr, false, ":TA6SST   :hello over RF{12"); { const int st = aprsState; play(f, 16000, 6000, 1.0f, 0, -1); run(300); check(afskGood == 7 && !strcmp(afskRows[0].info, ":TA6SST   :hello over RF{12") && aprsState == st, "a message is listed (no acknowledgement is sent: receive only)"); }
      mk(f, "TA1GGG", 0, nullptr, false, "!4000.00N/03000.00E-same twice"); play(f, 16000, 6000, 1.0f, 0, -1); run(300); check(afskGood == 8 && afskRowN == 6, "the list keeps the last six packets"); shot("78_aprsrf_list");
      tap(SP3_ALARM_X + 50, SATB_Y + 30); check(afskRowN == 0 && afskGood == 0, "CLEAR empties the list"); tap(SP3_BACK_X + 50, SATB_Y + 30); run(300); check(screen == SCR_MENU && !afskOn && !micOn, "BACK: listening stops");
      setMode(MODE_HOME); run(300); }

    // ===== v5.25: Moon / EME, index cards, ALL VIEW =====
    { auto ut = [](int y, int mo, int d, int h, int mi) { struct tm t = {}; t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d; t.tm_hour = h; t.tm_min = mi; return (double)timegm(&t); };
      auto dist180 = [](double a, double b) { double d = fabs(a - b); return d > 180 ? 360 - d : d; };
      moonCompute(ut(2024, 4, 8, 18, 17), 25.3, -104.1); printf("    moon at the 2024-04-08 eclipse maximum: elong %.2f lit %.3f%% el %.1f az %.0f dist %.0f km\n", moonR.elong, moonR.illum * 100, moonR.el, moonR.az, moonR.distKm);
      check(dist180(moonR.elong, 0) < 1.0 && moonR.illum < 0.001, "Moon: new at the total solar eclipse of 8 April 2024"); check(fabs(moonR.el - 69.8) < 1.5, "Moon: at the point of greatest eclipse it stands where the Sun does (69.8 degrees up)"); check(fabs(moonR.distKm - 359800) < 2500, "Moon: distance that day about 359 800 km");
      moonCompute(ut(2025, 3, 14, 6, 59), 41.0, 29.0); printf("    moon at the 2025-03-14 lunar eclipse: elong %.2f lit %.2f%%\n", moonR.elong, moonR.illum * 100); check(dist180(moonR.elong, 180) < 1.0 && moonR.illum > 0.999, "Moon: full at the total lunar eclipse of 14 March 2025");
      moonCompute(ut(2025, 9, 7, 18, 12), 41.0, 29.0); check(dist180(moonR.elong, 180) < 1.0, "Moon: full at the lunar eclipse of 7 September 2025"); check(moonR.el > 5 && moonR.az > 90 && moonR.az < 180, "Moon: that evening it is up in the south-east over Istanbul");
      moonCompute(ut(2025, 11, 5, 22, 27), 41.0, 29.0); printf("    moon at the 2025-11-05 perigee: %.0f km\n", moonR.distKm); check(fabs(moonR.distKm - 356833) < 2000, "Moon: perigee of 5 November 2025, 356 833 km"); { const double lam = 299.792458 / 144.1, dd = 384400e3, sig = 0.065 * M_PI * 1738e3 * 1738e3; const double radar = 10 * log10(pow(4 * M_PI, 3) * pow(dd, 4) / (lam * lam * sig)); check(fabs(moonEmeLossDb(144.1, 384400) - radar) < 0.05 && fabs(radar - 252.1) < 0.2 && fabs(moonEmeLossDb(432.1, 384400) - 261.6) < 0.2, "EME path loss equals the radar equation: 252.1 dB at 144 MHz, 261.6 dB at 432 MHz, mean distance"); }
      moonCompute(ut(2026, 12, 9, 0, 52), 41.0, 29.0); printf("    moon at 2026-12-09 00:52 UT: elong %.2f\n", moonR.elong); check(dist180(moonR.elong, 0) < 4.0, "Moon: new moon of 9 December 2026");
      { uint32_t rise = 0, set = 0, sr = 0, ss = 0; const uint32_t noon = (uint32_t)ut(2025, 3, 14, 9, 0); moonRiseSet(noon, 41.0, 29.0, rise, set); sunRiseSet((double)noon, 41.0, 29.0, sr, ss); printf("    full moon day: moonrise %ld s after sunset\n", (long)rise - (long)ss);
        check(rise != 0 && labs((long)rise - (long)ss) < 3600, "Moon: on a full-moon day it rises within an hour of sunset"); moonCompute(rise, 41.0, 29.0); check(fabs(moonR.el + 0.83) < 0.3, "Moon: at the rise time found the upper limb is on the horizon"); }
      check(!strcmp(moonPhaseName(0), "NEW MOON") && !strcmp(moonPhaseName(90), "FIRST QUARTER") && !strcmp(moonPhaseName(180), "FULL MOON") && !strcmp(moonPhaseName(270), "LAST QUARTER") && !strcmp(moonPhaseName(45), "WAXING CRESCENT") && !strcmp(moonPhaseName(300), "WANING CRESCENT"), "Moon: phase names");
      { // ---- 5.28: APRS RF bağlantıları (72_rf_baglanti.ino) ----
        auto has = [](const char* a, const char* b) { const uint32_t u = (uint32_t)sim_time(0); for (int i = 0; i < rflCount; i++) if (!strcmp(rfl[i].a, a) && !strcmp(rfl[i].b, b) && rfLinkLive(rfl[i].unix, u)) return i; return -1; };
        const double hla = homeLat, hlo = homeLon; const int z0 = mapZoom; int farN, lg; const int n0 = rfLinksStats(farN, lg);
        uint32_t ms = millis();
        aprsHandleLine("YM6KTK>APRS,TCPIP*,qAC,T2X:!4024.92N/03633.10E#digi", ms); aprsHandleLine("YM6SMS>APRS,TCPIP*,qAC,T2X:!4119.69N/03606.25E#digi", ms); aprsHandleLine("YM6KTK-3>APRS,TCPIP*,qAC,T2X:!4020.00N/03633.00E&igate", ms);
        check(rfLinksStats(farN, lg) == n0, "RF links: packets that entered over the internet (TCPIP) give no link");
        aprsHandleLine("YM6KAM-3>APRS,YM6KTK*,WIDE2-1,qAR,YM6KTK-3:!4056.42N/03525.15E#PHG5630", ms);
        { const int i = has("YM6KAM-3", "YM6KTK"), j = has("YM6KTK", "YM6KTK-3"); check(i >= 0 && j >= 0 && rfl[i].km >= 108 && rfl[i].km <= 114 && rfl[j].km >= 7 && rfl[j].km <= 11 && has("YM6KAM-3", "YM6KTK-3") < 0, "source > digipeater > gate: two direct hops (111 km and 9 km), no shortcut link"); }
        { const int n = rfLinksStats(farN, lg); aprsHandleLine("YM7ZIG>APMI03,YM7KGL*,YM6KTK*,qAR,YM6KTK-3:!4037.80N/03927.20E#", ms); check(rfLinksStats(farN, lg) == n && has("YM7ZIG", "YM6KTK") < 0, "a digipeater whose position we never heard: its hops are skipped, nothing is guessed");
          aprsHandleLine("TA6XA>APRS,WIDE1*,YM6KTK*,WIDE2-1,qAR,YM6KTK-3:!4100.00N/03700.00E>x", ms); check(rfLinksStats(farN, lg) == n && has("TA6XA", "YM6KTK") < 0, "an unnamed relay (WIDE1*) before the digipeater: who heard the source is unknown, no link");
          aprsHandleLine("TA6XB>APRS,YM6KTK*,qAC,T2X:!4100.00N/03700.00E>x", ms); aprsHandleLine("TA6XC>APRS,qAR,YM6KTK-3:}TA6XD>APRS,TCPIP,TA6XC*:!4100.00N/03700.00E>x", ms); aprsHandleLine("TA6BAL>APRS,qAR,YM6KTK-3:!4100.00N/03700.00EOballoon", ms);
          check(rfLinksStats(farN, lg) == n, "qAC, third-party packets and balloons: no link"); }
        aprsHandleLine("TA6YA>APRS,YM6SMS,WIDE2-2,qAR,YM6KTK-3:!4030.00N/03640.00E>x", ms); check(has("TA6YA", "YM6KTK-3") >= 0 && has("TA6YA", "YM6SMS") < 0, "a digipeater named in the path but not used (no *): the gate heard the source itself");
        aprsHandleLine("YM6SMS>APRS,YM6KTK*,qAR,YM6KTK-3:>status text", ms); { const int i = has("YM6SMS", "YM6KTK"); check(i >= 0 && rfl[i].km >= 104 && rfl[i].km <= 112, "a packet without a position uses the station's known place (108 km)"); }
        { const int i = has("YM6KAM-3", "YM6KTK"); const int c = rfl[i].n; aprsHandleLine("YM6KAM-3>APRS,YM6KTK*,WIDE2-1,qAR,YM6KTK-3:!4056.42N/03525.15E#PHG5630", ms); check(rfl[i].n == c + 1 && has("YM6KAM-3", "YM6KTK") == i, "the same link again: counted, not listed twice"); }
        aprsHandleLine("TA2FAR>APRS,qAR,YM6KTK-3:!4000.00N/03200.00E>x", ms);
        { const int n = rfLinksStats(farN, lg); check(farN >= 1 && lg >= 0 && rfl[lg].km >= 200, "a 390 km link is counted as long"); printf("  RF links in the table: %d, longer than 200 km: %d, longest %s > %s %u km\n", n, farN, rfl[lg].a, rfl[lg].b, (unsigned)rfl[lg].km); }
        check(rfLinkColor(9) != rfLinkColor(111) && rfLinkColor(111) != rfLinkColor(250) && rfLinkColor(250) != rfLinkColor(390) && rfLinkColor(390) != rfLinkColor(800), "colour grows from green to red with distance");
        // sayfa
        setMode(MODE_HOME); showScreen(SCR_RF_LINKS); check(screen == SCR_RF_LINKS && aprsActive(), "PROPAGATION > RF LINKS (keeps APRS connected while open)"); shot("92_rf_links");
        check(rflShown >= 5 && rfl[rflOrder[0]].km >= rfl[rflOrder[1]].km && rfl[rflOrder[1]].km >= rfl[rflOrder[2]].km && lcd.readPixel(294, RFL_Y0 + 8) == rfLinkColor(rfl[rflOrder[0]].km), "list: longest first, distance cell in the link's colour");
        { int row = -1; for (int k = 0; k < rflShown && k < RFL_ROWS; k++) if (!strcmp(rfl[rflOrder[k]].a, "YM6KAM-3")) row = k; tap(150, RFL_Y0 + row * RFL_DY + 5); check(screen == SCR_RF_LINKS && !strcmp(rflFilter, "YM6KTK"), "tap on the hearing station: only its links"); shot("92b_rf_links_station");
          bool only = rflShown >= 3; for (int k = 0; k < rflShown; k++) if (strcmp(rfl[rflOrder[k]].a, "YM6KTK") && strcmp(rfl[rflOrder[k]].b, "YM6KTK")) only = false; check(only, "station view: every row involves YM6KTK (hears / is heard by)");
          tap(150, RFL_Y0 + 5); check(strcmp(rflFilter, "YM6KTK") != 0 && rflFilter[0], "station view: tap a row -> the other station"); tap(SP3_DOP_X + 60, SATB_Y + 30); check(!rflFilter[0], "ALL shows every link again");
          tap(40, RFL_Y0 + 5); check(!strcmp(rflFilter, rfl[rflOrder[0]].a) || rflShown > 0, "tap on the sending station filters by it"); tap(SP3_DOP_X + 60, SATB_Y + 30); }
        // haritada
        applyLocation(40.6, 36.4); mapZoom = 7; run(3000); showScreen(SCR_RF_LINKS);
        tap(SP3_ALARM_X + 60, SATB_Y + 30); check(appMode == MODE_APRS && screen == SCR_APRS && rfLinksMap && sim::nvs["airradar/rflmap"] == "1", "ON MAP: APRS map with the links layer switched on"); run(6000); aprsDirty = true; run(3000); shot("92c_rf_links_map");
        { const uint16_t c = rfLinkColor(111); int n = 0; for (int y = 60; y < 440; y++) for (int x = 0; x < 480; x++) if (lcd.readPixel(x, y) == c) n++; check(n > 40, "map: the 111 km link is drawn in its colour"); }
        tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(1); tap(240, setY(ASET_LINKS)); check(!rfLinksMap && sim::nvs["airradar/rflmap"] == "0", "APRS SETTINGS > RF LINKS ON MAP switches the layer off");
        { // 5.28.1: APRS istasyonu röle listesindeyse frekans bilgileri
          int ri = -1; for (int i = 0; i < rptCount && ri < 0; i++) if (rpts[i].status == RST_ACTIVE && rpts[i].rxHz && rpts[i].toneD && strlen(rpts[i].call) >= 5 && !strchr(rpts[i].call, '-') && !strchr(rpts[i].call, '/')) ri = i;
          check(ri >= 0, "(a repeater with a call sign and a tone in the list)");
          if (ri >= 0) { char ln[96], nm[12]; snprintf(nm, sizeof nm, "%.6s-3", rpts[ri].call); snprintf(ln, sizeof ln, "%s>APRS,TCPIP*,qAC,T2X:!4035.00N/03630.00E#digi", nm); aprsHandleLine(ln, millis());
            int idx[2]; const int tot = aprsRptFind(nm, idx, 2); bool ok = tot >= 1; for (int k = 0; k < tot && k < 2; k++) if (strncasecmp(rpts[idx[k]].call, rpts[ri].call, strlen(rpts[ri].call)) != 0) ok = false;
            printf("  repeater match for %s: %d entr%s, first %.4f MHz tone %.1f\n", nm, tot, tot == 1 ? "y" : "ies", rpts[idx[0]].rxHz / 1e6, rpts[idx[0]].toneD / 10.0); check(ok, "an APRS station whose call sign (without SSID) is in the repeater list is matched");
            const int si = aprsFindStation(nm); check(si >= 0, "(station in the table)"); if (si >= 0) { selStation = stations[si]; stationFromList = false; showScreen(SCR_STATION); shot("92e_station_repeater");
              int n = 0; for (int y = 91; y < 127; y++) for (int x = 20; x < 460; x++) if (lcd.readPixel(x, y) == (uint16_t)TFT_CYAN) n++; check(n > 100, "station page shows the repeater's frequency line");
              tap(DET_TRACK_X + 40, DET_BTN_Y + 20); }
            check(aprsRptFind("TA6ZZZ-9", idx, 2) == 0 && aprsRptFind("YM", idx, 2) == 0, "other stations: no repeater line"); } }
        { // ---- 5.29: APRS ağı (73_aprs_ag.ino) ----
          ms = millis();
          { const float r = axPhgRangeKm("YM6KAM-3"); printf("  PHG5630: %d W, %.0f m, %d dB, range %.1f km\n", axPhgWatts(ax->info[axInfoFind("YM6KAM-3", false)].phg), axPhgHeightM(ax->info[axInfoFind("YM6KAM-3", false)].phg), (int)ax->info[axInfoFind("YM6KAM-3", false)].phg[2], r); check(r > 70 && r < 75 && axPhgRangeKm("YM6KTK") == 0, "PHG5630 read from the packet: 25 W, 195 m, 3 dB, about 72 km"); }
          aprsHandleLine("YM6KTK-3>APRS,TCPIP*,qAC,T2X:;145.675-R*111111z4025.00N/03633.00Er145.675MHz T088 -060 Tokat", ms);
          { const int i = axInfoFind("145.675-R", false); check(i >= 0 && ax->info[i].freqKHz == 145675 && ax->info[i].toneD == 885 && ax->info[i].offKHz == -600 && !ax->info[i].dcs, "frequency object: 145.675 MHz, tone 88.5 (T088), shift -600 kHz"); }
          aprsHandleLine("YM6KTK-3>APRS,TCPIP*,qAC,T2X:;YM6UHF   *111111z4027.00N/03635.00Er439.275MHz D023 -760", ms);
          { const int i = axInfoFind("YM6UHF", false); check(i >= 0 && ax->info[i].freqKHz == 439275 && ax->info[i].dcs && ax->info[i].toneD == 23 && ax->info[i].offKHz == -7600, "frequency with a DCS code and a 7.6 MHz shift"); }
          aprsHandleLine("TA6QRV>APRS,TCPIP*,qAC,T2X:!4026.00N/03634.00E-QRV 433.500 at home", ms); aprsHandleLine("TA6NOF>APRS,TCPIP*,qAC,T2X:!4026.50N/03634.50E-12.5V 23C version 1.2", ms);
          { const int i = axInfoFind("TA6QRV", false), j = axInfoFind("TA6NOF", false); check(i >= 0 && ax->info[i].freqKHz == 433500 && (j < 0 || ax->info[j].freqKHz == 0), "QRV 433.500 in a comment is a frequency; a voltage or version number is not"); }
          { uint32_t k; int o, tn; bool d; check(axParseFreq("", "145.500 MHz simplex", k, o, tn, d) && k == 145500 && !axParseFreq("", "temp 21.5 C", k, o, tn, d) && !axParseFreq("", "9600.000MHz", k, o, tn, d) && axParseFreq("146.94", "T100 +060", k, o, tn, d) && k == 146940 && tn == 1000 && o == 600, "frequency rules: 28-1300 MHz only, object named after its frequency"); }
          aprsHandleLine("YM6KTK>APRS,TCPIP*,qAC,T2X::BLN1     :Net tonight 21:00 on 145.675", ms); aprsHandleLine("YM6KTK>APRS,TCPIP*,qAC,T2X::BLN1     :Net tonight 21:30 on 145.675, all welcome, QRZ on the repeater", ms); aprsHandleLine("YM6SMS>APRS,TCPIP*,qAC,T2X::BLNA     :Storm warning for the coast", ms);
          check(ax->blnN == 2 && strstr(ax->bln[0].text, "21:30") && !strcmp(ax->bln[1].id, "BLNA"), "bulletins: kept by sender and number, a newer text replaces the old one");
          aprsHandleLine("YM6KTK>APRS,TCPIP*,qAC,T2X:T#005,137,021,000,000,000,10100000", ms); { const int t = axTlmFind("YM6KTK", false); check(t >= 0 && ax->tlm[t].n == 5 && ax->tlm[t].a[0] == 137.0f && ax->tlm[t].seq == 5 && ax->tlm[t].hasBits && ax->tlm[t].bits == 0xA0 && axTlmValue(t, 0, 137) == 137.0f, "telemetry packet: five channels and the switch bits (raw until the formula arrives)");
            aprsHandleLine("YM6KTK>APRS,TCPIP*,qAC,T2X::YM6KTK   :PARM.Volt,Temp", ms); aprsHandleLine("YM6KTK>APRS,TCPIP*,qAC,T2X::YM6KTK   :UNIT.V,C", ms); aprsHandleLine("YM6KTK>APRS,TCPIP*,qAC,T2X::YM6KTK   :EQNS.0,0.1,0,0,1,0", ms);
            check(!strcmp(ax->tlm[t].parm[0], "Volt") && !strcmp(ax->tlm[t].unit[1], "C") && fabsf(axTlmValue(t, 0, ax->tlm[t].a[0]) - 13.7f) < 0.01f && axTlmValue(t, 1, 21) == 21.0f, "telemetry names, units and formula: 137 becomes 13.7 V");
            for (int k = 0; k < 6; k++) { char ln[80]; snprintf(ln, sizeof ln, "YM6KTK>APRS,TCPIP*,qAC,T2X:T#%03d,%d,%d,000,000,000,10100000", 6 + k, 136 - k * 2, 21 + k); aprsHandleLine(ln, ms); } check(ax->tlm[t].hn == 7 && ax->tlm[t].hist[0][6] == 126.0f, "telemetry history kept for the graph"); }
          { int dk = -1, gk = -1; for (int k = 0; k < ax->digiN; k++) { if (!strcmp(ax->digi[k].name, "YM6KTK")) dk = k; if (!strcmp(ax->digi[k].name, "YM6KTK-3")) gk = k; } long tot = 0; for (int q = 0; q < 6; q++) for (int h = 0; h < 4; h++) tot += ax->hop[q][h];
            check(dk >= 0 && gk >= 0 && ax->digi[dk].digi && !ax->digi[dk].gate && ax->digi[gk].gate && axDigiHour(dk, (uint32_t)sim_time(0)) >= 3 && tot >= 5, "relay statistics: YM6KTK counted as digipeater, YM6KTK-3 as gate, hops counted"); }
          { char c0[10]; snprintf(c0, sizeof c0, "%s", cfgCall); snprintf(cfgCall, sizeof cfgCall, "TA6SST"); const int m0 = ax->mineN; aprsHandleLine("TA6SST-9>APRS,YM6KTK*,WIDE2-1,qAR,YM6KTK-3:!4030.00N/03630.00E>x", ms); aprsHandleLine("TA6SSX-9>APRS,YM6KTK*,WIDE2-1,qAR,YM6KTK-3:!4030.00N/03630.00E>x", ms); aprsHandleLine("TA6SST-7>APRS,TCPIP*,qAC,T2X:!4030.00N/03630.00E>x", ms);
            check(ax->mineN == m0 + 1 && !strcmp(ax->mine[ax->mineN - 1].path, "TA6SST-9 > YM6KTK > YM6KTK-3") && ax->mine[ax->mineN - 1].hops == 1, "my packets: the radio path of our own call sign (any SSID); internet packets and other calls are not listed");
            { // 5.29.1: bültenler dünyadan gelir (g/BLN*); yakındakiler ve kendi ülkemizdekiler tutulur
              const int b0 = ax->blnN, d0 = ax->digiN; long h0 = 0; for (int q = 0; q < 6; q++) for (int h = 0; h < 4; h++) h0 += ax->hop[q][h];
              aprsHandleLine("TA2APL-10>APRS,TCPIP*,qAC,T2X::BLN1DUZCE:Duzce'nin Yigilca ilcesinde tasimali egitime ara verildi", ms);
              check(ax->blnN == b0 + 1 && !strcmp(ax->bln[ax->blnN - 1].id, "BLN1DUZCE") && aprsFindStation("TA2APL-10") < 0, "bulletin from our own country is kept although its sender is not on the map");
              aprsHandleLine("W1AW>APRS,TCPIP*,qAC,T2X::BLN1     :ARRL bulletin", ms); aprsHandleLine("K1ABC>APRS,W1DIG*,qAR,W1GATE::BLN2     :Net at 8 pm", ms);
              long h1 = 0; for (int q = 0; q < 6; q++) for (int h = 0; h < 4; h++) h1 += ax->hop[q][h];
              check(ax->blnN == b0 + 1 && ax->digiN == d0 && h1 == h0, "bulletins from far away are dropped and their relays do not enter our statistics");
              printf("  login: %s", aprsLogin); check(strstr(aprsLogin, " g/") != nullptr && strstr(aprsLogin, "/BLN*") != nullptr, "the APRS-IS login asks for bulletins (g/.../BLN*)"); }
            setMode(MODE_APRS); run(300); showScreen(SCR_MENU); shot("93_aprs_menu_network"); tapMenu(4); check(screen == SCR_APRS_NET && axView == AXV_HUB, "(NETWORK page)"); shot("93b_network");
            tapTile(2, HAM_Y0); check(axView == AXV_MINE, "NETWORK > MY PACKETS"); shot("93c_my_packets"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(axView == AXV_HUB && screen == SCR_APRS_NET, "MY PACKETS BACK -> NETWORK"); snprintf(cfgCall, sizeof cfgCall, "%s", c0); }
          tapTile(1, HAM_Y0); check(axView == AXV_DIGI && axShown >= 2, "NETWORK > DIGIPEATERS"); shot("93d_digipeaters"); { char want[10]; snprintf(want, sizeof want, "%s", ax->digi[axOrder[0]].name); tap(200, AX_Y0 + 5); check(screen == SCR_RF_LINKS && !strcmp(rflFilter, want), "tap a digipeater: its RF links"); tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_APRS_NET && axView == AXV_HUB, "back on NETWORK"); }
          tapTile(3, HAM_Y0); check(axView == AXV_FREQ && axShown == 3, "NETWORK > FREQUENCIES: three announced"); shot("93e_frequencies"); tap(200, AX_Y0 + 5); check(screen == SCR_STATION, "tap a frequency: the station page"); shot("93f_station_frequency"); tap(DET_TRACK_X + 300, DET_BTN_Y + 20); run(500); showScreen(SCR_MENU); tapMenu(4);
          tapTile(4, HAM_Y0); check(axView == AXV_BLN, "NETWORK > BULLETINS"); shot("93g_bulletins"); tap(SET_BACK_X + 60, SET_BACK_Y + 30);
          tapTile(5, HAM_Y0); check(axView == AXV_TLMLIST, "NETWORK > TELEMETRY"); shot("93h_telemetry_list"); tap(200, 80); check(axView == AXV_TLM && axSel >= 0, "tap a station: its telemetry page"); shot("93i_telemetry"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(axView == AXV_TLMLIST, "telemetry BACK -> list"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(axView == AXV_HUB, "list BACK -> NETWORK");
          // istasyon sayfası: PHG ve TELEMETRY satırları
          { int si = aprsFindStation("YM6KAM-3"); selStation = stations[si]; stationFromList = false; showScreen(SCR_STATION); shot("93j_station_phg"); check(axTlmRow < 0, "(no telemetry row for a station without telemetry)");
            si = aprsFindStation("YM6KTK"); selStation = stations[si]; showScreen(SCR_STATION); shot("93k_station_telemetry"); check(axTlmRow >= 0, "station page: TELEMETRY row"); tap(300, DET_ROW_Y0 + axTlmRow * DET_ROW_H + 8); check(screen == SCR_APRS_NET && axView == AXV_TLM, "tap the TELEMETRY row: telemetry page"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_STATION, "telemetry BACK -> the station page it was opened from"); }
          // harita: PHG dairesi, tahmini yer, sıcaklık
          aprsHandleLine("TA6MOV-9>APRS,TCPIP*,qAC,T2X:!4035.00N/03610.00E>090/060", millis()); aprsHandleLine("TA6WX>APRS,TCPIP*,qAC,T2X:!4045.00N/03650.00E_090/005g010t054h60b10150", millis());
          { const int wi = aprsFindStation("TA6WX"); check(wi >= 0 && stations[wi].hasWx && fabsf(stations[wi].tempC - 12.2f) < 0.2f, "(weather station on the map: 54 F = 12 C)"); }
          const bool lab0 = aprsLabels; aprsLabels = true; rfLinksMap = true; sim::us += 300ull * 1000000ull; setMode(MODE_APRS); run(4000); aprsDirty = true; run(3000); shot("93l_map_extras");
          { const uint16_t c = uiRgb(0, 150, 170); int n = 0, w = 0; for (int y = 60; y < 440; y++) for (int x = 0; x < 480; x++) { const uint16_t p = lcd.readPixel(x, y); if (p == c) n++; } check(n > 60, "map: PHG coverage circle drawn while the RF layer is on");
            const int si = aprsFindStation("TA6MOV-9"); int x0, y0, x1, y1; const double dKm = stations[si].speedKmh * 305.0 / 3600.0; axMapXY(stations[si].lat, stations[si].lon, x0, y0); axMapXY(stations[si].lat, stations[si].lon + dKm / (111.19 * cos(stations[si].lat * M_PI / 180)), x1, y1);
            printf("  moving station: %.0f km/h east, 5 minutes later %.1f km ahead (%d px)\n", stations[si].speedKmh, dKm, x1 - x0); for (int yy = y1 - 6; yy <= y1 + 6; yy++) for (int xx = x1 - 3; xx <= x1 + 9; xx++) if (lcd.readPixel(xx, yy) == (uint16_t)TFT_WHITE) w++; check(x1 - x0 > 5 && w >= 8, "map: a moving station's estimated position is marked ahead of it"); }
          rfLinksMap = false; aprsLabels = lab0; }
        // 60 dakika sonra düşer
        sim::us += 3700ull * 1000000ull; run(500); check(rfLinksStats(farN, lg) == 0, "links older than 60 minutes are dropped");
        { const uint32_t u = (uint32_t)sim_time(0); int sil = 0; for (int k = 0; k < ax->digiN; k++) if (u - ax->digi[k].last > 3600 && u - ax->digi[k].last <= 86400 && ax->digi[k].total >= 5) sil++; check(sil >= 1, "a relay that carried packets and has been quiet for over an hour counts as silent"); setMode(MODE_HOME); axView = AXV_DIGI; showScreen(SCR_APRS_NET); shot("93m_digipeaters_silent"); axView = AXV_HUB; }
        setMode(MODE_HOME); showScreen(SCR_RF_LINKS); shot("92d_rf_links_empty"); tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_PROP_MENU, "RF LINKS BACK -> PROPAGATION tiles");
        mapZoom = z0; applyLocation(hla, hlo); run(3000); }
      setMode(MODE_HOME); showScreen(SCR_PROP_MENU); shot("90_prop_menu_6"); tapTile(6, HAM_Y0); check(screen == SCR_MOON, "PROPAGATION > MOON / EME"); shot("91_moon"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_PROP_MENU, "MOON BACK");
      // index cards
      tapTile(1, HAM_Y0); run(4000); tap(100, 90); check(screen == SCR_PROP_INFO && propInfoSel == PI_SFI && propInfoRowFor(PI_SFI, propSfi) == 2, "INDICES: tap SFI -> its card; 148 falls in the 120-150 row"); shot("92_info_sfi");
      tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM_PROP, "card BACK -> INDICES"); tap(350, 90); check(propInfoSel == PI_KP && propInfoRowFor(PI_KP, 5.3f) == 3, "tap Kp -> card; 5.3 is a G1-G2 storm"); shot("93_info_kp"); showScreen(SCR_HAM_PROP);
      tap(100, 152); check(propInfoSel == PI_WIND && screen == SCR_PROP_INFO, "tap WIND"); showScreen(SCR_HAM_PROP); tap(250, 152); check(propInfoSel == PI_BZ && propInfoRowFor(PI_BZ, -12) == 3 && propInfoRowFor(PI_BZ, 3) == 0 && propInfoRowFor(PI_BZ, NAN) == -1, "tap Bz; -12 nT is strongly south, +3 is north"); shot("94_info_bz"); showScreen(SCR_HAM_PROP); tap(420, 152); check(propInfoSel == PI_BT, "tap Bt");
      showScreen(SCR_HAM_PROP); tap(PRB_UPD_X + 60, MB_Y + 30); check(screen == SCR_HAM_PROP, "UPDATE still works"); tap(240, 300); check(screen == SCR_HAM_PROP, "the band table is not a card");
      // ALL VIEW
      showScreen(SCR_HAM); run(500); propTriedUnix = 0; auroraTriedUnix = 0; openTriedUnix = 0; vhfWxTriedUnix = 0; const int s0 = sim::swpcReq, a0 = sim::auroraReq, o0 = sim::openReq, w0 = sim::wxReq, p0 = sim::pskrConnects;
      showScreen(SCR_PROP_MENU); tapTile(0, HAM_Y0); check(screen == SCR_PROP_ALL, "PROPAGATION > ALL VIEW"); run(12000);
      check(sim::swpcReq > s0 && sim::auroraReq > a0 && sim::openReq > o0 && sim::wxReq > w0 && sim::pskrConnects > p0 && vhfState == VHF_ONLINE, "ALL VIEW fetches what its panels show: indices, aurora, openings, tropo forecast, PSK Reporter"); shot("95_all_view");
      { const int s1 = sim::swpcReq, a1 = sim::auroraReq, w1 = sim::wxReq; run(120000); check(sim::swpcReq == s1 && sim::auroraReq == a1 && sim::wxReq == w1, "and not again while the data is fresh (same intervals as the pages)"); }
      static const int16_t T[6] = {SCR_HAM_PROP, SCR_HAM_PROP, SCR_HAM_VHFDX, SCR_HAM_OPEN, SCR_HAM_AURORA, SCR_MOON}; bool okT = true; for (int i = 0; i < 6; i++) { showScreen(SCR_PROP_ALL); tap(PA_X0 + (i % 2) * PA_DX + 100, PA_Y0 + (i / 2) * PA_DY + 50); if (screen != T[i]) okT = false; } check(okT, "each panel opens its own page");
      showScreen(SCR_PROP_ALL); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_PROP_MENU, "ALL VIEW BACK"); run(1000); check(!sim::pskrConn || vhfAlert, "leaving ALL VIEW closes the PSK Reporter connection (alert off)"); setMode(MODE_HOME); run(300); }

    // ===== v5.24: tile menus (SETTINGS, mode menus) =====
    { setMode(MODE_HOME); showScreen(SCR_COMMON); shot("87_settings_tiles");
      tap(CBTN_INFO_X + 60, CBTN_Y + 30); check(screen == SCR_SYSINFO, "v5.49: SETTINGS: SYS INFO is the left button"); showScreen(SCR_COMMON);
      tapTile(5, HAM_Y0); tap(XSET_THEME_X + 60, SET_BACK_Y + 30); check(screen == SCR_THEME, "v5.49: SETTINGS > DISPLAY > THEME & CYCLE opens the theme page"); showScreen(SCR_COMMON);
      tapTile(5, HAM_Y0); check(screen == SCR_SCREEN_LED, "SETTINGS: DISPLAY (SCREEN/LED) tile"); showScreen(SCR_COMMON);
      tapTile(6, HAM_Y0); check(screen == SCR_SOUND, "SETTINGS: SOUND tile"); showScreen(SCR_COMMON);
      { const int u0 = unitPreset(); tapTile(3, HAM_Y0); check(screen == SCR_COMMON && unitPreset() == (u0 + 1) % UNIT_PRESETS, "SETTINGS: UNITS changes in place"); while (unitPreset() != u0) tapTile(3, HAM_Y0); }
      tap(CBTN_RST_X + 60, CBTN_Y + 30); check(screen == SCR_RESET, "SETTINGS: RESET button"); showScreen(SCR_COMMON); tap(CBTN_BACK_X + 60, CBTN_Y + 30); check(screen == SCR_HOME, "SETTINGS: BACK button");
      setMode(MODE_APRS); run(500); showScreen(SCR_MENU); shot("88_aprs_menu_tiles"); tap(hamTileX(5) + HAM_W / 2, MT_Y0 + HAM_DY + 50); check(screen == SCR_MENU, "an empty tile does nothing");
      tapMenu(2); check(screen == SCR_MESSAGES, "APRS menu: MESSAGES tile"); showScreen(SCR_MENU); tapMenu(5); check(screen == SCR_APRS, "APRS menu: BACK button returns to the map");
      setMode(MODE_RADAR); run(500); showScreen(SCR_MENU); shot("89_radar_menu_tiles"); tapMenu(2); check(screen == SCR_METAR_LIST, "radar menu: AIRPORT WX tile"); setMode(MODE_HOME); run(300); }

    // ===== v5.23: colour themes and auto page cycle =====
    { setMode(MODE_HOME); showScreen(SCR_COMMON); showScreen(SCR_SCREEN_LED); shot("79_screen_led"); tap(XSET_BACK_X + 190, SET_BACK_Y + 30); check(screen == SCR_COMMON, "SCREEN & LED: BACK (now on the left) still works where it was tapped before");
      showScreen(SCR_SCREEN_LED); tap(XSET_THEME_X + 100, SET_BACK_Y + 30); check(screen == SCR_THEME && themeSel == THEME_GREEN && uiTheme == THEME_GREEN && cycIdx == 0, "SCREEN & LED > THEME & CYCLE; defaults: GREEN, cycle off"); shot("80_theme_green");
      const uint16_t g0 = greenBright, w0 = TFT_WHITE, y0 = TFT_YELLOW; check(w0 == 0xFFFF && y0 == 0xFFE0 && uiRgb(255, 90, 90) == lcd.color565(255, 90, 90), "GREEN theme: every colour is exactly as before");
      tap(240, SET_Y0 + 20); check(themeSel == THEME_AMBER && uiTheme == THEME_AMBER && sim::nvs["airradar/theme"] == "1", "tap: AMBER, stored"); { const uint16_t a = greenBright; check(((a >> 11) & 31) == 31 && ((a >> 5) & 63) > 30 && ((a >> 5) & 63) < 45 && (a & 31) == 0, "AMBER: the main colour is amber"); } shot("81_theme_amber");
      tap(240, SET_Y0 + 20); check(themeSel == THEME_RED && uiTheme == THEME_RED, "tap: RED (NIGHT)");
      { const uint16_t r = greenBright, w = TFT_WHITE, y = TFT_YELLOW, al = uiRgb(255, 90, 90), dim = greenDim; auto G = [](uint16_t c) { return (c >> 5) & 63; }; auto B = [](uint16_t c) { return c & 31; }; auto R = [](uint16_t c) { return (c >> 11) & 31; };
        check(R(r) == 31 && G(r) < 6 && B(r) == 0 && r != g0, "RED: the main colour is pure red"); check(R(dim) > 8 && R(dim) < 14 && G(dim) < 3, "RED: dim text keeps its brightness step");
        check(R(w) == 31 && G(w) < 26 && B(w) < 12 && R(y) == 31 && G(y) < 26 && B(y) == 0 && w != r && y != r && y != w && al != r, "RED: white, yellow and alarm colours stay red-toned but distinct from normal text");
        int bright = 0; for (int yy = 0; yy < 480; yy += 3) for (int xx = 0; xx < 480; xx += 3) { const uint16_t c = lcd.readPixel(xx, yy); if (G(c) > 30 || B(c) > 14) bright++; } check(bright == 0, "RED: no green, blue or white pixel is left on the settings page"); } shot("82_theme_red");
      setMode(MODE_RADAR); run(4000); { int bright = 0; for (int yy = 0; yy < 480; yy += 2) for (int xx = 0; xx < 480; xx += 2) { const uint16_t c = lcd.readPixel(xx, yy); if (((c >> 5) & 63) > 30 || (c & 31) > 14) bright++; } check(bright == 0, "RED: the radar (palette canvas) is red too"); } shot("83_radar_red");
      setMode(MODE_HOME); showScreen(SCR_HAM_PROP); run(500); shot("84_prop_red"); showScreen(SCR_THEME);
      // AUTO NIGHT follows the sun at the home location
      tap(240, SET_Y0 + 20); check(themeSel == THEME_AUTO, "tap: AUTO NIGHT");
      { uint32_t rise = 0, set = 0; const uint32_t u = (uint32_t)sim_time(nullptr); check(sunRiseSet((double)u, homeLat, homeLon, rise, set), "(sunrise and sunset known)"); const bool day = u >= rise && u < set; check(uiTheme == (day ? THEME_GREEN : THEME_RED), "AUTO NIGHT: theme matches day or night right now");
        const long long toNoon = (long long)((rise + set) / 2) - (long long)u, toNight = (long long)set + 3600 - (long long)u; const unsigned long long us0 = sim::us;
        sim::us = us0 + toNoon * 1000000ll; if (toNoon < 0) sim::us += 86400ull * 1000000ull; run(21000); check(uiTheme == THEME_GREEN, "AUTO NIGHT: at local noon the theme is GREEN");
        sim::us = us0 + toNight * 1000000ll; if (toNight < 0) sim::us += 86400ull * 1000000ull; run(21000); check(uiTheme == THEME_RED && greenBright != g0, "AUTO NIGHT: an hour after sunset the theme turns RED and the page is redrawn by itself"); sim::us = us0 > sim::us ? us0 : sim::us; }
      tap(240, SET_Y0 + 20); check(themeSel == THEME_GREEN && uiTheme == THEME_GREEN && greenBright == g0 && TFT_WHITE == 0xFFFF, "tap: back to GREEN, colours restored");
      // auto cycle
      tap(240, SET_Y0 + SET_DY + 20); check(cycIdx == 1 && sim::nvs["airradar/acyc"] == "1", "AUTO CYCLE: EVERY 15 S, stored"); check(cycMask == 0x0F, "default pages: CLOCK, PROP, VHF DX, DXC");
      tap(20 + 2 * TH_BTN_DX + 50, TH_GRID_Y + 20); tap(20 + 3 * TH_BTN_DX + 50, TH_GRID_Y + 20); tap(20 + 0 * TH_BTN_DX + 50, TH_GRID_Y + TH_BTN_DY + 20); check(cycMask == 0x13 && sim::nvs["airradar/acmsk"] == "19", "page buttons toggle: now CLOCK, PROP, RADAR"); shot("85_theme_cycle");
      run(140000); check(screen == SCR_THEME, "on a settings page the cycle never takes over");
      setMode(MODE_HOME); lastActivityMs = millis(); run(60000); check(screen == SCR_HOME, "after a touch the cycle waits 2 minutes"); run(75000); check(screen == SCR_HAM_CLOCK && appMode == MODE_HOME, "then it starts: CLOCK");
      run(15500); check(screen == SCR_PROP_ALL, "15 s later: PROPAGATION (the ALL VIEW page, v5.25)"); run(15500); check(screen == SCR_RADAR && appMode == MODE_RADAR, "then RADAR (mode switched)"); run(15500); check(screen == SCR_HAM_CLOCK && appMode == MODE_HOME, "and round again to CLOCK");
      tap(240, 200); { const int sc = screen; run(60000); check(screen == sc, "a touch pauses the cycle"); } showScreen(SCR_KEYBOARD); run(200000); check(screen == SCR_KEYBOARD, "never away from the keyboard"); 
      setMode(MODE_DMR); run(200000); check(appMode == MODE_DMR, "never away from DMR"); setMode(MODE_HOME);
      showScreen(SCR_THEME); tap(240, SET_Y0 + SET_DY + 20); tap(240, SET_Y0 + SET_DY + 20); tap(240, SET_Y0 + SET_DY + 20); check(cycIdx == 0, "AUTO CYCLE: 30 S, 60 S, OFF"); cycMask = 0x0F; themeSave(); setMode(MODE_HOME); run(200000); check(screen == SCR_HOME, "cycle off: HOME stays"); }
  }
  { // v5.16: logbook file from v5.15 (56-byte records) is read and converted
    qsoLoad(); const int n0 = qsoCount; const std::string keep = sim::files["/qso.dat"]; char err[64];
    qsoAdd("TA2OLD", 7.074, 7, "-10", "-12", "old", err, sizeof err); qsoAdd("TA3OLD", 14.2, 1, "59", "57", "", err, sizeof err);
    std::string old; QsoHead h = {QSO_MAGIC, QSO_V1_SIZE, (uint16_t)qsoCount}; old.append((const char*)&h, sizeof h); for (int i = 0; i < qsoCount; i++) old.append((const char*)&qsoLog[i], QSO_V1_SIZE);
    sim::files["/qso.dat"] = old; qsoLoaded = false; qsoDirty = false; qsoLoad();
    check(qsoCount == n0 + 2 && !strcmp(qsoLog[n0].call, "TA2OLD") && !strcmp(qsoLog[n0 + 1].note, "") && qsoLog[n0].mode == 7 && qsoLog[n0].mySrc == 0 && !qsoLog[n0].myGrid[0] && qsoDirty, "v5.16: a v5.15 logbook is loaded (my position unknown) and marked for saving in the new format");
    char ad[700]; qsoAdif(n0, ad, sizeof ad); char g[8]; maidenhead(homeLat, homeLon, g); char w[32]; snprintf(w, sizeof w, "<MY_GRIDSQUARE:%d>%s", (int)strlen(g), g); check(strstr(ad, w) && !strstr(ad, "MY_LAT"), "old records: ADIF gives today's locator as before, no MY_LAT");
    qsoSave(); check(sim::files["/qso.dat"].size() == FS_CRC_HEADER_SIZE + sizeof(Qso) * (size_t)qsoCount, "saved in the new record size");
    sim::files["/qso.dat"] = keep; qsoLoaded = false; qsoLoad(); qsoDirty = false; check(qsoCount == n0, "(logbook restored)");
    // v5.20.1: power cut between removing the old file and renaming the new one -> the finished .tmp is used
    sim::files["/qso.dat.tmp"] = sim::files["/qso.dat"]; sim::files.erase("/qso.dat"); qsoLoaded = false; qsoLoad(); check(qsoCount == n0 && sim::files.count("/qso.dat") && !sim::files.count("/qso.dat.tmp"), "v5.20.1: a save cut off before the rename is recovered from /qso.dat.tmp");
    { std::string bad = sim::files["/qso.dat"]; bad[FS_CRC_HEADER_SIZE + 3] ^= 0x55; sim::files["/qso.dat"] = bad; qsoLoaded = false; qsoLoad(); char e2[64];
      check(qsoCount == 0 && sim::files.count("/qso.bad") && sim::files["/qso.bad"] == bad && !sim::files.count("/qso.dat"), "v5.20.1: a logbook with a bad checksum is kept aside as /qso.bad, not overwritten");
      sim::files["/qso.dat"] = keep; sim::files.erase("/qso.bad"); qsoLoaded = false; qsoLoad(); qsoDirty = false; check(qsoCount == n0, "(logbook restored again)"); (void)e2; }
  }
  { // v5.18: SSTV receiver, synthesised signals (VIS + picture), slightly off sample clock and some noise
    auto pat = [](int x, int y, int ch) -> int {       // ch 0 R, 1 G, 2 B; top half colour bars, bottom half a grey ramp
      static const uint8_t bars[8][3] = {{255,255,255},{255,255,0},{0,255,255},{0,255,0},{255,0,255},{255,0,0},{0,0,255},{0,0,0}};
      if (y < 120) return bars[(x / 40) & 7][ch];
      return x * 255 / 319; };
    struct Synth { std::vector<int16_t> a; double ph = 0, fs = 16016.0, acc = 0; uint32_t rnd = 1; int nz = 400;
      void tone(double hz, double ms) { acc += ms * fs / 1000.0; while (acc >= 1.0) { acc -= 1.0; ph += 2 * M_PI * hz / fs; rnd = rnd * 1103515245u + 12345u; a.push_back((int16_t)(sin(ph) * 3000 + (int)((rnd >> 16) % (2 * nz + 1)) - nz)); } }
      void pix(int v, double ms) { tone(1500 + v * 800.0 / 255.0, ms); } };
    auto vis = [](Synth& z, int code) { z.tone(1900, 300); z.tone(1200, 10); z.tone(1900, 300); z.tone(1200, 30); int ones = 0; for (int b = 0; b < 7; b++) { const int bit = (code >> b) & 1; ones += bit; z.tone(bit ? 1100 : 1300, 30); } z.tone((ones & 1) ? 1100 : 1300, 30); z.tone(1200, 30); };
    auto yuv = [&](int x, int y, int k) { const double R = pat(x, y, 0), G = pat(x, y, 1), B = pat(x, y, 2), Y = 0.299 * R + 0.587 * G + 0.114 * B; return (int)lround(k == 0 ? Y : k == 1 ? 128 + 0.713 * (R - Y) : 128 + 0.564 * (B - Y)); };
    auto scanRgb = [&](Synth& z, int y, int ch, double ms, int w) { for (int x = 0; x < w; x++) z.pix(pat(x * 320 / w, y, ch), ms / w); };
    auto scanYuv = [&](Synth& z, int y, int k, double ms, int w) { for (int x = 0; x < w; x++) z.pix(yuv(x * 320 / w, y, k), ms / w); };
    auto build = [&](int mi, int nz = 400) { Synth z; z.nz = nz; z.tone(0, 500); vis(z, SSTV_MODE[mi].vis); const SstvMode& m = SSTV_MODE[mi];
      if (m.fam == SSTV_SCOTTIE) z.tone(1200, 9);
      for (int L = 0; L < m.lines; L++) {
        const int y = m.fam == SSTV_PD ? (m.outH == 2 * m.lines ? 2 * L : L) : L;
        const int w = (m.fam == SSTV_PD && m.outH != 2 * m.lines) ? 640 : 320;
        const int ys = (m.fam == SSTV_PD && m.outH != 2 * m.lines) ? y : y;
        switch (m.fam) {
          case SSTV_MARTIN: z.tone(1200, m.syncMs); z.tone(1500, m.porchMs); scanRgb(z, y, 1, m.scanMs, 320); z.tone(1500, m.sepMs); scanRgb(z, y, 2, m.scanMs, 320); z.tone(1500, m.sepMs); scanRgb(z, y, 0, m.scanMs, 320); z.tone(1500, m.sepMs); break;
          case SSTV_SCOTTIE: z.tone(1500, 1.5); scanRgb(z, y, 1, m.scanMs, 320); z.tone(1500, 1.5); scanRgb(z, y, 2, m.scanMs, 320); z.tone(1200, 9); z.tone(1500, 1.5); scanRgb(z, y, 0, m.scanMs, 320); break;
          case SSTV_ROBOT36: z.tone(1200, 9); z.tone(1500, 3); scanYuv(z, y, 0, 88, 320); z.tone((L & 1) ? 2300 : 1500, 4.5); z.tone(1900, 1.5); scanYuv(z, y, (L & 1) ? 2 : 1, 44, 160); break;
          case SSTV_ROBOT72: z.tone(1200, 9); z.tone(1500, 3); scanYuv(z, y, 0, 138, 320); z.tone(1500, 4.5); z.tone(1900, 1.5); scanYuv(z, y, 1, 69, 160); z.tone(2300, 4.5); z.tone(1900, 1.5); scanYuv(z, y, 2, 69, 160); break;
          default: { z.tone(1200, 20); z.tone(1500, 2.08); const int y2 = m.outH == 2 * m.lines ? y + 1 : ys;
            scanYuv(z, ys, 0, m.scanMs, w); scanYuv(z, ys, 1, m.scanMs, w); scanYuv(z, ys, 2, m.scanMs, w); scanYuv(z, y2, 0, m.scanMs, w); break; }
        } }
      z.tone(0, 1500); return z.a; };
    auto feed = [&](const std::vector<int16_t>& a) { for (size_t i = 0; i + 320 <= a.size(); i += 320) { micProcess(&a[i], 320); if ((i / 320) % 25 == 0) sstvService(millis()); } for (int k = 0; k < 20; k++) sstvService(millis()); };
    auto err = [&](int rows, int& bad) { double e = 0; int n = 0; bad = 0; for (int y = 4; y < rows - 2; y += 3) { if (y > 112 && y < 128) continue; for (int x = 0; x < 320; x++) { if (y < 120 && (x % 40 < 5 || x % 40 > 34)) continue; if (y >= 120 && (x < 6 || x > 313)) continue; const uint16_t px = sstvImg[y * SSTV_W + x];
        const int R = (px >> 11) << 3, G = ((px >> 5) & 63) << 2, B = (px & 31) << 3; const int d = (abs(R - pat(x, y, 0)) + abs(G - pat(x, y, 1)) + abs(B - pat(x, y, 2))) / 3; e += d; n++; if (d > 60) bad++; } } return n ? e / n : 999.0; };
    setMode(MODE_HOME); showScreen(SCR_HAM); tapHam(5); check(screen == SCR_HAM_TOOLS, "(TOOLS)"); shot("93_tools_sstv"); tapHamTile(TL_SSTV);
    check(screen == SCR_HAM_SSTV && sstvOn && micOn && sstvFreq && sstvImg && sstvState == SST_HUNT, "v5.18: HAM TOOLS > SSTV listens on the microphone"); shot("94_sstv_listen");
    const int modes[6] = {0, 2, 5, 6, 8, 7};
    for (int q = 0; q < 6; q++) { const int mi = modes[q]; const SstvMode& m = SSTV_MODE[mi]; const int g0 = sstvItemN;
      const std::vector<int16_t> a = build(mi); feed(a); int bad = 0; const double e = err(m.outH, bad);
      char what[120]; snprintf(what, sizeof what, "%s: VIS %d read, %d rows, mean error %.1f / 255, sync %d of %d lines", m.name, m.vis, sstvRows, e, sstvSyncHit, sstvSyncHit + sstvSyncMiss); printf("  %s, bad %d\n", what, bad);
      check(sstvState == SST_DONE && sstvMode == mi && sstvRows == m.outH && e < 18.0 && sstvSyncHit >= m.lines * 9 / 10, what);
      { const SstvItem& it = sstvItems[sstvItemN - 1]; char p[32]; sstvPath(p, sizeof p, it.id, "565"); char p2[32]; sstvPath(p2, sizeof p2, it.id, "th");
        check((sstvItemN == g0 + 1 || sstvItemN == SSTV_KEEP) && it.kind == SSTV_K_RX && it.mode == mi && it.rows == m.outH && sim::files[p].size() == 640u * m.outH && sim::files[p2].size() == 80u * 64u * 2u, "v5.19: picture stored in the gallery (picture and thumbnail)"); }
      if (q == 0) shot("95_sstv_martin"); if (q == 2) shot("96_sstv_robot36"); if (q == 4) shot("97_sstv_pd120"); }
    { const std::vector<int16_t> a = build(5, 3000); feed(a); int bad = 0; const double e = err(240, bad); char what[100]; snprintf(what, sizeof what, "ROBOT 36 in heavy noise (noise as strong as the tone): mean error %.1f / 255", e); printf("  %s, sync %d, bad %d\n", what, sstvSyncHit, bad); check(sstvState == SST_DONE && sstvRows == 240 && e < 45.0 && sstvSyncHit >= 216, what); shot("96b_sstv_noisy"); }
    { Synth z; z.tone(0, 300); vis(z, 33); z.tone(1500, 500); feed(z.a); check(sstvState == SST_HUNT && sstvLastVis == 33 && strstr(sstvNote, "not supported"), "an unknown VIS code is reported, nothing decoded"); shot("98_sstv_unknown"); }
    { Synth z; z.tone(0, 300); vis(z, 44); for (int k = 0; k < 30; k++) { z.tone(1200, 4.862); z.tone(1500, 440); } z.tone(0, 7000); feed(z.a); check(sstvState == SST_HUNT && strstr(sstvNote, "signal lost"), "signal gone for 5 s: the picture is closed, partial picture kept"); }
    tap(SP3_DOP_X + 60, SATB_Y + 30); check(sstvState == SST_HUNT && sstvRows == 0, "RESTART clears the picture");
    { // v5.19: transmitter -> own receiver (loopback), every TX mode
      check(SSTV_TX_MODES == 10, "v5.20: all 10 modes can be sent");
      for (int q = 0; q < SSTV_TX_MODES; q++) {
        const int mi = SSTV_TX_MODE[q]; sstvTxSel = -2; sstvTxId = 0; check(sstvTxPrepare(false), "(prepare)"); sstvTxAmp = 6000; sstvTxBegin(mi);
        std::vector<int16_t> a(8000, 0); int16_t buf[320]; int n; while ((n = sstvTxFill(buf, 320)) > 0) a.insert(a.end(), buf, buf + n); a.insert(a.end(), 24000, 0);
        const double secs = a.size() / 16000.0 - 2.0; const int ga = sstvItemN; (void)ga;
        feed(a); const SstvMode& m = SSTV_MODE[mi]; double e = 0; int cnt = 0;
        for (int y = 4; y < m.outH - 4; y += 3) { const int sy = m.outH == 256 ? y : y * SSTV_H / m.outH; if (sy > 122 && sy < 134) continue; for (int x = 6; x < 314; x++) { if (sy < 128 && (x % 40 < 5 || x % 40 > 34)) continue; const uint16_t a1 = sstvImg[y * SSTV_W + x], b1 = sstvTxImg[sy * SSTV_W + x];
            e += (abs((a1 >> 11) - (b1 >> 11)) * 8 + abs(((a1 >> 5) & 63) - ((b1 >> 5) & 63)) * 4 + abs((a1 & 31) - (b1 & 31)) * 8) / 3.0; cnt++; } }
        e /= cnt; char what[120]; snprintf(what, sizeof what, "sent %s (%.0f s, %.0f s expected) is read back by our receiver: mean error %.1f / 255", m.name, secs, sstvTxSeconds(mi), e); printf("  %s\n", what);
        check(sstvState == SST_DONE && sstvMode == mi && sstvRows == m.outH && e < 14.0 && fabs(secs - sstvTxSeconds(mi)) < 0.6, what); }
      { int white = 0, black = 0; sstvTxSel = -2; sstvTxId = 1; sstvTxPrepare(true); for (int y = SSTV_H - 30; y < SSTV_H; y++) for (int x = 0; x < SSTV_W; x++) { const uint16_t v = sstvTxImg[y * SSTV_W + x]; if (v == 0xFFFF) white++; if (v == 0) black++; }
        check(white > 300 && black > 300, "ID ON: callsign and locator written in white with a black edge at the bottom"); }
      { int yellow = 0; sstvTxSel = -1; sstvTxPrepare(true); for (int i = 0; i < SSTV_W * 100; i++) if ((sstvTxImg[i] >> 11) > 28 && ((sstvTxImg[i] >> 5) & 63) > 45 && (sstvTxImg[i] & 31) < 6) yellow++; check(yellow > 1000, "CQ card: a big yellow CQ"); }
    }
    { // v5.19: gallery, view, send page
      showScreen(SCR_HAM_SSTV); tap(SSTV_TAB_X[1] + 60, SSTV_TAB_Y + 15); check(screen == SCR_SSTV_GAL && !sstvOn, "GALLERY tab (receiver off)"); shot("99_sstv_gallery");
      const int n0 = sstvItemN; tap(SG_X0 + 50, SG_Y0 + 30); check(screen == SCR_SSTV_VIEW && sstvViewIdx == n0 - 1, "tap the first thumbnail: the newest picture"); shot("99b_sstv_view");
      const uint32_t vid = sstvItems[sstvViewIdx].id; tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SSTV_SEND && sstvTxSel == (int32_t)vid, "SEND: the picture goes to the SEND page"); shot("99c_sstv_send");
      const uint8_t m0 = sstvTxModeIdx; tap(SS_X[0] + 50, SS_ROW_Y + 20); check(sstvTxModeIdx == (m0 + 1) % SSTV_TX_MODES && sim::nvs["airradar/sstm"] == std::to_string(sstvTxModeIdx), "MODE cycles and is stored");
      tap(SS_X[1] + 50, SS_ROW_Y + 20); check(sstvTxOut == 1 && sim::nvs["airradar/ssto"] == "1", "OUTPUT: CABLE"); tap(SS_X[2] + 50, SS_ROW_Y + 20); check(sim::nvs["airradar/sstl"] == std::to_string(sstvTxLevel), "LEVEL stored");
      tap(SS_X[1] + 50, SS_ROW_Y + 20); check(sstvTxOut == 0, "OUTPUT: SPEAKER");
      tap(SP3_BACK_X + 60, SATB_Y + 30); check(sstvTxSel == -1, "picture button: CQ card"); tap(SP3_BACK_X + 60, SATB_Y + 30); check(sstvTxSel == -2, "test bars"); tap(SP3_BACK_X + 60, SATB_Y + 30); check(sstvTxSel == (int32_t)vid, "and back to the chosen picture");
      while (sstvTxModeIdx != 0) tap(SS_X[0] + 50, SS_ROW_Y + 20); if (!cfgCall[0]) strcpy(cfgCall, "TA6SST");
      tap(SP3_DOP_X + 60, SATB_Y + 30); check(sstvTxCountMs != 0 && !sstvTxOn, "START: 3 s countdown for VOX / PTT"); shot("99d_sstv_countdown"); tap(SP3_DOP_X + 60, SATB_Y + 30); check(sstvTxCountMs == 0 && !sstvTxOn, "STOP during the countdown");
      tap(SP3_DOP_X + 60, SATB_Y + 30); run(3300); check(sstvTxOn, "after 3 s it sends"); { int16_t b[320]; for (int k = 0; k < 300; k++) sstvTxFill(b, 320); } run(600); shot("99e_sstv_sending");
      { int16_t b[320]; while (sstvTxFill(b, 320) > 0) {} sstvTxOn = false; sstvTxEnded = true; } run(400);
      { const int i = sstvGalFind(vid); check(!sstvTxOn && i >= 0 && sstvItems[i].sent == 1 && sstvItems[i].mode == SSTV_TX_MODE[0], "after sending: the picture is marked sent once, with the mode"); }
      tap(SP3_DOP_X + 60, SATB_Y + 30); run(3300); check(sstvTxOn, "(sending again)"); showScreen(SCR_HAM_TOOLS); run(300); check(!sstvTxOn && sstvTxCountMs == 0, "leaving the SSTV pages stops sending");
      showScreen(SCR_SSTV_GAL); tap(SG_X0 + 50, SG_Y0 + 30); const int before = sstvItemN; const uint32_t did = sstvItems[sstvViewIdx].id; char p[32]; sstvPath(p, sizeof p, did, "565");
      tap(SP3_DOP_X + 60, SATB_Y + 30); check(sstvItemN == before, "DELETE asks first"); tap(SP3_DOP_X + 60, SATB_Y + 30); check(sstvItemN == before - 1 && sstvGalFind(did) < 0 && !sim::files.count(p) && screen == SCR_SSTV_GAL, "second tap deletes picture and files");
      { static uint16_t img[SSTV_W * SSTV_H]; for (int i = 0; i < SSTV_W * SSTV_H; i++) img[i] = (uint16_t)i; for (int k = 0; k < 14; k++) sstvGalAdd(SSTV_K_RX, 5, 240, "ROBOT 36", img); int rx = 0; for (int i = 0; i < sstvItemN; i++) if (sstvItems[i].kind == SSTV_K_RX) rx++; check(rx == SSTV_KEEP, "at most 12 received pictures are kept (oldest go first)"); }
      sstvGalLoaded = false; const int nn = sstvItemN; sstvGalLoad(); check(sstvItemN == nn, "the gallery index is read back");
    }
    { // v5.19: web panel SSTV
      auto http = [](const std::string& req) { sim::webOut.clear(); sim::webIn = req; sim::webPending = true; run(300); return sim::webOut; };
      auto bodyOf = [](const std::string& r) { const size_t k = r.find("\r\n\r\n"); return k == std::string::npos ? std::string() : r.substr(k + 4); };
      showScreen(SCR_WEB); check(webStart(), "(web panel on)"); std::string r = http("POST /api/login HTTP/1.1\r\nContent-Length: 6\r\n\r\n" + std::string(webPin)); const std::string tk = webToken;
      auto get = [&](const std::string& path) { return http("GET " + path + " HTTP/1.1\r\nX-Token: " + tk + "\r\n\r\n"); };
      auto post = [&](const std::string& path, const std::string& b) { return http("POST " + path + " HTTP/1.1\r\nContent-Length: " + std::to_string(b.size()) + "\r\nX-Token: " + tk + "\r\n\r\n" + b); };
      r = get("/"); check(r.find("SSTV PICTURES") != std::string::npos && r.find("ssUp()") != std::string::npos, "the page has the SSTV section");
      r = get("/api/sstv/list"); check(r.find("\"ok\":true") != std::string::npos && r.find("\"modes\":[\"ROBOT 36\"") != std::string::npos && r.find("\"rx\":true") != std::string::npos, "list: modes and pictures");
      const uint32_t rid = sstvItems[sstvItemN - 1].id; r = get("/api/sstv/bmp?t=" + tk + "&id=" + std::to_string(rid) + "&th=1"); { const std::string b = bodyOf(r); check(b.size() == 54u + 80u * 64u * 3u && b[0] == 'B' && b[1] == 'M', "thumbnail as BMP (an <img> passes the token in the address)"); }
      r = get("/api/sstv.bmp?t=" + tk); { const std::string b = bodyOf(r); check(b.size() == 54u + 960u * 240u && r.find("attachment") != std::string::npos, "LAST SSTV PICTURE: the newest received one"); }
      std::string up(163840, 0); for (size_t i = 0; i < up.size(); i += 2) { up[i] = (char)0x1F; up[i + 1] = (char)0x00; }      // blue
      bool okp = true; for (size_t o = 0; o < up.size(); o += 8192) { r = post("/api/sstv/up?off=" + std::to_string(o), up.substr(o, 8192)); if (r.find("\"ok\":true") == std::string::npos) okp = false; }
      const int nb = sstvItemN; r = post("/api/sstv/up?done=1", "my QSL"); check(okp && r.find("\"ok\":true") != std::string::npos && sstvItemN == nb + 1 && sstvItems[sstvItemN - 1].kind == SSTV_K_USER && !strcmp(sstvItems[sstvItemN - 1].note, "my QSL"), "upload in 8 KB parts: a new picture to send");
      const uint32_t uid = sstvItems[sstvItemN - 1].id; { static uint16_t t2[SSTV_W * SSTV_H]; check(sstvGalRead(uid, t2) && t2[0] == 0x001F && t2[SSTV_W * SSTV_H - 1] == 0x001F, "uploaded pixels stored as sent"); }
      r = post("/api/sstv/up?done=1", "x"); check(r.find("incomplete") != std::string::npos, "done without parts is refused");
      r = post("/api/sstv/send?id=" + std::to_string(uid) + "&mode=5", ""); check(r.find("\"ok\":true") != std::string::npos && sstvTxFromWeb && sstvTxSel == (int32_t)uid && sstvTxModeIdx == 5 && !sstvTxOn && !sstvTxCountMs, "send request from the web: waits for START on the device, nothing is sent");
      r = post("/api/sstv/send?id=999999&mode=0", ""); check(r.find("bad picture") != std::string::npos, "unknown picture refused");
      showScreen(SCR_SSTV_SEND); shot("99f_sstv_webreq"); check(sstvTxFromWeb && !sstvTxOn, "the SEND page shows the request"); showScreen(SCR_WEB);
      r = post("/api/sstv/del?id=" + std::to_string(uid), ""); check(r.find("\"ok\":true") != std::string::npos && sstvGalFind(uid) < 0 && sstvTxSel == -1 && !sstvTxFromWeb, "delete from the web");
      showScreen(SCR_HOME); run(300);
    }
    showScreen(SCR_HAM_SSTV); tap(SP3_ALARM_X + 60, SATB_Y + 30); check(screen == SCR_HAM_TOOLS, "SSTV BACK -> TOOLS"); run(300); check(!sstvOn && !micOn, "leaving the page stops the microphone"); showScreen(SCR_HOME);
  }
  { // ---- 5.31: arkadaş uyarısı (74_arkadas.ino) ----
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    strcpy(cfgCall, "TA6SST"); sndVol = 3; sndQuiet = 0; sleepIdx = 0; setMode(MODE_APRS); run(500);
    check(friendN == 0 && friendAlert == FRA_SOUND, "friend alert: empty list, SOUND by default");
    showScreen(SCR_MENU); tapMenu(4); check(screen == SCR_APRS_NET && axView == AXV_HUB, "(NETWORK page)"); shot("101_network_friends_tile");
    tapTile(6, HAM_Y0); check(screen == SCR_APRS_FRIENDS, "NETWORK > FRIENDS (seventh tile)"); shot("102_friends_empty");
    tap(240, FR_Y0 + 10); check(screen == SCR_KEYBOARD && kbPurpose == KB_FRIEND, "an empty row opens the keyboard");
    typeText("x"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD, "a call sign that is too short is refused"); tapKeyCode(KEY_DEL);
    typeText("ta1abc"); tapKeyCode(KEY_OK); check(screen == SCR_APRS_FRIENDS && friendN == 1 && !strcmp(friends[0].call, "TA1ABC") && sim::nvs["airradar/frnd"] == "TA1ABC", "TA1ABC added (capitals) and stored");
    tap(240, FR_Y0 + FR_DY + 10); typeText("ta2xyz-9"); tapKeyCode(KEY_OK); check(friendN == 2 && sim::nvs["airradar/frnd"] == "TA1ABC,TA2XYZ-9", "TA2XYZ-9 added");
    tap(240, FR_Y0 + 2 * FR_DY + 10); typeText("TA1ABC"); tapKeyCode(KEY_OK); check(screen == SCR_KEYBOARD && friendN == 2, "the same call sign twice is refused"); tapKeyCode(KEY_CANCEL); check(screen == SCR_APRS_FRIENDS, "CANCEL: back on the page");
    check(friendMatch("TA1ABC") == 0 && friendMatch("TA1ABC-7") == 0 && friendMatch("ta1abc-15") == 0 && friendMatch("TA1ABCD") < 0 && friendMatch("TA2XYZ-9") == 1 && friendMatch("TA2XYZ") < 0 && friendMatch("TA2XYZ-7") < 0, "matching: without SSID every SSID, with SSID only that one");
    showScreen(SCR_HAM); run(300);
    { const size_t n0 = sim::serialLog.size(); audioTail = audioHead; const uint32_t a0 = audioHead;
      aprsHandleLine("TA1ABC-7>APRS,TA1DIG*,WIDE2-1,qAR,TA1IGT:!4102.00N/02900.00E>on the road", millis()); run(600);
      check(said(n0, "Arkadas uyarisi: TA1ABC-7 duyuldu") == 1 && audioHead != a0, "TA1ABC-7 heard: alert sound and a serial line");
      check(friendNew == 0 && friends[0].via == FR_VIA_GATE && !strcmp(friends[0].gate, "TA1IGT") && !strcmp(friends[0].heardAs, "TA1ABC-7") && friends[0].hasPos && fabsf(friends[0].lat - 41.0333f) < 0.001f, "recorded: heard as TA1ABC-7, by radio through the gate TA1IGT, with its position");
      int cy = 0; for (int y = 12; y < 22; y++) for (int x = 12; x < 120; x++) if (lcd.readPixel(x, y) == (uint16_t)TFT_CYAN) cy++; check(cy > 20, "titled page: FRIEND TA1ABC-7 in the corner"); shot("103_badge_friend");
      sim::us += 120ull * 1000000ull; aprsHandleLine("TA1ABC-7>APRS,TCPIP*,qAC,T2X:>still here", millis()); run(300); check(said(n0, "Arkadas uyarisi") == 1 && friends[0].via == FR_VIA_NET, "heard again two minutes later (over the internet): no second alert");
      showScreen(SCR_HOME); run(1200); shot("104_home_friend");
      setMode(MODE_APRS); run(3000); aprsDirty = true; run(2000); shot("105_map_friend");
      { const int si = aprsFindStation("TA1ABC-7"); int x, y, c = 0; check(si >= 0 && axMapXY(stations[si].lat, stations[si].lon, x, y), "(friend on the map)"); for (int yy = y - 16; yy <= y + 16; yy++) for (int xx = x - 16; xx <= x + 16; xx++) if (xx >= 0 && xx < 480 && yy >= 0 && yy < 480 && lcd.readPixel(xx, yy) == (uint16_t)TFT_CYAN) c++; check(c > 40, "map: a cyan ring around the friend"); }
      { char b[96]; check(friendMapNote(b, sizeof b) && strstr(b, "TA1ABC-7") && strstr(b, "km"), "map status line names the friend with distance and direction"); printf("  map note:%s\n", b); }
      showScreen(SCR_MENU); tapMenu(4); tapTile(6, HAM_Y0); run(300); check(screen == SCR_APRS_FRIENDS && friendNew < 0, "opening FRIENDS clears the corner note"); shot("106_friends_list");
      tap(100, FR_Y0 + 10); check(screen == SCR_STATION && !strcmp(selStation.name, "TA1ABC-7"), "tap a heard friend: the station page"); showScreen(SCR_APRS_FRIENDS); }
    { const size_t n0 = sim::serialLog.size(); aprsHandleLine("TA2XYZ-7>APRS,TCPIP*,qAC,T2X:!4000.00N/03000.00E>x", millis()); check(said(n0, "Arkadas uyarisi") == 0, "TA2XYZ-7 is not TA2XYZ-9: no alert");
      aprsHandleLine("TA6SST>APRS,TCPIP*,qAC,T2X:!4000.00N/03000.00E>x", millis()); check(said(n0, "Arkadas uyarisi") == 0, "(our own packet is never a friend)");
      friendLine("TA2XYZ-9>APRS,WIDE1-1:>heard here", true, true); check(said(n0, "Arkadas uyarisi: TA2XYZ-9 duyuldu") == 1 && friends[1].via == FR_VIA_RF, "heard by the RF DECODER: alert, marked as heard by this device"); run(300); showScreen(SCR_APRS_FRIENDS); shot("107_friends_rf"); }
    { const size_t n0 = sim::serialLog.size(); sim::us += 31ull * 60 * 1000000ull; run(300); aprsHandleLine("TA1ABC-9>APRS,TCPIP*,qAC,T2X:>back", millis()); check(said(n0, "Arkadas uyarisi: TA1ABC-9 duyuldu") == 1, "after 30 minutes of silence the same friend alerts again");
      check(friendNew == 0, "(note shown)"); sim::us += 11ull * 60 * 1000000ull; run(1500); check(friendNew < 0, "the corner note goes away by itself after 10 minutes"); }
    showScreen(SCR_APRS_FRIENDS); tap(FR_ALERT_X + 100, SATB_Y + 30); check(friendAlert == FRA_SILENT && sim::nvs["airradar/fral"] == "2", "ALERT: SILENT, stored"); shot("108_friends_silent");
    { const size_t n0 = sim::serialLog.size(); sim::us += 31ull * 60 * 1000000ull; audioTail = audioHead; const uint32_t a0 = audioHead; showScreen(SCR_HAM); aprsHandleLine("TA1ABC>APRS,TCPIP*,qAC,T2X:>silent", millis()); run(300);
      check(said(n0, "Arkadas uyarisi") == 1 && audioHead == a0 && friendNew == 0, "SILENT: shown in the corner, no sound"); }
    showScreen(SCR_APRS_FRIENDS); tap(FR_ALERT_X + 100, SATB_Y + 30); check(friendAlert == FRA_OFF, "ALERT: OFF");
    { const size_t n0 = sim::serialLog.size(); sim::us += 31ull * 60 * 1000000ull; aprsHandleLine("TA1ABC>APRS,TCPIP*,qAC,T2X:>off", millis()); check(said(n0, "Arkadas uyarisi") == 0 && friendNew < 0 && friends[0].unix > 0, "OFF: no alert, the list still notes the time"); }
    tap(FR_ALERT_X + 100, SATB_Y + 30); check(friendAlert == FRA_SOUND, "and SOUND again");
    { const int n = friendN; tap(FR_DEL_X + 20, FR_Y0 + FR_DY + 10); check(friendN == n - 1 && sim::nvs["airradar/frnd"] == "TA1ABC", "X removes a row and the change is stored"); }
    friendLoaded = false; friendLoad(); check(friendN == 1 && !strcmp(friends[0].call, "TA1ABC") && friendAlert == FRA_SOUND, "after a restart the list is read back");
    // web paneli: ayar, yedek, geri yükleme
    { auto http = [](const std::string& req) { sim::webOut.clear(); sim::webIn = req; sim::webPending = true; run(300); return sim::webOut; };
      auto bodyOf = [](const std::string& r) { const size_t k = r.find("\r\n\r\n"); return k == std::string::npos ? std::string() : r.substr(k + 4); };
      showScreen(SCR_WEB); check(webStart(), "(web panel on)"); http("POST /api/login HTTP/1.1\r\nContent-Length: 6\r\n\r\n" + std::string(webPin)); const std::string tk = webToken;
      auto get = [&](const std::string& path) { return http("GET " + path + " HTTP/1.1\r\nX-Token: " + tk + "\r\n\r\n"); };
      auto post = [&](const std::string& path, const std::string& b) { return http("POST " + path + " HTTP/1.1\r\nContent-Length: " + std::to_string(b.size()) + "\r\nX-Token: " + tk + "\r\n\r\n" + b); };
      std::string r = get("/"); check(r.find("APRS FRIEND ALERT") != std::string::npos, "the web page has the friend section");
      r = bodyOf(get("/api/config")); check(r.find("\"friends\":{\"alert\":1,\"calls\":[\"TA1ABC\",\"\"") != std::string::npos, "the settings carry the friend list");
      r = post("/api/config", "{\"friends\":{\"alert\":2,\"calls\":[\"ta3aaa\",\"TA4BBB-9\",\"\",\"ta3aaa\"]}}"); check(r.find("\"ok\":true") != std::string::npos && friendN == 2 && !strcmp(friends[0].call, "TA3AAA") && !strcmp(friends[1].call, "TA4BBB-9") && friendAlert == FRA_SILENT && sim::nvs["airradar/frnd"] == "TA3AAA,TA4BBB-9", "the list is set from the web (capitals, empty and repeated rows dropped)");
      r = post("/api/config", "{\"friends\":{\"calls\":[\"NOT A CALL\"]}}"); check(r.find("friend 1") != std::string::npos && friendN == 2, "a bad call sign is refused, nothing changes");
      r = post("/api/config", "{\"friends\":{\"alert\":7}}"); check(r.find("HTTP/1.1 400") != std::string::npos && friendAlert == FRA_SILENT, "an unknown alert value is refused");
      const std::string bk = bodyOf(get("/api/backup?t=" + tk)); check(bk.find("\"friends\"") != std::string::npos && bk.find("TA4BBB-9") != std::string::npos, "the backup holds the friend list");
      post("/api/config", "{\"friends\":{\"alert\":1,\"calls\":[]}}"); check(friendN == 0 && !sim::nvs.count("airradar/frnd"), "an empty list from the web clears it");
      r = post("/api/config", bk); check(r.find("\"ok\":true") != std::string::npos && friendN == 2 && friendAlert == FRA_SILENT, "posting the backup back restores the list");
      r = post("/api/config", "{\"callsign\":\"TA6SST\"}"); check(friendN == 2, "a settings file without the friend list leaves it as it is");
      friendSetAll(nullptr, 0, FRA_SOUND); check(friendN == 0, "(list cleared)"); webStop(); showScreen(SCR_HOME); }
    setMode(MODE_HOME); run(300); }
  { // ---- 5.32: hava durumu ve yıldırım uyarısı (76_hava.ino) ----
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    auto corner = [](uint16_t c) { int n = 0; for (int y = 12; y < 34; y++) for (int x = 12; x < 120; x++) if (lcd.readPixel(x, y) == c) n++; return n; };
    const uint64_t MIN = 60ull * 1000000ull;
    sndVol = 3; sndQuiet = 0; sleepIdx = 0; unitSpd = 1; setMode(MODE_HOME); run(300);
    check(fcAlert == FCA_OFF, "weather: storm alert OFF by default");
    sim::fcStormAt = -1; sim::fcCode = 200; sim::fcHail = false;
    showScreen(SCR_HAM_TOOLS); fcTriedUnix = 0; fcFetchedUnix = 0; fcHttp = 0;
    { const int r0 = sim::fcReq; sim::us += 40 * MIN; run(3000); check(sim::fcReq == r0, "no weather request while no page needs it and the alert is off"); }
    { char h0[40]; showScreen(SCR_PROP_MENU); run(500); check(!fcTileHint(h0, sizeof h0) && !strcmp(h0, "forecast, storm alert"), "PROPAGATION: WEATHER tile before any forecast"); shot("109_prop_weather_tile");
      const int r0 = sim::fcReq; showScreen(SCR_HAM_CLOCK); run(3000); tap(STN_WX_X + 40, 430); check(screen == SCR_FORECAST, "v5.49: STATION > WEATHER"); run(3000);
      check(sim::fcReq == r0 + 1 && sim::fcUrl.find("current=temperature_2m") != std::string::npos && sim::fcUrl.find("daily=weather_code") != std::string::npos && sim::fcUrl.find("timezone=auto") != std::string::npos && sim::fcUrl.find("latitude=") != std::string::npos, "the page asks Open-Meteo once for the forecast");
      check(fcFetchedUnix > 0 && fabsf(fcCur[0] - 12.4f) < 0.01f && fcCode == 3 && fcDn == 4 && fcHn >= 40 && fabsf(fcCur[3] - 1016.3f) < 0.1f, "parsed: now 12.4 C overcast, 1016 hPa, four days, two days of hours");
      const uint32_t u = (uint32_t)sim_time(nullptr); check(fcHt[0] <= u && u < fcHt[0] + 3600, "the hours start at the current hour");
      char h[40]; check(!fcTileHint(h, sizeof h) && !strcmp(h, "12 C, overcast"), "tile hint: 12 C, overcast"); printf("  tile:%s\n", h); }
    run(500); shot("110_weather");
    { const int r1 = sim::fcReq; run(120000); check(sim::fcReq == r1, "not asked again while the forecast is fresh"); sim::us += 31 * MIN; run(3000); check(sim::fcReq == r1 + 1, "after 30 minutes the page asks again"); }
    tap(SP3_BACK_X + 40, SATB_Y + 30); check(screen == SCR_HAM_CLOCK, "v5.49: BACK: STATION"); run(500); shot("109b_station_buttons");
    showScreen(SCR_FORECAST); sim::fcCode = 500; fcTriedUnix = 0; run(3000);
    check(fcHttp == 500 && fcFetchedUnix > 0 && fabsf(fcCur[0] - 12.4f) < 0.01f, "download error: noted, the last forecast is kept"); shot("111_weather_error");
    { sim::fcCode = 200; const int r2 = sim::fcReq; sim::us += 11 * MIN; run(3000); check(sim::fcReq == r2 + 1 && fcHttp == 0, "retried after 10 minutes"); }
    showScreen(SCR_HOME); run(1200); { char b[48]; check(!fcHomeText(b, sizeof b) && !strcmp(b, "12 C overcast"), "HOME status line: 12 C overcast"); } shot("112_home_weather");
    showScreen(SCR_HAM_CLOCK); run(3000); shot("113_clock_weather");
    tap(240, 398); check(screen == SCR_FORECAST, "STATION CLOCK: tapping the weather line opens the forecast"); run(3000);
    tap(SP3_BACK_X + 40, SATB_Y + 30); check(screen == SCR_HAM_CLOCK, "and BACK returns to the clock"); tap(240, 440); check(screen == SCR_HOME, "(clock BACK still goes HOME)");
    check(!strcmp(fcWindUnit(), "km/h") && fcWind(14.8f) == 15, "wind in km/h with the km / m / km/h units"); unitSpd = 0; check(!strcmp(fcWindUnit(), "kt") && fcWind(18.52f) == 10, "and in knots with the other units"); unitSpd = 1;
    // fırtına
    showScreen(SCR_FORECAST); run(3000); tap(FC_ALERT_X + 100, SATB_Y + 30); check(fcAlert == FCA_SOUND && sim::nvs["airradar/fcal"] == "1", "STORM ALERT: SOUND, stored");
    { const size_t n0 = sim::serialLog.size(); audioTail = audioHead; const uint32_t a0 = audioHead; sim::fcStormAt = 1; showScreen(SCR_HAM); sim::us += 31 * MIN; run(6000);
      check(said(n0, "Yildirim uyarisi: firtina") == 1 && audioHead != a0, "thunderstorm in the next hour: alert sound and a serial line");
      int m = -1; check(fcStormNow(&m) && m > 0 && m <= 60, "the storm is within the hour"); printf("  storm in %d min\n", m);
      check(corner((uint16_t)TFT_YELLOW) > 20, "titled page: STORM in the corner"); shot("114_badge_storm");
      char h[40]; check(fcTileHint(h, sizeof h) && !strcmp(h, "THUNDERSTORM NEAR"), "PROPAGATION tile: THUNDERSTORM NEAR");
      showScreen(SCR_FORECAST); run(500); shot("115_weather_storm");
      showScreen(SCR_HOME); run(1200); shot("116_home_storm");
      showScreen(SCR_HAM_CLOCK); run(500); shot("117_clock_storm");
      sim::us += 31 * MIN; run(6000); check(said(n0, "Yildirim uyarisi: firtina") == 1, "the same storm on the next forecast: no second alert");
      sim::fcStormAt = -1; sim::us += 31 * MIN; run(6000); check(!fcStormNow(nullptr) && fcStormArmed, "storm gone from the forecast: the alert is set again");
      sim::fcStormAt = 0; sim::fcHail = true; audioTail = audioHead; const uint32_t a1 = audioHead; sim::us += 31 * MIN; run(6000);
      check(said(n0, "Yildirim uyarisi: firtina simdi") == 1 && fcStormHail() && audioHead != a1, "a new storm (now, with hail): alerts again"); }
    { sim::fcStormAt = -1; sim::us += 31 * MIN; run(6000); showScreen(SCR_FORECAST); run(3000); tap(FC_ALERT_X + 100, SATB_Y + 30); check(fcAlert == FCA_SILENT && sim::nvs["airradar/fcal"] == "2", "STORM ALERT: SILENT");
      const size_t n0 = sim::serialLog.size(); audioTail = audioHead; const uint32_t a0 = audioHead; sim::fcStormAt = 1; sim::fcHail = false; showScreen(SCR_HAM); sim::us += 31 * MIN; run(6000);
      check(said(n0, "Yildirim uyarisi") == 1 && audioHead == a0 && corner((uint16_t)TFT_YELLOW) > 20, "SILENT: in the corner, no sound"); }
    { sim::fcStormAt = -1; sim::us += 31 * MIN; run(6000); showScreen(SCR_FORECAST); run(3000); tap(FC_ALERT_X + 100, SATB_Y + 30); check(fcAlert == FCA_OFF && sim::nvs["airradar/fcal"] == "0", "STORM ALERT: OFF");
      const size_t n0 = sim::serialLog.size(); sim::fcStormAt = 1; sim::us += 31 * MIN; run(6000); char b[16];
      check(said(n0, "Yildirim uyarisi") == 0 && !fcBadge(b, sizeof b) && fcStormNow(nullptr), "OFF: no alert and no corner note (the page still shows the storm)"); }
    { sim::fcCode = 500; sim::us += 3 * 60 * MIN + 5 * MIN; run(3000); check(!fcStormNow(nullptr), "a forecast older than three hours gives no storm warning"); }
    fcLoaded = false; fcLoad(); check(fcAlert == FCA_OFF, "(the alert setting is read back after a restart)");
    sim::fcCode = 200; sim::fcStormAt = -1; sim::fcHail = false; showScreen(SCR_HOME); run(300);
  }
  { // ---- 5.33: APRS yaklaşma alarmı (77_yakinlik.ino) ----
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    auto corner = [](uint16_t c) { int n = 0; for (int y = 12; y < 34; y++) for (int x = 12; x < 120; x++) if (lcd.readPixel(x, y) == c) n++; return n; };
    auto pos = [](float northKm) { static char b[40]; const double la = homeLat + northKm / 111.2, lo = homeLon; const double al = fabs(la), ao = fabs(lo);
      snprintf(b, sizeof b, "%02d%05.2f%c/%03d%05.2f%c", (int)al, (al - (int)al) * 60.0, la < 0 ? 'S' : 'N', (int)ao, (ao - (int)ao) * 60.0, lo < 0 ? 'W' : 'E'); return std::string(b); };
    auto pkt = [&](const char* call, float northKm, const char* tail) { const std::string l = std::string(call) + ">APRS,TCPIP*,qAC,T2X:!" + pos(northKm) + tail; aprsHandleLine(l.c_str(), millis()); };
    const uint64_t MIN = 60ull * 1000000ull;
    strcpy(cfgCall, "TA6SST"); sndVol = 3; sndQuiet = 0; sleepIdx = 0; setMode(MODE_APRS); run(500);
    check(pxAlert == PXA_OFF && pxRadIdx == 2 && pxGapIdx == 1 && !pxMovingOnly, "proximity: alert OFF, 5 km, repeat after 30 min by default");
    { const size_t n0 = sim::serialLog.size(); pkt("TA1OFF-9", 20, ">045/022 out"); pkt("TA1OFF-9", 1, ">045/022 in"); check(said(n0, "Yaklasma uyarisi") == 0 && pxTrN == 0, "OFF: nothing is watched"); }
    showScreen(SCR_MENU); tapMenu(4); run(300); check(screen == SCR_APRS_NET && axView == AXV_HUB, "(NETWORK page)"); shot("118_network_proximity_tile");
    tapTile(7, HAM_Y0); check(screen == SCR_APRS_NET, "v5.49: the eighth NETWORK tile is empty"); tapTile(6, HAM_Y0); tap(FR_PROX_X + 40, SATB_Y + 30); check(screen == SCR_APRS_PROX, "v5.49: NETWORK > ALERTS > PROXIMITY"); shot("119_proximity_off");
    tap(240, SET_Y0 + PXR_ALERT * SET_DY + 20); check(pxAlert == PXA_SOUND && sim::nvs["airradar/pxa"] == "1", "ALERT row: SOUND, stored");
    tap(240, SET_Y0 + PXR_RADIUS * SET_DY + 20); check(pxRadIdx == 3 && sim::nvs["airradar/pxr"] == "3", "RADIUS row: 10 km, stored");
    tap(240, SET_Y0 + PXR_RADIUS * SET_DY + 20); tap(240, SET_Y0 + PXR_RADIUS * SET_DY + 20); tap(240, SET_Y0 + PXR_RADIUS * SET_DY + 20); tap(240, SET_Y0 + PXR_RADIUS * SET_DY + 20); tap(240, SET_Y0 + PXR_RADIUS * SET_DY + 20);
    check(pxRadIdx == 2, "and round again to 5 km");
    showScreen(SCR_HAM); run(300);
    { const size_t n0 = sim::serialLog.size(); audioTail = audioHead; const uint32_t a0 = audioHead;
      pkt("TA1MOV-9", 12, ">090/030 far"); run(300); check(said(n0, "Yaklasma uyarisi: TA1MOV-9") == 0, "a station 12 km away: no alert");
      pkt("TA1MOV-9", 3, ">090/030 closer");
      check(pxLogN >= 1 && !strcmp(pxLog[0].call, "TA1MOV-9") && fabsf(pxLog[0].km - 3.0f) < 0.1f && pxLog[0].kmh > 50 && pxNoteOn, "recorded with distance and speed"); run(600);
      check(said(n0, "Yaklasma uyarisi: TA1MOV-9") == 1 && audioHead != a0, "it comes to 3 km: alert sound and a serial line");
      check(corner((uint16_t)TFT_CYAN) > 20, "titled page: NEAR TA1MOV-9 in the corner"); shot("120_badge_near");
      { char b[96]; check(pxMapNote(b, sizeof b) && strstr(b, "TA1MOV-9") && strstr(b, "km/h"), "map status line: who, where, how fast"); printf("  map note:%s\n", b); }
      pkt("TA1MOV-9", 2, ">090/030 closer still"); check(said(n0, "Yaklasma uyarisi: TA1MOV-9") == 1, "still inside: no second alert");
      pkt("TA1FIX", 1, "-fixed home station"); check(said(n0, "Yaklasma uyarisi: TA1FIX") == 0, "a fixed station first seen inside: no alert");
      pkt("TA1CAR-7", 4, ">180/025 first seen moving"); check(said(n0, "Yaklasma uyarisi: TA1CAR-7") == 1, "a moving station first seen inside: alert");
      pkt("TA6SST-9", 20, ">000/040 me far"); pkt("TA6SST-9", 1, ">000/040 me near"); check(said(n0, "TA6SST") == 0, "our own call sign (any SSID) never alerts");
      { const std::string l = std::string("TA1OBJ>APRS,TCPIP*,qAC,T2X:;EVENT    *111111z") + pos(1) + "-event"; aprsHandleLine(l.c_str(), millis()); check(said(n0, "EVENT") == 0, "objects never alert"); }
      pkt("TA1MOV-9", 15, ">090/030 out"); sim::us += 5 * MIN; run(300); pkt("TA1MOV-9", 2, ">090/030 back in"); check(said(n0, "Yaklasma uyarisi: TA1MOV-9") == 1, "out and back within 30 minutes: no second alert");
      pkt("TA1MOV-9", 15, ">090/030 out"); sim::us += 31 * MIN; run(300); pkt("TA1MOV-9", 2, ">090/030 back in"); check(said(n0, "Yaklasma uyarisi: TA1MOV-9") == 2, "after 30 minutes: alerts again"); }
    setMode(MODE_APRS); run(3000); aprsDirty = true; run(2000); shot("121_map_near");
    showScreen(SCR_MENU); tapMenu(4); tapTile(6, HAM_Y0); tap(FR_PROX_X + 40, SATB_Y + 30); run(300); int mv = -1; for (int i = 0; i < pxLogN; i++) if (!strcmp(pxLog[i].call, "TA1MOV-9")) { mv = i; break; } check(screen == SCR_APRS_PROX && !pxNoteOn && pxLogN >= 3 && mv >= 0, "opening PROXIMITY clears the corner note; the recent list"); shot("122_proximity_list");
    tap(60, PX_LIST_Y + mv * PX_LIST_DY + 8); check(screen == SCR_STATION && !strcmp(selStation.name, "TA1MOV-9"), "tap a recent row: the station page"); showScreen(SCR_APRS_PROX);
    tap(240, SET_Y0 + PXR_MOVING * SET_DY + 20); check(pxMovingOnly && sim::nvs["airradar/pxm"] == "1", "MOVING ONLY: on, stored");
    { const size_t n0 = sim::serialLog.size(); pkt("TA1WLK", 9, "-out"); pkt("TA1WLK", 1, "-in without speed"); check(said(n0, "Yaklasma uyarisi: TA1WLK") == 0, "MOVING ONLY: a station without speed does not alert"); }
    tap(240, SET_Y0 + PXR_MOVING * SET_DY + 20); tap(240, SET_Y0 + PXR_ALERT * SET_DY + 20); check(!pxMovingOnly && pxAlert == PXA_SILENT, "MOVING ONLY off, ALERT: SILENT");
    { const size_t n0 = sim::serialLog.size(); audioTail = audioHead; const uint32_t a0 = audioHead; showScreen(SCR_HAM); pkt("TA1SIL", 9, "-out"); pkt("TA1SIL", 1, "-in"); run(700);      /* the corner label is drawn on a 500 ms tick */
      check(said(n0, "Yaklasma uyarisi: TA1SIL") == 1 && audioHead == a0 && corner((uint16_t)TFT_CYAN) > 20, "SILENT: in the corner, no sound");
      sim::us += 11 * MIN; run(1500); check(!pxNoteOn, "the corner note goes away by itself after 10 minutes"); }
    pxLoaded = false; pxLoad(); check(pxAlert == PXA_SILENT && pxRadIdx == 2 && !pxMovingOnly, "after a restart the settings are read back");
    showScreen(SCR_APRS_PROX); tap(240, SET_Y0 + PXR_ALERT * SET_DY + 20); check(pxAlert == PXA_OFF && sim::nvs["airradar/pxa"] == "0", "ALERT: OFF again");
    setMode(MODE_HOME); run(300);
  }
  { // ---- 5.34: X-ışını patlama sınıfı (INDICES) ve iyonosonda / NVIS (71_iyonosonda.ino) ----
    const uint64_t MIN = 60ull * 1000000ull;
    auto tilePix = [](int t, uint16_t c) { int n = 0; const int x0 = hamTileX(t), y0 = HAM_Y0 + (t / HAM_COLS) * HAM_DY; for (int y = y0; y < y0 + HAM_H; y++) for (int x = x0; x < x0 + HAM_W; x++) if (lcd.readPixel(x, y) == c) n++; return n; };
    setMode(MODE_HOME); run(300); sleepIdx = 0;
    check(fabsf(xrayFlux("M5.6") - 5.6e-5f) < 1e-9f && fabsf(xrayFlux("C1.0") - 1e-6f) < 1e-10f && xrayFlux("") == 0 && xrayFlux("Q1.0") == 0 && xrayFlux("M") == 0, "X-ray class to flux (M5.6 = 5.6e-5 W/m2); bad text gives 0");
    check(xrayRScale("C9.9") == 0 && xrayRScale("M1.0") == 1 && xrayRScale("M4.9") == 1 && xrayRScale("M5.0") == 2 && xrayRScale("X1.0") == 3 && xrayRScale("X10") == 4 && xrayRScale("X20.5") == 5, "NOAA radio blackout scale: M1 R1, M5 R2, X1 R3, X10 R4, X20 R5");
    { struct tm g{}; g.tm_year = 126; g.tm_mon = 11; g.tm_mday = 12; g.tm_hour = 0; g.tm_min = 35; const uint32_t want = (uint32_t)timegm(&g);
      check(isoUtcToUnix("2026-12-12T00:35:00Z") == want && isoUtcToUnix("2026-12-12T00:35:00") == want && isoUtcToUnix("2028-02-29T23:59:59Z") > want && isoUtcToUnix("") == 0 && isoUtcToUnix("yesterday") == 0 && isoUtcToUnix("2026-13-01T00:00:00Z") == 0, "ISO times (with or without Z) to Unix seconds; bad text gives 0"); }
    // INDICES: X-ray line
    sim::xrNow = "B4.6"; sim::xrMax = "C9.7"; sim::xrCode = 200; sim::xrAgeMin = 4; sim::xrMaxAgeMin = 540; sim::swpcCode = 200; propTriedUnix = 0; propFetchedUnix = 0;
    { const int x0 = sim::xrReq, s0 = sim::swpcReq; showScreen(SCR_HAM_PROP); run(4000);
      check(sim::xrReq == x0 + 1 && sim::swpcReq == s0 + 4 && propGot == 4 && propHttp == 0, "INDICES: the X-ray file is fetched together with the four others");
      check(!strcmp(propXrNow, "B4.6") && !strcmp(propXrMax, "C9.7") && propXrTagUnix > 1700000000u && propXrMaxUnix + 500 * 60 < propXrTagUnix, "parsed: class now, its time, the last flare and its time");
      char l[112]; check(propXrayLine(l, sizeof l) == 1 && strstr(l, "X-RAY B4.6") && strstr(l, "last flare C9.7"), "quiet sun: an information line"); printf("  xray:%s\n", l); shot("123_indices_xray"); }
    { sim::xrNow = "M5.6"; sim::xrMax = "M5.6"; sim::xrMaxAgeMin = 6; sim::us += 31 * MIN; run(4000); char l[112]; const int lv = propXrayLine(l, sizeof l);
      check(!strcmp(propXrNow, "M5.6") && lv == 3 && strstr(l, "(R2)") && strstr(l, "fade-out") && (strstr(l, "(day here)") || strstr(l, "(night here)")), "M5.6: refreshed after 30 minutes, an R2 fade-out warning that says whether it is day here"); printf("  xray:%s\n", l); shot("124_indices_flare");
      showScreen(SCR_PROP_MENU); run(300); check(tilePix(1, (uint16_t)TFT_YELLOW) > 200, "PROPAGATION: the INDICES tile turns yellow"); shot("125_prop_menu_flare");
      sim::us += 61 * MIN; run(300); check(propXrayLine(l, sizeof l) == 1, "an hour after the measurement, with nothing newer: no longer a warning"); }
    { sim::xrNow = "M1.2"; showScreen(SCR_HAM_PROP); run(4000); char l[112]; check(!strcmp(propXrNow, "M1.2") && propXrayLine(l, sizeof l) == 2 && strstr(l, "(R1)"), "M1.2: the weaker R1 note"); }
    { sim::xrCode = 503; sim::us += 61 * MIN; run(4000); char l[112]; check(propGot == 4 && propHttp == 0 && !strcmp(propXrNow, "M1.2") && propXrayLine(l, sizeof l) == 1, "the X-ray file fails: the rest of the page is unaffected; the last class stays and, being over an hour old, no longer warns"); sim::xrCode = 200; sim::xrNow = "B4.6"; sim::xrMax = "C9.7"; sim::xrMaxAgeMin = 540; }
    { const uint32_t keep = propFetchedUnix; propFetchedUnix = (uint32_t)sim_time(nullptr) - 100 * 60; propTriedUnix = (uint32_t)sim_time(nullptr); drawPropagation(); int yl = 0; for (int y = 381; y < 390; y++) for (int x = 20; x < 460; x++) if (lcd.readPixel(x, y) == (uint16_t)TFT_YELLOW) yl++; check(yl > 30, "data older than 90 minutes: the status line turns yellow"); propFetchedUnix = keep; }
    // band states and the NVIS pick
    check(ionoBandState(1.85f, 6.4f, 21.0f, 2.0f) == IB_LOW_EDGE && ionoBandState(3.65f, 6.4f, 21.0f, 2.0f) == IB_NVIS && ionoBandState(5.36f, 6.4f, 21.0f, 2.0f) == IB_NVIS && ionoBandState(7.1f, 6.4f, 21.0f, 2.0f) == IB_DX && ionoBandState(18.11f, 6.4f, 21.0f, 2.0f) == IB_DX_EDGE && ionoBandState(21.2f, 6.4f, 21.0f, 2.0f) == IB_CLOSED && ionoBandState(1.85f, 6.4f, 21.0f, 4.2f) == IB_ABS, "band states for foF2 6.4, MUF 21, LUF 2 (and 160 m absorbed by day)");
    { int also = -1; bool edge = false; check(ionoNvisBest(6.4f, 21.0f, 2.0f, &also, &edge) == 2 && also == 1 && !edge, "NVIS pick: 60 m, also 80 m");
      check(ionoNvisBest(6.4f, 21.0f, 4.2f, &also, &edge) == 2 && also == -1 && !edge, "by day (LUF 4.2): 60 m only");
      check(ionoNvisBest(3.0f, 12.0f, 2.0f, &also, &edge) == 0 && edge, "foF2 3.0: only 160 m, marginal"); check(ionoNvisBest(1.5f, 6.0f, 2.0f, &also, &edge) == -1, "foF2 1.5: no NVIS band"); }
    // the page: on by default (owner's decision, 2026-12-13: non-commercial, educational use); a build with KC2G_API_ALLOWED 0 never connects
    check(ionoAllowed, "ionosonde: on by default (KC2G_API_ALLOWED 1)"); ionoAllowed = false;
    { const int r0 = sim::ionoReq; char h[40]; ionoTileHint(h, sizeof h); check(!strcmp(h, "not enabled yet"), "switched off (as a build with KC2G_API_ALLOWED 0): the PROPAGATION tile says so");
      showScreen(SCR_PROP_MENU); run(300); tapTile(1, HAM_Y0); tap(PRI_ION_X + 40, MB_Y + 30); check(screen == SCR_IONO, "v5.49: PROPAGATION > HF INDICES > IONOSONDE"); run(3000); tap(PRB_UPD_X + 40, MB_Y + 30); run(3000);
      check(sim::ionoReq == r0, "and while it is off the service is never contacted"); shot("126_iono_off"); tap(PRB_BACK_X + 40, MB_Y + 30); check(screen == SCR_HAM_PROP, "v5.49: BACK: HF INDICES"); }
    // switched on again (the default)
    ionoAllowed = true; sim::ionoMode = 0; sim::ionoCode = 200; propKpCount = 0; propSfi = NAN;
    { const int r0 = sim::ionoReq; showScreen(SCR_IONO); run(3000); printf("  home %.2f %.2f: %d stations, used %d, foF2 %.2f MUF %.2f hm %.0f, nearest %s %.0f km\n", homeLat, homeLon, ionoN, ionoUsed, ionoFof2, ionoMuf, ionoHm, ionoStn[0].name, ionoStn[0].km);
      check(sim::ionoReq == r0 + 1 && sim::ionoUrl == "https://prop.kc2g.com/api/stations.json", "opening the page: one request for the station file");
      check(ionoHttp == 0 && ionoTotal == 11 && ionoN == 6 && !strcmp(ionoStn[0].name, "Athens, Greece") && ionoStn[0].km > 500 && ionoStn[0].km < 620 && !strcmp(ionoStn[5].name, "Moscow, Russia"), "the six nearest fresh ionosondes, Athens first (about 560 km)");
      bool bad = false; for (int i = 0; i < ionoN; i++) if (strstr(ionoStn[i].name, "Roquetes") || strstr(ionoStn[i].name, "Lowconf") || strstr(ionoStn[i].name, "Nullsonde") || strstr(ionoStn[i].name, "Austin")) bad = true; for (int i = 1; i < ionoN; i++) if (ionoStn[i].km < ionoStn[i - 1].km) bad = true;
      check(!bad, "stale (5 h), low-confidence and empty records are left out; the list runs from near to far");
      double w = 0, sf = 0, sm = 0; for (int i = 0; i < ionoN; i++) if (ionoStn[i].km <= 1500) { const double ww = 1.0 / ((ionoStn[i].km + 100.0) * (ionoStn[i].km + 100.0)); w += ww; sf += ww * ionoStn[i].fof2; sm += ww * ionoStn[i].mufd; }
      check(ionoUsed == 5 && fabs(ionoFof2 - sf / w) < 0.01 && fabs(ionoMuf - sm / w) < 0.02 && ionoFof2 > 6.2f && ionoFof2 < 6.9f && ionoHm > 240 && ionoHm < 275, "foF2, MUF and hmF2 are the distance-weighted mean of the five within 1500 km");
      char h[40]; ionoTileHint(h, sizeof h); check(!strncmp(h, "foF2 6.", 7) && strstr(h, "NVIS"), "the PROPAGATION tile shows foF2 and the NVIS band"); printf("  tile:%s  LUF est. %.2f\n", h, ionoLufEst()); shot("127_iono"); }
    { const int r1 = sim::ionoReq; run(120000); check(sim::ionoReq == r1, "not asked again while the data is fresh"); tap(PRB_UPD_X + 40, MB_Y + 30); run(3000); check(sim::ionoReq == r1 + 1, "UPDATE asks again (after a minute)"); tap(PRB_UPD_X + 40, MB_Y + 30); run(3000); check(sim::ionoReq == r1 + 1, "but not twice within a minute");
      sim::us += 31 * MIN; run(3000); check(sim::ionoReq == r1 + 2, "refreshed by itself after 30 minutes"); }
    { sim::ionoCode = 503; sim::us += 31 * MIN; run(3000); check(ionoHttp == 503 && ionoN == 6 && ionoFof2 > 6.2f, "download error: noted, the last values stay"); shot("128_iono_error");
      const int r2 = sim::ionoReq; sim::ionoCode = 200; sim::us += 11 * MIN; run(3000); check(sim::ionoReq == r2 + 1 && ionoHttp == 0, "retried after 10 minutes"); }
    { sim::ionoMode = 1; sim::us += 31 * MIN; run(3000); check(ionoHttp == 0 && ionoN == 1 && ionoUsed == 0 && !strcmp(ionoStn[0].name, "Austin, TX, USA") && ionoStn[0].km > 9000 && fabsf(ionoFof2 - 8.6f) < 0.01f, "nothing fresh within 1500 km: the nearest fresh ionosonde (longitude given as 262.3 E) with a note"); shot("129_iono_far"); }
    { sim::ionoMode = 2; sim::us += 31 * MIN; run(3000); char h[40]; ionoTileHint(h, sizeof h); check(ionoHttp == 0 && ionoN == 0 && !strcmp(h, "foF2, MUF, NVIS band"), "no fresh measurement anywhere: said so, no band advice"); shot("130_iono_none"); }
    { sim::ionoMode = 0; propSfi = 150; propKp[0] = 2.0f; propKpCount = 1; const float l0 = ionoLufEst(); propKp[0] = 7.0f; check(l0 >= 2.0f && l0 < 6.0f && fabsf(ionoLufEst() - l0 - 0.9f) < 0.01f, "LUF estimate: 2 MHz at night, higher by day, plus 0.3 MHz per Kp step above 4"); propKpCount = 0; propSfi = NAN; }
    showScreen(SCR_PROP_MENU); run(300); shot("131_prop_menu_nine");
    { const int r9 = sim::ionoReq; showScreen(SCR_PROP_MENU); run(120000); check(sim::ionoReq == r9, "outside the page nothing is fetched (PROPAGATION shows what it has)"); } shot("132_prop_menu_default"); propTriedUnix = 0; propFetchedUnix = 0; showScreen(SCR_HOME); run(300);
  }
  { // v5.35: DX CLUSTER - comment words in the WATCH list; new country / new band from the device's own LOGBOOK
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    auto spotOf = [](const char* call, uint64_t hz) { for (int i = 0; i < dxcCount; i++) if (!strcmp(dxcSpots[i].call, call) && dxcSpots[i].hz == hz) return i; return -1; };
    auto logQso = [](const char* call, double mhz, int mode) { char err[64] = ""; return qsoAdd(call, mhz, mode, "59", "59", "", err, sizeof err); };
    // the logbook, the watch list and the callsign are put back at the end
    qsoLoad(); const std::vector<Qso> keepLog(qsoLog, qsoLog + qsoCount); const bool keepDirty = qsoDirty, hadFile = sim::files.count("/qso.dat") > 0; const std::string keepFile = hadFile ? sim::files["/qso.dat"] : std::string();
    char keepWatch[96], keepCall[sizeof(cfgCall)]; strcpy(keepWatch, hamWatch); strcpy(keepCall, cfgCall); const bool hadWatchNvs = sim::nvs.count("airradar/watch") > 0; const std::string keepWatchNvs = hadWatchNvs ? sim::nvs["airradar/watch"] : std::string();
    // --- prefix table row of a callsign (the helper behind the country name)
    { const int ta = pfxIndex("TA1ABC"), ym = pfxIndex("YM2KDZ"), ea6 = pfxIndex("EA6/DL1ABC");
      check(ta >= 0 && ym >= 0 && ta != ym && !strcmp(PFX[ta].name, "Turkey") && !strcmp(PFX[ym].name, "Turkey") && ea6 >= 0 && !strcmp(PFX[ea6].name, pfxLookup("EA6/DL1ABC", nullptr, 0)), "prefix table row: TA and YM are two rows of one country, EA6/... is found by its prefix");
      char blk[16]; check(pfxIndex("") < 0 && pfxIndex("Q1AA") < 0 && pfxLookup("Q1AA", blk, sizeof blk) == nullptr && blk[0] == 0 && !strcmp(pfxLookup("TB5X", blk, sizeof blk), "Turkey") && !strcmp(blk, "TA - TC"), "no row for an unassigned prefix; the block text is unchanged");
      check(qsoBandIdx(14025000) >= 0 && !strcmp(QSO_BANDS[qsoBandIdx(14025000)].name, "20m") && !strcmp(qsoBand(18100000), "17m") && qsoBandIdx(27555000) < 0 && qsoBand(27555000) == nullptr && QSO_BAND_N < 31, "logbook band of a frequency by number and by name; outside the bands: none"); }
    // --- WATCH list: words in the spot comment
    strcpy(hamWatch, "TA,?IOTA,?SES,?SPECIAL_EVENT,?X");
    check(hamWatchKind("TA1ABC", "CQ") == 1 && hamWatchKind("TA1ABC", "IOTA AS-099") == 1 && hamWatchMatches("TA1ABC"), "watch list: a callsign prefix still matches (and wins over a comment word)");
    check(hamWatchKind("EA6XYZ", "IOTA EU-004") == 2 && hamWatchKind("DL1ABC", "tnx qso iota eu-129") == 2 && hamWatchKind("DL0SES", "SES 80 years club") == 2, "?WORD: a word in the comment matches, upper or lower case");
    check(hamWatchKind("DL1ABC", "SESSION QRV") == 0 && hamWatchKind("DL1ABC", "IOTAHUNTER") == 0 && hamWatchKind("DL1ABC", "RTTY X") == 0, "whole words only (SES is not found in SESSION); a single letter is ignored");
    check(hamWatchKind("DL1ABC", "Special Event stn") == 2 && hamWatchKind("DL1ABC", "SPECIAL CALL") == 0, "an underscore stands for a space: ?SPECIAL_EVENT");
    check(hamWatchKind("SES1A", "CQ") == 0 && hamWatchKind("IOTA1X", "") == 0 && !hamWatchMatches("EA6XYZ") && hamWatchKind("EA6XYZ", nullptr) == 0, "a comment word never matches a callsign; POTA / SOTA (no comment) are untouched");
    hamWatch[0] = 0; check(hamWatchKind("TA1ABC", "IOTA") == 0, "empty list: nothing is watched");
    // --- on the page: the keyboard keeps '?' and '_'
    strcpy(cfgCall, "TA6SST"); qsoCount = 0; dxcNewF = false; dxcBandF = -1; dxcModeF = DXM_ALL;
    setMode(MODE_HOME); showScreen(SCR_HAM); run(300); showScreen(SCR_DXC); run(14000);
    check(dxcState == DXC_ONLINE && dxcCount == 9, "DX CLUSTER: connected, 9 spots from the test cluster");
    check(DXC_BAND_X + DXC_BAND_W < DXC_MODE_X && DXC_MODE_X + DXC_MODE_W < DXC_RBN_X && DXC_RBN_X + DXC_RBN_W < DXC_NEW_X && DXC_NEW_X + DXC_NEW_W < DXC_WATCH_X && DXC_WATCH_X + DXC_WATCH_W < DXC_HOST_X && DXC_HOST_X + DXC_HOST_W <= 465, "six buttons in a row, none overlapping");
    tap(DXC_WATCH_X + 30, DXC_BTN_Y + 20); check(screen == SCR_KEYBOARD && kbPurpose == KB_DXC_WATCH, "WATCH opens the keyboard"); shot("133_dxc_watch_keyboard");
    typeText("ta,?iota,?special_event"); tapKeyCode(KEY_OK); run(14000);   // (the page reconnects after the keyboard: wait until the test cluster has replayed its lines)
    check(screen == SCR_DXC && dxcCount == 9 && !strcmp(hamWatch, "TA,?IOTA,?SPECIAL_EVENT") && sim::nvs["airradar/watch"] == "TA,?IOTA,?SPECIAL_EVENT", "typed list is stored in capitals with ? and _ kept");
    { const int ta = spotOf("TA6SST", 7074000); check(ta >= 0 && hamWatchKind(dxcSpots[ta].call, dxcSpots[ta].comment) == 1, "the TA spot is on the watch list by its prefix"); }
    // a live spot with the word in its comment: one alert, said on the serial port
    { const size_t n0 = sim::serialLog.size(); sim::dxcRx += "DX de EA1AAA:    14260.0  EA6/DL1ABC   IOTA EU-004                    1930Z\r\n"; run(1500);
      check(dxcCount == 10 && !strcmp(dxcSpots[0].call, "EA6/DL1ABC") && !strcmp(dxcSpots[0].comment, "IOTA EU-004") && said(n0, "WATCH alert: EA6/DL1ABC @ 14.260 MHz (comment word)") == 1, "live spot with IOTA in the comment: alert, marked as a comment-word hit");
      sim::dxcRx += "DX de EA1AAA:    14260.0  EA6/DL1ABC   IOTA EU-004 again              1931Z\r\n"; run(1500); check(dxcCount == 10 && dxcSpots[0].seen == 2 && said(n0, "WATCH alert") == 1, "the same station on the same frequency again: no second alert");
      sim::dxcRx += "DX de EA1AAA:    14265.0  DL5XYZ       IOTAHUNTER net                 1931Z\r\n"; run(1500); check(dxcCount == 11 && said(n0, "WATCH alert") == 1 && hamWatchKind(dxcSpots[0].call, dxcSpots[0].comment) == 0, "a longer word that only contains IOTA: no alert");
      sim::dxcRx += "DX de F5XYZ:      7144.0  TM100SE      Special event station          1932Z\r\n"; run(1500); check(dxcCount == 12 && said(n0, "WATCH alert: TM100SE") == 1 && said(n0, "WATCH alert") == 2, "two-word entry: 'special event' in the comment alerts"); }
    shot("134_dxc_watch_word");
    tap(240, DXC_Y0 + 10); check(screen == SCR_DXC_SPOT && !strcmp(dxcCurSpot.call, "TM100SE"), "the spot page of a comment-word hit"); shot("135_dxc_spot_watch_word"); tap(SATP_ALARM_X + 60, SATB_Y + 30); check(screen == SCR_DXC, "BACK to the list");
    // --- new country / new band: empty logbook first
    dxnRefresh(); check(qsoCount == 0 && dxnCountries == 0 && dxnState("PY2XYZ", 21074000) == DXN_NONE && dxnState("JA1ABC", 14025100) == DXN_NONE, "empty logbook: nothing is marked as new (everything would be)");
    tap(DXC_NEW_X + 30, DXC_BTN_Y + 20); check(dxcNewF && dxcShownN == 0, "NEW with an empty logbook: no spot listed"); shot("136_dxc_new_empty_log");
    { int lit = 0; for (int yy = DXC_Y0 + 40; yy < DXC_Y0 + 56; yy++) for (int xx = 20; xx < 460; xx++) if (lcd.readPixel(xx, yy) != 0) lit++; check(lit > 200, "and the page says why (the text is no longer wiped by the empty rows below it)"); } tap(DXC_NEW_X + 30, DXC_BTN_Y + 20); check(!dxcNewF && dxcShownN == 12, "NEW again: all spots back");
    // three contacts: Japan on 20 m, Australia on 20 m, Turkey on 2 m
    check(logQso("JA3XYZ", 14.200, 1) == 0 && logQso("VK4AA", 14.074, 7) == 1 && logQso("TA1ABC", 145.500, 0) == 2, "three contacts written to the logbook");
    showScreen(SCR_DXC); run(300); check(dxnCountries == 3, "the logbook is counted again when it changes: 3 countries");
    check(dxnState("JA1ABC", 14025100) == DXN_WORKED && dxnState("VK2DEF", 14074000) == DXN_WORKED, "country already worked on that band: not new");
    check(dxnState("VK2DEF", 18100000) == DXN_NEW_BAND && dxnState("TA6SST", 7074000) == DXN_NEW_BAND && dxnState("YM2KDZ", 7100000) == DXN_NEW_BAND && dxnState("YM2KDZ", 145500000) == DXN_WORKED, "country worked, but not on that band: NEW BAND (YM counts as Turkey, like TA)");
    check(dxnState("PY2XYZ", 21074000) == DXN_NEW_CTY && dxnState("UA9ABC", 7020000) == DXN_NEW_CTY && dxnState("EA8ZZZ", 3510200) == DXN_NEW_CTY && dxnState("VP8LP", 14250000) == DXN_NEW_CTY, "country not in the logbook at all: NEW COUNTRY");
    check(dxnState("Q1AA", 14000000) == DXN_NONE && dxnState("JA1ABC", 27555000) == DXN_WORKED && dxnState("JA1ABC", 10368100000ULL) == DXN_WORKED && dxnState("PY2XYZ", 10368100000ULL) == DXN_NEW_CTY, "prefix not in the table: no mark; outside the logbook bands only the country is compared");
    check(dxnColor(DXN_NEW_CTY) != dxnColor(DXN_NEW_BAND) && dxnColor(DXN_NEW_CTY) != (uint16_t)TFT_WHITE && dxnColor(DXN_NEW_BAND) != (uint16_t)TFT_WHITE, "new country and new band have two colours of their own");
    shot("137_dxc_new_marks");
    tap(DXC_NEW_X + 30, DXC_BTN_Y + 20);
    { int nNew = 0; for (int i = 0; i < dxcCount; i++) if (dxnState(dxcSpots[i].call, dxcSpots[i].hz) >= DXN_NEW_BAND) nNew++;
      bool onlyNew = dxcShownN > 0; for (int k = 0; k < dxcShownN; k++) if (dxnState(dxcSpots[dxcShown[k]].call, dxcSpots[dxcShown[k]].hz) < DXN_NEW_BAND) onlyNew = false;
      check(dxcNewF && dxcShownN == nNew && nNew == 10 && onlyNew, "NEW filter: only the 10 spots that are a new country or a new band (JA and VK on 20 m are hidden)"); }
    shot("138_dxc_new_only");
    for (int k = 0; k < 8; k++) tap(DXC_BAND_X + 30, DXC_BTN_Y + 20); check(dxcBandF >= 0 && !strcmp(BANDS[dxcBandF].tab, "20m") && dxcShownN == 3, "NEW together with the 20 m band filter: 3 spots"); for (int k = 0; k < 8; k++) tap(DXC_BAND_X + 30, DXC_BTN_Y + 20); check(dxcBandF == -1, "band filter back to all");
    // spot pages: the line that explains the mark
    { char l[96]; const int py = spotOf("PY2XYZ", 21074000), vk = spotOf("VK2DEF", 18100000), ja = spotOf("JA1ABC", 14025100);
      check(py >= 0 && dxnSpotLine(dxnState("PY2XYZ", 21074000), "PY2XYZ", 21074000, l, sizeof l) && !strcmp(l, "NEW COUNTRY: no QSO with Brazil in your LOGBOOK"), "spot page line: new country");
      check(vk >= 0 && dxnSpotLine(dxnState("VK2DEF", 18100000), "VK2DEF", 18100000, l, sizeof l) && !strcmp(l, "NEW BAND: Australia is in your LOGBOOK, but not on 17m"), "spot page line: new band");
      check(ja >= 0 && dxnSpotLine(dxnState("JA1ABC", 14025100), "JA1ABC", 14025100, l, sizeof l) && !strcmp(l, "Japan on 20m is already in your LOGBOOK"), "spot page line: country and band already worked");
      check(dxnSpotLine(dxnState("JA3XYZ", 14200000), "JA3XYZ", 14200000, l, sizeof l) && !strcmp(l, "JA3XYZ is already in your LOGBOOK (1 QSO)") && !dxnSpotLine(DXN_NONE, "Q1AA", 14000000, l, sizeof l) && l[0] == 0, "spot page line: the station itself is in the logbook; nothing to say when unknown");
      dxcCurSpot = dxcSpots[vk]; dxcHasCurSpot = true; showScreen(SCR_DXC_SPOT); run(200); shot("139_dxc_spot_new_band");
      dxcCurSpot = dxcSpots[py]; showScreen(SCR_DXC_SPOT); run(200); shot("140_dxc_spot_new_country"); }
    // LOG QSO on a new country: back on the list it is no longer new
    { const int q0 = qsoCount; tap(SATP_BACK_X + 60, SATB_Y + 30); check(screen == SCR_LOG_QSO && qsoCount == q0 + 1 && !strcmp(qsoLog[q0].call, "PY2XYZ"), "LOG QSO from the spot page");
      showScreen(SCR_DXC); run(300); check(dxnCountries == 4 && dxnState("PY2XYZ", 21074000) == DXN_WORKED && dxnState("PY1AA", 14074000) == DXN_NEW_BAND, "after logging it: Brazil is worked on 15 m, still new on 20 m");
      check(dxcNewF && dxcShownN == 9, "and the NEW filter shows one spot fewer");
      qsoLog[q0].freqHz = 14074000; showScreen(SCR_DXC); run(300); check(dxnState("PY2XYZ", 21074000) == DXN_NEW_BAND && dxnState("PY1AA", 14074000) == DXN_WORKED, "a corrected frequency in the logbook is noticed too (the count follows the records, not their number)");
      qsoCount = q0; showScreen(SCR_DXC); run(300); check(dxnCountries == 3 && dxnState("PY2XYZ", 21074000) == DXN_NEW_CTY, "a deleted contact: the country is new again"); }
    { const int w0 = sim::dxcTx.size(); (void)w0; check(sim::nvs.count("airradar/dxnf") == 0, "the NEW filter is not stored: it is off again after a restart"); }
    tap(DXC_NEW_X + 30, DXC_BTN_Y + 20); check(!dxcNewF, "NEW off");
    // put everything back
    showScreen(SCR_HAM); run(500);
    qsoCount = (int)keepLog.size(); if (!keepLog.empty()) memcpy(qsoLog, keepLog.data(), sizeof(Qso) * keepLog.size()); qsoDirty = keepDirty; qsoSel = -1; qsoPage = 0;
    if (hadFile) sim::files["/qso.dat"] = keepFile; else sim::files.erase("/qso.dat");
    strcpy(hamWatch, keepWatch); strcpy(cfgCall, keepCall); if (hadWatchNvs) sim::nvs["airradar/watch"] = keepWatchNvs; else sim::nvs.erase("airradar/watch");
    hamWatchResetHits(); dxnRefresh(); showScreen(SCR_HOME); run(300);
  }
  { // v5.35.1: ALL VIEW was overdrawn by the INDICES page when the solar data download started while it was open (since v5.25; seen on the board)
    auto lit = [](int x0, int y0, int w, int h) { int n = 0; for (int yy = y0; yy < y0 + h; yy++) for (int xx = x0; xx < x0 + w; xx++) if (lcd.readPixel(xx, yy) != 0) n++; return n; };
    setMode(MODE_HOME); showScreen(SCR_PROP_MENU); run(300);
    propFetchedUnix = 0; propTriedUnix = 0;               // no data yet: the open page asks for it
    showScreen(SCR_PROP_ALL); const int back0 = lit(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H);
    check(back0 > 300 && lit(16, SET_BACK_Y, SET_BACK_X - 20, SET_BACK_H) == 0 && lit(SET_BACK_X + SET_BACK_W + 4, SET_BACK_Y, 464 - (SET_BACK_X + SET_BACK_W + 4), SET_BACK_H) == 0, "ALL VIEW: one BACK button in the middle, nothing beside it");
    run(40); check(screen == SCR_PROP_ALL && (propBusy || propFetchedUnix != 0), "the page started the download of the solar data");
    check(lit(16, SET_BACK_Y, SET_BACK_X - 20, SET_BACK_H) == 0 && lit(SET_BACK_X + SET_BACK_W + 4, SET_BACK_Y, 464 - (SET_BACK_X + SET_BACK_W + 4), SET_BACK_H) == 0, "while downloading: the INDICES page (UPDATE / BACK buttons) is not drawn over ALL VIEW");
    run(12000); shot("141_prop_all_after_refresh");
    check(screen == SCR_PROP_ALL && propFetchedUnix != 0 && lit(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H) == back0 && lit(16, SET_BACK_Y, SET_BACK_X - 20, SET_BACK_H) == 0 && lit(SET_BACK_X + SET_BACK_W + 4, SET_BACK_Y, 464 - (SET_BACK_X + SET_BACK_W + 4), SET_BACK_H) == 0, "after the download: still the ALL VIEW page with its own BACK button");
    tap(SET_BACK_X + SET_BACK_W - 20, SET_BACK_Y + 30); check(screen == SCR_PROP_MENU, "BACK works where it is drawn");
    showScreen(SCR_HOME); run(300);
  }
  { // v5.36: VHF / UHF OPENINGS - the list showed only the first three openings (no paging); pages, and a details page for a tapped opening
    auto lit = [](int x0, int y0, int w, int h) { int n = 0; for (int yy = y0; yy < y0 + h; yy++) for (int xx = x0; xx < x0 + w; xx++) if (lcd.readPixel(xx, yy) != 0) n++; return n; };
    const double hla = homeLat, hlo = homeLon; const std::string keepKN = sim::openKN; const uint8_t keepAlert = openAlert; const int sc0 = stationCount;
    const bool hadOpal = sim::nvs.count("airradar/opal") > 0; const std::string keepOpal = hadOpal ? sim::nvs["airradar/opal"] : std::string();
    homeLat = 39.93; homeLon = 32.86;                     // Ankara: grid KM, close to the KN edge, so both feeds are read
    // twelve openings, ten minutes apart, all newer than the recorded KM feed: #3 and #7 share square and first path
    const time_t t0 = (time_t)sim_time(0);
    auto entry = [&](int i, const char* sq, const char* summary) { const time_t t = t0 - (time_t)(i + 1) * 600; struct tm tmv; gmtime_r(&t, &tmv); char iso[32]; strftime(iso, sizeof(iso), "%Y-%m-%dT%H:%M:%SZ", &tmv);
      char idb[16]; snprintf(idb, sizeof idb, "%u", 1798000100u - (unsigned)i);
      return std::string("<entry>\n<id>tag:aprsagent.com,2026:prop/KN/") + idb + "</id>\n<updated>" + iso + "</updated>\n<link href=\"https://map.aprsagent.com/?q=" + sq + "\"/>\n<summary>" + summary + " AI reading (automated): [tropo/medium] test</summary>\n</entry>\n"; };
    std::string feed = "<feed>\n";
    feed += entry(0, "KN41", "TA1ABC &#8594; TA2XYZ-10 410 km; YM4SRC &#8594; 5B4CY-1 292 km; TA3AAA-1 &#8594; TA4BBB-2 255 km.");
    feed += entry(1, "KM56", "YM4SRC &#8594; 5B4CY-1 292 km.");
    feed += entry(2, "KN20", "LZ0AAA-2 &#8594; YO3BBB-10 380 km; LZ0AAA-2 &#8594; TA1CCC-1 305 km; SV7DDD &#8594; LZ1EEE 290 km; YO9FFF-3 &#8594; LZ2GGG 270 km; TA1HHH &#8594; SV7JJJ 260 km.");
    feed += entry(3, "KM39", "TA1KD-9 &#8594; YM3KC-8 346 km; YM4SRC &#8594; 5B4CY-1 292 km.");
    feed += entry(4, "KM72", "VEGAS &#8594; OD5RI-10 288 km.");
    feed += entry(5, "KN50", "TA2AAA &#8594; TA7BBB-1 512 km.");
    feed += entry(6, "KM47", "TA3CCC-9 &#8594; TA4DDD-2 266 km.");
    feed += entry(7, "KM39", "TA1KD-9 &#8594; YM3KC-8 346 km.");
    feed += entry(8, "KN70", "TA7EEE &#8594; UR5FFF-1 690 km.");
    feed += entry(9, "KM68", "TA5GGG-1 &#8594; TA8HHH-3 301 km.");
    feed += entry(10, "KN61", "TA2JJJ-2 &#8594; TA7KKK 333 km.");
    feed += entry(11, "KM86", "TA8LLL &#8594; TA9MMM-10 450 km.");
    feed += "</feed>"; sim::openKN = feed; sim::openKmOff = true;   // (the recorded KM feed carries later dates than the test clock: left out here)
    setMode(MODE_HOME); openFetchedUnix = 0; openTriedUnix = 0; openPage = 0;
    (showScreen(SCR_PROP_MENU), tapTile(3, HAM_Y0)); check(screen == SCR_HAM_OPEN, "PROPAGATION > OPENINGS"); run(4000);
    check(!strcmp(openGrids, "KM KN") && openCount == 12 && openEvts[0].id == 1798000100u && openEvts[11].id == 1798000089u, "twelve openings kept, newest first (the device reads its own grid field and the neighbour, not the world feed)");
    check(openShownN == 11 && openPages() == 3 && openPage == 0 && openShownRep[3] == 1 && openEvts[openShownIdx[3]].id == 1798000097u, "the older report of the same path is folded into the newer one: 11 rows, 3 pages");
    check(openEvts[2].nPaths == OPEN_NPATH && openEvts[0].nPaths == 3 && !strcmp(openEvts[0].p[1].from, "YM4SRC") && openEvts[0].p[2].km == 255, "all paths of an opening are kept (at most four)");
    check(OPB_BACK_X + OPB_BACK_W < OPB_PAGE_X && OPB_PAGE_X + OPB_PAGE_W < OPB_ALERT_X && OPB_ALERT_X + OPB_ALERT_W < OPB_UPD_X && OPB_UPD_X + OPB_UPD_W <= 465 && OPEN_Y0 + OPEN_ROWS * OPEN_ROW_H <= 366, "four buttons in a row, none overlapping; five rows fit above the status lines");
    { bool rows = true; for (int r = 0; r < OPEN_ROWS; r++) if (lit(18, OPEN_Y0 + r * OPEN_ROW_H, 444, OPEN_ROW_H - 4) < 300) rows = false; check(rows, "page 1: five openings on the screen (there were three before)"); }
    shot("142_open_list");
    tap(OPB_PAGE_X + 50, SATB_Y + 30); check(openPage == 1 && lit(18, OPEN_Y0 + 4 * OPEN_ROW_H, 444, OPEN_ROW_H - 4) > 300, "PAGE: page 2, five more");
    tap(OPB_PAGE_X + 50, SATB_Y + 30); check(openPage == 2 && lit(18, OPEN_Y0, 444, OPEN_ROW_H - 4) > 300 && lit(18, OPEN_Y0 + OPEN_ROW_H, 444, 4 * OPEN_ROW_H) == 0, "page 3: the last one"); shot("143_open_list_last_page");
    tap(240, OPEN_Y0 + 3 * OPEN_ROW_H + 20); check(screen == SCR_HAM_OPEN, "a tap below the last row does nothing");
    tap(OPB_PAGE_X + 50, SATB_Y + 30); check(openPage == 0, "PAGE again: back to page 1");
    // station places: only when this device knows the station from APRS
    { char l[128]; const bool asked = aprsState == APRS_ONLINE && openBudHas("YM4SRC");      // (v5.37: the page asks APRS-IS for these stations)
      check(!openStationLine("YM4SRC", true, l, sizeof l) && !strcmp(l, asked ? "FROM YM4SRC (Turkey): waiting for its APRS beacon" : "FROM YM4SRC (Turkey): position not known to this device"), "sender line without a known place: country only, nothing guessed");
      check(!openStationLine("5B4CY-1", false, l, sizeof l) && !strcmp(l, asked ? "TO   5B4CY-1 (Cyprus): waiting for its APRS beacon" : "TO   5B4CY-1 (Cyprus): position not known to this device"), "igate line: the same");
      check(!openStationLine("VEGAS", true, l, sizeof l) && !strcmp(l, "FROM VEGAS: position not known to this device") && openCountry("VEGAS") == nullptr && openCountry("ELLEN") == nullptr && !strcmp(openCountry("OD5RI-10"), "Lebanon"), "a name that is not a callsign gets no country");
      memset(&stations[stationCount], 0, sizeof(AprsStation)); strcpy(stations[stationCount].name, "YM4SRC"); stations[stationCount].lat = 36.8833f; stations[stationCount].lon = 30.7000f; stationCount++;
      const bool k = openStationLine("YM4SRC", true, l, sizeof l); printf("  %s\n", l);
      check(k && !strncmp(l, "FROM YM4SRC (Turkey): KM56iv near Antalya, ", 43) && strstr(l, " km S") != nullptr && strstr(l, " of you") != nullptr && strlen(l) <= 75, "a station this device has heard on APRS: locator, nearest province, distance and direction from home");
      { const float km = distanceKm(homeLat, homeLon, 36.8833, 30.7); char want[24]; snprintf(want, sizeof want, ", %.0f km ", km); check(km > 350 && km < 420 && strstr(l, want) != nullptr, "the distance is from the home position"); }
      memset(&stations[stationCount], 0, sizeof(AprsStation)); strcpy(stations[stationCount].name, "5B4CY-1"); stations[stationCount].lat = 34.93f; stations[stationCount].lon = 32.87f; stationCount++;
      check(openStationLine("5B4CY-1", false, l, sizeof l) && !strncmp(l, "TO   5B4CY-1 (Cyprus): KM64", 27) && strstr(l, "near") == nullptr, "outside Turkey: locator and distance, no province"); stationCount--; }
    // details page
    tap(240, OPEN_Y0 + 20); check(screen == SCR_HAM_OPEN_DET && openSelId == 1798000100u && openSelPos() == 0, "tapping the first row opens its details"); shot("144_open_detail");
    check(lit(20, OPD_Y0, 440, 16) > 200 && lit(20, OPD_Y0 + OPD_DY, 440, 16) > 200 && lit(20, OPD_Y0 + 2 * OPD_DY, 440, 16) > 200 && lit(20, OPD_Y0 + 3 * OPD_DY, 440, 44) == 0, "three paths of that opening are listed");
    tap(SP3_DOP_X + 60, SATB_Y + 30); check(openSelId == 1798000100u, "PREV on the first one: stays");
    tap(SP3_ALARM_X + 60, SATB_Y + 30); check(screen == SCR_HAM_OPEN_DET && openSelId == 1798000099u && openSelPos() == 1, "NEXT: the second opening");
    tap(SP3_ALARM_X + 60, SATB_Y + 30); check(openSelId == 1798000098u && lit(20, OPD_Y0 + 3 * OPD_DY, 440, 44) > 300 && lit(20, OPD_Y0 + 4 * OPD_DY, 440, 8) == 0, "an opening with five paths in the feed: four are shown"); shot("145_open_detail_four_paths");
    for (int k = 0; k < 4; k++) tap(SP3_ALARM_X + 60, SATB_Y + 30); check(openSelPos() == 6 && openPage == 1, "NEXT further: the seventh, which is on page 2");
    for (int k = 0; k < 9; k++) tap(SP3_ALARM_X + 60, SATB_Y + 30); check(openSelPos() == 10 && openPage == 2, "NEXT stops at the last one");
    for (int k = 0; k < 4; k++) tap(SP3_DOP_X + 60, SATB_Y + 30); check(openSelPos() == 6, "PREV four times");
    tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_HAM_OPEN && openPage == 1, "BACK: the list, on the page of that opening");
    tap(240, OPEN_Y0 + OPEN_ROW_H + 20); check(screen == SCR_HAM_OPEN_DET && openSelPos() == 6 && openSelId == openEvts[openShownIdx[6]].id, "a row on page 2 opens the right opening");
    // a refresh while the details page is open
    { const int r0 = sim::openReq; sim::us += 31ull * 60 * 1000000ull; run(4000); check(sim::openReq >= r0 + 2 && screen == SCR_HAM_OPEN_DET && openSelPos() == 6, "the list is refreshed every 30 minutes on the details page too; the opening is still there");
      sim::openKN = std::string("<feed>\n") + entry(0, "KN41", "TA1ABC &#8594; TA2XYZ-10 410 km.") + "</feed>"; sim::us += 31ull * 60 * 1000000ull; run(4000);
      check(sim::openReq >= r0 + 4 && screen == SCR_HAM_OPEN && openSelIndex() < 0 && openPage == 0, "when the shown opening has left the feed, the page returns to the list (page number corrected)"); }
    // the old buttons at their new places
    tap(OPB_ALERT_X + 60, SATB_Y + 30); check(openAlert == (uint8_t)((keepAlert + 1) % 4) && screen == SCR_HAM_OPEN, "ALERT at its new place"); { int g = 0; while (openAlert != keepAlert && g++ < 4) tap(OPB_ALERT_X + 60, SATB_Y + 30); }
    { const int r0 = sim::openReq; sim::us += 121ull * 1000000ull; tap(OPB_UPD_X + 50, SATB_Y + 30); run(3000); check(sim::openReq > r0, "UPDATE at its new place"); }
    tap(OPB_BACK_X + 40, SATB_Y + 30); check(screen == SCR_PROP_MENU, "BACK -> PROPAGATION tiles");
    // put everything back
    homeLat = hla; homeLon = hlo; sim::openKN = keepKN; sim::openKmOff = false; stationCount = sc0; openAlert = keepAlert; if (hadOpal) sim::nvs["airradar/opal"] = keepOpal; else sim::nvs.erase("airradar/opal");
    openFetchedUnix = 0; openTriedUnix = 0; openCount = 0; openPage = 0; openSelId = 0; showScreen(SCR_HOME); run(300);
  }
  { // v5.37: places of the stations in an opening, learnt from their own APRS beacons (budlist filter on APRS-IS)
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    const double hla = homeLat, hlo = homeLon; const std::string keepKN = sim::openKN; const int sc0 = stationCount, ac0 = sim::aprsConnects, fp0 = sim::aprsFeedPos; const uint32_t pk0 = aprsPackets; const bool bg0 = bgAprs;
    char keepCall[sizeof(cfgCall)]; strcpy(keepCall, cfgCall);
    homeLat = 39.93; homeLon = 32.86; strcpy(cfgCall, "TA6SST"); bgAprs = false; openPosN = 0; openBudWant[0] = 0; openBudSent[0] = 0; openBudSentMs = 0;
    const time_t t0 = (time_t)sim_time(0);
    auto entry = [&](int i, const char* sq, const char* summary) { const time_t t = t0 - (time_t)(i + 1) * 600; struct tm tmv; gmtime_r(&t, &tmv); char iso[32]; strftime(iso, sizeof(iso), "%Y-%m-%dT%H:%M:%SZ", &tmv);
      char idb[16]; snprintf(idb, sizeof idb, "%u", 1799000100u - (unsigned)i);
      return std::string("<entry>\n<id>tag:aprsagent.com,2026:prop/KN/") + idb + "</id>\n<updated>" + iso + "</updated>\n<link href=\"https://map.aprsagent.com/?q=" + sq + "\"/>\n<summary>" + summary + " AI reading (automated): [tropo/medium] test</summary>\n</entry>\n"; };
    sim::openKN = std::string("<feed>\n") + entry(0, "KM56", "YM4SRC &#8594; 5B4CY-1 292 km; OD5RI-10 &#8594; 5B4CY-1 283 km.") + entry(1, "KN41", "TA1ABC &#8594; TA2XYZ-10 410 km; VEGAS &#8594; TA6SST-9 300 km; TA6SST &#8594; YM4SRC 388 km.") + "</feed>"; sim::openKmOff = true;
    // which names go into the filter
    check(openBudCallOk("YM4SRC") && openBudCallOk("5B4CY-1") && !openBudCallOk("VEGAS") && !openBudCallOk("TA6SST") && !openBudCallOk("TA6SST-9") && !openBudCallOk("AB") && !openBudCallOk("TA1ABCDEFG") && !openBudCallOk("TA1*") && !openBudCallOk("TA 1A") && openBudCallOk("TA6SS-1"), "filter entries: real callsigns only, never our own, no wildcards");
    setMode(MODE_HOME); openFetchedUnix = 0; openTriedUnix = 0; openPage = 0; aprsNextTryMs = millis();
    (showScreen(SCR_PROP_MENU), tapTile(3, HAM_Y0)); check(screen == SCR_HAM_OPEN && aprsActive(), "OPENINGS page: APRS-IS is wanted while it is open"); run(9000);
    check(openCount == 2 && !strcmp(openBudWant, "b/5B4CY-1/OD5RI-10/TA1ABC/TA2XYZ-10/YM4SRC"), "the stations of the openings, in alphabetical order (VEGAS and our own callsign left out)");
    check(aprsState == APRS_ONLINE && !strcmp(openBudSent, openBudWant) && strstr(aprsLogin, " filter r/39.9300/32.8600/") != nullptr && strstr(aprsLogin, " g/TA6SST/BLN* b/5B4CY-1/OD5RI-10/TA1ABC/TA2XYZ-10/YM4SRC\r\n") != nullptr && openBudCount() == 5, "APRS-IS login: the usual range filter plus b/ with those five stations");
    printf("  %s", aprsLogin);
    check(openBudHas("YM4SRC") && openBudHas("5b4cy-1") && !openBudHas("YM4SR") && !openBudHas("YM4SRC-1") && !openBudHas("TA2XYZ") && !openBudHas(""), "exact callsigns only (an SSID is part of the name)");
    run(4000); const int scA = stationCount; const uint32_t pkA = aprsPackets;
    // a far station of an opening sends its position: the place is learnt, nothing else changes
    { const size_t n0 = sim::serialLog.size(); char l[128];
      check(!openStationLine("YM4SRC", true, l, sizeof l) && !strcmp(l, "FROM YM4SRC (Turkey): waiting for its APRS beacon"), "before its beacon: waiting, nothing guessed");
      sim::aprsRx += "YM4SRC>APRS,TCPIP*,qAC,T2TEST:!3653.00N/03042.00E#Antalya digi\r\n"; run(1500);
      check(openPosFind("YM4SRC") >= 0 && said(n0, "Acilis istasyonu yeri: YM4SRC") == 1 && stationCount == scA && aprsPackets == pkA && aprsFindStation("YM4SRC") < 0, "its beacon from outside the map area: place kept, but no station on the map and no packet counted");
      check(openStationLine("YM4SRC", true, l, sizeof l) && !strncmp(l, "FROM YM4SRC (Turkey): KM56iv near Antalya, 388 km SSW of you", 60), "the details page can now say where it is"); printf("  %s\n", l);
      check(openBudLine("YM4SRC>APRS,WIDE1-1,qAR,TA4XXX-10:T#005,199,000,255,073,123,00000000", millis()) && openBudLine("YM4SRC>APRS,TCPIP*,qAC,T2TEST:>status text", millis()), "its telemetry and status packets are dropped too (not in NETWORK lists, not in RF LINKS)");
      check(!openBudLine("YM4SRC>APRS,TCPIP*,qAC,T2TEST::TA6SST   :hello{12", millis()) && !openBudLine("YM4SRC>APRS,TCPIP*,qAC,T2TEST::BLN1     :net tonight", millis()), "a message or bulletin from such a station is never dropped");
      check(!openBudLine("TA9ZZZ>APRS,TCPIP*,qAC,T2TEST:!3653.00N/03042.00E#far, not asked for", millis()) && !openBudLine("# aprsc 2.1", millis()) && !openBudLine("garbage without a path", millis()), "packets of other stations are handled as before");
      // inside the map area: learnt and handled normally
      sim::aprsRx += "TA2XYZ-10>APRS,TCPIP*,qAC,T2TEST:!3956.00N/03252.00E#Ankara igate\r\n"; run(1500);
      check(openPosFind("TA2XYZ-10") >= 0 && stationCount == scA + 1 && aprsFindStation("TA2XYZ-10") >= 0 && aprsPackets == pkA + 1, "a station of an opening inside the map area: place kept and shown on the map as always");
      check(!openBudLine("TA2XYZ-10>APRS,TCPIP*,qAC,T2TEST:>igate status", millis()), "and its other packets are handled as before");
      // an object reported by such a station is not the station's place
      const int pn = openPosN; check(openBudLine("OD5RI-10>APRS,TCPIP*,qAC,T2TEST:;RPT-LEB  *111111z3353.00N/03530.00Er145.600MHz", millis()) && openPosN == pn && openPosFind("OD5RI-10") < 0, "an object sent by such a station: not taken as the station's own place");
      check(openStationLine("5B4CY-1", false, l, sizeof l) == false && !strcmp(l, "TO   5B4CY-1 (Cyprus): waiting for its APRS beacon") && !openStationLine("VEGAS", true, l, sizeof l) && !strcmp(l, "FROM VEGAS: position not known to this device"), "stations not heard yet: waiting; a name that is not asked for: not known"); }
    // friend alert still works for a station that is only here because of the filter
    { if (!friendLoaded) friendLoad(); const size_t n0 = sim::serialLog.size(); const int fc0 = friendN, fn0 = friendNew; const uint8_t fa0 = friendAlert; const FriendRec f0 = friends[0];
      if (friendN == 0) friendN = 1; memset(&friends[0], 0, sizeof(FriendRec)); strcpy(friends[0].call, "5B4CY-1"); friendAlert = FRA_SILENT;
      sim::aprsRx += "5B4CY-1>APRS,TCPIP*,qAC,T2TEST:!3456.00N/03252.00E#Cyprus igate\r\n"; run(1500);
      check(openPosFind("5B4CY-1") >= 0 && aprsFindStation("5B4CY-1") < 0 && said(n0, "Arkadas uyarisi: 5B4CY-1") == 1, "a friend heard only through this filter: the friend alert still fires (it goes by callsign, not by area)");
      friends[0] = f0; friendN = fc0; friendAlert = fa0; friendNew = fn0; }
    // the details page: status line, redraw when a place arrives
    tap(240, OPEN_Y0 + 20); check(screen == SCR_HAM_OPEN_DET && aprsActive() && aprsState == APRS_ONLINE, "details page: APRS-IS stays connected"); run(2500); shot("146_open_detail_places");
    { int over = 0; for (int yy = 46; yy < 400; yy++) { for (int xx = 6; xx < 13; xx++) if (lcd.readPixel(xx, yy) != 0) over++; for (int xx = 467; xx < 474; xx++) if (lcd.readPixel(xx, yy) != 0) over++; } check(over == 0, "no text of the details page runs into the frame"); }
    { openPosDirty = false; const uint32_t d0 = openDetDrawMs; sim::aprsRx += "OD5RI-10>APRS,TCPIP*,qAC,T2TEST:!3353.00N/03530.00E#Beirut\r\n"; run(3000);
      check(openPosFind("OD5RI-10") >= 0 && openDetDrawMs != d0 && !openPosDirty, "a place that arrives while the page is open is drawn within seconds"); shot("147_open_detail_all_known");
      const uint32_t d1 = openDetDrawMs; sim::aprsRx += "OD5RI-10>APRS,TCPIP*,qAC,T2TEST:!3353.00N/03530.00E#Beirut\r\n"; run(3000); check(openDetDrawMs == d1, "the same place again: no redraw"); }
    // the list changes: the filter follows, but not more often than every five minutes
    // (the test server sends no keepalive lines by itself; without them the device rightly reconnects after 90 s of silence)
    auto idle = [&](int seconds) { for (int k = 0; k < seconds / 20; k++) { sim::aprsRx += "# aprsc keepalive\r\n"; run(20000); } };
    { const int c0 = sim::aprsConnects; sim::openKN = std::string("<feed>\n") + entry(0, "KM56", "YM4SRC &#8594; 5B4CY-1 292 km.") + entry(1, "KN50", "TA2AAA &#8594; TA7BBB-1 512 km.") + "</feed>";
      idle(140); tap(SP3_BACK_X + 60, SATB_Y + 30); tap(OPB_UPD_X + 50, SATB_Y + 30); run(5000);
      check(!strcmp(openBudWant, "b/5B4CY-1/TA2AAA/TA7BBB-1/YM4SRC") && strcmp(openBudSent, openBudWant) != 0 && sim::aprsConnects == c0 && aprsState == APRS_ONLINE, "new openings: the wanted filter changes, the connection is left alone for now");
      idle(200); run(9000);
      check(sim::aprsConnects == c0 + 1 && aprsState == APRS_ONLINE && !strcmp(openBudSent, "b/5B4CY-1/TA2AAA/TA7BBB-1/YM4SRC") && strstr(aprsLogin, " b/5B4CY-1/TA2AAA/TA7BBB-1/YM4SRC\r\n") != nullptr, "five minutes after the last login: one reconnect with the new filter");
      check(openPosFind("YM4SRC") >= 0 && openPosFind("OD5RI-10") >= 0, "places already learnt are kept");
      const int c1 = sim::aprsConnects, r1 = sim::openReq; idle(31 * 60); check(sim::openReq > r1 && sim::aprsConnects == c1 && aprsState == APRS_ONLINE, "the same list again after the next 30-minute refresh: no reconnect"); }
    // at most twenty callsigns; the newest openings first
    { std::string big = "<feed>\n"; for (int i = 0; i < 12; i++) { char sm[96]; snprintf(sm, sizeof sm, "TA%dAA%c &#8594; TA%dBB%c-%d 3%02d km.", i % 10, 'A' + i, (i + 3) % 10, 'A' + i, i + 1, i); big += entry(i, "KN41", sm); } big += "</feed>"; sim::openKN = big;
      idle(140); tap(OPB_UPD_X + 50, SATB_Y + 30); run(5000);
      int tok = 0; for (const char* p = openBudWant; *p; p++) if (*p == '/') tok++;
      check(openCount == 12 && tok == OPEN_BUD_MAX && strlen(openBudWant) < sizeof(openBudWant) - 1 && strstr(openBudWant, "TA0AAA") != nullptr && strstr(openBudWant, "TA9AAJ") != nullptr && strstr(openBudWant, "TA0AAK") == nullptr, "24 stations in the list: the 20 of the newest ten openings are asked for");
      char lg[(sizeof(char) * (420))]; snprintf(lg, sizeof lg, "user %s pass %d vers HamDeckESP32 %s filter r/%.4f/%.4f/%d g/%s/BLN* %s\r\n", "TA6SST-15", 12345, FW_VERSION, -39.1234, -132.1234, 5000, "TA6SST-15", openBudWant); check(strlen(lg) < (sizeof(char) * (420)) - 20 && strlen(lg) < 500, "the longest login line fits the buffer and the APRS-IS line limit"); }
    // the place memory is bounded
    { openPosN = 0; for (int i = 0; i < OPEN_POS_MAX + 3; i++) { char c[10]; snprintf(c, sizeof c, "TA1Q%02d", i); openPosStore(c, 40.0f + i * 0.01f, 30.0f, 1000u + (uint32_t)i); }
      check(openPosN == OPEN_POS_MAX && openPosFind("TA1Q00") < 0 && openPosFind("TA1Q02") < 0 && openPosFind("TA1Q03") >= 0 && openPosFind("TA1Q34") >= 0, "place memory full: the oldest entries make room"); openPosN = 0; }
    // leaving the pages: APRS-IS is closed again (no background setting, not in APRS mode)
    tap(OPB_BACK_X + 40, SATB_Y + 30); check(screen == SCR_PROP_MENU && !aprsActive(), "BACK to the tiles: APRS-IS no longer wanted"); run(1500); check(aprsState != APRS_ONLINE, "and the connection is closed");
    // put everything back
    homeLat = hla; homeLon = hlo; sim::openKN = keepKN; sim::openKmOff = false; strcpy(cfgCall, keepCall); bgAprs = bg0; stationCount = sc0; sim::aprsConnects = ac0; sim::aprsFeedPos = fp0; aprsPackets = pk0; aprsNextTryMs = millis();
    openFetchedUnix = 0; openTriedUnix = 0; openCount = 0; openPage = 0; openSelId = 0; openPosN = 0; openBudWant[0] = 0; openBudSent[0] = 0; openBudSentMs = 0; openPosSaveDue = false; openPosEverSaved = false; openPosSavedMs = 0; sim::nvs.erase("airradar/opos"); showScreen(SCR_HOME); run(300);
  }
  { // v5.38 (small additions): X-ray class on ALL VIEW; the places learnt for openings survive a restart
    auto lit = [](int x0, int y0, int w, int h) { int n = 0; for (int yy = y0; yy < y0 + h; yy++) for (int xx = x0; xx < x0 + w; xx++) if (lcd.readPixel(xx, yy) != 0) n++; return n; };
    // --- X-ray line of the ALL VIEW panel
    { char keepNow[sizeof(propXrNow)], keepMax[sizeof(propXrMax)]; strcpy(keepNow, propXrNow); strcpy(keepMax, propXrMax); const uint32_t kt = propXrTagUnix, km = propXrMaxUnix; const float kbz = propBz; const uint32_t kf = propFetchedUnix;
      const uint32_t now = (uint32_t)sim_time(0); char x[40];
      propXrNow[0] = 0; propXrTagUnix = 0; check(propXrayShort(x, sizeof x) == 0 && x[0] == 0, "no X-ray data: nothing to show");
      strcpy(propXrNow, "B4.6"); strcpy(propXrMax, "C9.7"); propXrTagUnix = now - 300; propXrMaxUnix = now - 7200; check(propXrayShort(x, sizeof x) == 1 && !strcmp(x, "X-ray B4.6, last flare C9.7"), "quiet Sun: class and the last flare");
      propXrMaxUnix = now - 3 * 86400; propXrTagUnix = now - 300; check(propXrayShort(x, sizeof x) == 1 && !strcmp(x, "X-ray B4.6"), "a flare of days ago is left out of the short line");
      strcpy(propXrNow, "M2.1"); check(propXrayShort(x, sizeof x) == 2 && !strcmp(x, "X-ray M2.1: weak HF fade possible") && strlen(x) <= 34, "M1 to M4 now: the weaker note");
      strcpy(propXrNow, "X12.5"); check(propXrayShort(x, sizeof x) == 3 && !strcmp(x, "X-RAY X12.5: HF fade-out likely") && strlen(x) <= 34, "M5 and above now: fade-out warning, fits the panel");
      propXrTagUnix = now - 2 * 3600; check(propXrayShort(x, sizeof x) == 1, "a measurement older than an hour does not warn");
      // on the page: the fourth line of the first panel, and the page notices a change
      setMode(MODE_HOME); propFetchedUnix = now; propBz = 2.0f; strcpy(propXrNow, "B4.6"); propXrTagUnix = now - 300; propXrMaxUnix = now - 7200; showScreen(SCR_PROP_ALL); run(200);
      const uint32_t s1 = propAllSignature(); const int l1 = lit(PA_X0 + 8, PA_Y0 + 96, 208, 8); check(l1 > 100, "ALL VIEW: the X-ray class is on the first panel"); shot("148_prop_all_xray");
      strcpy(propXrNow, "X1.2"); const uint32_t s2 = propAllSignature(); check(s1 != s2, "a new X-ray class makes the page redraw"); run(2500);
      { int red = 0; for (int yy = PA_Y0 + 96; yy < PA_Y0 + 104; yy++) for (int xx = PA_X0 + 8; xx < PA_X0 + 216; xx++) if (lcd.readPixel(xx, yy) == uiRgb(255, 80, 80)) red++; check(red > 100, "an X-class flare now: the line turns red"); } shot("149_prop_all_xray_flare");
      propBz = -8.0f; strcpy(propXrNow, "B4.6"); showScreen(SCR_PROP_ALL); run(200);
      { int yel = 0; for (int yy = PA_Y0 + 96; yy < PA_Y0 + 104; yy++) for (int xx = PA_X0 + 8; xx < PA_X0 + 216; xx++) if (lcd.readPixel(xx, yy) == (uint16_t)TFT_YELLOW) yel++; check(yel > 100, "quiet X-ray but Bz south: the Bz note keeps the line (as before)"); }
      strcpy(propXrNow, keepNow); strcpy(propXrMax, keepMax); propXrTagUnix = kt; propXrMaxUnix = km; propBz = kbz; propFetchedUnix = kf; showScreen(SCR_HOME); run(200); }
    // --- places of the opening stations are stored
    { const double hla = homeLat, hlo = homeLon; homeLat = 39.93; homeLon = 32.86; sim::nvs.erase("airradar/opos");
      openPosN = 0; openPosLoaded = true; openPosSaveDue = false; openPosEverSaved = false; openPosSavedMs = 0;
      openPosStore("YM4SRC", 36.8833f, 30.70f, millis()); check(openPosSaveDue && sim::nvs.count("airradar/opos") == 0, "a newly learnt place: to be stored, but not at once"); run(30000); check(sim::nvs.count("airradar/opos") == 0, "(still waiting: several places are written together)");
      openPosStore("5B4CY-1", 34.93f, 32.87f, millis()); run(35000); check(sim::nvs.count("airradar/opos") == 1 && sim::nvs["airradar/opos"].size() == 2 * sizeof(OpenPosStored) && !openPosSaveDue, "a minute after the first one: both stored in one write");
      const std::string blob1 = sim::nvs["airradar/opos"];
      openPosStore("YM4SRC", 36.8900f, 30.71f, millis()); check(!openPosSaveDue, "the same station a few hundred metres away: no new write");
      openPosStore("OD5RI-10", 33.88f, 35.50f, millis()); run(90000); check(sim::nvs["airradar/opos"] == blob1 && openPosSaveDue, "another new place within five minutes of the last write: waits");
      run(4 * 60 * 1000); check(sim::nvs["airradar/opos"].size() == 3 * sizeof(OpenPosStored) && !openPosSaveDue, "five minutes after the last write: stored");
      // restart: the table is empty, the stored places come back
      openPosN = 0; openPosLoaded = false; openPosSaveDue = false; char l[128];
      check(openPosFind("YM4SRC") >= 0 && openPosN == 3 && fabsf(openPosTab[openPosFind("OD5RI-10")].lat - 33.88f) < 0.001f && openPosTab[openPosFind("YM4SRC")].ms == 0, "after a restart the stored places are loaded");
      check(openStationLine("YM4SRC", true, l, sizeof l) && !strncmp(l, "FROM YM4SRC (Turkey): KM56iv near Antalya, ", 43) && strstr(l, "d ago") == nullptr, "and shown as before (learnt within the last day: no age note)");
      openPosTab[openPosFind("5B4CY-1")].unix = (uint32_t)sim_time(0) - 3 * 86400 - 100; check(openStationLine("5B4CY-1", false, l, sizeof l) && strstr(l, " of you, 3 d ago") != nullptr, "a place learnt days ago says how old it is"); printf("  %s\n", l);
      openPosStore("5B4CY-1", 34.93f, 32.87f, millis()); check(openStationLine("5B4CY-1", false, l, sizeof l) && strstr(l, "d ago") == nullptr && openPosDirty, "heard again: the age note goes");
      // damaged or empty store
      openPosN = 0; openPosLoaded = false; sim::nvs["airradar/opos"] = std::string("short"); check(openPosFind("YM4SRC") < 0 && openPosN == 0, "a damaged store is ignored");
      openPosN = 0; openPosLoaded = false; { OpenPosStored bad[2]; memset(bad, 0, sizeof bad); strcpy(bad[0].call, "TA1BAD"); bad[0].lat = 200.0f; bad[0].lon = 30.0f; strcpy(bad[1].call, "TA1OK"); bad[1].lat = 40.0f; bad[1].lon = 30.0f; sim::nvs["airradar/opos"] = std::string((const char*)bad, sizeof bad); }
      check(openPosFind("TA1OK") >= 0 && openPosFind("TA1BAD") < 0 && openPosN == 1, "an impossible latitude in the store is skipped, the rest is kept");
      openPosN = 0; openPosSaveDue = false; openPosDirty = false; openPosEverSaved = false; openPosSavedMs = 0; sim::nvs.erase("airradar/opos"); homeLat = hla; homeLon = hlo; }
  }
  { // v5.39: gliders (Open Glider Network) and balloons (SondeHub) as extra targets on the aircraft radar
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    auto countSrc = [](int src) { int n = 0; for (int i = 0; i < planeCount; i++) if (planes[i].src == src) n++; return n; };
    auto findFlight = [](const char* f) { for (int i = 0; i < planeCount; i++) if (!strcmp(planes[i].flight, f)) return i; return -1; };
    auto anyField = [](const AircraftPoint& p, const char* s) { return strstr(p.flight, s) || strstr(p.hex, s) || strstr(p.reg, s) || strstr(p.callsign, s) || strstr(p.desc, s) || strstr(p.owner, s) || strstr(p.typeCode, s); };
    const double hla = homeLat, hlo = homeLon; homeLat = 41.0; homeLon = 29.0; ognLoad(); const bool on0 = ognOn; const bool hadNvs = sim::nvs.count("airradar/ogn") > 0;
    static const char* const G1 = "FLRDD89C9>OGFLR,qAS,LTBA:/115054h4103.00N/02906.00E'260/072/A=004921 !W10! id06DD89C9 +198fpm -0.8rot 7.0dB 0e +0.7kHz gps2x3";
    static const char* const G2 = "FLRDDAAAA>OGFLR,qAS,LTBA:/115055h4106.00N/02854.00E'090/055/A=003300 id06DDAAAA +010fpm +0.0rot 9.0dB 0e +0.1kHz";
    static const char* const G3 = "FNT3F00B1>OGNFNT,qAS,LTBA:/115056h4057.00N/02903.00E'180/018/A=002625 id1E3F00B1 -454fpm";
    static const char* const G4 = "FLRDDCCCC>OGFLR,qAS,LTBA:/115057h4101.50N/02910.00E'045/060/A=002000 id0ADDCCCC +600fpm";
    static const char* const G5 = "ICA4BB27A>OGADSB,qAS,LTBA:/115058h4107.31N/02804.96E'083/273/A=009225 id214BB27A +000fpm";
    // --- the packet reader
    ognN = 0; ognDdbN = 0; ognOn = false;
    check(ognLine(G1, 1000) && ognN == 1 && !strcmp(ognTab[0].id, "DD89C9") && ognTab[0].acType == 1 && ognTab[0].addrType == 2 && fabsf(ognTab[0].lat - (41.05f + 1.0f / 60000.0f)) < 2e-4f && fabsf(ognTab[0].lon - 29.10f) < 2e-4f && ognTab[0].altFt == 4921 && ognTab[0].climbFpm == 198 && ognTab[0].speedKt == 72.0f && ognTab[0].trackDeg == 260.0f, "an OGN aircraft beacon: device, type, place, height, climb, speed, track");
    check(ognLine(G1, 2000) && ognN == 1 && ognTab[0].ms == 2000, "the same device again updates its row");
    check(!ognLine("LTBA>OGNSDR,TCPIP*,qAC,GLIDERN2:/132201h4058.61N/02848.58E&/A=000163", 2000) && !ognLine("LTBA>OGNSDR,TCPIP*,qAC,GLIDERN2:>132201h v0.3.2.RPI-GPU CPU:0.7 RAM:740.5/968.2MB id06DD0000", 2000) && !ognLine("# aprsc 2.1.19-g730c5c0 14 Dec 2026 12:00:00 GMT GLIDERN2 1.2.3.4:14580", 2000) && ognN == 1, "receiver beacons and server lines are not aircraft");
    check(!ognLine("FLRDD1111>OGFLR,qAS,LTBA:/115054h4103.00N/02906.00E'260/072/A=004921 id86DD1111 +198fpm", 2000) && !ognLine("FLRDD2222>OGFLR,qAS,LTBA:/115054h4103.00N/02906.00E'260/072/A=004921 id46DD2222 +198fpm", 2000) && ognN == 1, "a packet flagged stealth or no-track is dropped at once");
    check(!ognLine("OGN3E0001>OGNTRK,qAS,LTBA:/115054h4103.00N/02906.00E'000/000/A=000300 id3E3E0001", 2000) && !ognLine("FLRDD3333>OGFLR,qAS,LTBA:/115054h4103.00N/02906.00E'260/072/A=004921 no identity here", 2000) && !ognLine("FLRDD3333>OGFLR,qAS,LTBA:/115054h41AB.00N/02906.00E'260/072/A=004921 id06DD3333", 2000) && !ognLine("FLRDD3333>OGFLR,qAS,LTBA:>status only id06DD3333", 2000) && ognN == 1, "static objects, packets without an id and damaged positions are ignored");
    check(ognLine("FLRDD4444>OGFLR,qAS,SCEL:/115054h3330.00S/07045.00W'010/040/A=010000 id1EDD4444 -454fpm", 2000) && ognN == 2 && fabsf(ognTab[1].lat + 33.5f) < 1e-3f && fabsf(ognTab[1].lon + 70.75f) < 1e-3f && ognTab[1].acType == 7 && ognTab[1].climbFpm == -454, "south / west and a sinking paraglider are read correctly");
    // --- privacy: nothing is shown before the device database has answered, and never against the owner's choice
    { AircraftPoint* arr = (AircraftPoint*)calloc(MAX_PLANES, sizeof(AircraftPoint)); const float r0 = rangeKm; rangeKm = 100.0f; ognN = 0; ognDdbN = 0; const uint32_t now = millis() + 5000;
      ognLine(G1, now); ognLine(G2, now); ognLine(G3, now); ognLine(G4, now);
      check(ognN == 4 && ognShowState("DD89C9") == 0 && xtInject(arr, 0, 0, now) == 0, "not yet looked up in the device database: nothing on the radar");
      ognDdb[ognDdbSlot("DD89C9", now)].state = DDB_ASKED; check(ognShowState("DD89C9") == 0 && xtInject(arr, 0, 0, now) == 0, "asked, no answer yet: still hidden");
      { OgnDdbRec& d = ognDdb[ognDdbFind("DD89C9")]; d.state = DDB_REG; d.tracked = true; d.identified = true; strcpy(d.reg, "TC-PAB"); strcpy(d.cn, "AB"); strcpy(d.model, "ASK-21"); }
      { OgnDdbRec& d = ognDdb[ognDdbSlot("DDAAAA", now)]; d.state = DDB_REG; d.tracked = false; d.identified = true; strcpy(d.reg, "TC-PZZ"); strcpy(d.cn, "ZZ"); }
      ognDdb[ognDdbSlot("3F00B1", now)].state = DDB_NOT_REG;
      { OgnDdbRec& d = ognDdb[ognDdbSlot("DDCCCC", now)]; d.state = DDB_REG; d.tracked = true; d.identified = false; strcpy(d.reg, "TC-TOW"); strcpy(d.model, "PA-18"); }
      check(ognShowState("DD89C9") == 2 && ognShowState("DDAAAA") == -1 && ognShowState("3F00B1") == 1 && ognShowState("DDCCCC") == 1, "database answers: identified / owner does not want tracking / not registered / tracked but not identified");
      const int n = xtInject(arr, 0, 0, now); check(n == 3, "three of the four go to the radar: the one whose owner opted out never does");
      { bool leak = false, zz = false; for (int i = 0; i < n; i++) { if (anyField(arr[i], "DD89C9") || anyField(arr[i], "DDAAAA") || anyField(arr[i], "3F00B1") || anyField(arr[i], "DDCCCC")) leak = true; if (anyField(arr[i], "ZZ") || anyField(arr[i], "TC-PZZ") || anyField(arr[i], "TC-TOW") || anyField(arr[i], "PA-18")) zz = true; }
        check(!leak && !zz, "no device address on the screen; nothing of the hidden or the unidentified aircraft's registration"); }
      { const AircraftPoint& a = arr[0]; check(a.src == AC_SRC_OGN && !strcmp(a.flight, "AB") && !strcmp(a.reg, "TC-PAB") && !strcmp(a.desc, "ASK-21") && !strcmp(a.typeCode, "GLID") && !strcmp(a.owner, "via OGN glidernet.org") && a.altitudeFt == 4921 && a.vertRateFpm == 198 && a.distanceKm > 8.0f && a.distanceKm < 12.0f && a.bearingDeg > 40.0f && a.bearingDeg < 70.0f && !a.onGround && !a.coasting, "identified glider: competition number, registration, model, source named"); }
      { const AircraftPoint& a = arr[1]; check(!strcmp(a.flight, "PARA") && a.reg[0] == 0 && !strcmp(a.desc, "Paraglider") && a.vertRateFpm == -454, "unregistered: shown by its type only"); }
      { const AircraftPoint& a = arr[2]; check(!strcmp(a.flight, "TOW") && a.reg[0] == 0 && !strcmp(a.desc, "Tow plane"), "registered but not to be identified: type only"); }
      rangeKm = 8.0f; check(xtInject(arr, 0, 0, now) == 1 && !strcmp(arr[0].flight, "PARA"), "outside the radar range: not added"); rangeKm = 100.0f;
      check(xtInject(arr, 0, 0, now + OGN_STALE_MS + 1000) == 0, "not heard for two minutes: gone from the radar");
      ognLine(G5, now); ognDdb[ognDdbSlot("4BB27A", now)].state = DDB_NOT_REG; memset(&arr[0], 0, sizeof(AircraftPoint)); strcpy(arr[0].hex, "4bb27a");
      check(xtInject(arr, 1, 1, now) == 4 && xtInject(arr, 1, 0, now) == 5, "an aircraft that ADS-B already shows (same ICAO address) is not drawn twice");
      rangeKm = r0; free(arr); ognN = 0; ognDdbN = 0; }
    // --- on the device: default off, the page, the connection
    setMode(MODE_HOME); tapHome(0); run(4000); const int c0 = sim::ognConnects;
    check(appMode == MODE_RADAR && !ognOn && !ognWanted() && sim::ognConnects == c0 && sim::ddbReq == 0 && sim::sondeReq == 0, "RADAR mode with OGN off (the default): no connection, no lookups");
    showScreen(SCR_MENU); tapMenu(4); check(screen == SCR_AIR_XTRA, "RADAR MENU > GLIDERS"); run(3000); check(sim::ognConnects == c0 && sim::sondeReq == 0, "opening the page asks nobody anything"); shot("150_air_xtra_off");
    sim::ddbCode = 500; sim::ddbBody = R"J({"devices":[{"device_type":"F","device_id":"DD89C9","aircraft_model":"ASK-21","registration":"TC-PAB","cn":"AB","tracked":"Y","identified":"Y","aircraft_type":"1"},{"device_type":"F","device_id":"DDAAAA","aircraft_model":"Discus","registration":"TC-PZZ","cn":"ZZ","tracked":"N","identified":"Y","aircraft_type":"1"},{"device_type":"F","device_id":"DDCCCC","aircraft_model":"PA-18","registration":"TC-TOW","cn":"","tracked":"Y","identified":"N","aircraft_type":"2"},{"device_type":"F","device_id":"DD0000","aircraft_model":"not asked","registration":"X","cn":"X","tracked":"Y","identified":"Y","aircraft_type":"1"}]})J";
    tap(SP3_DOP_X + 60, SATB_Y + 30); check(ognOn && sim::nvs["airradar/ogn"] == "1" && screen == SCR_AIR_XTRA, "OGN ON, stored"); run(6000);
    check(sim::ognConnects == c0 + 1 && ognState == OGN_ONLINE && sim::ognTx.find("user HD") == 0 && sim::ognTx.find(" pass -1 vers HamDeckESP32 " FW_VERSION " filter r/41.0000/29.0000/") != std::string::npos && sim::ognTx.find("TA") == std::string::npos, "read-only login to the OGN server with a range filter; no callsign is sent");
    printf("  %s", sim::ognTx.c_str());
    auto feed = [&]() { sim::ognRx += std::string(G1) + "\r\n" + G2 + "\r\n" + G3 + "\r\n" + G4 + "\r\n" + G5 + "\r\nLTBA>OGNSDR,TCPIP*,qAC,GLIDERN2:/132201h4058.61N/02848.58E&/A=000163\r\n# aprsc keepalive\r\n"; };
    auto ognIdle = [&](int seconds) { for (int k = 0; k < seconds / 20; k++) { feed(); run(20000); } };
    feed(); run(3000);
    check(ognN == 5 && sim::ddbReq == 1 && sim::ddbUrl.find("?j=1&t=1&device_id=") != std::string::npos && sim::ddbUrl.find("DD89C9") != std::string::npos && sim::ddbUrl.find("3F00B1") != std::string::npos && ognDdbHttp == 500, "five aircraft heard; only their device ids are looked up in the device database");
    { int sh, hi, wa; ognCounts(sh, hi, wa); check(sh == 0 && wa == 5 && countSrc(AC_SRC_OGN) == 0, "database not reachable: everything stays hidden"); } shot("151_air_xtra_ddb_down");
    sim::ddbCode = 200; ognIdle(140);
    { int sh, hi, wa; ognCounts(sh, hi, wa); check(sim::ddbReq == 2 && ognDdbHttp == 0 && sh == 3 && hi == 1 && wa == 0 && ognShowState("4BB27A") == 1 && ognDdbFind("DD0000") < 0, "two minutes later the lookup works: 3 shown, 1 hidden by its owner's choice, 1 already on the radar from ADS-B; a record we did not ask for is not kept"); }
    run(12000); shot("152_air_xtra_gliders");
    check(countSrc(AC_SRC_OGN) == 3 && findFlight("AB") >= 0 && findFlight("PARA") >= 0 && findFlight("TOW") >= 0 && findFlight("ZZ") < 0, "on the radar: the three that may be shown and are not already there from ADS-B");
    { const int r1 = sim::ddbReq; ognIdle(120); check(sim::ddbReq == r1, "known devices are not looked up again"); }
    check(sim::ognTx.find("#keepalive") != std::string::npos, "a keepalive line goes to the server every four minutes");
    // radar and details
    showScreen(SCR_RADAR); feed(); run(12000); shot("153_radar_gliders");
    { const int gi = findFlight("AB"); const int rt0 = sim::routes; check(gi >= 0, "(glider in the list)"); if (gi >= 0) { openDetail(gi, true); run(3000); check(screen == SCR_DETAIL && selPlane.src == AC_SRC_OGN && sim::routes == rt0, "details of a glider: no route lookup, its identity goes to no other service"); shot("154_glider_detail"); }
      showScreen(SCR_RADAR); run(500); }
    // --- balloons: asked only when UPDATE is pressed
    { const time_t t0 = (time_t)sim_time(0); auto iso = [&](int ago) { const time_t t = t0 - ago; struct tm tmv; gmtime_r(&t, &tmv); char b[40]; strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S.000000Z", &tmv); return std::string(b); };
      sim::sondeBody = std::string("{\"S1234567\":{\"serial\":\"S1234567\",\"type\":\"RS41\",\"subtype\":\"RS41-SGP\",\"lat\":41.30,\"lon\":29.40,\"alt\":18450.3,\"vel_v\":5.2,\"vel_h\":12.0,\"heading\":95.0,\"frequency\":404.0,\"datetime\":\"") + iso(180) + "\"},"
        "\"T9990001\":{\"" + iso(4000) + "\":{\"serial\":\"T9990001\",\"type\":\"DFM\",\"lat\":40.10,\"lon\":28.00,\"alt\":900.0,\"vel_v\":-9.0,\"datetime\":\"" + iso(4000) + "\"},\"" + iso(3000) + "\":{\"serial\":\"T9990001\",\"type\":\"DFM\",\"lat\":40.20,\"lon\":28.10,\"alt\":350.0,\"vel_v\":-6.0,\"datetime\":\"" + iso(3000) + "\"}},"
        "\"BAD1\":{\"serial\":\"BAD1\",\"lat\":120.0,\"lon\":29.0,\"datetime\":\"" + iso(60) + "\"},\"FAR1\":{\"serial\":\"FAR1\",\"lat\":50.0,\"lon\":10.0,\"alt\":1.0,\"datetime\":\"" + iso(60) + "\"}}";
      sim::sondeAmaBody = std::string("{\"TA1BAL-11\":{\"payload_callsign\":\"TA1BAL-11\",\"lat\":40.90,\"lon\":29.30,\"alt\":9000,\"datetime\":\"") + iso(60) + "\"}}";
      showScreen(SCR_AIR_XTRA); run(5000); check(sim::sondeReq == 0 && sondeFetchedUnix == 0, "the page open for a while: SondeHub is still not asked");
      tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000);
      check(sim::sondeReq == 2 && sondeHttp == 0 && sondeN == 3 && sim::sondeUrl.find("lat=41.000&lon=29.000&distance=300000&last=10800") != std::string::npos, "UPDATE: one request for radiosondes and one for amateur balloons, 300 km, last 3 hours");
      check(!strcmp(sondes[0].serial, "TA1BAL-11") && sondes[0].amateur && sondes[0].altM == 9000 && !strcmp(sondes[1].serial, "S1234567") && !strcmp(sondes[1].type, "RS41-SGP") && sondes[1].altM == 18450 && fabsf(sondes[1].velV - 5.2f) < 0.01f && fabsf(sondes[1].freqMHz - 404.0f) < 0.01f && sondes[1].unix == (uint32_t)(t0 - 180), "nearest first; type, height, climb, frequency and time are read");
      check(!strcmp(sondes[2].serial, "T9990001") && sondes[2].altM == 350 && fabsf(sondes[2].lat - 40.20f) < 0.001f && sondes[2].unix == (uint32_t)(t0 - 3000), "an answer keyed by time: the newest position of that balloon is used; impossible and far-away ones are left out"); shot("155_air_xtra_balloons");
      { const int r0 = sim::sondeReq; tap(SP3_ALARM_X + 60, SATB_Y + 30); run(2000); sim::us += 9ull * 60 * 1000000ull; feed(); run(500); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(2000); check(sim::sondeReq == r0, "UPDATE again within ten minutes: not asked (SondeHub asks apps not to poll)"); }
      showScreen(SCR_RADAR); feed(); run(12000);
      { const int si = findFlight("S1234567"); check(countSrc(AC_SRC_SONDE) == 2 && si >= 0 && !strcmp(planes[si].typeCode, "SONDE") && !strcmp(planes[si].desc, "RS41-SGP 404.000 MHz") && !strcmp(planes[si].owner, "via SondeHub (CC BY-SA)") && planes[si].coasting && planes[si].altitudeFt > 60000 && findFlight("T9990001") < 0 && findFlight("TA1BAL-11") >= 0, "on the radar: the balloons heard in the last 15 minutes, marked as last known position; an older one only in the list"); }
      shot("156_radar_balloons");
      { const int r0 = sim::sondeReq; ognIdle(35 * 60); check(sim::sondeReq == r0 && countSrc(AC_SRC_SONDE) == 0, "half an hour later: no request was made by itself, and the old positions have left the radar"); }
      sim::sondeCode = 503; showScreen(SCR_AIR_XTRA); run(500); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000); check(sondeHttp == 503 && sondeN == 3 && sondeFetchedUnix != 0, "a failed request keeps the last list and says so"); sim::sondeCode = 200; }
    // --- leaving and switching off
    setMode(MODE_HOME); run(1500); check(!ognWanted() && ognState == OGN_OFF && !sim::ognConn && ognN == 0, "outside RADAR mode the OGN connection is closed and nothing is kept");
    tapHome(0); run(8000); check(ognState == OGN_ONLINE, "back in RADAR mode: connected again"); showScreen(SCR_MENU); tapMenu(4); tap(SP3_DOP_X + 60, SATB_Y + 30); run(1500);
    check(!ognOn && sim::nvs["airradar/ogn"] == "0" && ognState == OGN_OFF && !sim::ognConn, "OGN OFF: stored, disconnected"); tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_MENU, "BACK -> RADAR MENU");
    // put everything back
    ognOn = on0; if (hadNvs) sim::nvs["airradar/ogn"] = on0 ? "1" : "0"; else sim::nvs.erase("airradar/ogn"); ognN = 0; ognDdbN = 0; ognDdbHttp = 0; ognDdbMs = 0; sondeN = 0; sondeFetchedUnix = 0; sondeTriedUnix = 0; sondeHttp = 0;
    sim::ddbBody = "{\"devices\":[]}"; sim::sondeBody = "{}"; sim::sondeAmaBody = "{}"; homeLat = hla; homeLon = hlo; setMode(MODE_HOME); run(500);
  }
  { // v5.40: following one balloon live (SondeHub's MQTT-over-WebSocket stream), descent alert, rough landing estimate
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    auto findFlight = [](const char* f) { for (int i = 0; i < planeCount; i++) if (!strcmp(planes[i].flight, f)) return i; return -1; };
    auto iso = [](int ago) { const time_t t = (time_t)sim_time(0) - ago; struct tm tmv; gmtime_r(&t, &tmv); char b[40]; strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S.000000Z", &tmv); return std::string(b); };
    auto fj = [&](const char* serial, int ago, double lat, double lon, double alt, double vv, double vh, double hd) { char b[400]; snprintf(b, sizeof b, "{\"serial\":\"%s\",\"type\":\"RS41\",\"subtype\":\"RS41-SGP\",\"lat\":%.5f,\"lon\":%.5f,\"alt\":%.1f,\"vel_v\":%.2f,\"vel_h\":%.2f,\"heading\":%.1f,\"frequency\":404.0,\"uploader_callsign\":\"TA1RX\",\"datetime\":\"%s\"}", serial, lat, lon, alt, vv, vh, hd, iso(ago).c_str()); return std::string(b); };
    auto wsFrame = [](const std::string& pl) { std::string f; f += (char)0x82; if (pl.size() < 126) f += (char)pl.size(); else { f += (char)126; f += (char)(pl.size() >> 8); f += (char)(pl.size() & 255); } return f + pl; };
    auto mqttPub = [](const std::string& topic, const std::string& body) { std::string p; p += (char)0x30; size_t rl = 2 + topic.size() + body.size(); do { uint8_t b = (uint8_t)(rl % 128); rl /= 128; if (rl) b |= 0x80; p += (char)b; } while (rl); p += (char)(topic.size() >> 8); p += (char)(topic.size() & 255); return p + topic + body; };
    auto push = [&](const std::string& json) { sim::swsRx += wsFrame(mqttPub("sondes/S1234567", json)); };
    const double hla = homeLat, hlo = homeLon; const float halt0 = homeAltM; homeLat = 41.0; homeLon = 29.0; homeAltM = NAN;
    // --- the rough landing estimate
    { float la, lo, dr; uint32_t eta;
      check(!stLanding(41.3f, 29.4f, 5000, 5.0f, 10.0f, 90.0f, la, lo, eta, dr) && !stLanding(41.3f, 29.4f, 5000, NAN, 10.0f, 90.0f, la, lo, eta, dr) && !stLanding(41.3f, 29.4f, NO_VALUE, -8.0f, 10.0f, 90.0f, la, lo, eta, dr), "no landing estimate for a rising balloon or without height / sink rate");
      check(stLanding(41.3f, 29.4f, 5000, -10.0f, 10.0f, 90.0f, la, lo, eta, dr) && eta > 540 && eta < 640 && dr > 5.4f && dr < 6.4f && fabsf(la - 41.3f) < 0.002f && lo > 29.4f + 0.06f && lo < 29.4f + 0.085f, "sinking 10 m/s from 5 km with a 10 m/s west wind: about ten minutes and six kilometres to the east (it slows down in thicker air)"); printf("  eta %lu s, drift %.2f km, lands %.4f / %.4f\n", (unsigned long)eta, dr, la, lo);
      const uint32_t eta0 = eta; homeAltM = 1000.0f; check(stLanding(41.3f, 29.4f, 5000, -10.0f, 10.0f, 90.0f, la, lo, eta, dr) && eta < eta0 - 80 && eta > 380, "with the home altitude known (1000 m) the ground comes sooner"); homeAltM = NAN;
      check(stLanding(41.3f, 29.4f, 5000, -10.0f, NAN, NAN, la, lo, eta, dr) && dr == 0.0f && fabsf(lo - 29.4f) < 1e-4f, "no wind data: straight down"); }
    // --- the list, the page
    setMode(MODE_HOME); tapHome(0); run(3000); ognLoad(); const bool on0 = ognOn; ognOn = false;
    sim::sondeBody = std::string("{\"S1234567\":") + fj("S1234567", 60, 41.30, 29.40, 18450.3, 5.2, 12.0, 95.0) + ",\"T9990001\":" + fj("T9990001", 3000, 40.20, 28.10, 350.0, -6.0, 3.0, 200.0) + "}"; sim::sondeAmaBody = "{}";
    sondeN = 0; sondeFetchedUnix = 0; sondeTriedUnix = 0; stOn = false; stFails = 0; stHttp = 0;
    showScreen(SCR_AIR_XTRA); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000); check(sondeN == 2 && !strcmp(sondes[0].serial, "S1234567"), "(two balloons in the list)");
    const int ws0 = sim::swsUrlReq, sr0 = sim::sondeReq;
    tap(240, XT_SND_Y0 + 5); check(screen == SCR_SONDE_TRACK && !strcmp(stPage, "S1234567") && !stOn && sim::swsUrlReq == ws0, "tapping a balloon opens its page; nothing is connected yet"); shot("157_sonde_page");
    tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_AIR_XTRA, "BACK to the list"); tap(240, XT_SND_Y0 + 3 * XT_DY + 5); check(screen == SCR_AIR_XTRA, "a tap below the last balloon does nothing"); tap(240, XT_SND_Y0 + 5);
    // --- TRACK: the stream SondeHub recommends, one topic only
    tap(SP3_DOP_X + 60, SATB_Y + 30); check(stOn && !strcmp(stSerial, "S1234567") && !stAmateur, "TRACK ON"); run(6000);
    check(sim::swsUrlReq == ws0 + 1 && sim::swsConnects >= 1 && sim::swsConn && stState == ST_ONLINE && sim::swsTx.find("GET /mqtt?X-Amz-Algorithm=AWS4-HMAC-SHA256&X-Amz-Credential=TEST%2F20261214&X-Amz-Signature=0123abcd HTTP/1.1\r\nHost: ws-reader.v2.sondehub.org\r\n") == 0 && sim::swsTx.find("Sec-WebSocket-Protocol: mqtt\r\n") != std::string::npos, "the stream address is asked once, then a WebSocket with the mqtt subprotocol is opened to it");
    check(sim::swsMqttConnects == 1 && stSubscribed && sim::swsTopic == "sondes/S1234567" && sim::sondeReq == sr0, "MQTT: connected and subscribed to this one balloon only; the list API is not asked again");
    push(fj("S1234567", 2, 41.31, 29.42, 19000.0, 5.1, 12.0, 95.0)); run(1500);
    check(stFrames == 1 && sondes[0].altM == 19000 && fabsf(sondes[0].lat - 41.31f) < 1e-4f && stPhase == STP_ASCENT && stHaveLive, "a position from the stream updates the list row: rising"); shot("158_sonde_tracking");
    { const uint32_t f0 = stFrames; push(fj("X0000001", 1, 10.0, 10.0, 100.0, 1.0, 1.0, 1.0)); run(600); push(fj("S1234567", 600, 41.0, 29.0, 500.0, 5.0, 1.0, 1.0)); run(600); sim::swsRx += wsFrame(mqttPub("sondes/S1234567", "{not json")); run(600);
      check(stFrames == f0 && sondes[0].altM == 19000, "another balloon's data, an older position and damaged data are ignored"); }
    { const std::string pkt = mqttPub("sondes/S1234567", fj("S1234567", 1, 41.32, 29.44, 19500.0, 5.0, 12.0, 95.0)); sim::swsRx += wsFrame(pkt.substr(0, 40)); run(300); check(sondes[0].altM == 19000, "(first half of a packet: nothing yet)"); { std::string f2 = wsFrame(pkt.substr(40)); f2[0] = (char)0x80; sim::swsRx += f2; } run(600);
      check(sondes[0].altM == 19500, "an MQTT packet split over two WebSocket frames is put together"); }
    { sim::swsRx += wsFrame(mqttPub("sondes/S1234567", std::string(ST_BUF + 500, 'x'))); run(600); push(fj("S1234567", 0, 41.33, 29.46, 20000.0, 5.0, 12.0, 95.0)); run(600); check(sondes[0].altM == 20000 && stState == ST_ONLINE, "an oversized packet is skipped without losing the stream"); }
    { sim::swsRx += wsFrame(mqttPub("sondes/S1234567", fj("S1234567", 0, 41.34, 29.47, 20100.0, 5.0, 12.0, 95.0)) + mqttPub("sondes/S1234567", fj("S1234567", 0, 41.35, 29.48, 20200.0, 5.0, 12.0, 95.0))); run(600); check(sondes[0].altM == 20100, "several positions a second: at most one in 0.4 s is worked on"); }
    showScreen(SCR_RADAR); run(12000); { const int si = findFlight("S1234567"); check(si >= 0 && planes[si].src == AC_SRC_SONDE && !planes[si].coasting && planes[si].altitudeFt > 65000, "on the radar the followed balloon is live (not a last-known position)"); }
    showScreen(SCR_SONDE_TRACK); run(52000); check(sim::swsPings >= 1 && stState == ST_ONLINE, "a ping goes out every minute; the stream stays up");
    // --- burst, descent, alert
    { const size_t n0 = sim::serialLog.size(); push(fj("S1234567", 0, 41.40, 29.60, 31000.0, 4.0, 10.0, 90.0)); run(1000); check(stPhase == STP_ASCENT && stMaxAltM == 31000.0f && said(n0, "Balon uyarisi") == 0, "still rising: no alert");
      push(fj("S1234567", 0, 41.40, 29.62, 30000.0, -40.0, 10.0, 90.0)); run(1000);
      check(stPhase == STP_DESCENT && said(n0, "Balon uyarisi: S1234567 alcaliyor, tahmini inis") == 1, "burst: it is coming down and should land within 100 km - one alert"); shot("159_sonde_descending");
      push(fj("S1234567", 0, 41.40, 29.70, 12000.0, -15.0, 10.0, 90.0)); run(1000); push(fj("S1234567", 0, 41.40, 29.80, 800.0, -6.0, 8.0, 90.0)); run(1000); check(said(n0, "alcaliyor") == 1 && sondes[stIndexOf("S1234567")].altM == 800, "further positions on the way down: no second alert");
      run(100000); check(stPhase == STP_DESCENT && said(n0, "sinyali kesildi") == 0, "(100 s of silence: not yet)"); run(25000);
      { char stt[64]; stStatusText(stt, sizeof(stt)); check(stPhase == STP_DESCENT && stSigLost && said(n0, "Balon uyarisi: S1234567 sinyali kesildi") == 0 && said(n0, "henuz 'indi' denmiyor") == 1 && strstr(stt, "SIGNAL LOST at"), "v5.51.1: two minutes of silence from 800 m at 6 m/s (133 s to the ground): SIGNAL LOST, not yet DOWN?"); }
      run(12000);
      check(stPhase == STP_LANDED && !stSigLost && said(n0, "Balon uyarisi: S1234567 sinyali kesildi, son yer 41.4000 29.8000, 800 m") == 1 && stOn, "once the time to fall has passed: taken as landed, one alert with the last position"); run(130000); check(said(n0, "sinyali kesildi") == 1, "and only once"); shot("160_sonde_landed"); }
    // --- QR code: the map on a phone
    { check(qrMake("https://maps.google.com/?q=41.40000,29.80000") && qrMod[0][0] == 1 && qrMod[6][6] == 1 && qrMod[3][3] == 1 && qrMod[1][1] == 0 && qrMod[7][7] == 0 && qrMod[QR_SIZE - 8][8] == 1 && qrMod[22][22] == 1 && qrMod[21][22] == 0 && qrMod[6][8] == 1 && qrMod[6][9] == 0, "QR code: finder, timing, alignment patterns and the dark module are in place");
      check(!qrMake("") && !qrMake("https://maps.google.com/?q=41.40000,29.80000&zoom=1234567") && qrMake("12345678901234567890123456789012345678901234567890123"), "QR code: 53 characters fit, longer ones are refused");
      tap(SP3_ALARM_X + 60, SATB_Y + 30); check(screen == SCR_SONDE_TRACK && stQr == 1, "MAP QR shows the code of the last heard position"); run(300); shot("162_sonde_qr_last");
      { int white = 0, black = 0; for (int yy = 64; yy < 64 + 222; yy++) for (int xx = 129; xx < 129 + 222; xx++) { const uint16_t c = lcd.readPixel(xx, yy); if (c == 0xFFFF) white++; else if (c == 0) black++; } check(white + black == 222 * 222 && black > 9000 && black < 20000, "the code is drawn black on white with a quiet border"); }
      tap(240, 170); check(stQr == 2, "tapping the code switches to the rough landing estimate"); run(300); shot("163_sonde_qr_estimate"); tap(240, 170); check(stQr == 1, "and back");
      tap(SP3_BACK_X + 60, SATB_Y + 30); check(screen == SCR_SONDE_TRACK && stQr == 0, "BACK leaves the code, not the page"); }
    // --- UPDATE while following: the live position is not lost
    { showScreen(SCR_AIR_XTRA); sim::sondeBody = std::string("{\"T9990001\":") + fj("T9990001", 3000, 40.20, 28.10, 350.0, -6.0, 3.0, 200.0) + "}"; sim::us += 601ull * 1000000ull; tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000);
      const int k = stIndexOf("S1234567"); check(sondeN == 2 && k >= 0 && sondes[k].altM == 800, "UPDATE with a list that no longer has the followed balloon: its live position stays in the list"); }
    // --- reconnecting, giving up, pausing
    { const int u0 = sim::swsUrlReq; const size_t n0 = sim::serialLog.size(); run(8000); check(stOn && stState == ST_OFF && sim::swsUrlReq == u0, "three minutes without a byte from the server: the stream is dropped, the next try waits a minute"); run(70000); check(stState == ST_ONLINE && stSubscribed && sim::swsTopic == "sondes/S1234567", "after a dropped stream it connects again by itself");
      sim::swsUrlCode = 500; stClient.stop(); run(2000); const int u1 = sim::swsUrlReq; run(6 * 62000);
      check(!stOn && stFails >= ST_MAX_FAILS && sim::swsUrlReq - u1 == ST_MAX_FAILS && said(n0, "Balon izleme: 5 hata, kapatildi") == 1, "five failed attempts, a minute apart: TRACK switches itself off"); run(180000); check(sim::swsUrlReq - u1 == ST_MAX_FAILS, "and nothing is asked after that"); sim::swsUrlCode = 200; }
    { showScreen(SCR_AIR_XTRA); tap(240, XT_SND_Y0 + stIndexOf("S1234567") * XT_DY + 5); check(screen == SCR_SONDE_TRACK && !strcmp(stPage, "S1234567"), "(page again)"); shot("161_sonde_track_failed"); tap(SP3_DOP_X + 60, SATB_Y + 30); run(6000); check(stOn && stState == ST_ONLINE && stFails == 0, "TRACK ON again starts afresh");
      setMode(MODE_DMR); run(2000); check(stOn && stState == ST_OFF && !sim::swsConn, "DMR mode: the stream is paused (its memory is needed for the voice stream)"); setMode(MODE_HOME); run(70000); check(stState == ST_ONLINE, "leaving DMR mode: it comes back");
      showScreen(SCR_SONDE_TRACK); tap(SP3_DOP_X + 60, SATB_Y + 30); run(1000); check(!stOn && stState == ST_OFF && !sim::swsConn, "TRACK OFF closes the stream"); const int u2 = sim::swsUrlReq; run(130000); check(sim::swsUrlReq == u2, "and it stays closed"); }
    // put everything back
    stOn = false; stPage[0] = 0; stSerial[0] = 0; stHaveLive = false; stFails = 0; stHttp = 0; sondeN = 0; sondeFetchedUnix = 0; sondeTriedUnix = 0; sondeHttp = 0; sim::sondeBody = "{}"; ognOn = on0;
    homeLat = hla; homeLon = hlo; homeAltM = halt0; setMode(MODE_HOME); run(500);
  }
  { // v5.41: the followed balloon's flight record - its own winds for the landing estimate, the track on the radar, the burst alert, the height graph
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    auto iso = [](int ago) { const time_t t = (time_t)sim_time(0) - ago; struct tm tmv; gmtime_r(&t, &tmv); char b[40]; strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S.000000Z", &tmv); return std::string(b); };
    auto fj = [&](const char* serial, int ago, double lat, double lon, double alt, double vv, double vh, double hd) { char b[400]; snprintf(b, sizeof b, "{\"serial\":\"%s\",\"type\":\"RS41\",\"subtype\":\"RS41-SGP\",\"lat\":%.5f,\"lon\":%.5f,\"alt\":%.1f,\"vel_v\":%.2f,\"vel_h\":%.2f,\"heading\":%.1f,\"frequency\":403.0,\"uploader_callsign\":\"TA1RX\",\"datetime\":\"%s\"}", serial, lat, lon, alt, vv, vh, hd, iso(ago).c_str()); return std::string(b); };
    auto wsFrame = [](const std::string& pl) { std::string f; f += (char)0x82; if (pl.size() < 126) f += (char)pl.size(); else { f += (char)126; f += (char)(pl.size() >> 8); f += (char)(pl.size() & 255); } return f + pl; };
    auto mqttPub = [](const std::string& topic, const std::string& body) { std::string p; p += (char)0x30; size_t rl = 2 + topic.size() + body.size(); do { uint8_t b = (uint8_t)(rl % 128); rl /= 128; if (rl) b |= 0x80; p += (char)b; } while (rl); p += (char)(topic.size() >> 8); p += (char)(topic.size() & 255); return p + topic + body; };
    auto push = [&](const char* serial, const std::string& json) { sim::swsRx += wsFrame(mqttPub(std::string("sondes/") + serial, json)); };
    const double hla = homeLat, hlo = homeLon; const float halt0 = homeAltM; homeLat = 41.0; homeLon = 29.0; homeAltM = NAN;
    const uint16_t cBlue = uiRgb(0, 180, 255), cYel = uiRgb(255, 220, 0);
    // --- the estimate with the balloon's own winds
    { memset(stWc, 0, (sizeof(uint16_t) * (ST_LAYERS))); stSinkSl = NAN; stHistSerial[0] = 0;
      float la, lo, dr, la0, lo0, dr0; uint32_t eta, eta0; int cov = -1;
      stLanding(41.3f, 29.4f, 5000, -10.0f, 10.0f, 90.0f, la0, lo0, eta0, dr0);
      check(stPredict(true, 41.3f, 29.4f, 5000, -10.0f, 10.0f, 90.0f, la, lo, eta, dr, cov) && cov == 0 && eta == eta0 && fabsf(la - la0) < 1e-5f && fabsf(lo - lo0) < 1e-5f, "no wind recorded yet: the same as the steady-wind estimate, 0 % of the way known");
      for (int h = 250; h < 2500; h += 500) stWindAdd(h, 10.0f, 90.0f);
      for (int h = 2750; h < 5000; h += 500) stWindAdd(h, 20.0f, 0.0f);
      stWindAdd(1000, NAN, 90.0f); stWindAdd(1000, 10.0f, NAN); stWindAdd(1000, 200.0f, 90.0f); stWindAdd(NO_VALUE, 10.0f, 90.0f);
      check(stWc[0] == 1 && stWc[2] == 1 && stWc[9] == 1 && stWc[10] == 0, "(one reading in each 500 m layer up to 5 km; readings without speed, direction or height and absurd speeds are dropped)");
      double tU = 0, tL = 0; { const double sl = 10.0 * sqrt(exp(-5000.0 / 7200.0)); for (double h = 5000; h > 0; h -= 100) { const double v = sl / sqrt(exp(-(h - 50) / 7200.0)); (h > 2500 ? tU : tL) += 100.0 / v; } }
      const double expLa = 41.3 + 20.0 * tU / 111320.0, expLo = 29.4 + 10.0 * tL / (111320.0 * cos(41.3 * M_PI / 180));
      check(stPredict(true, 41.3f, 29.4f, 5000, -10.0f, 30.0f, 270.0f, la, lo, eta, dr, cov) && cov == 100 && abs((int)eta - (int)eta0) <= 1, "all layers below it recorded: 100 % of the way known, same time to the ground");
      check(fabs(la - expLa) < 3e-4 && fabs(lo - expLo) < 3e-4 && lo > 29.4f + 0.02f, "each layer is crossed with its own wind: north while above 2.5 km, east below - not west, the way it drifts right now"); printf("  lands %.4f / %.4f, expected %.4f / %.4f\n", la, lo, expLa, expLo);
      memset(stWc, 0, (sizeof(uint16_t) * (ST_LAYERS))); for (int h = 3250; h < 5000; h += 500) stWindAdd(h, 20.0f, 0.0f);
      check(stPredict(true, 41.3f, 29.4f, 5000, -10.0f, 30.0f, 270.0f, la, lo, eta, dr, cov) && cov == 40 && fabsf(lo - 29.4f) < 1e-4f && fabs(la - (41.3 + 20.0 * (tU + tL) / 111320.0)) < 3e-4, "TRACK switched on late (nothing recorded below 3 km): the nearest recorded layer is used there, and 40 % of the way counts as known");
      stSinkSl = 5.0f; { uint32_t e2; stPredict(true, 41.3f, 29.4f, 5000, -10.0f, 30.0f, 270.0f, la, lo, e2, dr, cov); const double k = 10.0 * sqrt(exp(-5000.0 / 7200.0)) / 5.0; check(fabs((double)e2 / eta0 - k) < 0.01 * k, "the smoothed sink rate (reduced to sea level) sets the time, not the last single reading"); }
      { uint32_t e3; int c3 = -1; stPredict(false, 41.3f, 29.4f, 5000, -10.0f, 30.0f, 270.0f, la, lo, e3, dr, c3); check(e3 == eta0 && c3 == 0 && lo < 29.4f, "a balloon that is not followed keeps the steady-wind estimate"); }
      stSinkSl = NAN; memset(stWc, 0, (sizeof(uint16_t) * (ST_LAYERS))); }
    // --- the record: spacing, thinning
    { if (stHist == nullptr) stHist = (StPt*)ps_malloc(sizeof(StPt) * ST_HIST_MAX); stHistN = 0; stHistGapS = ST_HIST_GAP_S;
      check(stHistPush(1000, 41.0f, 29.0f, 100, false) && !stHistPush(1004, 41.0f, 29.0f, 120, false) && stHistPush(1004, 41.0f, 29.0f, 120, true) && !stHistPush(1004, 41.0f, 29.0f, 130, true) && !stHistPush(1020, 41.0f, 29.0f, NO_VALUE, false) && stHistPush(1014, 41.0f, 29.0f, 150, false) && stHistN == 3, "the record takes a position every 10 s at most (a forced one sooner), never one without height or out of order");
      for (int i = 0; stHistN < ST_HIST_MAX; i++) stHistPush(2000 + i * 10, 41.0f + i * 1e-4f, 29.0f, 200 + i, false);
      const uint32_t lastU = stHist[ST_HIST_MAX - 1].unix; check(stHistN == ST_HIST_MAX && stHistGapS == 10, "(record full: 720 positions)");
      check(stHistPush(lastU + 10, 42.0f, 29.0f, 5000, false) && stHistN == ST_HIST_MAX / 2 + 2 && stHistGapS == 20 && stHist[0].unix == 1000 && stHist[stHistN - 2].unix == lastU && stHist[stHistN - 1].altM == 5000, "a full record drops every second position (first and last stay) and from then on keeps one in 20 s");
      bool mono = true; for (int i = 1; i < stHistN; i++) if (stHist[i].unix <= stHist[i - 1].unix) mono = false;
      check(mono && !stHistPush(lastU + 25, 42.0f, 29.0f, 5100, false) && stHistPush(lastU + 30, 42.0f, 29.0f, 5100, false), "(still in order; 15 s later is too soon now, 20 s later is taken)");
      check(fabsf(stHist[stHistN - 1].yn - 111.2f) < 0.6f && fabsf(stHist[stHistN - 1].xe) < 0.3f, "each kept position carries its place on the radar (km east and north of home)");
      stHistN = 0; stHistGapS = ST_HIST_GAP_S; }
    // --- a whole flight: a simulated balloon in a wind that changes with height (light near the ground, east above, a 35 m/s jet at 8-14 km, west in the stratosphere)
    setMode(MODE_HOME); tapHome(0); run(3000); ognLoad(); const bool on0 = ognOn; ognOn = false;
    const int ri0 = rangeIdx; rangeIdx = 2; updateRangeKm(); check(rangeKm == 100.0f, "(radar range 100 km)");
    auto windAt = [](double h, double& sp, double& dir) { if (h < 2000) { sp = 4; dir = 60; } else if (h < 8000) { sp = 12; dir = 90; } else if (h < 14000) { sp = 35; dir = 70; } else { sp = 8; dir = 270; } };
    struct Bal { double la, lo, alt; bool down; };
    Bal b = {41.05, 29.05, 300.0, false};
    auto sink = [](double alt) { return 6.0 / sqrt(exp(-alt / 7200.0)); };
    auto fly = [&](Bal& q, int secs) { for (int s = 0; s < secs && q.alt > 0; s++) { double sp, dir; windAt(q.alt, sp, dir); q.la += sp * cos(dir * M_PI / 180) / 111320.0; q.lo += sp * sin(dir * M_PI / 180) / (111320.0 * cos(q.la * M_PI / 180)); q.alt += q.down ? -sink(q.alt) : 6.0; } if (q.alt < 0) q.alt = 0; };
    auto frameOf = [&](const char* serial, const Bal& q) { double sp, dir; windAt(q.alt, sp, dir); return fj(serial, 0, q.la, q.lo, q.alt, q.down ? -sink(q.alt) : 6.0, sp, dir); };
    auto scr = [](float xe, float yn, int& x, int& y) { x = CX + (int)lroundf(xe * R * X_CORR / rangeKm); y = CY - (int)lroundf(yn * R * Y_CORR / rangeKm); };
    auto onRadar = [&](uint16_t col, bool desc) { int hit = 0, all = 0; for (int i = 0; i < stHistN; i++) { if (desc != (stTurnUnix != 0 && stHist[i].unix > stTurnUnix)) continue; int x, y; scr(stHist[i].xe, stHist[i].yn, x, y); all++; if (lcd.readPixel(x, y) == col) hit++; } return all ? 100 * hit / all : -1; };
    auto ring = [&](float xe, float yn, uint16_t col) { int x, y, n = 0; scr(xe, yn, x, y); for (int dy = -7; dy <= 7; dy++) for (int dx = -7; dx <= 7; dx++) { const int d2 = dx * dx + dy * dy; if (d2 >= 25 && d2 <= 49 && lcd.readPixel(x + dx, y + dy) == col) n++; } return n; };
    auto inPlot = [&](uint16_t col) { int n = 0; for (int yy = STG_Y - 2; yy < STG_Y + STG_H; yy++) for (int xx = STG_X + 1; xx <= STG_X + STG_W; xx++) if (lcd.readPixel(xx, yy) == col) n++; return n; };
    sim::sondeBody = std::string("{\"W4100001\":") + frameOf("W4100001", b) + "}"; sim::sondeAmaBody = "{}";
    sondeN = 0; sondeFetchedUnix = 0; sondeTriedUnix = 0; stOn = false; stFails = 0; stHttp = 0;
    showScreen(SCR_AIR_XTRA); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000); check(sondeN == 1 && !strcmp(sondes[0].serial, "W4100001"), "(a balloon just after launch is in the list)");
    tap(240, XT_SND_Y0 + 5); check(screen == SCR_SONDE_TRACK, "(its page)");
    tap(STB_GRAPH_X + 50, SATB_Y + 30); check(stGraph && screen == SCR_SONDE_TRACK, "GRAPH opens the flight profile"); run(300); shot("164_sonde_graph_empty");
    check(inPlot(cBlue) == 0 && stHistN == 0, "before TRACK there is no record, and the page says so");
    tap(STB_BACK_X + 50, SATB_Y + 30); check(!stGraph && screen == SCR_SONDE_TRACK, "BACK leaves the graph, not the page");
    const size_t n0 = sim::serialLog.size();
    tap(STB_TRACK_X + 60, SATB_Y + 30); run(6000);
    check(stOn && stState == ST_ONLINE && stSubscribed && stHistN == 1 && stHist[0].altM == 300 && stWc[0] == 1 && !strcmp(stHistSerial, "W4100001"), "TRACK ON: the record starts with the position from the list");
    int frames = 0; uint32_t topUnix = 0; double topAlt = 0;
    while (b.alt < 31000) {
      fly(b, 60); push("W4100001", frameOf("W4100001", b)); topUnix = (uint32_t)sim_time(0); topAlt = b.alt; run(60000); frames++;
      if (frames == 40) {
        check(stPhase == STP_ASCENT && stHistN == 41 && !stBurst && !stEstOk && said(n0, "Balon uyarisi") == 0, "rising: one position a minute goes into the record; no alert and no landing estimate yet");
        int layers = 0; for (int i = 0; i < ST_LAYERS; i++) if (stWc[i]) layers++;
        check(layers == 30 && stWc[29] > 0 && stWc[30] == 0 && fabsf(stWe[10] - 12.0f) < 0.01f && fabsf(stWn[10]) < 0.01f && fabsf(hypotf(stWe[20], stWn[20]) - 35.0f) < 0.01f, "every 500 m layer it climbed through has its wind (12 m/s to the east at 5 km, the 35 m/s jet at 10 km)");
        showScreen(SCR_RADAR); run(12000); check(onRadar(cBlue, false) >= 70, "on the radar the climb is drawn as a blue track"); printf("  radar: %d%% of the climb positions are blue\n", onRadar(cBlue, false)); shot("165_radar_balloon_climb");
        showScreen(SCR_SONDE_TRACK); tap(STB_GRAPH_X + 50, SATB_Y + 30); run(300);
        check(stGraph && inPlot(cBlue) > 150 && inPlot((uint16_t)TFT_YELLOW) == 0, "GRAPH: the climb as a blue curve, nothing yellow yet"); shot("166_sonde_graph_climb"); tap(STB_BACK_X + 50, SATB_Y + 30);
      }
    }
    check(stPhase == STP_ASCENT && fabsf(stMaxAltM - (float)topAlt) < 1.0f && stTopUnix == topUnix && frames == 86, "(86 minutes later it is at 31 km, still rising)");
    // burst
    b.down = true; fly(b, 30);
    Bal truth = b; while (truth.alt > 0) fly(truth, 1);                          // where this balloon will really come down
    const size_t n1 = sim::serialLog.size(); push("W4100001", frameOf("W4100001", b)); run(1500);
    check(stPhase == STP_DESCENT && stBurst && stTurnUnix == topUnix && said(n1, "Balon uyarisi: W4100001 patladi, en yuksek 31260 m") == 1, "the first falling position after a climb: burst - one alert, and the highest point is kept as the burst point");
    { const float errProf = distanceKm(stEstLat, stEstLon, truth.la, truth.lo); float la, lo, dr; uint32_t eta; double sp, dir; windAt(b.alt, sp, dir);
      stLanding((float)b.la, (float)b.lo, (int)lround(b.alt), (float)-sink(b.alt), (float)sp, (float)dir, la, lo, eta, dr); const float errFlat = distanceKm(la, lo, truth.la, truth.lo);
      printf("  at burst (%.0f m): estimate with its own winds %.2f km off, steady-wind estimate %.2f km off; %d%% known, lands in %lu min, %.1f km from home\n", b.alt, errProf, errFlat, stEstCover, (unsigned long)(stEstEta / 60), distanceKm(homeLat, homeLon, truth.la, truth.lo));
      check(stEstOk && stEstCover == 100 && errProf < 2.0f && errFlat > 20.0f, "at burst the estimate made with the winds it measured on the way up is within 2 km of where this simulated balloon comes down; the steady-wind estimate is more than 20 km off");
      check(said(n1, "Balon uyarisi: W4100001 alcaliyor, tahmini inis") == 1, "the landing alert (within 100 km) is given once, with the better estimate"); }
    int dframes = 0; float worst = 0;
    while (b.alt > 400) {
      fly(b, 30); push("W4100001", frameOf("W4100001", b)); run(30000); dframes++;
      if (stEstOk) worst = fmaxf(worst, distanceKm(stEstLat, stEstLon, truth.la, truth.lo));
      if (dframes == 45) {
        showScreen(SCR_RADAR); run(12000);
        check(onRadar(cBlue, false) >= 70 && onRadar(cYel, true) >= 70, "on the radar the way down continues in yellow after the blue climb"); printf("  radar: %d%% blue, %d%% yellow\n", onRadar(cBlue, false), onRadar(cYel, true));
        { int x, y, white = 0; scr(stTopXe, stTopYn, x, y); for (int d = -3; d <= 3; d++) { if (lcd.readPixel(x + d, y + d) == 0xFFFF) white++; if (lcd.readPixel(x + d, y - d) == 0xFFFF) white++; } check(white >= 10, "a white cross marks where it burst");
          check(ring(stEstXe, stEstYn, cYel) >= 24, "and a yellow sight marks the estimated landing place"); printf("  cross %d, sight %d\n", white, ring(stEstXe, stEstYn, cYel)); }
        shot("167_radar_balloon_track");
        showScreen(SCR_SONDE_TRACK); run(300); shot("168_sonde_descending_profile"); tap(STB_GRAPH_X + 50, SATB_Y + 30); run(300);
        { const uint32_t t0 = stHist[0].unix; uint32_t t1 = stHist[stHistN - 1].unix; if (stEstUnix + stEstEta > t1) t1 = stEstUnix + stEstEta;
          const int x = STG_X + (int)lroundf((float)(stTopUnix - t0) / (float)(t1 - t0) * STG_W), y = STG_Y + STG_H - (int)lroundf(stMaxAltM / (120.0f * 304.8f) * STG_H);
          check(inPlot(cBlue) > 150 && inPlot((uint16_t)TFT_YELLOW) > 60 && lcd.readPixel(x, y) == 0xFFFF, "GRAPH: blue up, yellow down with the dashed estimate to the ground, a white cross at the burst"); printf("  graph: %d blue, %d yellow pixels\n", inPlot(cBlue), inPlot((uint16_t)TFT_YELLOW)); }
        shot("169_sonde_graph"); tap(STB_BACK_X + 50, SATB_Y + 30);
      }
    }
    { const float lastErr = distanceKm(stEstLat, stEstLon, truth.la, truth.lo); printf("  on the way down (%d positions) the estimate stayed within %.2f km of the real landing place; the last one %.2f km (from %d m)\n", dframes, worst, lastErr, sondes[stIndexOf("W4100001")].altM);
      check(worst < 2.0f && lastErr < 0.5f, "all the way down the estimate stays within 2 km of the real landing place and ends within 500 m of it");
      check(said(n1, "patladi") == 1 && said(n1, "alcaliyor") == 1, "(each alert only once)"); }
    run(125000); check(stPhase == STP_LANDED && stEstOk && said(n1, "sinyali kesildi") == 1, "signal lost on the way down: taken as landed; the last estimate stays as the place to look"); run(1200); shot("170_sonde_landed_profile");
    showScreen(SCR_RADAR); run(12000); check(ring(stEstXe, stEstYn, cYel) >= 24 && onRadar(cYel, true) >= 70, "the track and the sight stay on the radar after the landing"); shot("171_radar_balloon_down");
    { const float yn0 = stHist[0].yn; const double keep = homeLat; homeLat = keep + 0.1; run(600); check(fabsf(stHist[0].yn - (yn0 - 11.12f)) < 0.1f, "home position changed: the track is laid out again from the new place"); homeLat = keep; run(600); check(fabsf(stHist[0].yn - yn0) < 0.01f, "(and back)"); }
    showScreen(SCR_SONDE_TRACK); tap(STB_TRACK_X + 60, SATB_Y + 30); run(500); check(!stOn && stHistN > 100, "TRACK OFF: the record stays for the graph");
    tap(STB_GRAPH_X + 50, SATB_Y + 30); run(300); check(inPlot(cBlue) > 150 && inPlot((uint16_t)TFT_YELLOW) > 60, "(GRAPH still shows the flight)"); tap(STB_BACK_X + 50, SATB_Y + 30);
    showScreen(SCR_RADAR); run(12000); check(onRadar(cBlue, false) <= 10 && onRadar(cYel, true) <= 10, "but the track is taken off the radar"); printf("  radar after TRACK OFF: %d%% blue, %d%% yellow\n", onRadar(cBlue, false), onRadar(cYel, true));
    showScreen(SCR_SONDE_TRACK); tap(STB_TRACK_X + 60, SATB_Y + 30); run(6000); check(stOn && stHistN == 1 && !stBurst && !stEstOk && stTurnUnix == 0, "TRACK ON again starts a new record"); tap(STB_TRACK_X + 60, SATB_Y + 30); run(500);
    // --- a balloon followed only from the way down
    { sim::us += 601ull * 1000000ull; sim::sondeBody = std::string("{\"W4100002\":") + fj("W4100002", 20, 41.20, 29.30, 9000.0, -14.0, 20.0, 45.0) + "}"; showScreen(SCR_AIR_XTRA); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000);
      const int k0 = stIndexOf("W4100002"); check(k0 >= 0, "(another balloon, already coming down)"); tap(240, XT_SND_Y0 + k0 * XT_DY + 5); const size_t n2 = sim::serialLog.size(); tap(STB_TRACK_X + 60, SATB_Y + 30); run(6000);
      push("W4100002", fj("W4100002", 0, 41.21, 29.32, 8700.0, -13.5, 20.0, 45.0)); run(1500);
      float la, lo, dr, la2, lo2, dr2; uint32_t eta, eta2; int cov = -1; const int k = stIndexOf("W4100002");
      check(stOn && stPhase == STP_DESCENT && !stBurst && said(n2, "patladi") == 0 && stTurnUnix != 0, "followed only from the way down: no burst is claimed");
      stEstimateFor(k, la, lo, eta, dr, cov); stLanding(41.21f, 29.32f, 8700, -13.5f, 20.0f, 45.0f, la2, lo2, eta2, dr2);
      check(cov >= 0 && cov <= 5 && distanceKm(la, lo, la2, lo2) < 0.3f, "with no winds recorded below it the estimate falls back to the wind it has now, and says how little is known"); printf("  %d%% known, %.2f km between the two estimates\n", cov, distanceKm(la, lo, la2, lo2));
      run(1200); shot("172_sonde_late_track"); tap(STB_TRACK_X + 60, SATB_Y + 30); run(500); check(!stOn && !sim::swsConn, "(TRACK OFF)"); }
    // put everything back
    stOn = false; stPage[0] = 0; stSerial[0] = 0; stHaveLive = false; stFails = 0; stHttp = 0; stGraph = false; stQr = 0; stHistN = 0; stHistSerial[0] = 0; stEstOk = false; stBurst = false; stTurnUnix = 0; stSinkSl = NAN; memset(stWc, 0, (sizeof(uint16_t) * (ST_LAYERS)));
    sondeN = 0; sondeFetchedUnix = 0; sondeTriedUnix = 0; sondeHttp = 0; sim::sondeBody = "{}"; ognOn = on0;
    homeLat = hla; homeLon = hlo; homeAltM = halt0; rangeIdx = ri0; updateRangeKm(); needFullPush = true; setMode(MODE_HOME); run(500);
  }
  { // v5.42: SondeHub's own landing prediction (one request on the user's action), its model winds where the balloon measured none, gzip answers
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    auto iso = [](int ago) { const time_t t = (time_t)sim_time(0) - ago; struct tm tmv; gmtime_r(&t, &tmv); char b[40]; strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S.000000Z", &tmv); return std::string(b); };
    auto fj = [&](const char* serial, int ago, double lat, double lon, double alt, double vv, double vh, double hd) { char b[400]; snprintf(b, sizeof b, "{\"serial\":\"%s\",\"type\":\"RS41\",\"subtype\":\"RS41-SGP\",\"lat\":%.5f,\"lon\":%.5f,\"alt\":%.1f,\"vel_v\":%.2f,\"vel_h\":%.2f,\"heading\":%.1f,\"frequency\":403.0,\"uploader_callsign\":\"TA1RX\",\"datetime\":\"%s\"}", serial, lat, lon, alt, vv, vh, hd, iso(ago).c_str()); return std::string(b); };
    auto wsFrame = [](const std::string& pl) { std::string f; f += (char)0x82; if (pl.size() < 126) f += (char)pl.size(); else { f += (char)126; f += (char)(pl.size() >> 8); f += (char)(pl.size() & 255); } return f + pl; };
    auto mqttPub = [](const std::string& topic, const std::string& body) { std::string p; p += (char)0x30; size_t rl = 2 + topic.size() + body.size(); do { uint8_t b = (uint8_t)(rl % 128); rl /= 128; if (rl) b |= 0x80; p += (char)b; } while (rl); p += (char)(topic.size() >> 8); p += (char)(topic.size() & 255); return p + topic + body; };
    auto push = [&](const char* serial, const std::string& json) { sim::swsRx += wsFrame(mqttPub(std::string("sondes/") + serial, json)); };
    auto slurp = [](const char* path) { std::string b; FILE* f = fopen(path, "rb"); if (f) { char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof buf, f)) > 0) b.append(buf, n); fclose(f); } return b; };
    // a gzip file made of "stored" (uncompressed) blocks: what the test wraps its own answers in
    auto gzStore = [](const std::string& t) { std::string g("\x1f\x8b\x08\x00\x00\x00\x00\x00\x00\xff", 10); size_t pos = 0; do { const size_t n = std::min<size_t>(65535, t.size() - pos); const bool last = pos + n >= t.size(); g += (char)(last ? 1 : 0); g += (char)(n & 255); g += (char)(n >> 8); g += (char)(~n & 255); g += (char)((~n >> 8) & 255); g.append(t, pos, n); pos += n; } while (pos < t.size());
      const uint32_t crc = gzCrc32((const uint8_t*)t.data(), t.size()); for (int i = 0; i < 4; i++) g += (char)(crc >> (8 * i)); for (int i = 0; i < 4; i++) g += (char)(t.size() >> (8 * i)); return g; };
    const double hla = homeLat, hlo = homeLon; const float halt0 = homeAltM; homeLat = 41.0; homeLon = 29.0; homeAltM = NAN;
    // --- opening gzip
    { static const uint8_t tiny[] = {31, 139, 8, 0, 0, 0, 0, 0, 2, 255, 139, 174, 86, 42, 75, 205, 200, 76, 206, 73, 85, 178, 82, 138, 80, 170, 141, 5, 0, 71, 161, 79, 115, 17, 0, 0, 0};   // gzip.compress(b'[{"vehicle":"X"}]')
      uint8_t out[64]; size_t n = 0;
      check(gzipSize(tiny, sizeof tiny) == 17 && gzipInflate(tiny, sizeof tiny, out, sizeof out, n) == 0 && n == 17 && !memcmp(out, "[{\"vehicle\":\"X\"}]", 17), "gzip: a small answer made by a real compressor (fixed Huffman codes) is opened");
      const std::string g = slurp(SIM_DIR "/veri/pred_real.json.gz"); const size_t isz = gzipSize((const uint8_t*)g.data(), g.size()); std::vector<uint8_t> o(isz + 16, 0xEE);
      check(g.size() == 6393 && isz == 27913 && gzipInflate((const uint8_t*)g.data(), g.size(), o.data(), isz, n) == 0 && n == isz && !memcmp(o.data(), "[{\"vehicle\": \"W4200009\"", 23) && o[n - 1] == ']' && o[isz] == 0xEE, "gzip: a 28 KB prediction answer (dynamic Huffman codes): length and CRC-32 agree");
      { const std::string m = slurp(SIM_DIR "/veri/gz_mixed.bin.gz"); const size_t msz = gzipSize((const uint8_t*)m.data(), m.size()); std::vector<uint8_t> mo(msz + 1); size_t mn = 0; const int e = gzipInflate((const uint8_t*)m.data(), m.size(), mo.data(), msz, mn);
        uint32_t h = 2166136261u; for (size_t i = 0; i < mn; i++) h = (h ^ mo[i]) * 16777619u;
        check(m.size() == 40341 && msz == 201702 && e == 0 && mn == msz && h == 4161813701u, "gzip: 200 KB in several blocks (text, incompressible bytes, long runs), with an extra field, file name, comment and header CRC in front"); }
      { std::string bad = g; bad[bad.size() / 2] ^= 0x10; check(gzipInflate((const uint8_t*)bad.data(), bad.size(), o.data(), isz, n) != 0 && n == 0, "one flipped bit in the middle: refused, never half an answer");
        check(gzipInflate((const uint8_t*)g.data(), g.size() - 9, o.data(), isz, n) != 0 && gzipInflate((const uint8_t*)g.data(), 12, o.data(), isz, n) != 0, "cut short: refused");
        std::fill(o.begin(), o.end(), 0xEE); check(gzipInflate((const uint8_t*)g.data(), g.size(), o.data(), isz - 100, n) != 0 && o[isz - 100] == 0xEE && o[isz - 1] == 0xEE, "an answer larger than the buffer is refused and nothing is written past the buffer's end");
        check(gzipSize((const uint8_t*)"[{\"vehicle\": \"W4200009\"}]", 25) == 0, "plain text is not taken for gzip"); }
      { std::string big; for (int i = 0; i < 9000; i++) { char b[32]; snprintf(b, sizeof b, "{\"i\":%d,\"v\":%d},", i, i * 7919 % 1000); big += b; } const std::string gs = gzStore(big); std::vector<uint8_t> bo(big.size() + 1);
        check(big.size() > 140000 && gzipSize((const uint8_t*)gs.data(), gs.size()) == big.size() && gzipInflate((const uint8_t*)gs.data(), gs.size(), bo.data(), big.size(), n) == 0 && n == big.size() && !memcmp(bo.data(), big.data(), n), "(the test's own wrapper - stored blocks - opens to the same bytes)"); } }
    // --- a simulated balloon, followed late: already at 20 km when it is first looked at
    setMode(MODE_HOME); tapHome(0); run(3000); ognLoad(); const bool on0 = ognOn; ognOn = false;
    const int ri0 = rangeIdx; rangeIdx = 1; updateRangeKm();   /* radar range 50 km */
    auto windAt = [](double h, double& sp, double& dir) { if (h < 2000) { sp = 4; dir = 60; } else if (h < 8000) { sp = 12; dir = 90; } else if (h < 14000) { sp = 35; dir = 70; } else { sp = 8; dir = 270; } };
    struct Bal { double la, lo, alt; bool down; };
    auto sink = [](double alt) { return 6.0 / sqrt(exp(-alt / 7200.0)); };
    auto fly = [&](Bal& q, int secs) { for (int s = 0; s < secs && q.alt > 0; s++) { double sp, dir; windAt(q.alt, sp, dir); q.la += sp * cos(dir * M_PI / 180) / 111320.0; q.lo += sp * sin(dir * M_PI / 180) / (111320.0 * cos(q.la * M_PI / 180)); q.alt += q.down ? -sink(q.alt) : 6.0; } if (q.alt < 0) q.alt = 0; };
    auto frameOf = [&](const char* serial, const Bal& q) { double sp, dir; windAt(q.alt, sp, dir); return fj(serial, 0, q.la, q.lo, q.alt, q.down ? -sink(q.alt) : 6.0, sp, dir); };
    auto scr = [](float xe, float yn, int& x, int& y) { x = CX + (int)lroundf(xe * R * X_CORR / rangeKm); y = CY - (int)lroundf(yn * R * Y_CORR / rangeKm); };
    auto inPlot = [&](uint16_t col) { int n = 0; for (int yy = STG_Y - 2; yy < STG_Y + STG_H; yy++) for (int xx = STG_X + 1; xx <= STG_X + STG_W; xx++) if (lcd.readPixel(xx, yy) == col) n++; return n; };
    // what SondeHub would answer: the path from here in 30 s steps in the same wind, bursting at burstAlt (or already falling)
    Bal predLand = {0, 0, 0, false}; uint32_t predLandT = 0, predBurstT = 0; double predBurstAlt = 0;
    auto predOf = [&](const char* serial, const Bal& from, double burstAlt, bool falling) { std::string pts = "["; char b[200]; uint32_t t = (uint32_t)sim_time(0); Bal p = from; p.down = falling; predBurstAlt = 0; predBurstT = 0;
      for (int guard = 0; guard < 3000; guard++) { snprintf(b, sizeof b, "%s{\\\"time\\\": %u, \\\"lat\\\": %.9f, \\\"lon\\\": %.9f, \\\"alt\\\": %.3f}", guard ? ", " : "", (unsigned)t, p.la, p.lo, p.alt); pts += b; predLand = p; predLandT = t; if (!falling && p.alt > predBurstAlt) { predBurstAlt = p.alt; predBurstT = t; } if (p.alt <= 0) break; if (!p.down && p.alt >= burstAlt) p.down = true; fly(p, 30); t += 30; }
      snprintf(b, sizeof b, "[{\"vehicle\": \"%s\", \"time\": \"%s\", \"latitude\": %.6f, \"longitude\": %.6f, \"altitude\": %.1f, ", serial, iso(0).c_str(), from.la, from.lo, from.alt);
      return std::string(b) + "\"ascent_rate\": 6.0, \"descent_rate\": 6.0, \"burst_altitude\": 26000.0, \"descending\": " + (falling ? "1" : "0") + ", \"landed\": 0, \"data\": \"" + pts + "]\"}]"; };
    spSerial[0] = 0; spAskedUnix = 0; spHttp = 0; spBusy = false; if (sp) sp->ok = false;
    Bal b = {41.10, 29.30, 20000.0, false};
    sim::sondeBody = std::string("{\"W4200001\":") + frameOf("W4200001", b) + "}"; sim::sondeAmaBody = "{}";
    sondeN = 0; sondeFetchedUnix = 0; sondeTriedUnix = 0; stOn = false; stFails = 0; stHttp = 0; stHistN = 0; stHistSerial[0] = 0;
    showScreen(SCR_AIR_XTRA); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000); check(sondeN == 1 && !strcmp(sondes[0].serial, "W4200001"), "(a balloon at 20 km, still rising, is in the list)");
    const int p0 = sim::predReq;
    tap(240, XT_SND_Y0 + 5); run(2000); check(screen == SCR_SONDE_TRACK && sim::predReq == p0, "opening a balloon's page asks SondeHub nothing"); shot("173_sonde_before_prediction");
    sim::predBody = gzStore(predOf("W4200001", b, 26000.0, false));             // SondeHub expects the burst at 26 km
    tap(240, 310); run(3000);
    check(sim::predReq == p0 + 1 && sim::predUrl == "https://api.v2.sondehub.org/predictions?vehicles=W4200001" && spHttp == 0 && spFor("W4200001") && !spBusy, "a tap on the estimate area: one request for this balloon's prediction; the gzip answer is opened and read");
    check(fabsf(sp->lat - (float)predLand.la) < 1e-4f && fabsf(sp->lon - (float)predLand.lo) < 1e-4f && sp->landUnix == predLandT && !sp->descending && fabsf(sp->burstAltM - (float)predBurstAlt) < 1.0f && sp->burstUnix == predBurstT && sp->n >= 20 && sp->n <= SP_PATH_MAX,
          "landing place and time and the expected burst height and time are taken from the predicted path (thinned to at most 64 points for drawing)"); printf("  SondeHub: %d path points kept, burst %.0f m, lands %.4f / %.4f\n", sp->n, sp->burstAltM, sp->lat, sp->lon);
    check(sp->wc[0] && sp->wc[10] && fabsf(sp->we[10] - 12.0f) < 0.3f && fabsf(sp->wn[10]) < 0.3f && sp->wc[20] && fabsf(hypotf(sp->we[20], sp->wn[20]) - 35.0f) < 0.6f && sp->wc[45] && fabsf(sp->we[45] + 8.0f) < 0.3f && !sp->wc[60],
          "the wind of each 500 m layer is worked out from that path (12 m/s east at 5 km, the jet at 10 km, 8 m/s west at 22 km; nothing above the expected burst)");
    run(1200); shot("174_sonde_sh_prediction");
    { const int p1 = sim::predReq; tap(240, 310); run(2000); check(sim::predReq == p1 && spFor("W4200001"), "a second tap within five minutes asks nothing"); }
    { const int p1 = sim::predReq; tap(STB_TRACK_X + 60, SATB_Y + 30); run(6000); check(stOn && stState == ST_ONLINE && stSubscribed && sim::predReq == p1, "TRACK ON just after that: the stream is opened, the prediction is not asked a second time"); }
    // it climbs on, but bursts at 22 km - earlier than SondeHub expected
    for (int i = 0; i < 6; i++) { fly(b, 60); push("W4200001", frameOf("W4200001", b)); run(60000); }
    check(stPhase == STP_ASCENT && !stEstOk && sim::predReq == p0 + 1, "(rising; nothing more is asked while following)");
    b.down = true; fly(b, 30);
    Bal truth = b; while (truth.alt > 0) fly(truth, 1);                          // where this balloon will really come down
    push("W4200001", frameOf("W4200001", b)); run(1500);
    { const int k = stIndexOf("W4200001"); float la, lo, dr; uint32_t eta; int cov = -1;
      const float errMix = distanceKm(stEstLat, stEstLon, truth.la, truth.lo), errSh = distanceKm(sp->lat, sp->lon, truth.la, truth.lo);
      sp->ok = false; stEstimateFor(k, la, lo, eta, dr, cov); const float errOwn = distanceKm(la, lo, truth.la, truth.lo); const int modelOff = stLastModelPct; sp->ok = true;
      stEstimateFor(k, la, lo, eta, dr, cov);
      printf("  at burst (%.0f m): here with model winds %.2f km off (own %d%%, model %d%%); SondeHub's earlier prediction %.2f km off; here without model winds %.2f km off\n", b.alt, errMix, cov, stLastModelPct, errSh, errOwn);
      check(stBurst && stEstOk && cov >= 4 && cov <= 15 && stLastModelPct >= 85 && abs(cov + stLastModelPct - 100) <= 1 && modelOff == 0, "at the burst the balloon itself measured only the top layers; the wind of the layers below comes from SondeHub's predicted path");
      check(errMix < 1.5f && errSh > 4.0f && errOwn > 15.0f, "with them the estimate here is within 1.5 km of where this simulated balloon lands: closer than SondeHub's earlier prediction (it expected a later burst) and far closer than without the model winds"); }
    for (int i = 0; i < 10; i++) { fly(b, 30); push("W4200001", frameOf("W4200001", b)); run(30000); }
    showScreen(SCR_RADAR); run(12000);
    { int x, y, white = 0, dots = 0, all = 0; scr(sp->xe, sp->yn, x, y); for (int dy = -5; dy <= 5; dy++) for (int dx = -5; dx <= 5; dx++) if ((abs(dx) >= 4 || abs(dy) >= 4) && lcd.readPixel(x + dx, y + dy) == 0xFFFF) white++;
      int lx, ly, hidden = 0; scr(stHist[stHistN - 1].xe, stHist[stHistN - 1].yn, lx, ly);
      for (int i = 0; i < sp->n; i++) { if (hypotf(sp->path[i].xe, sp->path[i].yn) > rangeKm) continue; scr(sp->path[i].xe, sp->path[i].yn, x, y); const bool under = x >= lx - 14 && x <= lx + 74 && y >= ly - 16 && y <= ly + 12; if (under) { hidden++; continue; } all++; if (lcd.readPixel(x, y) == 0xFFFF || lcd.readPixel(x - 1, y - 1) == 0xFFFF) dots++; }
      check(white >= 40 && all >= 8 && dots * 10 >= all * 7, "on the radar a white square marks SondeHub's predicted landing place and white dots its predicted path (none over the balloon's own label)"); printf("  radar: square %d of 72 pixels, %d of %d path dots (%d left out under the label)\n", white, dots, all, hidden); }
    shot("175_radar_sh_prediction");
    showScreen(SCR_SONDE_TRACK); run(1200); shot("176_sonde_page_both");
    tap(STB_GRAPH_X + 50, SATB_Y + 30); run(300);
    { const int w1 = inPlot(0xFFFF); sp->ok = false; drawSondeTrackBody(); const int w0 = inPlot(0xFFFF); sp->ok = true; drawSondeTrackBody(); check(stGraph && w1 - w0 >= 60, "GRAPH: SondeHub's predicted path as white dots, with the later and higher burst it expected"); printf("  graph: %d white pixels with the prediction, %d without\n", w1, w0); }
    shot("177_sonde_graph_sh"); tap(STB_BACK_X + 50, SATB_Y + 30);
    tap(STB_QR_X + 50, SATB_Y + 30); check(stQr == 1, "(MAP QR)"); tap(240, 170); check(stQr == 2, "(the estimate made here)"); tap(240, 170); run(300); check(stQr == 3, "MAP QR has a third code: SondeHub's prediction"); printf("  QR should read https://maps.google.com/?q=%.5f,%.5f\n", sp->lat, sp->lon); shot("178_sonde_qr_sondehub");
    tap(240, 170); check(stQr == 1, "(and round to the last position)"); tap(STB_BACK_X + 50, SATB_Y + 30); check(stQr == 0 && screen == SCR_SONDE_TRACK, "(BACK)");
    // more than five minutes after the first request: a tap asks again
    { sim::predBody = gzStore(predOf("W4200001", b, 0, true)); const int p1 = sim::predReq; tap(240, 310); run(3000);
      check(sim::predReq == p1 + 1 && spHttp == 0 && sp->descending && isnan(sp->burstAltM) && distanceKm(sp->lat, sp->lon, truth.la, truth.lo) < 0.5f, "more than five minutes later a tap asks again; the newer prediction, made on the way down, replaces the old one"); }
    { const int p1 = sim::predReq; while (b.alt > 400) { fly(b, 30); push("W4200001", frameOf("W4200001", b)); run(30000); } run(125000);
      check(stPhase == STP_LANDED && sim::predReq == p1 && distanceKm(stEstLat, stEstLon, truth.la, truth.lo) < 0.5f, "down to the ground and after the signal stops: nothing is asked by itself while following"); }
    tap(STB_TRACK_X + 60, SATB_Y + 30); run(500); check(!stOn, "(TRACK OFF)");
    // --- answers that cannot be used
    { sim::us += 301ull * 1000000ull; sim::predCode = 500; const int p1 = sim::predReq; tap(240, 310); run(3000);
      check(sim::predReq == p1 + 1 && spHttp == 500 && spFor("W4200001"), "a server error is shown; the prediction already on the page stays"); run(1200); shot("179_sonde_sh_error");
      tap(240, 310); run(2000); check(sim::predReq == p1 + 1, "(not asked again at once)");
      sim::us += 61ull * 1000000ull; sim::predCode = 200; std::string bad = gzStore(predOf("W4200001", b, 0, true)); bad[bad.size() / 2] ^= 0x55; sim::predBody = bad; tap(240, 310); run(3000);
      check(sim::predReq == p1 + 2 && (spHttp == -13 || spHttp == -12) && spFor("W4200001"), "a minute after an error it can be asked again; a damaged gzip answer is refused and the old prediction stays");
      sim::us += 61ull * 1000000ull; sim::predBody = "[]"; tap(240, 310); run(3000); check(sim::predReq == p1 + 3 && spHttp == 1, "an empty answer: SondeHub has no prediction for this balloon"); run(1200); shot("180_sonde_sh_none");
      sim::us += 301ull * 1000000ull; sim::predBody = predOf("W4200001", b, 0, true); tap(240, 310); run(3000); check(sim::predReq == p1 + 4 && spHttp == 0 && spFor("W4200001"), "an answer that is not compressed is read as well");
      sim::us += 301ull * 1000000ull; setMode(MODE_DMR); showScreen(SCR_SONDE_TRACK); tap(240, 310); run(2000); check(sim::predReq == p1 + 4, "in DMR mode (its memory is needed for the voice stream) nothing is asked"); setMode(MODE_HOME); tapHome(0); run(2000); }
    // --- a recorded answer compressed by a real gzip, for another balloon; pressing TRACK asks once
    { sim::us += 601ull * 1000000ull; sim::sondeBody = std::string("{\"W4200009\":") + fj("W4200009", 20, 40.50, 31.00, 9200.0, 5.3, 12.0, 90.0) + "}"; showScreen(SCR_AIR_XTRA); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000);
      const int k = stIndexOf("W4200009"); check(k >= 0, "(another balloon)"); tap(240, XT_SND_Y0 + k * XT_DY + 5); sim::predBody = slurp(SIM_DIR "/veri/pred_real.json.gz"); const int p1 = sim::predReq;
      tap(STB_TRACK_X + 60, SATB_Y + 30); run(6000);
      check(stOn && sim::predReq == p1 + 1 && sim::predUrl.find("/predictions?vehicles=W4200009") != std::string::npos && spHttp == 0 && spFor("W4200009"), "TRACK ON for a balloon not asked about lately: SondeHub's prediction is asked once along with opening the stream");
      check(fabsf(sp->lat - 40.10208f) < 2e-4f && fabsf(sp->lon - 33.25686f) < 2e-4f && sp->landUnix == 1797005041u && fabsf(sp->burstAltM - 26054.1f) < 1.0f && sp->burstUnix == 1797003180u && sp->n > 30 && sp->wc[20] && fabsf(hypotf(sp->we[20], sp->wn[20]) - 35.0f) < 0.6f, "the recorded answer (real gzip, dynamic Huffman) gives the landing place, burst and layer winds it was made with");
      tap(STB_TRACK_X + 60, SATB_Y + 30); run(500); tap(STB_TRACK_X + 60, SATB_Y + 30); run(6000); check(stOn && sim::predReq == p1 + 1, "TRACK OFF and ON again within five minutes: not asked again"); run(400000); check(sim::predReq == p1 + 1, "(and not by itself later)");
      tap(STB_TRACK_X + 60, SATB_Y + 30); run(500); check(!stOn && !sim::swsConn, "(TRACK OFF)"); }
    // --- amateur balloons have their own address
    { sim::us += 601ull * 1000000ull; sim::sondeBody = "{}"; sim::sondeAmaBody = std::string("{\"TA1BAL-11\":{\"payload_callsign\":\"TA1BAL-11\",\"lat\":40.90,\"lon\":29.30,\"alt\":9000,\"datetime\":\"") + iso(30) + "\"}}"; showScreen(SCR_AIR_XTRA); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000);
      const int k = stIndexOf("TA1BAL-11"); check(k >= 0 && sondes[k].amateur, "(an amateur balloon)"); tap(240, XT_SND_Y0 + k * XT_DY + 5); sim::predBody = "[]"; const int p1 = sim::predReq; tap(240, 310); run(3000);
      check(sim::predReq == p1 + 1 && sim::predUrl == "https://api.v2.sondehub.org/amateur/predictions?vehicles=TA1BAL-11" && spHttp == 1 && !spFor("TA1BAL-11"), "an amateur balloon's prediction is asked at the amateur address"); }
    // put everything back
    stOn = false; stPage[0] = 0; stSerial[0] = 0; stHaveLive = false; stFails = 0; stHttp = 0; stGraph = false; stQr = 0; stHistN = 0; stHistSerial[0] = 0; stEstOk = false; stBurst = false; stTurnUnix = 0; stSinkSl = NAN; memset(stWc, 0, (sizeof(uint16_t) * (ST_LAYERS)));
    spSerial[0] = 0; spAskedUnix = 0; spHttp = 0; spBusy = false; if (sp) sp->ok = false; sim::predBody = "[]"; sim::predCode = 200;
    sondeN = 0; sondeFetchedUnix = 0; sondeTriedUnix = 0; sondeHttp = 0; sim::sondeBody = "{}"; sim::sondeAmaBody = "{}"; ognOn = on0;
    homeLat = hla; homeLon = hlo; homeAltM = halt0; rangeIdx = ri0; updateRangeKm(); needFullPush = true; setMode(MODE_HOME); run(500);
  }
  { // v5.43: the sonde's readings and a ducting hint from its air profile, a status line on HOME and on the radar, balloons heard by APRS
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    auto iso = [](int ago) { const time_t t = (time_t)sim_time(0) - ago; struct tm tmv; gmtime_r(&t, &tmv); char b[40]; strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S.000000Z", &tmv); return std::string(b); };
    // a frame with the sonde's readings (pressure < 0: this sonde sends none)
    auto fjA = [&](const char* serial, double lat, double lon, double alt, double vv, double vh, double hd, double tC, double rh, double pHpa) { char b[520], pr[40] = ""; if (pHpa >= 0) snprintf(pr, sizeof pr, "\"pressure\":%.1f,", pHpa);
      snprintf(b, sizeof b, "{\"serial\":\"%s\",\"type\":\"RS41\",\"subtype\":\"RS41-SGP\",\"lat\":%.5f,\"lon\":%.5f,\"alt\":%.1f,\"vel_v\":%.2f,\"vel_h\":%.2f,\"heading\":%.1f,\"frequency\":403.0,\"temp\":%.2f,\"humidity\":%.1f,%s\"batt\":2.9,\"sats\":9,\"uploader_callsign\":\"TA1RX\",\"datetime\":\"%s\"}", serial, lat, lon, alt, vv, vh, hd, tC, rh, pr, iso(0).c_str()); return std::string(b); };
    auto wsFrame = [](const std::string& pl) { std::string f; f += (char)0x82; if (pl.size() < 126) f += (char)pl.size(); else { f += (char)126; f += (char)(pl.size() >> 8); f += (char)(pl.size() & 255); } return f + pl; };
    auto mqttPub = [](const std::string& topic, const std::string& body) { std::string p; p += (char)0x30; size_t rl = 2 + topic.size() + body.size(); do { uint8_t b = (uint8_t)(rl % 128); rl /= 128; if (rl) b |= 0x80; p += (char)b; } while (rl); p += (char)(topic.size() >> 8); p += (char)(topic.size() & 255); return p + topic + body; };
    auto push = [&](const char* serial, const std::string& json) { sim::swsRx += wsFrame(mqttPub(std::string("sondes/") + serial, json)); };
    auto findFlight = [](const char* f) { for (int i = 0; i < planeCount; i++) if (!strcmp(planes[i].flight, f)) return i; return -1; };
    auto count = [&](int x0, int y0, int w, int h, uint16_t col) { int n = 0; for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) if (lcd.readPixel(x, y) == col) n++; return n; };
    const double hla = homeLat, hlo = homeLon; const float halt0 = homeAltM; homeLat = 41.0; homeLon = 29.0; homeAltM = NAN;
    const uint16_t cYel = uiRgb(255, 220, 0), cRed = uiRgb(255, 80, 80);
    // air that cools 6.5 C per km; kind 1: a strong inversion at 900 m (a duct); kind 2: a weaker one (steep, but no duct)
    auto prof = [](int kind, float h, float& t, float& rh) { t = 15.0f - 6.5f * h / 1000.0f; rh = 60.0f; if (kind == 1) { rh = 85.0f; if (h >= 900) { const float f = fminf(1.0f, (h - 900) / 150.0f); t += 7 * f; rh = 85 - 60 * f; } } if (kind == 2) { rh = 75.0f; if (h >= 900) { const float f = fminf(1.0f, (h - 900) / 300.0f); t += 2 * f; rh = 75 - 35 * f; } } };
    // --- refractivity and the verdict on a profile
    { check(fabsf(saRefractivity(15.0f, 60.0f, 1013.25f) - 318.7f) < 1.0f && fabsf(saStdPressure(0.0f) - 1013.25f) < 0.1f && fabsf(saStdPressure(5500.0f) - 505.1f) < 2.0f, "refractivity of sea-level air at 15 C and 60 % is about 319 N; standard pressure at 5500 m about 505 hPa");
      if (stAir == nullptr) stAir = (StAir*)ps_malloc(sizeof(StAir));
      auto fill = [&](int kind, int from, int to, bool pres) { memset(stAir, 0, sizeof(StAir)); for (int h = from; h < to; h += 25) { float t, rh; prof(kind, (float)h, t, rh); saAdd(h, t, rh, pres ? saStdPressure((float)h) : NAN); } saAnalyse(); };
      fill(0, 300, 4000, true); check(sdState == SD_NO_DUCT && sdGrad < -30.0f && sdGrad > -60.0f && sdLayers == 74 && !sdPresEst && sdLoM == 300.0f && sdHiM == 4000.0f, "standard air (cooling 6.5 C per km, steady humidity): about -40 N/km, no duct"); printf("  standard: steepest %.0f N/km\n", sdGrad);
      fill(1, 300, 4000, true); check(sdState == SD_DUCT && sdBaseM >= 850.0f && sdBaseM <= 975.0f && sdTopM >= 1025.0f && sdTopM <= 1125.0f && sdDM > 5.0f && sdDM < 15.0f && sdGrad < -157.0f, "an inversion at 900 m (7 C warmer, humidity from 85 % down to 25 %): M falls with height - a duct, with its base, top and strength"); printf("  duct: %.0f-%.0f m, dM %.1f, steepest %.0f N/km\n", sdBaseM, sdTopM, sdDM, sdGrad);
      fill(1, 300, 4000, false); check(sdState == SD_DUCT && sdPresEst && sdDM > 5.0f, "a sonde that sends no pressure: standard pressure is used, and that is noted");
      fill(2, 300, 4000, true); check(sdState == SD_STRONG && sdGrad < -79.0f && sdGrad > -157.0f && sdGradM > 850.0f && sdGradM < 1250.0f, "a weaker inversion: steeper than -79 N/km, but no duct"); printf("  steep: %.0f N/km near %.0f m\n", sdGrad, sdGradM);
      fill(1, 300, 600, true); check(sdState == SD_NONE, "fewer than eight layers or less than 400 m of them: no verdict");
      check(!saAdd(7000, 0.0f, 50.0f, NAN) && !saAdd(1000, NAN, 50.0f, 900.0f) && !saAdd(1000, 10.0f, NAN, 900.0f) && !saAdd(1000, 10.0f, 140.0f, 900.0f) && !saAdd(NO_VALUE, 10.0f, 50.0f, 900.0f), "readings above 6000 m, without temperature or humidity, or absurd ones are left out");
      memset(stAir, 0, sizeof(StAir)); sdState = SD_NONE; sdUnix = 0; sdSerial[0] = 0; }
    // --- a sonde followed from the ground up through that inversion
    setMode(MODE_HOME); tapHome(0); run(3000); ognLoad(); const bool on0 = ognOn; ognOn = false;
    const int ri0 = rangeIdx; rangeIdx = 1; updateRangeKm();
    spSerial[0] = 0; spAskedUnix = 0; spHttp = 0; spBusy = false; if (sp) sp->ok = false; sim::predBody = "[]";
    { float t, rh; prof(1, 300.0f, t, rh); sim::sondeBody = std::string("{\"W4300001\":") + fjA("W4300001", 41.05, 29.05, 300.0, 5.0, 4.0, 60.0, t, rh, saStdPressure(300.0f)) + "}"; sim::sondeAmaBody = "{}"; }
    sondeN = 0; abN = 0; sondeFetchedUnix = 0; sondeTriedUnix = 0; stOn = false; stFails = 0; stHttp = 0; stHistN = 0; stHistSerial[0] = 0;
    showScreen(SCR_AIR_XTRA); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000);
    check(sondeN == 1 && fabsf(sondes[0].tempC - 13.05f) < 0.02f && fabsf(sondes[0].humPct - 85.0f) < 0.1f && fabsf(sondes[0].presHpa - saStdPressure(300.0f)) < 0.1f && fabsf(sondes[0].battV - 2.9f) < 0.01f && sondes[0].sats == 9 && sondes[0].src == SONDE_SRC_HUB, "the list carries the sonde's readings: temperature, humidity, pressure, battery, satellites");
    char st[64]; check(!stStatusText(st, sizeof st) && stStatusHash() == 0, "no status line while nothing is followed");
    tap(240, XT_SND_Y0 + 5); run(1200); shot("181_sonde_air_row");
    tap(STB_TRACK_X + 60, SATB_Y + 30); run(6000); check(stOn && stState == ST_ONLINE && stSubscribed, "(TRACK ON)");
    for (int alt = 350; alt <= 3300; alt += 50) { float t, rh; prof(1, (float)alt, t, rh); push("W4300001", fjA("W4300001", 41.05 + (alt - 300) * 2e-6, 29.05 + (alt - 300) * 4e-6, alt, 5.0, 4.0, 60.0, t, rh, saStdPressure((float)alt))); run(10000); }
    run(6000);
    check(stPhase == STP_ASCENT && sdState == SD_DUCT && !strcmp(sdSerial, "W4300001") && sdLayers == 61 && sdBaseM >= 850.0f && sdBaseM <= 975.0f && sdTopM >= 1025.0f && sdTopM <= 1125.0f && sdDM > 5.0f && !sdPresEst && fabsf(sdLat - 41.056f) < 0.002f,
          "followed from the ground to 3300 m: the readings are gathered in 50 m layers and the inversion at 900 m is found as a duct"); printf("  followed: duct %.0f-%.0f m, dM %.1f, %d layers\n", sdBaseM, sdTopM, sdDM, sdLayers);
    check(stStatusText(st, sizeof st) && !strcmp(st, "W4300001 UP 10827ft") && stStatusHash() != 0, "the status line while it rises: name, UP, height"); printf("  status: %s\n", st);
    run(1200); shot("182_sonde_air_values");
    tap(STB_GRAPH_X + 50, SATB_Y + 30); check(stGraph == 1, "(GRAPH: the flight profile first)"); tap(240, 200); run(300);
    check(stGraph == 2 && count(274, 96, 176, 170, cRed) > 10 && count(62, 96, 174, 170, (uint16_t)TFT_YELLOW) > 100 && count(274, 96, 176, 170, 0xFFFF) > 100, "a tap on the graph: AIR PROFILE - temperature and dew point on the left, M on the right with the duct layer in red"); shot("183_sonde_air_profile");
    tap(240, 200); check(stGraph == 1, "another tap: back to the flight profile"); tap(STB_BACK_X + 50, SATB_Y + 30); check(stGraph == 0 && screen == SCR_SONDE_TRACK, "(BACK)");
    setMode(MODE_HOME); run(1500); check(screen == SCR_HOME && stOn && count(15, 452, 450, 8, (uint16_t)TFT_YELLOW) > 60, "HOME: a line at the bottom tells of the followed balloon (in place of the version)"); shot("184_home_balloon_line");
    tapHome(0); run(2000); showScreen(SCR_RADAR); run(12000); check(count(96, 462, 288, 14, cYel) > 60, "the radar carries the same line along its lower edge"); shot("185_radar_balloon_line");
    showScreen(SCR_HAM_OPEN); run(1500); check(count(15, 358, 450, 8, (uint16_t)TFT_YELLOW) > 60, "HAM RADIO > OPENINGS notes the duct found by the sonde"); shot("186_openings_duct_note");
    { uint16_t c = 0; char note[96]; check(sdNote(note, sizeof note, c) && strstr(note, "sonde W4300001 ") == note && strstr(note, ": DUCT ") && strstr(note, "(dM ") && c == (uint16_t)TFT_YELLOW && strlen(note) <= 75, "(the note names the sonde, the time, where it was, and the duct's base, top and strength)"); printf("  note: %s\n", note); }
    // down again, landed
    tapHome(0); run(2000); showScreen(SCR_SONDE_TRACK); { float t, rh; prof(1, 3000.0f, t, rh); push("W4300001", fjA("W4300001", 41.057, 29.063, 3000.0, -8.0, 4.0, 60.0, t, rh, saStdPressure(3000.0f))); } run(1500);
    check(stPhase == STP_DESCENT && stStatusText(st, sizeof st) && strstr(st, "W4300001 DOWN 9843ft, lands ") == st && strstr(st, "min") && strlen(st) <= 46, "the status line on the way down: height, where it should land and in how many minutes"); printf("  status: %s\n", st);
    run(125000); check(stPhase == STP_DESCENT && stSigLost && stStatusText(st, sizeof st) && strstr(st, "W4300001 SIGNAL LOST at 9843ft, 2min ago") == st, "v5.51.1: silent for two minutes at 3000 m (375 s from the ground at 8 m/s): SIGNAL LOST, not DOWN?"); printf("  status: %s\n", st); run(255000); check(stPhase == STP_LANDED && stStatusText(st, sizeof st) && strstr(st, "W4300001 DOWN? ") == st && strstr(st, "heard 6min ago"), "and once the time to fall has passed: DOWN?, the place to look, how long ago it was heard"); printf("  status: %s\n", st);
    tap(STB_TRACK_X + 60, SATB_Y + 30); run(500); check(!stOn && !stStatusText(st, sizeof st), "TRACK OFF: no status line");
    showScreen(SCR_RADAR); run(12000); check(count(96, 462, 288, 14, cYel) == 0, "(gone from the radar too)");
    sim::us += (6ull * 3600 + 120) * 1000000ull; showScreen(SCR_HAM_OPEN); run(1500); { uint16_t c = 0; char note[96]; check(!sdNote(note, sizeof note, c) && count(15, 358, 450, 8, (uint16_t)TFT_YELLOW) == 0, "six hours after the sounding the note is gone from OPENINGS"); }
    // --- balloons heard by APRS
    setMode(MODE_APRS); run(5000); check(aprsState == APRS_ONLINE, "(APRS mode: the APRS-IS link is up)");
    auto aprs = [&](const char* line) { sim::aprsRx += std::string(line) + "\r\n# aprsc keepalive\r\n"; run(600); };
    auto idle = [&](int ms) { for (int t = 0; t < ms; t += 20000) { sim::aprsRx += "# aprsc keepalive\r\n"; run(ms - t < 20000 ? ms - t : 20000); } };
    abN = 0; sondeN = 0; const int c0 = sim::aprsConnects;
    aprs("TA1BAL-11>APRS,TCPIP*,qAC,T2TEST:!4105.00N/02910.00EO090/020/A=030000 balloon test");
    { const int k = stIndexOf("TA1BAL-11"); check(abN == 1 && sondeN == 1 && k == 0 && sondes[k].amateur && sondes[k].src == SONDE_SRC_APRS && sondes[k].altM == 9144 && fabsf(sondes[k].velH - 10.29f) < 0.05f && sondes[k].heading == 90.0f && isnan(sondes[k].velV) && !strcmp(sondes[k].type, "APRS") && fabsf(sondes[k].lat - 41.0833f) < 0.001f,
            "a station with the balloon symbol heard on APRS-IS joins the balloon list: position, height, speed and course"); }
    idle(59400); aprs("TA1BAL-11>APRS,TCPIP*,qAC,T2TEST:!4105.20N/02910.60EO090/020/A=031200 balloon test");
    { const int k = stIndexOf("TA1BAL-11"); check(k >= 0 && sondes[k].altM == 9510 && fabsf(sondes[k].velV - 6.1f) < 0.3f, "its climb rate comes from two packets a minute apart"); printf("  APRS balloon: %+.2f m/s\n", sondes[k].velV);
      const uint32_t u0 = sondes[k].unix; aprs("TA1BAL-11>APRS,TCPIP*,qAC,T2OTHER:!4105.20N/02910.60EO090/020/A=031200 balloon test"); check(sondes[stIndexOf("TA1BAL-11")].unix == u0, "(the same packet arriving again by another route changes nothing)"); }
    aprs("TA1CAR-9>APRS,TCPIP*,qAC,T2TEST:!4105.00N/02910.00E>090/020/A=001000 car");
    aprs("TA1LOW-11>APRS,TCPIP*,qAC,T2TEST:!4105.00N/02910.00E>090/020/A=000500 on the ground");
    aprs("EA1FAR-11>APRS,TCPIP*,qAC,T2TEST:!4000.00N/00300.00WO090/020/A=030000 far away");
    check(abN == 1 && sondeN == 1, "a car, an -11 station on the ground and a balloon 2500 km away are not taken");
    aprs("TA1HI-11>APRS,TCPIP*,qAC,T2TEST:!4110.00N/02920.00E>090/020/A=020000 no balloon symbol");
    check(abN == 2 && sondeN == 2 && stIndexOf("TA1HI-11") >= 0 && sim::aprsConnects == c0, "an -11 station high above the ground is taken even without the balloon symbol; no new connection was made for any of this");
    // the list page, UPDATE, the radar
    setMode(MODE_HOME); tapHome(0); run(2000); sim::sondeBody = "{}"; sim::sondeAmaBody = "{}"; sondeFetchedUnix = 0; sondeTriedUnix = 0; showScreen(SCR_AIR_XTRA); tap(SP3_ALARM_X + 60, SATB_Y + 30); run(4000);
    check(sondeN == 2 && stIndexOf("TA1BAL-11") >= 0 && stIndexOf("TA1HI-11") >= 0, "UPDATE (SondeHub knows neither): the balloons heard by APRS stay in the list"); shot("187_air_xtra_aprs");
    showScreen(SCR_RADAR); run(12000); { const int i = findFlight("TA1BAL-11"); check(i >= 0 && planes[i].src == AC_SRC_SONDE && !strcmp(planes[i].owner, "via APRS-IS") && !strcmp(planes[i].typeCode, "HAB"), "on the radar it is a balloon, marked as heard via APRS-IS"); }
    // followed: its APRS packets go into the record
    { const uint8_t bg0 = bgAprs; bgAprs = 1; run(9000); check(aprsState == APRS_ONLINE, "(STAY CONNECTED: the APRS link is up in RADAR mode too)");
      showScreen(SCR_AIR_XTRA); tap(240, XT_SND_Y0 + stIndexOf("TA1BAL-11") * XT_DY + 5); check(screen == SCR_SONDE_TRACK && !strcmp(stPage, "TA1BAL-11"), "(its page)"); tap(STB_TRACK_X + 60, SATB_Y + 30); run(6000);
      check(stOn && stAmateur && sim::swsTopic == "amateur/TA1BAL-11" && stHistN == 1, "TRACK ON for an APRS balloon: the amateur topic of the stream, the record starts with its last APRS position");
      idle(50000); aprs("TA1BAL-11>APRS,TCPIP*,qAC,T2TEST:!4105.60N/02911.80EO095/022/A=033600 balloon test");
      check(stHistN == 2 && stPhase == STP_ASCENT && stFrames == 0 && stWc[stLayerOf(10241.0f)] > 0 && stHist[1].altM == 10241 && stStatusText(st, sizeof st) && !strcmp(st, "TA1BAL-11 UP 33599ft"), "a followed balloon's APRS packets go into its record, wind table and status line - the SondeHub stream sent nothing"); printf("  status: %s\n", st);
      run(1200); shot("188_sonde_aprs_track"); tap(STB_TRACK_X + 60, SATB_Y + 30); run(500); check(!stOn, "(TRACK OFF)"); bgAprs = bg0; run(3000); }
    // put everything back
    stOn = false; stPage[0] = 0; stSerial[0] = 0; stHaveLive = false; stFails = 0; stHttp = 0; stGraph = 0; stQr = 0; stHistN = 0; stHistSerial[0] = 0; stEstOk = false; stBurst = false; stTurnUnix = 0; stSinkSl = NAN; memset(stWc, 0, (sizeof(uint16_t) * (ST_LAYERS)));
    if (stAir) memset(stAir, 0, sizeof(StAir)); sdState = SD_NONE; sdUnix = 0; sdSerial[0] = 0; sdDirty = false; abN = 0;
    spSerial[0] = 0; spAskedUnix = 0; spHttp = 0; spBusy = false; if (sp) sp->ok = false; sim::predBody = "[]"; sim::predCode = 200;
    sondeN = 0; sondeFetchedUnix = 0; sondeTriedUnix = 0; sondeHttp = 0; sim::sondeBody = "{}"; sim::sondeAmaBody = "{}"; ognOn = on0;
    homeLat = hla; homeLon = hlo; homeAltM = halt0; rangeIdx = ri0; updateRangeKm(); needFullPush = true; setMode(MODE_HOME); run(500);
  }
  { // v5.44: contest calendar (HAM RADIO > CONTESTS) from the WA7BNM Contest Calendar RSS feed
    const uint32_t now0 = (uint32_t)sim_time(0);
    auto hhmm = [](uint32_t t) { const time_t tt = t; struct tm g; gmtime_r(&tt, &g); char b[8]; strftime(b, sizeof b, "%H%MZ", &g); return std::string(b); };
    auto mday = [](uint32_t t) { const time_t tt = t; struct tm g; gmtime_r(&tt, &g); char b[12], m[8]; strftime(m, sizeof m, "%b", &g); snprintf(b, sizeof b, "%s %d", m, g.tm_mday); return std::string(b); };
    auto same = [&](uint32_t a, uint32_t b) { return hhmm(a) + "-" + hhmm(b) + ", " + mday(a); };
    auto span = [&](uint32_t a, uint32_t b) { return hhmm(a) + ", " + mday(a) + " to " + hhmm(b) + ", " + mday(b); };
    auto item = [](const std::string& title, const std::string& desc) { return "<item><title>" + title + "</title><link>https://www.contestcalendar.com/weeklycontdetails.php?ref=1</link><description>" + desc + "</description><guid>x</guid></item>\n"; };
    auto feed = [](const std::string& items) { return std::string("<?xml version=\"1.0\"?>\n<rss version=\"2.0\"><channel><title>WA7BNM Contest Calendar</title><link>https://www.contestcalendar.com</link><description>Calendar of ham radio contests</description>\n") + items + "</channel></rss>\n"; };
    auto count = [&](int x0, int y0, int w, int h, uint16_t col) { int n = 0; for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) if (lcd.readPixel(x, y) == col) n++; return n; };
    // --- reading the times
    { const uint32_t t = 1797292800UL;                                           // 2026-12-15 00:00 UTC (a Tuesday)
      uint32_t st[CT_WIN], en[CT_WIN];
      check(ctDays(1970, 1, 1) == 0 && ctDays(2026, 12, 15) == 20802 && ctDays(2028, 2, 29) == 21243, "(day numbers, leap day included)");
      check(ctWindows("0100Z-0159Z, Dec 15", t, st, en) == 1 && st[0] == t + 3600 && en[0] == t + 3600 + 59 * 60, "a contest inside one day: 0100Z-0159Z, Dec 15");
      check(ctWindows("1400Z, Dec 19 to 1400Z, Dec 20", t, st, en) == 1 && st[0] == t + 4 * 86400 + 14 * 3600 && en[0] == st[0] + 86400, "a contest over two days: 1400Z, Dec 19 to 1400Z, Dec 20");
      check(ctWindows("0000Z-0100Z, Dec 17 and 0200Z-0300Z, Dec 18", t, st, en) == 2 && st[1] == t + 3 * 86400 + 7200 && en[1] == st[1] + 3600, "two sessions joined by 'and'");
      check(ctWindows("0000Z-2400Z, Dec 19", t, st, en) == 1 && en[0] - st[0] == 86400 && ctWindows("2300Z-0100Z, Dec 19", t, st, en) == 1 && en[0] - st[0] == 7200, "2400Z ends the day; an end before the start runs past midnight");
      check(ctWindows("1200Z, Dec 31 to 1200Z, Jan 1", t, st, en) == 1 && en[0] - st[0] == 86400 && ctWindows("0000Z-0100Z, Jan 3", t, st, en) == 1 && st[0] == t + 19 * 86400, "no year is written: across New Year the nearest year is taken");
      check(ctWindows("see rules", t, st, en) == 0 && ctWindows("2500Z-0100Z, Dec 19", t, st, en) == 0 && ctWindows("0100Z-0200Z, Foo 19", t, st, en) == 0, "text that is not a time is not taken for one"); }
    // --- the feed
    const uint32_t H = 3600;
    std::string items = item("Later Sprint", same(now0 + 30 * H, now0 + 31 * H)) + item("Running Now &amp; Then Contest", span(now0 - 5 * H, now0 + 19 * H)) + item("Finished Test", same(now0 - 4 * H, now0 - 3 * H))
                      + item("Two Session Party", same(now0 - 30 * 60, now0 + 30 * 60) + " and " + same(now0 + 26 * H, now0 + 27 * H)) + item("<![CDATA[O'Brien Memorial QSO Party with a very long name indeed]]>", span(now0 + 50 * H, now0 + 98 * H)) + item("No Time Given", "see rules");
    for (int i = 0; i < 8; i++) { char n[32]; snprintf(n, sizeof n, "Weekday Test %d", i + 1); items += item(n, same(now0 + (60 + i * 6) * H, now0 + (61 + i * 6) * H)); }
    sim::ctBody = feed(items); sim::ctCode = 200; ctN = 0; ctFetchedUnix = 0; ctTriedUnix = 0; ctHttp = 0;
    setMode(MODE_HOME); tapHome(5); run(800); check(screen == SCR_HAM, "(HAM RADIO)");
    const int r0 = sim::ctReq; run(20000); check(sim::ctReq == r0 && !ctRunningNow(), "nothing is asked while the CONTESTS page is closed");
    ctView = 0; tapHamTile(HM_ONAIR); run(3000);
    check(screen == SCR_HAM_CONTEST && sim::ctReq == r0 + 1 && sim::ctUrl == "https://www.contestcalendar.com/calendar.rss" && ctHttp == 0, "HAM RADIO > CONTESTS: opening the page asks for the feed once");
    check(ctN == 13 && ctShownN == 12, "13 contests with a readable time are kept (the one without a time is not); the finished one is not shown");
    check(!strcmp(ctEvt[ctShown[0]].name, "Two Session Party") && !strcmp(ctEvt[ctShown[1]].name, "Running Now & Then Contest") && !strcmp(ctEvt[ctShown[2]].name, "Later Sprint"), "running contests first (the one that ends soonest on top), then the coming ones by start time; &amp; is decoded");
    { bool found = false; for (int i = 0; i < ctN; i++) if (!strncmp(ctEvt[i].name, "O'Brien Memorial QSO Party with a very", 38)) found = true; check(found, "(CDATA is unwrapped, a long name is cut)"); }
    check(count(15, CT_Y0, 450, 16, (uint16_t)TFT_YELLOW) > 100 && count(15, CT_Y0 + 2 * CT_DY, 450, 16, (uint16_t)TFT_YELLOW) == 0 && ctPages() == 2, "a contest running now is yellow, coming ones are not; 12 contests make two pages"); shot("189_contests");
    tap(CTB_PAGE_X + 60, MB_Y + 30); run(300); check(ctPage == 1, "PAGE: the second page"); shot("190_contests_page2"); tap(CTB_PAGE_X + 60, MB_Y + 30); check(ctPage == 0, "(and round)");
    tap(CTB_UPD_X + 60, MB_Y + 30); run(3000); check(sim::ctReq == r0 + 1, "UPDATE within the hour asks nothing");
    run(600000); check(sim::ctReq == r0 + 1, "ten minutes on the open page: not asked again");
    tap(CTB_BACK_X + 60, MB_Y + 30); run(500); check(screen == SCR_HAM && ctRunningNow() && count(hamTileX(HM_ONAIR), hamTileY(HM_ONAIR), HAM_W, HAM_H, TFT_YELLOW) > 100, "BACK to HAM RADIO; the CONTESTS button is lit while a contest is running"); shot("191_ham_menu_contests");
    tapHamTile(HM_ONAIR); run(3000); check(sim::ctReq == r0 + 1, "opening the page again with a fresh list asks nothing");
    sim::us += 3601ull * 1000000ull; run(500); tap(CTB_UPD_X + 60, MB_Y + 30); run(3000); check(sim::ctReq == r0 + 2, "an hour later UPDATE asks once");
    { uint32_t until; int w; const int k = ctShown[0]; check(!strcmp(ctEvt[k].name, "Running Now & Then Contest"), "an hour on, the first session of the party is over: the long contest is on top");
      int tp = -1; for (int i = 0; i < ctShownN; i++) if (!strcmp(ctEvt[ctShown[i]].name, "Two Session Party")) tp = ctShown[i]; check(tp >= 0 && ctState(tp, (uint32_t)sim_time(0), until, w) == 0 && w == 1, "and the party waits for its second session"); }
    sim::ctCode = 503; sim::us += 3601ull * 1000000ull; run(500); tap(CTB_UPD_X + 60, MB_Y + 30); run(3000); check(sim::ctReq == r0 + 3 && ctHttp == 503 && ctN == 13, "a server error is shown; the last list stays"); shot("192_contests_error");
    run(300000); check(sim::ctReq == r0 + 3, "(the page does not retry by itself while the list is less than 12 hours old)");
    sim::ctCode = 200; sim::ctBody = "<html><body>maintenance</body></html>"; sim::us += 601ull * 1000000ull; run(500); tap(CTB_UPD_X + 60, MB_Y + 30); run(3000); check(sim::ctReq == r0 + 4 && ctHttp == -2 && ctN == 13, "ten minutes after an error UPDATE may ask again; an answer that is not a feed is refused");
    sim::ctBody = feed(item("Tomorrow Only", same((uint32_t)sim_time(0) + 20 * H, (uint32_t)sim_time(0) + 21 * H))); sim::us += 12ull * 3600 * 1000000ull; run(5000);
    check(sim::ctReq == r0 + 5 && ctHttp == 0 && ctN == 1, "with the page open and the list 12 hours old it is fetched again by itself");
    tap(CTB_BACK_X + 60, MB_Y + 30); run(500); check(screen == SCR_HAM && !ctRunningNow() && count(HAM_CT_X, SET_BACK_Y, HAM_CT_W, SET_BACK_H, green) < 100, "(no contest running: the button is not lit)");
    sim::us += 13ull * 3600 * 1000000ull; run(60000); check(sim::ctReq == r0 + 5, "with the page closed nothing is fetched, however old the list");
    ctN = 0; ctFetchedUnix = 0; ctTriedUnix = 0; ctHttp = 0; sim::ctBody = ""; setMode(MODE_HOME); run(500);
  }
  { // v5.45: Turkish nets (NETS view of the CONTESTS page) from Code/cevrimler.csv in the project's own repository
    auto slurp = [](const char* path) { std::string b; FILE* f = fopen(path, "rb"); if (f) { char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof buf, f)) > 0) b.append(buf, n); fclose(f); } return b; };
    auto count = [&](int x0, int y0, int w, int h, uint16_t col) { int n = 0; for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) if (lcd.readPixel(x, y) == col) n++; return n; };
    auto find = [&](const char* name) { for (int i = 0; i < ntN; i++) if (!strcmp(ntEvt[i].name, name)) return i; return -1; };
    const std::string csv = slurp(REPO_DIR "/Code/cevrimler.csv");
    // --- reading the file
    check(csv.size() > 1500 && ntParse(csv.c_str()) == 20, "the list in the repository is read: 20 nets");
    memcpy(ntEvt, ntPend, (sizeof(NtEvt) * NT_MAX)); ntN = ntPendN;
    { const int z = find("Zonguldak Telsiz Cevrimi"), a = find("#APRSThursday"), e = find("Eskisehir Telsiz Cevrimi"), k = find("Kadikoy Telsiz Cevrimi");
      check(z >= 0 && ntEvt[z].days == 0x01 && ntEvt[z].startMin == 21 * 60 && ntEvt[z].durMin == 30 && !strcmp(ntEvt[z].where, "145.725 MHz") && !strcmp(ntEvt[z].tone, "100.0") && !strcmp(ntEvt[z].call, "YM2KZ-R"), "a net's day, time, length, frequency, tone and callsign; Turkish letters are folded to plain ones");
      check(a >= 0 && ntEvt[a].days == 0x08 && ntEvt[a].startMin < 0 && ntEvt[a].durMin == 1440, "a net without a time lasts the whole day");
      check(e >= 0 && !strcmp(ntEvt[e].where, "439.200 MHz -7.6") && k >= 0 && !strcmp(ntEvt[k].where, "role her hafta degisir"), "(shift and a free-text place are kept)"); }
    check(ntParse("city,district,place\nAdana,Ceyhan,x\n") < 0 && ntParse("<html>404</html>") < 0, "another file is not taken for the nets list");
    check(ntParse("name,days,time,duration_min,where,mode,tone,callsign,organizer,city,note,source\n\"Quoted, with a comma\",1;4,07:30,,\"7.095 MHz\",SSB,,,x,,,\nNo Day,,21:00,60,x,FM,,,,,,\nBad Time,2,25:99,60,x,FM,,,,,,\n") == 2 && !strcmp(ntPend[0].name, "Quoted, with a comma") && ntPend[0].days == 0x09 && ntPend[0].startMin == 450 && ntPend[0].durMin == 60 && ntPend[1].startMin < 0,
          "quoted fields and several days are read; a row without a day is dropped, a missing length is 60 minutes, an impossible time makes it an all-day entry");
    // --- when is the next session: Tuesday 2026-12-15, Turkey time
    { const uint32_t tue1810 = 1797347400UL;                                     // 2026-12-15 15:10 UTC = 18:10 Turkey time, a Tuesday
      uint32_t secs, st; const int z = find("Zonguldak Telsiz Cevrimi"), s = find("SAKRAD Telsiz Cevrimi"), a = find("#APRSThursday"), d = find("Duzce Telsiz Cevrimi");
      check(ntState(s, tue1810, secs, st) == 0 && secs == 2 * 3600 + 50 * 60, "Tuesday 18:10 in Turkey: the Tuesday 21:00 net starts in 2 h 50 min");
      check(ntState(s, tue1810 + 3 * 3600, secs, st) == 1 && secs == 50 * 60, "at 21:10 it is running, 50 minutes left");
      check(ntState(s, tue1810 + 4 * 3600, secs, st) == 0 && secs == 6 * 86400 + 22 * 3600 + 50 * 60, "at 22:10 it is over: next Tuesday");
      check(ntState(z, tue1810, secs, st) == 0 && secs == 5 * 86400 + 24 * 3600 + 2 * 3600 + 50 * 60, "the Monday net: in six days");
      check(ntState(a, tue1810, secs, st) == 0 && secs == 86400 + 5 * 3600 + 50 * 60 && ntState(a, tue1810 + 2 * 86400, secs, st) == 1 && secs == 5 * 3600 + 50 * 60, "the all-day Thursday net starts at midnight Turkey time and runs until the next midnight");
      check(ntState(d, tue1810, secs, st) == 0 && (st / 86400UL + 3UL) % 7UL == 6, "(the Sunday net is shown on a Sunday)"); }
    // --- the page
    sim::ntBody = csv; sim::ntCode = 200; ntN = 0; ntFetchedUnix = 0; ntTriedUnix = 0; ntHttp = 0; ctView = 0;
    sim::ctBody = "<rss><channel></channel></rss>"; ctN = 0; ctFetchedUnix = 0; ctTriedUnix = 0; ctHttp = 0;
    setMode(MODE_HOME); tapHome(5); run(800); const int n0 = sim::ntReq, r0 = sim::rptReq;
    tapHamTile(HM_ONAIR); run(3000); check(screen == SCR_HAM_CONTEST && ctView == 0 && sim::ntReq == n0, "CONTESTS opens with the contests; the nets list is not asked for yet");
    tapCtNext(); run(3000);
    check(ctView == 1 && sim::ntReq == n0 + 1 && sim::rptReq == r0 && ntN == 20 && ntShownN == 20 && ntPages() == 3, "NETS: the list is fetched once from the project's repository (not the repeater list) - 20 nets on three pages");
    { bool ordered = true; uint32_t prev = 0; const uint32_t unix = (uint32_t)sim_time(0); for (int i = 0; i < ntShownN; i++) { uint32_t secs, st; const int s = ntState(ntShown[i], unix, secs, st); const uint32_t k = s == 1 ? secs : 0x40000000UL + secs; if (k < prev) ordered = false; prev = k; }
      check(ordered, "running nets first, then the coming ones by start time"); }
    shot("193_nets");
    tap(CTB_PAGE_X + 50, MB_Y + 30); run(300); check(ctPage == 1, "(PAGE)"); shot("194_nets_page2"); tap(CTB_PAGE_X + 50, MB_Y + 30); tap(CTB_PAGE_X + 50, MB_Y + 30); check(ctPage == 0, "(three pages, round)");
    tap(CTB_UPD_X + 50, MB_Y + 30); run(3000); check(sim::ntReq == n0 + 1, "UPDATE within the hour asks nothing");
    run(600000); check(sim::ntReq == n0 + 1, "ten minutes on the open page: not asked again");
    { const int c0 = sim::ctReq; tapCtNext(); tapCtNext(); run(3000); check(ctView == 0 && sim::ntReq == n0 + 1, "SWL, then CONTESTS: back to the contests");
      tapCtNext(); run(3000); check(ctView == 1 && sim::ntReq == n0 + 1 && sim::ctReq <= c0 + 1, "and to the nets again without a new download"); }
    // jump to a moment when a net is running: next Thursday 21:20 Turkey time
    { uint32_t unix = (uint32_t)sim_time(0); const uint32_t local = unix + NT_TZ_S; const int wd = (int)((local / 86400UL + 3UL) % 7UL); int ahead = (3 - wd + 7) % 7; uint32_t target = (local - local % 86400UL) + ahead * 86400UL + 21 * 3600 + 20 * 60; if (target <= local + 60) target += 7 * 86400UL;
      sim::us += (uint64_t)(target - local) * 1000000ull; sim::ntCode = 503; run(35000);
      uint32_t secs, st; const int k = find("Kapakli Telsiz Cevrimi"), b = find("TRAC Bursa Subesi Cevrimi");
      check(ntState(k, (uint32_t)sim_time(0), secs, st) == 1 && secs > 38 * 60 && secs <= 40 * 60 && ntState(b, (uint32_t)sim_time(0), secs, st) == 1 && secs > 8 * 60 && secs <= 10 * 60, "Thursday 21:20: the 60-minute nets have about 40 minutes left, the 30-minute one about 10");
      check(!strcmp(ntEvt[ntShown[0]].name, "TRAC Bursa Subesi Cevrimi") && count(15, CT_Y0, 450, 16, (uint16_t)TFT_YELLOW) > 100, "the net that ends soonest is on top, in yellow"); shot("195_nets_running");
      check(ntHttp == 503 && ntN == 20, "the list was a day old and the download failed: the last list stays"); }
    tap(CTB_BACK_X + 50, MB_Y + 30); run(500); check(screen == SCR_HAM && ntRunningNow() && count(hamTileX(HM_ONAIR), hamTileY(HM_ONAIR), HAM_W, HAM_H, TFT_YELLOW) > 100, "HAM RADIO: the CONTESTS button is lit while a net is running");
    { const int n1 = sim::ntReq; sim::us += 2ull * 86400 * 1000000ull; run(60000); check(sim::ntReq == n1, "with the page closed nothing is fetched"); }
    ntN = 0; ntFetchedUnix = 0; ntTriedUnix = 0; ntHttp = 0; sim::ntCode = 200; sim::ntBody = ""; ctView = 0; ctN = 0; ctFetchedUnix = 0; ctTriedUnix = 0; ctHttp = 0; sim::ctBody = ""; setMode(MODE_HOME); run(500);
  }
  { // v5.46: tip-of-the-hour strip on the STATION CLOCK, and the ISS on its day/night map
    auto count = [&](int x0, int y0, int w, int h, uint16_t col) { int n = 0; for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) if (lcd.readPixel(x, y) == col) n++; return n; };
    char t1[96], t2[96]; bool rem = true;
    { bool fits = TIP_N >= 40; for (int i = 0; i < TIP_N; i++) { if (strlen(TIPS[i]) > 75 || strlen(TIPS[i]) < 20) fits = false; for (const char* p = TIPS[i]; *p; p++) if ((uint8_t)*p < 0x20 || (uint8_t)*p > 0x7e) fits = false; } check(fits, "more than 40 tips, each fits one line of the screen (75 characters, plain ASCII)"); }
    ctN = 0; ntN = 0;
    const uint32_t evenMin = 1797292800UL + 9 * 3600, oddMin = evenMin + 60;
    tipText(evenMin, t1, sizeof t1, rem); tipText(evenMin + 3540, t2, sizeof t2, rem); check(!rem && !strcmp(t1, t2) && !strcmp(t1, TIPS[(evenMin / 3600) % TIP_N]), "the tip stays for the hour");
    tipText(evenMin + 3600, t2, sizeof t2, rem); check(strcmp(t1, t2) != 0 && !strcmp(t2, TIPS[(evenMin / 3600 + 1) % TIP_N]), "and the next hour brings the next one");
    tipText(oddMin, t2, sizeof t2, rem); check(!rem && !strcmp(t1, t2), "with no contest or net list loaded there is no reminder");
    // reminders from the lists already in memory
    { const uint32_t unix = (uint32_t)sim_time(0); memset(ctEvt, 0, (sizeof(CtEvt) * CT_MAX)); snprintf(ctEvt[0].name, sizeof(ctEvt[0].name), "Far Away Contest"); ctEvt[0].st[0] = unix + 30 * 3600; ctEvt[0].en[0] = unix + 54 * 3600; ctEvt[0].n = 1; ctN = 1;
      check(!ctReminder(t2, sizeof t2), "a contest more than a day away is not announced");
      snprintf(ctEvt[1].name, sizeof(ctEvt[1].name), "Weekend DX Contest"); ctEvt[1].st[0] = unix + 5 * 3600; ctEvt[1].en[0] = unix + 29 * 3600; ctEvt[1].n = 1; ctN = 2;
      check(ctReminder(t2, sizeof t2) && !strcmp(t2, "CONTEST in 5h 00m: Weekend DX Contest"), "a contest starting within a day is"); printf("  %s\n", t2);
      ctEvt[1].st[0] = unix - 3600; check(ctReminder(t2, sizeof t2) && !strcmp(t2, "CONTEST NOW: Weekend DX Contest (1d 5h left)"), "a running contest: CONTEST NOW with the time left"); printf("  %s\n", t2);
      const uint32_t local = unix + NT_TZ_S; const int wd = (int)((local / 86400UL + 3UL) % 7UL); const int nowMin = (int)((local % 86400UL) / 60UL);
      memset(ntEvt, 0, (sizeof(NtEvt) * NT_MAX)); snprintf(ntEvt[0].name, sizeof(ntEvt[0].name), "Test Net"); snprintf(ntEvt[0].where, sizeof(ntEvt[0].where), "145.600 MHz"); ntEvt[0].days = (uint8_t)(1 << wd); ntEvt[0].durMin = 60; ntN = 1;
      if (nowMin < 1300) { ntEvt[0].startMin = (int16_t)(nowMin + 30); check(ctReminder(t2, sizeof t2) && strstr(t2, "NET in ") == t2 && strstr(t2, ": Test Net, 145.600 MHz"), "a net starting within the hour comes before the contest"); printf("  %s\n", t2); }
      if (nowMin > 20) { ntEvt[0].startMin = (int16_t)(nowMin - 20); check(ctReminder(t2, sizeof t2) && !strcmp(t2, "NET NOW: Test Net, 145.600 MHz (40min left)"), "a running net: NET NOW with the time left"); printf("  %s\n", t2); }
      ntEvt[0].startMin = -1; ntEvt[0].durMin = 1440; check(ctReminder(t2, sizeof t2) && strstr(t2, "CONTEST NOW") == t2, "an all-day net is not announced");
      ntEvt[0].startMin = (int16_t)(nowMin > 20 ? nowMin - 20 : nowMin + 30); ntEvt[0].durMin = 60;
      tipText(oddMin, t2, sizeof t2, rem); check(rem && strstr(t2, "NET") == t2, "reminders take the odd minutes"); tipText(evenMin, t2, sizeof t2, rem); check(!rem && !strcmp(t2, t1), "the tip keeps the even ones"); }
    // the clock screen
    const int cr0 = sim::ctReq, nr0 = sim::ntReq, sat0 = sim::celestrak;
    setMode(MODE_HOME); showScreen(SCR_HAM_CLOCK); run(1500);
    check(count(15, TIP_Y, 450, 8, greenBright) + count(15, TIP_Y, 450, 8, (uint16_t)TFT_YELLOW) > 80 && count(15, 144, 450, 16, 0xFFFF) > 300, "STATION CLOCK: the strip is drawn between the sun line and the map");
    const int k = issIndex(); const uint16_t cTrack = uiRgb(0, 180, 255);
    check(k >= 0 && (satHaveMask & (1u << k)), "(the ISS orbit data is in memory from the SATELLITES pages)");
    { SatLook s; satLookAt(satOrbits[k], (double)sim_time(0), homeLat, homeLon, 0.0, s); const int x = HC_MAP_X + (int)((s.subLonDeg + 180.0) * WORLD_W / 360.0), y = HC_MAP_Y + (int)((90.0 - s.subLatDeg) * WORLD_H / 180.0);
      const uint16_t c = s.elDeg > 0.0 ? (uint16_t)TFT_YELLOW : (uint16_t)0xFFFF; int box = 0; for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) if (lcd.readPixel(x + dx, y + dy) == c) box++;
      check(fabs(s.subLatDeg) <= 52.0 && box >= 20 && count(HC_MAP_X, HC_MAP_Y, WORLD_W, WORLD_H, cTrack) > 150, "the map shows the ISS where it is now, with the ground track of its next orbit"); printf("  ISS over %.1f / %.1f, track %d pixels\n", s.subLatDeg, s.subLonDeg, count(HC_MAP_X, HC_MAP_Y, WORLD_W, WORLD_H, cTrack)); }
    shot("196_clock_iss_tip"); run(61000); shot("197_clock_reminder");
    check(sim::ctReq == cr0 && sim::ntReq == nr0 && sim::celestrak == sat0, "none of this downloads anything");
    { const uint16_t m0 = satHaveMask; satHaveMask &= (uint16_t)~(1u << k); clockLastMapMin = 0; drawHamClock(); check(count(HC_MAP_X, HC_MAP_Y, WORLD_W, WORLD_H, cTrack) == 0, "without orbit data the map is as before"); satHaveMask = m0; }
    ctN = 0; ntN = 0; setMode(MODE_HOME); run(500);
  }
  { // v5.47: recent earthquakes from AFAD's event service, with an alert (HAM RADIO > QUAKES)
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t k = from; k < sim::serialLog.size(); k++) if (sim::serialLog[k].find(what) != std::string::npos) n++; return n; };
    auto count = [&](int x0, int y0, int w, int h, uint16_t col) { int n = 0; for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) if (lcd.readPixel(x, y) == col) n++; return n; };
    auto iso = [](int ago) { const time_t t = (time_t)sim_time(0) - ago; struct tm g; gmtime_r(&t, &g); char b[32]; strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S", &g); return std::string(b); };
    // one event the way the service writes it: every number is a string
    auto ev = [&](int id, const char* loc, double lat, double lon, double depth, double mag, int ago) { char b[420]; snprintf(b, sizeof b, "{\"rms\":\"0.31\",\"eventID\":\"%d\",\"location\":\"%s\",\"latitude\":\"%.5f\",\"longitude\":\"%.5f\",\"depth\":\"%.2f\",\"type\":\"ML\",\"magnitude\":\"%.1f\",\"country\":\"T\xc3\xbcrkiye\",\"province\":\"x\",\"district\":\"y\",\"neighborhood\":null,\"date\":\"%s\",\"isEventUpdate\":false,\"lastUpdateDate\":null}", id, loc, lat, lon, depth, mag, iso(ago).c_str()); return std::string(b); };
    const double hla = homeLat, hlo = homeLon; homeLat = 41.0; homeLon = 29.0;
    // --- reading the answer (the two events of the real answer read on 2026-12-15)
    { const char* real = "[{\"rms\":\"0.775\",\"eventID\":\"737298\",\"location\":\"Ege Denizi\",\"latitude\":\"35.6505\",\"longitude\":\"23.85333\",\"depth\":\"71\",\"type\":\"ML\",\"magnitude\":\"3.8\",\"country\":null,\"province\":\"Mu\xc4\x9fla\",\"district\":\"Bodrum\",\"neighborhood\":null,\"date\":\"2026-12-15T15:26:52\",\"isEventUpdate\":false,\"lastUpdateDate\":null},"
                         "{\"rms\":\"0.31\",\"eventID\":\"737293\",\"location\":\"S\xc4\xb1nd\xc4\xb1rg\xc4\xb1 (Bal\xc4\xb1kesir)\",\"latitude\":\"39.17833\",\"longitude\":\"28.16683\",\"depth\":\"4.23\",\"type\":\"ML\",\"magnitude\":\"3.3\",\"country\":\"T\xc3\xbcrkiye\",\"province\":\"Bal\xc4\xb1kesir\",\"district\":\"S\xc4\xb1nd\xc4\xb1rg\xc4\xb1\",\"neighborhood\":\"Sinandede\",\"date\":\"2026-12-15T13:24:20\",\"isEventUpdate\":false,\"lastUpdateDate\":null}]";
      check(qkParse(real, strlen(real)) == 2 && qkPend[0].id == 737298 && fabsf(qkPend[0].mag - 3.8f) < 0.01f && fabsf(qkPend[0].lat - 35.6505f) < 1e-4f && fabsf(qkPend[0].depth - 71.0f) < 0.01f && !strcmp(qkPend[0].place, "Ege Denizi") && qkPend[0].unix == 1797348412UL && !strcmp(qkPend[0].type, "ML"),
            "an answer as AFAD's service gives it: numbers written as text are read, the time is taken as UTC");
      check(!strcmp(qkPend[1].place, "Sindirgi (Balikesir)") && fabsf(qkPend[1].km - 214.0f) < 6.0f && qkPend[1].unix == 1797341060UL, "Turkish letters are folded; the distance from home is worked out"); printf("  Sindirgi: %.0f km\n", qkPend[1].km);
      check(qkParse("{\"error\":\"x\"}", 13) < 0 && qkParse("<html>", 6) < 0 && qkParse("[]", 2) == 0, "something else than a list is refused; an empty list is no earthquakes");
      const char* bad = "[{\"eventID\":\"1\",\"location\":\"x\",\"latitude\":\"\",\"longitude\":\"28\",\"magnitude\":\"4\",\"date\":\"2026-12-15T13:24:20\"},{\"eventID\":\"2\",\"location\":\"y\",\"latitude\":\"39\",\"longitude\":\"28\",\"magnitude\":\"4\",\"date\":\"yesterday\"},{\"eventID\":3,\"location\":\"z\",\"latitude\":39.0,\"longitude\":28.0,\"depth\":7,\"magnitude\":4.2,\"date\":\"2026-12-15T13:24:20\"}]";
      check(qkParse(bad, strlen(bad)) == 1 && qkPend[0].id == 3 && fabsf(qkPend[0].mag - 4.2f) < 0.01f, "an event without a place or a readable time is dropped; plain numbers are read too");
      std::string many = "["; for (int i = 0; i < 30; i++) { many += (i ? "," : "") + ev(100 + i, "x", 39.0, 28.0, 7.0, 3.1, (i * 37 % 30) * 600 + 60); } many += "]";
      bool sorted = qkParse(many.c_str(), many.size()) == QK_MAX; for (int i = 1; i < qkPendN; i++) if (qkPend[i].unix > qkPend[i - 1].unix) sorted = false; check(sorted && (uint32_t)sim_time(0) - qkPend[0].unix == 60, "of 30 events in any order the 24 newest are kept, newest first"); }
    // --- background watch and the alert
    setMode(MODE_HOME); run(1000); qkLoad(); qkN = 0; qkFetchedUnix = 0; qkAlertedUnix = 0; qkLastAlertUnix = 0; qkHttp = 0; qkUseB = false; sim::qkRedirect = true; sim::qkCode = 200;
    sim::qkBody = "[" + ev(1, "Marmara Denizi", 40.80, 28.20, 9.0, 3.4, 7200) + "]"; qkTriedUnix = 0; const int q0 = sim::qkReq; const size_t n0 = sim::serialLog.size();
    run(4000);
    check(qkOn == 1 && sim::qkReq == q0 + 2 && sim::qkUrl.find("https://servisnet.afad.gov.tr/apigateway/deprem/apiv2/event/filter?start=") == 0 && sim::qkUrl.find("%20") != std::string::npos && sim::qkUrl.find("&minmag=3.0&orderby=timedesc") != std::string::npos && qkUseB && qkN == 1,
          "ALERT is on by default: the last 24 hours of M3+ are asked for in the background; the documented address redirects, so the gateway address is used");
    check(said(n0, "Deprem uyarisi") == 0 && !qkAlertActive(), "an M3.4 two hours ago, 70 km away: no alert (too old)");
    run(200000); check(sim::qkReq == q0 + 2, "(not asked again within five minutes)"); run(110000); check(sim::qkReq == q0 + 3 && sim::qkUrl.find("servisnet.afad.gov.tr") != std::string::npos, "five minutes later the next request goes straight to the address that worked");
    showScreen(SCR_SLEEP); sleepPrevScreen = SCR_HOME; check(screen == SCR_SLEEP, "(screen asleep)");
    sim::qkBody = "[" + ev(2, "Sivrice (Elaz\xc4\xb1\xc4\x9f)", 38.45, 39.31, 8.0, 4.6, 240) + "," + ev(1, "Marmara Denizi", 40.80, 28.20, 9.0, 3.4, 7800) + "]"; const size_t n1 = sim::serialLog.size();
    run(305000);
    check(said(n1, "Deprem uyarisi: M4.6 Sivrice (Elazig), ") == 1 && qkAlerts >= 1 && screen == SCR_QUAKE, "an M4.6 four minutes ago, 900 km away: alert - the screen wakes and the earthquake page opens"); shot("198_quake_alert");
    check(count(15, QKR_Y0, 450, 16, (uint16_t)TFT_YELLOW) > 100 && count(15, QKR_Y0 + QKR_DY, 450, 16, greenBright) > 100, "M4 and above in yellow, smaller ones in green");
    run(305000); check(said(n1, "Deprem uyarisi") == 1, "the same earthquake is announced once");
    tap(QKB_BACK_X + 40, MB_Y + 30); run(500); check(screen == SCR_HAM && count(hamTileX(HM_EMG), hamTileY(HM_EMG), HAM_W, HAM_H, TFT_YELLOW) > 100, "BACK: HAM RADIO, where the QUAKES button is lit for an hour after an alert"); shot("199_ham_menu_quakes");
    setMode(MODE_HOME); run(1500); { char l[96]; check(qkHomeLine(l, sizeof l) && strstr(l, "EARTHQUAKE M4.6 Sivrice (Elazig), ") == l && strlen(l) <= 75 && count(15, 452, 450, 8, (uint16_t)TFT_YELLOW) > 60, "HOME carries a line about it for an hour"); printf("  %s\n", l); } shot("200_home_quake_line");
    // near and small
    sim::qkBody = "[" + ev(3, "Cinarcik (Yalova)", 40.70, 29.10, 11.0, 3.2, 120) + "," + ev(2, "Sivrice (Elaz\xc4\xb1\xc4\x9f)", 38.45, 39.31, 8.0, 4.6, 900) + "]"; { const size_t n2 = sim::serialLog.size(); run(305000); check(said(n2, "Deprem uyarisi: M3.2 Cinarcik (Yalova), ") == 1 && screen == SCR_QUAKE, "an M3.2 only 35 km away: alert as well (near)"); }
    sim::qkBody = "[" + ev(4, "Van Golu", 38.60, 43.00, 5.0, 3.6, 100) + "," + ev(3, "Cinarcik (Yalova)", 40.70, 29.10, 11.0, 3.2, 500) + "]"; { const size_t n2 = sim::serialLog.size(); run(305000); check(said(n2, "Deprem uyarisi") == 0 && qkN == 2, "an M3.6 far away is listed but not announced"); }
    // the page
    tap(QKB_EMG_X + 50, MB_Y + 30); run(500); check(screen == SCR_HAM_EMG, "EMERGENCY: one tap to the emergency frequencies"); setMode(MODE_HOME); tapHome(5); run(500);
    (tapHamTile(HM_EMG), tap(EMG_TAB_X[2] + 40, EMG_TAB_Y + 16)); run(1500); check(screen == SCR_QUAKE, "HAM RADIO > QUAKES opens the page");
    { const int q1 = sim::qkReq; tap(QKB_UPD_X + 40, MB_Y + 30); run(3000); const int q2 = sim::qkReq; sim::us += 61ull * 1000000ull; run(300); tap(QKB_UPD_X + 40, MB_Y + 30); run(3000); check(q2 - q1 <= 1 && sim::qkReq == q2 + 1, "UPDATE: at most once a minute"); }
    tap(QKB_ALERT_X + 50, MB_Y + 30); run(300); check(qkOn == 0 && sim::nvs["airradar/quake"] == "0", "ALERT OFF is stored");
    sim::qkBody = "[" + ev(5, "Bolu", 40.70, 31.60, 9.0, 5.4, 60) + "]"; { const size_t n2 = sim::serialLog.size(); sim::us += 301ull * 1000000ull; run(5000); check(qkN == 1 && fabsf(qkEvt[0].mag - 5.4f) < 0.01f && said(n2, "Deprem uyarisi") == 0, "with ALERT off the open page still updates, but nothing is announced"); shot("201_quake_m5"); }
    tap(QKB_BACK_X + 40, MB_Y + 30); run(500); { const int q1 = sim::qkReq; sim::us += 3600ull * 1000000ull; run(20000); check(sim::qkReq == q1, "with ALERT off and the page closed nothing is asked"); }
    setMode(MODE_HOME); tapHome(5); run(300); (tapHamTile(HM_EMG), tap(EMG_TAB_X[2] + 40, EMG_TAB_Y + 16)); run(300); tap(QKB_ALERT_X + 50, MB_Y + 30); run(300); check(qkOn == 1 && sim::nvs["airradar/quake"] == "1", "(ALERT ON again)");
    sim::qkCode = 500; sim::us += 301ull * 1000000ull; run(5000); check(qkHttp == 500 && qkN == 1, "a server error is shown; the last list stays");
    { const int q1 = sim::qkReq; setMode(MODE_DMR); sim::us += 601ull * 1000000ull; run(8000); check(sim::qkReq == q1, "in DMR mode nothing is asked"); setMode(MODE_HOME); }
    sim::qkCode = 200; sim::qkRedirect = false; sim::qkBody = "[]"; qkN = 0; qkFetchedUnix = 0; qkAlertedUnix = 0; qkLastAlertUnix = 0; qkHttp = 0; homeLat = hla; homeLon = hlo; setMode(MODE_HOME); run(500);
  }
  { // v5.48: Turkish broadcasts on shortwave (SWL view of the CONTESTS page) from Code/yayinlar.csv in the project's own repository
    auto slurp = [](const char* path) { std::string b; FILE* f = fopen(path, "rb"); if (f) { char buf[4096]; size_t n; while ((n = fread(buf, 1, sizeof buf, f)) > 0) b.append(buf, n); fclose(f); } return b; };
    auto count = [&](int x0, int y0, int w, int h, uint16_t col) { int n = 0; for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) if (lcd.readPixel(x, y) == col) n++; return n; };
    auto byKhz = [&](int khz) { for (int i = 0; i < swN; i++) if (swEvt[i].khz == khz) return i; return -1; };
    const std::string csv = slurp(REPO_DIR "/Code/yayinlar.csv");
    check(csv.size() > 500 && swParse(csv.c_str()) == 7, "the schedule in the repository is read: 7 broadcasts");
    memcpy(swEvt, swPend, (sizeof(SwEvt) * SW_MAX)); swN = swPendN;
    { const int a = byKhz(15350), b = byKhz(5980), c = byKhz(6120);
      check(a >= 0 && swEvt[a].startMin == 7 * 60 && swEvt[a].endMin == 14 * 60 && !strcmp(swEvt[a].name, "Turkiye'nin Sesi Radyosu") && !strcmp(swEvt[a].target, "Avrupa"), "times written in Turkey time are kept in UTC: 10:00-17:00 is 07:00-14:00 UTC");
      check(b >= 0 && swEvt[b].startMin == 17 * 60 && swEvt[b].endMin == 22 * 60 && c >= 0 && swEvt[c].startMin == 19 * 60 + 30 && !strncmp(swEvt[c].target, "Irak, Suriye, Iran", 18), "a broadcast that runs past midnight in Turkey (20:00-01:00) ends at 22:00 UTC; a quoted target with commas is read");
      check(swEvt[a].from == 1792886400UL && swEvt[a].to == 1806278400UL, "each row carries its season: 25 October 2026 to 28 March 2027, last day included");
      const uint32_t d = 1797292800UL;                                           // 2026-12-15 00:00 UTC
      uint32_t secs; check(swState(a, d + 8 * 3600, secs) == 1 && secs == 6 * 3600 && swState(a, d + 6 * 3600, secs) == 0 && secs == 3600 && swState(a, d + 14 * 3600, secs) == 0 && secs == 17 * 3600, "on air between its hours with the time left; otherwise the time until it starts");
      const int e = byKhz(6000); check(e >= 0 && swEvt[e].startMin == 60 && swState(e, d + 23 * 3600, secs) == 0 && secs == 2 * 3600 && swState(e, d + 2 * 3600 + 1800, secs) == 1 && secs == 1800, "(04:00-06:00 in Turkey is 01:00-03:00 UTC)");
      check(swInSeason(a, d) && !swInSeason(a, 1806278400UL + 60) && !swInSeason(a, 1792886400UL - 60), "a row is in season only between its dates");
      check(swMetres(15350) == 19 && swMetres(5980) == 49 && swMetres(9650) == 31 && swMetres(11815) == 25 && swMetres(14200) == 0, "(metre bands)"); }
    check(swParse("name,days,time\nx,1,21:00\n") < 0 && swParse("station,language,khz,start,end,tz,target,site,season_from,season_to,note,source\nA,Tr,99999,10:00,11:00,UTC,x,y,,,,z\nB,Tr,7245,10:00,11:00,UTC,x,y,,,,z\nC,Tr,7245,ten,11:00,UTC,x,y,,,,z\n") == 1 && swPend[0].startMin == 600 && swPend[0].from == 0, "another file is refused; rows with an impossible frequency or time are dropped; UTC times are taken as they are");
    // --- the page
    sim::swBody = csv; sim::swCode = 200; swN = 0; swFetchedUnix = 0; swTriedUnix = 0; swHttp = 0; ctView = 0; ctPage = 0;
    sim::ctBody = "<rss><channel></channel></rss>"; sim::ntBody = slurp(REPO_DIR "/Code/cevrimler.csv");
    // put the clock inside the season, at 05:30 UTC
    { const uint32_t nowU = (uint32_t)sim_time(0); uint32_t target = 1797292800UL + 5 * 3600 + 1800; while (target <= nowU + 60) target += 86400UL; sim::us += (uint64_t)(target - nowU) * 1000000ull; printf("  clock moved to %u (season ends 1806278400)\n", (unsigned)target); check(target < 1806278400UL, "(the test clock is inside the season)"); }
    setMode(MODE_HOME); tapHome(5); run(800); const int s0 = sim::swReq;
    tapHamTile(HM_ONAIR); run(3000); tapCtNext(); run(3000); check(ctView == 1 && sim::swReq == s0, "(CONTESTS, then NETS: the broadcast schedule is not asked for yet)");
    tapCtNext(); run(3000);
    check(ctView == 2 && sim::swReq == s0 + 1 && swN == 7 && swShownN == 7, "SWL: the schedule is fetched once from the project's repository");
    check(swEvt[swShown[0]].khz == 9650 && swEvt[swShown[1]].khz == 11660 && swEvt[swShown[2]].khz == 15350 && swEvt[swShown[3]].khz == 11815, "at 05:30 UTC (08:30 in Turkey) two are on air; then the next to start, in order");
    check(count(15, CT_Y0, 450, 16, (uint16_t)TFT_YELLOW) > 100 && count(15, CT_Y0 + CT_DY, 450, 16, (uint16_t)TFT_YELLOW) > 100 && count(15, CT_Y0 + 2 * CT_DY, 450, 16, (uint16_t)TFT_YELLOW) == 0, "those on air are yellow"); shot("202_swl");
    tap(CTB_UPD_X + 40, MB_Y + 30); run(3000); run(600000); check(sim::swReq == s0 + 1, "UPDATE within the hour and ten minutes on the page: nothing more is asked");
    // the season ends
    { const uint32_t nowU = (uint32_t)sim_time(0); sim::swCode = 404; sim::us += (uint64_t)(1806278400UL + 3600 - nowU) * 1000000ull; run(35000);
      check(count(15, CT_Y0, 450, 16, (uint16_t)TFT_YELLOW) == 0 && count(15, 386, 450, 8, (uint16_t)TFT_YELLOW) > 60, "after 28 March 2027 the rows are marked as an old season and no longer shown as on air"); shot("203_swl_old_season"); }
    tapCtNext(); run(1000); check(ctView == 0, "the view button goes round: CONTESTS again");
    tap(CTB_BACK_X + 40, MB_Y + 30); run(500); { const int s1 = sim::swReq; sim::us += 2ull * 86400 * 1000000ull; run(30000); check(sim::swReq == s1, "with the page closed nothing is fetched"); }
    swN = 0; swFetchedUnix = 0; swTriedUnix = 0; swHttp = 0; sim::swCode = 200; sim::swBody = ""; ntN = 0; ntFetchedUnix = 0; ntTriedUnix = 0; ntHttp = 0; sim::ntBody = ""; ctN = 0; ctFetchedUnix = 0; ctTriedUnix = 0; ctHttp = 0; sim::ctBody = ""; ctView = 0; setMode(MODE_HOME); run(500);
  }
  { // ---- v5.49: the menu tree after Miller's law: no menu with more than seven choices
    setMode(MODE_HOME); run(500); showScreen(SCR_HOME); run(600); shot("220_home_7");
    check(HAM_ITEMS == 7 && TOOL_ITEMS == 7 && PM_ITEMS == 7 && DXMENU_ITEMS == 5 && CSET_ROWS == 7, "v5.50: HAM RADIO 7, TOOLS 7, PROPAGATION 7, DX & LOG 5 (v5.67: KIWISDR), SETTINGS 7 tiles");
    tap(homeTileX(7) + 70, homeTileY(7) + 50); check(screen == SCR_RADIO, "HOME: the eighth tile is RADIO"); tap(RDB_BACK_X + 50, MB_Y + 30); check(screen == SCR_HOME, "RADIO BACK -> HOME");
    tap(homeTileX(HT_CLOCK) + 70, homeTileY(HT_CLOCK) + 50); run(2500); check(screen == SCR_HAM_CLOCK, "HOME > STATION opens the clock at once"); shot("221_station");
    tap(STN_GPS_X + 40, 430); check(screen == SCR_GPS, "STATION > GPS"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM_CLOCK, "GPS BACK -> STATION");
    run(2500); tap(STN_WX_X + 40, 430); check(screen == SCR_FORECAST, "STATION > WEATHER"); tap(SP3_BACK_X + 40, SATB_Y + 30); check(screen == SCR_HAM_CLOCK, "WEATHER BACK -> STATION");
    run(2500); tap(240, 440); check(screen == SCR_HOME, "STATION BACK -> HOME");
    tapHome(5); run(500); check(screen == SCR_HAM, "(HAM RADIO)"); shot("222_ham_7");
    tap(hamTileX(7) + 70, hamTileY(7) + 50); tap(hamTileX(8) + 70, hamTileY(8) + 50); tap(HAM_QK_X + 30, SET_BACK_Y + 30); tap(HAM_CT_X + 90, SET_BACK_Y + 30); check(screen == SCR_HAM, "HAM RADIO: the two empty tiles and the places of the old QUAKES / CONTESTS buttons do nothing");
    tapHamTile(HM_DX); check(screen == SCR_DX_MENU, "HAM RADIO > DX & LOG"); shot("223_dx_menu");
    tapHamTile(2); check(screen == SCR_LOG, "DX & LOG > LOGBOOK"); tap(LOG_BACK_X + 30, LOG_BTN_Y + 30); check(screen == SCR_DX_MENU, "LOGBOOK BACK -> DX & LOG");
    tapHamTile(5); check(screen == SCR_DX_MENU, "DX & LOG: an empty tile does nothing"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM, "DX & LOG BACK -> HAM RADIO");
    // ON AIR: three tabs, all visible
    ctView = 1; tapHamTile(HM_ONAIR); run(1500); check(screen == SCR_HAM_CONTEST && ctView == 1, "HAM RADIO > ON AIR opens on NETS"); shot("224_onair_nets");
    tap(CTT_X[1] + 60, CTT_Y + 16); run(800); check(ctView == 0, "tab CONTESTS"); shot("225_onair_contests"); tap(CTT_X[2] + 60, CTT_Y + 16); run(800); check(ctView == 2, "tab SWL"); shot("226_onair_swl");
    { ctPage = 0; tap(CTT_X[2] + 60, CTT_Y + 16); check(ctView == 2 && screen == SCR_HAM_CONTEST, "the tab of the open view changes nothing"); }
    tap(CTT_X[0] + 60, CTT_Y + 16); run(800); check(ctView == 1, "tab NETS"); tap(CTB_BACK_X + 60, MB_Y + 30); check(screen == SCR_HAM, "ON AIR BACK -> HAM RADIO");
    // EMERGENCY: frequencies and the QUAKES tab
    tapHamTile(HM_EMG); check(screen == SCR_HAM_EMG, "HAM RADIO > EMERGENCY"); shot("227_emergency_tabs"); tap(EMG_TAB_X[1] + 40, EMG_TAB_Y + 16); check(hamEmgTab == 1 && screen == SCR_HAM_EMG, "tab IARU / INTL"); tap(EMG_TAB_X[0] + 40, EMG_TAB_Y + 16); check(hamEmgTab == 0, "tab TR AFAD");
    tap(EMG_TAB_X[2] + 40, EMG_TAB_Y + 16); run(800); check(screen == SCR_QUAKE, "tab QUAKES opens the earthquake page"); tap(QKB_EMG_X + 50, MB_Y + 30); check(screen == SCR_HAM_EMG, "and its EMERGENCY button comes back"); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HAM, "EMERGENCY BACK -> HAM RADIO");
    // PROPAGATION: seven tiles
    tapHamTile(HM_PROP); run(500); check(screen == SCR_PROP_MENU, "(PROPAGATION)"); shot("228_prop_7"); tapTile(7, HAM_Y0); tapTile(8, HAM_Y0); check(screen == SCR_PROP_MENU, "PROPAGATION: the last two tiles are empty");
    tapTile(2, HAM_Y0); check(screen == SCR_HAM_BEACONS, "PROPAGATION > BEACONS"); tap(240, 440); check(screen == SCR_PROP_MENU, "BEACONS BACK -> PROPAGATION");
    tapTile(1, HAM_Y0); run(1500); check(screen == SCR_HAM_PROP, "PROPAGATION > HF INDICES"); shot("229_hf_indices"); tap(PRI_ION_X + 40, MB_Y + 30); check(screen == SCR_IONO, "HF INDICES > IONOSONDE"); tap(PRB_BACK_X + 40, MB_Y + 30); check(screen == SCR_HAM_PROP, "IONOSONDE BACK -> HF INDICES");
    tap(PRI_BACK_X + 40, MB_Y + 30); check(screen == SCR_PROP_MENU, "HF INDICES BACK -> PROPAGATION"); tap(SET_BACK_X + 60, SET_BACK_Y + 30);
    // TOOLS: six tiles
    tapHamTile(HM_TOOLS); check(screen == SCR_HAM_TOOLS, "(TOOLS)"); shot("230_tools_6"); tapHamTile(7); check(screen == SCR_HAM_TOOLS, "TOOLS: the eighth tile is empty");
    tapHamTile(TL_REF); check(screen == SCR_HAM_REF && refPage == 0, "TOOLS > REFERENCE: phonetic alphabet"); tap(SATB_NEXT_X + 20, SATB_Y + 30); tap(SATB_NEXT_X + 20, SATB_Y + 30); check(refPage == 2, "> twice: RST"); tap(SET_BACK_X + 60, SATB_Y + 30); tap(SET_BACK_X + 60, SET_BACK_Y + 30); tap(SET_BACK_X + 60, SET_BACK_Y + 30); check(screen == SCR_HOME, "back to HOME");
    // SETTINGS: seven tiles, SYS INFO and RESET beside BACK
    tapHome(6); check(screen == SCR_COMMON, "(SETTINGS)"); shot("231_settings_7"); tapTile(8, HAM_Y0); check(screen == SCR_COMMON, "SETTINGS: the ninth tile is empty");
    tap(CBTN_INFO_X + 40, CBTN_Y + 30); check(screen == SCR_SYSINFO, "SETTINGS: SYS INFO button"); showScreen(SCR_COMMON); tap(CBTN_RST_X + 40, CBTN_Y + 30); check(screen == SCR_RESET, "SETTINGS: RESET button"); showScreen(SCR_COMMON);
    tapTile(CSET_SOUND, HAM_Y0); check(screen == SCR_SOUND, "SETTINGS: SOUND is the seventh tile"); showScreen(SCR_COMMON); tap(CBTN_BACK_X + 60, CBTN_Y + 30); check(screen == SCR_HOME, "SETTINGS BACK -> HOME");
    // APRS > NETWORK: seven tiles, ALERTS holds FRIENDS and PROXIMITY
    setMode(MODE_APRS); run(500); showScreen(SCR_MENU); tapMenu(4); run(300); check(screen == SCR_APRS_NET && axView == AXV_HUB, "(NETWORK)"); shot("232_network_7");
    tapTile(6, HAM_Y0); check(screen == SCR_APRS_FRIENDS, "NETWORK > ALERTS opens FRIENDS"); shot("233_alerts_friends"); tap(FR_PROX_X + 40, SATB_Y + 30); check(screen == SCR_APRS_PROX, "ALERTS > PROXIMITY"); tap(SET_BACK_X + 60, SATB_Y + 30); check(screen == SCR_APRS_FRIENDS, "PROXIMITY BACK -> ALERTS");
    tap(SP3_BACK_X + 40, SATB_Y + 30); check(screen == SCR_APRS_NET, "ALERTS BACK -> NETWORK"); setMode(MODE_HOME); run(500);
    // HOME: a tap on the bottom line opens the page of what it reports
    { showScreen(SCR_HOME); run(1200); const uint32_t qa = qkLastAlertUnix; const QkEvt q0 = qkLast; char sv[sizeof(stSerial)]; memcpy(sv, stSerial, sizeof(sv)); const int n0 = sondeN;
      qkLastAlertUnix = 0; stSerial[0] = 0; tap(240, 452); check(screen == SCR_HOME, "HOME: with nothing to report the bottom line does nothing");
      const uint32_t unix = (uint32_t)sim_time(0); qkLastAlertUnix = unix; qkLast.unix = unix - 120; qkLast.mag = 4.4f; snprintf(qkLast.place, sizeof(qkLast.place), "TEST"); qkLast.lat = 40.0f; qkLast.lon = 30.0f; qkLast.km = 120;
      showScreen(SCR_HOME); run(1200); shot("234_home_quake_line"); tap(240, 452); run(800); check(screen == SCR_QUAKE, "HOME: a tap on the earthquake line opens QUAKES");
      qkLastAlertUnix = 0; setMode(MODE_HOME); run(300); xtMem(); sondeN = 1; memset(&sondes[0], 0, sizeof(SondeRec)); snprintf(sondes[0].serial, sizeof(sondes[0].serial), "X4930001"); snprintf(stSerial, sizeof(stSerial), "X4930001");
      showScreen(SCR_HOME); run(600); tap(240, 452); run(800); check(screen == SCR_SONDE_TRACK && appMode == MODE_RADAR && !strcmp(stPage, "X4930001"), "HOME: a tap on the balloon line opens its TRACK page in radar mode");
      sondeN = n0; memcpy(stSerial, sv, sizeof(sv)); qkLastAlertUnix = qa; qkLast = q0; setMode(MODE_HOME); run(500); }
  }

  { // ---- v5.50: memory keyer (HAM RADIO > TOOLS > KEYER): five CW texts and five voice recordings through the speaker
    const uint8_t vol0 = sndVol; char call0[sizeof(cfgCall)]; memcpy(call0, cfgCall, sizeof(call0)); sndVol = 3; snprintf(cfgCall, sizeof(cfgCall), "TA1TST-7");
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    const int U = AUDIO_RATE * 12 / (10 * 20);                                             // one unit at 20 WPM: 960 samples
    auto play = [](int ms) { for (int k = 0; k < ms / 20 && kyState != KY_IDLE; k++) { audioTail = audioHead; run(20); } };      // the simulator has no audio task: empty the ring as the speaker would
    setMode(MODE_HOME); run(300); showScreen(SCR_HAM_TOOLS); shot("240_tools_keyer"); tapHamTile(TL_KEYER); check(screen == SCR_KEYER && kyLoaded && kyText != nullptr, "TOOLS > KEYER opens the page; the texts live in PSRAM");
    for (int m = 0; m < KY_MEMS; m++) { kySetText(m, ""); kyDeleteVoice(m); } kyWpm = 20; kySaveWpm(); kyView = 0; kyNote[0] = 0; drawKeyer(); shot("241_keyer_cw");
    { char t[KY_TEXT_MAX + 1]; kyGetText(0, t, sizeof(t)); check(!strcmp(t, "CQ CQ CQ DE TA1TST TA1TST K") && kyCustom == 0, "an unwritten memory is the default text built from the call sign, without the SSID");
      snprintf(cfgCall, sizeof(cfgCall), "TA9XYZ"); kyGetText(3, t, sizeof(t)); check(!strcmp(t, "TU 73 DE TA9XYZ [SK]"), "the default follows a changed call sign"); cfgCall[0] = 0; kyGetText(4, t, sizeof(t)); check(!strcmp(t, "MYCALL"), "no call sign: MYCALL"); snprintf(cfgCall, sizeof(cfgCall), "TA1TST-7"); }
    // text rules
    check(kySetText(0, "  cq   test [kn] ") && !strcmp(kyTextOf(0), "CQ TEST [KN]") && (kyCustom & 1), "a text is trimmed, upper-cased and stored");
    check(!kySetText(0, "A#B") && !kySetText(0, "[A") && !kySetText(0, "A]") && !kySetText(0, "[A]") && !kySetText(0, "[ABCDE]") && !kySetText(0, "[A[B]]") && !strcmp(kyTextOf(0), "CQ TEST [KN]"), "characters outside the Morse set and bad brackets are refused; the old text stays");
    { char big[80]; memset(big, 'E', 61); big[61] = 0; check(!kySetText(0, big), "61 characters are refused"); big[60] = 0; check(kySetText(0, big) && strlen(kyTextOf(0)) == 60, "60 characters fit"); }
    { kyWpm = 7; kyTextOf(1)[0] = 0; kyLoaded = false; kyLoad(); check(kyWpm == 20 && strlen(kyTextOf(0)) == 60 && (kyCustom & 1), "speed and texts come back from storage"); }
    // timing: dot 1, dash 3, inside a letter 1, between letters 3, between words 7 units; a prosign has no letter gap
    auto sendText = [&](const char* txt) { kySetText(0, txt); kyNote[0] = 0; drawKeyer(); const size_t n0 = sim::serialLog.size(); tap(KY_X + 100, KY_Y0 + 20); play(20000); return said(n0, "Keyer: M1 CW") == 1 && kyState == KY_IDLE ? (long)kySamples : -1L; };      // (a short text is over before the tap returns: the ring takes a second of sound)
    { const size_t n0 = sim::serialLog.size(); const uint32_t h0 = audioHead; check(sendText("e") == 4L * U && !strcmp(kyNote, "SENT"), "E at 20 WPM: 1 unit of tone and the letter gap"); check(audioHead - h0 == (uint32_t)(4 * U) && said(n0, "Keyer: M1 CW, 20 WPM") == 1, "the samples went to the speaker; one line in the log"); }
    check(sendText("ar") == 18L * U, "AR as two letters: 18 units"); check(sendText("[ar]") == 16L * U, "[AR] as a prosign: 16 units (no letter gap inside)"); check(sendText("e e") == 12L * U, "E E: 7 units between the words");
    check(sendText("[sk] e") == (15 + 7 + 1 + 3L) * U, "[SK] E: the prosign is 15 units (...-.-), then a word gap and a letter");
    { kyWpm = 5; kySaveWpm(); kySetText(0, "e"); tap(KY_X + 100, KY_Y0 + 20); play(20000); check(kyState == KY_IDLE && kySamples == 4u * (AUDIO_RATE * 12 / 50), "5 WPM: the unit is 240 ms"); kyWpm = 20; kySaveWpm(); }
    // stop, page change, time limit, sound off
    kySetText(1, "PARIS PARIS PARIS PARIS"); drawKeyer(); tap(KY_X + 100, KY_Y0 + KY_DY + 20); run(600); check(kyState == KY_CW && kySel == 1, "(M2 is being sent)"); shot("242_keyer_sending");
    tap(KYT_VOICE_X + 40, KYT_Y + 16); tap(KYB_UP_X + 40, MB_Y + 30); check(kyState == KY_CW && kyView == 0 && kyWpm == 20, "while sending the tabs and the speed buttons do nothing");
    tap(KY_X + 100, KY_Y0 + 3 * KY_DY + 20); check(kyState == KY_IDLE && !strcmp(kyNote, "STOPPED"), "a tap on any memory stops the sending");
    tap(KY_X + 100, KY_Y0 + KY_DY + 20); run(300); showScreen(SCR_HOME); run(200); check(kyState == KY_IDLE, "leaving the page stops the sending"); showScreen(SCR_KEYER);
    tap(KY_X + 100, KY_Y0 + KY_DY + 20); run(300); kyStartMs = millis() - KY_CW_MAX_MS - 5; run(200); check(kyState == KY_IDLE && !strcmp(kyNote, "STOPPED: TIME LIMIT"), "one sending ends after the time limit");
    tap(KY_X + 100, KY_Y0 + KY_DY + 20); run(300); tap(KYB_BACK_X + 40, MB_Y + 30); check(screen == SCR_HAM_TOOLS && kyState == KY_IDLE, "BACK stops and returns to TOOLS"); tapHamTile(TL_KEYER);
    sndVol = 0; tap(KY_X + 100, KY_Y0 + 20); check(kyState == KY_IDLE && strstr(kyNote, "SOUND IS OFF"), "sound off: nothing is sent, the page says why"); sndVol = 3;
    // speed buttons
    kyWpm = 39; tap(KYB_UP_X + 40, MB_Y + 30); tap(KYB_UP_X + 40, MB_Y + 30); check(kyWpm == 40, "WPM + stops at 40"); kyWpm = 6; tap(KYB_DN_X + 40, MB_Y + 30); tap(KYB_DN_X + 40, MB_Y + 30); check(kyWpm == 5, "WPM - stops at 5"); kyWpm = 20; kySaveWpm();
    // keyboard
    tap(KY_X + KY_W - 20, KY_Y0 + 2 * KY_DY + 20); check(screen == SCR_KEYBOARD && kbPurpose == KB_KEYER && kyEdit == 2 && !strcmp(kbText, "CQ TEST TA1TST TA1TST"), "EDIT opens the keyboard with the current text"); shot("243_keyer_keyboard");
    snprintf(kbText, sizeof(kbText), "cq #"); keyerKeyboardDone(true); check(screen == SCR_KEYBOARD && !(kyCustom & 4), "a bad text stays on the keyboard"); snprintf(kbText, sizeof(kbText), "qrz de ta1tst [kn]"); keyerKeyboardDone(true);
    check(screen == SCR_KEYER && !strcmp(kyTextOf(2), "QRZ DE TA1TST [KN]") && kyEdit == -1, "OK stores the text"); tap(KY_X + KY_W - 20, KY_Y0 + 2 * KY_DY + 20); kbText[0] = 0; keyerKeyboardDone(true); check(!(kyCustom & 4), "an empty text brings the default back");
    tap(KY_X + KY_W - 20, KY_Y0 + 20); snprintf(kbText, sizeof(kbText), "ZZZ"); keyerKeyboardDone(false); check(screen == SCR_KEYER && strcmp(kyTextOf(0), "ZZZ") != 0, "CANCEL changes nothing");
    // voice memories: uploaded through the web panel, stored on FFat, played from PSRAM
    tap(KYT_VOICE_X + 40, KYT_Y + 16); check(kyView == 1, "tab VOICE"); shot("244_keyer_voice_empty"); tap(KY_X + 100, KY_Y0 + 20); check(kyState == KY_IDLE && strstr(kyNote, "NO RECORDING"), "an empty voice memory sends nothing");
    { auto http = [](const std::string& req) { sim::webOut.clear(); sim::webIn = req; sim::webPending = true; run(300); return sim::webOut; };
      showScreen(SCR_WEB); check(webStart(), "(web panel on)"); std::string r = http("POST /api/login HTTP/1.1\r\nContent-Length: 6\r\n\r\n" + std::string(webPin)); const std::string tk = webToken;
      auto get = [&](const std::string& path) { return http("GET " + path + " HTTP/1.1\r\nX-Token: " + tk + "\r\n\r\n"); };
      auto post = [&](const std::string& path, const std::string& b) { return http("POST " + path + " HTTP/1.1\r\nContent-Length: " + std::to_string(b.size()) + "\r\nX-Token: " + tk + "\r\n\r\n" + b); };
      r = http("GET /api/keyer HTTP/1.1\r\n\r\n"); check(r.find("401") != std::string::npos || r.find("Not signed in") != std::string::npos, "the keyer API needs the PIN like the rest");
      r = get("/"); check(r.find("KEYER MEMORIES") != std::string::npos && r.find("function kyUp(") != std::string::npos, "the panel page has the keyer section");
      r = get("/api/keyer"); check(r.find("\"ok\":true,\"wpm\":20,\"max\":192000,\"rate\":16000,\"busy\":false") != std::string::npos && r.find("{\"text\":\"CQ CQ CQ DE TA1TST TA1TST K\",\"custom\":false}") == std::string::npos && r.find("{\"text\":\"PARIS PARIS PARIS PARIS\",\"custom\":true}") != std::string::npos && r.find("\"voice\":[0,0,0,0,0]") != std::string::npos, "GET /api/keyer: speed, texts, recordings");
      r = post("/api/keyer/cw?m=3", "cq wwff de ta1tst [ar]"); check(r.find("\"ok\":true") != std::string::npos && !strcmp(kyTextOf(3), "CQ WWFF DE TA1TST [AR]"), "POST cw: a text is stored");
      r = post("/api/keyer/cw?m=3", "caf\xC3\xA9"); check(r.find("only A-Z") != std::string::npos && !strcmp(kyTextOf(3), "CQ WWFF DE TA1TST [AR]"), "a bad text is refused with the reason"); r = post("/api/keyer/cw?m=5", "E"); check(r.find("bad memory number") != std::string::npos, "memory 6 does not exist");
      r = post("/api/keyer/cw?m=3", std::string(61, 'E')); check(r.find("\"ok\":true") == std::string::npos, "61 characters are refused"); r = post("/api/keyer/cw?m=3", ""); check(r.find("\"ok\":true") != std::string::npos && !(kyCustom & 8), "an empty text restores the default");
      r = post("/api/keyer/wpm?v=45", ""); check(r.find("5 to 40") != std::string::npos && kyWpm == 20, "speed outside 5..40 is refused"); r = post("/api/keyer/wpm?v=18", ""); check(r.find("\"ok\":true") != std::string::npos && kyWpm == 18, "speed from the web"); kyWpm = 20; kySaveWpm();
      std::string up(20000, '\0'); for (size_t i = 0; i < up.size(); i++) up[i] = (char)(128 + (int)(100 * sin(i * 0.2)));
      bool okp = true; for (size_t o = 0; o < up.size(); o += 8192) { r = post("/api/keyer/up?m=2&off=" + std::to_string(o), up.substr(o, 8192)); if (r.find("\"ok\":true") == std::string::npos) okp = false; }
      r = post("/api/keyer/up?m=2&done=1&len=19999", ""); check(okp && r.find("incomplete") != std::string::npos && kyVoiceLen[2] == 0, "a length that does not match what arrived is refused");
      for (size_t o = 0; o < up.size(); o += 8192) post("/api/keyer/up?m=2&off=" + std::to_string(o), up.substr(o, 8192));
      r = post("/api/keyer/up?m=2&done=1&len=20000", ""); check(r.find("\"ok\":true") != std::string::npos && kyVoiceLen[2] == 20000 && FFat.exists("/key3.pcm") && !FFat.exists("/key3.pcm.tmp"), "upload in parts, then done: the recording is a file on the device");
      r = post("/api/keyer/up?m=1&off=8192", "abc"); r = post("/api/keyer/up?m=1&done=1&len=8195", ""); check(r.find("incomplete") != std::string::npos && kyVoiceLen[1] == 0, "an upload with a hole is refused");
      r = post("/api/keyer/up?m=1&off=192000", "x"); check(r.find("bad part") != std::string::npos, "a part past 12 s is refused"); r = post("/api/keyer/up?m=1&off=0", ""); check(r.find("bad part") != std::string::npos, "an empty part is refused");
      r = get("/api/keyer"); check(r.find("\"voice\":[0,0,20000,0,0]") != std::string::npos, "the list shows the recording");
      for (size_t o = 0; o < up.size(); o += 8192) post("/api/keyer/up?m=0&off=" + std::to_string(o), up.substr(o, 8192)); post("/api/keyer/up?m=0&done=1&len=20000", ""); check(kyVoiceLen[0] == 20000, "(a second recording)");
      r = post("/api/keyer/del?m=0", ""); check(r.find("\"ok\":true") != std::string::npos && kyVoiceLen[0] == 0 && !FFat.exists("/key1.pcm"), "delete from the web");
      // playing
      showScreen(SCR_KEYER); kyView = 1; drawKeyer(); shot("245_keyer_voice"); const uint32_t h0 = audioHead; tap(KY_X + 100, KY_Y0 + 2 * KY_DY + 20); check(kyState == KY_VOICE && kySel == 2, "a tap sends the recording"); run(300);
      showScreen(SCR_WEB); run(100); check(kyState == KY_IDLE, "(leaving the page stopped it)"); showScreen(SCR_KEYER); kyView = 1; tap(KY_X + 100, KY_Y0 + 2 * KY_DY + 20); play(20000);
      check(kyState == KY_IDLE && kySamples == 20000 && !strcmp(kyNote, "SENT") && audioHead - h0 >= 20000, "the whole recording went to the speaker: one sample per byte");
      tap(KY_X + 100, KY_Y0 + 2 * KY_DY + 20); kyStartMs = millis() - KY_VOICE_MAX_MS - 5; run(200); check(kyState == KY_IDLE && !strcmp(kyNote, "STOPPED: TIME LIMIT"), "a voice sending ends after 30 s");
      tap(KY_X + 100, KY_Y0 + 2 * KY_DY + 20); check(kyState == KY_VOICE, "(sending again)"); kyUpBytes = 0; kyUpMem = -1; check(!kyWebPart(1, 0, (const uint8_t*)"ab", 2) && !kyWebDelete(2), "while sending no upload and no delete from the web"); kyStop("STOPPED");
      // delete: second tap within 3 s
      drawKeyer(); tap(KY_X + KY_W - 20, KY_Y0 + 2 * KY_DY + 20); check(kyDelAsk == 2 && kyVoiceLen[2] == 20000, "DEL asks first"); shot("246_keyer_del_sure"); run(3600); check(kyDelAsk == -1 && kyVoiceLen[2] == 20000, "no second tap in 3 s: nothing deleted");
      tap(KY_X + KY_W - 20, KY_Y0 + 2 * KY_DY + 20); tap(KY_X + KY_W - 20, KY_Y0 + 2 * KY_DY + 20); check(kyVoiceLen[2] == 0 && !FFat.exists("/key3.pcm"), "the second tap deletes the recording");
      tap(KY_X + KY_W - 20, KY_Y0 + 20); check(kyDelAsk == -1 && kyState == KY_IDLE, "an empty memory has no DEL button");
      showScreen(SCR_HOME); run(300);
    }
    for (int m = 0; m < KY_MEMS; m++) { kySetText(m, ""); kyDeleteVoice(m); } kyView = 0; kyNote[0] = 0; sndVol = vol0; memcpy(cfgCall, call0, sizeof(call0)); setMode(MODE_HOME); run(300);
  }

  { // ---- v5.51: low internal memory warning (the failure of 5.44 - 5.48 was invisible until nothing connected)
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    const size_t f0 = sim::heapFree, b0 = sim::heapBlock; setMode(MODE_HOME); run(500); showScreen(SCR_HOME); run(6000);
    check(!memLow && said(0, "Bellek: ic bos ") == 1, "enough memory: no warning; one summary line a minute after the start");
    { const size_t d0 = sim::serialLog.size(); run(61000); check(said(0, "Dongu: ") >= 1 && said(0, " tur/s, en uzun tur ") >= 1 && said(d0, "Dongu: ") >= 1, "v5.60.2: the log gets a main-loop line (turns per second, longest turn) every minute"); }
    auto red = [] { int n = 0; const uint16_t c = uiRgb(255, 80, 80); for (int y = 444; y < 462; y++) for (int x = 20; x < 460; x++) if (lcd.readPixel(x, y) == c) n++; return n; };
    check(red() == 0, "(no red line on HOME)");
    size_t n0 = sim::serialLog.size(); const uint32_t c0 = memLowCount; sim::heapFree = 15000; run(6000); check(memLow && memLowCount == c0 + 1 && said(n0, "IC BELLEK AZ (bos 15000") == 1, "free internal memory under 16000: warning, one line in the log");
    run(1500); check(red() > 200, "HOME: the bottom line says LOW MEMORY in red"); shot("250_home_low_memory");
    tap(240, 452); check(screen == SCR_SYSINFO, "a tap on the line opens SYS INFO"); run(1500); shot("251_sysinfo_low_memory");
    { int n = 0; const uint16_t c = uiRgb(255, 80, 80); for (int y = 52 + 3 * 28; y < 52 + 4 * 28; y++) for (int x = 200; x < 464; x++) if (lcd.readPixel(x, y) == c) n++; check(n > 100, "SYS INFO: the memory row is red and says LOW"); }
    n0 = sim::serialLog.size(); run(30000); check(said(n0, "IC BELLEK AZ") == 0, "the line is not repeated every 5 s (once in 10 minutes)");
    sim::heapFree = 17000; run(6000); check(memLow, "hysteresis: 17000 is not enough to clear it"); n0 = sim::serialLog.size(); sim::heapFree = 30000; run(6000); check(!memLow && said(n0, "yeniden yeterli") == 1, "30000: the warning ends");
    sim::heapBlock = 7000; run(6000); check(memLow && memLowCount == c0 + 2, "a largest block under 8000 warns too, with plenty free"); sim::heapBlock = b0; run(6000); check(!memLow, "(cleared)");
    { showScreen(SCR_HOME); run(1500); check(red() == 0, "HOME: the line is gone"); }
    sim::heapFree = f0; sim::heapBlock = b0; run(6000);
    { // 5.60.5: the unchanging radar background is drawn once into a second canvas; the frame stays pixel for pixel the same
      setMode(MODE_RADAR); showScreen(SCR_RADAR); run(3000);
      check(radarCanvas.getBuffer() != nullptr && radarBg.getBuffer() != nullptr && radarBgMask != nullptr, "v5.60.5: the background canvas and its mask are allocated with the radar canvas");
      static uint8_t oldA[RADAR_CANVAS_BYTES], oldB[RADAR_CANVAS_BYTES];
      auto same = [&](const char* what) {                 // old path, new path, old path again: the new frame equals both
        bool ok = true; int frames = 0;
        const float angles[] = { 0.0f, 37.5f, 95.0f, 181.0f, 268.2f, 300.0f, 359.6f };
        for (float a : angles) {
          sweepAngle = a;
          radarBgUse = false; drawRadarFrame(); memcpy(oldA, radarCanvas.getBuffer(), RADAR_CANVAS_BYTES);
          radarBgUse = true;  drawRadarFrame(); const bool n1 = memcmp(oldA, radarCanvas.getBuffer(), RADAR_CANVAS_BYTES) == 0;
          memcpy(oldB, radarCanvas.getBuffer(), RADAR_CANVAS_BYTES);
          radarBgUse = false; drawRadarFrame(); const bool n2 = memcmp(oldB, radarCanvas.getBuffer(), RADAR_CANVAS_BYTES) == 0;
          radarBgUse = true;
          if (!(n1 && n2)) { ok = false; printf("  radar background differs (%s) at sweep %.1f\n", what, a); }
          frames++;
        }
        return ok && frames == 7;
      };
      int shown = 0; for (int i = 0; i < planeCount; i++) if (liveState[i] != T_HIDDEN) shown++;
      check(same("start") && planeCount > 0, "v5.60.5: the frame drawn over the copied background is byte for byte the frame of the old path (7 sweep angles, aircraft on screen)");
      uint32_t b0 = radarBgBuilds; drawRadarFrame(); drawRadarFrame();
      check(radarBgBuilds == b0, "(nothing changed: the background is not drawn again)");
      const int ri0 = rangeIdx; rangeIdx = (rangeIdx + 1) % 4; updateRangeKm(); b0 = radarBgBuilds;
      check(same("range") && radarBgBuilds == b0 + 1, "v5.60.5: a new range redraws the background once (labels), frame still the same as the old path");
      const uint8_t u0 = unitDist; unitDist = !u0; b0 = radarBgBuilds;
      check(same("unit") && radarBgBuilds == b0 + 1, "(km / NM redraws it)");
      unitDist = u0; rangeIdx = ri0; updateRangeKm();
      const uint8_t th0 = uiTheme; b0 = radarBgBuilds; themeApply(th0 == THEME_GREEN ? THEME_AMBER : THEME_GREEN, false); drawRadarFrame();
      check(radarBgBuilds == b0 + 1, "v5.60.5: a new theme redraws the background");
      themeApply(th0, false);
      displayRotation = 1; applyAspect(); b0 = radarBgBuilds;
      check(same("rotation") && radarBgBuilds == b0 + 1, "(a rotated screen, other pixel aspect: redrawn and still the same)");
      displayRotation = 0; applyAspect(); drawRadarFrame();
      showScreen(SCR_HOME); run(300);
      check(radarCanvas.getBuffer() == nullptr && radarBg.getBuffer() == nullptr && radarBgMask == nullptr, "v5.60.5: leaving the radar frees the background canvas and its mask too");
      showScreen(SCR_RADAR); run(300);
      check(radarBg.getBuffer() != nullptr && radarBgMask != nullptr, "(and coming back allocates them again)");
      (void)shown; needFullPush = true; setMode(MODE_HOME); run(500);
    }
    { // 5.60.5: the mesh save no longer holds up a page change when only the nodes changed
      check(meshAlloc(), "(mesh tables)");
      setMode(MODE_HOME); showScreen(SCR_HOME); run(2500); meshStoreFlush(); run(2500);
      size_t n0 = sim::serialLog.size(); meshMarkNodesDirty();
      showScreen(SCR_SETTINGS); showScreen(SCR_HOME); showScreen(SCR_SETTINGS);
      check(said(n0, "Mesh dugum kaydi:") == 0 && meshNodesDirty, "v5.60.5: only nodes changed: page changes do not write the mesh file");
      meshStoreService(millis() - 7);
      check(said(n0, "Mesh dugum kaydi:") == 0 && meshNodesDirty, "(a node time written in the same turn does not count as 15 minutes: signed difference)");
      meshStoreSavedMs = 0; meshStoreDirty = true; n0 = sim::serialLog.size(); showScreen(SCR_HOME);
      check(said(n0, "Mesh dugum kaydi:") == 0 && !meshStoreDirty && meshNodesDirty, "v5.63: a message changed: the page change does not write the nodes with it");
      run(2500); meshMarkNodesDirty(); sim::us += 14ull * 60ull * 1000000ull; n0 = sim::serialLog.size(); meshStoreService(millis() - 7); showScreen(SCR_SETTINGS);
      check(said(n0, "Mesh dugum kaydi:") == 0 && meshNodesDirty, "(14 minutes later: still not written)");
      sim::us += 61ull * 1000000ull; n0 = sim::serialLog.size(); meshStoreService(millis() - 7);
      check(said(n0, "Mesh dugum kaydi:") == 1 && !meshNodesDirty && screen == SCR_SETTINGS, "v5.60.5: 15 minutes after the first node change the nodes are written even without a page change");
      run(2500); meshMarkNodesDirty(); n0 = sim::serialLog.size(); showScreen(SCR_SLEEP);
      check(said(n0, "Mesh dugum kaydi:") == 1 && !meshNodesDirty, "v5.60.5: going to sleep writes the waiting node changes");
      showScreen(SCR_HOME); run(2500); meshMarkNodesDirty(); n0 = sim::serialLog.size(); meshStoreFlush();
      check(said(n0, "Mesh dugum kaydi:") == 1 && !meshNodesDirty, "(and so does the flush before a firmware update)");
      run(500);
    }
    { // 5.60.5: MOON page reads its calculation from a cache; the picture stays the same
      setMode(MODE_HOME); showScreen(SCR_PROP_MENU); run(300);
      auto grab = []() { std::vector<uint16_t> v; v.reserve(480 * 356); for (int y = 44; y < 400; y++) for (int x = 0; x < 480; x++) v.push_back(lcd.readPixel(x, y)); return v; };
      uint32_t c0 = moonCalcs; showScreen(SCR_MOON); const std::vector<uint16_t> p1 = grab();
      check(moonClockOk() && moonCalcs == c0 + 1, "v5.60.5: opening MOON calculates once");
      showScreen(SCR_MOON); const std::vector<uint16_t> p2 = grab();
      check(moonCalcs == c0 + 1 && p2 == p1, "v5.60.5: a redraw reads the cache (no new calculation) and draws the same picture");
      drawMoonBody(true); const std::vector<uint16_t> p3 = grab();
      check(moonCalcs == c0 + 2 && p3 == p1, "(a fresh calculation at the same time draws the same picture as the cached one)");
      const double la0 = homeLat; homeLat += 1.0; showScreen(SCR_MOON);
      check(moonCalcs == c0 + 3, "(a new home position calculates again)");
      homeLat = la0; showScreen(SCR_MOON); c0 = moonCalcs; propExtraService(moonDrawMs + 60000UL);
      check(moonCalcs == c0 + 1, "(the one-minute refresh calculates again)");
      showScreen(SCR_PROP_MENU); run(300); c0 = moonCalcs; showScreen(SCR_MOON);
      check(moonCalcs == c0 + 1, "(leaving and opening the page again calculates again)");
      showScreen(SCR_HOME); run(300);
    }
  }

  { // ---- v5.51.1: findings of the two daily reviews (data protection and wording)
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    auto put = [](const char* path, const std::string& body) { File f = FFat.open(path, "w"); if (f) { f.write((const uint8_t*)body.data(), body.size()); f.close(); } };
    auto sizeOf = [](const char* path) { if (!FFat.exists(path)) return -1L; File f = FFat.open(path, "r"); const long n = f ? (long)f.size() : -1L; if (f) f.close(); return n; };
    setMode(MODE_HOME); run(300);
    // logbook: an earlier rescue copy is never deleted
    { qsoLoad(); if (qsoDirty) qsoSave(); std::string keep; { File f = FFat.open("/qso.dat", "r"); if (f) { keep.resize(f.size()); f.read((uint8_t*)&keep[0], keep.size()); f.close(); } } const bool had = FFat.exists("/qso.dat");
      for (int k = 0; k < 10; k++) { char c[16]; if (k == 0) snprintf(c, sizeof c, "/qso.bad"); else snprintf(c, sizeof c, "/qso.bad%d", k); FFat.remove(c); }
      put("/qso.bad", "OLD-RESCUE"); put("/qso.dat", "this is not a logbook"); qsoLoaded = false; size_t n0 = sim::serialLog.size(); qsoLoad();
      check(sizeOf("/qso.bad") == 10 && sizeOf("/qso.bad1") == 21 && !FFat.exists("/qso.dat") && qsoLoaded && qsoCount == 0 && said(n0, "saklandi: /qso.bad1") == 1, "an unreadable logbook is set aside under a free name; the earlier rescue copy stays");
      for (int k = 2; k < 10; k++) { char c[16]; snprintf(c, sizeof c, "/qso.bad%d", k); put(c, "x"); }
      put("/qso.dat", "broken again"); qsoLoaded = false; n0 = sim::serialLog.size(); qsoLoad();
      check(!qsoLoaded && sizeOf("/qso.dat") == 12 && sizeOf("/qso.bad") == 10 && sizeOf("/qso.bad1") == 21 && said(n0, "on kurtarma kopyasi da dolu") == 1, "all ten names taken: nothing is deleted and the logbook counts as not loaded");
      check(!qsoSave() && sizeOf("/qso.dat") == 12, "(and a logbook that was not loaded is not written over)");
      for (int k = 0; k < 10; k++) { char c[16]; if (k == 0) snprintf(c, sizeof c, "/qso.bad"); else snprintf(c, sizeof c, "/qso.bad%d", k); FFat.remove(c); }
      FFat.remove("/qso.dat"); if (had) put("/qso.dat", keep); qsoLoaded = false; qsoLoad(); }
    // SSTV: a short picture file is not sent as a full-size BMP
    { static uint16_t img[SSTV_W * 16]; for (int i = 0; i < SSTV_W * 16; i++) img[i] = (uint16_t)(i * 7);
      const uint32_t id = sstvGalAdd(0, 0, 16, "TEST", img); check(id != 0 && sstvGalFind(id) >= 0, "(a picture in the gallery)");
      auto http = [](const std::string& req) { sim::webOut.clear(); sim::webIn = req; sim::webPending = true; run(300); return sim::webOut; };
      showScreen(SCR_WEB); check(webStart(), "(web panel on)"); std::string r = http("POST /api/login HTTP/1.1\r\nContent-Length: 6\r\n\r\n" + std::string(webPin)); const std::string tk = webToken;
      r = http("GET /api/sstv/bmp?id=" + std::to_string(id) + " HTTP/1.1\r\nX-Token: " + tk + "\r\n\r\n"); check(r.find("200 OK") != std::string::npos && r.find("Content-Length: " + std::to_string(54 + SSTV_W * 3 * 16)) != std::string::npos && r.size() > (size_t)(SSTV_W * 3 * 16), "a whole picture downloads as a BMP of its full size");
      char p[32]; sstvPath(p, sizeof p, id, "565"); put(p, std::string((size_t)SSTV_W * 2 * 9, 'x')); size_t n0 = sim::serialLog.size();
      r = http("GET /api/sstv/bmp?id=" + std::to_string(id) + " HTTP/1.1\r\nX-Token: " + tk + "\r\n\r\n"); check(r.find("200 OK") == std::string::npos && r.find("No such SSTV picture") != std::string::npos && said(n0, "dosyasi eksik") == 1, "a picture file that is too short is refused instead of being padded with black rows");
      const int gi = sstvGalFind(id); if (gi >= 0) { sstvGalRemoveAt(gi); sstvGalSave(); } showScreen(SCR_HOME); run(300); }
    // earthquakes: a stale list does not say "no earthquake"; alerts are told apart by event id
    { const int n0q = qkN; const uint32_t f0 = qkFetchedUnix, a0 = qkLastAlertUnix, au0 = qkAlertedUnix; const int http0 = qkHttp; const QkEvt l0 = qkLast; const uint32_t al0 = qkAlerts; const uint8_t v0 = sndVol; sndVol = 0;
      const uint32_t unix = (uint32_t)sim_time(0); qkMem(); qkSeenN = qkSeenAt = 0; qkLastAlertUnix = 0;
      qkN = 0; qkHttp = 0; qkFetchedUnix = unix - 600; check(!qkStale(), "a list of ten minutes ago is current"); qkFetchedUnix = unix - 36 * 3600; check(qkStale(), "a list of 36 hours ago is not");
      showScreen(SCR_QUAKE); run(300); qkN = 0; qkHttp = 0; qkBusy = false; qkFetchedUnix = unix - 36 * 3600; drawQuakes(); shot("260_quakes_stale");
      { int yel = 0; for (int y = 180; y < 204; y++) for (int x = 40; x < 440; x++) if (lcd.readPixel(x, y) == (uint16_t)TFT_YELLOW) yel++; check(yel > 100, "an empty list that is 36 hours old is shown in yellow as out of date, not as 'no earthquake'"); }
      auto mk = [&](int i, uint32_t id, uint32_t ago, float mag) { QkEvt& e = qkEvt[i]; memset(&e, 0, sizeof e); e.id = id; e.unix = unix - ago; e.mag = mag; e.lat = 40.0f; e.lon = 30.0f; e.depth = 7; e.km = 50; snprintf(e.place, sizeof e.place, "EVT%lu", (unsigned long)id); snprintf(e.type, sizeof e.type, "ML"); };
      showScreen(SCR_RADAR); run(200); size_t n1 = sim::serialLog.size(); mk(0, 101, 60, 4.5f); qkN = 1; qkCheckAlerts(); check(said(n1, "Deprem uyarisi: M4.5 EVT101") == 1 && qkLast.id == 101, "a new M4.5: one alert");
      qkCheckAlerts(); check(said(n1, "Deprem uyarisi") == 1, "the same list again: no second alert");
      mk(0, 101, 120, 4.5f); mk(1, 102, 400, 4.2f); qkN = 2; qkCheckAlerts(); check(said(n1, "Deprem uyarisi: M4.2 EVT102") == 1 && qkLast.id == 102, "an earthquake that enters the list late, with an earlier time than the one already alerted: alerted (it was skipped before)");
      mk(0, 103, 30, 4.1f); mk(1, 104, 30, 4.3f); mk(2, 101, 180, 4.5f); qkN = 3; qkCheckAlerts(); check(said(n1, "Deprem uyarisi: M4.3 EVT104") == 1 && said(n1, "Deprem uyarisi") == 3, "two earthquakes in the same second: one alert, for the larger");
      qkCheckAlerts(); check(said(n1, "Deprem uyarisi") == 3 && qkSeenHas(103) && qkSeenHas(104), "and both count as seen");
      mk(0, 0, 20, 4.0f); qkN = 1; qkCheckAlerts(); qkCheckAlerts(); check(said(n1, "Deprem uyarisi") == 4, "an event without an id is told apart by time and size: alerted once");
      mk(0, 105, 4000, 5.0f); qkN = 1; qkCheckAlerts(); check(said(n1, "Deprem uyarisi") == 4, "an earthquake older than the alert window is not alerted");
      qkN = n0q; qkFetchedUnix = f0; qkLastAlertUnix = a0; qkAlertedUnix = au0; qkHttp = http0; qkLast = l0; qkAlerts = al0; sndVol = v0; qkSeenN = qkSeenAt = 0; setMode(MODE_HOME); run(300); }
    // air profile: layers that cannot be compared with each other give "not enough data", not "no duct"
    { if (stAir == nullptr) stAir = (StAir*)ps_malloc(sizeof(StAir)); memset(stAir, 0, sizeof(StAir));
      for (int k = 0; k < 12; k++) saAdd(100 + k * 200, 15.0f - k * 1.3f, 60.0f, NAN);      // every 200 m: no two layers within 150 m
      saAnalyse(); check(sdLayers >= 8 && sdState == SD_NONE, "twelve layers 200 m apart: nothing to compare, so no verdict (it said NO DUCT before)");
      memset(stAir, 0, sizeof(StAir)); for (int k = 0; k < 30; k++) saAdd(100 + k * 50, 15.0f - k * 0.325f, 60.0f, NAN);
      saAnalyse(); check(sdState == SD_NO_DUCT || sdState == SD_STRONG, "thirty layers 50 m apart in a standard atmosphere: a verdict is given"); memset(stAir, 0, sizeof(StAir)); sdState = SD_NONE; }
  }

  { // ---- v5.52: the large tables live in PSRAM (pointers allocated by memInit_*() at the start of setup)
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    check(memTabCount == 71 && memTabBytes > 30000 && said(0, "tablo PSRAM'de") == 1, "71 tables, more than 30 KB, were taken out of internal RAM at start"); printf("  tables in PSRAM: %d, %u bytes\n", memTabCount, (unsigned)memTabBytes);
    check(said(0, "Bellek[acilis]") == 1 && said(0, "Bellek[tablolar]") == 1 && said(0, "Bellek[setup bitti]") == 1 && said(0, "Bellek: yigin payi") == 1, "the start-up writes its memory stages and the stack margins to the serial port");
    { // 5.60.3: before the audio task exists the stack line said "ses 0 / 4096", which reads like an exhausted stack
      TaskHandle_t keep = audioTaskHandle; const size_t d0 = sim::serialLog.size();
      audioTaskHandle = nullptr; memStackLine();
      const bool none = said(d0, ", ses yok") == 1 && said(d0, "ses 0 /") == 0;
      audioTaskHandle = keep ? keep : (TaskHandle_t)&keep; const size_t d1 = sim::serialLog.size(); memStackLine();
      const bool some = said(d1, ", ses 3000 / 4096") == 1;
      audioTaskHandle = keep;
      check(none && some, "v5.60.3: the stack line says 'ses yok' while there is no audio task, and the margin once there is one"); }
    check(messages && dmrCalls && qsoFiltIdx && sstvItems && stnDist && scanSsid && dxcShown && wifiNets && rptUser && aprsLogin && staX && staY && losElev && losPendElev && watchHits && openSigs && meshSeenFrom && meshSeenId && tafRaw && tafPendRaw && dxnMask && dxnCanon && pxTr && vhfPkt && openPosTab && qrMod && qrFn && ognDdbPend && abTab && friends && stWe && stWn && stWc && ionoStn && ionoPendStn && rflOrder, "every moved table has its memory");
    check(sizeof(messages) == sizeof(void*) && sizeof(friends) == sizeof(void*), "(they are pointers now: sizeof gives the pointer, so sizes are written as sizeof(Type) * COUNT)");
    { char keep[420]; memcpy(keep, aprsLogin, 420); char big[600]; memset(big, 'A', 599); big[599] = 0; snprintf(aprsLogin, 420, "%s", big); check(strlen(aprsLogin) == 419, "a text table keeps its full length (420)"); memcpy(aprsLogin, keep, 420); }
    { snprintf(scanSsid[WL_MAX - 1], 33, "%s", "0123456789012345678901234567890123456789"); check(strlen(scanSsid[WL_MAX - 1]) == 32 && sizeof(scanSsid[0]) == 33, "a two-dimensional table keeps its row length"); scanSsid[WL_MAX - 1][0] = 0; }
    { qrMod[QR_SIZE - 1][QR_SIZE - 1] = 7; check(qrMod[QR_SIZE - 1][QR_SIZE - 1] == 7 && sizeof(qrMod[0]) == (size_t)QR_SIZE, "the QR matrix reaches its last cell"); qrMod[QR_SIZE - 1][QR_SIZE - 1] = 0; }
  }

  { // ---- v5.52.1: on the board a tap is handled after the loop took its clock value, so a stamp written by the tap is a few ms NEWER than "now" in the same turn
    const uint8_t vol0 = sndVol; sndVol = 3; setMode(MODE_HOME); run(300); showScreen(SCR_KEYER); kyView = 0; kyWpm = 20; kySetText(0, "PARIS PARIS"); drawKeyer();
    check(kyStartCw(0) && kyState == KY_CW, "(a sending has started)"); kyService(millis() - 7);
    check(kyState == KY_CW && strcmp(kyNote, "STOPPED: TIME LIMIT") != 0, "a service call whose clock is 7 ms older than the start does not end the sending (it said TIME LIMIT at once on the board)");
    kyStop("STOPPED"); kyView = 1; kyVoiceLen[1] = 100; kyDelAsk = 1; kyDelAskMs = millis(); kyService(millis() - 7); check(kyDelAsk == 1, "nor does it cancel the DEL question that was just asked"); kyDelAsk = -1; kyVoiceLen[1] = 0; kyView = 0; kySetText(0, ""); kyNote[0] = 0;
    { const bool b0 = spBusy; const bool j0 = sondePredJob; const uint32_t a0 = spAskMs; spBusy = true; spReady = false; spAskMs = millis(); spService(millis() - 7); check(spBusy, "nor drop a SondeHub prediction request in the turn it was asked"); spBusy = b0; sondePredJob = j0; spAskMs = a0; }
    sndVol = vol0; setMode(MODE_HOME); run(300);
  }

  { // ---- v5.53: helper board (ESP32-C6) link, stage 1: frame code, handshake, pulse. The fake C6 runs the real C6 logic (HamDeckC6/src/c6_core.h)
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    // frame code against the two worked examples of docs/BAGLANTI_PROTOKOLU.md
    { check(lk::crc16((const uint8_t*)"123456789", 9) == 0x29B1, "CRC16-CCITT of 123456789 is 0x29B1");
      uint8_t raw[32], out[32], pl[8]; lk::Writer w(pl, sizeof pl); w.u8(1, 1); size_t n = lk::frameBuild(1, 0, 1, 7, pl, w.len, raw, sizeof raw, out, sizeof out);
      const uint8_t e1[] = {0x02, 0x01, 0x08, 0x01, 0x07, 0x01, 0x01, 0x01, 0xF3, 0xA6, 0x00}; check(n == sizeof e1 && !memcmp(out, e1, n), "the handshake frame is byte for byte the one in the protocol document");
      lk::Writer w2(pl, sizeof pl); w2.u32(1, 439400000u); n = lk::frameBuild(1, 1, 0x10, 8, pl, w2.len, raw, sizeof raw, out, sizeof out);
      const uint8_t e2[] = {0x0D, 0x01, 0x01, 0x10, 0x08, 0x01, 0x04, 0x40, 0xB6, 0x30, 0x1A, 0xCD, 0x93, 0x00}; check(n == sizeof e2 && !memcmp(out, e2, n), "so is the 439.400 MHz frame");
      static uint8_t wb[lk::MAX_WIRE], rb[lk::MAX_RAW], big[1100], bw[1200], braw[1200]; lk::Deframer d; d.begin(wb, rb); bool all = true; uint32_t x = 12345;
      for (int t = 0; t < 400; t++) { const size_t len = (size_t)((x = x * 1664525u + 1013904223u) >> 8) % 1095; for (size_t i = 0; i < len; i++) { x = x * 1664525u + 1013904223u; big[i] = (x >> 28) == 0 ? 0 : (uint8_t)(x >> 16); }
        const size_t m = lk::frameBuild(3, 2, 5, (uint8_t)t, big, len, braw, sizeof braw, bw, sizeof bw); bool got = false; for (size_t i = 0; i < m; i++) { if (i + 1 < m && bw[i] == 0) all = false; got = d.feed(bw[i]); }
        if (!m || !got || d.frame.len != len || memcmp(d.frame.payload, big, len) || d.frame.seq != (uint8_t)t) all = false; }
      check(all && d.good == 400 && d.errors() == 0, "400 random frames up to the largest size go through COBS and back; no zero byte inside a frame");
      const size_t m = lk::frameBuild(1, 0, 2, 9, big, 50, braw, sizeof braw, bw, sizeof bw); bw[10] ^= 0x04; bool got = false; for (size_t i = 0; i < m; i++) if (d.feed(bw[i])) got = true; check(!got && d.badCrc + d.badCobs == 1, "a frame with one flipped bit is dropped and counted");
      { const uint8_t junk[] = {0x05, 0x11, 0x22, 0x00, 0x00, 0x00}; for (uint8_t b : junk) d.feed(b); for (size_t i = 0; i < sizeof e1; i++) got = d.feed(e1[i]); check(got && d.frame.msg == lk::SYS_HELLO, "after garbage the receiver is back in step at the next zero byte"); }
      { uint8_t tl[] = {9, 2, 0xAA, 0xBB, 1, 1, 7, 2, 3, 'a', 0x01, 'c'}; uint32_t v = 0; char sx[8]; check(lk::tlvU32(tl, sizeof tl, 1, &v) && v == 7 && lk::tlvStr(tl, sizeof tl, 2, sx, sizeof sx) && !strcmp(sx, "a?c") && !lk::tlvU32(tl, sizeof tl, 5, &v), "fields are found past an unknown tag; text from the other side is made printable"); }
    }
    // the link: off by default
    static C6Core c6; static std::string toS3, fromS3; static uint32_t c6Clock; Serial2.in = &toS3; Serial2.out = &fromS3; toS3.clear(); fromS3.clear();
    c6 = C6Core(); c6.fwVersion = "0.1.0"; c6.boardName = "ESP32-C6-DevKitC-1"; c6.write = [](const uint8_t* dta, size_t n, void*) { toS3.append((const char*)dta, n); }; c6.begin(millis());
    static bool c6Alive; c6Alive = true; const uint32_t fwSize553 = hkFwSize; hkFwSize = 0;   // (these checks are about the link itself: as if no C6 firmware were inside the build)
    auto pump = [&](int ms) { for (int t = 0; t < ms; t += 20) { run(20); if (c6Alive) { for (size_t i = 0; i < fromS3.size(); i++) c6.onByte((uint8_t)fromS3[i], millis()); c6.tick(millis()); } fromS3.clear(); if (!c6Alive) toS3.clear(); } };
    setMode(MODE_HOME); run(300); pump(3000);
    check(!hkOn && !Serial2.open && hkState == HK_OFF && hkTxFrames == 0 && sim::nvs.count("airradar/c6on") == 0, "the link is off by default: the serial port stays closed and nothing is sent");
    showScreen(SCR_COMMON); run(300); shot("270_settings_c6_tile"); tapTile(7, HAM_Y0); check(screen == SCR_HELPER, "SETTINGS: the eighth tile opens C6 BOARD"); shot("271_c6_off");
    // on: handshake
    size_t n0 = sim::serialLog.size(); tap(HKB_ONOFF_X + 60, MB_Y + 30);
    check(hkOn && Serial2.open && Serial2.baud == 921600 && Serial2.rxPin == 19 && Serial2.txPin == 20 && sim::nvs["airradar/c6on"] == "1" && hkState == HK_SEARCH, "LINK ON: 921600 baud on IO19 (RX) and IO20 (TX); searching"); shot("272_c6_searching");
    pump(1500); check(hkState == HK_ONLINE && !strcmp(hkFw, "0.1.0") && !strcmp(hkBoard, "ESP32-C6-DevKitC-1") && hkPeerProto == 1 && hkModules == 0 && c6.linked && said(n0, "Yardimci kart: bagli, ESP32-C6-DevKitC-1, yazilim 0.1.0, protokol 1") == 1, "handshake: the C6 answers with its board, firmware and protocol version");
    { const uint32_t p0 = hkPongs, e0 = hkEvents; pump(5000); check(hkPongs - p0 >= 4 && hkPongs - p0 <= 6 && hkEvents - e0 >= 4 && hkEvents - e0 <= 6 && hkState == HK_ONLINE && hkRx.errors() == 0 && c6.rx.errors() == 0, "pulse once a second in both directions, no bad frame"); check(hkUptimeS >= 5, "the C6's uptime arrives with its pulse"); }
    shot("273_c6_online"); { char h[40]; check(hkTileHint(h, sizeof h) && !strcmp(h, "online, fw 0.1.0"), "the SETTINGS tile shows the link and the firmware version"); }
    n0 = sim::serialLog.size(); c6.log("merhaba S3"); pump(200); check(said(n0, "C6: merhaba S3") == 1 && !strcmp(hkLog, "merhaba S3"), "a log line of the C6 comes out on the S3's serial port");
    // lost and found
    n0 = sim::serialLog.size(); c6Alive = false; pump(2000); check(hkState == HK_ONLINE, "(two seconds of silence: not yet lost)"); pump(2600); check(hkState == HK_SEARCH && hkLost == 1 && said(n0, "baglanti koptu") == 1, "no byte from the C6 for 3.5 s: the link counts as lost");
    { const uint32_t t0 = hkTxFrames; pump(6000); check(hkTxFrames - t0 >= 2 && hkTxFrames - t0 <= 4, "while searching the handshake is repeated every two seconds, no faster"); }
    c6Alive = true; fromS3.clear(); pump(2500); check(hkState == HK_ONLINE && said(n0, "Yardimci kart: bagli") == 1, "the C6 is back: found again by itself");
    // noise on the line
    { const uint32_t g0 = hkRx.good; toS3.append("\x07\x55\x00\xFF\xFF\x03", 6); pump(2500); check(hkState == HK_ONLINE && hkRx.errors() >= 1 && hkRx.good > g0, "garbage bytes are counted as bad frames; the link carries on"); }
    // the C6 restarts (its uptime goes back): the handshake is done again
    { n0 = sim::serialLog.size(); c6.begin(millis()); c6.fwVersion = "0.2.0"; pump(4000); check(hkState == HK_ONLINE && !strcmp(hkFw, "0.2.0") && said(n0, "C6 yeniden basladi") == 1, "a restarted C6 is recognised and asked again: the new firmware version shows"); c6.fwVersion = "0.1.0"; }
    // a repeated request is answered from the cache, not done twice
    { uint8_t raw[16], out[20], pl[4]; lk::Writer w(pl, sizeof pl); w.u8(1, 1); const size_t n = lk::frameBuild(lk::T_REQUEST, lk::M_SYSTEM, lk::SYS_HELLO, 200, pl, w.len, raw, sizeof raw, out, sizeof out); const uint32_t r0 = c6.repeats, q0 = c6.requests;
      for (int k = 0; k < 3; k++) for (size_t i = 0; i < n; i++) c6.onByte(out[i], millis()); check(c6.requests - q0 == 3 && c6.repeats - r0 == 2, "C6: the same sequence number three times is one piece of work and two repeated answers"); toS3.clear(); }
    // protocol mismatch
    { uint8_t raw[16], out[20], pl[4]; lk::Writer w(pl, sizeof pl); w.u8(1, 9); const size_t n = lk::frameBuild(lk::T_REQUEST, lk::M_SYSTEM, lk::SYS_HELLO, 201, pl, w.len, raw, sizeof raw, out, sizeof out); toS3.clear(); for (size_t i = 0; i < n; i++) c6.onByte(out[i], millis());
      static uint8_t wb[lk::MAX_WIRE], rb[lk::MAX_RAW]; lk::Deframer d; d.begin(wb, rb); bool got = false; for (char ch : toS3) if (d.feed((uint8_t)ch)) got = true; uint32_t why = 0, pv = 0;
      check(got && d.frame.type == lk::T_REJECT && lk::tlvU32(d.frame.payload, d.frame.len, lk::REJ_REASON, &why) && why == lk::R_VERSION && lk::tlvU32(d.frame.payload, d.frame.len, lk::REJ_PROTO, &pv) && pv == 1 && !c6.linked, "C6: a handshake with another protocol version is refused with its own version"); toS3.clear(); pump(2500); check(hkState == HK_ONLINE, "(the real S3 finds it again)"); }
    { uint8_t raw[16], out[20]; const size_t n = lk::frameBuild(lk::T_REQUEST, lk::M_RADIO, 0x10, 202, nullptr, 0, raw, sizeof raw, out, sizeof out); toS3.clear(); for (size_t i = 0; i < n; i++) c6.onByte(out[i], millis());
      static uint8_t wb[lk::MAX_WIRE], rb[lk::MAX_RAW]; lk::Deframer d; d.begin(wb, rb); bool got = false; for (char ch : toS3) if (d.feed((uint8_t)ch)) got = true; uint32_t why = 0; check(got && d.frame.type == lk::T_REJECT && lk::tlvU32(d.frame.payload, d.frame.len, lk::REJ_REASON, &why) && why == lk::R_NO_MODULE, "C6: a request for a module that is not fitted is refused (no module)"); toS3.clear(); }
    // GPS input and the link share IO19
    { const bool g0 = gpsOn; gpsOn = true; n0 = sim::serialLog.size(); gpsOpen(); check(!Serial1.open && !gpsStarted && said(n0, "IO19 yardimci kart baglantisinda") == 1, "with the link on the GPS input of the S3 does not open");
      showScreen(SCR_HELPER); tap(HKB_ONOFF_X + 60, MB_Y + 30); check(!hkOn && !Serial2.open && hkState == HK_OFF && sim::nvs["airradar/c6on"] == "0" && Serial1.open && Serial1.rxPin == 19, "LINK OFF: the port closes and the GPS receiver gets IO19 back");
      tap(HKB_ONOFF_X + 60, MB_Y + 30); check(hkOn && Serial2.open && !Serial1.open, "LINK ON again: the GPS input closes"); tap(HKB_ONOFF_X + 60, MB_Y + 30); gpsEnd(); gpsOn = g0; }
    { const uint32_t t0 = hkTxFrames; pump(3000); check(hkTxFrames == t0 && !Serial2.open, "off: nothing is sent"); }
    hkFwSize = fwSize553; tap(HKB_BACK_X + 60, MB_Y + 30); check(screen == SCR_COMMON, "BACK -> SETTINGS"); Serial2.in = nullptr; Serial2.out = nullptr; setMode(MODE_HOME); run(300);
  }

  { // ---- v5.54: the C6 is updated over the link (protocol section 8.1). The fake C6 is the real C6 logic with a fake flash behind its update hooks
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    { const char* t = "abc"; lk::Sha256 h; h.begin(); h.update((const uint8_t*)t, 3); uint8_t o[32]; h.finish(o); const uint8_t e[4] = {0xba, 0x78, 0x16, 0xbf}; check(!memcmp(o, e, 4) && o[31] == 0xad, "SHA-256 of abc starts ba7816bf and ends ad"); }
    if (C6FW_SIZE > 0) { lk::Sha256 h; h.begin(); h.update(C6FW_DATA, C6FW_SIZE); uint8_t o[32]; h.finish(o); check(!memcmp(o, C6FW_SHA256, 32) && C6FW_DATA[0] == 0xE9 && C6FW_VERSION[0] != 0 && sizeof(C6FW_DATA) == C6FW_SIZE, "the C6 firmware inside this build matches its own checksum, size and image header"); printf("  embedded C6 firmware: %s, %u bytes\n", C6FW_VERSION, (unsigned)C6FW_SIZE); }
    else { check(C6FW_VERSION[0] == 0, "this build carries no C6 firmware (placeholder header)"); }
    static C6Core c6; static std::string toS3, fromS3, flash, bootVer, nextVer; static bool staged, c6Alive, failWrite, dieOnRestart, dropEndResp, dying; static uint32_t err0; static int aborts, begins, dropResp, dropReq, flipReq; static uint32_t bootCount, lastRepeats;
    Serial2.in = &toS3; Serial2.out = &fromS3; toS3.clear(); fromS3.clear(); staged = failWrite = dieOnRestart = dropEndResp = dying = false; err0 = hkRx.errors(); c6Alive = true; aborts = begins = dropResp = dropReq = flipReq = 0; bootCount = 0; nextVer = "0.9.0";
    auto c6Boot = [&](const char* ver, bool canUpdate) { static std::string keep; keep = ver; bootVer = keep; c6 = C6Core(); c6.fwVersion = bootVer.c_str(); c6.boardName = "ESP32-C6-DevKitC-1"; c6.write = [](const uint8_t* dta, size_t n, void*) { toS3.append((const char*)dta, n); };
      if (canUpdate) { c6.updBegin = [](uint32_t size, void*) { flash.clear(); begins++; return size <= 2000000u; }; c6.updWrite = [](const uint8_t* dta, size_t n, void*) { if (failWrite) return false; flash.append((const char*)dta, n); return true; }; c6.updEnd = [](void*) { staged = true; return true; }; c6.updAbort = [](void*) { aborts++; }; }
      c6.begin(millis()); bootCount++; };
    auto pump = [&](int ms) { for (int t = 0; t < ms; t += 20) { run(20); if (dying) { dying = false; c6Alive = false; }
        if (c6Alive) { const bool big = fromS3.size() > 500; bool hurt = false; static int bigN; if (big) bigN++;   // (one disturbance per four data requests: seven in a row would rightly end the update)
          if (big && bigN % 4 == 1 && dropReq > 0) { dropReq--; fromS3.clear(); hurt = true; }                                   // a data request lost on the way
          else if (big && bigN % 4 == 2 && flipReq > 0) { flipReq--; hurt = true; fromS3[200] = (char)(fromS3[200] ^ 0x10); if (fromS3[200] == 0) fromS3[200] = 1; }      // a data request damaged on the way
          const bool fed = big && !hurt; for (size_t i = 0; i < fromS3.size(); i++) c6.onByte((uint8_t)fromS3[i], millis()); c6.tick(millis());
          if (fed && bigN % 4 == 3 && dropResp > 0) { dropResp--; toS3.clear(); }                                    // the answer lost on the way back
          if (c6.restartAsked) { lastRepeats = c6.repeats; if (dropEndResp) { dropEndResp = false; toS3.clear(); } const bool ok = staged; staged = false; const std::string v = ok ? nextVer : bootVer; if (dieOnRestart) { dying = true; c6.restartAsked = false; } else c6Boot(v.c_str(), true); } }
        fromS3.clear(); if (!c6Alive) toS3.clear(); } };
    auto label = [&]() { bool hot = false; std::string t = hkUpdLabel(&hot); if (hot) t += "*"; return t; };
    auto tapUpd = [&]() { tap(HKB_UPD_X + 60, MB_Y + 30); };
    auto startUpd = [&]() { showScreen(SCR_HELPER); run(100); hkUpdAskMs = 0; tapUpd(); tapUpd(); };
    const uint8_t* fw0 = hkFwData; const uint32_t size0 = hkFwSize; const char* ver0 = hkFwVer; const uint8_t* sha0 = hkFwSha;

    // no firmware inside the build: nothing to send
    hkFwSize = 0; hkFwVer = ""; c6Boot("0.1.0", false); setMode(MODE_HOME); run(300); showScreen(SCR_HELPER); tap(HKB_ONOFF_X + 60, MB_Y + 30); pump(6000);
    check(hkState == HK_ONLINE && !hkFwPresent() && label() == "NO C6 FW", "no C6 firmware inside the build: the button says so");
    { const uint32_t r0 = c6.requests; tapUpd(); tapUpd(); pump(1500); check(hkUpd == HU_IDLE && hkUpdAskMs == 0 && c6.requests - r0 <= 2, "and tapping it sends nothing"); }
    shot("280_c6_no_firmware");

    // a firmware inside the build; the C6 runs the old 0.1.0 that cannot be updated over the link
    static std::string img; img.assign(20000, 0); { uint32_t x = 777; for (auto& ch : img) { x = x * 1664525u + 1013904223u; ch = (char)(x >> 17); } img[0] = (char)0xE9; }
    static uint8_t sha[32], badSha[32]; { lk::Sha256 h; h.begin(); h.update((const uint8_t*)img.data(), img.size()); h.finish(sha); memcpy(badSha, sha, 32); badSha[5] ^= 1; }
    hkFwData = (const uint8_t*)img.data(); hkFwSize = (uint32_t)img.size(); hkFwVer = "0.9.0"; hkFwSha = sha; drawHelper(); pump(1200);
    check(label() == "NEEDS USB" && !(hkFeatures & lk::FEAT_UPDATE), "a C6 with the first firmware (0.1.0) cannot be updated over the link: NEEDS USB");
    { tapUpd(); tapUpd(); pump(1000); check(hkUpd == HU_IDLE && begins == 0, "tapping does not start anything"); shot("281_c6_needs_usb"); }
    { size_t n0 = sim::serialLog.size(); hkFeatures |= lk::FEAT_UPDATE; hkUpdStart(millis()); pump(1500); check(hkUpd == HU_FAIL && strstr(hkUpdMsg, "cannot update over the link") && said(n0, "BASARISIZ") == 1, "even if asked, the old C6 refuses the unknown message and the S3 gives up cleanly"); hkUpd = HU_IDLE; }

    // the C6 gets 0.2.0 (over USB): now it can
    size_t n0 = sim::serialLog.size(); c6Boot("0.2.0", true); pump(5000);
    { char hint[40]; hkTileHint(hint, sizeof hint); check(hkState == HK_ONLINE && !strcmp(hkFw, "0.2.0") && (hkFeatures & lk::FEAT_UPDATE) && said(n0, "C6'da 0.2.0 var, bu yazilimin icinde 0.9.0") == 1 && !strcmp(hint, "fw 0.2.0, update ready") && label() == "UPDATE C6*", "C6 0.2.0 against 0.9.0 inside the build: UPDATE C6 lights up, the SETTINGS tile and the serial log say so"); }
    showScreen(SCR_HELPER); run(1200); shot("282_c6_update_ready");
    tapUpd(); check(label() == "CONFIRM?*" && hkUpd == HU_IDLE && begins == 0, "first tap only asks: CONFIRM?"); shot("283_c6_confirm");
    hkService(millis() - 7); check(hkUpdAskMs != 0, "(the question survives a loop time that is a few ms older than the tap)");
    pump(7000); check(hkUpdAskMs == 0 && hkUpd == HU_IDLE && begins == 0 && label() == "UPDATE C6*", "an unanswered question lapses after six seconds; nothing was sent");
    n0 = sim::serialLog.size(); tapUpd(); tapUpd(); check(hkUpdBusy() && label() == "CANCEL", "second tap starts the update"); pump(220); check(hkUpd == HU_DATA && hkUpdOff > 0 && hkUpdOff < hkFwSize && c6.updating, "(parts are going)"); shot("284_c6_updating");
    pump(8000); check(hkUpd == HU_DONE && flash == img && !strcmp(hkFw, "0.9.0") && begins == 1 && aborts == 0 && bootCount == 3 && c6.linked && said(n0, "C6 guncellendi, yeni yazilim 0.9.0") == 1 && said(n0, "guncellemesi basladi: 0.2.0 -> 0.9.0, 20000 bayt") == 1, "the update goes through: the C6's flash holds the file byte for byte, it restarts and answers with the new version");
    check(hkRx.errors() == err0 && hkState == HK_ONLINE && label() == "REINSTALL", "no bad frame; afterwards the button offers only REINSTALL"); shot("285_c6_update_done");

    // disturbances on the wire: lost requests, damaged requests, lost answers
    { const int b0 = begins; dropReq = 2; flipReq = 2; dropResp = 3; lastRepeats = 0; flash.clear(); startUpd(); pump(12000);
      check(hkUpd == HU_DONE && flash == img && begins == b0 + 1 && dropReq == 0 && flipReq == 0 && dropResp == 0 && hkUpdRepeats == 7, "two lost requests, two damaged ones and three lost answers: each is repeated and the file still arrives whole");
      check(lastRepeats == 3 && flash.size() == img.size(), "a repeated request whose answer was lost is answered from memory: no part is written twice"); printf("  update with 7 disturbances: %u repeats, C6 answered %u from memory\n", (unsigned)hkUpdRepeats, (unsigned)lastRepeats); }

    // wrong checksum: the C6 refuses to switch
    { const uint32_t bc = bootCount; const int a0 = aborts; n0 = sim::serialLog.size(); hkFwSha = badSha; startUpd(); pump(6000);
      check(hkUpd == HU_FAIL && strstr(hkUpdMsg, "checksum wrong") && bootCount == bc && aborts == a0 + 1 && !staged && !c6.updating && !strcmp(hkFw, "0.9.0") && hkState == HK_ONLINE && said(n0, "BASARISIZ (checksum wrong at the C6)") == 1, "a file whose checksum does not match is thrown away by the C6: no restart, old firmware stays"); shot("286_c6_update_failed"); hkFwSha = sha; }
    // the C6 cannot write to its flash
    { const int a0 = aborts; failWrite = true; startUpd(); pump(3000); check(hkUpd == HU_FAIL && strstr(hkUpdMsg, "could not write") && aborts == a0 + 1 && !c6.updating, "a flash write error at the C6 ends the update with its reason"); failWrite = false; }
    // the C6 goes silent half way
    { const int a0 = aborts; startUpd(); pump(200); check(hkUpd == HU_DATA, "(half way)"); c6Alive = false; pump(6000); check(hkUpd == HU_FAIL && (strstr(hkUpdMsg, "no answer") || strstr(hkUpdMsg, "link lost")), "the C6 falls silent half way: the S3 gives up after its retries");
      c6Alive = true; fromS3.clear(); n0 = sim::serialLog.size(); pump(3000); check(hkState == HK_ONLINE && c6.updating, "(the C6 is back and still holds the half file)"); pump(16000); check(!c6.updating && aborts == a0 + 1 && said(n0, "C6: guncelleme yarida kaldi") == 1 && c6.updError == lk::U_TIMEOUT, "15 s without data: the C6 drops the half file by itself and says so");
      startUpd(); pump(8000); check(hkUpd == HU_DONE && flash == img, "and a new attempt goes through"); }
    // CANCEL, then straight away again
    { const int a0 = aborts; startUpd(); pump(200); tapUpd(); check(hkUpd == HU_FAIL && !strcmp(hkUpdMsg, "cancelled"), "CANCEL stops sending"); startUpd(); pump(8000); check(hkUpd == HU_DONE && flash == img && aborts == a0 + 1, "starting again at once: the C6 throws the half file away and takes the new one"); }
    // the answer to the last request is lost and the C6 has already restarted
    { dropEndResp = true; startUpd(); pump(20000); check(hkUpd == HU_DONE && flash == img && !dropEndResp, "the answer to FINISH is lost: the S3 asks again, finds a restarted C6 and reads the result from its version"); }
    // the C6 comes back with the old firmware (its own fallback)
    { n0 = sim::serialLog.size(); hkFwVer = "1.0.0"; nextVer = "0.9.0"; startUpd(); pump(9000); check(hkUpd == HU_FAIL && strstr(hkUpdMsg, "came back with 0.9.0") && hkState == HK_ONLINE, "the C6 returns with the old version (it fell back): shown as failed, not as done"); label(); check(label() == "UPDATE C6*", "and the update is offered again"); hkFwVer = "0.9.0"; }
    // the C6 never comes back
    { dieOnRestart = true; hkFwVer = "1.0.0"; nextVer = "1.0.0"; startUpd(); pump(3000); check(hkUpd == HU_REBOOT, "(waiting for the restart)"); pump(31000); check(hkUpd == HU_FAIL && strstr(hkUpdMsg, "did not come back"), "the C6 does not come back within 30 s: failed"); dieOnRestart = false; c6Alive = true; c6Boot("0.9.0", true); fromS3.clear(); pump(4000); check(hkState == HK_ONLINE, "(found again)"); hkFwVer = "0.9.0"; nextVer = "0.9.0"; }
    // timers written at "now" survive an older loop time
    { startUpd(); const uint32_t r0 = hkUpdRepeats; hkService(millis() - 7); check(hkUpdBusy() && hkUpdRepeats == r0, "an update request is not repeated because the loop time is a few ms older than the send time"); pump(8000); check(hkUpd == HU_DONE, "(done)"); }

    // the C6 logic by itself
    { static uint8_t wb[lk::MAX_WIRE], rb[lk::MAX_RAW], raw[1200], out[1300], pl[1100]; static uint8_t sq; sq = 50;
      auto ask = [&](uint8_t msg, const uint8_t* p, size_t n, uint32_t* st, uint32_t* next) { const size_t m = lk::frameBuild(lk::T_REQUEST, lk::M_SYSTEM, msg, ++sq, p, n, raw, sizeof raw, out, sizeof out); toS3.clear(); for (size_t i = 0; i < m; i++) c6.onByte(out[i], millis());
        lk::Deframer d; d.begin(wb, rb); bool got = false; for (char ch : toS3) if (d.feed((uint8_t)ch)) { got = true; break; } toS3.clear(); *st = 99; *next = 0; if (!got || d.frame.type != lk::T_RESPONSE) return false; lk::tlvU32(d.frame.payload, d.frame.len, lk::UPD_STATUS, st); lk::tlvU32(d.frame.payload, d.frame.len, lk::UPD_NEXT, next); return true; };
      uint32_t st, nx; c6Boot("0.9.0", true); flash.clear();
      pl[0] = pl[1] = pl[2] = pl[3] = 0; memset(pl + 4, 0x55, 100); check(ask(lk::SYS_UPDATE_DATA, pl, 104, &st, &nx) && st == lk::U_STATE && flash.empty(), "C6: data without a start is refused, nothing is written");
      check(ask(lk::SYS_UPDATE_END, nullptr, 0, &st, &nx) && st == lk::U_STATE && !c6.restartAsked, "C6: FINISH without a start is refused, no restart");
      { lk::Writer w(pl, 100); w.u32(lk::UPD_SIZE, 100); w.put(lk::UPD_SHA, sha, 32); check(ask(lk::SYS_UPDATE_BEGIN, pl, w.len, &st, &nx) && st == lk::U_BAD_SIZE && !c6.updating, "C6: a start with an impossible size is refused"); }
      { lk::Writer w(pl, 100); w.u32(lk::UPD_SIZE, 3000000u); w.put(lk::UPD_SHA, sha, 32); check(ask(lk::SYS_UPDATE_BEGIN, pl, w.len, &st, &nx) && st == lk::U_NO_SPACE && !c6.updating, "C6: a file that does not fit its spare partition is refused"); }
      { lk::Writer w(pl, 100); w.u32(lk::UPD_SIZE, 5000); w.put(lk::UPD_SHA, sha, 31); check(ask(lk::SYS_UPDATE_BEGIN, pl, w.len, &st, &nx) && st == lk::U_BAD_SIZE, "C6: a start without a full checksum is refused"); }
      { lk::Writer w(pl, 100); w.u32(lk::UPD_SIZE, 5000); w.put(lk::UPD_SHA, sha, 32); w.str(lk::UPD_VERSION, "9.9.9"); check(ask(lk::SYS_UPDATE_BEGIN, pl, w.len, &st, &nx) && st == lk::U_OK && c6.updating && !strcmp(c6.updVersion, "9.9.9"), "C6: a proper start is accepted"); }
      pl[0] = 0x00; pl[1] = 0x08; pl[2] = pl[3] = 0; memset(pl + 4, 0x55, 1000); check(ask(lk::SYS_UPDATE_DATA, pl, 1004, &st, &nx) && st == lk::U_OK && nx == 0 && flash.empty(), "C6: a part for another position is not written; the answer names the position it expects");
      pl[1] = 0; check(ask(lk::SYS_UPDATE_DATA, pl, 1004, &st, &nx) && st == lk::U_OK && nx == 1000 && flash.size() == 1000, "C6: the expected part is written");
      check(ask(lk::SYS_UPDATE_DATA, pl, 1004, &st, &nx) && st == lk::U_OK && nx == 1000 && flash.size() == 1000, "C6: the same part sent again as a new request is not written twice");
      { const int a0 = aborts; check(ask(lk::SYS_UPDATE_END, nullptr, 0, &st, &nx) && st == lk::U_INCOMPLETE && !c6.updating && !c6.restartAsked && aborts == a0 + 1 && !staged, "C6: FINISH before the whole file arrived is refused and the half file dropped"); }
      { lk::Writer w(pl, 100); w.u32(lk::UPD_SIZE, 1500); w.put(lk::UPD_SHA, sha, 32); ask(lk::SYS_UPDATE_BEGIN, pl, w.len, &st, &nx); pl[0] = pl[1] = pl[2] = pl[3] = 0; memset(pl + 4, 0x55, 1024); ask(lk::SYS_UPDATE_DATA, pl, 1028, &st, &nx); pl[1] = 0x04; check(ask(lk::SYS_UPDATE_DATA, pl, 4 + 600, &st, &nx) && st == lk::U_BAD_SIZE && !c6.updating, "C6: more data than announced is refused"); }
      c6Boot("0.9.0", true); fromS3.clear(); toS3.clear(); pump(4000); check(hkState == HK_ONLINE, "(S3 and C6 in step again)"); }

    // turning the link off in the middle
    { startUpd(); pump(200); tap(HKB_ONOFF_X + 60, MB_Y + 30); check(!hkOn && hkUpd == HU_FAIL && !strcmp(hkUpdMsg, "link turned off") && !Serial2.open, "LINK OFF during an update stops it"); }
    hkUpd = HU_IDLE; hkUpdMsg[0] = 0; hkFwData = fw0; hkFwSize = size0; hkFwVer = ver0; hkFwSha = sha0;
    tap(HKB_BACK_X + 60, MB_Y + 30); check(screen == SCR_COMMON && !hkOn, "BACK -> SETTINGS, link off again"); Serial2.in = nullptr; Serial2.out = nullptr; setMode(MODE_HOME); run(300);
  }

  { // ---- v5.55: the GPS receiver is on the C6 (IO10); its sentences come over the link and the S3's own parser reads them
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    static C6Core c6; static std::string toS3, fromS3; static uint32_t portBaud; static int portOpens; static bool c6Alive; c6Alive = true; portBaud = 0; portOpens = 0;
    Serial2.in = &toS3; Serial2.out = &fromS3; toS3.clear(); fromS3.clear(); const uint32_t fwSize0 = hkFwSize; hkFwSize = 0;
    c6 = C6Core(); c6.fwVersion = "0.3.0"; c6.boardName = "ESP32-C6-DevKitC-1"; c6.modules = 1u << lk::M_GPS; c6.write = [](const uint8_t* dta, size_t n, void*) { toS3.append((const char*)dta, n); };
    c6.gpsSetBaud = [](uint32_t b, void*) { portBaud = b; portOpens++; }; c6.begin(millis()); c6.gpsOpen(millis());
    auto pump = [&](int ms) { for (int t = 0; t < ms; t += 20) { run(20); if (c6Alive) { for (size_t i = 0; i < fromS3.size(); i++) c6.onByte((uint8_t)fromS3[i], millis()); c6.tick(millis()); } fromS3.clear(); if (!c6Alive) toS3.clear(); } };
    auto nmea = [&](const char* body, uint32_t wireBaud) { uint8_t x = 0; for (const char* c = body; *c; c++) x ^= (uint8_t)*c; char ln[120]; snprintf(ln, sizeof ln, "$%s*%02X\r\n", body, x); for (const char* c = ln; *c; c++) c6.gpsByte(wireBaud == portBaud ? (uint8_t)*c : (uint8_t)((*c ^ 0x5A) | 0x80), millis()); };
    check(C6Core::nmeaOk("$GPGLL,4916.45,N,12311.12,W,225444,A*31") && !C6Core::nmeaOk("$GPGLL,4916.45,N,12311.12,W,225444,A*32") && !C6Core::nmeaOk("GPGLL*00") && !C6Core::nmeaOk("$GPGLL,1") && !C6Core::nmeaOk("$GPGLL*3"), "C6: NMEA checksum: a known sentence passes, a wrong sum, a missing $ and a cut sentence do not");
    check(portBaud == 9600 && portOpens == 1 && !c6.gpsLocked, "C6: the GPS port opens at 9600 first");
    const bool gOn0 = gpsOn, gAuto0 = gpsAuto; gpsAuto = false; gpsOn = false; gpsEnd(); gpsValid = false; gpsLocked = false; setMode(MODE_HOME); run(300); showScreen(SCR_HELPER); tap(HKB_ONOFF_X + 60, MB_Y + 30); pump(3000);
    check(hkState == HK_ONLINE && (hkModules & (1 << lk::M_GPS)) && !strcmp(hkFw, "0.3.0"), "the C6 announces its GPS input in the handshake");
    // receiver talks at 38400: the C6 finds the speed by itself
    { size_t n0 = sim::serialLog.size(); for (int k = 0; k < 8 && !c6.gpsLocked; k++) { for (int j = 0; j < 3; j++) nmea("GNRMC,101500.00,A,4039.0000,N,03551.0000,E,0.0,,181226,,,A", 38400); pump(1500); }
      check(c6.gpsLocked && portBaud == 38400 && c6.gpsBaud() == 38400 && said(n0, "C6: GPS: 38400 baud ile okunuyor") == 1, "C6: unreadable bytes at 9600, so the next speed is tried: locked at 38400 and said so in the log"); pump(2500);
      check(hkGpsBaudNow() == 38400 && hkGpsLockedNow() && hkGpsGood >= 1, "the S3 learns speed and state from the C6's GPS status event"); }
    // GPS switched off on the S3: sentences are ignored
    { const uint32_t s0 = gpsSentences; nmea("GNRMC,101510.00,A,4039.0000,N,03551.0000,E,0.0,,181226,,,A", 38400); pump(300); check(gpsSentences == s0 && !gpsHasFix() && hkGpsLines >= 1, "with GPS off in the S3's settings the sentences arrive but are ignored"); }
    // GPS on: position, satellites and clock come through the C6
    { size_t n0 = sim::serialLog.size(); gpsOn = true; gpsBegin(); check(!Serial1.open && !gpsStarted, "(GPS on with the link: the S3's own input stays closed)");
      nmea("GNRMC,101520.00,A,4039.0000,N,03551.0000,E,12.0,90.0,181226,,,A", 38400); nmea("GNGGA,101520.00,4039.0000,N,03551.0000,E,1,09,0.9,812.0,M,36.0,M,,", 38400); pump(300);
      check(gpsHasFix() && fabs(gpsLat - 40.65) < 1e-4 && fabs(gpsLon - 35.85) < 1e-4 && gpsSats == 9 && fabs(gpsAltM - 812.0f) < 0.5f && gpsLocked && said(n0, "GPS: cumleler C6 uzerinden geliyor") == 1, "a position sentence fed to the C6 becomes the S3's position: 40.65 N 35.85 E, 9 satellites, 812 m");
      double la, lo; uint8_t src; gpsMyPos(la, lo, src); check(fabs(la - 40.65) < 1e-4 && fabs(lo - 35.85) < 1e-4, "and it is the position the rest of the device uses");
      showScreen(SCR_GPS); run(1200); shot("290_gps_via_c6"); showScreen(SCR_HELPER); run(1200); shot("291_c6_board_gps"); }
    // a damaged sentence never reaches the S3
    { const uint32_t s0 = gpsSentences, b0 = c6.gpsBad, l0 = hkGpsLines; for (const char* c = "$GNRMC,101530.00,A,4139.0000,N,03551.0000,E,0.0,,181226,,,A*00\r\n"; *c; c++) c6.gpsByte((uint8_t)*c, millis()); pump(300); check(c6.gpsBad == b0 + 1 && hkGpsLines == l0 && gpsSentences == s0 && fabs(gpsLat - 40.65) < 1e-4, "a sentence with a wrong checksum is dropped at the C6: not sent, position unchanged"); }
    // no sentences for a while: the fix expires as before
    { pump(6000); check(!gpsHasFix(), "five seconds without a position sentence: no fix any more"); nmea("GNRMC,101540.00,A,4039.6000,N,03551.0000,E,0.0,,181226,,,A", 38400); pump(300); check(gpsHasFix() && fabs(gpsLat - 40.66) < 1e-4, "the next sentence brings it back"); }
    // the link drops: no stale position
    { c6Alive = false; pump(6000); check(hkState != HK_ONLINE && !gpsHasFix() && hkGpsBaudNow() == 0 && !hkGpsLockedNow(), "link lost: the fix runs out and the receiver row stops showing a speed"); c6Alive = true; fromS3.clear(); pump(3000); nmea("GNRMC,101550.00,A,4039.0000,N,03551.0000,E,0.0,,181226,,,A", 38400); pump(2500); check(hkState == HK_ONLINE && gpsHasFix() && hkGpsLockedNow(), "link back: position again"); }
    // not linked: the C6 keeps listening but sends nothing
    { c6.linked = false; const uint32_t s0 = c6.gpsSent, g0 = c6.gpsGood; nmea("GNRMC,101600.00,A,4039.0000,N,03551.0000,E,0.0,,181226,,,A", 38400); check(c6.gpsGood == g0 + 1 && c6.gpsSent == s0, "C6: without a link the sentences are counted but not sent"); pump(2500); }
    // LINK OFF: the S3's own GPS input comes back
    showScreen(SCR_HELPER); tap(HKB_ONOFF_X + 60, MB_Y + 30); check(!hkOn && Serial1.open && Serial1.rxPin == 19 && gpsStarted, "LINK OFF with GPS on: the S3 listens on IO19 again");
    gpsEnd(); gpsOn = gOn0; gpsAuto = gAuto0; gpsValid = false; hkFwSize = fwSize0; tap(HKB_BACK_X + 60, MB_Y + 30); Serial2.in = nullptr; Serial2.out = nullptr; setMode(MODE_HOME); run(300);
  }

  { // ---- v5.56: SETTINGS > ACCOUNTS: every place that needs a login on one page, each row opens its own page and BACK returns here
    char sv_call[12], sv_mu[32], sv_mp[40], sv_dp[33]; const uint32_t sv_id = dmrUserId; snprintf(sv_call, sizeof sv_call, "%s", cfgCall); snprintf(sv_mu, sizeof sv_mu, "%s", meshUser); snprintf(sv_mp, sizeof sv_mp, "%s", meshPass); snprintf(sv_dp, sizeof sv_dp, "%s", dmrPassword);
    auto rowTap = [&](int r) { tap(SET_X + 40, SET_Y0 + r * SET_DY + 20); };
    auto back = [&]() { tap(SET_BACK_X + 40, SET_BACK_Y + 20); };
    char h[40], v[40];
    // as after a reset: nothing set
    cfgCall[0] = 0; meshUser[0] = 0; meshPass[0] = 0; dmrPassword[0] = 0; dmrUserId = 0; setMode(MODE_HOME); run(300);
    check(accMissing() >= 3 && !accTileHint(h, sizeof h) && strstr(h, "callsign") && strstr(h, "not set"), "after a reset the SETTINGS tile says the callsign and others are not set");
    showScreen(SCR_COMMON); run(300); shot("300_settings_accounts_tile"); tapCommon(CSET_CALLSIGN); check(screen == SCR_ACCOUNTS, "SETTINGS > ACCOUNTS opens the page"); run(300); shot("301_accounts_empty");
    check(accRowState(ACR_CALL, v, sizeof v) == 0 && accRowState(ACR_DMR, v, sizeof v) == 0 && !strcmp(v, "not set >") && accRowState(ACR_MESH, v, sizeof v) == 0 && accRowState(ACR_DXC, v, sizeof v) >= 1, "rows: callsign, DMR and MESH not set; DX CLUSTER has its default server");
    // callsign
    rowTap(ACR_CALL); check(screen == SCR_KEYBOARD && kbPurpose == KB_CALLSIGN, "CALLSIGN row -> keyboard"); tapKeyCode(KEY_CANCEL); check(screen == SCR_ACCOUNTS, "cancel -> back on ACCOUNTS");
    rowTap(ACR_CALL); typeText("ta6sst"); tapKeyCode(KEY_OK); check(screen == SCR_ACCOUNTS && !strcmp(cfgCall, "TA6SST") && accRowState(ACR_CALL, v, sizeof v) >= 1 && strstr(v, "TA6SST"), "callsign entered -> stored, row shows it");
    // DMR
    rowTap(ACR_DMR); check(screen == SCR_DMR_ACCOUNT, "DMR row -> DMR ACCOUNT page"); dmrUserId = 2860001; check(accRowState(ACR_DMR, v, sizeof v) == 0 && !strcmp(v, "password missing >"), "(ID without a password: says which part is missing)"); snprintf(dmrPassword, sizeof dmrPassword, "x"); back(); check(screen == SCR_ACCOUNTS && accRowState(ACR_DMR, v, sizeof v) == 1 && strstr(v, "2860001"), "its BACK returns to ACCOUNTS; the row now shows the ID, never the password");
    { showScreen(SCR_DMR_ACCOUNT); back(); check(screen == SCR_SETTINGS, "opened from the DMR settings as before, the same BACK still goes to DMR settings"); setMode(MODE_HOME); run(200); showScreen(SCR_ACCOUNTS); }
    // MESH
    rowTap(ACR_MESH); check(screen == SCR_SETTINGS && appMode == MODE_MESH, "MESH row -> the MESH settings page"); snprintf(meshUser, sizeof meshUser, "meshdev"); check(accRowState(ACR_MESH, v, sizeof v) == 0 && !strcmp(v, "password missing >"), "(user without a password)"); snprintf(meshPass, sizeof meshPass, "y"); back(); check(screen == SCR_ACCOUNTS && appMode == MODE_HOME && accRowState(ACR_MESH, v, sizeof v) >= 1, "its BACK returns to ACCOUNTS and leaves the MESH mode");
    // DX CLUSTER
    rowTap(ACR_DXC); check(screen == SCR_DXC, "DX CLUSTER row -> the cluster page (HOST button is there)"); tap(SET_BACK_X + 40, SATB_Y + 20); check(screen == SCR_ACCOUNTS, "its BACK returns to ACCOUNTS"); showScreen(SCR_DXC); tap(SET_BACK_X + 40, SATB_Y + 20); check(screen == SCR_DX_MENU, "opened from DX & LOG as before, BACK still goes to DX & LOG"); showScreen(SCR_ACCOUNTS);
    // WIFI
    rowTap(ACR_WIFI); check(screen == SCR_WIFI || screen == SCR_WIFI_LIST, "WIFI row -> the Wi-Fi pages"); leaveWifiSetup(); check(screen == SCR_ACCOUNTS, "leaving Wi-Fi setup returns to ACCOUNTS");
    { showScreen(SCR_COMMON); tapCommon(CSET_WIFI); leaveWifiSetup(); check(screen == SCR_COMMON, "Wi-Fi opened from its own tile still returns to SETTINGS"); }
    // all set
    check(accMissing() == 0 && accTileHint(h, sizeof h) && !strcmp(h, "TA6SST"), "everything set: the tile shows just the callsign");
    { meshState = MESH_ONLINE; check(accRowState(ACR_MESH, v, sizeof v) == 2 && strstr(v, "connected"), "a connected account says so"); meshState = MESH_OFF; }
    showScreen(SCR_ACCOUNTS); run(2300); shot("302_accounts_set"); back(); check(screen == SCR_COMMON, "ACCOUNTS BACK -> SETTINGS"); run(300); shot("303_settings_accounts_ok");
    snprintf(cfgCall, sizeof cfgCall, "%s", sv_call); snprintf(meshUser, sizeof meshUser, "%s", sv_mu); snprintf(meshPass, sizeof meshPass, "%s", sv_mp); snprintf(dmrPassword, sizeof dmrPassword, "%s", sv_dp); dmrUserId = sv_id; setMode(MODE_HOME); run(300);
  }

  { // ---- v5.57: audio over the link (protocol 5.1): test tone C6 > S3 and S3 > C6, measured with the same code on both sides
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    { lk::ToneGen g; g.begin(1000, 6000); lk::AudioMeter m; m.reset(); uint8_t pcm[160]; uint32_t t = 1000; for (int i = 0; i < 400; i++) { const uint32_t c = g.counter; g.frame(pcm); m.onFrame(c, pcm, 160, t); t += 5; }
      check(m.frames == 400 && m.lost == 0 && m.under == 0 && m.gapMaxMs == 5 && m.freq() >= 999 && m.freq() <= 1001 && m.peak >= 5990 && m.peak <= 6000, "tone generator + meter: 400 parts of 1000 Hz in step: nothing lost, no dropout, 1000 Hz, peak 6000");
      const uint32_t c1 = g.counter; g.frame(pcm); g.frame(pcm); const uint32_t c3 = g.counter; g.frame(pcm); m.onFrame(c3, pcm, 160, t); check(m.lost == 2 && c3 == c1 + 160, "meter: a jump in the sample counter counts the missing parts");
      t += 400; const uint32_t c4 = g.counter; g.frame(pcm); m.onFrame(c4, pcm, 160, t); check(m.under == 1 && m.gapMaxMs == 400, "meter: a 400 ms hole empties a 60 ms buffer: one dropout"); }
    static C6Core c6; static std::string toS3, fromS3, held; static bool c6Alive; static int dropToS3, dropToC6, holdMs; c6Alive = true; dropToS3 = dropToC6 = holdMs = 0; held.clear();
    Serial2.in = &toS3; Serial2.out = &fromS3; toS3.clear(); fromS3.clear(); const uint32_t fwSize0 = hkFwSize; hkFwSize = 0; const uint8_t vol0 = sndVol; sndVol = 4;
    c6 = C6Core(); c6.fwVersion = "0.4.0"; c6.boardName = "ESP32-C6-DevKitC-1"; c6.write = [](const uint8_t* dta, size_t n, void*) { toS3.append((const char*)dta, n); }; c6.begin(millis());
    auto pump = [&](int ms) { for (int t = 0; t < ms; t += 20) { run(20); audioTail = audioHead;
        if (c6Alive) { if (dropToC6 > 0 && fromS3.size() > 300) { dropToC6--; fromS3.clear(); } for (size_t i = 0; i < fromS3.size(); i++) c6.onByte((uint8_t)fromS3[i], millis()); c6.tick(millis()); }
        fromS3.clear(); if (!c6Alive) toS3.clear();
        if (dropToS3 > 0 && toS3.size() > 300) { dropToS3--; toS3.clear(); }
        if (holdMs > 0) { holdMs -= 20; held += toS3; toS3.clear(); if (holdMs <= 0) { toS3 = held; held.clear(); } } } };
    setMode(MODE_HOME); run(300); showScreen(SCR_HELPER); tap(HKB_ONOFF_X + 60, MB_Y + 30); pump(3000);
    check(hkState == HK_ONLINE && (hkFeatures & lk::FEAT_AUDIO_TEST), "C6 0.4.0 announces the audio test in the handshake");
    run(300); shot("310_c6_board_test_button"); tap(HKB_TEST_X + 40, MB_Y + 30); check(screen == SCR_HELPER_TEST, "C6 BOARD > TEST opens the LINK AUDIO TEST page"); pump(600); shot("311_audio_test_ready");
    // a C6 without the feature
    { const uint32_t f0 = hkFeatures; hkFeatures &= ~lk::FEAT_AUDIO_TEST; tap(HTB_RX_X + 60, MB_Y + 30); check(htDir == HT_IDLE && strstr(htNote, "no audio test"), "a C6 firmware without the test: the button explains, nothing starts"); hkFeatures = f0; }
    // C6 > S3
    size_t n0 = sim::serialLog.size(); const uint32_t head0 = audioHead; tap(HTB_RX_X + 60, MB_Y + 30); check(htDir == HT_C6_TO_S3, "C6 > S3 starts"); pump(3000); check(c6.audTxOn && htRx.frames > 500 && htRx.lost == 0 && htRx.under == 0 && htPlay && audioHead != head0, "(running: parts arrive, nothing lost, they go to the speaker)"); shot("312_audio_test_rx_running");
    pump(8000); check(htDir == HT_IDLE && !c6.audTxOn && htRx.frames >= 1940 && htRx.frames <= 2010 && htRx.lost == 0 && htRx.under == 0 && htRx.freq() >= 998 && htRx.freq() <= 1002 && htRx.peak >= 5990 && said(n0, "Ses sinamasi C6>S3 bitti (done)") == 1, "10 s of tone from the C6: about 2000 parts, none lost, no dropout, 1000 Hz measured on the S3");
    printf("  C6>S3: %u parts, gap %u ms, buffer low %d ms, %u Hz\n", (unsigned)htRx.frames, (unsigned)htRx.gapMaxMs, (int)(htRx.levelMin / 16), (unsigned)htRx.freq());
    // parts lost on the way to the S3
    { tap(HTB_RX_X + 60, MB_Y + 30); pump(2000); dropToS3 = 3; pump(2000); const uint32_t lost = htRx.lost; tap(HTB_RX_X + 60, MB_Y + 30); pump(500); check(lost >= 9 && lost <= 15 && htDir == HT_IDLE && !strcmp(htNote, "stopped") && !c6.audTxOn && htRx.freq() >= 990 && htRx.freq() <= 1010, "three bursts lost on the wire: counted as lost parts; the same button stops the test and the C6 stops sending"); }
    // the S3 does not read for 300 ms (a long screen draw): parts arrive late in one lump
    { tap(HTB_RX_X + 60, MB_Y + 30); pump(2000); holdMs = 300; pump(2000); check(htRx.lost == 0 && htRx.under >= 1 && htRx.gapMaxMs >= 280, "300 ms without reading: nothing is lost but it counts as a dropout (the buffer ran dry)"); tap(HTB_RX_X + 60, MB_Y + 30); pump(500); }
    // a stream nobody asked for is ignored
    { const uint32_t fr = htRx.frames, hd = audioHead; uint8_t p[180], pcm[160] = {0}; lk::Writer w(p, sizeof p); w.u32(lk::AUD_COUNTER, 0); w.put(lk::AUD_PCM, pcm, 160); c6.send(lk::T_STREAM, lk::M_RADIO, lk::RADIO_AUDIO_RX, 1, p, w.len, false); pump(100); check(htRx.frames == fr && audioHead == hd, "audio that arrives while no test runs is neither measured nor played"); }
    // S3 > C6
    n0 = sim::serialLog.size(); tap(HTB_TX_X + 60, MB_Y + 30); check(htDir == HT_S3_TO_C6, "S3 > C6 starts"); pump(3000); check(htSent > 500 && c6.audRx.active && htHaveC6 && htC6Frames > 300, "(running: the C6 reports what it receives once a second)"); shot("313_audio_test_tx_running");
    pump(9000); check(htDir == HT_IDLE && htC6Done && htSent >= 1990 && htSent <= 2010 && htC6Frames == htSent && htC6Lost == 0 && htC6Under == 0 && htC6Freq >= 998 && htC6Freq <= 1002 && htC6Peak >= 5990 && c6.audPttAsked == 0 && said(n0, "Ses sinamasi S3>C6: C6") == 1 && said(n0, "C6: ses alindi:") == 1, "10 s of tone from the S3: the C6 got every part, none lost, no dropout, 1000 Hz measured on the C6; the transmit flag was never set");
    printf("  S3>C6: sent %u, C6 got %u, gap %u ms, buffer low %u ms, %u Hz\n", (unsigned)htSent, (unsigned)htC6Frames, (unsigned)htC6Gap, (unsigned)(htC6Level / 16), (unsigned)htC6Freq); shot("314_audio_test_done");
    { tap(HTB_TX_X + 60, MB_Y + 30); pump(2000); dropToC6 = 2; pump(2000); tap(HTB_TX_X + 60, MB_Y + 30); pump(1500); check(htC6Done && htC6Lost >= 6 && htC6Lost <= 10 && htC6Frames + htC6Lost == htSent, "two bursts lost on the way to the C6: the C6 counts exactly the missing parts"); }
    // the C6 ignores a transmit request: there is no radio in this firmware
    { size_t m0 = sim::serialLog.size(); uint8_t raw[300], out[320], p[180], pcm[160] = {0}; lk::Writer w(p, sizeof p); w.u32(lk::AUD_COUNTER, 0); w.put(lk::AUD_PCM, pcm, 160); w.u8(lk::AUD_PTT, 1); for (int k = 0; k < 2; k++) { const size_t m = lk::frameBuild(lk::T_STREAM, lk::M_RADIO, lk::RADIO_AUDIO_TX, (uint8_t)k, p, w.len, raw, sizeof raw, out, sizeof out); for (size_t i = 0; i < m; i++) c6.onByte(out[i], millis()); } pump(1500); check(c6.audPttAsked == 2 && said(m0, "PTT istendi ama bu kartta telsiz yok") == 1, "C6: a part that asks for the transmitter is measured but the request is ignored and logged once"); }
    // link lost in the middle; no test during an update
    { tap(HTB_RX_X + 60, MB_Y + 30); pump(1000); c6Alive = false; pump(5000); check(htDir == HT_IDLE && !strcmp(htNote, "link lost"), "the link drops during a test: it ends with 'link lost'"); c6Alive = true; c6.audTxStop(); fromS3.clear(); pump(3000); check(hkState == HK_ONLINE, "(linked again)"); }
    { hkUpd = HU_DATA; tap(HTB_TX_X + 60, MB_Y + 30); check(htDir == HT_IDLE && strstr(htNote, "being updated"), "no audio test while the C6 is being updated"); hkUpd = HU_IDLE; }
    { tap(HTB_RX_X + 60, MB_Y + 30); pump(500); tap(HTB_BACK_X + 40, MB_Y + 30); check(screen == SCR_HELPER && htDir == HT_IDLE, "BACK stops a running test and returns to C6 BOARD"); pump(500); check(!c6.audTxOn, "(the C6 stopped too)"); }
    tap(HKB_ONOFF_X + 60, MB_Y + 30); tap(HKB_BACK_X + 40, MB_Y + 30); check(screen == SCR_COMMON && !hkOn, "link off, back on SETTINGS"); hkFwSize = fwSize0; sndVol = vol0; Serial2.in = nullptr; Serial2.out = nullptr; setMode(MODE_HOME); run(300);
  }

  { // ---- v5.58: the radar canvas (115 kB of internal RAM) lives only while the radar screen is shown
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    const size_t blk0 = sim::heapBlock;
    check(said(0, "Onceki yeniden baslama:") == 1 && said(0, "Bellek[ekran]") == 1 && said(0, "Bellek[diziler]") == 1 && said(0, "Bellek[ayarlar]") == 1 && said(0, "Bellek[indirme gorevi]") == 1, "boot log: the reason of the last restart and the internal memory after each setup stage");
    setMode(MODE_HOME); run(300); check(radarCanvas.getBuffer() == nullptr, "on HOME the radar canvas is not in memory");
    showScreen(SCR_COMMON); run(200); showScreen(SCR_HELPER); run(200); check(radarCanvas.getBuffer() == nullptr, "nor on any other page");
    { const uint32_t a0 = radarCanvasAllocs; size_t n0 = sim::serialLog.size(); sim::heapBlock = 300000; setMode(MODE_RADAR); run(1500); check(screen == SCR_RADAR && radarCanvas.getBuffer() != nullptr && !radarCanvasInPsram && radarCanvasAllocs == a0 + 1 && said(n0, "Radar tuvali ayrildi (ic bellek)") == 1, "entering RADAR allocates it, in internal RAM when there is room");
      int lit = 0; for (int yy = 100; yy < 380; yy += 7) for (int xx = 100; xx < 380; xx += 7) if (lcd.readPixel(xx, yy) != 0) lit++; check(lit > 20, "and the radar is drawn through it as before"); shot("320_radar_after_canvas_realloc");
      showScreen(SCR_MENU); check(radarCanvas.getBuffer() == nullptr, "leaving the radar screen (even to its own menu) frees it"); showScreen(SCR_RADAR); run(800); check(radarCanvas.getBuffer() != nullptr && radarCanvasAllocs == a0 + 2, "coming back allocates it again"); }
    { setMode(MODE_HOME); run(200); size_t n0 = sim::serialLog.size(); sim::heapBlock = RADAR_CANVAS_BYTES + 20000; setMode(MODE_RADAR); run(1500); check(radarCanvas.getBuffer() != nullptr && radarCanvasInPsram && said(n0, "Radar tuvali ayrildi (PSRAM") == 1, "when internal RAM would be left with less than 64 kB, the canvas goes to PSRAM instead");
      int lit = 0; for (int yy = 100; yy < 380; yy += 7) for (int xx = 100; xx < 380; xx += 7) if (lcd.readPixel(xx, yy) != 0) lit++; check(lit > 20, "the radar still draws from PSRAM"); }
    { setMode(MODE_HOME); run(200); check(radarCanvas.getBuffer() == nullptr, "back on HOME: freed"); setupPalette(); run(100); check(radarCanvas.getBuffer() == nullptr, "a theme change while the canvas is away does not bring it back or crash"); }
    sim::heapBlock = blk0; setMode(MODE_HOME); run(300);
  }

  { // ---- v5.59: the link is read apart from the main loop; audio parts are handled where they are read; no flash writes while audio flows
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    static C6Core c6; static std::string toS3, fromS3; Serial2.in = &toS3; Serial2.out = &fromS3; toS3.clear(); fromS3.clear(); const uint32_t fwSize0 = hkFwSize; hkFwSize = 0; const uint8_t vol0 = sndVol; sndVol = 4;
    c6 = C6Core(); c6.fwVersion = "0.4.0"; c6.boardName = "ESP32-C6-DevKitC-1"; c6.write = [](const uint8_t* dta, size_t n, void*) { toS3.append((const char*)dta, n); }; c6.begin(millis());
    auto c6run = [&]() { for (size_t i = 0; i < fromS3.size(); i++) c6.onByte((uint8_t)fromS3[i], millis()); fromS3.clear(); c6.tick(millis()); };
    auto pump = [&](int ms) { for (int t = 0; t < ms; t += 20) { run(20); audioTail = audioHead; c6run(); } };
    setMode(MODE_HOME); run(300); showScreen(SCR_HELPER); tap(HKB_ONOFF_X + 60, MB_Y + 30); pump(3000); check(hkState == HK_ONLINE && hkRxTaskHandle == nullptr && hkQHead == hkQTail, "(linked; in the simulator there is no reader task, hkService reads)");
    check(Serial2.rxFifoFullAtBegin == 16, "v5.59.1: the receive interrupt is asked for at 16 bytes, set before the port opens (the core's 120 of 128 leaves 87 microseconds)");
    Serial2.bulkReads = Serial2.byteReads = 0;
    tap(HKB_TEST_X + 40, MB_Y + 30); tap(HTB_RX_X + 60, MB_Y + 30); pump(1000); check(htDir == HT_C6_TO_S3 && htRx.frames > 150 && htRx.lost == 0, "(tone from the C6 is running)");
    check(Serial2.bulkReads > 20 && Serial2.byteReads == 0, "v5.59.6: the link is read in blocks, never byte by byte (one driver call per block instead of 35 000 a second)");
    // the main loop is busy for 400 ms: only the reader runs, as the task does on the board
    { const uint32_t fr = htRx.frames, un = htRx.under, hd = audioHead, qh = hkQHead; for (int t = 0; t < 400; t += 5) { sim::us += 5000; c6.tick(millis()); hkRxPump(millis()); audioTail = audioHead; }
      printf("  busy loop: +%u parts, under %u>%u, gap %u ms\n", (unsigned)(htRx.frames - fr), (unsigned)un, (unsigned)htRx.under, (unsigned)htRx.gapMaxMs);
      check(htRx.frames >= fr + 70 && htRx.lost == 0 && htRx.under == un && htRx.gapMaxMs <= 40 && audioHead != hd, "main loop busy for 400 ms: the reader alone keeps measuring and playing the parts; no dropout, no long gap");
      check(hkQHead == qh && hkQTail == qh, "audio parts never enter the queue for the main loop"); }
    // other frames wait in the queue until the main loop takes them
    { const uint32_t rx0 = hkEvents, qh = hkQHead; uint8_t p[8]; lk::Writer w(p, sizeof p); w.u32(lk::PULSE_UPTIME_S, 5); for (int i = 0; i < 3; i++) c6.send(lk::T_EVENT, lk::M_SYSTEM, lk::SYS_PULSE, (uint8_t)i, p, w.len, false);
      hkRxPump(millis()); check(hkQHead - qh >= 3 && hkQTail == qh && hkEvents == rx0, "a system frame read by the reader waits in the queue: nothing is handled outside the main loop");
      hkService(millis()); check(hkQTail == hkQHead && hkEvents >= rx0 + 3, "hkService takes the waiting frames and handles them"); }
    // the queue is full: frames are counted as dropped, nothing breaks
    { const uint32_t d0 = hkQDropped; uint8_t p[8]; lk::Writer w(p, sizeof p); w.u32(lk::PULSE_UPTIME_S, 6); toS3.clear(); for (int i = 0; i < HKQ_N + 4; i++) c6.send(lk::T_EVENT, lk::M_SYSTEM, lk::SYS_PULSE, (uint8_t)i, p, w.len, false);
      hkRxPump(millis()); check(hkQHead - hkQTail == (uint32_t)HKQ_N && hkQDropped == d0 + 4, "more frames than the queue holds while the main loop sleeps: the extra ones are counted as queue drops");
      hkService(millis()); check(hkQTail == hkQHead && hkState == HK_ONLINE, "(the queue empties again, the link stays up)"); }
    // serial errors are counted by kind
    { const uint32_t a = hkUartFifoOvf, b = hkUartBufFull; hkUartError(UART_FIFO_OVF_ERROR); hkUartError(UART_BUFFER_FULL_ERROR); hkUartError(UART_BUFFER_FULL_ERROR); hkUartError(UART_NO_ERROR); check(hkUartFifoOvf == a + 1 && hkUartBufFull == b + 2, "serial errors are counted apart: hardware overflow (interrupt late) and driver buffer full (reader late)"); }
    // time stamps written after the loop took its 'now'
    { hkLastRxMs = millis(); hkService(millis() - 7); check(hkState == HK_ONLINE, "a frame stamped by the reader 7 ms after the loop's clock does not look like a lost link"); }
    // v5.59.3: the overflow times are logged at the end of a run (the Wi-Fi comparison of 5.59.2 is gone)
    { tap(HTB_RX_X + 60, MB_Y + 30); pump(300); const int sets0 = WiFi.sleepSets; size_t n0 = sim::serialLog.size(); tap(HTB_RX_X + 60, MB_Y + 30); pump(300); hkUartError(UART_FIFO_OVF_ERROR); tap(HTB_RX_X + 60, MB_Y + 30); pump(300);
      check(said(n0, "takilma") == 0, "v5.60.1: the temporary stall lines of 5.59.5 are gone");
      check(hkRxChunk != nullptr, "v5.60.1: the block-read buffer of the link lives in PSRAM");
      check(said(n0, "hoparlor: kuyruk 0 kez bosaldi") == 1 && !audDiagOn, "v5.59.4: a run also logs the playing side (queue ran empty, longest step of the audio task, longest I2S write); the measurement stops with the run");
      check(said(n0, "ilk donanim tasmalari (baslangictan ms): ") == 1 && said(n0, "(baslangictan ms): yok") == 0 && WiFi.sleepSets == sets0 && hkRxCore == -1, "a run logs when the hardware overflows happened; Wi-Fi power save is left alone; (simulator: the port is opened by the main loop)");
      tap(HTB_RX_X + 60, MB_Y + 30); pump(300); }
    // no flash writes while audio flows
    { qsoDirty = true; showScreen(SCR_HELPER_TEST); check(htFlashQuiet() && qsoDirty, "a logbook changed during the test is not written to flash while audio flows"); pump(300); shot("320_audio_test_serial_row");
      size_t n0 = sim::serialLog.size(); tap(HTB_RX_X + 60, MB_Y + 30); pump(500); check(htDir == HT_IDLE && !htFlashQuiet() && said(n0, "seri: donanim tasmasi") == 1, "the test ends: the log line carries the serial counters");
      showScreen(SCR_HELPER_TEST); check(!qsoDirty, "after the test the next page change writes the waiting logbook"); }
    // link off parks the reader before the port closes
    tap(HTB_BACK_X + 40, MB_Y + 30); tap(HKB_ONOFF_X + 60, MB_Y + 30); check(!hkOn && !hkRxRun && !Serial2.open, "LINK OFF: the reader is stopped, then the port closes"); tap(HKB_ONOFF_X + 60, MB_Y + 30); check(Serial2.open && Serial2.rxFifoFullAtBegin == 16, "link on again: the threshold (reset by closing) is set again before the port opens"); tap(HKB_ONOFF_X + 60, MB_Y + 30);
    tap(HKB_BACK_X + 40, MB_Y + 30); hkFwSize = fwSize0; sndVol = vol0; Serial2.in = nullptr; Serial2.out = nullptr; setMode(MODE_HOME); run(300);
  }
  { // v5.60: interface language (English / Turkish)
    static std::vector<std::string> over; static std::vector<std::string> cut; cut.clear(); static int drawn; over.clear(); drawn = 0;
    setMode(MODE_HOME); showScreen(SCR_COMMON);
    check(uiLang == LANG_EN && sim::nvs.count("airradar/lang") == 0, "v5.60: the language is English until it is changed; nothing stored");
    check(tr("BACK") != nullptr && strcmp(tr("BACK"), "BACK") == 0, "English: tr() returns the text itself");
    { bool sorted = true; for (int i = 1; i < LANG_TAB_N; i++) if (strcmp(LANG_TAB[langIdx[i - 1]].en, LANG_TAB[langIdx[i]].en) >= 0) sorted = false;
      check(LANG_TAB_N > 500 && sorted, "translation table: index sorted, no duplicate key"); }
    { int bad = 0; for (int i = 0; i < LANG_TAB_N; i++) { std::string a, b; for (int k = 0; k < 2; k++) { const char* p = k ? LANG_TAB[i].tr : LANG_TAB[i].en; std::string& o = k ? b : a;
          for (; *p; p++) if (*p == '%') { const char* q = p + 1; while (*q && strchr("-+0#.123456789lh", *q)) q++; if (*q && strchr("diouxXfFeEgGcs%", *q)) { o.append(p, q + 1 - p); p = q; } } }
        if (a != b) { bad++; printf("    format mismatch: %s\n", LANG_TAB[i].en); } }
      check(bad == 0, "translation table: every Turkish text carries the same % conversions in the same order"); }
    tapCommon(CSET_TOUCH); check(screen == SCR_SCREEN_LED, "DISPLAY page"); shot("90_lang_en");
    tap(XSET_LANG_X + 50, XSET_LANG_Y + 15);
    check(uiLang == LANG_TR && sim::nvs["airradar/lang"] == "1" && screen == SCR_SCREEN_LED, "language button (right of the title): Turkish, stored, same page redrawn"); shot("90_lang_tr");
    check(strcmp(tr("BACK"), "GERİ") == 0 && strcmp(tr("SETTINGS"), "AYARLAR") == 0, "Turkish: BACK -> GERI, SETTINGS -> AYARLAR");
    { const char* x = "TA6SST-9"; check(tr(x) == x && tr("") != nullptr && tr(nullptr) == nullptr, "text that is not in the table comes back unchanged (same pointer)"); }
    { lcd.fillRect(0, 0, 100, 20, TFT_BLACK); lcd.setTextDatum(top_left); lcd.setTextSize(2); lcd.setTextColor(TFT_WHITE, TFT_BLACK);
      const int w1 = lcd.textWidth("gGiIsScCoOuU"), w2 = lcd.textWidth("ğĞıİşŞçÇöÖüÜ"); int lit = 0;
      lcd.drawString("ğ", 0, 0); for (int y = 0; y < 16; y++) for (int x = 0; x < 12; x++) if (lcd.readPixel(x, y) != 0) lit++;
      int lit2 = 0; lcd.drawString("Ş", 20, 0); for (int y = 0; y < 16; y++) for (int x = 20; x < 32; x++) if (lcd.readPixel(x, y) != 0) lit2++;
      check(w1 == 144 && w2 == 144 && lit > 30 && lit2 > 30, "Turkish letters: same width as the ASCII ones, and they are drawn"); showScreen(SCR_SCREEN_LED); }
    LGFX_EVBoard::textHook = [](LGFX_Sprite* g, const char* s, int x, int) { drawn++; const int w = g->textWidth(s); const int d = (int)g->getTextDatum() & 3; const int l = d == 1 ? x - w / 2 : d == 2 ? x - w : x;
      for (const unsigned char* q = (const unsigned char*)s; *q; q++) if (*q >= 0xC0 && (q[1] & 0xC0) != 0x80) { if (cut.size() < 40) cut.push_back(std::string("screen ") + std::to_string((int)screen) + ": \"" + s + "\""); break; }
      if (l < 0 || l + w > g->width()) { char b[200]; snprintf(b, sizeof b, "screen %d: \"%s\" (%d..%d)", (int)screen, s, l, l + w); if (over.size() < 40) over.push_back(b); } };
    static const int PAGES[] = { SCR_HOME, SCR_COMMON, SCR_SCREEN_LED, SCR_THEME, SCR_SOUND, SCR_SYSINFO, SCR_RESET, SCR_ACCOUNTS, SCR_HELPER, SCR_RADIO, SCR_RADIO_LOG, SCR_KIWI_LIST, SCR_KIWI, SCR_HAM, SCR_HAM_CLOCK, SCR_HAM_BAND, SCR_HAM_RPT, SCR_PROP_MENU, SCR_HAM_PROP,
      SCR_PROP_ALL, SCR_MOON, SCR_HAM_BEACONS, SCR_HAM_AURORA, SCR_HAM_OPEN, SCR_HAM_VHFDX, SCR_IONO, SCR_FORECAST, SCR_DX_MENU, SCR_DXC, SCR_SPOTS, SCR_LOG, SCR_HAM_PREFIX, SCR_HAM_CONTEST, SCR_HAM_TOOLS, SCR_HAM_GRID,
      SCR_HAM_CALC, SCR_HAM_REF, SCR_HAM_MORSE, SCR_HAM_CWRX, SCR_HAM_DTMF, SCR_HAM_SSTV, SCR_SSTV_GAL, SCR_KEYER, SCR_HAM_EMG, SCR_QUAKE, SCR_GPS, SCR_GPS_SKY, SCR_WEB };
    for (int i = 0; i < (int)(sizeof(PAGES) / sizeof(PAGES[0])); i++) { setMode(MODE_HOME); showScreen(PAGES[i]); run(1200); char n[40]; snprintf(n, sizeof n, "tr_%02d_%d", i, PAGES[i]); shot(n); }
    static const int MODES[] = { MODE_RADAR, MODE_APRS, MODE_SAT, MODE_MESH, MODE_DMR };
    for (int i = 0; i < 5; i++) { setMode(MODES[i]); run(3000); char n[40]; snprintf(n, sizeof n, "tr_mode%d", i); shot(n); showScreen(SCR_MENU); run(300); snprintf(n, sizeof n, "tr_mode%d_menu", i); shot(n);
      showScreen(SCR_SETTINGS); run(300); snprintf(n, sizeof n, "tr_mode%d_set", i); shot(n); }
    LGFX_EVBoard::textHook = nullptr;
    for (auto& o : over) printf("    off screen: %s\n", o.c_str());
    { static bool saw; saw = false; const uint8_t keep = sleepIdx; sleepIdx = 0;
      LGFX_EVBoard::textHook = [](LGFX_Sprite*, const char* s, int, int) { if (strcmp(s, "ASLA") == 0) saw = true; };
      setMode(MODE_HOME); showScreen(SCR_SCREEN_LED); LGFX_EVBoard::textHook = nullptr; shot("tr_screen_off_never"); sleepIdx = keep;
      check(saw && strcmp(tr("NEVER"), "ASLA") == 0, "Turkish: SCREEN OFF AFTER shows ASLA when the screen never turns off"); }
    for (auto& o : cut) printf("    cut letter: %s\n", o.c_str());
    check(cut.empty(), "Turkish: no text is cut in the middle of a letter (buffer too short for the two-byte letters)");
    check(drawn > 1500 && over.empty(), "Turkish: on 45 pages and in 5 modes (page, menu, settings) no text runs past the screen edge");
    setMode(MODE_HOME); showScreen(SCR_SCREEN_LED); tap(XSET_LANG_X + 50, XSET_LANG_Y + 15);
    check(uiLang == LANG_EN && sim::nvs["airradar/lang"] == "0" && strcmp(tr("BACK"), "BACK") == 0, "second tap: English again, stored");
    tap(XSET_BACK_X + 190, SET_BACK_Y + 30); check(screen == SCR_COMMON, "BACK and THEME & CYCLE stay where they were");
  }
  { // ---- v5.61: LISTEN - live sound from the audio input of the C6 (IO0), played on the display board
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    static C6Core c6; static std::string toS3, fromS3; static bool micOpen, micFail, micDry; static int micStarts; static double micPh, micAmp; static uint32_t micLast; micOpen = micFail = micDry = false; micStarts = 0; micPh = 0; micAmp = 4000; micLast = 0;
    Serial2.in = &toS3; Serial2.out = &fromS3; toS3.clear(); fromS3.clear(); const uint32_t fwSize0 = hkFwSize; hkFwSize = 0; const uint8_t vol0 = sndVol; sndVol = 4;
    c6 = C6Core(); c6.fwVersion = "0.5.0"; c6.boardName = "ESP32-C6-DevKitC-1"; c6.write = [](const uint8_t* dta, size_t n, void*) { toS3.append((const char*)dta, n); };
    c6.micStart = [](void*) { micStarts++; if (micFail) return false; micOpen = true; micLast = millis(); return true; };
    c6.micStop = [](void*) { micOpen = false; };
    static uint32_t micOwed; micOwed = 0;
    c6.micRead = [](int16_t* out, int maxN, void*) { const uint32_t now = millis(); micOwed += (now - micLast) * 16; micLast = now; if (micDry) { micOwed = 0; return 0; } int n = 0; while (n < maxN && micOwed > 0) { out[n++] = (int16_t)(micAmp * sin(micPh)); micPh += 2 * M_PI * 1000 / 16000; micOwed--; } return n; };
    c6.begin(millis());
    static bool c6Alive; c6Alive = true;
    auto pump = [&](int ms) { for (int t = 0; t < ms; t += 20) { run(20); audioTail = audioHead; if (c6Alive) { for (size_t i = 0; i < fromS3.size(); i++) c6.onByte((uint8_t)fromS3[i], millis()); c6.tick(millis()); } fromS3.clear(); } };
    auto lis = [&]() { tap(HTB_LIS_X + 60, MB_Y + 30); };
    setMode(MODE_HOME); run(300); showScreen(SCR_HELPER); tap(HKB_ONOFF_X + 60, MB_Y + 30); pump(3000); check(hkState == HK_ONLINE && (hkFeatures & lk::FEAT_AUDIO_IN), "C6 0.5.0 announces its audio input");
    tap(HKB_TEST_X + 40, MB_Y + 30); pump(300);
    { const uint32_t f0 = hkFeatures; hkFeatures &= ~lk::FEAT_AUDIO_IN; lis(); check(htDir == HT_IDLE && !strcmp(htNote, tr("update the C6 first (C6 BOARD)")) && micStarts == 0, "an older C6: LISTEN explains, nothing starts"); hkFeatures = f0; }
    { size_t n0 = sim::serialLog.size(); const uint32_t hd = audioHead; lis(); check(htDir == HT_LISTEN && htPlay, "LISTEN starts"); pump(3000);
      check(c6.micOn && micOpen && htRx.frames > 500 && htRx.lost == 0 && htRx.under == 0 && htRx.freq() >= 998 && htRx.freq() <= 1002 && htRx.peak >= 3950 && htRx.peak <= 4000 && audioHead - hd > 40000, "the sound at the C6 input reaches the speaker: nothing lost, pitch and level unchanged");
      check(htShowMv >= 138 && htShowMv <= 145, "the level row shows millivolts rms (4000 of 32768 peak = 142 mV)"); shot("330_listen_level");
      pump(27000); check(htDir == HT_LISTEN && c6.micOn && micStarts == 1 && htRx.lost == 0 && htRx.under == 0, "30 s later it still plays: the request is renewed, the input is not reopened");
      micAmp = 32000; pump(1200); check(htShowPeak >= 30000, "(input near full scale)"); shot("331_listen_loud"); micAmp = 100; pump(1200); check(htShowMv < 25, "(quiet input)"); shot("332_listen_quiet"); micAmp = 4000;
      check(htFlashQuiet(), "no flash writes while listening");
      lis(); pump(300); check(htDir == HT_IDLE && !c6.micOn && !micOpen && said(n0, "Telsiz dinleme bitti (stopped)") == 1, "STOP ends it on both boards and logs one line"); }
    // v5.64: the noise gate - a weak steady tone is not played, speech is, from its first sample
    { auto out = [&](int ms) { const uint32_t h0 = audioHead; pump(ms); int pk = 0; const uint32_t n = std::min<uint32_t>(audioHead - h0, AUDIO_RING); for (uint32_t i = 0; i < n; i++) pk = std::max(pk, abs((int)audioRing[(audioHead - 1 - i) & (AUDIO_RING - 1)])); return pk; };
      const size_t n0 = sim::serialLog.size(); micAmp = 309; const uint32_t hd = audioHead; lis(); const int quiet = out(900); pump(1200);
      check(htDir == HT_LISTEN && !htGateOpen && htGateOpens == 0 && quiet == 0 && htShowMv >= 10 && htShowMv <= 11 && audioHead - hd > 30000, "gate: an 11 mV tone is not heard, the level row still shows it, the speaker queue keeps flowing"); shot("334_listen_gate");
      micAmp = 4000; const int loud = out(400); check(htGateOpen && htGateOpens == 1 && loud >= 3900 && loud <= 4000, "gate: speech opens it at full level"); pump(700); shot("335_listen_gate_open");
      micAmp = 309; const int hold = out(300); check(htGateOpen && hold > 200, "gate: a short pause between words does not close it"); pump(700); check(!htGateOpen && out(500) == 0, "gate: it closes after the pause and the tone is gone");
      micAmp = 490; pump(1500); check(!htGateOpen, "gate: 17 mV stays below the opening level"); micAmp = 640; pump(300); check(htGateOpen, "gate: 22 mV opens it"); micAmp = 490; pump(1500); check(htGateOpen, "gate: once open, 17 mV keeps it open");
      lis(); pump(300); check(said(n0, "kapi 2 kez acildi") == 1, "gate: the closing log line counts the openings"); micAmp = 4000; }
    { htGateReset(); int16_t b[80]; int first = -1, n = 0, wrong = 0; auto feed = [&](int parts, int v) { for (int p = 0; p < parts; p++) { for (int i = 0; i < 80; i++) b[i] = (int16_t)v; htGateRun(b, 80); for (int i = 0; i < 80; i++, n++) { if (b[i] != 0 && first < 0) first = n; if (first >= 0 && n >= first + 80 && b[i] != v) wrong++; } } };
      feed(20, 0); feed(40, 4000); check(first == 1600 + (int)HT_GATE_N && wrong == 0, "gate: the first sample of speech is not cut off (it comes out exactly 40 ms later), then unchanged");
      htGateReset(); int pk = 0; for (int p = 0; p < 400; p++) { for (int i = 0; i < 80; i++) { b[i] = (int16_t)(180 * sin((p * 80 + i) * 2 * M_PI * 1930 / 16000)); if (p % 100 == 50 && i < 32) b[i] = (int16_t)(b[i] + (i & 1 ? -1986 : 1986)); } htGateRun(b, 80); for (int i = 0; i < 80; i++) pk = std::max(pk, abs((int)b[i])); }
      check(htGateOpens == 0 && pk == 0, "gate: a 2 ms, 200 mV click over the tone does not open it");
      for (int p = 0; p < 40; p++) { for (int i = 0; i < 80; i++) b[i] = (int16_t)(p & 1 ? 32767 : -32768); htGateRun(b, 80); } for (int p = 0; p < 200; p++) { memset(b, 0, sizeof b); htGateRun(b, 80); } check(htGateSum == 0 && !htGateOpen, "gate: full scale input neither overflows nor leaves a remainder"); htGateReset(); }
    { lis(); pump(500); tap(HTB_BACK_X + 40, MB_Y + 30); pump(300); check(screen == SCR_HELPER && htDir == HT_IDLE && !micOpen, "BACK stops listening"); tap(HKB_TEST_X + 40, MB_Y + 30); pump(200);
      lis(); pump(500); setMode(MODE_HOME); pump(300); check(htDir == HT_IDLE && !micOpen, "leaving the page any other way stops it too"); showScreen(SCR_HELPER_TEST); pump(200); }
    { lis(); pump(500); for (int t = 0; t < 11000; t += 20) { sim::us += 20000; c6.tick(millis()); } check(!c6.micOn && !micOpen, "the display board falls silent: the C6 closes its input by itself"); fromS3.clear(); toS3.clear(); pump(4000); if (htDir != HT_IDLE) htStop("x"); }
    { lis(); pump(500); c6Alive = false; toS3.clear(); pump(5000); check(htDir == HT_IDLE && !strcmp(htNote, "link lost"), "link lost while listening"); c6Alive = true; pump(12000); check(hkState == HK_ONLINE && !micOpen, "(linked again, input closed)"); }
    { micFail = true; lis(); pump(300); check(htDir == HT_IDLE && !strcmp(htNote, "the C6 could not open the audio input"), "the converter does not start: the page says so"); micFail = false; }
    { lis(); pump(300); tap(HTB_RX_X + 60, MB_Y + 30); pump(200); check(htDir == HT_IDLE && !micOpen, "another button while listening stops it"); tap(HTB_RX_X + 60, MB_Y + 30); pump(500); check(htDir == HT_C6_TO_S3 && c6.audTxOn && !c6.micOn, "the test tone still works"); tap(HTB_RX_X + 60, MB_Y + 30); pump(300); }
    // the two clocks differ: one sample per part is dropped or repeated
    { lis(); pump(300); lk::Frame f; static uint8_t pay[180]; uint8_t pcm[160] = {0}; lk::Writer w(pay, sizeof pay); w.u32(lk::AUD_COUNTER, 0); w.put(lk::AUD_PCM, pcm, 160); f.type = lk::T_STREAM; f.module = lk::M_RADIO; f.msg = lk::RADIO_AUDIO_RX; f.seq = 0; f.payload = pay; f.len = w.len;
      auto step = [&](uint32_t have) { audioTail = audioHead - have; const uint32_t h0 = audioHead; htHandle(f, millis()); return (int)(audioHead - h0); };
      const int a = step(3000), b = step(HT_Q_HIGH + 100), c = step(HT_Q_LOW - 100); check(a == 80 && b == 79 && c == 81, "speaker queue in the middle: untouched; too long: one sample less; too short: one more"); audioTail = audioHead; lis(); pump(300); }
    { lis(); pump(300); hkUpd = HU_DATA; check(c6.micOn, "(listening)"); hkUpd = HU_IDLE; c6.updating = true; c6.tick(millis()); check(!c6.micOn, "an update closes the input"); c6.updating = false; if (htDir != HT_IDLE) lis(); pump(300); }
    { langNext(); lis(); pump(1000); shot("333_listen_tr"); lis(); pump(200); langNext(); }
    tap(HTB_BACK_X + 40, MB_Y + 30); tap(HKB_ONOFF_X + 60, MB_Y + 30); hkFwSize = fwSize0; sndVol = vol0; Serial2.in = nullptr; Serial2.out = nullptr; setMode(MODE_HOME); run(300);
  }

  { // ---- 5.62: data from the project's site (81_site.ino) ----
    printf("== 5.62 site data\n");
    const bool bg0 = bgAprs; const uint8_t z0 = mapZoom, k0 = aprsKeepIdx; const double la0 = homeLat, lo0 = homeLon; char call0[16]; snprintf(call0, sizeof call0, "%s", cfgCall); const bool up0 = sim::wifiUp;
    bgAprs = 0; sim::wifiUp = true; snprintf(cfgCall, sizeof cfgCall, "TA6SST"); applyLocation(40.3231, 36.5481); mapZoom = 9; aprsKeepIdx = 1;
    sim::siteNear = "{\"v\":1,\"zaman\":1,\"bulunan\":4,\"ist\":["
      "{\"ad\":\"TA6NEW-9\",\"lat\":40.35,\"lon\":36.6,\"tab\":\"/\",\"sim\":\">\",\"yon\":90,\"hiz\":54.0,\"irt\":623,\"yazi\":\"Y\u00fccel 73\",\"hedef\":\"APTURK\",\"nesne\":0,\"sahip\":null,\"once_s\":400,\"km\":5.1},"
      "{\"ad\":\"TA6LIVE\",\"lat\":41.0,\"lon\":37.0,\"tab\":\"/\",\"sim\":\"-\",\"yon\":null,\"hiz\":null,\"irt\":null,\"yazi\":\"old\",\"hedef\":\"APRS\",\"nesne\":0,\"sahip\":null,\"once_s\":900,\"km\":80},"
      "{\"ad\":\"145.600\",\"lat\":40.4,\"lon\":36.5,\"tab\":\"/\",\"sim\":\"r\",\"yon\":null,\"hiz\":null,\"irt\":null,\"yazi\":\"role\",\"hedef\":\"APRS\",\"nesne\":1,\"sahip\":\"YM6KTK\",\"once_s\":60,\"km\":9},"
      "{\"ad\":\"BROKEN\",\"lat\":null,\"lon\":null,\"once_s\":60}]}";
    auto age = [](int i) { return (int)((uint32_t)(millis() - stations[i].heardMs) / 1000); };
    auto live = [](const char* l) { aprsHandleLine(l, millis()); };
    auto btn = [](int id) { const int n = stnBtnCount(); for (int k = 0; k < n; k++) if (stnBtnId(k) == id) { tap(stnBtnX(k, n) + 20, DET_BTN_Y + 30); return true; } return false; };
    auto openSt = [](const char* nm) { const int i = aprsFindStation(nm); if (i < 0) return false; selStation = stations[i]; stationFromList = false; showScreen(SCR_STATION); return true; };
    // kapalı: hiçbir istek
    check(!siteData, "SITE DATA is off by default");
    setMode(MODE_HOME); stationCount = 0; setMode(MODE_APRS); run(40000); live("TA6LIVE>APRS,TCPIP*,qAC,T2X:!4018.00N/03630.00E-live"); openSt("TA6LIVE"); check(stnBtnCount() == 2 && !btn(STB_TRAIL), "off: the station page has no TRAIL button");
    axView = AXV_HUB; showScreen(SCR_APRS_NET); aprsNetTap(hamTileX(2) + 20, HAM_Y0 + 20); run(3000); check(axView == AXV_MINE && sim::siteReq == 0, "off: 40 s of APRS, a station page and MY PACKETS send nothing to the site");
    // açma satırı
    setMode(MODE_APRS); tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(1); check(screen == SCR_SETTINGS, "(APRS SETTINGS)"); tap(240, setY(ASET_SITE)); check(siteData && sim::nvs["airradar/sited"] == "1", "APRS SETTINGS > SITE DATA switches it on and is stored"); shot("162_site_setting");
    // harita
    setMode(MODE_APRS); live("TA6LIVE>APRS,TCPIP*,qAC,T2X:!4018.00N/03630.00E-live"); run(25000);
    check(sim::siteReq == 1 && sim::siteUrl.find("https://hamdeck.serkantan.com.tr/hdapi/api.php?q=yakin&lat=40.32&lon=36.55&km=") == 0 && sim::siteUrl.find("&yas=10800&max=100") != std::string::npos, "on: one request, position rounded to two decimals, age limit = KEEP STATIONS");
    check(sim::siteUrl.find("TA6SST") == std::string::npos, "the map request does not carry the call sign");
    { const int i = aprsFindStation("TA6NEW-9"); check(i >= 0 && stations[i].packets == 0 && age(i) >= 400 && age(i) < 440 && stations[i].course == 90 && stations[i].altM == 623 && fabs(stations[i].speedKmh - 54) < 0.1 && !strcmp(stations[i].comment, "Yucel 73"), "a station known only to the site is on the map with its real age"); check(i >= 0 && stations[i].mx > 0.60f && stations[i].mx < 0.61f && !stations[i].hasWx && stations[i].tempC < -900, "map place computed, no weather invented"); }
    { const int i = aprsFindStation("TA6LIVE"); check(i >= 0 && fabs(stations[i].lat - 40.3) < 0.01 && stations[i].packets >= 1 && !strcmp(stations[i].comment, "live"), "a station heard live is not overwritten by an older record of the site"); }
    { const int i = aprsFindStation("145.600"); check(i >= 0 && stations[i].isObject && !strcmp(stations[i].from, "YM6KTK"), "objects keep the station that reported them"); }
    check(aprsFindStation("BROKEN") < 0 && siteFails == 0, "a record without a position is skipped"); aprsDirty = true; run(3000); shot("163_site_map");
    openSt("TA6NEW-9"); shot("164_site_station"); check(stnBtnCount() == 3, "on: MESSAGE, TRAIL, BACK");
    live("TA6NEW-9>APRS,TCPIP*,qAC,T2X:!4024.00N/03636.00E>now live"); { const int i = aprsFindStation("TA6NEW-9"); check(stations[i].packets == 1 && age(i) == 0 && fabs(stations[i].lat - 40.4) < 0.01, "a live packet takes the record over"); }
    showScreen(SCR_APRS); run(20000); check(sim::siteReq == 1, "the filled map is not asked again"); mapZoom = 10; run(8000); check(sim::siteReq == 1, "zooming in needs nothing new"); mapZoom = 8; run(1000); check(sim::siteReq == 1, "zooming out: waits until the zoom rests"); run(8000); check(sim::siteReq == 2, "then the larger area is asked once"); mapZoom = 9; run(8000);
    setMode(MODE_HOME); run(1000); setMode(MODE_APRS); run(25000); check(sim::siteReq == 2, "leaving APRS for a moment: no new request"); setMode(MODE_HOME); sim::us += 660000000ull; run(1000); setMode(MODE_APRS); run(25000); check(sim::siteReq == 3, "after more than ten minutes away the map is filled again");
    { const int keep = stationCount; while (stationCount < MAX_STATIONS) { char nm[10]; snprintf(nm, sizeof nm, "T%d", stationCount); const int i = aprsNewStation(stationCount++, nm); stations[i].heardMs = millis(); stations[i].packets = 1; } const int i = aprsFindStation("145.600"); if (i >= 0) snprintf(stations[i].name, 10, "OTHER"); siteNearOk = false; run(3000); check(stationCount == MAX_STATIONS && aprsFindStation("145.600") < 0 && sim::siteReq == 4, "a full table: the site pushes no live station out"); stationCount = keep; }
    // iz
    { std::string t = "{\"v\":1,\"ad\":\"TA6NEW-9\",\"bilinen\":true,\"nokta_sayisi\":40,\"nokta\":["; char b[80]; const long u = (long)time(nullptr) - 7200; for (int i = 0; i < 40; i++) { snprintf(b, sizeof b, "%s[%ld,%.5f,%.5f]", i ? "," : "", u + i * 180, 40.40 - i * 0.004, 36.60 - i * 0.006); t += b; } sim::siteTrack = t + "]}"; }
    if (aprsFindStation("TA6NEW-9") < 0) live("TA6NEW-9>APRS,TCPIP*,qAC,T2X:!4024.00N/03636.00E>now live");
    sim::siteUrl.clear(); openSt("TA6NEW-9"); btn(STB_TRAIL); check(screen == SCR_APRS && mapPeek && strstr(mapPeekName, "TA6NEW-9"), "TRAIL opens the map centred on the station"); run(4000);
    check(sim::siteUrl.find("?q=iz&ad=TA6NEW-9&saat=24") != std::string::npos && siteTrkN == 40 && !strcmp(mapPeekName, "TA6NEW-9 40 pts 2h"), "its track of the last 24 hours arrives"); printf("  %s\n", mapPeekName); shot("165_site_track");
    { const uint16_t c = uiRgb(255, 90, 255); int n = 0; for (int y = 60; y < 440; y++) for (int x = 0; x < 480; x++) if (lcd.readPixel(x, y) == c) n++; check(n > 80, "the track is drawn on the map"); }
    tap(MAPB_CTR_X + 20, MAPB_Y + 20); run(500); check(!mapPeek && siteTrk == nullptr && !siteTrkName[0], "CENTER ends the track and frees it");
    { const int i = aprsNewStation(stationCount++, "A B/1"); aprsPlaceStation(i, 40.3f, 36.5f); stations[i].heardMs = millis(); } sim::siteTrack = "{\"v\":1,\"bilinen\":false,\"nokta_sayisi\":0,\"nokta\":[]}"; openSt("A B/1"); btn(STB_TRAIL); run(4000); check(sim::siteUrl.find("ad=A%20B%2F1&") != std::string::npos && !strcmp(mapPeekName, "A B/1 no trail") && siteFails == 0, "names are encoded; the site has no trail: said on the map");
    openSt("TA6NEW-9"); btn(STB_TRAIL); setMode(MODE_HOME); run(4000); check(siteTrk == nullptr && !siteWantTrack && !siteBusy, "leaving APRS while the answer is on its way: dropped");
    // duyanlar
    sim::siteHeard = "{\"v\":1,\"ad\":\"TA6SST\",\"bilinen\":true,\"en_uzak_dogrudan\":null,\"duyan\":[{\"duyan\":\"YM6KTK-3\",\"tur\":\"D\",\"n\":12,\"son_once_s\":300,\"lat\":40.4,\"lon\":36.5,\"km\":12.4},{\"duyan\":\"YM5FAR\",\"tur\":\"D\",\"n\":2,\"son_once_s\":90000,\"lat\":39,\"lon\":35,\"km\":187.6},{\"duyan\":\"YM6RLY\",\"tur\":\"A\",\"n\":5,\"son_once_s\":60,\"lat\":38,\"lon\":34,\"km\":301},{\"duyan\":\"NOPOS\",\"tur\":\"D\",\"n\":1,\"son_once_s\":70,\"lat\":null,\"lon\":null,\"km\":null}]}";
    setMode(MODE_APRS); live("TA6SST-9>APRS,WIDE1-1,qAR,YM6KTK-3:!4018.00N/03630.00E>me"); run(2000); sim::siteUrls.clear(); axView = AXV_HUB; showScreen(SCR_APRS_NET); aprsNetTap(hamTileX(2) + 20, HAM_Y0 + 20); check(axView == AXV_MINE, "(MY PACKETS)"); run(4000);
    check(sim::siteUrls.size() == 2 && sim::siteUrls[0].find("?q=duyan&ad=TA6SST&saat=168") != std::string::npos && sim::siteUrls[1].find("ad=TA6SST-9&") != std::string::npos, "MY PACKETS asks for the own call sign and the SSID seen on the air");
    check(siteHeard && siteHeard->n == SITE_HEARD_ROWS && !strcmp(siteHeard->row[0].gate, "YM6RLY") && siteHeard->row[0].unix >= siteHeard->row[1].unix && siteHeard->hasFar && !strcmp(siteHeard->far.gate, "YM5FAR") && siteHeard->far.km == 188, "newest first; farthest = the longest DIRECT one, not the relayed 301 km"); shot("166_site_heard");
    axView = AXV_HUB; showScreen(SCR_APRS_NET); aprsNetTap(hamTileX(2) + 20, HAM_Y0 + 20); run(3000); check(sim::siteUrls.size() == 2, "opened again within five minutes: not asked again");
    // site kapalı, bozuk cevap, 429
    setMode(MODE_APRS); run(2000); const int st0 = stationCount; sim::siteCode = -1; siteNearOk = false; int r0 = sim::siteReq; run(5000); check(sim::siteReq == r0 + 1 && siteFails == 1 && stationCount >= st0 && screen == SCR_APRS && aprsState == APRS_ONLINE, "site down: one attempt, no error screen, the live feed goes on");
    run(50000); check(sim::siteReq == r0 + 1, "no retry within a minute"); run(15000); check(sim::siteReq == r0 + 2 && siteFails == 2, "second attempt after a minute"); live("# aprsc keepalive"); run(80000); live("# aprsc keepalive"); check(sim::siteReq == r0 + 2, "then five minutes");
    openSt("TA6NEW-9"); if (screen != SCR_STATION) { live("TA6NEW-9>APRS,TCPIP*,qAC,T2X:!4024.00N/03636.00E>x"); openSt("TA6NEW-9"); } btn(STB_TRAIL); run(4000); check(!strcmp(mapPeekName, "TA6NEW-9 no answer") && siteTrk == nullptr, "TRAIL while the site is down says so on the map");
    tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(1); check(!strcmp(siteRowValue(), "ON, no answer"), "the setting row says the site does not answer");
    setMode(MODE_APRS); sim::siteCode = 200; { const std::string ok = sim::siteNear; sim::siteNear = ok.substr(0, 200); siteFails = 0; siteNearOk = false; run(5000); check(siteFails == 1 && stationCount >= st0, "a cut answer is a failure, nothing is stored"); sim::siteNear = "[]"; siteFails = 0; run(5000); check(siteFails == 1, "an unexpected answer too"); sim::siteNear = ok; }
    sim::siteCode = 429; siteFails = 0; run(5000); check(siteHeld && siteFails == 1, "429: every request waits"); r0 = sim::siteReq; openSt("TA6LIVE") || openSt("TA6NEW-9"); btn(STB_TRAIL); run(4000); check(sim::siteReq == r0 && strstr(mapPeekName, "no answer"), "even TRAIL does not ask during the pause");
    live("# aprsc keepalive"); run(75000); live("# aprsc keepalive"); sim::siteCode = 200; run(60000); live("# aprsc keepalive"); check(!siteHeld && siteFails == 0 && siteNearOk, "after the pause the map is filled again");
    // kapatma
    tap(LB_MENU_X + 40, LB_Y + 20); tapMenu(1); tap(240, setY(ASET_SITE)); check(!siteData && siteHeard == nullptr && siteTrk == nullptr && sim::nvs["airradar/sited"] == "0", "switched off: what was received is freed"); r0 = sim::siteReq; setMode(MODE_APRS); run(30000); check(sim::siteReq == r0, "and nothing is asked any more");
    snprintf(cfgCall, sizeof cfgCall, "%s", call0); bgAprs = bg0; mapZoom = z0; aprsKeepIdx = k0; applyLocation(la0, lo0); sim::wifiUp = up0; saveSettings(); stationCount = 0; setMode(MODE_HOME); run(500);
  }
  { // ---- v5.63: mesh messages in their own append-only file; full text, replies, reactions, hops
    auto said = [](size_t from, const char* what) { int n = 0; for (size_t q = from; q < sim::serialLog.size(); q++) if (sim::serialLog[q].find(what) != std::string::npos) n++; return n; };
    auto vi = [](uint64_t v) { std::string o; do { uint8_t c = v & 127; v >>= 7; if (v) c |= 128; o += (char)c; } while (v); return o; };
    auto fv = [&](int n, uint64_t v) { return vi((uint64_t)n << 3) + vi(v); }; auto fb = [&](int n, const std::string& b) { return vi(((uint64_t)n << 3) | 2) + vi(b.size()) + b; };
    auto f32 = [&](int n, uint32_t v) { return vi(((uint64_t)n << 3) | 5) + std::string((const char*)&v, 4); };
    const uint32_t A = 0x51520001, B = 0x51520002, ALL = 0xffffffff;
    auto rx = [&](uint32_t from, uint32_t id, const std::string& text, const std::string& extra, const std::string& hop) { const std::string e = fb(1, f32(1, from) + f32(2, ALL) + fb(4, fv(1, 1) + fb(2, text) + extra) + f32(6, id) + hop) + fb(2, "TA_Mesh") + fb(3, "!11112222"); meshEnvelope((const uint8_t*)e.data(), e.size()); };
    auto save = [&]() { meshStoreSavedMs = 0; showScreen(SCR_HOME); };
    auto reload = [&]() { meshMsgCount = meshNodeCount = 0; memset(meshMsgs, 0, sizeof(MeshMsg) * MESH_MSGS); meshStoreLoad(); };
    const char* F = "/meshmsg.dat"; const size_t R = sizeof(MeshRec);
    check(meshAlloc(), "(mesh tables)"); setMode(MODE_HOME); showScreen(SCR_HOME); run(300); meshStoreFlush();
    const std::string saveMsg = sim::files[F], saveNode = sim::files["/mesh.dat"];
    sim::files.erase(F); sim::files.erase("/mesh.dat"); reload(); meshStoreDirty = meshNodesDirty = false; check(meshMsgCount == 0, "(empty start)");

    // decoding
    std::string longText; for (int i = 0; i < 23; i++) { char w[12]; snprintf(w, sizeof w, "word%05d ", i); longText += w; } longText += "END";           // 233 bytes: the Meshtastic limit
    rx(A, 9001, longText, fv(9, 1), fv(9, 1) + fv(15, 3));
    check(longText.size() == 233 && meshMsgCount == 1 && longText == meshMsgs[0].text, "v5.63: a 233-byte message is kept whole");
    check(meshMsgs[0].hops == 2 && meshPkts[meshPktCount - 1].hops == 2, "v5.63: hops to the gateway = hop start - hop limit");
    rx(B, 9002, "got it", f32(7, 9001) + fv(9, 1), ""); check(meshMsgs[1].replyTo == 9001 && meshMsgs[1].hops == 0, "v5.63: a reply remembers its message; hop start 0 with the bit field present is direct");
    rx(B, 9003, "old firmware", "", ""); check(meshMsgs[2].hops == -1 && meshMsgs[2].replyTo == 0, "(without the bit field the hop count stays unknown)");
    rx(B, 9004, "odd", "", fv(9, 5) + fv(15, 3)); check(meshMsgs[3].hops == -1, "(a limit above the start: unknown)");
    const uint16_t u0 = meshUnread; const std::string up = "\360\237\221\215", heart = "\342\235\244\357\270\217";
    rx(B, 9005, up, f32(7, 9001) + f32(8, 1), ""); check(meshMsgCount == 4 && meshMsgs[0].reacts == 1 && !strcmp(meshMsgs[0].react, "(+1)") && meshUnread == u0, "v5.63: a reaction goes to its message: no new row, no unread count");
    rx(A, 9006, heart, f32(7, 9001) + f32(8, 1), ""); char rt[16]; meshReactText(0, rt, sizeof rt); check(!strcmp(rt, "<3 x2"), "(the second one: last reaction and the count)");
    rx(A, 9007, up, f32(7, 777) + f32(8, 1), ""); check(meshMsgCount == 5 && meshMsgs[4].replyTo == 777, "(a reaction to a message we do not have is shown as a message)");
    showScreen(SCR_MESH); shot("63a_mesh_replies"); meshSelMsg = 0; showScreen(SCR_MESH_MSG); shot("63b_mesh_long"); meshSelMsg = 1; showScreen(SCR_MESH_MSG); shot("63c_mesh_reply"); showScreen(SCR_MESH_FEED); shot("63d_mesh_packets");

    // the file
    meshStoreDirty = true; save(); check(sim::files[F].size() == 5 * R && !meshStoreDirty, "v5.63: first save: one record per message");
    const std::string s5 = sim::files[F]; rx(A, 9010, "sixth", "", ""); size_t n0 = sim::serialLog.size(); save();
    check(sim::files[F].size() == 6 * R && sim::files[F].compare(0, 5 * R, s5) == 0 && said(n0, "1 mesaj eklendi") == 1, "v5.63: a new message only appends its own record");
    rx(B, 9011, up, f32(7, 9010) + f32(8, 1), ""); save(); check(sim::files[F].size() == 7 * R, "(a changed message is appended again)");
    reload(); check(meshMsgCount == 6 && meshMsgs[5].reacts == 1 && longText == meshMsgs[0].text && meshMsgs[0].reacts == 2 && meshMsgs[1].replyTo == 9001 && meshMsgs[0].hops == 2, "v5.63: after a restart the last record of a message counts; text, reply, reactions and hops come back");
    const std::string good = sim::files[F];
    sim::files[F] = good + good.substr(0, 100); reload(); check(meshMsgCount == 6 && meshMsgCompact, "v5.63: a record cut by a power loss is ignored, the others load");
    rx(A, 9012, "after the cut", "", ""); save(); check(sim::files[F].size() == 7 * R && !meshMsgCompact, "(and the next save rewrites the file cleanly)"); reload(); check(meshMsgCount == 7 && !strcmp(meshMsgs[6].text, "after the cut"), "(nothing lost)");
    { std::string bad = good; bad[2 * R + 40] ^= 1; sim::files[F] = bad; reload(); check(meshMsgCount == 5 && meshMsgById(9003) < 0 && meshMsgById(9010) >= 0, "v5.63: one damaged record costs only that message"); }
    sim::files.erase("/meshmsg.bad"); sim::files[F] = std::string(3 * R, 'x'); reload(); check(meshMsgCount == 0 && sim::files.count("/meshmsg.bad") == 1 && sim::files.count(F) == 0, "v5.63: a wholly unreadable file is set aside, not overwritten"); sim::files.erase("/meshmsg.bad");
    // growth is bounded, the list keeps the newest 40
    { size_t most = 0; for (int i = 0; i < 230; i++) { char t[24]; snprintf(t, sizeof t, "m%d", i); rx(A, 20000 + i, t, "", ""); meshMsgsSave(); most = std::max(most, sim::files[F].size()); }
      check(most == (size_t)MESH_LOG_MAX * R && sim::files[F].size() < 80 * R, "v5.63: the file never exceeds 200 records; then it is rewritten with the current list"); reload();
      check(meshMsgCount == MESH_MSGS && !strcmp(meshMsgs[MESH_MSGS - 1].text, "m229") && !strcmp(meshMsgs[0].text, "m190"), "(the newest 40 come back in order)"); }

    // moving over from the 5.62 file
    { MeshStoreHead h = {MESH_STORE_MAGIC, 2, (uint16_t)sizeof(MeshMsgV2), (uint16_t)sizeof(MeshNode), 2, 1, 0}; MeshMsgV2 o[2]; memset(o, 0, sizeof o); o[0].from = A; o[0].to = ALL; o[0].id = 1; o[0].unixTime = 1788000000u; strcpy(o[0].text, "old one"); strcpy(o[0].chan, "TA_Mesh"); o[1] = o[0]; o[1].id = 2; strcpy(o[1].text, "old two"); o[1].state = MESH_ACK_OK;
      MeshNode nd; memset(&nd, 0, sizeof nd); nd.id = A; strcpy(nd.shortName, "OLDN"); nd.battery = -1; uint32_t c = hamCrc32Init(); c = hamCrc32Step(c, &h, sizeof h); c = hamCrc32Step(c, o, sizeof o); c = hamCrc32Step(c, &nd, sizeof nd); c = hamCrc32Final(c);
      const std::string v2 = std::string((const char*)&h, sizeof h) + std::string((const char*)o, sizeof o) + std::string((const char*)&nd, sizeof nd) + std::string((const char*)&c, 4);
      sim::files.erase(F); sim::files["/mesh.dat"] = v2; reload(); check(sizeof(MeshMsgV2) == 156 && meshMsgCount == 2 && !strcmp(meshMsgs[1].text, "old two") && meshMsgs[1].state == MESH_ACK_OK && meshMsgs[0].hops == -1 && meshNodeCount == 1 && !strcmp(meshNodes[0].shortName, "OLDN"), "v5.63: messages and nodes of the 5.62 file are read");
      reload(); check(meshMsgCount == 2 && sim::files["/mesh.dat"] == v2, "(a restart before the first save loses nothing)");
      const size_t tot = sim::fsTotal; (void)tot; check(meshNodesSave() && sim::files[F].size() == 2 * R && sim::files["/mesh.dat"].size() < v2.size(), "v5.63: the messages are written to their own file before the old one is replaced");
      reload(); check(meshMsgCount == 2 && meshNodeCount == 1 && !meshMigrate, "(both load from the new files)");
      sim::files["/mesh.dat"] = v2; reload(); check(meshMsgCount == 2, "(old file and new file together: no message twice)"); }
    if (saveMsg.empty()) sim::files.erase(F); else sim::files[F] = saveMsg; if (saveNode.empty()) sim::files.erase("/mesh.dat"); else sim::files["/mesh.dat"] = saveNode;
    reload(); meshStoreDirty = meshNodesDirty = false; meshUnread = 0; meshPage = 0; setMode(MODE_HOME); showScreen(SCR_HOME); run(300);
  }
  { // ---- v5.65: talking through the radio on the C6 (channel, push to talk, microphone; 58_yardimci_telsiz.ino + c6_core.h)
    printf("== 5.65 radio\n");
    static C6Core c6; static std::string toS3, fromS3; static bool c6Alive, relay; static int relayCh, keyed, dropTx; static std::vector<int16_t> air; static uint32_t airT0, micT; static int queued; static double ph; static double micAmp; static bool micDead, noOut; noOut = false;
    c6Alive = true; relay = false; relayCh = 0; keyed = dropTx = 0; air.clear(); airT0 = millis(); ph = 0; micAmp = 3000; micDead = false; micT = millis(); queued = 0;
    Serial2.in = &toS3; Serial2.out = &fromS3; toS3.clear(); fromS3.clear(); const uint32_t fwSize0 = hkFwSize; hkFwSize = 0; const uint8_t vol0 = sndVol, stride0 = micStride; sndVol = 4; micStride = 2;
    auto boot = [&]() { c6 = C6Core(); c6.fwVersion = "0.6.1"; c6.boardName = "ESP32-C6-DevKitC-1"; c6.write = [](const uint8_t* d, size_t n, void*) { toS3.append((const char*)d, n); };
      c6.micStart = [](void*) { return true; }; c6.micStop = [](void*) {}; c6.micRead = [](int16_t*, int, void*) { return 0; };
      c6.radioSet = [](uint8_t ch, bool on, void*) { if (on && !relay) { keyed++; airT0 = millis(); queued = 0; air.clear(); } if (on && noOut) { relay = false; return false; } relay = on; relayCh = ch; return true; };
      c6.txWrite = [](const int16_t* s, int n, void*) { const uint32_t now = millis(); const int played = (int)(now - airT0) * 16; airT0 = now; queued = std::max(0, queued - played); n = std::min(n, 640 - queued); queued += n; for (int i = 0; i < n; i++) air.push_back(s[i]); return n; }; c6.begin(millis()); };
    boot();
    auto pump = [&](int ms) { for (int t = 0; t < ms; t += 20) { run(20); audioTail = audioHead;
        { const uint32_t dt = std::min<uint32_t>(millis() - micT, 60); micT = millis(); if (rdTxOn && micOn && !micDead) { static int16_t s[960]; const int m = (int)dt * 16; for (int i = 0; i < m; i++) { s[i] = (int16_t)(500 + micAmp * sin(ph)); ph += 2 * M_PI * 700 / 16000; } rdMicFeed(s, m); } }
        if (c6Alive) { if (dropTx > 0 && fromS3.size() > 300) { dropTx--; fromS3.clear(); } for (size_t i = 0; i < fromS3.size(); i++) c6.onByte((uint8_t)fromS3[i], millis()); c6.tick(millis()); } fromS3.clear(); } };
    auto down = [&](int x, int y) { sim::touchX = x; sim::touchY = y; sim::touchDown = true; }; auto up = [&]() { sim::touchDown = false; };
    auto press = [&](int x, int y) { down(x, y); pump(60); up(); pump(120); };
    auto ptt = [&]() { down(240, RD_PTT_Y + 80); };
    setMode(MODE_HOME); run(300); rdCh = 1; rdChAck = 0; showScreen(SCR_HELPER); press(HKB_ONOFF_X + 50, MB_Y + 30); pump(3000);
    check(hkState == HK_ONLINE && (hkFeatures & lk::FEAT_RADIO_TX) && !relay && rdChAck == 1, "C6 0.6.0 announces the radio; the channel is confirmed as soon as the boards are linked, nothing is transmitted"); shot("340_c6_board_radio");
    showScreen(SCR_HOME); press(homeTileX(HT_RADIO) + 70, homeTileY(HT_RADIO) + 50); check(screen == SCR_RADIO, "HOME > RADIO opens the page"); pump(3500); check(htDir == HT_LISTEN && c6.micOn, "the page listens to the radio by itself"); shot("341_radio");
    // channel
    { press(RD_X + RD_W - 30, RD_CH_Y + 30); press(RD_X + RD_W - 30, RD_CH_Y + 30); pump(600); check(rdCh == 3 && rdChAck == 3 && relayCh == 3 && !relay, "> twice: channel 3, set and confirmed by the C6"); for (int i = 0; i < 3; i++) press(RD_X + 30, RD_CH_Y + 30); pump(600); check(rdCh == 16 && relayCh == 16, "< wraps from 1 to 16"); }
    // push to talk
    { keyed = 0; ptt(); pump(100); check(rdTxOn && relay && keyed == 1 && relayCh == 16 && htDir == HT_IDLE && !c6.micOn, "holding the button keys the radio at once and stops listening"); pump(2900); check(rdTxOn && relay && rdLeftMs < 7300 && rdLeftMs > 6500 && !sndBegin(), "held for 3 s: still transmitting, the time left counts down, no other sound can start"); shot("342_radio_tx");
      check(htFlashQuiet(), "no flash writes while transmitting"); up(); pump(500); int pk = 0, zc = 0; for (size_t i = 1; i < air.size(); i++) { pk = std::max(pk, abs((int)air[i])); if (i > 8000 && i < 40000 && air[i - 1] < 0 && air[i] >= 0) zc++; }
      printf("  air: %zu samples, peak %d, %d cycles in 2 s, lost %u, under %u\n", air.size(), pk, zc, (unsigned)c6.txLost, (unsigned)c6.txUnder);
      check(!rdTxOn && !relay && c6.ptt == 0 && !micOn, "releasing it lets the transmitter go within half a second"); check(!strncmp(rdNote, "microphone sent, loudest ", 25) && atoi(rdNote + 25) >= 8 && atoi(rdNote + 25) <= 10, "5.65.2: afterwards the page tells how loud the microphone was"); shot("347_radio_note"); check(pk >= 11000 && pk <= 12100 && zc >= 1398 && zc <= 1402 && c6.txLost == 0 && c6.txUnder == 0, "the voice reaches the radio input: 700 Hz stays 700 Hz, level brought to the chosen value, nothing lost, no dropout");
      pump(3500); check(htDir == HT_LISTEN && c6.micOn, "listening starts again by itself"); }
    // time limit
    { ptt(); pump(20); const uint32_t t0 = millis(); while (millis() - t0 < 9700) pump(20); check(relay, "9.7 s: still on"); pump(500); check(!relay && !rdTxOn && !strcmp(rdNote, "10 s limit reached"), "10 s: the C6 lets go and the page says why"); shot("343_radio_limit"); pump(3000); check(!relay && !rdTxOn, "still holding the button does not key it again"); up(); pump(200); ptt(); pump(300); check(relay, "a new press does"); up(); pump(500); check(!relay, "(released)"); }
    // sliding off, leaving the page, BOOT
    { ptt(); pump(500); sim::touchY = MB_Y + 30; pump(500); check(!relay && !rdTxOn && screen == SCR_RADIO, "sliding off the button stops it, and BACK is not pressed by that"); up(); pump(200); ptt(); pump(400); check(relay, "(on)"); showScreen(SCR_HOME); pump(500); check(!relay && !rdTxOn, "another page opens: it stops"); up(); showScreen(SCR_RADIO); pump(300); }
    // rules kept by the C6 when this board fails
    { ptt(); pump(500); check(relay, "(on)"); for (int t = 0; t < 700; t += 20) { sim::us += 20000; c6.tick(millis()); } check(!relay && c6.txWhy == lk::TXW_NO_AUDIO, "the display board freezes: the C6 lets go after half a second without audio"); up(); pump(1500); }
    { ptt(); pump(400); check(relay, "(on)"); micDead = true; pump(1000); check(!relay && !rdTxOn, "the microphone stops delivering: the same rule, and the page follows"); up(); pump(500); ptt(); pump(1000); check(!relay && !rdTxOn && !strcmp(rdNote, "no sound came from the microphone"), "5.65.2: a microphone that never starts is named on the page"); micDead = false; up(); pump(500); }
    { auto part = [&](C6Core& c, uint32_t n, uint32_t now) { uint8_t p[180], pcm[160] = {0}; lk::Writer w(p, sizeof p); w.u32(lk::AUD_COUNTER, n * 80); w.put(lk::AUD_PCM, pcm, 160); w.u8(lk::AUD_PTT, 1); lk::Frame f; f.type = lk::T_STREAM; f.module = lk::M_RADIO; f.msg = lk::RADIO_AUDIO_TX; f.seq = (uint8_t)n; f.payload = p; f.len = w.len; c.handle(f, now); };
      static C6Core d; auto fresh = [&]() { d = C6Core(); d.radioSet = c6.radioSet; d.txWrite = c6.txWrite; d.begin(1000); d.linked = true; d.lastReqMs = 1000; relay = false; };
      uint32_t t = 1000, n = 0, off = 0; fresh(); for (; t < 6000 && !off; t += 5) { part(d, n++, t); d.tick(t); if (t > 1100 && !relay) off = t; } check(off >= 3000 && off <= 3010 && d.txWhy == lk::TXW_LINK, "audio flows but the display board sends no pulse for 2 s: the C6 lets go"); part(d, n++, t); check(!relay, "and it is not keyed again without a pulse");
      fresh(); t = 1000; n = 0; off = 0; int again = 0; for (; t < 25000; t += 5) { d.lastReqMs = t; part(d, n++, t); d.tick(t); if (!off && t > 1100 && !relay) off = t; if (off && relay) again++; } check(off >= 11000 && off <= 11010 && again == 0 && d.txWhy == lk::TXW_TIMEOUT, "an S3 that never releases gets exactly 10 s, once"); t += 600; d.lastReqMs = t; part(d, n++, t); check(relay, "after a real pause it may transmit again");
      d.updating = true; d.tick(t + 5); check(!relay && d.txWhy == lk::TXW_UPDATE, "an update stops it"); d.updating = false;
      fresh(); d.linked = false; part(d, 0, 1000); check(!relay, "no handshake: no transmission"); d.linked = true; d.updating = true; part(d, 1, 1000); check(!relay, "none during an update either"); d.updating = false; part(d, 2, 1000); check(relay, "(on)");
      { uint8_t p[4]; lk::Writer w(p, sizeof p); w.u8(lk::RCH_CHANNEL, 9); lk::Frame f; f.type = lk::T_REQUEST; f.module = lk::M_RADIO; f.msg = lk::RADIO_CHANNEL; f.seq = 77; f.payload = p; f.len = w.len; d.handle(f, 1010); check(d.radioCh == 1 && relayCh == 1 && relay, "the channel cannot change while transmitting"); part(d, 3, 1015); d.txOff(0, 1020); f.seq = 78; d.handle(f, 1030); check(d.radioCh == 9 && relayCh == 9 && !relay, "afterwards it can"); p[2] = 17; f.seq = 79; d.handle(f, 1040); check(d.radioCh == 9, "17 is refused"); }
      check(d.micBegin(5, 1050) == 2, "(no input in this one)"); relay = false; }
    // the C6 restarts: back on channel 1 until it is told
    { check(rdChAck == 16, "(channel 16)"); boot(); relayCh = 1; pump(6000); check(hkState == HK_ONLINE && rdChAck == 16 && relayCh == 16, "after a restart of the C6 the channel is sent again"); c6Alive = false; toS3.clear(); pump(5000); ptt(); pump(100); check(!rdTxOn && !strcmp(rdNote, "the C6 is not linked"), "no link: no transmission, the page explains"); shot("344_radio_nolink"); up(); c6Alive = true; pump(6000); }
    { const uint32_t f0 = hkFeatures; hkFeatures &= ~lk::FEAT_RADIO_TX; ptt(); pump(100); check(!rdTxOn && !strcmp(rdNote, "update the C6 first (C6 BOARD)"), "an older C6: update it first"); up(); hkFeatures = f0; pump(200); }
    { micStride = 0; ptt(); pump(60); check(!rdTxOn && !strcmp(rdNote, "microphone is starting, try again"), "microphone not measured yet: asks to try again"); up(); micStride = 2; pump(300); }
    { const uint32_t z0 = hkFwSize; static std::string seen; seen.clear(); hkFwSize = 4096; const char* v0 = hkFwVer; hkFwVer = "9.9.9"; const bool d = hkFwDiffers(); rdNote[0] = 0; LGFX_EVBoard::textHook = [](LGFX_Sprite*, const char* t, int, int) { seen += t; seen += '|'; }; drawRadioBody(); LGFX_EVBoard::textHook = nullptr; hkFwSize = z0; hkFwVer = v0; check(d == (seen.find("C6 update waiting (C6 BOARD)") != std::string::npos) && d, "5.65.3: a waiting C6 update is named on the RADIO page"); }
    // tone, level, stored settings
    { press(RDB_TONE_X + 60, MB_Y + 30); check(rdTone, "TEST TONE on"); press(RD_X + 30, RD_LV_Y + 30); check(rdLevel == 4, "- lowers the level"); ptt(); pump(2000); shot("345_radio_tone"); up(); pump(500); int pk = 0, zc = 0; for (size_t i = 1; i < air.size(); i++) { pk = std::max(pk, abs((int)air[i])); if (i > 8000 && i < 24000 && air[i - 1] < 0 && air[i] >= 0) zc++; } { int lo = 0, hi = 0, flips = 0, last = -1; for (size_t b = 800; b + 1440 <= air.size(); b += 1440) { int c = 0; for (size_t i = b + 1; i < b + 1440; i++) if (air[i - 1] < 0 && air[i] >= 0) c++; const int k = c >= 70 && c <= 74 ? 0 : c >= 115 && c <= 119 ? 1 : 2; if (k == 0) lo++; else if (k == 1) hi++; if (last >= 0 && k != last) flips++; last = k; }
        printf("  warble: %d low, %d high, %d changes, peak %d, %d cycles\n", lo, hi, flips, pk, zc); check(!relay && lo >= 9 && hi >= 9 && flips >= 18 && pk >= 9500 && pk <= 9600, "5.65.3: the test tone warbles between 800 and 1300 Hz every 90 ms, at that level, only while the button is held"); } check(!strcmp(rdNote, "the test tone was sent"), "5.65.2: and says it was the tone"); press(RDB_TONE_X + 60, MB_Y + 30); check(!rdTone, "TEST TONE off"); micAmp = 0; ptt(); pump(1500); up(); pump(500); { int m = 0; for (int16_t v : air) m = std::max(m, abs((int)v)); check(!relay && m < 100, "5.65.2: after the tone the microphone is sent, nothing of the tone is left"); } micAmp = 3000;
      press(RDB_TONE_X + 60, MB_Y + 30); showScreen(SCR_HOME); pump(200); showScreen(SCR_RADIO); pump(300); check(!rdTone, "5.65.2: leaving the page switches the tone off"); noOut = true; ptt(); pump(300); check(!relay && c6.ptt == 0, "5.65.2: no audio output on the C6: the transmitter is not keyed"); pump(1000); check(!rdTxOn && !strcmp(rdNote, "the C6 did not transmit"), "and the page says so"); up(); noOut = false; pump(300); }
    { langNext(); showScreen(SCR_RADIO); pump(300); shot("346_radio_tr"); langNext(); showScreen(SCR_RADIO); pump(300); press(RDB_LIS_X + 60, MB_Y + 30); check(!rdListen && htDir == HT_IDLE, "LISTEN off"); press(RDB_LIS_X + 60, MB_Y + 30); pump(200); check(htDir == HT_LISTEN, "LISTEN on"); }
    // v5.68: the memory keyer sends straight into the radio (RADIO > KEYER)
    { const uint8_t lv0 = rdLevel, wpm0 = kyWpm; const uint8_t cu0 = kyCustom; rdLevel = 5; kyWpm = 20; sndVol = 0; keyed = 0; press(RDB_KEY_X + 40, MB_Y + 30); check(screen == SCR_RADIO_KEYER && kyRadio && !relay, "v5.68: RADIO > KEYER opens the keyer page, nothing is sent yet"); pump(300); shot("380_radio_keyer");
      kySetText(0, "PARIS"); kyView = 0; const uint32_t h0 = audioHead; press(KY_X + 100, KY_Y0 + 20); check(rdKeyOn() && kyState == KY_CW && relay && keyed == 1 && htDir == HT_IDLE && c6.txMaxMs == 30000, "v5.68: one tap keys the radio (also with the sound off), the C6 allows 30 s"); shot("381_radio_keyer_tx"); pump(4000);
      int pk = 0, first = -1, last = 0, on = 0; for (size_t i = 0; i < air.size(); i++) { const int v = abs((int)air[i]); pk = std::max(pk, v); if (v > 600) { if (first < 0) first = (int)i; last = (int)i; } } for (size_t i = 0; i + 80 <= air.size(); i += 80) { int m = 0; for (int k = 0; k < 80; k++) m = std::max(m, abs((int)air[i + k])); if (m > 6000) on++; }
      printf("  keyer on air: %zu samples, tone from %d to %d, peak %d, %d ms of tone, lost %u, under %u\n", air.size(), first, last, pk, on * 5, (unsigned)c6.txLost, (unsigned)c6.txUnder);
      check(!relay && !rdTxOn && kyState == KY_IDLE && !strcmp(kyNote, "SENT") && c6.txWhy == lk::TXW_NONE, "v5.68: the message ends, the transmitter is released by itself");
      check(pk >= 11800 && pk <= 12000 && first >= 5500 && first <= 5900 && abs(last - first - 43 * 960) < 200 && abs(on * 5 - 22 * 60) <= 60 && c6.txLost == 0 && c6.txUnder == 0, "v5.68: PARIS at 20 WPM arrives complete: 43 units with 22 units of tone, at the MIC LEVEL amplitude, 0.35 s after keying, nothing lost"); check(audioHead == h0, "v5.68: nothing of it comes out of the speaker"); sndVol = 4;
      kySetText(0, ""); snprintf(cfgCall, sizeof cfgCall, "TA1TST"); press(KY_X + 100, KY_Y0 + 20); pump(11500); check(relay && rdKeyOn(), "v5.68: a CQ longer than 10 s goes on"); pump(4500); check(!relay && !strcmp(kyNote, "SENT"), "(and is sent completely)");
      press(KY_X + 100, KY_Y0 + 20); pump(1000); check(relay, "(sending)"); press(KY_X + 100, KY_Y0 + 3 * KY_DY + 20); pump(400); check(!relay && !rdTxOn && !strcmp(kyNote, "STOPPED"), "v5.68: a tap on any memory stops it");
      press(KY_X + 100, KY_Y0 + 20); pump(500); press(KYB_BACK_X + 40, MB_Y + 30); pump(400); check(!relay && !rdTxOn && screen == SCR_RADIO, "v5.68: BACK stops it and returns to RADIO"); showScreen(SCR_RADIO_KEYER); pump(500); press(KY_X + 100, KY_Y0 + 20); pump(500); check(relay, "(sending)"); showScreen(SCR_HOME); pump(500); check(!relay && !rdTxOn && kyState == KY_IDLE, "v5.68: leaving the page any other way stops it too"); showScreen(SCR_RADIO_KEYER); pump(500);
      kyWpm = 5; keyed = 0; press(KY_X + 100, KY_Y0 + 20); check(!relay && keyed == 0 && !strncmp(kyNote, "M1 IS TOO LONG: ", 16), "v5.68: a message that does not fit into 30 s is refused before anything is sent"); shot("382_radio_keyer_long"); kyWpm = 20;
      { const uint32_t f0 = hkFeatures; hkFeatures &= ~lk::FEAT_RADIO_KEYER; press(KY_X + 100, KY_Y0 + 20); check(keyed == 0 && !strcmp(kyNote, "update the C6 first (C6 BOARD)"), "v5.68: an older C6 has to be updated first"); hkFeatures = f0; }
      { press(KY_X + 100, KY_Y0 + 20); pump(500); check(relay, "(on)"); for (int t = 0; t < 700; t += 20) { sim::us += 20000; c6.tick(millis()); } check(!relay && c6.txWhy == lk::TXW_NO_AUDIO, "v5.68: the display board freezes: the C6 lets go"); pump(600); check(!rdTxOn && kyState == KY_IDLE && !strcmp(kyNote, "stopped: audio was interrupted"), "(and the page says why)"); }
      { kyView = 1; const uint32_t v0 = kyVoiceLen[1]; std::string pcm(16000, '\200'); for (int i = 0; i < 16000; i++) pcm[i] = (char)(128 + (int)(40 * sin(i * 2 * M_PI * 1000 / 16000))); sim::files["/key2.pcm"] = pcm; kyScanVoices(); drawKeyer(); pump(1000); press(KY_X + 100, KY_Y0 + KY_DY + 20); check(relay && kyState == KY_VOICE, "v5.68: a voice recording is sent the same way"); pump(1800); int m = 0, zc = 0; for (size_t i = 1; i < air.size(); i++) { m = std::max(m, abs((int)air[i])); if (air[i - 1] < 0 && air[i] >= 0) zc++; }
        check(!relay && m >= 11500 && m <= 12000 && zc >= 995 && zc <= 1001 && !strcmp(kyNote, "SENT"), "v5.68: complete, a quiet recording is raised to the same level"); sim::files.erase("/key2.pcm"); kyScanVoices(); (void)v0; kyView = 0; }
      pump(1500); check(htDir == HT_LISTEN && screen == SCR_RADIO_KEYER, "v5.68: the answer is heard on the same page"); press(KY_X + KY_W - 20, KY_Y0 + 20); check(screen == SCR_KEYBOARD, "(EDIT)"); keyerKeyboardDone(false); check(screen == SCR_RADIO_KEYER, "v5.68: EDIT returns to the radio's keyer");
      langNext(); showScreen(SCR_RADIO_KEYER); pump(200); shot("383_radio_keyer_tr"); langNext(); showScreen(SCR_KEYER); check(!kyRadio, "(the page under TOOLS)"); press(KY_X + 100, KY_Y0 + 3 * KY_DY + 20); check(kyState == KY_CW && !rdTxOn && !relay, "v5.68: TOOLS > KEYER still plays through the speaker, the radio is not touched"); press(KYB_BACK_X + 40, MB_Y + 30); check(screen == SCR_HAM_TOOLS && kyState == KY_IDLE, "(and goes back to TOOLS)");
      kyCustom = cu0; kyWpm = wpm0; rdLevel = lv0; showScreen(SCR_RADIO); pump(300); }
    // the C6 alone: 30 s for the keyer, and no way to stretch a voice transmission with it
    { static C6Core d; auto part = [&](uint32_t n, uint32_t now, int flag) { uint8_t p[180], pcm[160] = {0}; lk::Writer w(p, sizeof p); w.u32(lk::AUD_COUNTER, n * 80); w.put(lk::AUD_PCM, pcm, 160); w.u8(lk::AUD_PTT, flag); lk::Frame f; f.type = lk::T_STREAM; f.module = lk::M_RADIO; f.msg = lk::RADIO_AUDIO_TX; f.seq = (uint8_t)n; f.payload = p; f.len = w.len; d.lastReqMs = now; d.handle(f, now); };
      auto runFlags = [&](int a, int b) { d = C6Core(); d.radioSet = c6.radioSet; d.txWrite = c6.txWrite; d.begin(1000); d.linked = true; relay = false; uint32_t n = 0, off = 0; for (uint32_t t = 1000; t < 45000 && !off; t += 5) { part(n++, t, t < 3000 ? a : b); d.tick(t); if (t > 1100 && !relay) off = t - 1000; } return off; };
      const uint32_t k = runFlags(2, 2), v = runFlags(1, 2), m = runFlags(2, 1); check(k >= 30000 && k <= 30010, "v5.68: the C6 cuts the keyer at exactly 30 s"); check(v >= 10000 && v <= 10010 && m >= 10000 && m <= 10010, "v5.68: a transmission with any microphone part in it keeps the 10 s limit"); relay = false; }
    // channel list
    { rdNote[0] = 0; press(240, RD_CH_Y + 30); check(screen == SCR_RADIO_CHANS && rdChPage == 1, "v5.68: a tap on the channel opens the list at the current channel"); press(RDC_PREV_X + 40, MB_Y + 30); check(rdChPage == 0, "(first page)"); press(RD_X + RD_W - 20, RDC_Y0 + 2 * RDC_DY + 16); check(screen == SCR_KEYBOARD && kbPurpose == KB_RADIO_NAME, "v5.68: EDIT asks for the name"); snprintf(kbText, sizeof kbText, "AMASYA R2"); shot("384_radio_chan_kb"); radioKeyboardDone(true); check(kbPurpose == KB_RADIO_FREQ && screen == SCR_KEYBOARD, "(then the frequency)");
      snprintf(kbText, sizeof kbText, "abc"); radioKeyboardDone(true); check(screen == SCR_KEYBOARD && rdChans[2].hz == 0, "v5.68: nonsense is refused"); snprintf(kbText, sizeof kbText, "145,75"); radioKeyboardDone(true); check(screen == SCR_RADIO_CHANS && rdChans[2].hz == 145750000 && !strcmp(rdChans[2].name, "AMASYA R2"), "v5.68: name and frequency are kept (comma or point)");
      { char f[16]; rdFreqText(446006250, f, sizeof f); check(!strcmp(f, "446.00625"), "(PMR channels keep all digits)"); rdFreqText(145750000, f, sizeof f); check(!strcmp(f, "145.750"), "(three decimals at least)"); }
      snprintf(rdChans[0].name, 16, "SIMPLEX"); rdChans[0].hz = 145500000; snprintf(rdChans[6].name, 16, "PMR 1"); rdChans[6].hz = 446006250; rdChans[4].hz = 439287500; drawRadioChans(); pump(100); shot("385_radio_chans"); check(relayCh != 3 || rdCh != 3, "(another channel until now)"); pump(500); press(RD_X + 100, RDC_Y0 + 2 * RDC_DY + 16); check(screen == SCR_RADIO && rdCh == 3, "v5.68: a tap selects the channel and returns"); pump(3500); check(rdChAck == 3 && relayCh == 3 && !relay, "(the C6 has switched)"); shot("386_radio_named");
      { RdChan keep[16]; memcpy(keep, rdChans, sizeof keep); rdChansDirty = rdDirty = true; rdSave(); memset(rdChans, 0, sizeof keep); rdLoad(); check(!memcmp(keep, rdChans, sizeof keep) && rdCh == 3, "v5.68: the list survives a restart"); }
      langNext(); showScreen(SCR_RADIO_CHANS); pump(100); shot("387_radio_chans_tr"); showScreen(SCR_RADIO); pump(600); shot("388_radio_named_tr"); langNext(); showScreen(SCR_RADIO); snprintf(rdChans[6].name, 16, "WWWWWWWWWWWWWW"); rdCh = 7; pump(600); shot("389_radio_longname"); rdCh = 16; rdDirty = true; pump(600); }
    // speaker threshold
    { check(htGateMv == 20, "v5.68: the threshold starts at the old fixed value"); press(RD_X + RD_W - 30, RD_GT_Y + 30); check(htGateMv == 22, "+ raises it"); for (int i = 0; i < 30; i++) press(RD_X + 30, RD_GT_Y + 30); check(htGateMv == HT_GATE_MV_MIN, "- lowers it, never below 2 mV"); for (int i = 0; i < 40; i++) press(RD_X + RD_W - 30, RD_GT_Y + 30); check(htGateMv == HT_GATE_MV_MAX, "never above 150 mV"); int back = 0; while (htGateMv != 20 && back++ < 40) press(RD_X + 30, RD_GT_Y + 30); check(htGateMv == 20, "(the steps meet 20 again)"); rdSave(); check(sim::nvs["airradar/rdgt"] == "20", "v5.68: it is stored");
      if (htDir != HT_IDLE) htStop("stopped"); auto opens = [&](int mv, int thr) { htGateMv = (uint8_t)thr; htGateReset(); int16_t b[80]; double ph = 0; for (int p = 0; p < 100; p++) { for (int i = 0; i < 80; i++) { b[i] = (int16_t)(mv * 32768 / 1650.0 * M_SQRT2 * sin(ph)); ph += 2 * M_PI * 1000 / 16000; } htGateRun(b, 80); } return (bool)htGateOpen; };
      check(!opens(11, 20) && opens(22, 20) && opens(11, 10) && !opens(22, 26) && !opens(140, 150) && opens(160, 150), "v5.68: the speaker opens above the chosen level and stays shut below it");
      { htGateMv = 150; htGateReset(); int16_t b[80]; double ph = 0; bool wide = false, shut = false; auto feed = [&](int mv, int parts) { for (int p = 0; p < parts; p++) { for (int i = 0; i < 80; i++) { b[i] = (int16_t)(mv * 32768 / 1650.0 * M_SQRT2 * sin(ph)); ph += 2 * M_PI * 1000 / 16000; } htGateRun(b, 80); } }; feed(100, 40); wide = !htGateOpen; htGateMv = 20; feed(100, 4); wide &= htGateOpen; htGateMv = 150; feed(100, 200); shut = !htGateOpen; htGateMv = 20; feed(5, 200); check(wide && shut && !htGateOpen, "v5.68: a change while listening acts at once and leaves no error in the running sum"); }
      htGateMv = HT_GATE_MV; showScreen(SCR_RADIO); pump(3500); }
    press(RDB_BACK_X + 60, MB_Y + 30); pump(300); check(screen == SCR_HOME && htDir == HT_IDLE && sim::nvs["airradar/rdch"] == "16" && sim::nvs["airradar/rdlv"] == "4", "BACK: listening ends, channel and level are stored"); check(!relay, "(nothing on the air)");
    showScreen(SCR_HELPER); press(HKB_ONOFF_X + 50, MB_Y + 30); hkFwSize = fwSize0; sndVol = vol0; micStride = stride0; Serial2.in = nullptr; Serial2.out = nullptr; setMode(MODE_HOME); run(300);
  }

  { // ---- v5.66: what the radio receives is recorded, listed and played back (58_yardimci_telsiz_kayit.ino)
    printf("== 5.66 radio log\n");
    static C6Core c6; static std::string toS3, fromS3; static double micAmp, micPh; static uint32_t micLast, micOwed; micAmp = 309; micPh = 0; micLast = millis(); micOwed = 0;
    Serial2.in = &toS3; Serial2.out = &fromS3; toS3.clear(); fromS3.clear(); const uint32_t fwSize0 = hkFwSize; hkFwSize = 0; const uint8_t vol0 = sndVol, stride0 = micStride; sndVol = 4; micStride = 2; sim::files.erase("/rlog.dat");
    c6 = C6Core(); c6.fwVersion = "0.6.1"; c6.boardName = "ESP32-C6-DevKitC-1"; c6.write = [](const uint8_t* d, size_t n, void*) { toS3.append((const char*)d, n); };
    c6.micStart = [](void*) { micLast = millis(); micOwed = 0; return true; }; c6.micStop = [](void*) {}; c6.radioSet = [](uint8_t, bool, void*) { return true; }; c6.txWrite = [](const int16_t*, int n, void*) { return n; };
    c6.micRead = [](int16_t* out, int maxN, void*) { const uint32_t now = millis(); micOwed += (now - micLast) * 16; micLast = now; int n = 0; while (n < maxN && micOwed > 0) { out[n++] = (int16_t)(micAmp * sin(micPh)); micPh += 2 * M_PI * 1000 / 16000; micOwed--; } return n; };
    c6.begin(millis());
    static std::vector<int16_t> spk; spk.clear();
    auto pump = [&](int ms) { for (int t = 0; t < ms; t += 20) { const uint32_t h0 = audioHead, m0 = millis(); run(20); if (rlPlaying) for (uint32_t i = h0; i != audioHead; i++) spk.push_back(audioRing[i & (AUDIO_RING - 1)]); audioTail = audioTail + std::min<uint32_t>(audioHead - audioTail, (millis() - m0) * 16);      /* the speaker plays in real time */ for (size_t i = 0; i < fromS3.size(); i++) c6.onByte((uint8_t)fromS3[i], millis()); c6.tick(millis()); fromS3.clear(); } };
    auto press = [&](int x, int y) { sim::touchX = x; sim::touchY = y; sim::touchDown = true; pump(60); sim::touchDown = false; pump(120); };
    auto talk = [&](int ms, int quiet) { micAmp = 4000; pump(ms); micAmp = 309; pump(quiet); };
    auto row = [&](int i) { press(200, RLG_Y0 + i * RLG_DY + 20); };
    // the codec and the 16 > 8 kHz filter
    { int worst = 0; for (int v = -32000; v <= 32000; v += 7) { const int e = abs(rlDecode(rlEncode(v)) - v); worst = std::max(worst, e * 1000 / (abs(v) + 132)); } check(worst <= 33 && rlDecode(rlEncode(0)) == 0 && rlEncode(0) == 0xFF && rlEncode(-32768) == 0x00 && rlEncode(32767) == 0x80, "mu-law: standard codes, at most 3 % off"); }
    setMode(MODE_HOME); run(300); rlN = 0; rlLoaded = false; rlDirty = false; showScreen(SCR_HELPER); press(HKB_ONOFF_X + 50, MB_Y + 30); pump(3000); const uint8_t ch0 = rdCh; rdCh = 7; showScreen(SCR_RADIO); pump(3500);
    check(screen == SCR_RADIO && htDir == HT_LISTEN && rlBuf != nullptr && rlCap == RLG_CAP_BIG && !rlRec && rlN == 0, "listening starts: room for 262 s, an 11 mV tone alone is not recorded"); shot("350_radio_with_log");
    press(RDB_LOG_X + 50, MB_Y + 30); pump(300); check(screen == SCR_RADIO_LOG && htDir == HT_LISTEN && c6.micOn, "RADIO > LOG opens the list, listening goes on"); shot("351_radio_log_empty");
    // one conversation with a pause in it
    const uint32_t m0 = millis(); talk(3000, 1500); check(rlRec && rlN == 0, "a pause of 1.5 s does not end a conversation"); micAmp = 4000; pump(2000); const int spoke = (int)(millis() - m0) / 100; shot("352_radio_log_recording"); micAmp = 309; pump(3500);
    printf("  row: %u ds (spoken %d), len %u, ch %u\n", rlRow[0].ds, spoke, (unsigned)rlLen[0], rlRow[0].ch);
    check(!rlRec && rlN == 1 && abs((int)rlRow[0].ds - spoke) <= 1 && rlRow[0].ch == 7 && abs((int)(rlRow[0].unix - ((uint32_t)sim_time(nullptr) - (millis() - m0) / 1000))) <= 1 && rlHasAudio(0), "one row: start time, channel 7, the time spoken; the silence at the end is cut off");
    check(htFlashQuiet() && !sim::files.count("/rlog.dat"), "nothing is written to flash while listening");
    talk(60, 3500); check(rlN == 1 && !rlRec, "a 60 ms click is not a conversation");
    talk(1500, 3500); check(rlN == 2 && rlRow[0].ds >= 14 && rlRow[0].ds <= 20 && rlRow[1].ds >= 64, "the next one goes on top");
    // playing
    { spk.clear(); row(1); check(rlPlaying && rlPlayRow == 1, "a tap plays it"); pump(1000); shot("353_radio_log_playing"); micAmp = 4000; const uint32_t f0 = htRx.frames; pump(900); check(rlRec && htRx.frames > f0 && rlPlaying, "a call that comes in meanwhile is recorded, not mixed in"); micAmp = 309; pump(6000);
      int pk = 0, zc = 0; for (size_t i = 8001; i < 40000 && i < spk.size(); i++) { pk = std::max(pk, abs((int)spk[i])); if (spk[i - 1] < 0 && spk[i] >= 0) zc++; } printf("  played %zu samples, peak %d, %d cycles\n", spk.size(), pk, zc);
      check(!rlPlaying && spk.size() >= rlLen[2] * 2 - 400 && spk.size() <= rlLen[2] * 2 + 400 && pk >= 3800 && pk <= 4200 && zc >= 1990 && zc <= 2002, "the whole recording comes out of the speaker at the same pitch and level, then it stops by itself"); check(rlN == 3 && rlRow[0].ds >= 8 && rlRow[0].ds <= 13, "and the call is in the list"); }
    { row(2); pump(300); check(rlPlaying, "(playing)"); row(2); check(!rlPlaying, "a second tap stops it"); row(2); pump(200); press(RLB_BACK_X + 50, MB_Y + 30); check(!rlPlaying && screen == SCR_RADIO && htDir == HT_LISTEN, "BACK stops it too and returns to RADIO"); const uint32_t h0 = audioHead; micAmp = 4000; pump(500); check(audioHead - h0 > 6000, "the radio is heard live again"); micAmp = 309; pump(3500); }
    { press(RDB_LOG_X + 50, MB_Y + 30); sndVol = 0; row(0); check(!rlPlaying && !strcmp(rlNote, "SOUND IS OFF (SETTINGS > SOUND)"), "sound off: it says so"); sndVol = 4; }
    // the last ten keep their sound
    { while (rlN < 13) talk(700, 2800); check(rlHasAudio(0) && rlHasAudio(9) && !rlHasAudio(10) && rlRow[12].ds >= 64, "the last 10 can be played, the older ones stay as rows"); pump(600); shot("354_radio_log_full"); press(RLB_OLD_X + 50, MB_Y + 30); check(rlPage == 1, "> older"); shot("355_radio_log_page2"); row(5); check(!rlPlaying && !strcmp(rlNote, "no recording left for this one"), "a row without sound explains"); press(RLB_NEW_X + 50, MB_Y + 30); check(rlPage == 0, "< newer"); }
    // leaving while somebody talks; the file
    { micAmp = 4000; pump(1500); check(rlRec, "(receiving)"); const int n0 = rlN; setMode(MODE_HOME); check(htDir == HT_IDLE && !rlRec && rlN == n0 + 1 && rlRow[0].ds >= 13 && rlRow[0].ds <= 20 && !rlDirty && sim::files.count("/rlog.dat"), "leaving the page in the middle: the conversation is closed, listed, and the log is written"); micAmp = 309; pump(300);
      const std::string keep = sim::files["/rlog.dat"]; const RlRow first = rlRow[0]; const int n1 = rlN; memset(rlRow, 0, sizeof(RlRow) * RLG_ROWS); memset(rlLen, 0, sizeof(uint32_t) * RLG_ROWS); rlN = 0; rlLoaded = rlFsOk = false; rlLoad(); check(rlN == n1 && !memcmp(&rlRow[0], &first, sizeof first) && !rlHasAudio(0), "after a restart the log is there, the sound is not");
      std::string bad = keep; bad[40] ^= 1; sim::files["/rlog.dat"] = bad; rlN = 0; rlLoaded = rlFsOk = false; rlLoad(); check(rlN == 0 && sim::files["/rlog.bad"] == bad && !sim::files.count("/rlog.dat"), "a damaged log is put aside, not overwritten"); sim::files.erase("/rlog.bad"); }
    // the page stays open for long; the button is pressed in the middle of a call
    { showScreen(SCR_RADIO); pump(3500); check(htDir == HT_LISTEN, "(listening)"); talk(1000, 3500); check(rlN == 1 && rlDirty && !sim::files.count("/rlog.dat"), "(one row, not stored yet)"); rlDirtyMs = millis() - RLG_SAVE_MS - 1; pump(200); check(!rlDirty && sim::files.count("/rlog.dat") && screen == SCR_RADIO && htDir == HT_LISTEN, "page open for 10 minutes: stored in a quiet moment, listening goes on");
      micAmp = 4000; pump(1000); sim::touchX = 240; sim::touchY = RD_PTT_Y + 80; sim::touchDown = true; pump(400); check(rdTxOn || rdNote[0], "(button)"); sim::touchDown = false; micAmp = 309; pump(600); check(!rlRec && rlN == 2 && rlRow[0].ds >= 8 && rlRow[0].ds <= 14, "pressing HOLD TO TALK closes the running recording"); }
    { const size_t keep = sim::psramFree; uint8_t* b0 = rlBuf; const uint32_t c0 = rlCap; rlBuf = nullptr; sim::psramFree = 900 << 10; rlBegin(); check(rlBuf == nullptr && rlCap == 0, "too little memory: no recording, the log goes on"); sim::psramFree = 2 << 20; rlBegin(); check(rlBuf != nullptr && rlCap == RLG_CAP_SMALL, "less memory: a shorter store"); free(rlBuf); rlBuf = b0; rlCap = c0; sim::psramFree = keep; }
    // the ring: no sound survives being overwritten, long calls are cut into rows
    { htDir = HT_IDLE; rlFinish(); rlN = 0; int16_t b[80]; double ph = 0; auto feed = [&](double s, int amp) { for (int p = 0; p < (int)(s * 200); p++) { for (int i = 0; i < 80; i++) { b[i] = (int16_t)(amp * sin(ph)); ph += 2 * M_PI * 500 / 16000; } htGateRun(b, 80); rlFeed(b, 80); if (p % 100 == 0) rlDrain(); } rlDrain(); };
      htGateReset(); feed(5, 4000); feed(3, 0); feed(130, 4000); feed(3, 0); check(rlN == 3 && rlRow[1].ds == 1199 && rlRow[0].ds >= 98 && rlRow[0].ds <= 102, "a call of 130 s: a row of 2 minutes and the rest"); check(rlHasAudio(2), "(135 s used)"); feed(115, 4000); feed(3, 0); check(rlN == 4 && rlHasAudio(3), "250 s: everything is still there"); feed(20, 4000); feed(3, 0); check(rlN == 5 && rlHasAudio(0) && rlHasAudio(1) && !rlHasAudio(3) && !rlHasAudio(4), "beyond 262 s the oldest sound is lost, never a mix of two");
      rlHead = rlHigh = 0xFFFFFFFFu - 20000; memset(rlLen, 0, sizeof(uint32_t) * RLG_ROWS); feed(6, 4000); feed(3, 0); int pk = 0; for (uint32_t i = 100; i < rlLen[0] - 1000; i++) pk = std::max(pk, abs((int)rlDecode(rlBuf[(rlAt[0] + i) & (rlCap - 1)]))); check(rlHasAudio(0) && rlRow[0].ds >= 59 && rlRow[0].ds <= 61 && pk >= 3800 && pk <= 4200, "the position counter wraps around without harm");
      for (int i = 0; i < 205; i++) { feed(0.5, 4000); feed(2.6, 0); } check(rlN == RLG_ROWS, "200 rows at most"); }
    { langNext(); rlN = 8; showScreen(SCR_RADIO_LOG); pump(600); shot("356_radio_log_tr"); showScreen(SCR_RADIO); pump(300); shot("357_radio_tr_log"); langNext(); }
    showScreen(SCR_HELPER); pump(300); press(HKB_ONOFF_X + 50, MB_Y + 30); rlN = 0; rlDirty = false; rdCh = ch0; hkFwSize = fwSize0; sndVol = vol0; micStride = stride0; Serial2.in = nullptr; Serial2.out = nullptr; setMode(MODE_HOME); run(300);
  }

  { // ---- v5.67: listening to KiwiSDR receivers (85_kiwisdr.ino)
    printf("== 5.67 kiwisdr\n");
    static std::vector<int16_t> spk; spk.clear(); const uint8_t vol0 = sndVol; sndVol = 4; const double hla = homeLat, hlo = homeLon; homeLat = 41.0; homeLon = 29.0;
    auto pump = [&](int ms) { for (int t = 0; t < ms; t += 20) { const uint32_t h0 = audioHead, m0 = millis(); run(20); for (uint32_t i = h0; i != audioHead; i++) spk.push_back(audioRing[i & (AUDIO_RING - 1)]); audioTail = audioTail + std::min<uint32_t>(audioHead - audioTail, (millis() - m0) * 16); } };      /* the speaker plays in real time */
    auto press = [&](int x, int y) { sim::touchX = x; sim::touchY = y; sim::touchDown = true; pump(60); sim::touchDown = false; pump(120); };
    auto rx = [](const char* name, const char* url, const char* gps, const char* more = "") { return std::string("\t{\n\t\t\"updated\":\"x\",\n\t\t\"id\":\"1\",\n\t\t\"offline\":\"no\",\n\t\t\"name\":\"") + name + "\",\n\t\t\"bands\":\"0-30000000\",\n\t\t\"freq_offset\":\"0.000\",\n\t\t\"users\":\"3\",\n\t\t\"users_max\":\"8\",\n\t\t\"ext_api\":\"4\",\n\t\t\"gps\":\"" + gps + "\",\n\t\t\"snr\":\"30,28\",\n" + more + "\t\t\"url\":\"" + url + "\"\n\t},\n"; };
    std::string many; for (int i = 0; i < 12; i++) many += rx(("Far " + std::to_string(i)).c_str(), ("http://kiwi" + std::to_string(i) + ".example.net:8073").c_str(), ("(-30.000000, " + std::to_string(20 + i) + ".000000)").c_str());
    sim::kiwiListBody = "// KiwiSDR.com receiver list\n\nvar kiwisdr_com =\n[\n" + rx("Sofia \\\"Mini\\\" | \u00c7ok uzun bir ad 0123456789 0123456789", "http://kiwi.sofia.example.bg:8074", "(42.700000, 23.300000)") + rx("Tekirda\u011f", "http://kiwi-tr.example.org", "(41.000000, 27.500000)", "\t\t\"bands\":\"1800000-30000000\",\n\t\t\"users\":\"8\",\n")
      + rx("Proxied", "http://21472.proxy.kiwisdr.com:8073", "(41.000000, 29.000000)") + rx("Proxied 2", "http://a.proxy2.kiwisdr.com:8073", "(41.000000, 29.000000)") + rx("Tls", "https://kiwi.tls.example.org", "(41.000000, 29.000000)") + rx("Closed to apps", "http://kiwi.closed.example.org:8073", "(41.000000, 29.000000)", "\t\t\"ext_api\":\"0\",\n")
      + rx("Offline", "http://kiwi.off.example.org:8073", "(41.000000, 29.000000)", "\t\t\"offline\":\"yes\",\n") + rx("Two metres", "http://kiwi.vhf.example.org:8073", "(41.000000, 29.000000)", "\t\t\"freq_offset\":\"116000.000\",\n") + rx("Bad host", "http://kiwi bad:8073", "(41.000000, 29.000000)") + rx("No place", "http://kiwi.noplace.example.org:8073", "()") + many + "]\n;\n";
    sim::files.erase("/kiwi.dat"); setMode(MODE_HOME); pump(300); showScreen(SCR_DX_MENU); check(sim::kiwiListReq == 0 && kwBlob == nullptr, "nothing is asked for and no memory is used before the page is opened"); shot("360_dx_menu_kiwi");
    tapHamTile(4); check(screen == SCR_KIWI_LIST && sim::kiwiListReq <= 1, "DX & LOG > KIWISDR"); pump(1500); check(sim::kiwiListReq == 1 && !kwListBusy && kwListHttp == 0 && kwCount() == 15, "the list is downloaded once: 15 of 22 receivers are kept"); shot("361_kiwi_list");
    { const KwRx* r = (const KwRx*)(kwBlob + sizeof(KwHead)); bool bad = false; for (int i = 0; i < kwCount(); i++) bad |= kwIsProxy(r[i].host) || strstr(r[i].host, "closed") || strstr(r[i].host, "off.") || strstr(r[i].host, "tls") || strstr(r[i].host, "vhf"); check(!bad, "proxied, https, offline, transverter receivers and those closed to apps are left out");
      const KwRx& a = r[kwOrder[0]]; const KwRx& b = r[kwOrder[1]]; check(!strcmp(a.name, "Tekirdag") && a.port == 8073 && a.loKhz == 1800 && a.users == 8 && !strncmp(b.name, "Sofia \"Mini\" | Cok uzun", 23) && b.port == 8074 && b.snr == 28, "nearest first; names, port and range are read"); check(kwKm[kwOrder[14]] == 65535 && !strcmp(r[kwOrder[14]].host, "kiwi.noplace.example.org"), "one without a position comes last"); }
    { char a[60] = "?? 0-30 MHz SDR #2 | Brettnach F57320", b[60] = "0-30 MHz SDR", c[60] = "Wessex KiWi SDR - G8JNJ"; kwShortName(a); kwShortName(b); kwShortName(c); check(!strcmp(a, "#2 | Brettnach F57320") && !strcmp(b, "0-30 MHz SDR") && !strcmp(c, "Wessex KiWi SDR - G8JNJ"), "the common start of the names is dropped, a name is never left empty"); }
    check(sim::files.count("/kiwi.dat") == 1 && !kwListDirty, "the list is stored"); press(KWL_NEXT_X + 30, MB_Y + 30); check(kwPage == 1, "next page"); press(KWL_NEXT_X + 30, MB_Y + 30); press(KWL_NEXT_X + 30, MB_Y + 30); check(kwPage == 2, "three pages"); press(KWL_PREV_X + 30, MB_Y + 30); press(KWL_PREV_X + 30, MB_Y + 30); check(kwPage == 0, "back to the first");
    press(KWL_UPD_X + 60, MB_Y + 30); pump(600); check(sim::kiwiListReq == 1, "UPDATE within an hour asks nothing"); press(KWL_BACK_X + 40, MB_Y + 30); check(screen == SCR_DX_MENU, "BACK"); pump(100); check(kwBlob == nullptr && kwStage == nullptr, "the memory is given back"); tapHamTile(4); pump(600); check(kwCount() == 15 && sim::kiwiListReq == 1, "opening again uses the stored list");
    { sim::us += 3601ull * 1000000ull; press(KWL_UPD_X + 60, MB_Y + 30); pump(1500); check(sim::kiwiListReq == 2, "UPDATE after an hour asks again"); const std::string keep = sim::kiwiListBody; sim::us += 3601ull * 1000000ull; sim::kiwiListBody.resize(keep.size() / 2); press(KWL_UPD_X + 60, MB_Y + 30); pump(1500); check(sim::kiwiListReq == 3 && kwListHttp == -3 && kwCount() == 15, "a list cut in the middle is not used, the old one stays"); shot("362_kiwi_list_error"); sim::kiwiListBody = keep;
      press(KWL_UPD_X + 60, MB_Y + 30); pump(300); check(sim::kiwiListReq == 3, "after an error: no retry for 10 minutes"); sim::us += 601ull * 1000000ull; sim::kiwiListCode = 503; press(KWL_UPD_X + 60, MB_Y + 30); pump(1500); check(sim::kiwiListReq == 4 && kwListHttp == 503 && kwCount() == 15, "server error: the old list stays"); sim::kiwiListCode = 200; sim::us += 601ull * 1000000ull; press(KWL_UPD_X + 60, MB_Y + 30); pump(1500); check(kwListHttp == 0, "(downloaded)"); }
    { const std::string f = sim::files["/kiwi.dat"]; sim::files["/kiwi.dat"][60] ^= 1; press(KWL_BACK_X + 40, MB_Y + 30); pump(100); const int q0 = sim::kiwiListReq; kwTriedMs = 0; tapHamTile(4); pump(1500); check(sim::kiwiListReq == q0 + 1 && kwCount() == 15, "a damaged file is not used: the list is downloaded again"); }
    // listening
    kwHz = 7100000; kwMode = KWM_LSB; kwStep = 3; drawKiwiList(); sim::kiwiAuto = true; sim::kiwiStatus = 101; sim::kiwiTone = 1000; press(240, KWL_Y0 + KWL_DY + 20); check(screen == SCR_KIWI && sim::kiwiConnects == 1 && sim::kiwiHost == "kiwi.sofia.example.bg" && sim::kiwiPort == 8074, "touching a receiver connects to it"); pump(700); spk.clear(); pump(3000);
    check(kwState == KW_ON && kwDbm == -67, "sound arrives, the S-meter reads -67 dBm"); shot("363_kiwi_listen");
    { const std::string& q = sim::kiwiReq; size_t p = q.find("GET /"); const size_t e = q.find("/SND HTTP/1.1\r\n"); check(p == 0 && e != std::string::npos && e > 6 && q.find_first_not_of("0123456789", 5) == e && q.find("Origin") == std::string::npos && q.find("User-Agent: HamDeck") != std::string::npos, "the request is the one for apps: plain /<time>/SND, our own name, no Origin");
      check(sim::kiwiCmds[0] == "SET auth t=kiwi p=#" && sim::kiwiLast("SET AR OK") == "SET AR OK in=12000 out=44100" && sim::kiwiLast("SET ident_user") == "SET ident_user=HamDeck" && sim::kiwiLast("SET mod=") == "SET mod=lsb low_cut=-2700 high_cut=-300 freq=7100.000", "login, rate, name and tuning are sent"); check(sim::kiwiCount("SET AR OK") == 1, "the cut configuration message is not taken for a setting"); }
    { int zc = 0, pk = 0; const size_t n0 = spk.size() > 32000 ? spk.size() - 32000 : 0; double err = 0; for (size_t i = n0 + 1; i < spk.size(); i++) { zc += spk[i - 1] < 0 && spk[i] >= 0; pk = std::max(pk, abs((int)spk[i])); if (i > n0 + 2) { const double w = 2 * cos(2 * M_PI * 1000 / 16000); err = std::max(err, fabs(spk[i] - w * spk[i - 1] + spk[i - 2])); } }
      printf("  tone: %d cycles in %d samples, peak %d, worst step %.0f, cuts %lu\n", zc, (int)(spk.size() - n0), pk, err, (unsigned long)kwCuts); check(spk.size() > 40000 && zc >= 1994 && zc <= 2006 && pk > 7600 && pk < 8500 && kwCuts == 0, "a 1000 Hz tone comes out as 1000 Hz at its level, without a cut"); }
    { const int k0 = sim::kiwiKeep; pump(5000); check(sim::kiwiKeep - k0 >= 4 && sim::kiwiKeep - k0 <= 6, "keepalive once a second"); sim::kiwiFrame(9, "ab"); pump(60); check(sim::kiwiPong == 1, "ping is answered"); }
    { const int n0 = sim::kiwiCount("SET mod="); press(324 + 60, KW_STEP_Y + 20); check(kwHz == 7101000 && sim::kiwiLast("SET mod=").find("freq=7101.000") != std::string::npos, "+ : 1 kHz up"); press(16 + 60, KW_STEP_Y + 20); press(16 + 60, KW_STEP_Y + 20); check(kwHz == 7099000, "- twice"); press(240, KW_STEP_Y + 20); check(kwStep == 4, "STEP: 5 kHz"); press(324 + 60, KW_STEP_Y + 20); check(kwHz == 7100000, "up to the next whole step");
      press(16 + 3 * 114 + 40, KW_MODE_Y + 20); check(kwMode == KWM_CW && sim::kiwiLast("SET mod=") == "SET mod=cw low_cut=300 high_cut=700 freq=7099.500", "CW: the carrier is heard at 500 Hz"); press(16 + 40, KW_MODE_Y + 20); check(sim::kiwiLast("SET mod=").find("SET mod=am low_cut=-4900 high_cut=4900") == 0, "AM"); press(16 + 40, KW_BAND_Y + KW_BAND_DY + 20); check(kwHz == 14200000 && kwMode == KWM_USB, "20m: 14.200 USB"); check(sim::kiwiCount("SET mod=") - n0 == 7, "one tuning command each");
      press(240, KW_FREQ_Y + 30); check(screen == SCR_KEYBOARD && kbPurpose == KB_KIWI_FREQ, "touching the frequency opens the keyboard"); pump(1000); check(kwState == KW_ON, "it keeps playing meanwhile"); snprintf(kbText, sizeof kbText, "40000"); kwKeyboardDone(true); check(screen == SCR_KEYBOARD, "40000 kHz is refused"); snprintf(kbText, sizeof kbText, "9,65"); kwKeyboardDone(true); pump(200); check(screen == SCR_KIWI && kwHz == 9650000, "9,65 is 9650 kHz"); snprintf(kbText, sizeof kbText, "846.5"); kwKeyboardDone(true); pump(200); check(kwHz == 846500 && kwState == KW_ON, "846.5 is kHz"); shot("364_kiwi_range"); }
    { const int v0 = sndVol; press(SP3_ALARM_X + 60, MB_Y + 30); check(sndVol == v0 + 1, "VOLUME"); }
    // trouble on the way
    { const uint32_t s0 = kwSeq; sim::kiwiSeq += 3; pump(400); check(kwSeq > s0 + 3 && sim::kiwiCount("SET reinit") == 1 && !kwMute, "lost packets: the decoder is restarted together with the server"); spk.clear(); pump(1500); int pk = 0; for (int16_t v : spk) pk = std::max(pk, abs((int)v)); check(pk > 7000 && pk < 9000, "and the sound is clean again");
      const uint32_t f0 = kwFillAt; sim::kiwiHold = true; pump(2500); check(kwFilling && kwCuts == 1 && kwFillAt == f0 + 2400, "the line stalls: buffering, and more is kept next time"); sim::kiwiHold = false; sim::kiwiT0 = sim::us; pump(2000); check(!kwFilling && kwState == KW_ON, "it goes on by itself");
      for (int i = 0; i < 30; i++) sim::kiwiFrame(2, sim::kiwiSnd()); pump(400); check(kwStHead - kwStTail + (AUDIO_RING - audioRingFree()) < KW_LEVEL_MAX, "a burst after a stall does not leave us seconds behind"); }
    { sim::kiwiRaw = 1; spk.clear(); pump(600); check(kwState == KW_ON, "uncompressed sound is understood too"); sim::kiwiRaw = 0; sim::kiwiFlag = 0x20; pump(300); std::string s = sim::kiwiSnd(); sim::kiwiFrame(2, s.substr(0, 500), false); sim::kiwiFrame(0, s.substr(500)); const uint32_t q = kwSeq; pump(60); check(kwSeq >= q + 1 && kwState == KW_ON, "a message in two frames"); }
    { press(SP3_DOP_X + 60, MB_Y + 30); check(kwState == KW_OFF && !sim::kiwiConn && sim::kiwiBye == 1 && screen == SCR_KIWI, "STOP: we say goodbye, the place is free at once"); pump(300); check(audioRingFree() == AUDIO_RING, "silence"); shot("365_kiwi_stopped"); const int c0 = sim::kiwiConnects; pump(5000); check(sim::kiwiConnects == c0, "no reconnecting by itself"); }
    auto fails = [&](const char* note, const char* what) { press(SP3_DOP_X + 60, MB_Y + 30); pump(1500); check(kwState == KW_OFF && !strcmp(kwNote, note) && !sim::kiwiConn, what); if (strcmp(kwNote, note)) printf("    note: %s, state %d\n", kwNote, (int)kwState); };
    { sim::kiwiFail = true; fails("could not connect to the receiver", "receiver unreachable: the page says so"); sim::kiwiFail = false; sim::kiwiStatus = 307; fails("the receiver refused the connection", "a redirect is not followed"); sim::kiwiStatus = 101; sim::kiwiAuto = false;
      auto says = [&](const char* msg, const char* note, const char* what) { press(SP3_DOP_X + 60, MB_Y + 30); pump(700); check(kwState == KW_WAIT, "(connected)"); sim::kiwiMsg(msg); pump(200); check(kwState == KW_OFF && !strcmp(kwNote, note) && !sim::kiwiConn, what); };
      says("too_busy=8", "the receiver is full, try another one", "full receiver"); says("badp=1", "this receiver needs a password", "password"); says("badp=5", "one connection per address: already connected", "one connection per address"); says("down=1", "the receiver is out of service now", "down"); says("redirect=http://x.proxy.kiwisdr.com:8073", "the receiver is out of service now", "never follows it to a proxy"); says("ip_limit=60,1.2.3.4", "the receiver ended the session (time limit)", "daily limit");
      press(SP3_DOP_X + 60, MB_Y + 30); pump(7000); check(kwState == KW_WAIT, "(silence)"); pump(4500); check(kwState == KW_OFF && !strcmp(kwNote, "the receiver does not accept apps now"), "accepted but silent: the owner does not want apps, no other way is tried"); check(sim::kiwiReq.find("/kiwi/") == std::string::npos, "(same path)"); sim::kiwiAuto = true; }
    { sndVol = 0; press(SP3_DOP_X + 60, MB_Y + 30); check(kwState == KW_OFF && strstr(kwNote, "SOUND IS OFF"), "sound off: no connection"); sndVol = 4; snprintf(kwCur.host, sizeof kwCur.host, "kiwi.PROXY.kiwisdr.com"); const int c0 = sim::kiwiConnects; press(SP3_DOP_X + 60, MB_Y + 30); pump(500); check(sim::kiwiConnects == c0 && kwState == KW_OFF, "a proxy address is never connected to, wherever it came from"); snprintf(kwCur.host, sizeof kwCur.host, "kiwi.sofia.example.bg"); }
    { // v5.67.1: a slow line: the configuration comes before audio_rate and takes longer than five keepalives (on the board: closed after 4-5 s)
      sim::kiwiAuto = true; sim::kiwiSlow = sim::kiwiHold = true; press(SP3_DOP_X + 60, MB_Y + 30); pump(1200); check(kwState == KW_WAIT && sim::kiwiLast("SET AR OK") == "SET AR OK in=12000 out=44100", "v5.67.1: the rate is confirmed without waiting for audio_rate");
      for (int i = 0; i < 6; i++) { pump(2000); sim::kiwiMsg("load_cfg=" + std::string(20000, 'x')); } check(kwState == KW_WAIT && sim::kiwiKeep > 4, "v5.67.1: 13 s of configuration: the receiver does not drop us and we do not give up");
      sim::kiwiMsg("audio_init=0 audio_rate=12000"); sim::kiwiHold = sim::kiwiSlow = false; sim::kiwiPlay = true; sim::kiwiT0 = sim::us; pump(1500); check(kwState == KW_ON && sim::kiwiCount("SET AR OK") == 1 && kwRate > 11998 && kwRate < 11999, "v5.67.1: then the sound starts, the exact rate is kept"); press(SP3_DOP_X + 60, MB_Y + 30); pump(300); check(kwState == KW_OFF, "(stopped)"); }
    { press(SP3_DOP_X + 60, MB_Y + 30); pump(1500); check(kwState == KW_ON, "(listening)"); sim::kiwiMsg("inactivity_timeout=30"); pump(300); check(kwLimitMin == 30, "the owner's limit is shown"); shot("366_kiwi_limit"); kwTouchMs = millis() - KW_IDLE_MS + 1000; pump(500); check(kwState == KW_ON, "(just before)"); pump(1000); check(kwState == KW_OFF && !strcmp(kwNote, "stopped after 30 minutes without a touch"), "nobody touches it for 30 minutes: the place is given back"); }
    { press(SP3_DOP_X + 60, MB_Y + 30); pump(1500); const int b0 = sim::kiwiBye; press(SP3_BACK_X + 60, MB_Y + 30); check(screen == SCR_KIWI_LIST && kwState == KW_OFF && sim::kiwiBye == b0 + 1, "BACK: the connection ends"); check(sim::nvs["airradar/kwf"] == "846500", "frequency stored"); press(240, KWL_Y0 + 20); pump(1500); check(kwState == KW_ON && sim::kiwiHost == "kiwi-tr.example.org", "another receiver"); shot("367_kiwi_out_of_range"); setMode(MODE_HOME); pump(200); check(kwState == KW_OFF && !sim::kiwiConn && kwBlob == nullptr && kwStage == nullptr, "leaving any other way closes it too and frees the memory"); }
    // from a DX spot
    { DxSpot s; memset(&s, 0, sizeof s); s.hz = 3795000; snprintf(s.call, sizeof s.call, "JA1ABC"); snprintf(s.comment, sizeof s.comment, "SSB"); dxcCurSpot = s; dxcHasCurSpot = true; const bool ok0 = kwListMay(millis(), true); (void)ok0; showScreen(SCR_DXC_SPOT); shot("368_dxc_spot_listen"); const int c0 = sim::kiwiConnects; press(SP3_DOP_X + 60, SATB_Y + 30); check(screen == SCR_KIWI_LIST && kwHz == 3795000 && kwMode == KWM_LSB && sim::kiwiConnects == c0, "LISTEN on a DX spot: frequency and mode are set, the receiver is your choice"); shot("369_kiwi_list_spot"); press(KWL_BACK_X + 40, MB_Y + 30); check(screen == SCR_DXC_SPOT, "BACK returns to the spot");
      dxcCurSpot.hz = 50313000; showScreen(SCR_DXC_SPOT); press(SP3_DOP_X + 60, SATB_Y + 30); check(screen != SCR_KIWI_LIST && screen != SCR_KIWI, "no LISTEN above 30 MHz"); }
    { langNext(); showScreen(SCR_DX_MENU); pump(200); tapHamTile(4); pump(300); shot("370_kiwi_list_tr"); press(240, KWL_Y0 + KWL_DY + 20); pump(1500); shot("371_kiwi_tr"); langNext(); setMode(MODE_HOME); pump(200); }
    sndVol = vol0; homeLat = hla; homeLon = hlo; dxcHasCurSpot = false; sim::files.erase("/kiwi.dat"); kwTriedMs = 0; run(300);
  }

  { // v5.19.1: storage that cannot be mounted is never formatted by itself
    sim::files["/qso.dat"] = "keep"; sim::fsFormatted = false; sim::fsMountFail = true; sim::fsBlank = false;
    FFat.end(); fsTried = false; fsReady = false; check(!fsMount() && fsBroken && !sim::fsFormatted && sim::files.count("/qso.dat"), "v5.19.1: storage with data that will not mount is NOT formatted (logbook kept)");
    fsTried = false; aprsClearMapCache(); check(!sim::fsFormatted && sim::files.count("/qso.dat") && !fsReady, "CLEAR MAP CACHE on unreadable storage erases nothing");
    setMode(MODE_APRS); showScreen(SCR_SETTINGS); shot("100_storage_error"); setMode(MODE_HOME); fsTried = false; tileOp = TILE_CACHE; tileZ = 9; tileX = 1; tileY = 1; tileRun(); check(!sim::fsFormatted && sim::files.count("/qso.dat"), "map tiles do not format it either");
    fsTried = false; rptLoadFile(); check(!sim::fsFormatted, "nor the repeater list");
    sim::fsBlank = true; check(fsMount() && sim::fsFormatted && !fsBroken, "a blank (never used) partition is formatted on first use");
    sim::fsMountFail = false; sim::fsBlank = false; sim::fsFormatted = false; fsTried = true; fsReady = true; fsBroken = false; showScreen(SCR_HOME);
  }
  printf("checks passed=%d failed=%d | requests: adsb %d, celestrak %d, tiles %d\n", passed, failed, sim::adsb, sim::celestrak, sim::tiles);
  fflush(stdout); _exit(failed ? 1 : 0);
}
#include "Update.h"
UpdateClass Update;
