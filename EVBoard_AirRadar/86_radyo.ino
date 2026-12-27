// SPDX-License-Identifier: GPL-3.0-or-later
// 86_radyo.ino - internet radyosu (SCR_WEBRADIO_LIST, SCR_WEBRADIO, SCR_WEBRADIO_FIND; HAM RADIO > WEB RADIO; 5.69)
//
// İstasyonlar radio-browser.info'dan ülke, tür ve ada göre aranır; en çok 24 tanesi favori olarak kartta saklanır (FFat /radyo.dat).
// MP3 ve AAC / AAC+ (ADTS) yayınlarını çalar (HTTP ve HTTPS); biçim yayının ilk baytlarından tanınır (wrSniff). HLS, OGG, Opus listeye
// alınmaz. Hoparlör yolu 16 kHz mono'dur; bu yüzden AAC+'ın üst bandı çözülmez (src/aac_radyo.h).
//
// Görevler: istasyon arama ve "dinlendi" bildirimi (wrFindRun, wrClickRun) fetchTask'ta. Çalma kendi görevindedir (wrTask, çekirdek 0,
// yalnızca çalarken yaşar): bağlanır, okur, MP3'ü / AAC'yi çözer, 16 kHz'e indirir ve audioPush ile kuyruğa yazar. Ana döngü bekletilmez; bağlanma
// saniyeler sürebildiği için öteki indirmeler de beklemez. Görev ekrana, dosyaya, ayarlara dokunmaz.
//
// Uyulan kurallar (radio-browser.info belgesi, 2026-12-24'te sunucu kaynağından okundu):
// - Kendini tanıtan User-Agent; sunucu adı all.api.radio-browser.info/json/servers listesinden seçilir, koda yazılmaz.
// - Çalmaya başlanan istasyon /json/url/<uuid> ile bildirilir (yeniden bağlanmalarda bildirilmez).
// - İstek yalnızca kullanıcı sayfadayken ve arama isteyince; bütün liste indirilmez (en çok 150 istasyon).
//
// Liste (5.73.1): önce projenin sitesindeki günlük hazır dosya (hdapi/radyo; ülke-tür başına bir dosya, site/hdapi/radyo.php), dosya yoksa ya da
// eskiyse ve ada göre aramada doğrudan radio-browser.info. İki kaynak da aynı biçimdedir ve inerken istasyon istasyon çözülür (WrListSink):
// bütün cevabı (~175 kB) tek seferde çözmek çekirdek 0'ı uzun süre bırakmıyordu; 5 saniyeyi bulursa görev bekçisi kartı yeniden başlatır.
//
// Dışarıdan çağrılanlar: wrOpen (menü), wrLive, wrDuck (audioBeep), wrSaveDue / wrSave (showScreen), wrKeyboardDone (KB_RADIO_FIND),
// drawWebRadio* / webRadio*Tap, wrTileHint, wrService (ana döngü), wrFindRun / wrClickRun (fetchTask). wrFindJob, wrClickJob ana dosyadadır.

struct WrFile { uint16_t n, hasLast; };                  // ardından WrSt last, WrSt fav[WR_FAV]
struct WrTxt {                                           // yazılar ve seçili istasyon (PSRAM)
  WrSt cur;
  char titleIn[128], title[128], note[80], query[160], click[37], srv[48], name[25], file[24];
};
struct WrPick { const char* label; const char* val; };

const int      WR_FAV = 24, WR_MAX = 100, WR_ASK = 150;   // sorulan sayıdan HLS vb. elenir
#define        WR_OWN "00000000-0000-4000-8000-"        // sitede elle eklenen istasyonların kimliği (site/hdapi/radyo.php RD_KENDI): radio-browser'a bildirilmez
const uint32_t WR_SITE_OLD_S = 7UL * 86400UL;             // sitedeki dosya bundan eskiyse kullanılmaz
const uint32_t WR_SITE_WAIT_MS = 600000;                  // site cevap vermediyse bu süre sorulmaz, doğrudan servise gidilir
const int      WR_OBJ = 6144;                             // bir istasyonun JSON'u (olağan ~1,2 kB); uzunu atlanır
const uint32_t WR_MAGIC = 0x4F594452;                     // "RDYO"
const uint16_t WR_VER = 1;
const uint32_t WR_RING = 262144;                          // sıkışık yayın, PSRAM (2'nin kuvveti): 128 kbit/s'de 16 s
const uint32_t WR_SILENT_MS = 15000;                      // bağlantı açık ama veri gelmiyor
const int      WR_TAPS = 48, WR_PH = 32;
const bool     WR_BACKGROUND = true;                      // başka sayfalarda da çalar

enum { WR_OFF = 0, WR_CONNECT, WR_FILL, WR_PLAY, WR_RETRY };
enum { WRE_NONE = 0, WRE_CONNECT, WRE_ANSWER, WRE_HTTP, WRE_FORMAT, WRE_SOUND, WRE_LOST, WRE_MEM };

const int WR_CC_N = 10, WR_TAG_N = 12;
static const WrPick WR_CC[WR_CC_N] = {{"TR", "TR"}, {"AZ", "AZ"}, {"DE", "DE"}, {"GB", "GB"}, {"US", "US"}, {"FR", "FR"}, {"IT", "IT"}, {"NL", "NL"}, {"GR", "GR"}, {"ALL", ""}};
static const WrPick WR_TAG[WR_TAG_N] = {{"ALL", ""}, {"NEWS", "news"}, {"POP", "pop"}, {"ROCK", "rock"}, {"JAZZ", "jazz"}, {"CLASSIC", "classical"},
                                        {"FOLK", "folk"}, {"DANCE", "dance"}, {"OLDIES", "oldies"}, {"CHILL", "chillout"}, {"TALK", "talk"}, {"SPORTS", "sports"}};

// ---------- çalma görevinin belleği (PSRAM, yalnızca çalarken) ----------
struct WrMem {
  uint8_t  ring[WR_RING];
  uint8_t  in[2048];
  int16_t  pcm[2304];
  float    fir[(WR_PH + 1) * WR_TAPS];
  float    hist[WR_TAPS * 2];
  char     url[512], line[600], meta[512];
};
static WrMem* wrM = nullptr;
static volatile uint32_t wrHead = 0, wrTail = 0;          // yazılan / okunan bayt
static volatile bool     wrStopReq = false, wrAlive = false;
static volatile int      wrState = WR_OFF, wrErr = 0, wrHttp = 0, wrCuts = 0, wrKbps = 0;
static volatile uint32_t wrHoldUntil = 0, wrNeed = 0;
static volatile bool     wrHold = false, wrTitleNew = false;
static portMUX_TYPE      wrMux = portMUX_INITIALIZER_UNLOCKED;
// Yalnızca görev kullanır
static micro_mp3::Mp3Decoder* wrDec = nullptr;
static WiFiClient* wrCl = nullptr;
enum { WRF_UNKNOWN = 0, WRF_MP3, WRF_AAC };
static volatile int wrFmt = WRF_UNKNOWN;
static uint8_t* wrAac = nullptr;                           // AAC: çerçeve arabelleği (AAC_IN_MAX) + çözücünün belleği; PSRAM
static uint32_t wrAacBytes = 0, wrAacN = 0, wrDecUs = 0;   // ortalama hız; çözmeye giden süre
static bool     wrChunked = false, wrMetaCut = false;
static uint8_t  wrChState = 0;                             // 0 boy satırı, 1 veri, 2 veri sonrası satır sonu
static uint32_t wrChLeft = 0;
static int      wrMetaInt = 0, wrIcyLeft = 0, wrMetaLeft = 0, wrMetaN = 0;
static uint32_t wrFrames = 0;
static int      wrRate = 0;                                // AAC: süzgecin kurulu olduğu hız
static double   wrStep = 0, wrPos = 0;
static int      wrHistAt = 0;

// ---------- istasyonlar (ana döngü) ----------
static WrFile*  wrFile = nullptr;                          // PSRAM: WrFile + son istasyon + favoriler
static WrSt*    wrRes = nullptr;                           // PSRAM: arama sonucu
static WrSt*    wrPend = nullptr;                          // PSRAM: görev yazar
static volatile int  wrPendN = 0, wrPendHttp = 0;
static volatile bool wrFindReady = false;
static int      wrResN = 0, wrFindHttp = 0, wrPage = 0, wrTab = 0;      // wrTab 0: favoriler, 1: arama sonucu
static bool     wrFindBusy = false, wrFindDone = false, wrDirty = false, wrVolDirty = false, wrLoaded = false;
static int      wrCc = 0, wrTag = 0;
static WrTxt*   wrB = nullptr;                             // PSRAM: açılışta değil, sayfa ilk açılınca ayrılır
static WrSt*    wrCur = nullptr;                           // = &wrB->cur: çalan / seçili istasyon
static int      wrSrc = 0, wrIdx = -1;                     // < ve > hangi listede dolaşır
static bool     wrWant = false;                            // önceki görev bitince başlat
static uint32_t wrDrawMs = 0;

const int WRL_Y0 = 98, WRL_DY = 49, WRL_H = 45, WRL_PER = 6;
const int WRL_TAB_Y = 50, WRL_TAB_H = 40, WRL_TAB_W = 220;
const int WRP_BOX_Y = 116, WRP_BOX_H = 112, WRP_ST_Y = 236, WRP_BUF_Y = 276, WRP_BTN_Y = 330, WRP_BTN_H = 56;
const int WRF_NAME_Y = 54, WRF_NAME_H = 44, WRF_CC_Y = 128, WRF_TAG_Y = 240, WRF_DY = 46, WRF_H = 41;

static bool wrPageOpen() {
  return screen == SCR_WEBRADIO || screen == SCR_WEBRADIO_LIST || screen == SCR_WEBRADIO_FIND || (screen == SCR_KEYBOARD && kbPurpose == KB_RADIO_FIND);
}

static bool wrLive() {
  return wrAlive || wrWant;
}

static WrSt* wrFav() {
  return (WrSt*)(wrFile + 1) + 1;
}

static WrSt* wrLast() {
  return (WrSt*)(wrFile + 1);
}

// UTF-8 ya da (eski sunucularda) ISO-8859-9 yazıyı ekranın harflerine indirger; baştaki ve sondaki boşlukları atar
static void wrText(char* dst, size_t cap, const char* src) {
  static const char LAT1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";                  // U+00C0 .. U+00FF
  static const char EXTA[] = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiJjJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";   // U+0100 .. U+017F
  static_assert(sizeof(LAT1) == 65 && sizeof(EXTA) == 129, "harf tablosu");
  bool utf = true;
  for (const uint8_t* p = (const uint8_t*)src; *p && utf; p++) {
    if (*p < 0x80) continue;
    int k = (*p & 0xE0) == 0xC0 ? 1 : (*p & 0xF0) == 0xE0 ? 2 : (*p & 0xF8) == 0xF0 ? 3 : 0;
    if (k == 0) utf = false;
    for (; k > 0 && utf; k--) if ((*++p & 0xC0) != 0x80) utf = false;
  }
  size_t o = 0;
  const uint8_t* p = (const uint8_t*)src;
  while (*p && o + 1 < cap) {
    uint32_t c = *p++;
    if (c >= 0x80 && utf) {
      int k = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
      c &= 0x3F >> k;
      for (; k > 0; k--) c = (c << 6) | (*p++ & 0x3F);
    }
    char ch = '?';
    if (c < 32) ch = ' ';
    else if (c < 127) ch = (char)c;
    else if (!utf && c == 0xD0) ch = 'G';                  // 8859-9'da Latin-1'den ayrılan harfler
    else if (!utf && c == 0xDD) ch = 'I';
    else if (!utf && c == 0xDE) ch = 'S';
    else if (!utf && c == 0xF0) ch = 'g';
    else if (!utf && c == 0xFD) ch = 'i';
    else if (!utf && c == 0xFE) ch = 's';
    else if (c >= 0xC0 && c <= 0xFF) ch = LAT1[c - 0xC0];
    else if (c >= 0x100 && c <= 0x17F) ch = EXTA[c - 0x100];
    else if (c == 0xA0) ch = ' ';
    else if (c == 0x2013 || c == 0x2014) ch = '-';
    else if (c == 0x2018 || c == 0x2019) ch = '\'';
    else if (c == 0x201C || c == 0x201D) ch = '"';
    if (ch == ' ' && (o == 0 || dst[o - 1] == ' ')) continue;
    dst[o++] = ch;
  }
  while (o > 0 && dst[o - 1] == ' ') o--;
  dst[o] = 0;
}

// ---------- ses: her hızdan 16 kHz mono'ya ----------
// Pencereli sinc süzgeç: 32 ara konum, aradakiler doğrusal. 8 kHz üstü kesilir, yoksa müzikte cızırtı olur.
static void wrFirInit(uint32_t rate) {
  const double fc = 0.42 * (rate > 16000 ? 16000.0 / rate : 1.0);
  for (int ph = 0; ph <= WR_PH; ph++) {
    double sum = 0;
    float* h = wrM->fir + ph * WR_TAPS;
    for (int k = 0; k < WR_TAPS; k++) {
      const double d = k - WR_TAPS / 2 + (double)ph / WR_PH;
      const double w = fabs(d) >= WR_TAPS / 2 ? 0 : 0.5 + 0.5 * cos(M_PI * d / (WR_TAPS / 2));
      const double s = fabs(d) < 1e-9 ? 2 * fc : sin(2 * M_PI * fc * d) / (M_PI * d);
      h[k] = (float)(s * w);
      sum += h[k];
    }
    for (int k = 0; k < WR_TAPS; k++) h[k] = (float)(h[k] / sum);
  }
  memset(wrM->hist, 0, sizeof(wrM->hist));
  wrHistAt = 0;
  wrPos = 0;
  wrStep = rate / 16000.0;
}

static void wrOut(const int16_t* s, int n, int ch) {
  int16_t out[160];
  int m = 0;
  for (int i = 0; i < n; i++) {
    const float x = ch == 2 ? (s[2 * i] + s[2 * i + 1]) * 0.5f : (float)s[i];
    wrM->hist[wrHistAt] = wrM->hist[wrHistAt + WR_TAPS] = x;         // çift yazılır: son WR_TAPS örnek hep bitişik
    wrHistAt = (wrHistAt + 1) % WR_TAPS;
    const float* x0 = wrM->hist + wrHistAt + WR_TAPS - 1;            // en yeni örnek
    while (wrPos < 1.0) {
      const float f = (float)wrPos * WR_PH;
      const int ph = (int)f;
      const float t = f - ph;
      const float* a = wrM->fir + ph * WR_TAPS;
      const float* b = a + WR_TAPS;
      float va = 0, vb = 0;
      for (int k = 0; k < WR_TAPS; k++) { va += a[k] * x0[-k]; vb += b[k] * x0[-k]; }
      out[m++] = (int16_t)constrain((int)lroundf(va + (vb - va) * t), -32768, 32767);
      if (m == 160) { audioPush(out, m); m = 0; }
      wrPos += wrStep;
    }
    wrPos -= 1.0;
  }
  if (m > 0) audioPush(out, m);
}

// ---------- yayın baytları ----------
static void wrPut(const uint8_t* b, int n) {
  while (n > 0) {
    const uint32_t at = wrHead & (WR_RING - 1);
    int k = (int)(WR_RING - at);
    if (k > n) k = n;
    memcpy(wrM->ring + at, b, k);
    __sync_synchronize();
    wrHead = wrHead + k;
    b += k;
    n -= k;
  }
}

// StreamTitle='Sanatçı - Parça';StreamUrl='...';
static void wrMetaDone() {
  wrM->meta[wrMetaN] = 0;
  char* p = strstr(wrM->meta, "StreamTitle='");
  if (p == nullptr) return;
  p += 13;
  char* e = strstr(p, "';");
  if (e == nullptr) e = strrchr(p, '\'');
  if (e != nullptr) *e = 0;
  char t[128];
  wrText(t, sizeof(t), p);
  taskENTER_CRITICAL(&wrMux);
  memcpy(wrB->titleIn, t, sizeof(t));
  taskEXIT_CRITICAL(&wrMux);
  wrTitleNew = true;
}

// Yayının içine serpiştirilmiş parça adlarını ayırır (icy-metaint)
static void wrIcy(const uint8_t* b, int n) {
  if (wrMetaInt == 0) { wrPut(b, n); return; }
  while (n > 0) {
    if (wrMetaLeft > 0) {
      const int k = n < wrMetaLeft ? n : wrMetaLeft;
      const int room = (int)sizeof(wrM->meta) - 1 - wrMetaN;
      if (room > 0) { const int c = k < room ? k : room; memcpy(wrM->meta + wrMetaN, b, c); wrMetaN += c; }
      wrMetaLeft -= k;
      b += k;
      n -= k;
      if (wrMetaLeft == 0) wrMetaDone();
    } else if (wrIcyLeft == 0) {
      wrMetaLeft = *b++ * 16;
      n--;
      wrMetaN = 0;
      wrIcyLeft = wrMetaInt;
    } else {
      const int k = n < wrIcyLeft ? n : wrIcyLeft;
      wrPut(b, k);
      wrIcyLeft -= k;
      b += k;
      n -= k;
    }
  }
}

// Soketten gelenler; parçalı (chunked) aktarım burada açılır. false: yayın bitti ya da biçim bozuk
static bool wrFeed(const uint8_t* b, int n) {
  if (!wrChunked) { wrIcy(b, n); return true; }
  while (n > 0) {
    if (wrChState == 1) {
      const int k = (uint32_t)n < wrChLeft ? n : (int)wrChLeft;
      wrIcy(b, k);
      b += k;
      n -= k;
      wrChLeft -= k;
      if (wrChLeft == 0) wrChState = 2;
      continue;
    }
    const char c = (char)*b++;
    n--;
    if (wrChState == 2) { if (c == '\n') { wrChState = 0; wrChLeft = 0; wrMetaCut = false; } continue; }
    if (c == '\n') { if (wrChLeft == 0) return false; wrChState = 1; continue; }
    if (c == ';') wrMetaCut = true;                        // (parça eklentisi: satır sonuna dek atlanır)
    if (wrMetaCut || c == '\r') continue;
    const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
    if (d < 0 || wrChLeft > 0xFFFFFF) return false;
    wrChLeft = wrChLeft * 16 + d;
  }
  return true;
}

// ---------- bağlantı (görevde) ----------
static void wrClose() {
  if (wrCl == nullptr) return;
  wrCl->stop();
  delete wrCl;
  wrCl = nullptr;
}

// Tek satır okur (sonu atılır). false: süre doldu, bağlantı koptu ya da durdurma istendi
static bool wrLine(uint32_t t0) {
  int n = 0;
  while (!wrStopReq && millis() - t0 < 8000) {
    const int c = wrCl->available() > 0 ? wrCl->read() : -1;
    if (c < 0) {
      if (!wrCl->connected() && wrCl->available() <= 0) return false;
      delay(5);
      continue;
    }
    if (c == '\n') { wrM->line[n] = 0; return true; }
    if (c != '\r' && n < (int)sizeof(wrM->line) - 1) wrM->line[n++] = (char)c;
  }
  return false;
}

// Yönlendirme ve çalma listelerindeki adres; "/yol" ise sunucu aynıdır
static bool wrSetUrl(const char* u) {
  if (strncasecmp(u, "http://", 7) == 0 || strncasecmp(u, "https://", 8) == 0) {
    if (strlen(u) >= sizeof(wrM->url)) return false;
    memmove(wrM->url, u, strlen(u) + 1);
    return true;
  }
  if (u[0] != '/' || u[1] == '/') return false;
  char* h = strstr(wrM->url, "://");
  if (h == nullptr) return false;
  h += 3;
  h += strcspn(h, "/?");
  if ((size_t)(h - wrM->url) + strlen(u) >= sizeof(wrM->url)) return false;
  strcpy(h, u);
  return true;
}

// Küçük çalma listesi (M3U / PLS): ilk adres alınır. false: adres yok ya da HLS
static bool wrPlaylist() {
  const uint32_t t0 = millis();
  for (int i = 0; i < 60 && wrLine(t0); i++) {
    if (strncmp(wrM->line, "#EXT-X-", 7) == 0) return false;
    char* p = wrM->line;
    if (strncasecmp(p, "File", 4) == 0 && strchr(p, '=')) p = strchr(p, '=') + 1;
    p[strcspn(p, " \t")] = 0;
    if (strncasecmp(p, "http", 4) == 0) return strcasestr(p, ".m3u8") == nullptr && wrSetUrl(p);
  }
  return false;
}

// wrM->url'e bağlanır, cevabı okur. 0: ses akışı hazır
static int wrDial() {
  for (int hop = 0; hop < 6 && !wrStopReq; hop++) {
    wrClose();
    const bool tls = strncasecmp(wrM->url, "https://", 8) == 0;
    const char* p = wrM->url + (tls ? 8 : 7);
    char host[100];
    size_t k = strcspn(p, ":/?");
    if (k == 0 || k >= sizeof(host) || memchr(p, '@', k)) return WRE_CONNECT;
    memcpy(host, p, k);
    host[k] = 0;
    p += k;
    long port = tls ? 443 : 80;
    if (*p == ':') { char* e = nullptr; port = strtol(p + 1, &e, 10); p = e; }
    if (port < 1 || port > 65535) return WRE_CONNECT;
    if (WiFi.status() != WL_CONNECTED) return WRE_CONNECT;
    bool up = false;
    if (tls) {
      const size_t freeInt = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
      if (freeInt < 60000) {
        Serial.printf("Radyo: sifreli baglanti icin ic bellek az (%u)\n", (unsigned)freeInt);
        return WRE_MEM;
      }
      WiFiClientSecure* c = new WiFiClientSecure();
      wrCl = c;
      c->setInsecure();                                    // (sertifika doğrulanmaz: herkese açık ses, gizli bilgi gitmez)
      c->setHandshakeTimeout(8);
      tlsPreferPsram = freeInt < 100000;                   // TLS tamponlarından sonra 64 kB kalmayacaksa onlar PSRAM'e
      up = c->connect(host, (uint16_t)port, 6000);
      tlsPreferPsram = false;
    } else {
      wrCl = new WiFiClient();
      up = wrCl->connect(host, (uint16_t)port, 6000);
    }
    if (!up) return WRE_CONNECT;
    char* q = wrM->line;                                   // HTTP/1.0: sunucu parçalı aktarıma geçmesin (geçerse de açılır)
    snprintf(q, sizeof(wrM->line), "GET %s%.420s HTTP/1.0\r\nHost: %s", *p == '/' ? "" : "/", p, host);
    wrCl->print(q);
    snprintf(q, sizeof(wrM->line), "%s\r\nUser-Agent: %s\r\nAccept: */*\r\nIcy-MetaData: 1\r\nConnection: close\r\n\r\n", "", USER_AGENT);
    wrCl->print(q);
    const uint32_t t0 = millis();
    if (!wrLine(t0)) return WRE_ANSWER;
    const char* sp = strchr(wrM->line, ' ');
    if ((strncmp(wrM->line, "HTTP/", 5) != 0 && strncmp(wrM->line, "ICY", 3) != 0) || sp == nullptr) return WRE_ANSWER;
    const int code = atoi(sp + 1);
    bool moved = false, list = false, bad = false, end = false;
    wrMetaInt = 0;
    wrChunked = false;
    while (wrLine(t0)) {
      char* l = wrM->line;
      if (!l[0]) { end = true; break; }
      char* v = strchr(l, ':');
      if (v == nullptr) continue;
      *v++ = 0;
      while (*v == ' ') v++;
      if (!strcasecmp(l, "icy-metaint")) wrMetaInt = constrain(atoi(v), 0, 1000000);
      else if (!strcasecmp(l, "icy-br")) { const int br = atoi(v); if (br > 0 && br <= 320) wrKbps = br; }
      else if (!strcasecmp(l, "transfer-encoding")) wrChunked = strcasestr(v, "chunked") != nullptr;
      else if (!strcasecmp(l, "location") && code >= 300 && code < 400) moved = wrSetUrl(v);
      else if (!strcasecmp(l, "content-type")) {
        list = strcasestr(v, "mpegurl") || strcasestr(v, "scpls") || strcasestr(v, "pls+xml");
        bad = strcasestr(v, "ogg") || strcasestr(v, "opus") || strcasestr(v, "flac") || strcasestr(v, "text/html") || strcasestr(v, "video/") || strcasestr(v, "audio/mp4");
      }
    }
    if (moved) continue;
    if (!end) return WRE_ANSWER;
    if (code != 200) { wrHttp = code; return WRE_HTTP; }
    if (list) { if (!wrPlaylist()) return WRE_FORMAT; continue; }
    if (bad) return WRE_FORMAT;
    wrChState = 0; wrChLeft = 0; wrMetaCut = false;
    wrIcyLeft = wrMetaInt; wrMetaLeft = 0;
    return 0;
  }
  return WRE_ANSWER;
}

static void wrPeek(uint32_t off, uint8_t* dst, int n) {     // halkadan, okuma yerini değiştirmeden
  const uint32_t at = (wrTail + off) & (WR_RING - 1);
  const int a = n < (int)(WR_RING - at) ? n : (int)(WR_RING - at);
  memcpy(dst, wrM->ring + at, a);
  if (n > a) memcpy(dst + a, wrM->ring, n - a);
}

// Yayının biçimi: art arda üç ADTS çerçevesi varsa AAC, yoksa MP3 (sunucuların Content-Type'ı her zaman doğru değil)
static int wrSniff(uint32_t have) {
  const uint32_t span = have < 8192 ? have : 8192;
  for (uint32_t i = 0; i + 7 <= span; i++) {
    uint32_t p = i;
    int k = 0;
    while (k < 3 && p + 7 <= have) {
      uint8_t h[7];
      wrPeek(p, h, 7);
      const int len = aacFrameLen(h);
      if (len == 0) break;
      p += len;
      k++;
    }
    if (k == 3) return WRF_AAC;
  }
  return WRF_MP3;
}

// Halkadan bir AAC çerçevesi çözer. false: veri yetmedi
static bool wrDecodeAac(uint32_t have) {
  uint8_t h[7];
  if (have < sizeof(h)) return false;
  wrPeek(0, h, sizeof(h));
  const int len = aacFrameLen(h);
  if (len == 0) {                                          // çerçeve başı değil: sonrakini ara
    uint32_t skip = 1;
    while (skip < have && skip < 2048 && wrM->ring[(wrTail + skip) & (WR_RING - 1)] != 0xFF) skip++;
    wrTail = wrTail + skip;
    return true;
  }
  if (have < (uint32_t)len) return false;
  if (have >= (uint32_t)len + 7) {                         // ardından çerçeve gelmiyorsa sahte başlıktır
    wrPeek(len, h, sizeof(h));
    if (aacFrameLen(h) == 0) { wrTail = wrTail + 1; return true; }
  }
  wrPeek(0, wrAac, len);
  int rate = 0, ch = 2;
  const int n = aacDecode(wrAac + AAC_IN_MAX, wrAac, len, wrM->pcm, rate, ch);
  wrTail = wrTail + len;
  if (n == 0) return true;
  static_assert(sizeof(wrM->pcm) >= AAC_PCM_MAX * sizeof(int16_t), "pcm");
  if (rate != wrRate) { wrRate = rate; wrFirInit(rate); }
  wrAacBytes += len;
  wrAacN++;
  if (wrKbps == 0 && wrAacN >= 40) wrKbps = (int)((uint64_t)wrAacBytes * 8 * rate / 1024 / wrAacN / 1000);
  wrFrames++;
  wrOut(wrM->pcm, n, ch);
  return true;
}

// Halkadan bir çerçeve çözer. false: veri yetmedi
static bool wrDecode() {
  const uint32_t have = wrHead - wrTail;
  if (have == 0) return false;
  if (wrFmt == WRF_UNKNOWN) {
    int f = wrSniff(have);
    if (f == WRF_AAC && wrAac == nullptr) {
      wrAac = (uint8_t*)ps_malloc(AAC_IN_MAX + aacMemSize());
      if (wrAac == nullptr) f = WRF_MP3;                   // (bellek yok: ses çıkmaz, "no sound" yazar)
    }
    if (f == WRF_AAC && !aacInit(wrAac + AAC_IN_MAX)) f = WRF_MP3;
    wrRate = 0;
    wrAacBytes = wrAacN = 0;
    wrFmt = f;
  }
  if (wrFmt == WRF_AAC) return wrDecodeAac(have);
  const uint32_t at = wrTail & (WR_RING - 1);
  const uint32_t seg = have < WR_RING - at ? have : WR_RING - at;
  size_t used = 0, got = 0;
  const micro_mp3::Mp3Result r = wrDec->decode(wrM->ring + at, seg, (uint8_t*)wrM->pcm, sizeof(wrM->pcm), used, got);
  if (used == 0 && got == 0 && r < 0 && r != micro_mp3::MP3_STREAM_INFO_CHANGED) used = 1;       // (bozuk veride takılıp kalma)
  wrTail = wrTail + used;
  if (r == micro_mp3::MP3_STREAM_INFO_READY || r == micro_mp3::MP3_STREAM_INFO_CHANGED) {
    wrFirInit(wrDec->get_sample_rate());
    return true;
  }
  if (got > 0) {
    if (wrFrames == 0 || wrKbps == 0) wrKbps = (int)wrDec->get_bitrate();
    wrFrames++;
    wrOut(wrM->pcm, (int)got, wrDec->get_channels());
  }
  return used > 0 || got > 0;
}

// Bağlantı açıkken: oku, çöz, kuyruğa yaz. Dönüş: neden bittiği (0: durdurma istendi)
static int wrStream() {
  uint32_t rxMs = millis();
  const uint32_t t0 = rxMs, f0 = wrFrames, h0 = wrHead;
  bool filling = true, gone = false;
  int kb = wrKbps > 0 ? wrKbps : 128;
  wrNeed = constrain(kb * 250, 16000, 96000);               // 2 s'lik yayın birikince çal
  wrState = WR_FILL;
  while (!wrStopReq) {
    bool busy = false;
    if (!gone && WR_RING - (wrHead - wrTail) > sizeof(wrM->in)) {
      const int have = wrCl->available();
      if (have > 0) {
        const int n = wrCl->read(wrM->in, have > (int)sizeof(wrM->in) ? sizeof(wrM->in) : (size_t)have);
        if (n > 0) { rxMs = millis(); busy = true; if (!wrFeed(wrM->in, n)) gone = true; }
      } else if (!wrCl->connected() || millis() - rxMs > WR_SILENT_MS) gone = true;
    } else rxMs = millis();                                 // halka dolu: okumayı biz bekletiyoruz
    if (wrHold && (int32_t)(millis() - wrHoldUntil) >= 0) wrHold = false;
    const uint32_t level = wrHead - wrTail;
    if (filling && (level >= wrNeed || gone)) { filling = false; wrState = WR_PLAY; }
    if (!filling && !wrHold && audioRingFree() >= 2400) {
      const uint32_t us0 = micros();
      const bool got = wrDecode();
      wrDecUs += micros() - us0;
      if (got) busy = true;
      else if (gone) return WRE_LOST;                       // elde kalan da çalındı
      else if (audioRingFree() == AUDIO_RING) {             // hoparlör boş kaldı: bu kez daha çok biriktir
        filling = true;
        wrCuts = wrCuts + 1;
        wrNeed = wrNeed * 2 > 160000 ? 160000 : wrNeed * 2;
        wrState = WR_FILL;
      }
    }
    if (wrFrames == f0 && (wrHead - h0 > 131072 || (millis() - t0 > 30000 && wrHead != h0))) return WRE_SOUND;      // MP3 de AAC de değil
    if (!busy) delay(5);
  }
  return 0;
}

static void wrTask(void*) {
  int err = WRE_MEM, tries = 0;
  bool heard = false;
  wrDec = new micro_mp3::Mp3Decoder();
  while (wrDec != nullptr && !wrStopReq) {
    wrState = tries ? WR_RETRY : WR_CONNECT;
    const uint32_t c0 = millis(), f0 = wrFrames;
    err = wrDial();
    const uint32_t c1 = millis();
    if (err == 0 && !wrStopReq) {
      wrHead = wrTail = 0;
      wrDec->reset();
      wrFmt = WRF_UNKNOWN;
      wrDecUs = 0;
      Serial.printf("Radyo: baglandi (%lu ms, %d kbit/s, ad araligi %d, ic bellek %u)\n", (unsigned long)(c1 - c0), (int)wrKbps, wrMetaInt, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
      err = wrStream();
    }
    wrClose();
    if (wrStopReq) break;
    if (wrFrames != f0) heard = true;
    if (millis() - c1 > 1000) Serial.printf("Radyo: %s, cozme yuku %%%d\n", wrFmt == WRF_AAC ? "AAC" : "MP3", (int)(wrDecUs / 10 / (millis() - c1)));
    Serial.printf("Radyo: yayin kesildi (neden %d, HTTP %d, %lu ms caldi, kesinti %d)\n", err, (int)wrHttp, (unsigned long)(millis() - c1), (int)wrCuts);
    if (!heard || err == WRE_FORMAT || err == WRE_SOUND || err == WRE_MEM) break;     // hiç çalmadıysa yineleme: adres ölü olabilir
    if (millis() - c1 > 60000) tries = 0;
    if (++tries > 5) break;
    wrState = WR_RETRY;
    const uint32_t w0 = millis(), wait = 1000UL << tries;                            // 2, 4, 8, 16, 32 s
    while (!wrStopReq && millis() - w0 < wait) delay(50);
  }
  wrClose();
  delete wrDec;
  wrDec = nullptr;
  free(wrAac);
  wrAac = nullptr;
  wrErr = wrStopReq ? 0 : err;
  wrState = WR_OFF;
  Serial.printf("Radyo: durdu (yigin en az %u bos)\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  __sync_synchronize();
  wrAlive = false;
  vTaskDelete(nullptr);
}

// ---------- istasyon arama (fetchTask) ----------
// quick: projenin sitesi için kısa zaman aşımı; cevap yoksa servise geçilir
static int wrGet(const char* url, Stream& to, bool quick) {
  WiFiClientSecure client;
  client.setInsecure();
  client.setHandshakeTimeout(quick ? 5 : 8);
  HTTPClient http;
  http.setConnectTimeout(quick ? 4000 : 6000);
  http.setTimeout(quick ? 4000 : 10000);
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(USER_AGENT);
  int code = http.GET();
  if (code == HTTP_CODE_OK && http.writeToStream(&to) <= 0) code = -3;
  http.end();
  return code;
}

// İnen istasyon dizisini nesne nesne çözüp wrPend'e yazan akış. Bellekte yalnızca o anki istasyon durur ve her parçada
// işlemci bir an bırakılır (delay): çekirdek 0'ın boş görevi çalışmazsa görev bekçisi 5 saniyede kartı yeniden başlatır.
class WrListSink : public Stream {
public:
  char*    obj = nullptr;                                  // WR_OBJ bayt
  int      n = 0, seen = 0, bytes = 0;
  bool     ended = false, bad = false;
  uint32_t made = 0;                                       // sitenin dosyasında: listenin alındığı an ({"zaman":...})
  WrListSink() : doc(&psramAllocator) {
    static const char* const KEYS[] = {"stationuuid", "name", "url", "url_resolved", "countrycode", "tags", "codec", "bitrate", "hls", "zaman"};
    for (const char* k : KEYS) filter[k] = true;
  }
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t* b, size_t len) override {
    bytes += (int)len;
    for (size_t i = 0; i < len && !bad; i++) feed((char)b[i]);
    delay(1);
    return len;
  }
  int  available() override { return 0; }
  int  read() override { return -1; }
  int  peek() override { return -1; }
  void flush() override {}
private:
  JsonDocument filter, doc;
  int  at = 0, depth = 0;                                  // depth 1: dizinin içi, 2: istasyon
  bool str = false, esc = false, wide = false;
  void feed(char c) {
    if (ended) return;
    if (depth == 0) {
      if (c == '[') depth = 1;
      else if (c != ' ' && c != '\r' && c != '\n' && c != '\t') bad = true;      // dizi değil (hata sayfası, hata nesnesi)
      return;
    }
    if (depth == 1) {
      if (c == ']') { ended = true; return; }
      if (c != '{') return;
      at = 0;
      wide = false;
    }
    if (at < WR_OBJ - 1) obj[at++] = c; else wide = true;
    if (str) {
      if (esc) esc = false;
      else if (c == '\\') esc = true;
      else if (c == '"') str = false;
      return;
    }
    if (c == '"') str = true;
    else if (c == '{' || c == '[') depth++;
    else if (c == '}' || c == ']') {
      if (--depth > 1) return;
      obj[at] = 0;
      if (!wide) take();
      if ((++seen & 7) == 0) delay(1);
    }
  }
  void take() {
    if (n >= WR_MAX || deserializeJson(doc, (const char*)obj, (size_t)at, DeserializationOption::Filter(filter))) return;
    if (doc["zaman"].is<uint32_t>()) { made = doc["zaman"].as<uint32_t>(); return; }
    const char* codec = doc["codec"] | "";
    const char* u = doc["url_resolved"] | "";
    if (!u[0]) u = doc["url"] | "";
    const char* id = doc["stationuuid"] | "";
    WrSt& s = wrPend[n];
    if ((strcasecmp(codec, "MP3") != 0 && strncasecmp(codec, "AAC", 3) != 0) || (doc["hls"] | 0) != 0 || strncasecmp(u, "http", 4) != 0 || strlen(u) >= sizeof(s.url) || strlen(id) != 36 ||
        strspn(id, "0123456789abcdefABCDEF-") != 36) return;
    for (int i = 0; i < n; i++) if (!strcmp(wrPend[i].url, u)) return;
    memset(&s, 0, sizeof(s));
    wrText(s.name, sizeof(s.name), doc["name"] | "");
    if (!s.name[0]) return;
    strcpy(s.url, u);
    strcpy(s.uuid, id);
    snprintf(s.cc, sizeof(s.cc), "%.2s", (const char*)(doc["countrycode"] | ""));
    char t[80];
    snprintf(t, sizeof(t), "%.79s", (const char*)(doc["tags"] | ""));
    wrText(s.tags, sizeof(s.tags), t);
    int kb = doc["bitrate"] | 0;
    if (kb > 1000) kb /= 1000;
    s.kbps = (uint16_t)constrain(kb, 0, 999);
    n++;
  }
};

// Belgedeki yol: sunucu listesi alınır, içinden biri rastgele seçilir. Liste alınamazsa ortak ad kullanılır.
static void wrServer() {
  if (wrB->srv[0]) return;
  snprintf(wrB->srv, sizeof(wrB->srv), "all.api.radio-browser.info");
  MemStream ms;
  ms.data = tileBuf;
  ms.cap  = TILE_BUF_SIZE;
  if (wrGet("https://all.api.radio-browser.info/json/servers", ms, false) != HTTP_CODE_OK) return;
  JsonDocument doc(&psramAllocator);
  if (deserializeJson(doc, (const char*)tileBuf, ms.len) || !doc.is<JsonArray>()) return;
  const int n = (int)doc.size();
  if (n == 0) return;
  const char* s = doc[(int)(esp_random() % n)]["name"] | "";
  const size_t k = strlen(s), t = strlen(".radio-browser.info");
  if (k > t && k < sizeof(wrB->srv) && !strcmp(s + k - t, ".radio-browser.info") && strspn(s, "abcdefghijklmnopqrstuvwxyz0123456789.-") == k) memcpy(wrB->srv, s, k + 1);
}

// Bir adresten listeyi indirir, uygun istasyonları wrPend'e yazar. 0: tamam; yarım inen liste kullanılmaz
static int wrListFrom(const char* url, const char* from, bool site, int& n) {
  n = 0;
  char* obj = (char*)ps_malloc(WR_OBJ);
  if (obj == nullptr) return -5;
  const uint32_t t0 = millis(), ram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  WrListSink sink;
  sink.obj = obj;
  int res = wrGet(url, sink, site);
  if (res == HTTP_CODE_OK) {
    const uint32_t now = (uint32_t)time(nullptr);
    if (sink.bad) res = -2;
    else if (!sink.ended) res = -3;
    else if (site && (sink.made == 0 || (now > 1700000000UL && now > sink.made + WR_SITE_OLD_S))) res = -6;
    else { res = 0; n = sink.n; }
  }
  free(obj);
  Serial.printf("Radyo listesi: %s, %d istasyon (%d kayit), %d bayt, %lu ms (%d); ic bellek %u, yigin en az %u bos\n", from, n, sink.seen, sink.bytes, (unsigned long)(millis() - t0), res,
                (unsigned)ram, (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  return res;
}

static void wrFindRun() {
  static uint32_t siteBadMs = 0;                           // 0: site sorulabilir
  int res = -1, n = 0;
  if (WiFi.status() == WL_CONNECTED && wrPend != nullptr) {
    char url[300];
    if (siteBadMs != 0 && millis() - siteBadMs > WR_SITE_WAIT_MS) siteBadMs = 0;
    if (wrB->file[0] && siteBadMs == 0) {                  // (ada göre arama hazır dosyada yok)
      char f[40];
      snprintf(f, sizeof(f), "radyo/%s.json", wrB->file);
      siteUrl(url, sizeof(url), f);                        // (adres: ACCOUNTS > SITE)
      res = wrListFrom(url, "site", true, n);
      if (res != 0 && res != 404) siteBadMs = millis() | 1;
    }
    if (res != 0) {
      wrServer();
      snprintf(url, sizeof(url), "https://%s/json/stations/search?%s", wrB->srv, wrB->query);
      res = wrListFrom(url, wrB->srv, false, n);
      if (res != 0) wrB->srv[0] = 0;                       // sonraki istek başka sunucuya gitsin
    }
  }
  wrPendN = n;
  wrPendHttp = res;
  __sync_synchronize();
  wrFindReady = true;
}

// Servisin isteği: çalınan istasyon bildirilir (sıralama buna göre yapılıyor). Cevabına bakılmaz.
static void wrClickRun() {
  if (WiFi.status() != WL_CONNECTED || !wrB->click[0]) return;
  wrServer();
  char url[140];
  snprintf(url, sizeof(url), "https://%s/json/url/%s", wrB->srv, wrB->click);
  MemStream ms;
  ms.data = tileBuf;
  ms.cap  = TILE_BUF_SIZE;
  wrGet(url, ms, false);
}

// ---------- ana döngü ----------
static bool wrMemOk() {
  static_assert(sizeof(WrSt) == 348 && sizeof(WrFile) == 4, "WrSt dosya bicimi degisti: WR_VER artmali");
  if (wrFile == nullptr) {
    const size_t n = sizeof(WrFile) + sizeof(WrSt) * (1 + WR_FAV);
    wrFile = (WrFile*)ps_malloc(n);
    if (wrFile != nullptr) memset(wrFile, 0, n);
  }
  if (wrB == nullptr) {
    wrB = (WrTxt*)ps_malloc(sizeof(WrTxt));
    if (wrB != nullptr) { memset(wrB, 0, sizeof(WrTxt)); wrCur = &wrB->cur; }
  }
  return wrFile != nullptr && wrCur != nullptr;
}

static void wrLoad() {
  if (wrLoaded || !wrMemOk() || !meshFsReady()) return;
  wrLoaded = true;
  const size_t cap = sizeof(WrFile) + sizeof(WrSt) * (1 + WR_FAV);
  size_t got = 0;
  const FsReadStatus st = fsReadWithCrc(FFat, "/radyo.dat", WR_MAGIC, WR_VER, (uint8_t*)wrFile, cap, &got);
  if (st != FS_READ_OK || got < sizeof(WrFile) + sizeof(WrSt) || wrFile->n > WR_FAV || got != sizeof(WrFile) + sizeof(WrSt) * (1 + wrFile->n)) memset(wrFile, 0, cap);
  WrSt* s = wrLast();
  for (int i = 0; i <= wrFile->n; i++) s[i].uuid[36] = s[i].cc[2] = s[i].name[47] = s[i].tags[39] = s[i].url[215] = 0;
  if (wrFile->hasLast && !wrCur->url[0]) memcpy(wrCur, wrLast(), sizeof(WrSt));
}

// showScreen'den: radyo sayfalarından çıkılıyor (flaşa yazarken ekran siyah olmalı; çalan ses kısa bir an takılabilir)
// Ses düzeyi hızlı ayar panelinden değişti (kwVolLater gibi)
static void wrVolLater() {
  wrVolDirty = true;
}

static bool wrSaveDue(int id) {
  return (wrDirty || wrVolDirty) && id != SCR_WEBRADIO && id != SCR_WEBRADIO_LIST && id != SCR_WEBRADIO_FIND && id != SCR_KEYBOARD;
}

static void wrSave() {
  if (wrDirty && wrFile != nullptr && wrLoaded) {
    wrDirty = false;
    if (!fsAtomicWriteWithCrc(FFat, "/radyo.dat", WR_MAGIC, WR_VER, (uint8_t*)wrFile, sizeof(WrFile) + sizeof(WrSt) * (1 + wrFile->n))) Serial.println("Radyo favorileri SAKLANAMADI");
  }
  if (wrVolDirty) { wrVolDirty = false; sndSave(); }
}

static int wrFavAt(const char* url) {
  if (wrFile != nullptr) for (int i = 0; i < wrFile->n; i++) if (!strcmp(wrFav()[i].url, url)) return i;
  return -1;
}

static int wrListN(int src) {
  return src == 0 ? (wrFile != nullptr ? wrFile->n : 0) : wrRes != nullptr ? wrResN : 0;
}

static void wrEnd(const char* note) {
  wrWant = false;
  if (wrAlive) { wrStopReq = true; wrHold = true; wrHoldUntil = millis() + 60000; rlFlushSpeaker(); }
  snprintf(wrB->note, sizeof(wrB->note), "%s", tr(note));
}

// Başka bir ses kaynağı açıldıysa ya da mikrofon dinleyen bir sayfadaysak radyo susmalı
static bool wrBlocked() {
  return sstvTxOn || sstvTxCountMs || rdTxOn || kwLive() || htDir != HT_IDLE || ((dmrListen || dmrReplay.isPlaying()) && appMode == MODE_DMR) || rdPage(screen) || screen == SCR_HAM_CWRX ||
         screen == SCR_HAM_DTMF || screen == SCR_HAM_SSTV || screen == SCR_SSTV_SEND || screen == SCR_APRS_RF || screen == SCR_KEYER || screen == SCR_HAM_MORSE || screen == SCR_HELPER_TEST ||
         screen == SCR_KIWI_LIST || screen == SCR_KIWI;
}

static void wrLaunch() {
  wrWant = false;
  if (wrM == nullptr) wrM = (WrMem*)ps_malloc(sizeof(WrMem));
  if (wrM == nullptr) { snprintf(wrB->note, sizeof(wrB->note), "%s", tr("NO MEMORY FOR SOUND")); return; }
  snprintf(wrM->url, sizeof(wrM->url), "%s", wrCur->url);
  wrHead = wrTail = 0;
  wrStopReq = wrHold = wrTitleNew = false;
  wrErr = wrHttp = wrCuts = 0;
  wrFrames = 0;
  wrKbps = wrCur->kbps;
  wrB->title[0] = 0;
  wrState = WR_CONNECT;
  wrAlive = true;
  Serial.printf("Radyo: %s\n", wrCur->url);
  if (xTaskCreatePinnedToCore(wrTask, "radyo", 12288, nullptr, 1, nullptr, 0) != pdPASS) {
    wrAlive = false;
    wrState = WR_OFF;
    snprintf(wrB->note, sizeof(wrB->note), "%s", tr("NO MEMORY FOR SOUND"));
  }
}

// Seçili istasyonu (wrCur) çalar; çalan varsa önce o kapanır
static void wrStart() {
  wrB->note[0] = 0;
  wrB->title[0] = 0;
  if (wrCur == nullptr || !wrCur->url[0]) return;
  if (WiFi.status() != WL_CONNECTED) { wrEnd("WiFi: NOT CONNECTED"); return; }
  if (sndVol == 0 || !sndBegin()) { wrEnd("SOUND IS OFF (SETTINGS > SOUND)"); return; }
  if (wrAlive) wrEnd("");
  wrWant = true;
  if (wrFile != nullptr && wrLoaded && (!wrFile->hasLast || strcmp(wrLast()->url, wrCur->url) != 0)) {
    memcpy(wrLast(), wrCur, sizeof(WrSt));
    wrFile->hasLast = 1;
    wrDirty = true;
  }
  if (strncmp(wrCur->uuid, WR_OWN, strlen(WR_OWN)) != 0 && strcmp(wrB->click, wrCur->uuid) != 0 && fetchTaskHandle != nullptr && !wrClickJob) {
    memcpy(wrB->click, wrCur->uuid, sizeof(wrB->click));
    wrClickJob = true;
    xTaskNotifyGive(fetchTaskHandle);
  }
}

static void wrPick(int src, int i) {
  if (i < 0 || i >= wrListN(src)) return;
  wrSrc = src;
  wrIdx = i;
  memcpy(wrCur, src == 0 ? &wrFav()[i] : &wrRes[i], sizeof(WrSt));
  wrStart();
}

static void wrFindRequest() {
  if (wrFindBusy || fetchTaskHandle == nullptr) return;
  wrFindDone = true;
  if (WiFi.status() != WL_CONNECTED) { wrFindHttp = -1; return; }
  if (wrPend == nullptr) wrPend = (WrSt*)ps_malloc(sizeof(WrSt) * WR_MAX);
  if (wrPend == nullptr) { wrFindHttp = -5; return; }
  char q[80];
  siteEncode(wrB->name, q, sizeof(q));
  int k = snprintf(wrB->query, sizeof(wrB->query), "hidebroken=true&order=votes&reverse=true&limit=%d", WR_ASK);
  if (WR_CC[wrCc].val[0])   k += snprintf(wrB->query + k, sizeof(wrB->query) - k, "&countrycode=%s", WR_CC[wrCc].val);
  if (WR_TAG[wrTag].val[0]) k += snprintf(wrB->query + k, sizeof(wrB->query) - k, "&tag=%s", WR_TAG[wrTag].val);
  if (q[0]) snprintf(wrB->query + k, sizeof(wrB->query) - k, "&name=%.60s", q);
  wrB->file[0] = 0;                                        // sitedeki hazır dosyanın adı: TR-all, DE-jazz, ALL-news ...
  if (!q[0]) snprintf(wrB->file, sizeof(wrB->file), "%s-%s", WR_CC[wrCc].val[0] ? WR_CC[wrCc].val : "ALL", WR_TAG[wrTag].val[0] ? WR_TAG[wrTag].val : "all");
  wrFindBusy = true;
  wrFindReady = false;
  wrFindJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// audioBeep'ten: uyarı sesi radyoyla karışmasın, radyo o süre sussun
static void wrDuck(int ms) {
  if (!wrAlive || wrState != WR_PLAY || wrStopReq) return;
  const uint32_t now = millis();
  const bool first = !wrHold;
  const uint32_t from = first || (int32_t)(now - wrHoldUntil) > 0 ? now : wrHoldUntil;       // (art arda uyarılar eklenir)
  wrHoldUntil = from + ms + 20;
  wrHold = true;
  if (first) rlFlushSpeaker();
}

static bool wrTileHint() {
  return wrAlive && wrState != WR_OFF;
}

static void wrService(uint32_t now) {
  if (wrFindReady) {
    wrFindReady = false;
    wrFindBusy = false;
    wrFindHttp = wrPendHttp;
    free(wrRes);
    wrRes = wrPend;
    wrPend = nullptr;
    wrResN = wrPendN;
    wrPage = 0;
    if (wrSrc == 1) wrIdx = -1;
    if (screen == SCR_WEBRADIO_LIST) drawWebRadioList();
  }
  static bool was = false;
  if (was && !wrAlive) {
    static const char* const WHY[8] = {"", "could not connect to the station", "no answer from the station", "the station refused the connection", "this stream is not MP3 or AAC", "no sound in this stream",
                                       "the station was lost", "NOT ENOUGH MEMORY"};
    if (wrErr != 0 && !wrB->note[0]) snprintf(wrB->note, sizeof(wrB->note), "%s", tr(WHY[wrErr & 7]));
    if (!wrWant) rlFlushSpeaker();
  }
  if (wrAlive && !wrStopReq) {
    if (wrBlocked()) wrEnd("stopped: another sound is in use");
    else if (sndVol == 0) wrEnd("SOUND IS OFF (SETTINGS > SOUND)");
    else if (!WR_BACKGROUND && !wrPageOpen()) wrEnd("");
  }
  if (wrWant && !wrAlive) wrLaunch();
  if (!wrAlive && !wrWant && wrM != nullptr) { free(wrM); wrM = nullptr; }
  if (!wrAlive && !wrPageOpen() && !wrFindBusy && wrRes != nullptr) { free(wrRes); wrRes = nullptr; wrResN = 0; wrFindDone = false; if (wrSrc == 1) wrIdx = -1; }
  bool title = false;
  if (wrTitleNew) {
    wrTitleNew = false;
    taskENTER_CRITICAL(&wrMux);
    memcpy(wrB->title, wrB->titleIn, sizeof(wrB->title));
    taskEXIT_CRITICAL(&wrMux);
    title = true;
  }
  if (screen == SCR_WEBRADIO) {
    static int st = -1;
    const int k = wrState * 4 + (wrAlive ? 1 : 0) + (wrWant ? 2 : 0);
    if (title) drawWebRadioTitle();
    if (k != st) { st = k; drawWebRadioButtons(); drawWebRadioStatus(); }
    else if (wrAlive && (int32_t)(now - wrDrawMs) >= 500) { wrDrawMs = now; drawWebRadioStatus(); }
  }
  was = wrAlive;
}

// ---------- liste sayfası ----------
static int wrPages() {
  const int n = wrListN(wrTab);
  return n <= WRL_PER ? 1 : (n + WRL_PER - 1) / WRL_PER;
}

static void drawWebRadioList() {
  char s[96];
  uiTitle(tr("WEB RADIO"));
  wrLoad();
  snprintf(s, sizeof(s), tr("FAVORITES %d"), wrListN(0));
  uiButton(16, WRL_TAB_Y, WRL_TAB_W, WRL_TAB_H, s, wrTab == 0);
  uiButton(244, WRL_TAB_Y, WRL_TAB_W, WRL_TAB_H, tr("STATIONS"), wrTab == 1);
  const int n = wrListN(wrTab);
  if (wrPage >= wrPages()) wrPage = wrPages() - 1;
  const WrSt* list = n == 0 ? nullptr : wrTab == 0 ? wrFav() : wrRes;
  for (int i = 0; i < WRL_PER && wrPage * WRL_PER + i < n; i++) {
    const WrSt& r = list[wrPage * WRL_PER + i];
    const int y = WRL_Y0 + i * WRL_DY;
    const bool on = wrAlive && wrCur != nullptr && !strcmp(wrCur->url, r.url), fav = wrTab == 1 && wrFavAt(r.url) >= 0;
    uiKutu(16, y, 448, WRL_H, 0, on ? greenBright : greenDim);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(on ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
    snprintf(s, sizeof(s), "%.35s", r.name);
    lcd.drawString(s, 24, y + 6);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(s, sizeof(s), "%s  %.39s", r.cc[0] ? r.cc : "--", r.tags);
    lcd.drawString(s, 24, y + 30);
    lcd.setTextDatum(top_right);
    if (r.kbps > 0) snprintf(s, sizeof(s), "%s%u kbit/s", fav ? "* " : "", (unsigned)r.kbps);
    else snprintf(s, sizeof(s), "%s", fav ? "*" : "");
    lcd.drawString(s, 456, y + 30);
  }
  if (wrTab == 1 && wrFindBusy)         uiCenterText(tr("searching..."), 220, TFT_YELLOW);
  else if (wrTab == 1 && wrFindHttp != 0 && n == 0) { snprintf(s, sizeof(s), tr("the station list could not be read (%d)"), wrFindHttp); uiCenterText(s, 220, TFT_YELLOW); }
  else if (n == 0) uiCenterText(tr(wrTab == 0 ? "no favorites yet: pick one in STATIONS" : "no station found: touch SEARCH"), 220, green);
  uiButton(KWL_BACK_X, MB_Y, KWL_BACK_W, MB_H, tr("BACK"), false);
  uiButton(KWL_PREV_X, MB_Y, KWL_PN_W, MB_H, "<", false);
  snprintf(s, sizeof(s), "%d/%d>", wrPage + 1, wrPages());
  uiButton(KWL_NEXT_X, MB_Y, KWL_PN_W, MB_H, s, false);
  uiButton(KWL_UPD_X, MB_Y, KWL_UPD_W, MB_H, tr("SEARCH"), false);
}

static void wrShowTab(int t) {
  wrTab = t;
  wrPage = 0;
  if (t == 1 && !wrFindDone) wrFindRequest();
  showScreen(SCR_WEBRADIO_LIST);
}

// HAM RADIO menüsünden: çalıyorsa çalma sayfası, yoksa liste (favori yoksa seçili ülkenin istasyonları)
static void wrOpen() {
  wrLoad();
  if (!wrMemOk()) { showMessage(tr("WEB RADIO"), tr("NOT ENOUGH MEMORY")); return; }
  if (wrLive()) { showScreen(SCR_WEBRADIO); return; }
  wrShowTab(wrListN(0) > 0 ? 0 : 1);
}

static void webRadioListTap(int x, int y) {
  if (inRect(x, y, KWL_BACK_X, MB_Y, KWL_BACK_W, MB_H)) { showScreen(SCR_HAM); return; }
  if (inRect(x, y, KWL_PREV_X, MB_Y, KWL_PN_W, MB_H)) { if (wrPage > 0) { wrPage--; drawWebRadioList(); } return; }
  if (inRect(x, y, KWL_NEXT_X, MB_Y, KWL_PN_W, MB_H)) { if (wrPage < wrPages() - 1) { wrPage++; drawWebRadioList(); } return; }
  if (inRect(x, y, KWL_UPD_X, MB_Y, KWL_UPD_W, MB_H)) { showScreen(SCR_WEBRADIO_FIND); return; }
  if (inRect(x, y, 16, WRL_TAB_Y, WRL_TAB_W, WRL_TAB_H)) { wrShowTab(0); return; }
  if (inRect(x, y, 244, WRL_TAB_Y, WRL_TAB_W, WRL_TAB_H)) { wrShowTab(1); return; }
  if (x < 16 || x >= 464 || y < WRL_Y0 || y >= WRL_Y0 + WRL_PER * WRL_DY) return;
  const int k = wrPage * WRL_PER + (y - WRL_Y0) / WRL_DY;
  if (k >= wrListN(wrTab)) return;
  const WrSt* s = wrTab == 0 ? &wrFav()[k] : &wrRes[k];
  if (wrAlive && !wrStopReq && !strcmp(s->url, wrCur->url)) { wrSrc = wrTab; wrIdx = k; }      // zaten çalıyor: baştan bağlanma
  else wrPick(wrTab, k);
  showScreen(SCR_WEBRADIO);
}

// ---------- arama sayfası ----------
static void drawWebRadioFind() {
  char s[48];
  uiTitle(tr("SEARCH STATIONS"));
  uiKutu(16, WRF_NAME_Y, 448, WRF_NAME_H, 0, greenBright);
  lcd.setTextDatum(middle_left);
  lcd.setTextSize(2);
  lcd.setTextColor(wrB->name[0] ? (uint16_t)TFT_WHITE : green, TFT_BLACK);
  if (wrB->name[0]) snprintf(s, sizeof(s), "%s", wrB->name); else snprintf(s, sizeof(s), "%s", tr("name: any"));
  lcd.drawString(s, 28, WRF_NAME_Y + WRF_NAME_H / 2);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("COUNTRY"), 18, WRF_CC_Y - 14);
  lcd.drawString(tr("GENRE"), 18, WRF_TAG_Y - 14);
  for (int i = 0; i < WR_CC_N; i++) uiButton(16 + (i % 5) * 91, WRF_CC_Y + (i / 5) * WRF_DY, 84, WRF_H, tr(WR_CC[i].label), i == wrCc);
  for (int i = 0; i < WR_TAG_N; i++) uiButton(16 + (i % 4) * 114, WRF_TAG_Y + (i / 4) * WRF_DY, 106, WRF_H, tr(WR_TAG[i].label), i == wrTag);
  uiButton(KWL_BACK_X, MB_Y, KWL_BACK_W, MB_H, tr("BACK"), false);
  uiButton(KWL_UPD_X, MB_Y, KWL_UPD_W, MB_H, tr("SEARCH"), true);
}

static void webRadioFindTap(int x, int y) {
  if (inRect(x, y, KWL_BACK_X, MB_Y, KWL_BACK_W, MB_H)) { showScreen(SCR_WEBRADIO_LIST); return; }
  if (inRect(x, y, KWL_UPD_X, MB_Y, KWL_UPD_W, MB_H)) {
    if (wrFindBusy) return;
    wrResN = 0;
    if (wrSrc == 1) wrIdx = -1;
    wrFindDone = false;
    wrShowTab(1);
    return;
  }
  if (inRect(x, y, 16, WRF_NAME_Y, 448, WRF_NAME_H)) { openKeyboard(KB_RADIO_FIND, "STATION NAME", "empty = any name", wrB->name, 24, 0); return; }
  for (int i = 0; i < WR_CC_N; i++)
    if (inRect(x, y, 16 + (i % 5) * 91, WRF_CC_Y + (i / 5) * WRF_DY, 84, WRF_H)) { wrCc = i; drawWebRadioFind(); return; }
  for (int i = 0; i < WR_TAG_N; i++)
    if (inRect(x, y, 16 + (i % 4) * 114, WRF_TAG_Y + (i / 4) * WRF_DY, 106, WRF_H)) { wrTag = i; drawWebRadioFind(); return; }
}

static void wrKeyboardDone(bool ok) {
  if (ok) {                                             // 5.73: Türkçe harfler olduğu gibi aranır; baştaki ve sondaki boşluk atılır
    const char* from = kbText;
    while (*from == ' ') from++;
    snprintf(wrB->name, sizeof(wrB->name), "%s", from);
    for (size_t n = strlen(wrB->name); n > 0 && wrB->name[n - 1] == ' '; n--) wrB->name[n - 1] = 0;
  }
  showScreen(SCR_WEBRADIO_FIND);
}

// ---------- çalma sayfası ----------
static void drawWebRadioTitle() {
  lcd.fillRect(16, WRP_BOX_Y, 448, WRP_BOX_H, TFT_BLACK);
  uiKutu(16, WRP_BOX_Y, 448, WRP_BOX_H, 0, greenDim);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("NOW PLAYING"), 26, WRP_BOX_Y + 8);
  lcd.setTextSize(2);
  lcd.setTextColor(wrB->title[0] ? (uint16_t)TFT_WHITE : greenDim, TFT_BLACK);
  if (!wrB->title[0]) { lcd.drawString(tr("(the station sends no title)"), 26, WRP_BOX_Y + 30); return; }
  const char* p = wrB->title;
  for (int l = 0; l < 3 && *p; l++) {                      // sözcük arasından üç satıra bölünür
    const int W = 35;
    int n = (int)strlen(p);
    if (n > W) { n = W; while (n > 0 && p[n] != ' ') n--; if (n == 0) n = W; }
    char s[40];
    snprintf(s, sizeof(s), "%.*s", n, p);
    lcd.drawString(s, 26, WRP_BOX_Y + 28 + l * 26);
    p += n;
    while (*p == ' ') p++;
  }
}

static void drawWebRadioStatus() {
  char s[96];
  uint16_t col = TFT_YELLOW;
  if (wrStopReq && wrAlive)         snprintf(s, sizeof(s), "%s", tr(wrWant ? "connecting..." : "stopping..."));
  else if (wrWant || wrState == WR_CONNECT) snprintf(s, sizeof(s), "%s", tr("connecting..."));
  else if (wrState == WR_RETRY)     snprintf(s, sizeof(s), "%s", tr("connection lost, trying again..."));
  else if (wrState == WR_FILL)      snprintf(s, sizeof(s), "%s", tr("buffering..."));
  else if (wrState == WR_PLAY)      { snprintf(s, sizeof(s), tr("playing - %d kbit/s"), (int)wrKbps); col = greenBright; }
  else if (wrB->note[0])               snprintf(s, sizeof(s), "%s", wrB->note);
  else                              { snprintf(s, sizeof(s), "%s", tr("stopped")); col = green; }
  lcd.fillRect(16, WRP_ST_Y, 448, 28, TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  if (lcd.textWidth(s) > 448) lcd.setTextSize(1);
  lcd.setTextColor(col, TFT_BLACK);
  lcd.drawString(s, 240, WRP_ST_Y + 14);
  const uint32_t need = wrNeed > 0 ? wrNeed * 2 : 64000;
  uint32_t v = wrAlive && !wrStopReq ? wrHead - wrTail : 0;
  if (v > need) v = need;
  const int w = (int)((uint64_t)v * 330 / need);
  lcd.setTextDatum(middle_left);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("BUFFER"), 18, WRP_BUF_Y + 9);
  lcd.drawRect(130, WRP_BUF_Y, 334, 18, greenDim);
  lcd.fillRect(132, WRP_BUF_Y + 2, w, 14, wrState == WR_PLAY ? green : (uint16_t)TFT_YELLOW);
  lcd.fillRect(132 + w, WRP_BUF_Y + 2, 330 - w, 14, TFT_BLACK);
}

static void drawWebRadioButtons() {
  char s[24];
  const bool fav = wrFavAt(wrCur->url) >= 0, many = wrListN(wrSrc) > 1;
  uiButton(SP3_BACK_X, WRP_BTN_Y, SP3_W, WRP_BTN_H, many ? "<" : "", false);
  uiButton(SP3_DOP_X, WRP_BTN_Y, SP3_W, WRP_BTN_H, tr("FAVORITE"), fav);
  uiButton(SP3_ALARM_X, WRP_BTN_Y, SP3_W, WRP_BTN_H, many ? ">" : "", false);
  uiButton(SP3_BACK_X, MB_Y, SP3_W, MB_H, tr("BACK"), false);
  const bool on = wrWant || (wrAlive && !wrStopReq);
  uiButton(SP3_DOP_X, MB_Y, SP3_W, MB_H, tr(on ? "STOP" : "PLAY"), on);
  if (sndVol == 0) snprintf(s, sizeof(s), "%s", tr("MUTED"));
  else snprintf(s, sizeof(s), tr("VOLUME %d"), (int)sndVol);
  uiButton(SP3_ALARM_X, MB_Y, SP3_W, MB_H, s, false);
}

static void drawWebRadio() {
  char s[96];
  uiTitle(tr("WEB RADIO"));
  if (!wrMemOk()) return;
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(strlen(wrCur->name) > 24 ? 2 : 3);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(s, sizeof(s), "%.36s", wrCur->name);
  lcd.drawString(s, 240, 68);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(s, sizeof(s), "%s  %.39s", wrCur->cc, wrCur->tags);
  lcd.drawString(s, 240, 98);
  drawWebRadioTitle();
  drawWebRadioButtons();
  drawWebRadioStatus();
}

static void wrFavToggle() {
  if (wrFile == nullptr || !wrLoaded || !wrCur->url[0]) return;
  const int at = wrFavAt(wrCur->url);
  if (at >= 0) {
    memmove(&wrFav()[at], &wrFav()[at + 1], sizeof(WrSt) * (wrFile->n - 1 - at));
    wrFile->n--;
    if (wrSrc == 0) wrIdx = at - 1;                         // ">" silinenden sonrakine gider
  } else {
    if (wrFile->n >= WR_FAV) { snprintf(wrB->note, sizeof(wrB->note), "%s", tr("favorites are full (24)")); showMessage(tr("FAVORITE"), wrB->note); showScreen(SCR_WEBRADIO); return; }
    memcpy(&wrFav()[wrFile->n], wrCur, sizeof(WrSt));
    wrFile->n++;
  }
  wrDirty = true;
  drawWebRadioButtons();
}

static void webRadioTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, MB_Y, SP3_W, MB_H)) { wrTab = wrListN(wrSrc) > 0 ? wrSrc : wrTab; showScreen(SCR_WEBRADIO_LIST); return; }
  if (inRect(x, y, SP3_DOP_X, MB_Y, SP3_W, MB_H)) {
    if (wrWant || (wrAlive && !wrStopReq)) wrEnd("");
    else wrStart();
    drawWebRadioTitle();
    drawWebRadioButtons();
    drawWebRadioStatus();
    return;
  }
  if (inRect(x, y, SP3_ALARM_X, MB_Y, SP3_W, MB_H)) {       // 1..6 döner; sayfadan çıkınca saklanır
    sndVol = (uint8_t)(sndVol >= 6 ? 1 : sndVol + 1);
    wrVolDirty = true;
    sndBegin();
    drawWebRadioButtons();
    return;
  }
  if (inRect(x, y, SP3_DOP_X, WRP_BTN_Y, SP3_W, WRP_BTN_H)) { wrFavToggle(); return; }
  const bool prev = inRect(x, y, SP3_BACK_X, WRP_BTN_Y, SP3_W, WRP_BTN_H), next = inRect(x, y, SP3_ALARM_X, WRP_BTN_Y, SP3_W, WRP_BTN_H);
  const int n = wrListN(wrSrc);
  if ((prev || next) && n > 1) {
    wrPick(wrSrc, next ? (wrIdx + 1) % n : wrIdx <= 0 ? n - 1 : wrIdx - 1);
    showScreen(SCR_WEBRADIO);
  }
}
