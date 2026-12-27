// SPDX-License-Identifier: GPL-3.0-or-later
// 85_kiwisdr.ino - KiwiSDR alıcılarından 0-30 MHz dinleme (SCR_KIWI_LIST, SCR_KIWI; DX & LOG > KIWISDR; 5.67, 5.70)
//
// Dünyadaki gönüllülerin internete açtığı KiwiSDR alıcılarından biri seçilir, frekansı ve kipi buradan ayarlanır, sesi
// hoparlörden çalınır. Demodülasyon karşı alıcıda yapılır; buraya 12 kHz ses ve S-metre değeri gelir.
//
// Alıcı listesi: rx.linkfanel.net/kiwisdr_com.js (açık dosya, ~880 kB). Yalnızca sayfa açılınca ve liste yoksa ya da 24 saatten
// eskiyse istenir; UPDATE ile en çok saatte bir. Akış satır satır çözülür (ortak tampona sığmaz). Saklanan: FFat /kiwi.dat (CRC'li).
//
// Spottan açılınca (DX CLUSTER, POTA; 5.70) liste o istasyonu duyması beklenen sıraya dizilir (kwSort, kwWindow): kaba bir tahmindir,
// alıcıyı yine kullanıcı seçer. ADD ile en çok KW_OWN kendi alıcısı eklenir; listenin başında durur (NVS kwown), web yedeğine girer.
//
// Uyulan kurallar:
// - *.proxy*.kiwisdr.com alıcılarına HİÇ bağlanılmaz: oraya bağlanan izinsiz uygulamaların IP adresi 24 saat engelleniyor.
// - Yol "/<zaman>/SND" biçimindedir: sunucu bizi "Kiwi dışı uygulama" sayar ve alıcı sahibinin uygulama sınırı işler. Sunucunun
//   "/ws/kiwi/..." ve "/kiwi/..." yolları kendi web sayfası içindir; onları kullanmak o sınırı aşmak olur, kullanılmaz.
// - Uygulamalara kapalı alıcılar (ext_api 0) listeye alınmaz. Süre sınırı ve atılma aşılmaz, kendiliğinden yeniden bağlanılmaz.
// - Aynı anda tek alıcı; sayfadan çıkınca ya da KW_IDLE_MS dokunulmayınca bağlantı kapanır (alıcıların yeri az ve gönüllülerindir).
//
// Protokol kaynağı: KiwiSDR sunucusunun ve kiwiclient'ın açık kaynağı okunarak yazıldı, kod alınmadı. İki çerçeve türü kullanılır:
//   "MSG" + 1 bayt + "ad=değer ad=değer ..."
//   "SND" + bayrak(1) + sıra(4, LE) + S-metre(2, BE; dBm = 0,1 * değer - 127) + ses (IMA-ADPCM, önce düşük yarım bayt; ya da int16 BE)
//
// Görevler: listeyi indirme (kwListRun) ve bağlanma (kwConnect) fetchTask'ta; okuma, çözme ve çizim ana döngüde (kwService).
// Dışarıdan çağrılanlar: kwOpen (menü), kwSpotAt + kwOpenAt (DX ve POTA spot sayfaları), kwOwnText / kwOwnSet (80_web.ino), kwHostKeyboardDone, kwLive, kwSaveDue / kwSave (showScreen), kwKeyboardDone (KB_KIWI_FREQ),
// drawKiwiList / kiwiListTap, drawKiwi / kiwiTap, kwService (ana döngü). kwJob ve kwListJob ana dosyadadır.

struct KwRx {                                            // dosyadaki biçim: değişirse KW_VER artar
  char     name[44], host[56];
  float    lat, lon;                                     // konum bilinmiyorsa lat 99
  uint16_t port, loKhz, hiKhz;
  uint8_t  users, usersMax, snr, rsv;                    // users: listenin alındığı andaki
};
struct KwHead { uint32_t unix; uint16_t n, rsv; };
struct KwMode { const char* label; const char* kiwi; int16_t lo, hi, shift; };       // shift: gönderilen frekansa eklenen Hz (CW tonu)
struct KwBand { const char* label; uint32_t hz; uint8_t mode; };
struct KwStep { uint16_t hz; const char* label; };

const int      KW_MAX = 500, KW_LINE = 512, KW_MSG = 4096, KW_CHUNK = 1460;
const uint32_t KW_MAGIC = 0x4957494B;                     // "KIWI"
const uint16_t KW_VER = 1;
const size_t   KW_FILE_BYTES = sizeof(KwHead) + sizeof(KwRx) * KW_MAX;
const char*    KW_LIST_URL = "http://rx.linkfanel.net/kiwisdr_com.js";
const uint32_t KW_LIST_AGE_S = 86400, KW_MANUAL_MS = 3600000, KW_RETRY_MS = 600000;
const uint32_t KW_IDLE_MS = 1800000;                      // 30 dakika dokunulmazsa alıcı bırakılır
const uint32_t KW_SILENT_MS = 10000;                      // karşıdan hiçbir şey gelmiyor
const uint32_t KW_WAIT_MS = 30000;                        // veri geliyor ama ses başlamadı (yavaş hatta yapılandırma iletileri sesten önce gelir)
const uint32_t KW_STAGE = 32768;                          // 16 kHz örnek (2'nin kuvveti)
const uint32_t KW_FILL = 8000, KW_FILL_MAX = 16000, KW_LEVEL_MAX = 26000;           // 0,5 s birikince çal; kesinti olursa 1 s'ye dek artar
const uint32_t KW_MIN_HZ = 10000, KW_MAX_HZ = 30000000;

enum { KWM_AM = 0, KWM_LSB, KWM_USB, KWM_CW, KW_MODES };
static const KwMode KW_MODE[KW_MODES] = {{"AM", "am", -4900, 4900, 0}, {"LSB", "lsb", -2700, -300, 0}, {"USB", "usb", 300, 2700, 0}, {"CW", "cw", 300, 700, -500}};
const int KW_BANDS = 10;
static const KwBand KW_BAND[KW_BANDS] = {{"160m", 1850000, KWM_LSB}, {"80m", 3700000, KWM_LSB}, {"60m", 5354000, KWM_USB}, {"40m", 7100000, KWM_LSB}, {"30m", 10110000, KWM_CW},
                                         {"20m", 14200000, KWM_USB}, {"17m", 18130000, KWM_USB}, {"15m", 21250000, KWM_USB}, {"12m", 24950000, KWM_USB}, {"10m", 28500000, KWM_USB}};
const int KW_STEPS = 6;
static const KwStep KW_STEP[KW_STEPS] = {{10, "10 Hz"}, {100, "100 Hz"}, {500, "500 Hz"}, {1000, "1 kHz"}, {5000, "5 kHz"}, {9000, "9 kHz"}};

enum { KW_OFF = 0, KW_CONNECTING, KW_WAIT, KW_ON };       // WAIT: bağlandı, ilk ses bekleniyor

// ---------- liste ----------
static uint8_t* kwBlob = nullptr;                        // PSRAM, sayfa açıkken: KwHead + KwRx[KW_MAX]
static uint8_t* kwPend = nullptr;                        // PSRAM, indirme sürerken (görev yazar)
static uint16_t* kwOrder = nullptr;                      // PSRAM: uzaklığa göre sıra
static uint16_t* kwKm = nullptr;                         // PSRAM: uzaklık, km (65535: bilinmiyor); bana, spottan açıldıysa istasyona ya da spotu verene
static uint32_t* kwCost = nullptr;                       // PSRAM: sıralama ölçütü, küçük olan önce
static KwRx*    kwOwn = nullptr;                         // PSRAM: kendi eklediğin alıcılar
static int      kwOwnN = 0, kwDelAsk = -1;               // kwDelAsk: silme onayı bekleyen satır
static uint32_t kwDelMs = 0;
enum { KWS_NONE = 0, KWS_SPOTTER, KWS_STATION };         // sıralama neye göre: bana uzaklık / spotu verene yakınlık / istasyona olası uzaklık
static uint8_t  kwSpotKind = KWS_NONE;
static float    kwSpotLat = 0, kwSpotLon = 0;
static char     kwSpotCall[14] = "", kwSpotBy[14] = "";
static volatile bool kwListReady = false;
static volatile int  kwPendHttp = 0;
static bool     kwListBusy = false, kwListDirty = false;
static int      kwListHttp = 0, kwPage = 0, kwBack = SCR_DX_MENU;
static uint32_t kwTriedMs = 0;                           // son istek (0: bu açılışta hiç)

// ---------- bağlantı ----------
static WiFiClient kwClient;                              // CONNECTING'de fetchTask'ın, sonra ana döngünün
static volatile int  kwState = KW_OFF;
static volatile bool kwAbort = false;                    // bağlanırken sayfadan çıkıldı
static volatile int  kwConnErr = 0;                      // 0 yok, 1 bağlanılamadı, 2 cevap yok, 3 WebSocket kabul edilmedi
static KwRx     kwCur;                                   // seçilen alıcı (liste değişse de durur)
static uint8_t* kwMsg = nullptr;                         // PSRAM: tek ileti
static uint8_t* kwIn = nullptr;                          // PSRAM: soketten okunan parça
static uint32_t kwHz = 7100000;
static uint8_t  kwMode = KWM_LSB, kwStep = 3;
static bool     kwPrefsLoaded = false, kwPrefsDirty = false, kwVolDirty = false;
static char     kwNote[72] = "";
static uint32_t kwStartMs = 0, kwRxMs = 0, kwKeepMs = 0, kwTouchMs = 0, kwDrawMs = 0, kwTuneMs = 0;
static uint32_t kwRxBytes = 0;                           // günlük için
static bool     kwTuneDirty = false, kwReadyTune = false, kwArSent = false;
static int32_t  kwOffHz = 0;                             // alıcının frekans kayması (çevirici)
static int      kwDbm = -127, kwLimitMin = 0;
// WebSocket çözücü
static uint8_t  kwWs = 0, kwWsOp = 0, kwWsFin = 0, kwWsNeed = 0, kwWsMsgOp = 0;
static uint32_t kwWsLeft = 0, kwMsgLen = 0;
static bool     kwMsgCut = false;
static uint8_t  kwCtl[126];
static int      kwCtlLen = 0;
// Ses
static int16_t* kwStage = nullptr;                       // PSRAM: 16 kHz bekleme halkası
static uint32_t kwStHead = 0, kwStTail = 0, kwFillAt = KW_FILL, kwCuts = 0;
static bool     kwFilling = true, kwFirst = true, kwMute = false;
static int      kwAdIdx = 0, kwAdPrev = 0;
static uint32_t kwSeq = 0;
static bool     kwSeqOk = false;
static float    kwRate = 12000.0f, kwPos = 0, kwLevel = 0;
static int16_t  kwH[4] = {0, 0, 0, 0};                   // ara değer için son dört örnek
static bool     kwText = false;                          // CW'de bant düğmelerinin yerine çözülen mors yazısı (5.71)
static int16_t  kwCwBuf[MIC_BLOCK];
static int      kwCwN = 0;

const int KWL_Y0 = 78, KWL_DY = 46, KWL_H = 43, KWL_PER = 7;
const int KWL_BACK_X = 16, KWL_BACK_W = 100, KWL_PREV_X = 122, KWL_NEXT_X = 192, KWL_PN_W = 64, KWL_UPD_X = 262, KWL_UPD_W = 116, KWL_ADD_X = 384, KWL_ADD_W = 80, KWL_DEL_X = 392, KWL_DEL_W = 72;
const int KW_FREQ_Y = 84, KW_FREQ_H = 58, KW_SM_Y = 148, KW_SM_H = 30, KW_MODE_Y = 184, KW_ROW_H = 44, KW_STEP_Y = 234, KW_BAND_Y = 284, KW_BAND_DY = 42, KW_BAND_H = 38, KW_ST_Y = 370;

static bool kwPageOpen() {
  return screen == SCR_KIWI || screen == SCR_KIWI_LIST || (screen == SCR_KEYBOARD && (kbPurpose == KB_KIWI_FREQ || kbPurpose == KB_KIWI_HOST));
}

// Bir alıcıya bağlı mıyız? (ekran uykusu, flaş yazmayı erteleme, dokunma tıkı)
static bool kwLive() {
  return kwState != KW_OFF;
}

static int kwCount() {
  return kwBlob != nullptr ? ((KwHead*)kwBlob)->n : 0;
}

// Kendi eklediğin alıcılar listenin başında durur
static int kwRows() {
  return kwOwnN + kwCount();
}

static bool kwListMem() {
  static_assert(sizeof(KwRx) == 120, "KwRx dosya bicimi degisti: KW_VER artmali");
  if (kwBlob == nullptr) { kwBlob = (uint8_t*)ps_malloc(KW_FILE_BYTES); if (kwBlob != nullptr) memset(kwBlob, 0, KW_FILE_BYTES); }
  if (kwOrder == nullptr) kwOrder = (uint16_t*)ps_malloc(sizeof(uint16_t) * KW_MAX);
  if (kwKm == nullptr) kwKm = (uint16_t*)ps_malloc(sizeof(uint16_t) * KW_MAX);
  if (kwCost == nullptr) kwCost = (uint32_t*)ps_malloc(sizeof(uint32_t) * KW_MAX);
  return kwBlob != nullptr && kwOrder != nullptr && kwKm != nullptr && kwCost != nullptr;
}

static bool kwRadioMem() {
  if (kwMsg == nullptr) kwMsg = (uint8_t*)ps_malloc(KW_MSG + 1);
  if (kwIn == nullptr) kwIn = (uint8_t*)ps_malloc(KW_CHUNK);
  if (kwStage == nullptr) kwStage = (int16_t*)ps_malloc(sizeof(int16_t) * KW_STAGE);
  return kwMsg != nullptr && kwIn != nullptr && kwStage != nullptr;
}

// Sayfalardan çıkılınca (bağlantı kapalıyken) büyük tamponlar bırakılır
static void kwFree() {
  free(kwMsg); kwMsg = nullptr;
  free(kwIn); kwIn = nullptr;
  free(kwStage); kwStage = nullptr;
  free(kwOrder); kwOrder = nullptr;
  free(kwKm); kwKm = nullptr;
  free(kwCost); kwCost = nullptr;
  free(kwBlob); kwBlob = nullptr;
}

static int kwCmpCost(const void* a, const void* b) {
  const uint16_t x = *(const uint16_t*)a, y = *(const uint16_t*)b;
  if (kwCost[x] != kwCost[y]) return kwCost[x] < kwCost[y] ? -1 : 1;
  return x < y ? -1 : x > y ? 1 : 0;
}

// İstasyonun tek sıçramada duyulması beklenen uzaklıklar (km). Alışılmış yayılımdan kaba bir kural; o günkü koşulları bilmez.
static void kwWindow(uint32_t hz, bool day, int& lo, int& hi) {
  if (hz < 4500000)       { lo = 0;                 hi = day ? 400 : 2000; }        // 160, 80 m
  else if (hz < 8000000)  { lo = day ? 0 : 200;     hi = day ? 1000 : 3000; }       // 60, 40 m
  else if (hz < 12000000) { lo = day ? 300 : 800;   hi = day ? 2000 : 3500; }       // 30 m
  else if (hz < 16000000) { lo = day ? 700 : 1500;  hi = day ? 3500 : 4000; }       // 20 m
  else                    { lo = 1200;              hi = 4000; }                    // 17 - 10 m
}

static void kwSort() {
  const KwRx* r = (const KwRx*)(kwBlob + sizeof(KwHead));
  const int n = kwCount();
  int lo = 0, hi = 0;
  if (kwSpotKind == KWS_STATION) {
    double az = 0, el = 0;
    sunAzEl((double)time(nullptr), kwSpotLat, kwSpotLon, az, el);
    kwWindow(kwHz, el > 0, lo, hi);
  }
  for (int i = 0; i < n; i++) {
    kwOrder[i] = (uint16_t)i;
    const bool pos = r[i].lat <= 90.0f;
    kwKm[i] = !pos ? 65535 : (uint16_t)(kwSpotKind == KWS_NONE ? distanceKm(homeLat, homeLon, r[i].lat, r[i].lon) : distanceKm(kwSpotLat, kwSpotLon, r[i].lat, r[i].lon));
    kwCost[i] = kwKm[i];
    if (kwSpotKind == KWS_NONE || !pos) continue;
    const int km = kwKm[i], snr = r[i].snr == 0 ? 10 : r[i].snr > 30 ? 30 : r[i].snr;           // SNR'ı yazılmayan alıcı: ortanın altı say
    uint32_t c = kwSpotKind == KWS_SPOTTER ? km : km < lo ? (lo - km) * 2 : km > hi ? km - hi : 0;
    c += (uint32_t)(30 - snr) * 40;                                                             // 10 dB daha iyi alıcı = 400 km
    if (r[i].usersMax > 0 && r[i].users >= r[i].usersMax) c += 1500;                             // (liste alındığında doluydu)
    if (kwHz / 1000 < r[i].loKhz || kwHz / 1000 > r[i].hiKhz) c += 30000;
    kwCost[i] = c < 65000 ? c : 65000;
  }
  qsort(kwOrder, n, sizeof(uint16_t), kwCmpCost);
}

// Vekil sunucu adresi mi? Bu adreslere hiçbir yoldan bağlanılmaz.
static bool kwIsProxy(const char* host) {
  char h[64];
  size_t k = 0;
  for (; host[k] && k < sizeof(h) - 1; k++) h[k] = (char)tolower((unsigned char)host[k]);
  h[k] = 0;
  return strstr(h, "proxy") != nullptr || strstr(h, "kiwisdr.com") != nullptr;
}

// "http://ad:8073/" -> ad ve kapı. https, vekil ve sığmayan adres kabul edilmez.
static bool kwParseUrl(const char* u, char* host, size_t cap, uint16_t& port) {
  if (strncasecmp(u, "http://", 7) != 0) return false;
  u += 7;
  size_t k = 0;
  while (*u && *u != ':' && *u != '/') {
    if (k + 1 >= cap || !(isalnum((unsigned char)*u) || *u == '.' || *u == '-' || *u == '_')) return false;
    host[k++] = *u++;
  }
  host[k] = 0;
  long p = 8073;
  if (*u == ':') p = strtol(u + 1, nullptr, 10);
  if (k == 0 || p < 1 || p > 65535 || kwIsProxy(host)) return false;
  port = (uint16_t)p;
  return true;
}

// Alıcı adlarının çoğu "0-30 MHz SDR | Yer, çağrı" diye başlar; listede yer kalsın diye o baş kısım atılır
static void kwShortName(char* s) {
  char* p = s;
  while (*p == '?' || *p == ' ') p++;                    // (yazı tipinde olmayan simgeler)
  if (isdigit((unsigned char)*p)) {
    char* q = strcasestr(p, "SDR");
    if (q != nullptr && q - p < 20) {
      q += 3;
      while (*q && strchr(" ,|:-?", *q)) q++;
      if (strlen(q) >= 4) p = q;
    }
  }
  if (p != s && *p) memmove(s, p, strlen(p) + 1);
}

// İndirilen metni satır satır çözen akış: her satırda bir  "ad":"değer",  vardır; kayıt { ile başlar, } ile biter
class KwListSink : public Stream {
public:
  char*  line = nullptr;
  int    len = 0, seen = 0;
  bool   in = false, skip = false, urlOk = false, ended = false;
  KwRx   r;
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t* b, size_t n) override {
    for (size_t i = 0; i < n; i++) {
      if (b[i] != '\n') { if (len < KW_LINE - 1) line[len++] = (char)b[i]; continue; }
      line[len] = 0;
      row();
      len = 0;
    }
    return n;
  }
  int  available() override { return 0; }
  int  read() override { return -1; }
  int  peek() override { return -1; }
  void flush() override {}
private:
  void row() {
    char* p = line;
    while (*p == ' ' || *p == '\t' || *p == '\r') p++;
    if (*p == '{') { memset(&r, 0, sizeof(r)); r.lat = 99.0f; r.hiKhz = 30000; in = true; skip = urlOk = false; return; }
    if (*p == '}') { if (in) store(); in = false; return; }
    if (*p == ']') { ended = true; return; }
    if (!in || *p != '"') return;
    char* key = ++p;
    while (*p && *p != '"') p++;
    if (!*p) return;
    *p++ = 0;
    while (*p == ' ' || *p == ':') p++;
    if (*p != '"') return;
    char* v = ++p;
    char* w = v;
    for (; *p && *p != '"'; p++) {                       // \" ve \\ kaçışları
      if (*p == '\\' && p[1]) p++;
      if (*p != '\\') *w++ = *p;
    }
    *w = 0;
    if (!strcmp(key, "name")) {
      char a[120];
      rptFold(a, sizeof(a), v);
      for (char* c = a; *c; c++) if ((unsigned char)*c < 32) *c = ' ';
      kwShortName(a);
      snprintf(r.name, sizeof(r.name), "%.43s", a);
    }
    else if (!strcmp(key, "url"))       urlOk = kwParseUrl(v, r.host, sizeof(r.host), r.port);
    else if (!strcmp(key, "offline"))   { if (strcmp(v, "no") != 0) skip = true; }
    else if (!strcmp(key, "ext_api"))   { if (atoi(v) == 0) skip = true; }          // sahibi uygulamalara kapatmış
    else if (!strcmp(key, "freq_offset")) { if (atof(v) != 0) skip = true; }        // çeviricili (VHF) alıcı
    else if (!strcmp(key, "users"))     r.users = (uint8_t)constrain(atoi(v), 0, 99);
    else if (!strcmp(key, "users_max")) r.usersMax = (uint8_t)constrain(atoi(v), 0, 99);
    else if (!strcmp(key, "snr"))       { const char* c = strchr(v, ','); r.snr = (uint8_t)constrain(atoi(c ? c + 1 : v), 0, 99); }
    else if (!strcmp(key, "bands")) {
      char* e = nullptr;
      const double lo = strtod(v, &e);
      const double hi = *e == '-' ? strtod(e + 1, nullptr) : 0;
      if (hi > lo && lo >= 0 && hi <= 32000000.0) { r.loKhz = (uint16_t)(lo / 1000); r.hiKhz = (uint16_t)(hi / 1000); }
    }
    else if (!strcmp(key, "gps") && *v == '(') {
      char* e = nullptr;
      const float la = strtof(v + 1, &e);
      const float lo = *e == ',' ? strtof(e + 1, nullptr) : 999.0f;
      if (la >= -90.0f && la <= 90.0f && lo >= -180.0f && lo <= 180.0f && (la != 0.0f || lo != 0.0f)) { r.lat = la; r.lon = lo; }
    }
  }
  void store() {
    seen++;
    KwHead* h = (KwHead*)kwPend;
    if (skip || !urlOk || h->n >= KW_MAX) return;
    if (!r.name[0]) snprintf(r.name, sizeof(r.name), "%.43s", r.host);
    memcpy(kwPend + sizeof(KwHead) + sizeof(KwRx) * h->n, &r, sizeof(r));
    h->n++;
  }
};

// İndirme görevinde
static void kwListRun() {
  int res = -1;
  char* line = (char*)ps_malloc(KW_LINE);
  if (kwPend == nullptr || line == nullptr) res = -5;
  else if (WiFi.status() == WL_CONNECTED) {
    memset(kwPend, 0, KW_FILE_BYTES);
    WiFiClient client;
    HTTPClient http;
    http.setTimeout(10000);
    if (http.begin(client, KW_LIST_URL)) {
      http.setUserAgent(USER_AGENT);
      res = http.GET();
      if (res == HTTP_CODE_OK) {
        KwListSink sink;
        sink.line = line;
        const int got = http.writeToStream(&sink);
        KwHead* h = (KwHead*)kwPend;
        const uint32_t t = (uint32_t)time(nullptr);
        h->unix = t > 1700000000UL ? t : 0;
        res = got < 0 || !sink.ended ? -3 : h->n == 0 ? -2 : 0;                     // yarım inen liste kullanılmaz
        Serial.printf("KiwiSDR listesi: %d bayt, %d alici, %d uygun (%d)\n", got, sink.seen, (int)h->n, res);
      } else Serial.printf("KiwiSDR listesi: HTTP %d\n", res);
      http.end();
    }
  }
  free(line);
  kwPendHttp = res;
  __sync_synchronize();
  kwListReady = true;
}

static void kwListRequest() {
  if (kwListBusy || fetchTaskHandle == nullptr) return;
  if (WiFi.status() != WL_CONNECTED) { kwListHttp = -1; return; }
  if (kwPend == nullptr) kwPend = (uint8_t*)ps_malloc(KW_FILE_BYTES);
  if (kwPend == nullptr) { kwListHttp = -5; return; }
  kwTriedMs = millis() | 1;
  kwListBusy = true;
  kwListReady = false;
  kwListJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Liste yaşlandıysa kendiliğinden, düğmeyle en çok saatte bir (hatadan sonra 10 dakikada bir)
static bool kwListMay(uint32_t now, bool manual) {
  if (kwListBusy) return false;
  if (kwTriedMs != 0 && (int32_t)(now - kwTriedMs) < (int32_t)(kwListHttp != 0 ? KW_RETRY_MS : KW_MANUAL_MS)) return false;
  if (manual || kwCount() == 0) return true;
  const uint32_t t = (uint32_t)time(nullptr), u = ((KwHead*)kwBlob)->unix;
  return t > 1700000000UL && (u == 0 || t < u || t - u > KW_LIST_AGE_S);
}

static void kwLoad() {
  if (kwCount() > 0 || !kwListMem() || !meshFsReady()) return;
  size_t got = 0;
  const FsReadStatus st = fsReadWithCrc(FFat, "/kiwi.dat", KW_MAGIC, KW_VER, kwBlob, KW_FILE_BYTES, &got);
  KwHead* h = (KwHead*)kwBlob;
  if (st != FS_READ_OK || got < sizeof(KwHead) || h->n > KW_MAX || got != sizeof(KwHead) + sizeof(KwRx) * h->n) memset(kwBlob, 0, KW_FILE_BYTES);
  KwRx* r = (KwRx*)(kwBlob + sizeof(KwHead));
  for (int i = 0; i < h->n; i++) { r[i].name[sizeof(r[i].name) - 1] = 0; r[i].host[sizeof(r[i].host) - 1] = 0; }
  kwSort();
}

// ---------- ayarlar (NVS kwf, kwm, kws) ----------
static void kwOwnLoad(char* s) {
  char* save = nullptr;
  for (char* t = strtok_r(s, "\n", &save); t != nullptr; t = strtok_r(nullptr, "\n", &save)) kwOwnPut(t);
}

static void kwPrefs() {
  if (kwPrefsLoaded) return;
  kwPrefsLoaded = true;
  Preferences p;
  p.begin("airradar", true);
  const uint32_t f = p.getULong("kwf", kwHz);
  const uint8_t m = p.getUChar("kwm", kwMode), s = p.getUChar("kws", kwStep);
  char own[KW_OWN * 64] = "";
  if (p.isKey("kwown")) p.getString("kwown", own, sizeof(own));
  p.end();
  if (own[0]) kwOwnLoad(own);
  if (f >= KW_MIN_HZ && f <= KW_MAX_HZ) kwHz = f;
  if (m < KW_MODES) kwMode = m;
  if (s < KW_STEPS) kwStep = s;
}

// ---------- kendi alıcıların (NVS kwown: "ad:kapı" satırları) ----------
// "ad", "ad:kapı" ya da "http://ad:kapı/". Dönüş: 0 tamam, 1 geçersiz, 2 vekil adresi, 3 yer yok, 4 zaten var
static int kwOwnPut(const char* text) {
  char u[80];
  KwRx r;
  memset(&r, 0, sizeof(r));
  while (*text == ' ') text++;
  snprintf(u, sizeof(u), "%s%.70s", strncasecmp(text, "http://", 7) == 0 ? "" : "http://", text);
  for (size_t k = strlen(u); k > 0 && u[k - 1] == ' '; k--) u[k - 1] = 0;
  if (!kwParseUrl(u, r.host, sizeof(r.host), r.port)) return kwIsProxy(u) ? 2 : 1;
  const char* c = strchr(u + 7, ':');
  for (c = c ? c + 1 : c; c && *c && *c != '/'; c++) if (!isdigit((unsigned char)*c)) return 1;
  for (int i = 0; i < kwOwnN; i++) if (strcasecmp(kwOwn[i].host, r.host) == 0 && kwOwn[i].port == r.port) return 4;
  if (kwOwn == nullptr || kwOwnN >= KW_OWN) return 3;
  snprintf(r.name, sizeof(r.name), "%.43s", r.host);
  r.lat = 99.0f;
  r.hiKhz = 30000;
  memcpy(&kwOwn[kwOwnN++], &r, sizeof(r));
  return 0;
}

static void kwOwnText(int i, char* out, size_t cap) {
  kwPrefs();
  out[0] = 0;
  if (i < kwOwnN) snprintf(out, cap, "%s:%u", kwOwn[i].host, (unsigned)kwOwn[i].port);
}

static void kwOwnSave() {
  char s[KW_OWN * 64] = "";
  size_t n = 0;
  for (int i = 0; i < kwOwnN; i++) n += (size_t)snprintf(s + n, sizeof(s) - n, "%s:%u\n", kwOwn[i].host, (unsigned)kwOwn[i].port);
  Preferences p;
  p.begin("airradar", false);
  if (n > 0) p.putString("kwown", s); else p.remove("kwown");
  p.end();
}

// '\n' ile ayrılmış adresler listenin yerine geçer. apply false: yalnızca denetler. Dönüş: hatalı satır (1..), 0: hepsi iyi
static int kwOwnSet(const char* lines, bool apply) {
  kwPrefs();
  if (kwOwn == nullptr) return 1;
  KwRx old[KW_OWN];
  const int oldN = kwOwnN;
  memcpy(old, kwOwn, sizeof(old));
  kwOwnN = 0;
  int bad = 0, k = 0;
  while (*lines && bad == 0) {
    char one[80];
    size_t n = 0;
    k++;
    while (*lines && *lines != '\n') { if (n < sizeof(one) - 1) one[n++] = *lines; lines++; }
    one[n] = 0;
    if (*lines) lines++;
    if (n > 0 && kwOwnPut(one) % 4 != 0) bad = k;
  }
  if (bad == 0 && apply) { kwOwnSave(); return 0; }
  memcpy(kwOwn, old, sizeof(old));
  kwOwnN = oldN;
  return bad;
}

// showScreen'den: dinleme sayfasından çıkılıyor ya da yeni liste geldi (flaşa yazarken ekran siyah olmalı)
static bool kwSaveDue(int id) {
  if (kwListDirty) return true;
  return (kwPrefsDirty || kwVolDirty) && id != SCR_KIWI && id != SCR_KEYBOARD;
}

static void kwSave() {
  if (kwListDirty) {
    kwListDirty = false;
    if (kwCount() > 0 && meshFsReady()) {
      const bool ok = fsAtomicWriteWithCrc(FFat, "/kiwi.dat", KW_MAGIC, KW_VER, kwBlob, sizeof(KwHead) + sizeof(KwRx) * kwCount());
      if (!ok) Serial.println("KiwiSDR listesi SAKLANAMADI");
    }
  }
  if (kwPrefsDirty) {
    kwPrefsDirty = false;
    Preferences p;
    p.begin("airradar", false);
    p.putULong("kwf", kwHz);
    p.putUChar("kwm", kwMode);
    p.putUChar("kws", kwStep);
    p.end();
  }
  if (kwVolDirty) { kwVolDirty = false; sndSave(); }
}

// ---------- gönderme ----------
static void kwWsSend(uint8_t opcode, const uint8_t* p, size_t n) {
  if (n > 125) return;
  uint8_t b[131];
  const uint32_t m = esp_random();
  b[0] = 0x80 | opcode;
  b[1] = (uint8_t)(0x80 | n);                            // istemci çerçevesi maskeli olmak zorunda
  memcpy(b + 2, &m, 4);
  for (size_t i = 0; i < n; i++) b[6 + i] = p[i] ^ b[2 + (i & 3)];
  kwClient.write(b, 6 + n);                              // tek parça: yarım çerçeve gitmesin
}

static void kwSend(const char* s) {
  kwWsSend(1, (const uint8_t*)s, strlen(s));
}

static void kwSendTune() {
  char s[100];
  const KwMode& m = KW_MODE[kwMode];
  const int32_t f = (int32_t)kwHz - kwOffHz + m.shift;
  snprintf(s, sizeof(s), "SET mod=%s low_cut=%d high_cut=%d freq=%ld.%03ld", m.kiwi, (int)m.lo, (int)m.hi, (long)(f / 1000), (long)(f % 1000));
  kwSend(s);
}

// ---------- ses ----------
static bool kwReading() {
  return kwText && kwMode == KWM_CW;
}

// Mors çözücü 55_mors_dtmf.ino'dakidir: alıcının sesi mikrofon yerine onun süzgeçlerine verilir. Bu sayfada mikrofon kapalıdır.
static void kwCwReset() {
  kwCwN = 0;
  cwReset();
}

static void kwAudioReset() {
  kwStHead = kwStTail = 0;
  kwFilling = true;
  kwLevel = 0;
  kwPos = 0;
  memset(kwH, 0, sizeof(kwH));
  rlFlushSpeaker();
  if (kwText) kwCwReset();
}

// 12 kHz -> 16 kHz: dört noktalı ara değer (Catmull-Rom). Hız, bekleyen sesin miktarına göre en çok binde 4 oynatılır:
// karşı alıcının saati ile bizimki aynı değildir, yoksa bekleme halkası saatler içinde boşalır ya da taşar.
static void kwResample(const int16_t* s, int n) {
  float adj = (kwLevel - (float)(kwFillAt + 1400)) / 2000000.0f;
  adj = kwFilling ? 0 : constrain(adj, -0.004f, 0.004f);
  const float step = kwRate / 16000.0f * (1.0f + adj);
  const bool rd = kwReading();
  for (int i = 0; i < n; i++) {
    kwH[0] = kwH[1]; kwH[1] = kwH[2]; kwH[2] = kwH[3]; kwH[3] = s[i];
    while (kwPos < 1.0f) {
      const float t = kwPos, a = kwH[0], b = kwH[1], c = kwH[2], d = kwH[3];
      const float v = b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
      if (kwStHead - kwStTail < KW_STAGE) {
        const int16_t o = (int16_t)constrain((int)lroundf(v), -32768, 32767);
        kwStage[kwStHead & (KW_STAGE - 1)] = o;
        kwStHead++;
        if (rd) { kwCwBuf[kwCwN++] = o; if (kwCwN == MIC_BLOCK) { micProcess(kwCwBuf, kwCwN); kwCwN = 0; } }
      }
      kwPos += step;
    }
    kwPos -= 1.0f;
  }
  if (rd) cwDrain();
}

static int kwAdpcm(uint8_t nib) {
  static const int8_t NEXT[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
  static const uint16_t STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494,
    544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
    12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
  const int st = STEP[kwAdIdx];
  int d = st >> 3;
  if (nib & 1) d += st >> 2;
  if (nib & 2) d += st >> 1;
  if (nib & 4) d += st;
  kwAdPrev = constrain(nib & 8 ? kwAdPrev - d : kwAdPrev + d, -32768, 32767);
  kwAdIdx = constrain(kwAdIdx + NEXT[nib & 7], 0, 88);
  return kwAdPrev;
}

static void kwSnd(const uint8_t* p, uint32_t n) {
  if (n < 10) return;
  const uint8_t flags = p[3];
  const uint32_t seq = (uint32_t)p[4] | ((uint32_t)p[5] << 8) | ((uint32_t)p[6] << 16) | ((uint32_t)p[7] << 24);
  kwDbm = (int)lroundf((((uint16_t)p[8] << 8) | p[9]) * 0.1f - 127.0f);
  if (flags & 0x08) return;                              // iki kanallı (IQ): istenmedi
  if (flags & 0x20) { kwAdIdx = kwAdPrev = 0; kwMute = false; }                     // sunucu çözücüyü sıfırladı
  if (kwSeqOk && seq != kwSeq && (flags & 0x10) && !(flags & 0x20) && !kwMute) {    // paket atlandı: ADPCM artık tutmaz
    kwSend("SET reinit");
    kwMute = true;
  }
  kwSeq = seq + 1;
  kwSeqOk = true;
  const uint8_t* d = p + 10;
  uint32_t left = n - 10;
  const bool play = !kwFirst && !kwMute;                 // ilk paket kanalın önceki kullanıcısından kalmış olabilir: çözülür, çalınmaz
  int16_t pcm[256];
  if (flags & 0x10) {
    while (left > 0) {
      int k = 0;
      for (; k < 256 && left > 0; left--) {
        const uint8_t b = *d++;
        pcm[k++] = (int16_t)kwAdpcm(b & 15);
        pcm[k++] = (int16_t)kwAdpcm(b >> 4);
      }
      if (play) kwResample(pcm, k);
    }
  } else {
    const bool le = (flags & 0x80) != 0;
    while (left >= 2) {
      int k = 0;
      for (; k < 256 && left >= 2; left -= 2, d += 2) pcm[k++] = (int16_t)(le ? d[0] | (d[1] << 8) : (d[0] << 8) | d[1]);
      if (play) kwResample(pcm, k);
    }
  }
  kwFirst = false;
  if (kwState == KW_WAIT) { kwState = KW_ON; kwNote[0] = 0; }
}

// Bekleme halkasından hoparlör kuyruğuna. Kesinti olursa bir dahaki sefere daha çok biriktirilir.
static void kwPump() {
  if (kwStage == nullptr) return;
  const uint32_t queued = AUDIO_RING - audioRingFree();
  uint32_t have = kwStHead - kwStTail;
  if (!kwFilling && queued == 0 && have == 0) {
    kwFilling = true;
    kwCuts++;
    kwFillAt = kwFillAt + 2400 > KW_FILL_MAX ? KW_FILL_MAX : kwFillAt + 2400;
  }
  if (have + queued > KW_LEVEL_MAX) {                    // uzun bir duraklamadan sonra yığılan ses: geride kalma
    const uint32_t drop = have + queued - KW_FILL_MAX;
    kwStTail += drop < have ? drop : have;
    have = kwStHead - kwStTail;
  }
  if (kwFilling) {
    if (have < kwFillAt) return;
    kwFilling = false;
    kwLevel = (float)have;
  }
  kwLevel += ((float)(have + queued) - kwLevel) * 0.002f;
  uint32_t room = audioRingFree();
  while (have > 0 && room > 0) {
    const uint32_t at = kwStTail & (KW_STAGE - 1);
    uint32_t k = KW_STAGE - at;
    if (k > have) k = have;
    if (k > room) k = room;
    if (k > 320) k = 320;
    audioPush(kwStage + at, (int)k);
    kwStTail += k;
    have -= k;
    room -= k;
  }
}

// ---------- bağlantı ----------
static void kwEnd(const char* note) {
  if (kwState == KW_CONNECTING) { kwAbort = true; snprintf(kwNote, sizeof(kwNote), "%s", tr(note)); return; }
  if (kwState != KW_OFF) {
    const uint8_t bye[2] = {0x03, 0xE8};
    const bool had = kwState == KW_ON;
    if (kwClient.connected()) kwWsSend(8, bye, 2);       // alıcıdaki yerimiz hemen boşalsın
    kwClient.stop();
    kwAudioReset();
    kwState = KW_OFF;
    Serial.printf("KiwiSDR: kapandi (%s), %s, %lu ms, %lu bayt, kapanis kodu %d, kesinti %lu\n", note[0] ? note : "kullanici", had ? "ses geldi" : "ses gelmedi",
                  (unsigned long)(millis() - kwStartMs), (unsigned long)kwRxBytes, kwWsOp == 8 && kwCtlLen >= 2 ? (kwCtl[0] << 8) | kwCtl[1] : 0, (unsigned long)kwCuts);
  }
  snprintf(kwNote, sizeof(kwNote), "%s", tr(note));
}

static void kwStart() {
  if (kwState != KW_OFF || !kwCur.host[0]) return;
  kwNote[0] = 0;
  kwTouchMs = millis();
  if (kwIsProxy(kwCur.host)) return;
  if (WiFi.status() != WL_CONNECTED || fetchTaskHandle == nullptr) { snprintf(kwNote, sizeof(kwNote), "%s", tr("WiFi: NOT CONNECTED")); return; }
  if (!kwRadioMem()) { snprintf(kwNote, sizeof(kwNote), "%s", tr("NO MEMORY FOR SOUND")); return; }
  if (!sndBegin()) { snprintf(kwNote, sizeof(kwNote), "%s", tr("SOUND IS OFF (SETTINGS > SOUND)")); return; }
  kwWs = 0; kwMsgLen = 0; kwMsgCut = false; kwCtlLen = 0; kwWsMsgOp = 0;
  kwFirst = true; kwMute = false; kwSeqOk = false; kwAdIdx = kwAdPrev = 0;
  kwRate = 12000.0f; kwOffHz = 0; kwDbm = -127; kwLimitMin = 0; kwCuts = 0; kwFillAt = KW_FILL;
  kwReadyTune = kwTuneDirty = kwArSent = false;
  kwRxBytes = 0;
  kwAudioReset();
  kwAbort = false;
  kwConnErr = 0;
  kwState = KW_CONNECTING;
  kwJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// İndirme görevinde: TCP bağlantısı ve WebSocket'e geçiş
static void kwConnect() {
  static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  int err = 1;
  const uint32_t c0 = millis();
  IPAddress ip;
  kwClient.stop();
  const bool dns = !kwAbort && WiFi.status() == WL_CONNECTED && WiFi.hostByName(kwCur.host, ip) == 1;
  const uint32_t c1 = millis();
  if (dns && !kwAbort && kwClient.connect(kwCur.host, kwCur.port, 5000)) {
    char key[25], req[360];
    for (int i = 0; i < 21; i++) key[i] = B64[esp_random() & 63];
    key[21] = "AQgw"[esp_random() & 3];                  // 16 bayt = 22 im: sonuncunun yalnızca 2 biti anlamlı
    key[22] = key[23] = '=';
    key[24] = 0;
    const uint32_t t = (uint32_t)time(nullptr);
    snprintf(req, sizeof(req), "GET /%lu/SND HTTP/1.1\r\nHost: %s:%u\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nUser-Agent: %s\r\n\r\n",
             (unsigned long)(t > 1700000000UL ? t : 1000000000UL + esp_random() % 700000000UL), kwCur.host, (unsigned)kwCur.port, key, USER_AGENT);
    kwClient.print(req);
    char head[16] = "";
    size_t hn = 0;
    int ends = 0;
    const uint32_t t0 = millis();
    while (ends < 4 && !kwAbort && millis() - t0 < 6000) {
      const int c = kwClient.read();
      if (c < 0) {
        if (!kwClient.connected()) break;
        delay(10);
        continue;
      }
      if (hn < sizeof(head) - 1) { head[hn++] = (char)c; head[hn] = 0; }
      ends = c == ((ends & 1) ? '\n' : '\r') ? ends + 1 : c == '\r' ? 1 : 0;
    }
    err = ends < 4 ? 2 : strncmp(head, "HTTP/1.1 101", 12) != 0 ? 3 : 0;
  }
  if (err != 0 || kwAbort) kwClient.stop();
  Serial.printf("KiwiSDR %s:%u: %d (%s, adres %lu ms, baglanma %lu ms)\n", kwCur.host, (unsigned)kwCur.port, err, err == 0 ? "baglandi" : !dns ? "adres bulunamadi" : err == 1 ? "cevap vermedi" : "WebSocket acilmadi",
                (unsigned long)(c1 - c0), (unsigned long)(millis() - c1));
  kwConnErr = err;
  __sync_synchronize();
  kwState = (err == 0 && !kwAbort) ? KW_WAIT : KW_OFF;
}

// Tek "ad=değer". false: bağlantı kapandı
static bool kwParam(const char* name, const char* v) {
  char s[80];
  if (!strcmp(name, "audio_rate")) {
    const int r = atoi(v);
    if (r < 4000 || r > 48000) { kwEnd("unexpected answer from the receiver"); return false; }
    if (!kwReadyTune) kwRate = (float)r;                 // (sample_rate daha kesindir)
    if (!kwArSent) {
      kwArSent = true;
      snprintf(s, sizeof(s), "SET AR OK in=%d out=44100", r);
      kwSend(s);
    }
  } else if (!strcmp(name, "sample_rate")) {
    const float r = strtof(v, nullptr);                  // gerçek hız (ör. 11998,9): saat farkını baştan kapatır
    if (r >= 4000 && r <= 48000) kwRate = r;
    if (!kwReadyTune) {
      // audio_rate beklenmez: o ileti on kilobaytlarca yapılandırmanın arkasından gelir. Sunucu, beşinci keepalive'a kadar bu
      // komutların hepsini almadıysa bağlantıyı kapatıyor (rx_sound.cpp connection_hang); yavaş hatta 4-5 saniyede kapanıyordu (5.67.1)
      if (!kwArSent) { kwArSent = true; kwSend(kwRate > 16000 ? "SET AR OK in=20250 out=44100" : "SET AR OK in=12000 out=44100"); }
      kwSend("SET squelch=0 max=0");
      kwSend("SET genattn=0");
      kwSend("SET gen=0 mix=-1");
      kwSend("SET ident_user=HamDeck");
      kwReadyTune = true;
      kwSendTune();
      kwSend("SET agc=1 hang=0 thresh=-100 slope=6 decay=1000 manGain=50");
      kwSend("SET compression=1");
      kwSend("SET keepalive");
    }
  } else if (!strcmp(name, "freq_offset")) {
    const int32_t o = (int32_t)lround(strtod(v, nullptr) * 1000.0);
    if (o != kwOffHz) { kwOffHz = o; if (kwReadyTune) kwSendTune(); }
  } else if (!strcmp(name, "audio_adpcm_state")) {
    const char* c = strchr(v, ',');
    kwAdIdx = constrain(atoi(v), 0, 88);
    kwAdPrev = c ? constrain(atoi(c + 1), -32768, 32767) : 0;
  } else if (!strcmp(name, "inactivity_timeout")) {
    kwLimitMin = atoi(v);
  } else if (!strcmp(name, "too_busy")) { kwEnd("the receiver is full, try another one"); return false;
  } else if (!strcmp(name, "badp")) {
    const int b = atoi(v);
    if (b != 0) { kwEnd(b == 1 ? "this receiver needs a password" : b == 5 ? "one connection per address: already connected" : "the receiver refused the connection"); return false; }
  } else if (!strcmp(name, "down") || !strcmp(name, "redirect")) { kwEnd("the receiver is out of service now"); return false;
  } else if (!strcmp(name, "ip_limit") || !strcmp(name, "inactivity_kick") || !strcmp(name, "password_timeout") || !strncmp(name, "kick", 4)) { kwEnd("the receiver ended the session (time limit)"); return false; }
  return true;
}

// Tam bir ileti geldi (kwMsg, kwMsgLen). false: bağlantı kapandı
static bool kwHandle() {
  if (kwMsgLen >= 10 && !memcmp(kwMsg, "SND", 3)) { if (!kwMsgCut) kwSnd(kwMsg, kwMsgLen); return true; }
  if (kwMsgLen < 5 || memcmp(kwMsg, "MSG", 3) != 0) return true;
  kwMsg[kwMsgLen] = 0;
  char* p = (char*)kwMsg + 4;                            // (yapılandırma iletileri on kilobaytlarcadır: baş tarafı okunur, gerisi atılır)
  while (*p) {
    while (*p == ' ') p++;
    char* name = p;
    while (*p && *p != ' ') p++;
    if (*p) *p++ = 0;
    else if (kwMsgCut) break;                            // sonuncu ad=değer yarım olabilir
    char* v = strchr(name, '=');
    if (v) *v++ = 0;
    if (name[0] && !kwParam(name, v ? v : name + strlen(name))) return false;
  }
  return true;
}

// Soketten gelen baytlar. false: bağlantı kapandı
static bool kwFeed(const uint8_t* b, int n) {
  int i = 0;
  while (i < n) {
    if (kwWs == 0) { kwWsFin = b[i] >> 7; kwWsOp = b[i] & 15; kwWs = 1; i++; continue; }
    if (kwWs == 1) {
      if (b[i] & 0x80) { kwEnd("unexpected answer from the receiver"); return false; }       // sunucu maskelemez
      kwWsLeft = b[i] & 127;
      kwWsNeed = kwWsLeft == 126 ? 2 : kwWsLeft == 127 ? 8 : 0;
      if (kwWsNeed) kwWsLeft = 0;
      if (kwWsOp < 8 && kwWsOp != 0) { kwWsMsgOp = kwWsOp; kwMsgLen = 0; kwMsgCut = false; }
      if (kwWsOp >= 8) kwCtlLen = 0;
      kwWs = kwWsNeed ? 2 : 3;
      i++;
      if (kwWs == 2 || kwWsLeft > 0) continue;
    } else if (kwWs == 2) {
      if (kwWsLeft >> 24) { kwEnd("unexpected answer from the receiver"); return false; }
      kwWsLeft = (kwWsLeft << 8) | b[i++];
      if (--kwWsNeed > 0) continue;
      kwWs = 3;
      if (kwWsLeft > 0) continue;
    } else {
      uint32_t k = (uint32_t)(n - i);
      if (k > kwWsLeft) k = kwWsLeft;
      if (kwWsOp >= 8) { for (uint32_t j = 0; j < k && kwCtlLen < 125; j++) kwCtl[kwCtlLen++] = b[i + j]; }
      else {
        uint32_t c = KW_MSG - kwMsgLen;
        if (c > k) c = k;
        memcpy(kwMsg + kwMsgLen, b + i, c);
        kwMsgLen += c;
        if (c < k) kwMsgCut = true;
      }
      i += (int)k;
      kwWsLeft -= k;
      if (kwWsLeft > 0) continue;
    }
    kwWs = 0;                                            // çerçeve bitti
    if (kwWsOp == 9) kwWsSend(10, kwCtl, kwCtlLen);
    else if (kwWsOp == 8) { kwEnd("the receiver closed the connection"); return false; }
    else if (kwWsOp < 8 && kwWsFin) { if (!kwHandle()) return false; kwMsgLen = 0; kwMsgCut = false; }
  }
  return true;
}

static void kwTouched() {
  kwTouchMs = millis();
}

// Ana döngüden
static void kwService(uint32_t now) {
  if (kwListReady) {
    kwListReady = false;
    kwListBusy = false;
    kwListHttp = kwPendHttp;
    if (kwListHttp == 0 && kwListMem()) {
      memcpy(kwBlob, kwPend, KW_FILE_BYTES);
      kwSort();
      kwPage = 0;
      kwListDirty = true;
    }
    free(kwPend);
    kwPend = nullptr;
    if (screen == SCR_KIWI_LIST) showScreen(SCR_KIWI_LIST);
  }
  if (kwDelAsk >= 0 && (int32_t)(now - kwDelMs) > 3000) { kwDelAsk = -1; if (screen == SCR_KIWI_LIST) drawKiwiList(); }
  static int was = KW_OFF;
  const int st = kwState;
  if (was == KW_CONNECTING && st == KW_OFF && !kwAbort) {
    static const char* const WHY[4] = {"", "could not connect to the receiver", "no answer from the receiver", "the receiver refused the connection"};
    snprintf(kwNote, sizeof(kwNote), "%s", tr(WHY[kwConnErr & 3]));
    if (screen == SCR_KIWI) drawKiwiStatus();
  }
  if (was == KW_CONNECTING && st == KW_WAIT) {
    kwStartMs = kwRxMs = kwKeepMs = now;
    kwSend("SET auth t=kiwi p=#");                        // "#": parola yok
  }
  if (was != st && screen == SCR_KIWI) { drawKiwiButtons(); drawKiwiStatus(); }
  was = st;
  if (st == KW_CONNECTING) return;
  const bool open = kwPageOpen();
  if (st == KW_OFF) {
    if (!open && kwBlob != nullptr && !kwListDirty) kwFree();
    return;
  }
  if (kwAbort || screen == SCR_KIWI_LIST || !open) { kwEnd(""); return; }
  if (sstvTxOn || sstvTxCountMs || rdTxOn) { kwEnd("stopped"); return; }
  for (int k = 0; k < 6; k++) {                           // en çok ~9 kB
    const int have = kwClient.available();
    if (have <= 0) break;
    const int n = kwClient.read(kwIn, have > KW_CHUNK ? KW_CHUNK : have);
    if (n <= 0) break;
    kwRxMs = now;
    kwRxBytes += n;
    if (!kwFeed(kwIn, n)) return;
  }
  kwPump();
  if (!kwClient.connected() && kwClient.available() <= 0) { kwEnd(kwState == KW_WAIT ? "the receiver does not accept apps now" : "the receiver closed the connection"); return; }
  if (kwState == KW_WAIT && ((int32_t)(now - kwRxMs) > (int32_t)KW_SILENT_MS || (int32_t)(now - kwStartMs) > (int32_t)KW_WAIT_MS)) { kwEnd("the receiver does not accept apps now"); return; }
  if ((int32_t)(now - kwRxMs) > (int32_t)KW_SILENT_MS) { kwEnd("no answer from the receiver"); return; }
  if ((int32_t)(now - kwTouchMs) > (int32_t)KW_IDLE_MS) { kwEnd("stopped after 30 minutes without a touch"); return; }
  if (kwTuneDirty && kwReadyTune && (int32_t)(now - kwTuneMs) >= 80) { kwTuneDirty = false; kwTuneMs = now; kwSendTune(); }
  if (kwReadyTune && (int32_t)(now - kwKeepMs) >= 1000) { kwKeepMs = now; kwSend("SET keepalive"); }   // (ayar komutlarından önce sayılmasın)
  if (screen == SCR_KIWI && (int32_t)(now - kwDrawMs) >= 250) { kwDrawMs = now; drawKiwiMeter(); drawKiwiStatus(); if (kwReading() && cwDirty) { cwDirty = false; drawKiwiBands(); } }
}

// ---------- liste sayfası ----------
static int kwPages() {
  const int n = kwRows();
  return n <= KWL_PER ? 1 : (n + KWL_PER - 1) / KWL_PER;
}

static void kwFreqText(char* out, size_t cap) {
  snprintf(out, cap, "%lu.%02lu", (unsigned long)(kwHz / 1000), (unsigned long)(kwHz % 1000 / 10));
}

static void drawKiwiList() {
  char s[96], f[16], a[16];
  uiTitle(tr("KIWISDR RECEIVERS"));
  if (kwBlob == nullptr) kwLoad();                       // (uykudan dönüş: sayfa kapanınca liste bellekten bırakılmıştı)
  kwFreqText(f, sizeof(f));
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(s, sizeof(s), tr("will tune to %s kHz %s - touch a receiver to listen"), f, KW_MODE[kwMode].label);
  lcd.drawString(s, 240, 49);
  uint16_t col = green;
  const int n = kwCount();
  if (kwListBusy)          { snprintf(s, sizeof(s), "%s", tr("downloading the list...")); col = TFT_YELLOW; }
  else if (kwListHttp != 0) { snprintf(s, sizeof(s), tr("list could not be downloaded (%d)"), kwListHttp); col = TFT_YELLOW; }
  else if (kwSpotKind == KWS_SPOTTER) snprintf(s, sizeof(s), tr("for %s: receivers near %s, who heard it, come first (estimate)"), kwSpotCall, kwSpotBy);
  else if (kwSpotKind == KWS_STATION) snprintf(s, sizeof(s), tr("for %s: receivers at a likely distance come first (estimate)"), kwSpotCall);
  else {
    const uint32_t t = (uint32_t)time(nullptr), u = n > 0 ? ((KwHead*)kwBlob)->unix : 0;
    const uint32_t h = u != 0 && t > u ? (t - u) / 3600 : 0;
    snprintf(s, sizeof(s), tr("%d receivers open to apps, nearest first - %lu h old - rx.linkfanel.net"), n, (unsigned long)h);
  }
  lcd.setTextColor(col, TFT_BLACK);
  lcd.drawString(s, 240, 63);
  if (kwPage >= kwPages()) kwPage = kwPages() - 1;
  const KwRx* rx = n > 0 ? (const KwRx*)(kwBlob + sizeof(KwHead)) : nullptr;
  for (int i = 0; i < KWL_PER; i++) {
    const int k = kwPage * KWL_PER + i, y = KWL_Y0 + i * KWL_DY;
    if (k >= kwRows()) break;
    const bool own = k < kwOwnN;
    const int at = own ? 0 : kwOrder[k - kwOwnN];
    const KwRx& r = own ? kwOwn[k] : rx[at];
    const bool full = r.usersMax > 0 && r.users >= r.usersMax, out = kwHz / 1000 < r.loKhz || kwHz / 1000 > r.hiKhz;
    const uint16_t c = out ? greenDim : full ? (uint16_t)TFT_YELLOW : greenBright;
    uiKutu(16, y, own ? KWL_DEL_X - 20 : 448, KWL_H, 0, out ? greenDark : greenDim);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(c, TFT_BLACK);
    snprintf(s, sizeof(s), "%.27s", r.name);
    lcd.drawString(s, 24, y + 6);
    lcd.setTextSize(1);
    lcd.setTextColor(out ? greenDim : green, TFT_BLACK);
    if (own) {
      snprintf(s, sizeof(s), tr("your own receiver, port %u"), (unsigned)r.port);
      lcd.drawString(s, 24, y + 29);
      uiButton(KWL_DEL_X, y, KWL_DEL_W, KWL_H, tr(kwDelAsk == k ? "SURE" : "DEL"), kwDelAsk == k);
      continue;
    }
    snprintf(s, sizeof(s), "%.34s   %u.%u-%u.%u MHz", r.host, r.loKhz / 1000u, r.loKhz / 100u % 10u, r.hiKhz / 1000u, r.hiKhz / 100u % 10u);
    lcd.drawString(s, 24, y + 29);
    lcd.setTextDatum(top_right);
    snprintf(s, sizeof(s), tr("%u / %u users"), (unsigned)r.users, (unsigned)r.usersMax);
    if (r.snr > 0) snprintf(s + strlen(s), sizeof(s) - strlen(s), "  SNR %u", (unsigned)r.snr);
    lcd.drawString(s, 456, y + 29);
    lcd.setTextSize(2);
    lcd.setTextColor(c, TFT_BLACK);
    if (kwKm[at] != 65535) fmtDistance(a, sizeof(a), kwKm[at]);
    else snprintf(a, sizeof(a), "?");
    lcd.drawString(a, 456, y + 6);
  }
  if (n == 0 && !kwListBusy) uiCenterText(tr("no list yet: touch UPDATE"), 290, green);
  uiButton(KWL_BACK_X, MB_Y, KWL_BACK_W, MB_H, tr("BACK"), false);
  uiButton(KWL_PREV_X, MB_Y, KWL_PN_W, MB_H, "<", false);
  snprintf(s, sizeof(s), "%d/%d>", kwPage + 1, kwPages());
  uiButton(KWL_NEXT_X, MB_Y, KWL_PN_W, MB_H, s, false);
  uiButton(KWL_UPD_X, MB_Y, KWL_UPD_W, MB_H, tr("UPDATE"), kwListBusy);
  uiButton(KWL_ADD_X, MB_Y, KWL_ADD_W, MB_H, tr("ADD"), false);
}

static void kiwiListTap(int x, int y) {
  const int ask = kwDelAsk;
  kwDelAsk = -1;
  if (inRect(x, y, KWL_BACK_X, MB_Y, KWL_BACK_W, MB_H)) { showScreen(kwBack); return; }
  if (inRect(x, y, KWL_ADD_X, MB_Y, KWL_ADD_W, MB_H)) {
    if (kwOwnN >= KW_OWN) uiCenterText(tr("4 receivers at most: delete one first"), 62, TFT_YELLOW);
    else openKeyboard(KB_KIWI_HOST, "RECEIVER ADDRESS", "e.g. kiwi.example.org:8073", "", 62, 0);
    return;
  }
  if (inRect(x, y, KWL_PREV_X, MB_Y, KWL_PN_W, MB_H)) { if (kwPage > 0) { kwPage--; drawKiwiList(); } return; }
  if (inRect(x, y, KWL_NEXT_X, MB_Y, KWL_PN_W, MB_H)) { if (kwPage < kwPages() - 1) { kwPage++; drawKiwiList(); } return; }
  if (inRect(x, y, KWL_UPD_X, MB_Y, KWL_UPD_W, MB_H)) {
    if (kwListMay(millis(), true)) { kwListRequest(); drawKiwiList(); }
    return;
  }
  if (x < 16 || x >= 464 || y < KWL_Y0 || y >= KWL_Y0 + KWL_PER * KWL_DY) return;
  const int k = kwPage * KWL_PER + (y - KWL_Y0) / KWL_DY;
  if (k < kwOwnN && x >= KWL_DEL_X - 4) {                // ikinci dokunuşla siler
    if (ask != k) { kwDelAsk = k; kwDelMs = millis(); drawKiwiList(); return; }
    memmove(&kwOwn[k], &kwOwn[k + 1], sizeof(KwRx) * (kwOwnN - k - 1));
    kwOwnN--;
    lcd.fillScreen(TFT_BLACK);
    kwOwnSave();
    drawKiwiList();
    return;
  }
  if (ask >= 0) drawKiwiList();
  if (k >= kwRows() || kwState != KW_OFF) return;        // (önceki bağlantı kapanıyor olabilir)
  if (k < kwOwnN) memcpy(&kwCur, &kwOwn[k], sizeof(KwRx));
  else memcpy(&kwCur, kwBlob + sizeof(KwHead) + sizeof(KwRx) * kwOrder[k - kwOwnN], sizeof(KwRx));
  kwStart();
  showScreen(SCR_KIWI);
}

static void kwOpenList(int back) {
  kwBack = back;
  kwPage = 0;
  kwPrefs();
  if (kwCount() > 0) kwSort();                           // (liste bellekte kalmışsa kwLoad yeniden dizmez)
  kwLoad();
  if (kwBlob != nullptr && kwListMay(millis(), false)) kwListRequest();
  showScreen(SCR_KIWI_LIST);
}

// DX & LOG menüsünden
static void kwOpen() {
  kwSpotKind = KWS_NONE;
  kwOpenList(SCR_DX_MENU);
}

// Dinlenecek istasyon: liste onu duyması beklenen alıcılara göre dizilir (kwOpenAt'ten önce çağrılır).
// Spotu başka biri verdiyse o duymuştur: ona yakın alıcılar en sağlam ipucudur. Yoksa istasyonun yeri (lat / lon, 0: çağrı işaretinden).
static void kwSpotAt(const char* call, const char* by, float lat, float lon) {
  char a[14];
  snprintf(kwSpotCall, sizeof(kwSpotCall), "%.13s", call);
  size_t k = 0;
  for (; by[k] && by[k] != '-' && by[k] != '#' && k < sizeof(a) - 1; k++) a[k] = by[k];          // "DL8LAS-#" -> "DL8LAS"
  a[k] = 0;
  snprintf(kwSpotBy, sizeof(kwSpotBy), "%s", a);
  if (a[0] && strcasecmp(a, call) != 0 && pfxPosition(a, kwSpotLat, kwSpotLon)) { kwSpotKind = KWS_SPOTTER; return; }
  kwSpotKind = KWS_STATION;
  if (spotHasPos(lat, lon)) { kwSpotLat = lat; kwSpotLon = lon; }
  else if (!pfxPosition(call, kwSpotLat, kwSpotLon)) kwSpotKind = KWS_NONE;
}

// Spot sayfasından: frekans ve kip hazır gelir (mode: QSO_MODE sırası), alıcıyı kullanıcı seçer
static void kwOpenAt(uint32_t hz, int mode, int back) {
  kwPrefs();
  if (hz >= KW_MIN_HZ && hz <= KW_MAX_HZ) {
    kwHz = hz;
    kwMode = mode == 2 ? KWM_CW : mode == 3 ? KWM_AM : mode == 1 && hz < 10000000UL && !(hz >= 5000000UL && hz < 5500000UL) ? KWM_LSB : KWM_USB;
    kwPrefsDirty = true;
  }
  kwOpenList(back);
}

// Ses düzeyi hızlı ayar panelinden değişti: ses akarken flaşa yazılmaz, sayfadan çıkarken saklanır
static void kwVolLater() {
  kwVolDirty = true;
}

// ---------- dinleme sayfası ----------
static void drawKiwiFreq() {
  char s[24];
  lcd.fillRect(16, KW_FREQ_Y, 448, KW_FREQ_H, TFT_BLACK);
  uiKutu(16, KW_FREQ_Y, 448, KW_FREQ_H, 0, greenBright);
  kwFreqText(s, sizeof(s));
  lcd.setTextDatum(middle_right);
  lcd.setTextSize(5);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(s, 340, KW_FREQ_Y + KW_FREQ_H / 2 + 2);
  lcd.setTextDatum(middle_left);
  lcd.setTextSize(3);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString("kHz", 358, KW_FREQ_Y + KW_FREQ_H / 2 + 6);
}

static void drawKiwiMeter() {
  char s[32];
  const bool on = kwState == KW_ON;
  const int v = on ? constrain(kwDbm, -127, -13) : -127;
  const int w = (v + 127) * 270 / 114, s9 = (127 - 73) * 270 / 114;
  int h = KW_SM_H;
  if (uiDolgulu()) {                                    // altında S ölçeği
    static const int8_t DBM[7] = {-121, -109, -97, -85, -73, -53, -33};
    static const char* const AD[7] = {"1", "3", "5", "7", "9", "+20", "+40"};
    h = 16;
    for (int i = 0; i < 7; i++) lcd.yaz(AD[i], 18 + (DBM[i] + 127) * 270 / 114, KW_SM_Y + 23, 1, YB_11, i > 4 ? (uint16_t)TFT_YELLOW : lcd.yaziRenk(green));
  }
  lcd.drawRect(16, KW_SM_Y, 274, h, greenDim);
  lcd.fillRect(18, KW_SM_Y + 2, w < s9 ? w : s9, h - 4, green);
  if (w > s9) lcd.fillRect(18 + s9, KW_SM_Y + 2, w - s9, h - 4, TFT_YELLOW);
  lcd.fillRect(18 + w, KW_SM_Y + 2, 270 - w, h - 4, TFT_BLACK);
  lcd.fillRect(296, KW_SM_Y, 168, KW_SM_H, TFT_BLACK);
  if (!on) return;
  if (kwDbm >= -72) snprintf(s, sizeof(s), "S9+%d %ddBm", kwDbm + 73, kwDbm);      // S9 = -73 dBm, bir S = 6 dB
  else snprintf(s, sizeof(s), "S%d %d dBm", kwDbm < -121 ? 0 : (kwDbm + 127) / 6, kwDbm);
  lcd.setTextDatum(middle_right);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(s, 464, KW_SM_Y + KW_SM_H / 2);
}

static void drawKiwiStatus() {
  char s[96];
  uint16_t col = greenBright;
  const uint32_t khz = kwHz / 1000;
  if (kwState == KW_CONNECTING)       { snprintf(s, sizeof(s), "%s", tr(kwAbort ? "stopping..." : "connecting...")); col = TFT_YELLOW; }
  else if (kwState == KW_WAIT)        { snprintf(s, sizeof(s), "%s", tr("connected, waiting for sound...")); col = TFT_YELLOW; }
  else if (kwState == KW_ON && (khz < kwCur.loKhz || khz > kwCur.hiKhz)) { snprintf(s, sizeof(s), "%s", tr("outside the range of this receiver")); col = TFT_YELLOW; }
  else if (kwState == KW_ON && kwFilling) { snprintf(s, sizeof(s), "%s", tr("buffering...")); col = TFT_YELLOW; }
  else if (kwState == KW_ON && kwReading() && cwLen > 0) snprintf(s, sizeof(s), tr("reading CW - %d WPM"), (int)lroundf(300.0f / cwDit));
  else if (kwState == KW_ON && kwLimitMin > 0) snprintf(s, sizeof(s), tr("listening - limit %d min"), kwLimitMin);
  else if (kwState == KW_ON)          snprintf(s, sizeof(s), "%s", tr("listening"));
  else if (kwNote[0])                 { snprintf(s, sizeof(s), "%s", kwNote); col = TFT_YELLOW; }
  else                                { snprintf(s, sizeof(s), "%s", tr("stopped")); col = green; }
  lcd.fillRect(16, KW_ST_Y, 448, 30, TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  if (lcd.textWidth(s) > 448) lcd.setTextSize(1);
  lcd.setTextColor(col, TFT_BLACK);
  lcd.drawString(s, 240, KW_ST_Y + 15);
}

static void drawKiwiButtons() {
  char s[24];
  for (int i = 0; i < KW_MODES; i++) uiButton(16 + i * 114, KW_MODE_Y, 106, KW_ROW_H, i == KWM_CW && kwMode == i ? tr(kwText ? "CW BANDS" : "CW TEXT") : KW_MODE[i].label, kwMode == i);
  uiButton(16, KW_STEP_Y, 140, KW_ROW_H, "-", false);
  snprintf(s, sizeof(s), tr("STEP %s"), KW_STEP[kwStep].label);
  uiButton(170, KW_STEP_Y, 140, KW_ROW_H, s, false);
  uiButton(324, KW_STEP_Y, 140, KW_ROW_H, "+", false);
  uiButton(SP3_BACK_X, MB_Y, SP3_W, MB_H, tr("BACK"), false);
  uiButton(SP3_DOP_X, MB_Y, SP3_W, MB_H, tr(kwState == KW_OFF ? "PLAY" : "STOP"), kwState != KW_OFF);
  if (sndVol == 0) snprintf(s, sizeof(s), "%s", tr("MUTED"));
  else snprintf(s, sizeof(s), tr("VOLUME %d"), (int)sndVol);
  uiButton(SP3_ALARM_X, MB_Y, SP3_W, MB_H, s, false);
}

// Frekansın içinde olduğu bandın düğmesi (yoksa -1)
static int kwBandNow() {
  static const uint16_t LO[KW_BANDS] = {1810, 3500, 5250, 7000, 10100, 14000, 18068, 21000, 24890, 28000}, HI[KW_BANDS] = {2000, 3800, 5450, 7200, 10150, 14350, 18168, 21450, 24990, 29700};
  for (int i = 0; i < KW_BANDS; i++) if (kwHz / 1000 >= LO[i] && kwHz / 1000 <= HI[i]) return i;
  return -1;
}

// Bant düğmeleri; CW'de istenirse yerlerinde çözülen yazının son üç satırı
static void drawKiwiBands() {
  const int h = KW_BAND_DY + KW_BAND_H;
  if (!kwReading()) {
    lcd.fillRect(16, KW_BAND_Y, 448, h, TFT_BLACK);
    for (int i = 0; i < KW_BANDS; i++) uiButton(16 + (i % 5) * 91, KW_BAND_Y + (i / 5) * KW_BAND_DY, 84, KW_BAND_H, KW_BAND[i].label, kwBandNow() == i);
    return;
  }
  lcd.fillRect(17, KW_BAND_Y + 1, 446, h - 2, TFT_BLACK);
  uiKutu(16, KW_BAND_Y, 448, h, 0, greenDim);
  lcd.setTextDatum(top_left);
  if (cwLen == 0) {
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(tr("Morse text appears here. Set STEP to 10 Hz, then tune with - and +"), 24, KW_BAND_Y + 14);
    lcd.drawString(tr("until the tone is clear (500 Hz). The first letters may be wrong;"), 24, KW_BAND_Y + 32);
    lcd.drawString(tr("a weak or fading signal cannot be read."), 24, KW_BAND_Y + 50);
    return;
  }
  char line[CW_COLS + 1];
  int row = (cwLen - 1) / CW_COLS - 2;
  if (row < 0) row = 0;
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  for (int k = 0; k < 3 && (row + k) * CW_COLS < cwLen; k++) {
    snprintf(line, sizeof(line), "%.*s", CW_COLS, cwText + (row + k) * CW_COLS);
    lcd.drawString(line, 24, KW_BAND_Y + 6 + k * 25);
  }
}

static void drawKiwi() {
  char s[80], a[16];
  uiTitle("KIWISDR");
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(s, sizeof(s), "%.36s", kwCur.name);
  lcd.drawString(s, 240, 48);
  a[0] = 0;
  if (kwCur.lat <= 90.0f) fmtDistance(a, sizeof(a), distanceKm(homeLat, homeLon, kwCur.lat, kwCur.lon));
  snprintf(s, sizeof(s), "%.55s   %s", kwCur.host, a);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(s, 240, 70);
  drawKiwiFreq();
  drawKiwiMeter();
  drawKiwiBands();
  drawKiwiButtons();
  drawKiwiStatus();
}

static void kwTune(uint32_t hz, int mode) {
  if (hz < KW_MIN_HZ) hz = KW_MIN_HZ;
  if (hz > KW_MAX_HZ) hz = KW_MAX_HZ;
  const bool modeNew = mode != kwMode;
  if (hz == kwHz && !modeNew) return;
  if (kwText && (modeNew || (hz > kwHz ? hz - kwHz : kwHz - hz) > 200)) kwCwReset();        // başka istasyon: yazı ve hız baştan
  const int band = kwBandNow();
  kwHz = hz;
  kwMode = (uint8_t)mode;
  kwPrefsDirty = true;
  kwTuneDirty = true;
  if (screen != SCR_KIWI) return;
  drawKiwiFreq();
  if (modeNew) { drawKiwiButtons(); if (kwText) drawKiwiBands(); }
  if (!kwReading() && kwBandNow() != band) drawKiwiBands();
}

static void kiwiTap(int x, int y) {
  kwTouched();
  if (inRect(x, y, SP3_BACK_X, MB_Y, SP3_W, MB_H)) {
    kwEnd("");
    kwLoad();
    showScreen(SCR_KIWI_LIST);
    return;
  }
  if (inRect(x, y, SP3_DOP_X, MB_Y, SP3_W, MB_H)) {
    if (kwState == KW_OFF) kwStart();
    else kwEnd("");
    drawKiwiButtons();
    drawKiwiMeter();
    drawKiwiStatus();
    return;
  }
  if (inRect(x, y, SP3_ALARM_X, MB_Y, SP3_W, MB_H)) {     // 1..6 döner; sayfadan çıkınca saklanır
    sndVol = (uint8_t)(sndVol >= 6 ? 1 : sndVol + 1);
    kwVolDirty = true;
    sndBegin();                                          // kodek düzeyini yazar
    drawKiwiButtons();
    return;
  }
  if (inRect(x, y, 16, KW_FREQ_Y, 448, KW_FREQ_H)) {
    openKeyboard(KB_KIWI_FREQ, "FREQUENCY (kHz or MHz)", "e.g. 7100 or 7.1", "", 9, 2);
    return;
  }
  if (y >= KW_MODE_Y && y < KW_MODE_Y + KW_ROW_H) {
    for (int i = 0; i < KW_MODES; i++) if (inRect(x, y, 16 + i * 114, KW_MODE_Y, 106, KW_ROW_H)) {
      if (i != KWM_CW || kwMode != i) { kwTune(kwHz, i); continue; }
      kwText = !kwText;                                  // CW seçiliyken yeniden CW: yazı / bantlar
      kwCwReset();
      drawKiwiButtons();
      drawKiwiBands();
    }
    return;
  }
  if (inRect(x, y, 170, KW_STEP_Y, 140, KW_ROW_H)) { kwStep = (uint8_t)((kwStep + 1) % KW_STEPS); kwPrefsDirty = true; drawKiwiButtons(); return; }
  const bool down = inRect(x, y, 16, KW_STEP_Y, 140, KW_ROW_H), up = inRect(x, y, 324, KW_STEP_Y, 140, KW_ROW_H);
  if (down || up) {                                      // adımın katına oturur: 7100,37 -> 7101,00
    const uint32_t st = KW_STEP[kwStep].hz;
    if (up) kwTune((kwHz / st + 1) * st, kwMode);
    else kwTune(kwHz > st ? (kwHz - 1) / st * st : KW_MIN_HZ, kwMode);
    return;
  }
  if (kwReading()) return;
  for (int i = 0; i < KW_BANDS; i++)
    if (inRect(x, y, 16 + (i % 5) * 91, KW_BAND_Y + (i / 5) * KW_BAND_DY, 84, KW_BAND_H)) { kwTune(KW_BAND[i].hz, KW_BAND[i].mode); return; }
}

// Klavye: kendi alıcının adresi
static void kwHostKeyboardDone(bool ok) {
  if (ok && kbText[0]) {
    const int e = kwOwnPut(kbText);
    if (e == 1 || e == 3) { kbShowError("INVALID: name:port, no https"); return; }
    if (e == 2) { kbShowError("kiwisdr.com PROXIES BLOCK APPS"); return; }
    lcd.fillScreen(TFT_BLACK);                           // (NVS yazarken ekran titrer)
    kwOwnSave();
    kwPage = 0;
  }
  showScreen(SCR_KIWI_LIST);
}

// Klavye: 30'a kadar olan sayı MHz, büyüğü kHz sayılır
static void kwKeyboardDone(bool ok) {
  kwTouched();
  if (ok && kbText[0]) {
    for (char* c = kbText; *c; c++) if (*c == ',') *c = '.';
    char* e = nullptr;
    double v = strtod(kbText, &e);
    if (v <= 30.0) v *= 1000.0;
    if (e == kbText || *e != 0 || !(v >= KW_MIN_HZ / 1000.0 && v <= KW_MAX_HZ / 1000.0)) { kbShowError("INVALID: 10 .. 30000 kHz"); return; }
    kwTune((uint32_t)llround(v * 1000.0), kwMode);
  }
  showScreen(SCR_KIWI);
}

static void memInit_85_kiwisdr() {
  kwOwn = (KwRx*)memTab(sizeof(KwRx) * KW_OWN);
}
