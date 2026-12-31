// =====================================================================================================
// MODÜL: VHF DX (HAM RADIO > PROPAGATION > VHF DX)                                    sürüm 5.21
// 6 m ve 2 m'de olağan dışı yayılımı (Sporadik-E, tropo) üç bağımsız işaretten izler:
//
//  1) CANLI SİNYALLER: PSK Reporter'ın MQTT akışı (mqtt.pskreporter.info, M0LTE işletir; veriler
//     Philip Gladstone N1DQ'nun pskreporter.info'sundan, izinle). İşletenlerin kuralı: yalnızca gerekeni
//     dinle, tercihen kullanıcı başına kendi lokatörüne süzülmüş TEK bağlantı. Bu yüzden yalnızca 6 m ve
//     2 m'de, bulunduğumuz lokatör karesi ile 8 komşusundan gönderilen ya da oralarda duyulan sinyaller
//     istenir. Kopunca birkaç saniyeden başlayıp 2 dakikaya kadar artan aralıkla yeniden denenir.
//  2) TROPO GÖSTERGESİ: Open-Meteo (CC BY 4.0) basınç seviyesi tahmininden (sıcaklık, nem, jeopotansiyel
//     yükseklik) radyo kırılma indisinin yükseklikle değişimi (dN/dh). Standart atmosfer -40 N/km;
//     -79'dan sonra aşırı kırılma, -157'den sonra kanal (duct). Modelin dikey çözünürlüğü kabadır:
//     keskin, ince terselmeleri olduğundan zayıf gösterir. Kaba bir göstergedir, tahmin haritası değildir.
//  3) APRS DOĞRUDAN DUYUM: APRS-IS akışımızda bir istasyonun paketi aktarıcısız (yolda '*' yok) 200 km'den
//     uzak bir geçide (qAR/qAO/qAo) düşmüşse tropo işareti sayılır. Balon/uçak ve yüksek irtifa hariç.
//
// Ana dosyayla bağlantısı yalnızca işlev çağrılarıdır: vhfService (loop), vhfConnect / vhfWxRun (indirme
// görevi, vhfJob / vhfWxJob bayraklarıyla), drawVhfDx / vhfTap (ekran), vhfAprsLine (APRS satırı).
// =====================================================================================================

#define VHF_HOST "mqtt.pskreporter.info"
const uint16_t VHF_PORT = 1883;                         // şifresiz MQTT (veri herkese açık, giriş bilgisi yok)
enum { VHF_OFF, VHF_CONNECTING, VHF_WAITACK, VHF_SUBSCRIBING, VHF_ONLINE, VHF_FAILED };
enum { VHF_B6 = 0, VHF_B2 = 1, VHF_BANDS = 2 };
static const char* const VHF_BAND_TOPIC[VHF_BANDS] = {"6m", "2m"};
static const char* const VHF_BAND_NAME[VHF_BANDS] = {"6 m", "2 m"};
const uint16_t VHF_FAR_KM[VHF_BANDS] = {500, 300};      // bundan uzak duyumlar "olağan dışı" sayılır
const uint16_t VHF_MAX_KM[VHF_BANDS] = {12000, 3000};   // 2 m'de daha uzağı aydan yansıma (EME) olur: sayılmaz
const uint32_t VHF_WINDOW_S = 15UL * 60UL;              // etkinlik penceresi
const int      VHF_MAX = 80;

struct VhfSpot {
  uint32_t unix;
  uint32_t first;                                       // aynı çift ilk ne zaman duyuldu (yarım saatten uzun arada yeniden başlar)
  uint32_t hz;
  uint16_t km;
  int8_t   snr;
  uint8_t  band;
  bool     ms;                                          // MSK144 / FSK441: meteor saçılması, açılım sayılmaz
  char     tx[12], rx[12], txLoc[7], rxLoc[7], mode[7];
};

static WiFiClient vhfClient;
static VhfSpot*   vhfSpots = nullptr;                   // [VHF_MAX], PSRAM; 0 en yeni
static int        vhfCount = 0;
static volatile int vhfState = VHF_OFF;
static uint32_t   vhfRetryMs = 0, vhfLastRxMs = 0, vhfLastPingMs = 0, vhfDrawMs = 0, vhfBackoffMs = 5000, vhfStateMs = 0;
static uint32_t   vhfMsgs = 0;
static bool       vhfDirty = false, vhfLoaded = false;   // vhfDirty: sayfa yeniden çizilsin (çizilince sıfırlanır)
static bool       vhfCalcDirty = false;                 // 5.60.2: düzeyler yeniden hesaplansın (hesaplanınca sıfırlanır; sayfa kapalıyken her turda hesap olmasın)
static uint32_t   vhfCalcCount = 0;                     // vhfRecompute çağrı sayısı (simülatör testi için)
static uint8_t    vhfAlert = 0;                         // NVS "vhfal": 0 kapalı, 1 açık (arka planda da bağlı kalır)
static int        vhfLevel[VHF_BANDS] = {0, 0};         // 0 sakin, 1 uzak sinyal var, 2 açık
static int        vhfFarN[VHF_BANDS] = {0, 0};
static uint16_t   vhfFarMax[VHF_BANDS] = {0, 0};
static uint32_t   vhfRangUnix[VHF_BANDS] = {0, 0};
static char       vhfGrids[9][5];
static int        vhfGridN = 0;
// MQTT paket okuyucu
static uint8_t* vhfPkt = nullptr;   // 5.52: PSRAM (memInit)
static uint32_t   vhfPktLen = 0, vhfPktGot = 0;
static uint8_t    vhfPktType = 0, vhfHdrState = 0, vhfLenShift = 0;

// Tropo göstergesi (Open-Meteo)
const int VHF_WX_N = 24;                                // 3 saat arayla 72 saat
const uint32_t VHF_WX_PAGE_S = 3UL * 3600UL, VHF_WX_RETRY_S = 10UL * 60UL;
static uint8_t  vhfWxIdx[VHF_WX_N], vhfWxPendIdx[VHF_WX_N];          // gösterge x10 (0..100); 255: veri yok
static int16_t  vhfWxBase[VHF_WX_N], vhfWxPendBase[VHF_WX_N];        // en keskin katmanın tabanı, yerden m
static uint32_t vhfWxT0 = 0, vhfWxPendT0 = 0, vhfWxFetchedUnix = 0, vhfWxTriedUnix = 0;
static int      vhfWxHttp = 0, vhfWxPendHttp = 0;
static volatile bool vhfWxBusy = false, vhfWxReady = false;
static double   vhfWxLat = 0, vhfWxLon = 0;

// APRS doğrudan duyum
struct VhfAprsHit { uint32_t unix; uint16_t km; char from[10], igate[10]; };
const int VHF_APRS_N = 6;
const uint16_t VHF_APRS_KM = 200;
static VhfAprsHit vhfAprs[VHF_APRS_N];
static int        vhfAprsCount = 0;

static void drawVhfBody();

// ---------- hesap yardımcıları (simülasyonda ayrı ayrı sınanır) ----------
// Radyo kırılma indisi N (ITU-R P.453): sıcaklık °C, bağıl nem %, basınç hPa
static float vhfRefractivity(float tC, float rh, float pHpa) {
  const float T = tC + 273.15f;
  const float es = 6.1121f * expf(17.502f * tC / (240.97f + tC));      // doymuş buhar basıncı, hPa
  const float e = es * (rh < 0 ? 0 : rh > 100 ? 100 : rh) / 100.0f;
  return 77.6f / T * (pHpa + 4810.0f * e / T);
}

// dN/dh (N/km) -> 0..10 gösterge: -40 olağan (0), -79 aşırı kırılma (3), -157 kanal (7), -300 ve ötesi (10)
static float vhfTropoIndex(float grad) {
  if (grad >= -40.0f) return 0.0f;
  if (grad >= -79.0f) return (-40.0f - grad) / 39.0f * 3.0f;
  if (grad >= -157.0f) return 3.0f + (-79.0f - grad) / 78.0f * 4.0f;
  if (grad >= -300.0f) return 7.0f + (-157.0f - grad) / 143.0f * 3.0f;
  return 10.0f;
}

static const char* vhfTropoWord(float idx) {
  return idx < 2.0f ? tr("NORMAL") : idx < 4.0f ? tr("SLIGHT LIFT") : idx < 7.0f ? tr("ENHANCED") : tr("DUCTING");
}

static uint16_t vhfTropoColor(float idx) {
  return idx < 2.0f ? greenDim : idx < 4.0f ? green : idx < 7.0f ? (uint16_t)TFT_YELLOW : uiRgb(255, 90, 90);
}

// Uzaklığa göre olası yayılım türü (kesin değildir: soru işaretiyle gösterilir)
static const char* vhfPathGuess(int band, int km, bool ms) {
  if (ms) return "MS";
  if (band == VHF_B6) return km < 500 ? "local" : km <= 2400 ? "Es?" : "multi-hop?";
  return km < 300 ? "local" : km < 800 ? "tropo?" : km <= 2400 ? "Es?" : "EME?";
}

static void vhfBuildGrids() {
  vhfGridN = 0;
  for (int dy = -1; dy <= 1; dy++)
    for (int dx = -1; dx <= 1; dx++) {
      double la = homeLat + dy * 1.0, lo = homeLon + dx * 2.0;
      if (la > 89.5 || la < -89.5) continue;
      if (lo >= 180.0) lo -= 360.0;
      if (lo < -180.0) lo += 360.0;
      char g[8];
      maidenhead(la, lo, g);
      g[4] = 0;
      for (int i = 0; i < 4; i++) g[i] = (char)toupper((unsigned char)g[i]);
      bool dup = false;
      for (int k = 0; k < vhfGridN; k++) if (!strcmp(vhfGrids[k], g)) dup = true;
      if (!dup && vhfGridN < 9) { memcpy(vhfGrids[vhfGridN], g, 5); vhfGridN++; }
    }
}

static bool vhfInArea(const char* loc) {
  for (int k = 0; k < vhfGridN; k++) if (!strncasecmp(vhfGrids[k], loc, 4)) return true;
  return false;
}

// Pencere içindeki uzak duyumlardan bantların düzeyi; yükselişte (uyarı açıksa) ses
static void vhfRecompute(bool mayRing) {
  vhfCalcCount++;
  const uint32_t unix = (uint32_t)time(nullptr);
  for (int b = 0; b < VHF_BANDS; b++) {
    int far = 0, pairs = 0;
    uint16_t mx = 0;
    char seen[8][12];
    for (int i = 0; i < vhfCount; i++) {
      const VhfSpot& s = vhfSpots[i];
      if (s.band != b || s.ms || s.km < VHF_FAR_KM[b] || s.km > VHF_MAX_KM[b]) continue;
      if (unix < s.unix || unix - s.unix > VHF_WINDOW_S) continue;
      far++;
      if (s.km > mx) mx = s.km;
      const char* dx = vhfInArea(s.rxLoc) ? s.tx : s.rx;               // bölgemizin dışındaki uç
      bool dup = false;
      for (int k = 0; k < pairs; k++) if (!strcmp(seen[k], dx)) dup = true;
      if (!dup && pairs < 8) { snprintf(seen[pairs], sizeof(seen[pairs]), "%s", dx); pairs++; }
    }
    const int lvl = far == 0 ? 0 : (far >= 4 && pairs >= 3) ? 2 : 1;   // "açık": en az 4 duyum, 3 ayrı uzak istasyon
    if (lvl == 2 && vhfLevel[b] < 2 && mayRing && vhfAlert && (vhfRangUnix[b] == 0 || unix - vhfRangUnix[b] > 30UL * 60UL)) {
      vhfRangUnix[b] = unix;
      Serial.printf("VHF DX: %s acildi (%d duyum, en uzak %u km)%s\n", VHF_BAND_NAME[b], far, (unsigned)mx, sndQuietNow() ? ", sessiz saat" : "");
      if (sndVol > 0 && !sndQuietNow() && sndBegin()) sndTone(3);
    }
    vhfLevel[b] = lvl;
    vhfFarN[b] = far;
    vhfFarMax[b] = mx;
  }
}

// Bir PSK Reporter duyumu (JSON): listeye ekler ya da aynı çifti günceller
static void vhfHandleSpot(const char* json, size_t len) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<768> doc;
#endif
  if (deserializeJson(doc, json, len)) return;
  const char* sc = doc["sc"] | "";
  const char* rc = doc["rc"] | "";
  const char* sl = doc["sl"] | "";
  const char* rl = doc["rl"] | "";
  const char* md = doc["md"] | "";
  const char* bn = doc["b"] | "";
  if (!sc[0] || !rc[0] || strlen(sl) < 4 || strlen(rl) < 4) return;
  int band = -1;
  for (int b = 0; b < VHF_BANDS; b++) if (!strcmp(bn, VHF_BAND_TOPIC[b])) band = b;
  if (band < 0) return;
  char a[7], c[7];
  snprintf(a, sizeof(a), "%.*s", strlen(sl) >= 6 ? 6 : 4, sl);
  snprintf(c, sizeof(c), "%.*s", strlen(rl) >= 6 ? 6 : 4, rl);
  double la1, lo1, la2, lo2;
  if (!gridToLatLon(a, la1, lo1) || !gridToLatLon(c, la2, lo2)) return;
  if (!vhfInArea(a) && !vhfInArea(c)) return;            // (süzgeç zaten böyle; sunucu yanlış gönderirse)
  const float km = distanceKm(la1, lo1, la2, lo2);
  uint32_t t = doc["t"] | 0u;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (t == 0 || t > unix + 300) t = unix;
  vhfMsgs++;
  int at = -1;
  for (int i = 0; i < vhfCount; i++) if (vhfSpots[i].band == band && !strcmp(vhfSpots[i].tx, sc) && !strcmp(vhfSpots[i].rx, rc)) { at = i; break; }
  VhfSpot n;
  memset(&n, 0, sizeof(n));
  n.unix = t;
  n.first = at >= 0 && t >= vhfSpots[at].unix && t - vhfSpots[at].unix <= 1800UL ? vhfSpots[at].first : t;
  n.hz = doc["f"] | 0u;
  n.km = km > 65000.0f ? 65000 : (uint16_t)lroundf(km);
  const int rp = doc["rp"] | 0;
  n.snr = (int8_t)(rp < -99 ? -99 : rp > 99 ? 99 : rp);
  n.band = (uint8_t)band;
  n.ms = !strcmp(md, "MSK144") || !strcmp(md, "FSK441");
  snprintf(n.tx, sizeof(n.tx), "%s", sc);
  snprintf(n.rx, sizeof(n.rx), "%s", rc);
  snprintf(n.txLoc, sizeof(n.txLoc), "%s", a);
  snprintf(n.rxLoc, sizeof(n.rxLoc), "%s", c);
  snprintf(n.mode, sizeof(n.mode), "%s", md);
  if (at < 0) at = vhfCount < VHF_MAX ? vhfCount++ : VHF_MAX - 1;      // dolunca en eski düşer
  memmove(&vhfSpots[1], &vhfSpots[0], sizeof(VhfSpot) * at);           // en yeni üste
  vhfSpots[0] = n;
  vhfDirty = vhfCalcDirty = true;
}

// ---------- MQTT ----------
static size_t vhfPutStr(uint8_t* p, const char* s) {
  const size_t n = strlen(s);
  p[0] = (uint8_t)(n >> 8); p[1] = (uint8_t)n;
  memcpy(p + 2, s, n);
  return n + 2;
}

// Görevde: TCP bağlantısı ve MQTT CONNECT
static void vhfConnect() {
  vhfClient.stop();
  const bool ok = WiFi.status() == WL_CONNECTED && vhfClient.connect(VHF_HOST, VHF_PORT, 6000);
  Serial.printf("VHF DX: %s:%u %s\n", VHF_HOST, (unsigned)VHF_PORT, ok ? "baglandi" : "baglanamadi");
  const uint32_t now = millis();
  vhfHdrState = 0;
  vhfLastRxMs = vhfLastPingMs = vhfStateMs = now;
  if (!ok) { vhfState = VHF_FAILED; return; }
  // İstemci kimliği: program adı + çağrı işareti + rastgele ek (işletenlerin isteği; her bağlantı ayrı kimlik)
  char id[48];
  snprintf(id, sizeof(id), "HamDeckESP32-%s-%04X", cfgCall[0] ? cfgCall : "NOCALL", (unsigned)(esp_random() & 0xFFFF));
  for (char* c = id; *c; c++) if (*c == '+' || *c == '#' || *c == '/') *c = '_';
  uint8_t pkt[80];
  size_t n = 2;
  n += vhfPutStr(pkt + n, "MQTT");
  pkt[n++] = 4;                                         // MQTT 3.1.1
  pkt[n++] = 0x02;                                      // temiz oturum
  pkt[n++] = 0; pkt[n++] = 60;                          // canlılık 60 s
  n += vhfPutStr(pkt + n, id);
  pkt[0] = 0x10;
  pkt[1] = (uint8_t)(n - 2);
  vhfClient.write(pkt, n);
  vhfState = VHF_WAITACK;
}

// Abonelik: iki bant x (gönderen karesi, alan karesi) x en çok 9 kare
static uint8_t* mt10_pkt = nullptr;   // 5.52: aşağıdaki işlevin pkt[2048] tamponu, PSRAM'de
static void vhfSubscribe() {
  uint8_t* const pkt = mt10_pkt;   // 5.52: PSRAM (memInit)
  size_t n = 5;                                         // 1 tür + 2 uzunluk + 2 paket no (uzunluk sonra yazılır)
  char topic[64];
  for (int b = 0; b < VHF_BANDS; b++)
    for (int g = 0; g < vhfGridN; g++)
      for (int dir = 0; dir < 2; dir++) {
        if (dir == 0) snprintf(topic, sizeof(topic), "pskr/filter/v2/%s/+/+/+/%s/#", VHF_BAND_TOPIC[b], vhfGrids[g]);
        else          snprintf(topic, sizeof(topic), "pskr/filter/v2/%s/+/+/+/+/%s/#", VHF_BAND_TOPIC[b], vhfGrids[g]);
        if (n + strlen(topic) + 3 > (sizeof(uint8_t) * (2048))) break;
        n += vhfPutStr(pkt + n, topic);
        pkt[n++] = 0;                                   // QoS 0
      }
  const size_t rem = n - 3;
  pkt[0] = 0x82;
  pkt[1] = (uint8_t)((rem & 0x7F) | 0x80);
  pkt[2] = (uint8_t)(rem >> 7);
  pkt[3] = 0; pkt[4] = 1;
  vhfClient.write(pkt, n);
  vhfState = VHF_SUBSCRIBING;
  vhfStateMs = millis();
}

static void vhfHandlePacket() {
  const uint8_t type = vhfPktType & 0xF0;
  if (type == 0x20) {                                   // CONNACK
    if (vhfPktGot >= 2 && vhfPkt[1] == 0) vhfSubscribe();
    else { vhfClient.stop(); vhfState = VHF_FAILED; }
  } else if (type == 0x90) {                            // SUBACK
    vhfState = VHF_ONLINE;
    vhfBackoffMs = 5000;
    vhfDirty = vhfCalcDirty = true;
    Serial.printf("VHF DX: abone olundu (%d kare)\n", vhfGridN);
  } else if (type == 0x30) {                            // PUBLISH (QoS 0)
    if (vhfPktGot < 2 || vhfPktLen > (sizeof(uint8_t) * (900))) return;           // (sığmayan paket atlanır)
    const size_t tl = ((size_t)vhfPkt[0] << 8) | vhfPkt[1];
    size_t off = 2 + tl;
    if (vhfPktType & 0x06) off += 2;                    // QoS > 0 ise paket no
    if (off >= vhfPktGot) return;
    vhfHandleSpot((const char*)vhfPkt + off, vhfPktGot - off);
  }
}

static void vhfSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("vhfal", vhfAlert);
  prefs.end();
}

static bool vhfWanted() {                               // bağlantı gerekli mi: sayfa açık ya da uyarı açık (tasarruflu ağda yalnızca sayfada)
  return screen == SCR_HAM_VHFDX || screen == SCR_HAM_ES || screen == SCR_PROP_ALL || (vhfAlert && !wifiMetered);
}

// ---------- Tropo göstergesi ----------
static const int VHF_LEVELS[8] = {1000, 975, 950, 925, 900, 850, 800, 700};

// Görevde: Open-Meteo'dan 72 saatlik basınç seviyesi tahmini
static char* mt11_url = nullptr;   // 5.52: aşağıdaki işlevin url[900] tamponu, PSRAM'de
static void vhfWxRun() {
  vhfWxPendHttp = 0;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { vhfWxPendHttp = -1; vhfWxReady = true; return; }
  char* const url = mt11_url;   // 5.52: PSRAM (memInit)
  size_t n = snprintf(url, (sizeof(char) * (900)), "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f&forecast_days=3&timeformat=unixtime&hourly=temperature_2m,relative_humidity_2m,surface_pressure", vhfWxLat, vhfWxLon);
  for (int l = 0; l < 8; l++) n += snprintf(url + n, (sizeof(char) * (900)) - n, ",temperature_%dhPa,relative_humidity_%dhPa,geopotential_height_%dhPa", VHF_LEVELS[l], VHF_LEVELS[l], VHF_LEVELS[l]);
  size_t len = 0;
  const int code = satDownload(url, len);
  if (code != HTTP_CODE_OK) { vhfWxPendHttp = code != 0 ? code : -1; vhfWxReady = true; return; }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(65536);
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len)) { vhfWxPendHttp = -2; vhfWxReady = true; return; }
  JsonObject h = doc["hourly"].as<JsonObject>();
  JsonArray tm = h["time"].as<JsonArray>();
  if (h.isNull() || tm.isNull() || tm.size() < 3) { vhfWxPendHttp = -2; vhfWxReady = true; return; }
  const float elev = doc["elevation"] | 0.0f;
  JsonArray t2 = h["temperature_2m"].as<JsonArray>(), r2 = h["relative_humidity_2m"].as<JsonArray>(), ps = h["surface_pressure"].as<JsonArray>();
  JsonArray lt[8], lr[8], lz[8];
  char key[40];
  for (int l = 0; l < 8; l++) {
    snprintf(key, sizeof(key), "temperature_%dhPa", VHF_LEVELS[l]);          lt[l] = h[key].as<JsonArray>();
    snprintf(key, sizeof(key), "relative_humidity_%dhPa", VHF_LEVELS[l]);    lr[l] = h[key].as<JsonArray>();
    snprintf(key, sizeof(key), "geopotential_height_%dhPa", VHF_LEVELS[l]);  lz[l] = h[key].as<JsonArray>();
  }
  for (int i = 0; i < VHF_WX_N; i++) { vhfWxPendIdx[i] = 255; vhfWxPendBase[i] = 0; }
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t t0 = unix - unix % 10800UL;            // içinde bulunduğumuz 3 saatlik dilimin başı
  int filled = 0;
  for (size_t i = 0; i < tm.size(); i++) {
    const uint32_t t = tm[i] | 0u;
    if (t < t0 || (t - t0) % 10800UL != 0) continue;
    const int slot = (int)((t - t0) / 10800UL);
    if (slot >= VHF_WX_N) break;
    // Yerden yukarı noktalar: yer (2 m), sonra yerin en az 100 m üstündeki basınç seviyeleri
    float z[9], N[9];
    int m = 0;
    if (!t2[i].isNull() && !r2[i].isNull() && !ps[i].isNull()) { z[m] = elev + 2.0f; N[m] = vhfRefractivity(t2[i].as<float>(), r2[i].as<float>(), ps[i].as<float>()); m++; }
    for (int l = 0; l < 8; l++) {
      if (lt[l].isNull() || lt[l][i].isNull() || lr[l][i].isNull() || lz[l][i].isNull()) continue;
      const float zz = lz[l][i].as<float>();
      if (zz < elev + 100.0f || (m > 0 && zz < z[m - 1] + 100.0f)) continue;   // ince katmanda küçük ölçüm farkı büyük eğim üretir
      z[m] = zz;
      N[m] = vhfRefractivity(lt[l][i].as<float>(), lr[l][i].as<float>(), (float)VHF_LEVELS[l]);
      m++;
    }
    if (m < 2) continue;
    float worst = 0.0f;
    int base = 0;
    for (int k = 0; k + 1 < m; k++) {
      if (z[k] > elev + 2500.0f) break;                 // yalnızca alt 2,5 km
      const float g = (N[k + 1] - N[k]) / ((z[k + 1] - z[k]) / 1000.0f);
      if (k == 0 || g < worst) { worst = g; base = (int)lroundf(z[k] - elev); }
    }
    vhfWxPendIdx[slot] = (uint8_t)lroundf(vhfTropoIndex(worst) * 10.0f);
    vhfWxPendBase[slot] = (int16_t)(base < 0 ? 0 : base > 9999 ? 9999 : base);
    filled++;
  }
  if (filled < 2) { vhfWxPendHttp = -2; vhfWxReady = true; return; }
  vhfWxPendT0 = t0;
  Serial.printf("VHF DX tropo: %d dilim, simdi %.1f\n", filled, vhfWxPendIdx[0] == 255 ? -1.0f : vhfWxPendIdx[0] / 10.0f);
  vhfWxReady = true;
}

static void vhfWxRequest() {
  if (vhfWxBusy || rptBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || wifiSetupActive) return;
  vhfWxLat = homeLat; vhfWxLon = homeLon;
  vhfWxTriedUnix = (uint32_t)time(nullptr);
  vhfWxBusy = true;
  vhfWxJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Şimdiki dilimin göstergesi (yoksa -1)
static float vhfTropoNow() {
  if (vhfWxFetchedUnix == 0) return -1.0f;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < vhfWxT0) return -1.0f;
  const uint32_t slot = (unix - vhfWxT0) / 10800UL;
  if (slot >= (uint32_t)VHF_WX_N || vhfWxIdx[slot] == 255) return -1.0f;
  return vhfWxIdx[slot] / 10.0f;
}

// ---------- APRS doğrudan duyum ----------
// aprsHandleLine'dan, satır çözüldükten sonra çağrılır (aprsP dolu). Yol: KAYNAK>HEDEF,yol...,qAR,GEÇİT:
static void vhfAprsLine(const char* line) {
  if (!aprsP.hasPos || aprsP.isObject || aprsP.killed) return;
  if (aprsP.symCode == 'O' || aprsP.symCode == '^' || aprsP.symCode == '\'' || aprsP.symCode == 'X' || aprsP.symCode == 'S') return;   // balon, uçak, helikopter, uydu
  if (aprsP.altM != NO_VALUE && aprsP.altM > 2500) return;
  const char* gt = strchr(line, '>');
  const char* colon = strchr(line, ':');
  if (!gt || !colon || gt > colon || colon[1] == '}') return;          // (üçüncü taraf paketleri: yol güvenilmez)
  const char* q = nullptr;
  for (const char* p = gt; p + 4 < colon; p++)
    if (p[0] == ',' && p[1] == 'q' && p[2] == 'A' && (p[3] == 'R' || p[3] == 'O' || p[3] == 'o') && p[4] == ',') { q = p; break; }
  if (!q) return;
  for (const char* p = gt; p < q; p++) if (*p == '*') return;          // bir aktarıcı kullanılmış (ya da TCPIP*): doğrudan değil
  char igate[10];
  size_t n = 0;
  for (const char* p = q + 5; p < colon && *p != ',' && n < sizeof(igate) - 1; p++) igate[n++] = *p;
  igate[n] = 0;
  if (!igate[0] || !strcmp(igate, aprsP.name)) return;
  const int gi = aprsFindStation(igate);
  if (gi < 0 || stations == nullptr || stations[gi].isObject) return;  // geçidin yeri bilinmiyor
  const float km = distanceKm(aprsP.lat, aprsP.lon, stations[gi].lat, stations[gi].lon);
  if (km < VHF_APRS_KM || km > 1500.0f) return;                        // (çok uzak: büyük olasılıkla HF geçidi ya da hatalı konum)
  const uint32_t unix = (uint32_t)time(nullptr);
  int at = -1;
  for (int i = 0; i < vhfAprsCount; i++) if (!strcmp(vhfAprs[i].from, aprsP.name) && !strcmp(vhfAprs[i].igate, igate)) { at = i; break; }
  if (at < 0) at = vhfAprsCount < VHF_APRS_N ? vhfAprsCount++ : VHF_APRS_N - 1;
  memmove(&vhfAprs[1], &vhfAprs[0], sizeof(VhfAprsHit) * at);
  vhfAprs[0].unix = unix;
  vhfAprs[0].km = (uint16_t)lroundf(km);
  snprintf(vhfAprs[0].from, sizeof(vhfAprs[0].from), "%s", aprsP.name);
  snprintf(vhfAprs[0].igate, sizeof(vhfAprs[0].igate), "%s", igate);
  if (at == vhfAprsCount - 1 || at > 0) Serial.printf("VHF DX: APRS dogrudan %s > %s %u km\n", aprsP.name, igate, (unsigned)vhfAprs[0].km);
  vhfDirty = vhfCalcDirty = true;
}

static int vhfAprsRecent() {                            // son 60 dakikadaki doğrudan uzak duyumlar
  const uint32_t unix = (uint32_t)time(nullptr);
  int n = 0;
  for (int i = 0; i < vhfAprsCount; i++) if (unix >= vhfAprs[i].unix && unix - vhfAprs[i].unix <= 3600) n++;
  return n;
}

// ---------- ana döngü ----------
static void vhfService(uint32_t now) {
  if (!vhfLoaded) {
    vhfLoaded = true;
    Preferences prefs;
    prefs.begin("airradar", true);
    vhfAlert = prefs.getUChar("vhfal", 0) % 2;
    prefs.end();
    for (int i = 0; i < VHF_WX_N; i++) vhfWxIdx[i] = 255;
  }
  // Tropo tahmini: indirme bitti mi; sayfa açıkken 3 saatte bir (hata olduysa 10 dakikada bir)
  if (vhfWxReady) {
    vhfWxReady = false;
    vhfWxBusy = false;
    vhfWxHttp = vhfWxPendHttp;
    if (vhfWxPendHttp == 0) {
      memcpy(vhfWxIdx, vhfWxPendIdx, sizeof(vhfWxIdx));
      memcpy(vhfWxBase, vhfWxPendBase, sizeof(vhfWxBase));
      vhfWxT0 = vhfWxPendT0;
      vhfWxFetchedUnix = (uint32_t)time(nullptr);
    }
    vhfDirty = vhfCalcDirty = true;
  }
  if ((screen == SCR_HAM_VHFDX || screen == SCR_PROP_ALL) && !vhfWxBusy) {
    const uint32_t unix = (uint32_t)time(nullptr);
    const uint32_t gap = vhfWxHttp != 0 ? VHF_WX_RETRY_S : VHF_WX_PAGE_S;
    const bool moved = vhfWxFetchedUnix != 0 && (fabs(vhfWxLat - homeLat) > 0.2 || fabs(vhfWxLon - homeLon) > 0.2);
    if (unix > 1700000000UL && (vhfWxTriedUnix == 0 || unix - vhfWxTriedUnix >= gap || (moved && unix - vhfWxTriedUnix >= 60))) vhfWxRequest();
  }
  if ((screen == SCR_HAM_VHFDX || screen == SCR_PROP_ALL) && vhfWxJob && !rptReady && fetchTaskHandle != nullptr) xTaskNotifyGive(fetchTaskHandle);

  // PSK Reporter bağlantısı
  if (!vhfWanted()) {
    if (vhfState != VHF_OFF && vhfState != VHF_CONNECTING) { vhfClient.stop(); vhfState = VHF_OFF; }
  } else {
    if (vhfSpots == nullptr) vhfSpots = (VhfSpot*)ps_malloc(sizeof(VhfSpot) * VHF_MAX);
    if (vhfSpots != nullptr) {
      if (vhfState == VHF_OFF || vhfState == VHF_FAILED) {
        const bool can = WiFi.status() == WL_CONNECTED && fetchTaskHandle != nullptr && !wifiSetupActive && (uint32_t)time(nullptr) > 1700000000UL;
        if (can && (vhfState == VHF_OFF || (int32_t)(now - vhfRetryMs) >= 0)) {
          vhfBuildGrids();
          vhfState = VHF_CONNECTING;
          vhfRetryMs = now + vhfBackoffMs;
          vhfBackoffMs = vhfBackoffMs >= 60000 ? 120000 : vhfBackoffMs * 2;   // 5, 10, 20, 40, 80, 120 s
          vhfJob = true;
          xTaskNotifyGive(fetchTaskHandle);
          vhfDirty = vhfCalcDirty = true;
        }
      } else if (vhfState != VHF_CONNECTING) {
        if (!vhfClient.connected() && vhfClient.available() <= 0) { vhfClient.stop(); vhfState = VHF_FAILED; vhfRetryMs = now + vhfBackoffMs; vhfDirty = vhfCalcDirty = true; }
        else if (now - vhfLastRxMs > 150000UL || (vhfState != VHF_ONLINE && now - vhfStateMs > 20000UL)) {              // yarı açık ya da yanıtsız
          Serial.println("VHF DX: yanit yok, yeniden baglaniliyor");
          vhfClient.stop(); vhfState = VHF_FAILED; vhfRetryMs = now + vhfBackoffMs; vhfDirty = vhfCalcDirty = true;
        } else {
          if (vhfState == VHF_ONLINE && now - vhfLastPingMs > 45000UL) { const uint8_t ping[2] = {0xC0, 0x00}; vhfClient.write(ping, 2); vhfLastPingMs = now; }
          int budget = 4000;
          while (budget-- > 0 && vhfClient.available() > 0) {
            const int c = vhfClient.read();
            if (c < 0) break;
            vhfLastRxMs = now;
            if (vhfHdrState == 0) { vhfPktType = (uint8_t)c; vhfPktLen = 0; vhfLenShift = 0; vhfHdrState = 1; }
            else if (vhfHdrState == 1) {
              vhfPktLen |= (uint32_t)(c & 0x7F) << vhfLenShift;
              vhfLenShift += 7;
              if (!(c & 0x80)) { vhfPktGot = 0; if (vhfPktLen == 0) { vhfHandlePacket(); vhfHdrState = 0; } else vhfHdrState = 2; }
              else if (vhfLenShift > 21) { vhfClient.stop(); vhfState = VHF_FAILED; vhfRetryMs = now + vhfBackoffMs; break; }
            } else {
              if (vhfPktGot < (sizeof(uint8_t) * (900))) vhfPkt[vhfPktGot] = (uint8_t)c;
              vhfPktGot++;
              if (vhfPktGot >= vhfPktLen) { if (vhfPktGot > (sizeof(uint8_t) * (900))) vhfPktGot = (sizeof(uint8_t) * (900)); vhfHandlePacket(); vhfHdrState = 0; }
            }
          }
        }
      }
    }
  }
  // Düzeyler: yeni veri geldiğinde ve dakikada bir (eski duyumlar pencereden düşsün)
  static uint32_t lastCalcMs = 0;
  if (vhfSpots != nullptr && (vhfCalcDirty || now - lastCalcMs > 60000UL)) { vhfCalcDirty = false; lastCalcMs = now; vhfRecompute(true); }
  if (screen == SCR_HAM_VHFDX && (vhfDirty || now - vhfDrawMs > 30000UL) && now - vhfDrawMs > 1500UL) {
    vhfDirty = false;
    vhfDrawMs = now;
    drawVhfBody();
  }
  esService(now);
}

// ---------- ekran ----------
static void vhfAge(uint32_t t, char* out, size_t cap) {
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t s = unix > t ? unix - t : 0;
  if (s < 90) snprintf(out, cap, "%lus", (unsigned long)s);
  else if (s < 5400) snprintf(out, cap, "%lum", (unsigned long)(s / 60));
  else snprintf(out, cap, "%luh", (unsigned long)(s / 3600));
}

static void drawVhfBody() {
  char buf[128], age[12];
  esCompute();                                          // 70_vhfdx_es.ino
  lcd.fillRect(MARGIN + 1, 44, 468, 356, TFT_BLACK);
  // Bant kutuları
  for (int b = 0; b < VHF_BANDS; b++) {
    const int x = b == 0 ? 20 : 245;
    const int lvl = vhfLevel[b];
    const uint16_t col = lvl == 2 ? uiRgb(255, 90, 90) : lvl == 1 ? (uint16_t)TFT_YELLOW : greenDim;
    uiKutu(x, 48, 215, 84, 0, lvl ? col : greenDim);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString(VHF_BAND_NAME[b], x + 10, 56);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(col, TFT_BLACK);
    lcd.drawString(vhfState != VHF_ONLINE && vhfCount == 0 ? "--" : lvl == 2 ? tr("OPEN") : lvl == 1 ? tr("ACTIVE") : tr("QUIET"), x + 205, 56);
    lcd.setTextSize(1);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("far (> %u km) in 15 min: %d"), (unsigned)VHF_FAR_KM[b], vhfFarN[b]);
    lcd.drawString(buf, x + 10, 84);
    if (vhfFarN[b]) snprintf(buf, sizeof(buf), tr("longest %u km  %s"), (unsigned)vhfFarMax[b], vhfPathGuess(b, vhfFarMax[b], false));
    else snprintf(buf, sizeof(buf), tr("no long paths heard near you"));
    lcd.setTextColor(vhfFarN[b] ? (uint16_t)TFT_WHITE : greenDim, TFT_BLACK);
    lcd.drawString(buf, x + 10, 100);
    const bool es = esBoxLine(b, buf, sizeof(buf));
    lcd.setTextColor(es ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
    lcd.drawString(es ? buf : b == 0 ? tr("Es season: May-Aug, also Dec") : tr("Es rare; tropo with high pressure"), x + 10, 116);
  }
  // Tropo göstergesi ve 72 saatlik çubuklar
  const float now = vhfTropoNow();
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("TROPO INDEX (refractivity gradient, your location)"), 20, 142);
  lcd.setTextSize(2);
  if (now < 0) { lcd.setTextColor(greenDim, TFT_BLACK); lcd.drawString(vhfWxBusy ? tr("downloading...") : vhfWxHttp ? tr("no data") : "--", 20, 156); }
  else {
    snprintf(buf, sizeof(buf), "%.1f %s", now, vhfTropoWord(now));
    lcd.setTextColor(vhfTropoColor(now), TFT_BLACK);
    lcd.drawString(buf, 20, 156);
  }
  const int bx = 20, by = 182, bh = 48, bw = 18;
  lcd.drawRect(bx - 1, by - 1, VHF_WX_N * bw + 2, bh + 2, greenDim);
  lcd.setTextSize(1);
  if (vhfWxFetchedUnix != 0) {
    const uint32_t unix = (uint32_t)time(nullptr);
    int dayN = 0;
    for (int i = 0; i < VHF_WX_N; i++) {
      if (vhfWxIdx[i] == 255) continue;
      const float v = vhfWxIdx[i] / 10.0f;
      const int h = 2 + (int)lroundf(v / 10.0f * (bh - 2));
      lcd.fillRect(bx + i * bw + 1, by + bh - h, bw - 2, h, vhfTropoColor(v));
      const uint32_t t = vhfWxT0 + (uint32_t)i * 10800UL;
      if (unix >= t && unix < t + 10800UL) lcd.drawRect(bx + i * bw, by, bw, bh, TFT_WHITE);   // şimdi
      if ((t + (uint32_t)lround(homeLon / 15.0) * 3600UL) % 86400UL < 10800UL && i > 0) {       // yerel gün başı (boylamdan)
        lcd.drawFastVLine(bx + i * bw, by + bh + 1, 5, green);
        lcd.setTextDatum(top_left);
        lcd.setTextColor(greenDim, TFT_BLACK);
        snprintf(buf, sizeof(buf), "+%dd", ++dayN);
        lcd.drawString(buf, bx + i * bw + 3, by + bh + 2);
      }
    }
    lcd.setTextDatum(top_right);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("3 h steps, 72 h"), 460, 142);
    const uint32_t slot = unix >= vhfWxT0 ? (unix - vhfWxT0) / 10800UL : 0;
    if (slot < (uint32_t)VHF_WX_N && vhfWxIdx[slot] != 255 && now >= 2.0f) { snprintf(buf, sizeof(buf), tr("layer from %d m above ground"), (int)vhfWxBase[slot]); lcd.drawString(buf, 460, 160); }
  }
  // APRS doğrudan duyum
  lcd.setTextDatum(top_left);
  const int an = vhfAprsRecent();
  if (an > 0) {
    vhfAge(vhfAprs[0].unix, age, sizeof(age));
    snprintf(buf, sizeof(buf), tr("APRS direct > %u km (60 min): %d   last %s > %s %u km, %s ago"), (unsigned)VHF_APRS_KM, an, vhfAprs[0].from, vhfAprs[0].igate, (unsigned)vhfAprs[0].km, age);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  } else {
    snprintf(buf, sizeof(buf), tr("APRS direct > %u km (60 min): none%s"), (unsigned)VHF_APRS_KM, (aprsState == APRS_ONLINE) ? "" : tr("  (APRS not connected)"));
    lcd.setTextColor(greenDim, TFT_BLACK);
  }
  lcd.drawString(buf, 20, 250);
  // Son duyumlar
  lcd.drawFastHLine(20, 264, 440, greenDim);
  int row = 0;
  for (int i = 0; i < vhfCount && row < 6; i++) {
    const VhfSpot& s = vhfSpots[i];
    if (s.km < 150) continue;                           // yerel trafik listeyi doldurmasın
    vhfAge(s.unix, age, sizeof(age));
    const bool far = !s.ms && s.km >= VHF_FAR_KM[s.band] && s.km <= VHF_MAX_KM[s.band];
    snprintf(buf, sizeof(buf), "%-3s %-6.6s %-9.9s %-4.4s > %-9.9s %-4.4s %+3d %5ukm %-6s %s", s.band == VHF_B6 ? "6m" : "2m", s.mode, s.tx, s.txLoc, s.rx, s.rxLoc, (int)s.snr, (unsigned)s.km, vhfPathGuess(s.band, s.km, s.ms), age);
    lcd.setTextColor(far ? (uint16_t)TFT_WHITE : green, TFT_BLACK);
    lcd.drawTablo(buf, 20, 270 + row * 15);
    row++;
  }
  if (row == 0) {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(vhfState == VHF_ONLINE ? tr("listening: no signals over 150 km to or from your area yet") : tr("signals heard in or from your area appear here"), 20, 270);
  }
  // Durum ve kaynak satırları
  lcd.setTextDatum(top_center);
  uint16_t color = green;
  if (WiFi.status() != WL_CONNECTED)      { snprintf(buf, sizeof(buf), tr("PSK Reporter: needs WiFi")); color = greenDim; }
  else if (vhfState == VHF_ONLINE)        snprintf(buf, sizeof(buf), tr("PSK Reporter: live, %d squares around %s, %lu reports"), vhfGridN, vhfGridN ? vhfGrids[vhfGridN / 2] : "?", (unsigned long)vhfMsgs);
  else if (vhfState == VHF_FAILED)        { snprintf(buf, sizeof(buf), tr("PSK Reporter: no connection, retrying")); color = TFT_YELLOW; }
  else                                    snprintf(buf, sizeof(buf), tr("PSK Reporter: connecting..."));
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 364);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("data: PSK Reporter (N1DQ), MQTT feed by M0LTE - weather: Open-Meteo.com"), 240, 378);
  lcd.drawString(vhfAlert ? tr("ALERT: sound when a band opens; stays connected in the background") : tr("rough guide only: the index is not a forecast map"), 240, 390);
}

const int VDB_X = 20, VDB_DX = 111, VDB_W = 107;        // alt düğmeler: ALERT, UPDATE, ES CLOUDS, BACK

static void drawVhfDx() {
  uiTitle(tr("VHF DX"));
  if (vhfSpots != nullptr) vhfRecompute(false);
  drawVhfBody();
  vhfDrawMs = millis();
  uiButton(VDB_X, SATB_Y, VDB_W, SATB_H, vhfAlert ? tr("ALERT ON") : tr("ALERT OFF"), vhfAlert != 0);
  uiButton(VDB_X + VDB_DX, SATB_Y, VDB_W, SATB_H, tr("UPDATE"), vhfWxBusy);
  uiButton(VDB_X + 2 * VDB_DX, SATB_Y, VDB_W, SATB_H, tr("ES CLOUDS"), false);
  uiButton(VDB_X + 3 * VDB_DX, SATB_Y, VDB_W, SATB_H, tr("BACK"), false);
}

static void vhfTap(int x, int y) {
  if (inRect(x, y, VDB_X + 3 * VDB_DX, SATB_Y, VDB_W, SATB_H)) { showScreen(SCR_PROP_MENU); return; }
  if (inRect(x, y, VDB_X + 2 * VDB_DX, SATB_Y, VDB_W, SATB_H)) { showScreen(SCR_HAM_ES); return; }
  if (inRect(x, y, VDB_X + VDB_DX, SATB_Y, VDB_W, SATB_H)) {
    const uint32_t unix = (uint32_t)time(nullptr);
    if (vhfWxTriedUnix == 0 || unix - vhfWxTriedUnix >= 60) { vhfWxRequest(); drawVhfDx(); }      // elle: dakikada en çok bir
    return;
  }
  if (inRect(x, y, VDB_X, SATB_Y, VDB_W, SATB_H)) {
    vhfAlert = (uint8_t)!vhfAlert;
    lcd.fillScreen(TFT_BLACK);                          // (kayıt sırasında ekran titrer)
    vhfSave();
    drawVhfDx();
  }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_70_vhfdx() {
  vhfPkt = (uint8_t*)memTab((sizeof(uint8_t) * (900)));
  mt10_pkt = (uint8_t*)memTab((sizeof(uint8_t) * (2048)));
  mt11_url = (char*)memTab((sizeof(char) * (900)));
}