// 66_planor_balon.ino - planörler (Open Glider Network) ve balonlar (SondeHub): uçak radarında ek hedefler (v5.39)
//
// İkisi de uçak radarına AircraftPoint olarak eklenir (src = AC_SRC_OGN / AC_SRC_SONDE); çizim, liste ve ayrıntı sayfası
// uçaklarınkiyle ortaktır. Ek hedefler her ADS-B uygulamasında (applyPendingData) kendi tablolarından yeniden yazılır
// (xtInject); tahmini sürdürme (coasting) onlara uygulanmaz. Ayrıntı sayfası bu hedefler için güzergâh sorgusu YAPMAZ
// (cihaz kimliği başka servislere gönderilmez).
//
// PLANÖRLER (OGN, glidernet.org). Veri ODbL lisanslıdır. Kurallar (glidernet.org/ogn-data-usage, 2026-12-14'te okundu):
//   * cihaz veritabanındaki (DDB) gizlilik seçimlerine uyulur,
//   * 24 saatten eski veri dağıtılmaz (burada en çok OGN_STALE_MS tutulur, hiçbir yere aktarılmaz).
// Buradaki uygulama: bir hedef ancak DDB'ye SORULDUKTAN SONRA gösterilir.
//   * DDB'de "tracked = N" (izlenmek istemiyorum): hiç gösterilmez.
//   * DDB'de yok, ya da "identified = N": tescilsiz ve adsız gösterilir (yalnızca türü).
//   * Paketin kendi bayrağında "stealth" ya da "no-track" varsa: atılır (alıcılar zaten iletmez; ikinci güvence).
//   * DDB'ye ulaşılamıyorsa hedefler gizli kalır (gizlilik önce gelir).
// Bağlantı: aprs.glidernet.org:14580, salt okunur giriş (pass -1), "r/enlem/boylam/km" süzgeci (radar menzili, en çok
// OGN_RANGE_MAX_KM). Yalnızca OGN açıkken (varsayılan KAPALI, NVS "ogn") ve RADAR modunda ya da bu sayfa açıkken.
// DDB: http://ddb.glidernet.org/download/?j=1&t=1&device_id=... ile yalnızca görülen cihazlar sorulur (en çok
// OGN_DDB_BATCH kimlik, en sık OGN_DDB_GAP_MS'de bir); cevaplar bellekte tutulur, aynı cihaz yeniden sorulmaz.
//
// BALONLAR (SondeHub, sondehub.org). Veri CC BY-SA 2.0. API sayfası uygulamalardan DÜZENLİ SORGU YAPMAMALARINI ister
// (canlı veri için WebSocket üzerinden MQTT önerir). Bu yüzden SondeHub'a YALNIZCA kullanıcı UPDATE'e basınca ve en çok
// SONDE_MIN_GAP_S'de bir sorulur; kendiliğinden yenileme, arka plan sorgusu ve sayfa açılışında sorgu YOKTUR. Bunu
// değiştirme. İniş tahmini (predictions) kullanılmaz: o servis için önce SondeHub'a yazmak gerekir.
// Gösterilen konum son bilinen konumdur; radarda duyulduktan sonra SONDE_RADAR_S boyunca durur.

#define OGN_HOST "aprs.glidernet.org"
const uint16_t OGN_PORT = 14580;
#define OGN_DDB_URL_FMT "http://ddb.glidernet.org/download/?j=1&t=1&device_id=%s"
#define SONDE_URL_FMT     "https://api.v2.sondehub.org/sondes?lat=%.3f&lon=%.3f&distance=%d&last=%d"
#define SONDE_AMA_URL_FMT "https://api.v2.sondehub.org/amateur?lat=%.3f&lon=%.3f&distance=%d&last=%d"

const int      OGN_MAX = 40, OGN_DDB_MAX = 64, OGN_DDB_BATCH = 12, OGN_RANGE_MAX_KM = 150;
const uint32_t OGN_STALE_MS = 120000UL, OGN_DDB_GAP_MS = 20000UL, OGN_DDB_RETRY_MS = 120000UL, OGN_KEEPALIVE_MS = 240000UL;
const int      SONDE_MAX = 12, SONDE_DIST_KM = 300;
const uint32_t SONDE_LAST_S = 3UL * 3600UL, SONDE_MIN_GAP_S = 600UL, SONDE_RADAR_S = 900UL;
enum { OGN_OFF = 0, OGN_CONNECTING, OGN_ONLINE };
enum { DDB_ASKED = 1, DDB_NOT_REG, DDB_REG };           // (bellekte olmayan cihaz: henüz sorulmadı)

struct OgnTarget {
  char     id[7];                                       // cihaz adresi (6 onaltılık hane); ekranda gösterilmez
  uint8_t  addrType, acType;                            // adres türü (1 ICAO, 2 FLARM, 3 OGN), hava aracı türü (1 planör ...)
  float    lat, lon;
  int      altFt, climbFpm;
  float    speedKt, trackDeg;
  uint32_t ms;                                          // son duyulma
};
struct OgnDdbRec {
  char     id[7];
  uint8_t  state;                                       // DDB_ASKED / DDB_NOT_REG / DDB_REG
  bool     tracked, identified;
  char     reg[10], cn[4], model[20];
  uint32_t ms;
};
struct SondeRec {
  char     serial[12], type[12];
  bool     amateur;
  float    lat, lon, velV, velH, heading, freqMHz;      // velV m/s (+ yükseliyor); bilinmeyenler NAN
  int      altM;
  uint32_t unix;                                        // konumun zamanı
  float    tempC, humPct, presHpa, battV;               // sondanın ölçümleri (v5.43); bilinmeyenler NAN
  int8_t   sats;                                        // GPS uydu sayısı; -1: bilinmiyor
  uint8_t  src;                                         // son konumun kaynağı: 0 SondeHub, 1 APRS-IS
};
enum { SONDE_SRC_HUB = 0, SONDE_SRC_APRS = 1 };

// (tablolar PSRAM'de, v5.48.1: xtMem ayırır; iç RAM şifreli bağlantılara kalsın)
static OgnTarget* ognTab = nullptr;                     // OGN_MAX kayıt
static int        ognN = 0;
static OgnDdbRec* ognDdb = nullptr;                     // OGN_DDB_MAX kayıt
static int        ognDdbN = 0;
static bool       ognOn = false, ognLoaded = false;     // NVS "ogn" (varsayılan kapalı)
static WiFiClient ognClient;
static volatile int ognState = OGN_OFF;
static char       ognLogin[128] = "";
static uint32_t   ognNextTryMs = 0, ognLastRxMs = 0, ognKeepMs = 0, ognOnlineMs = 0, ognDdbMs = 0, ognExpireMs = 0;
static int        ognFilterKm = 0;
static float      ognFilterLat = 0, ognFilterLon = 0;
static uint32_t   ognPackets = 0;
static int        ognDdbHttp = 0;                       // son DDB sorgusunun sonucu (0: iyi)
static char       ognDdbAsk[OGN_DDB_BATCH][7];          // sorulan kimlikler (indirme görevi okur)
static int        ognDdbAskN = 0;
static OgnDdbRec* ognDdbPend = nullptr;            // indirme görevinin yazdığı cevap
static int        ognDdbPendN = 0, ognDdbPendHttp = 0;
static volatile bool ognDdbBusy = false, ognDdbReady = false;

static SondeRec*  sondes = nullptr;                     // SONDE_MAX kayıt
static SondeRec*  sondePend = nullptr;
static int        sondeN = 0, sondePendN = 0, sondeHttp = 0, sondePendHttp = 0;
static uint32_t   sondeFetchedUnix = 0, sondeTriedUnix = 0;
static volatile bool sondeBusy = false, sondeReady = false;
static bool       xtDirty = false;                      // sayfa yenilensin
static uint32_t   xtDrawMs = 0;

// ---------- ortak yardımcılar ----------
static const char* ognTypeShort(int t) {
  static const char* const N[16] = {"OTHER", "GLIDER", "TOW", "HELI", "CHUTE", "DROP", "HANG", "PARA", "POWER", "JET", "OTHER", "BALLOON", "AIRSHIP", "UAV", "GROUND", "STATIC"};
  return N[t & 15];
}

static const char* ognTypeCode(int t) {
  static const char* const N[16] = {"OTH", "GLID", "TOW", "HELI", "CHUT", "DROP", "HANG", "PARA", "PWR", "JET", "OTH", "BALL", "SHIP", "UAV", "GND", "STAT"};
  return N[t & 15];
}

static const char* ognTypeLong(int t) {
  static const char* const N[16] = {"Other aircraft", "Glider / motor glider", "Tow plane", "Helicopter", "Parachute", "Drop plane", "Hang glider", "Paraglider",
                                    "Powered aircraft", "Jet aircraft", "Other aircraft", "Balloon", "Airship", "Unmanned aircraft", "Ground vehicle", "Static object"};
  return N[t & 15];
}

static void ognSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("ogn", ognOn ? 1 : 0);
  prefs.end();
}

static void* xtAlloc(size_t n) {
  void* p = ps_malloc(n);
  if (p == nullptr) p = malloc(n);
  if (p != nullptr) memset(p, 0, n);
  return p;
}

// Planör ve balon tablolarını bir kez ayırır
static bool xtMem() {
  if (ognTab == nullptr)    ognTab = (OgnTarget*)xtAlloc(sizeof(OgnTarget) * OGN_MAX);
  if (ognDdb == nullptr)    ognDdb = (OgnDdbRec*)xtAlloc(sizeof(OgnDdbRec) * OGN_DDB_MAX);
  if (sondes == nullptr)    sondes = (SondeRec*)xtAlloc(sizeof(SondeRec) * SONDE_MAX);
  if (sondePend == nullptr) sondePend = (SondeRec*)xtAlloc(sizeof(SondeRec) * SONDE_MAX);
  return ognTab && ognDdb && sondes && sondePend;
}

static void ognLoad() {
  xtMem();
  if (ognLoaded) return;
  ognLoaded = true;
  Preferences prefs;
  prefs.begin("airradar", true);
  ognOn = prefs.getUChar("ogn", 0) != 0;
  prefs.end();
}

// ---------- OGN: cihaz veritabanı (gizlilik) ----------
static int ognDdbFind(const char* id) {
  for (int i = 0; i < ognDdbN; i++) {
    if (!strcmp(ognDdb[i].id, id)) return i;
  }
  return -1;
}

// Hedef gösterilebilir mi: 0 hayır (sorulmadı / cevap bekleniyor), -1 hayır (sahibi izlenmek istemiyor), 1 adsız, 2 kimliğiyle
static int ognShowState(const char* id) {
  const int d = ognDdbFind(id);
  if (d < 0 || ognDdb[d].state == DDB_ASKED) return 0;
  if (ognDdb[d].state == DDB_NOT_REG) return 1;
  if (!ognDdb[d].tracked) return -1;
  return ognDdb[d].identified ? 2 : 1;
}

// Bellekte yer açar (doluysa en eski kaydın yerine) ve kaydın sırasını döner
static int ognDdbSlot(const char* id, uint32_t now) {
  int i = ognDdbFind(id);
  if (i >= 0) return i;
  if (ognDdbN < OGN_DDB_MAX) i = ognDdbN++;
  else {
    i = 0;
    for (int k = 1; k < OGN_DDB_MAX; k++) if ((int32_t)(ognDdb[k].ms - ognDdb[i].ms) < 0) i = k;
  }
  memset(&ognDdb[i], 0, sizeof(OgnDdbRec));
  snprintf(ognDdb[i].id, sizeof(ognDdb[i].id), "%s", id);
  ognDdb[i].ms = now;
  return i;
}

// Düz HTTP ile indirir (DDB https değil http ile belgelenmiştir); tileBuf'a yazar
static int ognHttpGet(const char* url, size_t& len) {
  len = 0;
  WiFiClient client;
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(USER_AGENT);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    MemStream ms;
    ms.data = tileBuf;
    ms.cap  = TILE_BUF_SIZE;
    const int written = http.writeToStream(&ms);
    if (ms.overflow || written < 0) code = -3;
    else                            len = ms.len;
  }
  http.end();
  return code;
}

// "Y" / "N" / true / false
static bool ognYes(JsonVariantConst v) {
  if (v.is<bool>()) return v.as<bool>();
  const char* s = v | "";
  return s[0] == 'Y' || s[0] == 'y' || s[0] == '1';
}

// Arka plan görevinde: sorulan kimliklerin DDB kayıtları. Cevapta olmayan kimlik "kayıtlı değil" demektir.
static void ognDdbRun() {
  ognDdbPendN = 0;
  ognDdbPendHttp = 0;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr || ognDdbAskN <= 0) { ognDdbPendHttp = -1; ognDdbReady = true; return; }
  char ids[OGN_DDB_BATCH * 7 + 4];
  size_t n = 0;
  ids[0] = 0;
  for (int i = 0; i < ognDdbAskN; i++) n += (size_t)snprintf(ids + n, sizeof(ids) - n, "%s%s", i ? "," : "", ognDdbAsk[i]);
  char url[sizeof(OGN_DDB_URL_FMT) + sizeof(ids)];
  snprintf(url, sizeof(url), OGN_DDB_URL_FMT, ids);
  size_t len = 0;
  const int code = ognHttpGet(url, len);
  if (code != HTTP_CODE_OK) { ognDdbPendHttp = code != 0 ? code : -1; ognDdbReady = true; return; }
  if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
  tileBuf[len] = 0;
  JsonDocument doc(&psramAllocator);
  if (deserializeJson(doc, (const char*)tileBuf, len)) { ognDdbPendHttp = -2; ognDdbReady = true; return; }
  JsonArrayConst arr = doc["devices"].is<JsonArrayConst>() ? doc["devices"].as<JsonArrayConst>() : doc.as<JsonArrayConst>();
  if (arr.isNull()) { ognDdbPendHttp = -2; ognDdbReady = true; return; }
  for (JsonObjectConst d : arr) {
    if (ognDdbPendN >= OGN_DDB_BATCH) break;
    const char* id = d["device_id"] | "";
    bool asked = false;
    for (int i = 0; i < ognDdbAskN; i++) if (!strcasecmp(ognDdbAsk[i], id)) asked = true;
    if (!asked) continue;                               // (sormadığımız bir kayıt: kullanılmaz)
    OgnDdbRec& r = ognDdbPend[ognDdbPendN++];
    memset(&r, 0, sizeof(r));
    for (int k = 0; k < 6 && id[k]; k++) r.id[k] = (char)toupper((unsigned char)id[k]);
    r.state = DDB_REG;
    r.tracked = ognYes(d["tracked"]);
    r.identified = ognYes(d["identified"]);
    potaText(d["registration"] | "", r.reg, sizeof(r.reg));
    potaText(d["cn"] | "", r.cn, sizeof(r.cn));
    potaText(d["aircraft_model"] | "", r.model, sizeof(r.model));
  }
  Serial.printf("OGN DDB: %d soruldu, %d kayitli\n", ognDdbAskN, ognDdbPendN);
  ognDdbReady = true;
}

// Ana döngüden: cevabı belleğe işler; sorulmamış cihaz varsa yeni sorgu ister
static void ognDdbService(uint32_t now) {
  if (ognDdbReady) {
    ognDdbReady = false;
    ognDdbBusy = false;
    ognDdbHttp = ognDdbPendHttp;
    for (int i = 0; i < ognDdbAskN; i++) {
      const int k = ognDdbFind(ognDdbAsk[i]);
      if (k < 0) continue;
      if (ognDdbPendHttp != 0) {                        // sorgu olmadı: kayıt silinir, sonra yeniden sorulur (o zamana dek gizli)
        ognDdb[k] = ognDdb[ognDdbN - 1];
        ognDdbN--;
        continue;
      }
      ognDdb[k].state = DDB_NOT_REG;
      for (int j = 0; j < ognDdbPendN; j++) {
        if (strcmp(ognDdbPend[j].id, ognDdbAsk[i]) != 0) continue;
        const uint32_t ms = ognDdb[k].ms;
        ognDdb[k] = ognDdbPend[j];
        ognDdb[k].ms = ms;
      }
    }
    ognDdbAskN = 0;
    ognDdbMs = now;
    xtDirty = true;
  }
  if (ognDdbBusy || ognState != OGN_ONLINE || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED) return;
  if (ognDdbMs != 0 && now - ognDdbMs < (ognDdbHttp != 0 ? OGN_DDB_RETRY_MS : OGN_DDB_GAP_MS)) return;
  ognDdbAskN = 0;
  for (int i = 0; i < ognN && ognDdbAskN < OGN_DDB_BATCH; i++) {
    if (ognDdbFind(ognTab[i].id) >= 0) continue;
    const int k = ognDdbSlot(ognTab[i].id, now);
    ognDdb[k].state = DDB_ASKED;
    snprintf(ognDdbAsk[ognDdbAskN], sizeof(ognDdbAsk[0]), "%s", ognTab[i].id);
    ognDdbAskN++;
  }
  if (ognDdbAskN == 0) return;
  ognDdbBusy = true;
  ognDdbJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// ---------- OGN: bağlantı ve paketler ----------
static int ognRangeKm() {
  const int km = (int)lroundf(rangeKm);
  return km < 10 ? 10 : km > OGN_RANGE_MAX_KM ? OGN_RANGE_MAX_KM : km;
}

static bool ognWanted() {
  ognLoad();
  return ognOn && !wifiSetupActive && (appMode == MODE_RADAR || screen == SCR_GLIDERS);
}

// Arka plan görevinde: bağlan ve giriş satırını gönder
static void ognConnect() {
  ognClient.stop();
  bool ok = false;
  if (WiFi.status() == WL_CONNECTED && ognClient.connect(OGN_HOST, OGN_PORT, 6000)) {
    ognClient.print(ognLogin);
    ok = true;
  }
  Serial.printf("OGN %s:%u: %s\n", OGN_HOST, (unsigned)OGN_PORT, ok ? "baglandi" : "baglanamadi");
  ognState = ok ? OGN_ONLINE : OGN_OFF;
}

static int ognHexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// "ddmm.mm" (enlem, dd = 2) ya da "dddmm.mm" (boylam, dd = 3) -> derece; hatalıysa NAN
static float ognDegMin(const char* s, int degDigits) {
  for (int i = 0; i < degDigits + 5; i++) {
    if (i == degDigits + 2) { if (s[i] != '.') return NAN; }
    else if (!isdigit((unsigned char)s[i])) return NAN;
  }
  int deg = 0;
  for (int i = 0; i < degDigits; i++) deg = deg * 10 + (s[i] - '0');
  const float mn = (s[degDigits] - '0') * 10 + (s[degDigits + 1] - '0') + ((s[degDigits + 3] - '0') * 10 + (s[degDigits + 4] - '0')) / 100.0f;
  if (mn >= 60.0f) return NAN;
  return deg + mn / 60.0f;
}

// Sunucudan gelen bir satır. Hava aracı işaretiyse tabloya işler (true). Alıcı işaretleri, sunucu satırları, gizlilik
// bayrağı taşıyan paketler ve yerdeki sabit nesneler atılır.
// Örnek: FLRDD89C9>OGFLR,qAS,LIDH:/115054h4543.22N/01132.84E'260/072/A=002542 !W10! id06DD89C9 +198fpm -0.8rot 7.0dB
static bool ognLine(const char* line, uint32_t now) {
  if (line[0] == '#') return false;
  const char* colon = strchr(line, ':');
  if (colon == nullptr || colon - line > 80) return false;
  for (const char* p = line; p < colon - 4; p++) if (!strncmp(p, "TCPIP", 5) || !strncmp(p, ",qAC", 4)) return false;   // alıcının kendi işareti
  const char* b = colon + 1;
  if (b[0] != '/' || strlen(b) < 27 || b[7] != 'h') return false;
  float lat = ognDegMin(b + 8, 2), lon = ognDegMin(b + 17, 3);
  const char ns = b[15], ew = b[25];
  if (isnan(lat) || isnan(lon) || (ns != 'N' && ns != 'S') || (ew != 'E' && ew != 'W')) return false;
  const char* rest = b + 27;
  const char* idp = strstr(rest, "id");
  while (idp != nullptr) {                              // "id" + 8 onaltılık hane
    bool hex = true;
    for (int i = 2; i < 10; i++) if (ognHexVal(idp[i]) < 0) { hex = false; break; }
    if (hex && (idp == rest || idp[-1] == ' ')) break;
    idp = strstr(idp + 2, "id");
  }
  if (idp == nullptr) return false;
  const int flags = ognHexVal(idp[2]) * 16 + ognHexVal(idp[3]);
  if (flags & 0xC0) return false;                       // stealth / no-track: gösterilmez
  const int acType = (flags >> 2) & 0x0F, addrType = flags & 3;
  if (acType == 14 || acType == 15) return false;       // yer aracı, sabit nesne
  char id[7];
  for (int i = 0; i < 6; i++) id[i] = (char)toupper((unsigned char)idp[4 + i]);
  id[6] = 0;
  const char* w = strstr(rest, "!W");                   // konumun üçüncü ondalık hanesi (dakikanın binde biri)
  if (w != nullptr && isdigit((unsigned char)w[2]) && isdigit((unsigned char)w[3]) && w[4] == '!') {
    lat += (w[2] - '0') / 60000.0f;
    lon += (w[3] - '0') / 60000.0f;
  }
  if (ns == 'S') lat = -lat;
  if (ew == 'W') lon = -lon;
  float track = -1, speed = 0;
  if (isdigit((unsigned char)rest[0]) && isdigit((unsigned char)rest[1]) && isdigit((unsigned char)rest[2]) && rest[3] == '/' &&
      isdigit((unsigned char)rest[4]) && isdigit((unsigned char)rest[5]) && isdigit((unsigned char)rest[6])) {
    track = (float)atoi(rest);
    speed = (float)atoi(rest + 4);
    if (track >= 360.0f) track -= 360.0f;
  }
  int altFt = ALT_UNKNOWN, climb = NO_VALUE;
  const char* a = strstr(rest, "/A=");
  if (a != nullptr && (isdigit((unsigned char)a[3]) || a[3] == '-')) altFt = atoi(a + 3);
  const char* f = strstr(idp, "fpm");
  if (f != nullptr) {
    const char* q = f;
    while (q > idp && (isdigit((unsigned char)q[-1]) || q[-1] == '+' || q[-1] == '-')) q--;
    if (q < f) climb = atoi(q);
  }

  int k = -1;
  for (int i = 0; i < ognN; i++) if (!strcmp(ognTab[i].id, id)) k = i;
  if (k < 0) {
    if (ognN < OGN_MAX) k = ognN++;
    else {                                              // dolu: en uzaktakinin yerine, ama yalnızca yenisi daha yakınsa
      float farKm = -1;
      for (int i = 0; i < ognN; i++) {
        const float d = distanceKm(homeLat, homeLon, ognTab[i].lat, ognTab[i].lon);
        if (d > farKm) { farKm = d; k = i; }
      }
      if (distanceKm(homeLat, homeLon, lat, lon) >= farKm) return false;
    }
    memset(&ognTab[k], 0, sizeof(OgnTarget));
    snprintf(ognTab[k].id, sizeof(ognTab[k].id), "%s", id);
  }
  OgnTarget& t = ognTab[k];
  t.addrType = (uint8_t)addrType;
  t.acType = (uint8_t)acType;
  t.lat = lat;
  t.lon = lon;
  t.altFt = altFt;
  t.climbFpm = climb;
  t.speedKt = speed;
  t.trackDeg = speed >= 2.0f ? track : -1.0f;
  t.ms = now ? now : 1;
  ognPackets++;
  xtDirty = true;
  return true;
}

static char* mt7_line = nullptr;   // 5.52: aşağıdaki işlevin line[320] tamponu, PSRAM'de
static void ognService(uint32_t now) {
  char* const line = mt7_line;   // 5.52: PSRAM (memInit)
  static size_t lineLen = 0;
  if (!ognWanted()) {
    if (ognState == OGN_ONLINE) {
      ognClient.stop();
      ognState = OGN_OFF;
      xtDirty = true;
    }
    if (ognState == OGN_OFF && ognN > 0) { ognN = 0; xtDirty = true; }     // kapalıyken hiçbir hedef tutulmaz
    return;
  }
  static int lastState = OGN_OFF;
  if (ognState != lastState) {
    lastState = ognState;
    xtDirty = true;
    if (ognState == OGN_ONLINE) { ognLastRxMs = now; ognKeepMs = now; ognOnlineMs = now; lineLen = 0; }
  }
  if (ognState == OGN_ONLINE) {
    const bool filterChanged = ognFilterKm != ognRangeKm() || ognFilterLat != (float)homeLat || ognFilterLon != (float)homeLon;
    if (filterChanged && now - ognOnlineMs >= 30000UL) {                    // yeni menzil / konum: yeni süzgeçle yeniden bağlan
      ognClient.stop();
      ognState = OGN_OFF;
      ognNextTryMs = now;
    } else if (!ognClient.connected() || now - ognLastRxMs > 90000UL) {     // sunucu en geç 20 saniyede bir satır yollar
      ognClient.stop();
      ognState = OGN_OFF;
      ognNextTryMs = now + 15000UL;
    } else {
      int budget = 3000;
      while (budget-- > 0 && ognClient.available() > 0) {
        const int c = ognClient.read();
        if (c < 0) break;
        ognLastRxMs = now;
        if (c == '\n') {
          if (lineLen > 0 && line[lineLen - 1] == '\r') lineLen--;
          line[lineLen] = 0;
          if (lineLen > 0) ognLine(line, now);
          lineLen = 0;
        } else if (lineLen < (sizeof(char) * (320)) - 1) line[lineLen++] = (char)c;
      }
      if (now - ognKeepMs >= OGN_KEEPALIVE_MS) {        // salt okunur istemci de arada bir satır yollar
        ognKeepMs = now;
        ognClient.print("#keepalive\r\n");
      }
    }
  }
  if (ognState == OGN_OFF && fetchTaskHandle != nullptr && WiFi.status() == WL_CONNECTED && (int32_t)(now - ognNextTryMs) >= 0) {
    ognFilterLat = (float)homeLat;
    ognFilterLon = (float)homeLon;
    ognFilterKm = ognRangeKm();
    char macs[24], tail[8] = "";                        // salt okunur giriş adı: çağrı işareti değil, cihaza özgü bir ad (MAC'in son altı hanesi)
    snprintf(macs, sizeof(macs), "%s", WiFi.macAddress().c_str());
    int tn = 0;
    for (int i = (int)strlen(macs) - 1; i >= 0 && tn < 6; i--) if (isxdigit((unsigned char)macs[i])) tail[tn++] = (char)toupper((unsigned char)macs[i]);
    tail[tn] = 0;
    snprintf(ognLogin, sizeof(ognLogin), "user HD%s pass -1 vers HamDeckESP32 %s filter r/%.4f/%.4f/%d\r\n", tail[0] ? tail : "000000", FW_VERSION, homeLat, homeLon, ognFilterKm);
    ognNextTryMs = now + 30000UL;
    ognState = OGN_CONNECTING;
    ognJob = true;
    xTaskNotifyGive(fetchTaskHandle);
  }
  if (now - ognExpireMs >= 10000UL) {                   // eskileri at
    ognExpireMs = now;
    for (int i = 0; i < ognN; ) {
      if (now - ognTab[i].ms > OGN_STALE_MS) { ognTab[i] = ognTab[ognN - 1]; ognN--; xtDirty = true; }
      else i++;
    }
  }
  ognDdbService(now);
}

// ognTab[i], ADS-B'nin de gösterdiği bir uçak mı (aynı ICAO adresi): radarda ve sayfada iki kez yazılmaz
static bool ognAdsbDup(int i) {
  if (ognTab[i].addrType != 1) return false;
  for (int j = 0; j < planeCount; j++) {
    if (planes[j].src == AC_SRC_ADSB && !strcasecmp(planes[j].hex, ognTab[i].id)) return true;
  }
  return false;
}

// Sayfadaki sayılar: gösterilen, sahibinin seçimiyle gizlenen, DDB cevabı beklenen
static void ognCounts(int& shown, int& hidden, int& waiting) {
  shown = hidden = waiting = 0;
  for (int i = 0; i < ognN; i++) {
    const int s = ognShowState(ognTab[i].id);
    if (s > 0 && ognAdsbDup(i)) continue;               // (uçak radarında zaten var)
    if (s > 0) shown++;
    else if (s < 0) hidden++;
    else waiting++;
  }
}

// ---------- SondeHub: yalnızca kullanıcı isteyince ----------
// ISO zamanı ("2026-12-14T12:34:56.000000Z") -> Unix (kesirli saniye atılır)
static uint32_t sondeIso(const char* s) {
  char t[24];
  int n = 0;
  while (s[n] && s[n] != '.' && s[n] != 'Z' && s[n] != '+' && n < 19) { t[n] = s[n]; n++; }
  t[n] = 0;
  if (n < 19) return 0;
  snprintf(t + n, sizeof(t) - (size_t)n, "Z");
  const double e = satParseEpoch(t);
  return e > 1.0e9 ? (uint32_t)e : 0;
}

static float sondeNum(JsonVariantConst v) {
  return v.is<float>() ? v.as<float>() : NAN;
}

// tileBuf'taki cevabı sondePend[]'e ekler. Cevap seri numarasına göre anahtarlanmış bir sözlüktür; değer ya son ölçümün
// kendisidir ya da zamana göre anahtarlanmış ölçümlerdir (o zaman en yenisi alınır).
static void sondeIngest(size_t len, bool amateur) {
  JsonDocument doc(&psramAllocator);
  if (deserializeJson(doc, (const char*)tileBuf, len)) { sondePendHttp = -2; return; }
  JsonObjectConst root = doc.as<JsonObjectConst>();
  if (root.isNull()) return;                            // (boş cevap: "[]" ya da "{}")
  for (JsonPairConst kv : root) {
    JsonObjectConst fr = kv.value().as<JsonObjectConst>();
    if (fr.isNull()) continue;
    if (!fr["lat"].is<float>()) {                       // zamana göre anahtarlanmış: en yeni ölçüm
      JsonObjectConst best;
      const char* bestT = "";
      for (JsonPairConst tv : fr) {
        JsonObjectConst c = tv.value().as<JsonObjectConst>();
        if (c.isNull() || !c["lat"].is<float>()) continue;
        if (best.isNull() || strcmp(tv.key().c_str(), bestT) > 0) { best = c; bestT = tv.key().c_str(); }
      }
      fr = best;
      if (fr.isNull()) continue;
    }
    SondeRec r;
    memset(&r, 0, sizeof(r));
    r.amateur = amateur;
    r.lat = sondeNum(fr["lat"]);
    r.lon = sondeNum(fr["lon"]);
    if (isnan(r.lat) || isnan(r.lon) || fabsf(r.lat) > 90.0f || fabsf(r.lon) > 180.0f) continue;
    potaText(amateur ? (fr["payload_callsign"] | kv.key().c_str()) : (fr["serial"] | kv.key().c_str()), r.serial, sizeof(r.serial));
    potaText(fr["subtype"] | (fr["type"] | (amateur ? "amateur" : "sonde")), r.type, sizeof(r.type));
    r.altM = fr["alt"].is<float>() ? (int)lroundf(fr["alt"].as<float>()) : NO_VALUE;
    r.velV = sondeNum(fr["vel_v"]);
    r.velH = sondeNum(fr["vel_h"]);
    r.heading = sondeNum(fr["heading"]);
    r.freqMHz = sondeNum(fr["frequency"]);
    r.tempC = sondeNum(fr["temp"]);
    r.humPct = sondeNum(fr["humidity"]);
    r.presHpa = sondeNum(fr["pressure"]);
    r.battV = sondeNum(fr["batt"]);
    r.sats = fr["sats"].is<int>() ? (int8_t)constrain(fr["sats"].as<int>(), 0, 99) : (int8_t)-1;
    r.unix = sondeIso(fr["datetime"] | "");
    if (!r.serial[0] || r.unix == 0) continue;
    const float d = distanceKm(homeLat, homeLon, r.lat, r.lon);
    if (d > SONDE_DIST_KM * 1.2f) continue;
    int k = sondePendN;                                 // yakından uzağa sıralı tut; doluysa en uzağı at
    if (sondePendN == SONDE_MAX) {
      if (d >= distanceKm(homeLat, homeLon, sondePend[SONDE_MAX - 1].lat, sondePend[SONDE_MAX - 1].lon)) continue;
      k = SONDE_MAX - 1;
    } else sondePendN++;
    while (k > 0 && distanceKm(homeLat, homeLon, sondePend[k - 1].lat, sondePend[k - 1].lon) > d) { sondePend[k] = sondePend[k - 1]; k--; }
    sondePend[k] = r;
  }
}

// Arka plan görevinde: iki istek (meteoroloji balonları, amatör balonlar)
static void sondeRun() {
  sondePendN = 0;
  sondePendHttp = 0;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { sondePendHttp = -1; sondeReady = true; return; }
  int got = 0;
  for (int pass = 0; pass < 2; pass++) {
    char url[176];
    snprintf(url, sizeof(url), pass == 0 ? SONDE_URL_FMT : SONDE_AMA_URL_FMT, homeLat, homeLon, SONDE_DIST_KM * 1000, (int)SONDE_LAST_S);
    size_t len = 0;
    const int code = satDownload(url, len);
    if (code == 204) { got++; continue; }               // boş cevap: balon yok
    if (code != HTTP_CODE_OK) { if (pass == 0) sondePendHttp = code != 0 ? code : -1; continue; }
    if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
    tileBuf[len] = 0;
    sondeIngest(len, pass == 1);
    got++;
  }
  if (got > 0 && sondePendHttp != -2) sondePendHttp = 0;
  Serial.printf("SondeHub: %d balon, hata %d\n", sondePendN, sondePendHttp);
  sondeReady = true;
}

// Kullanıcı UPDATE'e bastı. true: istek gönderildi; false: çok erken ya da olmuyor (why: 1 erken, 2 WiFi / saat yok, 3 sürüyor)
static bool sondeRequest(int* why) {
  if (why) *why = 0;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (sondeBusy) { if (why) *why = 3; return false; }
  if (fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || wifiSetupActive || unix < 1700000000UL) { if (why) *why = 2; return false; }
  if (sondeTriedUnix != 0 && unix - sondeTriedUnix < SONDE_MIN_GAP_S) { if (why) *why = 1; return false; }
  sondeTriedUnix = unix;
  sondeBusy = true;
  sondeJob = true;
  xTaskNotifyGive(fetchTaskHandle);
  return true;
}

// ---------- radara ekleme ----------
// applyPendingData içinden: gösterilebilir planörleri ve taze balonları pendingPlanes[]'in sonuna yazar, yeni sayıyı döner.
// freshCount: bu turda ADS-B'den gelen kayıt sayısı (aynı ICAO adresli hedef iki kez çizilmesin diye).
static int xtInject(AircraftPoint* out, int count, int freshCount, uint32_t timeMs) {
  const uint32_t unix = (uint32_t)time(nullptr);
  for (int i = 0; i < ognN && count < MAX_PLANES; i++) {
    const OgnTarget& t = ognTab[i];
    const int show = ognShowState(t.id);
    if (show <= 0 || timeMs - t.ms > OGN_STALE_MS) continue;
    const float d = distanceKm(homeLat, homeLon, t.lat, t.lon);
    if (d > rangeKm) continue;
    bool dup = false;                                   // ADS-B'de de görünen uçak (aynı ICAO adresi)
    if (t.addrType == 1) for (int j = 0; j < freshCount; j++) if (!strcasecmp(out[j].hex, t.id)) dup = true;
    if (dup) continue;
    const int di = ognDdbFind(t.id);
    AircraftPoint p = {};
    p.src = AC_SRC_OGN;
    p.distanceKm = d;
    p.bearingDeg = bearingDeg(homeLat, homeLon, t.lat, t.lon);
    p.altitudeFt = t.altFt;
    p.speedKt = t.speedKt;
    p.trackDeg = t.trackDeg;
    p.onGround = t.speedKt < 8.0f && t.acType != 11 && t.acType != 12;      // duran planör / uçak (balon ve hava gemisi hariç)
    snprintf(p.hex, sizeof(p.hex), "OGN-%02d", i);     // (cihaz adresi ekrana yazılmaz)
    snprintf(p.typeCode, sizeof(p.typeCode), "%s", ognTypeCode(t.acType));
    if (show == 2 && di >= 0) {
      snprintf(p.flight, sizeof(p.flight), "%s", ognDdb[di].cn[0] ? ognDdb[di].cn : ognDdb[di].reg[0] ? ognDdb[di].reg : ognTypeShort(t.acType));
      snprintf(p.reg, sizeof(p.reg), "%s", ognDdb[di].reg);
      snprintf(p.desc, sizeof(p.desc), "%s", ognDdb[di].model[0] ? ognDdb[di].model : ognTypeLong(t.acType));
    } else {
      snprintf(p.flight, sizeof(p.flight), "%s", ognTypeShort(t.acType));
      snprintf(p.desc, sizeof(p.desc), "%s", ognTypeLong(t.acType));
    }
    snprintf(p.owner, sizeof(p.owner), "via OGN glidernet.org");
    p.vertRateFpm = t.climbFpm;
    p.selAltFt = p.iasKt = p.windDir = p.windKt = p.oatC = NO_VALUE;
    p.mach = -1.0f;
    p.lat = t.lat;
    p.lon = t.lon;
    p.posAgeS = (timeMs - t.ms) / 1000.0f;
    p.seenS = p.posAgeS;
    p.dataMs = timeMs;
    p.lastRealMs = t.ms;
    out[count++] = p;
  }
  for (int i = 0; i < sondeN && count < MAX_PLANES; i++) {
    const SondeRec& s = sondes[i];
    if (unix < s.unix || unix - s.unix > SONDE_RADAR_S) continue;
    const float d = distanceKm(homeLat, homeLon, s.lat, s.lon);
    if (d > rangeKm) continue;
    AircraftPoint p = {};
    p.src = AC_SRC_SONDE;
    p.distanceKm = d;
    p.bearingDeg = bearingDeg(homeLat, homeLon, s.lat, s.lon);
    p.altitudeFt = s.altM != NO_VALUE ? (int)lroundf(s.altM / 0.3048f) : ALT_UNKNOWN;
    p.speedKt = isnan(s.velH) ? 0.0f : s.velH / 0.514444f;
    p.trackDeg = isnan(s.heading) ? -1.0f : s.heading;
    snprintf(p.hex, sizeof(p.hex), "SND-%02d", i);
    snprintf(p.typeCode, sizeof(p.typeCode), "%s", s.amateur ? "HAB" : "SONDE");
    snprintf(p.flight, sizeof(p.flight), "%s", s.serial);
    if (!isnan(s.freqMHz)) snprintf(p.desc, sizeof(p.desc), "%s %.3f MHz", s.type, s.freqMHz);
    else                   snprintf(p.desc, sizeof(p.desc), "%s", s.type);
    snprintf(p.owner, sizeof(p.owner), "%s", s.src == SONDE_SRC_APRS ? "via APRS-IS" : "via SondeHub (CC BY-SA)");
    p.vertRateFpm = isnan(s.velV) ? NO_VALUE : (int)lroundf(s.velV * 196.85f);
    p.selAltFt = p.iasKt = p.windDir = p.windKt = p.oatC = NO_VALUE;
    p.mach = -1.0f;
    p.lat = s.lat;
    p.lon = s.lon;
    p.posAgeS = (float)(unix - s.unix);
    p.seenS = p.posAgeS;
    p.dataMs = timeMs;
    p.lastRealMs = timeMs;
    p.coasting = p.posAgeS > 120.0f;                    // (son bilinen yer; canlı değil)
    out[count++] = p;
  }
  return count;
}

// Radar tuvalinde simge: planör baklava, balon halka ve altında sepet. tracked: izlenen hedef (beyaz çerçeve)
static void xtDrawSymbol(int x, int y, int src, int col, bool tracked) {
  if (src == AC_SRC_SONDE) {
    radarCanvas.drawCircle(x, y - 2, 5, col);
    radarCanvas.drawCircle(x, y - 2, 4, col);
    radarCanvas.drawLine(x, y + 3, x, y + 7, col);
    radarCanvas.fillRect(x - 1, y + 7, 3, 2, col);
  } else {
    for (int k = 0; k < 2; k++) {
      const int r = 6 - k;
      radarCanvas.drawLine(x, y - r, x + r, y, col);
      radarCanvas.drawLine(x + r, y, x, y + r, col);
      radarCanvas.drawLine(x, y + r, x - r, y, col);
      radarCanvas.drawLine(x - r, y, x, y - r, col);
    }
  }
  if (tracked) {
    radarCanvas.drawCircle(x, y, 11, C_WHITE);
    radarCanvas.drawCircle(x, y, 12, C_WHITE);
  }
}

// ---------- APRS balonları (v5.43) ----------
// APRS-IS bağlantısı açıkken (APRS sayfaları ya da "STAY CONNECTED") duyulan balonlar da listeye, radara ve izlemeye
// girer. Yeni bağlantı, yeni süzgeç ya da istek YOK: yalnızca zaten gelen konum paketlerine bakılır (ana dosyada
// aprsUpdateStations çağırır). Balon sayılan: balon simgesi (birincil tablo, 'O') ya da adı -11 ile biten ve ev
// yüksekliğinden en az AB_MIN_AGL_M yukarıda yükseklik bildiren istasyon. Dikey hız, aynı balonun önceki paketinden
// hesaplanır. UPDATE listeyi SondeHub'dan yenileyince son 3 saatin APRS balonları geri eklenir (abAfterUpdate).
const int   AB_MAX = 4;
const float AB_MIN_AGL_M = 300.0f;
static SondeRec* abTab = nullptr;   // 5.52: PSRAM (memInit)
static int      abN = 0;

static int abFind(const char* serial) {
  for (int i = 0; i < abN; i++) {
    if (!strcmp(abTab[i].serial, serial)) return i;
  }
  return -1;
}

// abTab[a] kaydını listeye (sondes[]) yazar; listedeki sırasını döndürür
static int abToList(int a) {
  int k = -1;
  for (int i = 0; i < sondeN; i++) {
    if (!strcmp(sondes[i].serial, abTab[a].serial)) k = i;
  }
  if (k >= 0) {
    if (sondes[k].unix > abTab[a].unix) return k;       // listedeki daha yeni (SondeHub'dan)
    const SondeRec old = sondes[k];
    sondes[k] = abTab[a];
    if (old.src == SONDE_SRC_HUB) {                     // SondeHub'ın bildiği tür ve frekans kalsın
      snprintf(sondes[k].type, sizeof(sondes[k].type), "%s", old.type);
      sondes[k].freqMHz = old.freqMHz;
    }
    return k;
  }
  if (sondeN < SONDE_MAX) k = sondeN++;
  else {                                                // liste dolu: sondaki (en uzak) satırın yerine; izlenen balon korunur
    k = SONDE_MAX - 1;
    if (stIsTracked(sondes[k].serial)) k = SONDE_MAX - 2;
  }
  sondes[k] = abTab[a];
  return k;
}

// Ana dosyadan (aprsUpdateStations): bir APRS konum paketi. Balonsa listeye işler.
static void abFeed(const char* name, float lat, float lon, int altM, int course, float speedKmh, char symTable, char symCode) {
  if (!xtMem()) return;
  const size_t nl = strlen(name);
  const bool sym = symTable == '/' && symCode == 'O';
  const float ground = isnan(homeAltM) ? 0.0f : homeAltM;
  const bool ssid11 = nl > 3 && !strcmp(name + nl - 3, "-11") && altM != NO_VALUE && (float)altM >= ground + AB_MIN_AGL_M;
  if (!sym && !ssid11) return;
  if (nl == 0 || nl >= sizeof(abTab[0].serial) || isnan(lat) || isnan(lon)) return;
  if (distanceKm(homeLat, homeLon, lat, lon) > SONDE_DIST_KM * 1.2f) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL) return;                      // saat kurulmadan zaman damgası verilemez
  int a = abFind(name);
  float velV = NAN;
  if (a >= 0) {                                         // dikey hız: önceki paketten
    const uint32_t dt = unix > abTab[a].unix ? unix - abTab[a].unix : 0;
    if (dt < 5) return;                                 // (aynı paketin başka yoldan gelen kopyası)
    if (dt <= 600 && altM != NO_VALUE && abTab[a].altM != NO_VALUE) velV = (float)(altM - abTab[a].altM) / (float)dt;
  } else if (abN < AB_MAX) a = abN++;
  else {                                                // dolu: en eskisinin yerine
    a = 0;
    for (int i = 1; i < AB_MAX; i++) if (abTab[i].unix < abTab[a].unix) a = i;
  }
  SondeRec& r = abTab[a];
  memset(&r, 0, sizeof(r));
  snprintf(r.serial, sizeof(r.serial), "%s", name);
  snprintf(r.type, sizeof(r.type), "APRS");
  r.amateur = true;
  r.src = SONDE_SRC_APRS;
  r.lat = lat;
  r.lon = lon;
  r.altM = altM;
  r.velV = velV;
  r.velH = speedKmh >= 0.0f ? speedKmh / 3.6f : NAN;
  r.heading = course >= 0 ? (float)course : NAN;
  r.freqMHz = r.tempC = r.humPct = r.presHpa = r.battV = NAN;
  r.sats = -1;
  r.unix = unix;
  const int k = abToList(a);
  xtDirty = true;
  if (k >= 0 && stIsTracked(r.serial)) stApply(k, millis());                    // izlenen balon: kayda ve tahmine de girer (67_balon_takip.ino)
}

// UPDATE listeyi SondeHub'dan yeniledi: son 3 saatte APRS'ten duyulanlar geri eklenir
static void abAfterUpdate() {
  const uint32_t unix = (uint32_t)time(nullptr);
  int n = 0;
  for (int i = 0; i < abN; i++) {                       // eskiyenleri at
    if (unix >= abTab[i].unix && unix - abTab[i].unix <= SONDE_LAST_S) abTab[n++] = abTab[i];
  }
  abN = n;
  for (int i = 0; i < abN; i++) abToList(i);
}

// ---------- sayfalar: RADAR MENU > GLIDERS (SCR_GLIDERS) ve BALLOONS (SCR_AIR_XTRA); 5.72'ye dek tek sayfaydı ----------
const int XT_ROWS = 12, XT_Y0 = 82, XT_DY = 22;         // (en çok SONDE_MAX balon: hepsi sığar)

static void ognTileHint(char* out, size_t n) {
  ognLoad();
  int shown, hidden, waiting;
  ognCounts(shown, hidden, waiting);
  if (ognOn && ognState == OGN_ONLINE) snprintf(out, n, tr("%d in the air"), shown);
  else                                 snprintf(out, n, "OGN %s", ognOn ? tr("on") : tr("off"));
}

static void sondeTileHint(char* out, size_t n) {
  if (sondeN > 0) snprintf(out, n, tr("%d in the list"), sondeN);
  else            snprintf(out, n, "%s", tr("weather balloons"));
}

static void drawGlidersBody() {
  char buf[96], a[16], d[16];
  xtDrawMs = millis();
  xtDirty = false;
  lcd.fillRect(15, 60, 450, XT_Y0 + XT_ROWS * XT_DY - 60, TFT_BLACK);
  int shown, hidden, waiting;
  ognCounts(shown, hidden, waiting);
  uint16_t color = green;
  if (!ognOn)                          snprintf(buf, sizeof(buf), tr("OFF - press OGN ON (area: the radar range, at most %d km)"), OGN_RANGE_MAX_KM);
  else if (ognState != OGN_ONLINE)     snprintf(buf, sizeof(buf), WiFi.status() == WL_CONNECTED ? tr("connecting...") : tr("needs WiFi"));
  else if (ognDdbHttp != 0 && waiting) { snprintf(buf, sizeof(buf), tr("device database not reachable (error %d): %d stay hidden"), ognDdbHttp, waiting); color = TFT_YELLOW; }
  else                                 snprintf(buf, sizeof(buf), tr("connected: %d shown, %d hidden by the owner's choice, %d being checked"), shown, hidden, waiting);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 62);
  uint8_t order[OGN_MAX];                               // gösterilebilenler, yakından uzağa
  int n = 0;
  for (int i = 0; i < ognN; i++) {
    if (ognShowState(ognTab[i].id) <= 0 || ognAdsbDup(i)) continue;
    int k = n++;
    const float di = distanceKm(homeLat, homeLon, ognTab[i].lat, ognTab[i].lon);
    while (k > 0 && distanceKm(homeLat, homeLon, ognTab[order[k - 1]].lat, ognTab[order[k - 1]].lon) > di) { order[k] = order[k - 1]; k--; }
    order[k] = (uint8_t)i;
  }
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  for (int r = 0; r < XT_ROWS && r < n; r++) {
    const OgnTarget& t = ognTab[order[r]];
    const int show = ognShowState(t.id), di = ognDdbFind(t.id);
    const char* name = show == 2 && di >= 0 && ognDdb[di].cn[0] ? ognDdb[di].cn : show == 2 && di >= 0 && ognDdb[di].reg[0] ? ognDdb[di].reg : ognTypeShort(t.acType);
    if (t.altFt != ALT_UNKNOWN) fmtAltitude(a, sizeof(a), t.altFt); else snprintf(a, sizeof(a), "--");
    fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, t.lat, t.lon));
    if (t.climbFpm != NO_VALUE) snprintf(buf, sizeof(buf), "%-9.9s %7s %+5.1f %6s %-3s", name, a, t.climbFpm * 0.00508f, d, compass16(bearingDeg(homeLat, homeLon, t.lat, t.lon)));
    else                        snprintf(buf, sizeof(buf), "%-9.9s %7s       %6s %-3s", name, a, d, compass16(bearingDeg(homeLat, homeLon, t.lat, t.lon)));
    lcd.setTextColor(show == 2 ? (uint16_t)TFT_WHITE : greenBright, TFT_BLACK);
    lcd.drawTablo(buf, 20, XT_Y0 + r * XT_DY);
  }
  if (ognOn && ognState == OGN_ONLINE && n == 0) {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(waiting ? tr("checking the device database") : tr("nothing in the air nearby"), 20, XT_Y0);
  }
}

static void drawAirXtraBody() {
  char buf[96], a[16], d[16];
  xtDrawMs = millis();
  xtDirty = false;
  lcd.fillRect(15, 60, 450, XT_Y0 + XT_ROWS * XT_DY - 60, TFT_BLACK);
  const uint32_t unix = (uint32_t)time(nullptr);
  uint16_t color = green;
  if (sondeBusy)                       snprintf(buf, sizeof(buf), tr("asking SondeHub..."));
  else if (sondeFetchedUnix == 0 && sondeHttp != 0) { snprintf(buf, sizeof(buf), tr("SondeHub: no data (error %d)"), sondeHttp); color = TFT_YELLOW; }
  else if (sondeFetchedUnix == 0)      snprintf(buf, sizeof(buf), tr("not asked yet - press UPDATE (asked only then, at most every 10 min)"));
  else {
    const uint32_t ago = unix > sondeFetchedUnix ? (unix - sondeFetchedUnix) / 60 : 0;
    if (sondeHttp != 0) { snprintf(buf, sizeof(buf), tr("last try failed (error %d) - list from %lu min ago"), sondeHttp, (unsigned long)ago); color = TFT_YELLOW; }
    else snprintf(buf, sizeof(buf), tr("asked %lu min ago: %d within %d km heard in the last 3 h"), (unsigned long)ago, sondeN, SONDE_DIST_KM);
  }
  if (abN > 0 && !sondeBusy && strlen(buf) < 58) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), " (%d by APRS)", abN);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 62);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  for (int r = 0; r < XT_ROWS && r < sondeN; r++) {
    const SondeRec& s = sondes[r];
    const uint32_t age = unix > s.unix ? unix - s.unix : 0;
    char ag[12];
    if (age < 6000) snprintf(ag, sizeof(ag), "%lum", (unsigned long)(age / 60)); else snprintf(ag, sizeof(ag), "%luh", (unsigned long)(age / 3600));
    if (s.altM != NO_VALUE) fmtAltitude(a, sizeof(a), (int)lroundf(s.altM / 0.3048f)); else snprintf(a, sizeof(a), "--");
    fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, s.lat, s.lon));
    if (!isnan(s.velV)) snprintf(buf, sizeof(buf), "%-9.9s %7s %+3.0f %5s %-3s %3s", s.serial, a, s.velV, d, compass16(bearingDeg(homeLat, homeLon, s.lat, s.lon)), ag);
    else                snprintf(buf, sizeof(buf), "%-9.9s %7s     %5s %-3s %3s", s.serial, a, d, compass16(bearingDeg(homeLat, homeLon, s.lat, s.lon)), ag);
    lcd.setTextColor(age <= SONDE_RADAR_S ? (uint16_t)TFT_WHITE : greenBright, TFT_BLACK);
    lcd.drawTablo(buf, 20, XT_Y0 + r * XT_DY);
  }
  if (sondeFetchedUnix != 0 && sondeN == 0 && !sondeBusy) {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("no balloon heard nearby"), 20, XT_Y0);
  }
}

static void drawGliders() {
  ognLoad();
  uiTitle(tr("GLIDERS"));
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("GLIDERS - Open Glider Network, glidernet.org (ODbL): name, height, climb"), 240, 48);
  lcd.drawString(tr("owners' choices in the OGN device database are followed: untracked ones are"), 240, 354);
  lcd.drawString(tr("never shown, unregistered or unidentified ones only by their type"), 240, 366);
  lcd.drawString(tr("those inside the radar range are on the aircraft radar too"), 240, 378);
  drawGlidersBody();
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, ognOn ? tr("OGN ON") : tr("OGN OFF"), ognOn);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("BALLOONS"), false);
}

static void drawAirXtra() {
  uiTitle(tr("BALLOONS"));
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("BALLOONS - SondeHub, sondehub.org (CC BY-SA 2.0): height, climb, last heard"), 240, 48);
  lcd.drawString(tr("tap a balloon to follow it live (TRACK); last known positions otherwise"), 240, 354);
  lcd.drawString(tr("those inside the radar range are on the aircraft radar too"), 240, 366);
  drawAirXtraBody();
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, tr("GLIDERS"), false);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("UPDATE"), sondeBusy);
}

static void glidersTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) { showScreen(SCR_MENU); return; }
  if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) { showScreen(SCR_AIR_XTRA); return; }
  if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {
    ognOn = !ognOn;
    lcd.fillScreen(TFT_BLACK);                          // (kayıt sırasında ekran titrer)
    ognSave();
    if (ognOn) ognNextTryMs = millis();
    drawGliders();
  }
}

static void airXtraTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) { showScreen(SCR_MENU); return; }
  if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) { showScreen(SCR_GLIDERS); return; }
  if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) {
    int why = 0;
    if (sondeRequest(&why)) { drawAirXtra(); return; }
    if (why == 1) {                                     // çok erken: ne kadar kaldığını söyle
      char buf[80];
      const uint32_t unix = (uint32_t)time(nullptr);
      const uint32_t left = SONDE_MIN_GAP_S - (unix - sondeTriedUnix);
      snprintf(buf, sizeof(buf), tr("SondeHub asks apps not to poll: next UPDATE in %lu min"), (unsigned long)((left + 59) / 60));
      lcd.fillRect(15, 60, 450, 12, TFT_BLACK);
      lcd.setTextDatum(top_center);
      lcd.setTextSize(1);
      lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
      lcd.drawString(buf, 240, 62);
    }
    return;
  }
  if (x >= 15 && x < 465 && y >= XT_Y0 && y < XT_Y0 + XT_ROWS * XT_DY) {   // balon satırı: izleme sayfası (67_balon_takip.ino)
    const int r = (y - XT_Y0) / XT_DY;
    if (r < sondeN) stOpen(r);
  }
}

// Ana döngüden
static void xtService(uint32_t now) {
  if (!xtMem()) return;
  ognService(now);
  if (sondeReady) {
    sondeReady = false;
    sondeBusy = false;
    sondeHttp = sondePendHttp;
    if (sondePendHttp == 0) {
      memcpy(sondes, sondePend, sizeof(SondeRec) * (size_t)sondePendN);
      sondeN = sondePendN;
      sondeFetchedUnix = (uint32_t)time(nullptr);
      stAfterUpdate();                                  // izlenen balonun canlı yeri listede kalsın (67_balon_takip.ino)
      abAfterUpdate();                                  // APRS'ten duyulan balonlar da
    }
    if (screen == SCR_AIR_XTRA) drawAirXtra();
  }
  stService(now);                                       // tek balonun canlı izlenmesi (67_balon_takip.ino)
  if ((screen == SCR_AIR_XTRA || screen == SCR_GLIDERS) && ((xtDirty && now - xtDrawMs >= 2000UL) || now - xtDrawMs >= 30000UL)) { if (screen == SCR_GLIDERS) drawGlidersBody(); else drawAirXtraBody(); }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_66_planor_balon() {
  static_assert(std::is_trivially_copyable<OgnDdbRec>::value, "OgnDdbRec PSRAM'e sifirlanarak konur");
  ognDdbPend = (OgnDdbRec*)memTab((sizeof(OgnDdbRec) * (OGN_DDB_BATCH)));
  static_assert(std::is_trivially_copyable<SondeRec>::value, "SondeRec PSRAM'e sifirlanarak konur");
  abTab = (SondeRec*)memTab((sizeof(SondeRec) * (AB_MAX)));
  mt7_line = (char*)memTab((sizeof(char) * (320)));
}