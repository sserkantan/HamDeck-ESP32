// 63_yarismalar.ino - yarışma takvimi (HAM RADIO > CONTESTS)                                   sürüm 5.44
//
// Kaynak: WA7BNM Contest Calendar'ın RSS akışı (https://www.contestcalendar.com/calendar.rss): yaklaşık 8 günlük
// yarışmalar; her öğede ad ve "0100Z-0159Z, Dec 15" / "1400Z, Dec 19 to 1400Z, Dec 20" biçiminde zaman (birden çok
// oturum " and " ile ayrılır; yıl yazılmaz, şimdiki zamana en yakın yıl alınır).
// KULLANIM KOŞULU (contestcalendar.com/terms.php, 2026-12-15 okundu): otomatik erişim, koşulda sayılanlar dışında
// yazılı izne bağlı; RSS için sayılan kullanım "kulüp ya da kâr amacı gütmeyen web sitesinde sınırlı takvim",
// "WA7BNM Contest Calendar" etiketi ve siteye bağlantıyla. Bir cihazın okuması koşulda AÇIKÇA yer almıyor; bu modül
// proje sahibinin kararıyla açıldı (2026-12-15). Kapatmak için: CONTEST_RSS_ALLOWED 0. Yük en azda tutulur:
//   * yalnızca sayfa AÇIKKEN ve eldeki liste CT_PAGE_S'den (12 saat) eskiyse istenir; arka planda istenmez
//   * UPDATE elle: en çok saatte bir; hatadan sonra 10 dakikada bir
//   * sayfada kaynak adı ve adresi hep yazar
// Liste kalıcı değildir (cihaz yeniden başlayınca sayfa ilk açılışta bir kez ister).
// ÇEVRİMLER (v5.45, sayfada NETS görünümü): Türkiye'deki haftalık telsiz çevrimleri. Veri projenin KENDİ deposundaki
// Code/cevrimler.csv dosyasıdır (röle listesi gibi); dosya ta73.com.tr/telsiz-cevrimleri sayfasından elle derlendi
// (2026-12-15), cihaz o siteye GİTMEZ ve sayfa ayrıştırmaz. Saatler Türkiye saatidir (UTC+3, sabit). Dosya yalnızca
// NETS görünümü açıkken ve eldeki liste NT_PAGE_S'den (24 saat) eskiyse indirilir; UPDATE en çok saatte bir.
// Sütunlar: name,days,time,duration_min,where,mode,tone,callsign,organizer,city,note,source
//   days: 1 = Pazartesi ... 7 = Pazar, birden çoksa ";" ile;  time: SS:DD, boşsa bütün gün.
// TÜRKÇE YAYINLAR (v5.48, sayfada SWL görünümü): kısa dalgadaki Türkçe yayınların günlük çizelgesi. Veri yine projenin
// kendi deposundadır: Code/yayinlar.csv (TRT'nin radyo.trt.net.tr/frekanslar sayfasındaki Türkiye'nin Sesi Radyosu
// tablosundan elle derlendi; cihaz TRT'ye gitmez). Çizelgeler yılda iki kez değişir (mart ve ekim sonu): her satırda
// dönemin başı ve sonu vardır; dönem bittiyse sayfa "eski çizelge" diye uyarır. Sütunlar:
//   station,language,khz,start,end,tz,target,site,season_from,season_to,note,source      (tz: TR = Türkiye saati, UTC)
// Arduino notu: bu sekme ana dosyadan sonra, 64+ sekmelerden önce birleştirilir; onların değişkenlerini göremez.

#define CONTEST_RSS_ALLOWED 1
#define CT_URL "https://www.contestcalendar.com/calendar.rss"
const int      CT_MAX = 40, CT_WIN = 3, CT_ROWS = 7;
const uint32_t CT_PAGE_S = 43200, CT_MANUAL_S = 3600, CT_RETRY_S = 600;
const int      CT_Y0 = 90, CT_DY = 42;                 // 5.49: üstte sekme sırası; yedi satır yine sığar
const int      CTB_BACK_X = 20, CTB_BACK_W = 140, CTB_PAGE_X = 170, CTB_PAGE_W = 140, CTB_UPD_X = 320, CTB_UPD_W = 140;
const int      CTT_Y = 52, CTT_H = 32, CTT_W = 140;    // 5.49: ON AIR sekmeleri (NETS, CONTESTS, SWL): üçü de görünür
static const int     CTT_X[3] = {20, 170, 320};
static const uint8_t CTT_VIEW[3] = {1, 0, 2};         // sekme sırası -> ctView (0 yarışmalar, 1 çevrimler, 2 Türkçe yayınlar)
#define NT_URL "https://raw.githubusercontent.com/sserkantan/HamDeck-ESP32/main/Code/cevrimler.csv"
const int      NT_MAX = 48;
const uint32_t NT_PAGE_S = 86400, NT_TZ_S = 10800;      // liste 24 saatte bir; Türkiye saati UTC+3

struct CtEvt { char name[40]; uint32_t st[CT_WIN], en[CT_WIN]; uint8_t n; };
// İÇ BELLEK (v5.48.1): tablolar PSRAM'de tutulur. İç RAM'e konan sabit diziler şifreli bağlantılara kalan belleği bitirir
// (5.48.0'da kartta hiçbir bağlantı kurulamadı: boş iç bellek 3,4 KB). Yeni tablo eklerken de böyle yapın.
static CtEvt*   ctEvt = nullptr;                        // CT_MAX kayıt (ctMem ayırır)
static CtEvt*   ctPend = nullptr;
static int      ctN = 0, ctPendN = 0, ctPage = 0;
static volatile bool ctReady = false;                   // (ctJob ana dosyadadır: arka plan görevi oradan okur)
static volatile int  ctPendHttp = 0;
static bool     ctBusy = false;
static int      ctHttp = 0;
static uint32_t ctFetchedUnix = 0, ctTriedUnix = 0;
static int      ctShown[CT_MAX], ctShownN = 0;          // ekrandaki sıra (bitenler atılmış)
static uint32_t ctDrawMs = 0;
static uint8_t  ctView = 1;                             // 0 yarışmalar, 1 çevrimler, 2 Türkçe yayınlar; 5.49: sayfa çevrimlerle açılır
struct NtEvt { char name[38], where[26], call[12], tone[8]; uint8_t days; int16_t startMin; uint16_t durMin; };   // startMin < 0: bütün gün
static NtEvt*   ntEvt = nullptr;                        // NT_MAX kayıt
static NtEvt*   ntPend = nullptr;
static int      ntN = 0, ntPendN = 0;
static volatile bool ntReady = false;                   // (ntJob ana dosyadadır)
static volatile int  ntPendHttp = 0;
static bool     ntBusy = false;
static int      ntHttp = 0;
static uint32_t ntFetchedUnix = 0, ntTriedUnix = 0;
static int      ntShown[NT_MAX], ntShownN = 0;
#define SW_URL "https://raw.githubusercontent.com/sserkantan/HamDeck-ESP32/main/Code/yayinlar.csv"
const int      SW_MAX = 40;
struct SwEvt { char name[26], target[30]; uint16_t khz; int16_t startMin, endMin; uint32_t from, to; };   // dakikalar UTC
static SwEvt*   swEvt = nullptr;                        // SW_MAX kayıt
static SwEvt*   swPend = nullptr;
static int      swN = 0, swPendN = 0;
static volatile bool swReady = false;                   // (swJob ana dosyadadır)
static volatile int  swPendHttp = 0;
static bool     swBusy = false;
static int      swHttp = 0;
static uint32_t swFetchedUnix = 0, swTriedUnix = 0;
static int      swShown[SW_MAX], swShownN = 0;

// PSRAM'den (yoksa iç bellekten) n bayt, sıfırlanmış
static void* ctAlloc(size_t n) {
  void* p = ps_malloc(n);
  if (p == nullptr) p = malloc(n);
  if (p != nullptr) memset(p, 0, n);
  return p;
}

// Tabloları bir kez ayırır. false: bellek yok (hiçbir liste tutulamaz)
static bool ctMem() {
  if (ctEvt == nullptr)  ctEvt = (CtEvt*)ctAlloc(sizeof(CtEvt) * CT_MAX);
  if (ctPend == nullptr) ctPend = (CtEvt*)ctAlloc(sizeof(CtEvt) * CT_MAX);
  if (ntEvt == nullptr)  ntEvt = (NtEvt*)ctAlloc(sizeof(NtEvt) * NT_MAX);
  if (ntPend == nullptr) ntPend = (NtEvt*)ctAlloc(sizeof(NtEvt) * NT_MAX);
  if (swEvt == nullptr)  swEvt = (SwEvt*)ctAlloc(sizeof(SwEvt) * SW_MAX);
  if (swPend == nullptr) swPend = (SwEvt*)ctAlloc(sizeof(SwEvt) * SW_MAX);
  return ctEvt && ctPend && ntEvt && ntPend && swEvt && swPend;
}

// ---------- zaman ----------
// Gün sayısı (1970-01-01'den): y-m-d (miladi)
static long ctDays(int y, int m, int d) {
  y -= m <= 2;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u + (unsigned)d - 1u;
  const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
  return era * 146097L + (long)doe - 719468L;
}

// "HHMMZ" + ay + gün -> unix; yıl yazılmadığı için şimdiye en yakın yıl seçilir. 0: geçersiz
static uint32_t ctWhen(int hhmm, int mon, int day, uint32_t nowUnix) {
  if (mon < 1 || mon > 12 || day < 1 || day > 31 || hhmm < 0 || hhmm > 2400 || hhmm % 100 > 59) return 0;
  const time_t tt = (time_t)nowUnix;
  struct tm g;
  gmtime_r(&tt, &g);
  const int y0 = g.tm_year + 1900;
  uint32_t best = 0;
  long bestDiff = 0;
  for (int y = y0 - 1; y <= y0 + 1; y++) {
    const long t = ctDays(y, mon, day) * 86400L + (long)(hhmm / 100) * 3600L + (long)(hhmm % 100) * 60L;
    const long diff = labs(t - (long)nowUnix);
    if (best == 0 || diff < bestDiff) {
      best = (uint32_t)t;
      bestDiff = diff;
    }
  }
  return best;
}

static int ctMonth(const char* s) {
  static const char* const M = "JanFebMarAprMayJunJulAugSepOctNovDec";
  for (int i = 0; i < 12; i++) {
    if (!strncmp(s, M + i * 3, 3)) return i + 1;
  }
  return 0;
}

// p'den "HHMMZ" okur; p ilerler. <0: yok
static int ctHhmm(const char*& p) {
  while (*p == ' ') p++;
  for (int i = 0; i < 4; i++) {
    if (p[i] < '0' || p[i] > '9') return -1;
  }
  if (p[4] != 'Z') return -1;
  const int v = (p[0] - '0') * 1000 + (p[1] - '0') * 100 + (p[2] - '0') * 10 + (p[3] - '0');
  p += 5;
  return v;
}

// p'den ", Mon DD" okur; p ilerler
static bool ctMonDay(const char*& p, int& mon, int& day) {
  while (*p == ' ' || *p == ',') p++;
  mon = ctMonth(p);
  if (mon == 0) return false;
  p += 3;
  while (*p == ' ') p++;
  if (*p < '0' || *p > '9') return false;
  day = 0;
  while (*p >= '0' && *p <= '9') day = day * 10 + (*p++ - '0');
  return true;
}

// Tek oturum: "0100Z-0159Z, Dec 15" ya da "1400Z, Dec 19 to 1400Z, Dec 20"
static bool ctWindow(const char* s, uint32_t nowUnix, uint32_t& st, uint32_t& en) {
  const char* p = s;
  const int a = ctHhmm(p);
  if (a < 0) return false;
  int mon, day;
  if (*p == '-') {                                      // aynı gün
    p++;
    const int b = ctHhmm(p);
    if (b < 0 || !ctMonDay(p, mon, day)) return false;
    st = ctWhen(a, mon, day, nowUnix);
    en = ctWhen(b, mon, day, nowUnix);
    if (st == 0 || en == 0) return false;
    if (en <= st) en += 86400UL;                        // gece yarısını aşıyor
    return true;
  }
  if (!ctMonDay(p, mon, day)) return false;
  st = ctWhen(a, mon, day, nowUnix);
  while (*p == ' ') p++;
  if (strncmp(p, "to", 2) != 0) return false;
  p += 2;
  const int b = ctHhmm(p);
  if (b < 0 || !ctMonDay(p, mon, day)) return false;
  en = ctWhen(b, mon, day, nowUnix);
  return st != 0 && en > st;
}

// Açıklamadaki bütün oturumları (" and " ile ayrılmış) okur
static int ctWindows(const char* desc, uint32_t nowUnix, uint32_t* st, uint32_t* en) {
  int n = 0;
  const char* p = desc;
  while (p != nullptr && *p && n < CT_WIN) {
    if (ctWindow(p, nowUnix, st[n], en[n])) n++;
    const char* q = strstr(p, " and ");
    p = q ? q + 5 : nullptr;
  }
  return n;
}

// ---------- RSS ----------
// <tag>...</tag> içeriğini out'a kopyalar (CDATA ve temel karakter kodları çözülür, ASCII dışı baytlar atılır)
static bool ctTag(const char* from, const char* to, const char* tag, char* out, size_t n) {
  char open[20], close[20];
  snprintf(open, sizeof(open), "<%s>", tag);
  snprintf(close, sizeof(close), "</%s>", tag);
  const char* a = strstr(from, open);
  if (a == nullptr || a >= to) return false;
  a += strlen(open);
  const char* b = strstr(a, close);
  if (b == nullptr || b > to) return false;
  if (b - a >= 9 && !strncmp(a, "<![CDATA[", 9)) {
    a += 9;
    if (b - a >= 3 && !strncmp(b - 3, "]]>", 3)) b -= 3;
  }
  size_t o = 0;
  while (a < b && o + 1 < n) {
    if (*a == '&') {
      static const char* const ENT[6] = {"&amp;", "&apos;", "&#039;", "&#39;", "&quot;", "&lt;"};
      static const char REP[6] = {'&', '\'', '\'', '\'', '"', '<'};
      int k = 0;
      for (; k < 6; k++) {
        const size_t l = strlen(ENT[k]);
        if ((size_t)(b - a) >= l && !strncmp(a, ENT[k], l)) {
          out[o++] = REP[k];
          a += l;
          break;
        }
      }
      if (k < 6) continue;
    }
    if ((uint8_t)*a >= 0x20 && (uint8_t)*a < 0x7f) out[o++] = *a;
    a++;
  }
  out[o] = 0;
  return o > 0;
}

// Akışı ctPend'e işler; dönen: okunan yarışma sayısı (<0: RSS değil)
static int ctParse(const char* text, uint32_t nowUnix) {
  ctPendN = 0;
  if (!ctMem()) return -1;
  if (strstr(text, "<rss") == nullptr && strstr(text, "<channel") == nullptr) return -1;
  const char* p = text;
  char desc[160];
  while (ctPendN < CT_MAX) {
    const char* a = strstr(p, "<item>");
    if (a == nullptr) break;
    const char* b = strstr(a, "</item>");
    if (b == nullptr) break;
    CtEvt& e = ctPend[ctPendN];
    memset(&e, 0, sizeof(e));
    if (ctTag(a, b, "title", e.name, sizeof(e.name)) && ctTag(a, b, "description", desc, sizeof(desc))) {
      e.n = (uint8_t)ctWindows(desc, nowUnix, e.st, e.en);
      if (e.n > 0) ctPendN++;
    }
    p = b + 7;
  }
  return ctPendN;
}

// Arka plan görevinde (ortak tampon kilidi altında)
static void ctRun() {
  int res = -1;
  if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr) {
    size_t len = 0;
    const int code = satDownload(CT_URL, len);
    if (code != HTTP_CODE_OK) res = code != 0 ? code : -1;
    else {
      if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
      tileBuf[len] = 0;
      res = ctParse((const char*)tileBuf, (uint32_t)time(nullptr)) < 0 ? -2 : 0;
    }
  }
  ctPendHttp = res;
  Serial.printf("Yarisma takvimi: %d, %d yarisma\n", res, res == 0 ? ctPendN : 0);
  ctReady = true;
}

static void ctRequest() {
  if (!CONTEST_RSS_ALLOWED || ctBusy || fetchTaskHandle == nullptr) return;
  ctTriedUnix = (uint32_t)time(nullptr);
  ctBusy = true;
  ctJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// ---------- liste ----------
// Yarışmanın durumu: 1 şu an sürüyor (until = oturumun sonu), 0 gelecek (until = başlangıcı), -1 bitti
// (Arduino ön bildirimleri yüzünden imzada kendi yapı türümüz yok: sıra numarası verilir)
static int ctState(int idx, uint32_t unix, uint32_t& until, int& win) {
  const CtEvt& e = ctEvt[idx];
  for (int i = 0; i < e.n; i++) {
    if (unix >= e.st[i] && unix < e.en[i]) { until = e.en[i]; win = i; return 1; }
  }
  int best = -1;
  for (int i = 0; i < e.n; i++) {
    if (e.st[i] > unix && (best < 0 || e.st[i] < e.st[best])) best = i;
  }
  if (best < 0) return -1;
  until = e.st[best];
  win = best;
  return 0;
}

// Ekran sırası: sürenler (erken biten önce), sonra gelecekler (erken başlayan önce)
static void ctBuild(uint32_t unix) {
  uint32_t key[CT_MAX];
  ctShownN = 0;
  for (int i = 0; i < ctN; i++) {
    uint32_t until;
    int w;
    const int s = ctState(i, unix, until, w);
    if (s < 0) continue;
    const uint32_t k = s == 1 ? until - unix : 0x40000000UL + (until - unix);
    int at = ctShownN++;
    while (at > 0 && key[at - 1] > k) {
      key[at] = key[at - 1];
      ctShown[at] = ctShown[at - 1];
      at--;
    }
    key[at] = k;
    ctShown[at] = i;
  }
}

// Şu an süren yarışma var mı (HAM RADIO menüsündeki düğme bununla yanar)
static bool ctRunningNow() {
  const uint32_t unix = (uint32_t)time(nullptr);
  for (int i = 0; i < ctN; i++) {
    uint32_t until;
    int w;
    if (ctState(i, unix, until, w) == 1) return true;
  }
  return false;
}

static void ctSpan(uint32_t s, char* out, size_t n) {
  if (s >= 86400UL)     snprintf(out, n, tr("%lud %luh"), (unsigned long)(s / 86400UL), (unsigned long)((s % 86400UL) / 3600UL));
  else if (s >= 3600UL) snprintf(out, n, tr("%luh %02lum"), (unsigned long)(s / 3600UL), (unsigned long)((s % 3600UL) / 60UL));
  else                  snprintf(out, n, "%lumin", (unsigned long)((s + 59UL) / 60UL));
}

static void ctStamp(uint32_t t, char* out, size_t n) {
  static const char* const WD = "SunMonTueWedThuFriSat";
  static const char* const M = "JanFebMarAprMayJunJulAugSepOctNovDec";
  const time_t tt = (time_t)t;
  struct tm g;
  gmtime_r(&tt, &g);
  snprintf(out, n, "%.3s %d %.3s %02d:%02d", WD + g.tm_wday * 3, g.tm_mday, M + g.tm_mon * 3, g.tm_hour, g.tm_min);
}

static int ctPages() {
  return ctShownN <= CT_ROWS ? 1 : (ctShownN + CT_ROWS - 1) / CT_ROWS;
}

// ---------- çevrimler ----------
// CSV satırından sıradaki alanı okur (tırnaklı alan ve "" desteklenir); p ilerler
static void ntField(const char*& p, char* out, size_t n) {
  size_t o = 0;
  const bool quoted = *p == '"';
  if (quoted) p++;
  while (*p && *p != '\n' && *p != '\r') {
    if (quoted && *p == '"') {
      if (p[1] == '"') p++;
      else { p++; break; }
    } else if (!quoted && *p == ',') break;
    if (o + 1 < n) out[o++] = *p;
    p++;
  }
  while (*p && *p != ',' && *p != '\n' && *p != '\r') p++;
  if (*p == ',') p++;
  out[o] = 0;
}

// Dosyayı ntPend'e işler; dönen: okunan çevrim sayısı (<0: beklenen dosya değil)
static int ntParse(const char* text) {
  ntPendN = 0;
  if (!ctMem()) return -1;
  if (strncmp(text, "name,days,time,duration_min,where,", 34) != 0) return -1;
  const char* p = strchr(text, '\n');
  char f[96], g[96];
  while (p != nullptr && ntPendN < NT_MAX) {
    while (*p == '\n' || *p == '\r') p++;
    if (!*p) break;
    NtEvt& e = ntPend[ntPendN];
    memset(&e, 0, sizeof(e));
    ntField(p, f, sizeof(f));                           // name
    rptFold(e.name, sizeof(e.name), f);
    ntField(p, f, sizeof(f));                           // days
    for (const char* q = f; *q; q++) if (*q >= '1' && *q <= '7') e.days |= (uint8_t)(1 << (*q - '1'));
    ntField(p, f, sizeof(f));                           // time
    e.startMin = -1;
    if (f[0] >= '0' && f[0] <= '2' && f[1] >= '0' && f[1] <= '9' && f[2] == ':' && f[3] >= '0' && f[3] <= '5' && f[4] >= '0' && f[4] <= '9') {
      e.startMin = (int16_t)(((f[0] - '0') * 10 + (f[1] - '0')) * 60 + (f[3] - '0') * 10 + (f[4] - '0'));
      if (e.startMin >= 1440) e.startMin = -1;
    }
    ntField(p, f, sizeof(f));                           // duration_min
    const int dur = atoi(f);
    e.durMin = (uint16_t)(e.startMin < 0 ? 1440 : dur >= 5 && dur <= 1440 ? dur : 60);
    ntField(p, f, sizeof(f));                           // where
    rptFold(e.where, sizeof(e.where), f);
    ntField(p, g, sizeof(g));                           // mode
    ntField(p, f, sizeof(f));                           // tone
    snprintf(e.tone, sizeof(e.tone), "%.7s", f);
    ntField(p, f, sizeof(f));                           // callsign
    rptFold(e.call, sizeof(e.call), f);
    const char* nl = strchr(p, '\n');                   // (kalan sütunlar gösterilmez)
    p = nl;
    if (e.name[0] && e.days != 0) ntPendN++;
  }
  return ntPendN;
}

// Arka plan görevinde (ortak tampon kilidi altında)
static void ntRun() {
  int res = -1;
  if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr) {
    size_t len = 0;
    const int code = satDownload(NT_URL, len);
    if (code != HTTP_CODE_OK) res = code != 0 ? code : -1;
    else {
      if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
      tileBuf[len] = 0;
      res = ntParse((const char*)tileBuf) < 0 ? -2 : 0;
    }
  }
  ntPendHttp = res;
  Serial.printf("Cevrim listesi: %d, %d cevrim\n", res, res == 0 ? ntPendN : 0);
  ntReady = true;
}

static void ntRequest() {
  if (ntBusy || fetchTaskHandle == nullptr) return;
  ntTriedUnix = (uint32_t)time(nullptr);
  ntBusy = true;
  ntJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Çevrimin sıradaki oturumu: 1 şu an sürüyor (secs = bitişine kalan), 0 gelecek (secs = başlamasına kalan).
// startLocal: o oturumun başlangıcı, Türkiye saatiyle (unix + 3 saat)
static int ntState(int idx, uint32_t unix, uint32_t& secs, uint32_t& startLocal) {
  const NtEvt& e = ntEvt[idx];
  const uint32_t local = unix + NT_TZ_S;
  const uint32_t day0 = local - local % 86400UL;
  const int wd = (int)((local / 86400UL + 3UL) % 7UL);  // 0 = Pazartesi
  for (int d = -1; d <= 7; d++) {
    const int w = ((wd + d) % 7 + 7) % 7;
    if (!(e.days & (1 << w))) continue;
    const uint32_t st = day0 + (uint32_t)((long)d * 86400L) + (uint32_t)(e.startMin < 0 ? 0 : e.startMin) * 60UL;
    const uint32_t en = st + (uint32_t)e.durMin * 60UL;
    if (local >= en) continue;
    startLocal = st;
    if (local >= st) { secs = en - local; return 1; }
    secs = st - local;
    return 0;
  }
  secs = 0;
  startLocal = 0;
  return -1;
}

static void ntBuild(uint32_t unix) {
  uint32_t key[NT_MAX];
  ntShownN = 0;
  for (int i = 0; i < ntN; i++) {
    uint32_t secs, st;
    const int s = ntState(i, unix, secs, st);
    if (s < 0) continue;
    const uint32_t k = s == 1 ? secs : 0x40000000UL + secs;
    int at = ntShownN++;
    while (at > 0 && key[at - 1] > k) {
      key[at] = key[at - 1];
      ntShown[at] = ntShown[at - 1];
      at--;
    }
    key[at] = k;
    ntShown[at] = i;
  }
}

static int ntPages() {
  return ntShownN <= CT_ROWS ? 1 : (ntShownN + CT_ROWS - 1) / CT_ROWS;
}

static void drawNetsBody() {
  static const char* const WD = "MonTueWedThuFriSatSun";
  char buf[112], a[24];
  const uint32_t unix = (uint32_t)time(nullptr);
  ctDrawMs = millis();
  ntBuild(unix);
  if (ctPage >= ntPages()) ctPage = 0;
  lcd.fillRect(15, 86, 450, 312, TFT_BLACK);
  for (int r = 0; r < CT_ROWS; r++) {
    const int k = ctPage * CT_ROWS + r;
    if (k >= ntShownN) break;
    const NtEvt& e = ntEvt[ntShown[k]];
    uint32_t secs, st;
    const int s = ntState(ntShown[k], unix, secs, st);
    const int y = CT_Y0 + r * CT_DY;
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(s == 1 ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.36s", e.name);
    lcd.drawString(buf, 20, y);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    const int wd = (int)((st / 86400UL + 3UL) % 7UL);
    if (e.startMin < 0) snprintf(buf, sizeof(buf), tr("%.3s all day  %s"), WD + wd * 3, e.where);
    else snprintf(buf, sizeof(buf), "%.3s %02d:%02d %umin  %s", WD + wd * 3, e.startMin / 60, e.startMin % 60, (unsigned)e.durMin, e.where);
    if (e.tone[0]) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), " T%s", e.tone);
    if (e.call[0]) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "  %s", e.call);
    buf[55] = 0;
    lcd.drawString(buf, 20, y + 20);
    ctSpan(secs, a, sizeof(a));
    if (s == 1) snprintf(buf, sizeof(buf), tr("NOW, %s left"), a);
    else        snprintf(buf, sizeof(buf), "in %s", a);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(s == 1 ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
    lcd.drawString(buf, 460, y + 20);
    lcd.drawFastHLine(20, y + 36, 440, greenDim);
  }
  if (ntShownN == 0) {
    if (ntBusy)                  uiCenterText(tr("downloading..."), 200, green);
    else if (ntHttp != 0)        uiCenterText(tr("could not be downloaded"), 200, green);
    else                         uiCenterText(tr("no list yet"), 200, green);
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  uint16_t color = green;
  if (ntBusy) snprintf(buf, sizeof(buf), tr("downloading..."));
  else if (ntHttp != 0 && ntTriedUnix != 0) {
    snprintf(buf, sizeof(buf), tr("download failed (%d)%s"), ntHttp, ntFetchedUnix ? tr("; showing the last list") : "");
    color = TFT_YELLOW;
  } else if (ntFetchedUnix != 0) snprintf(buf, sizeof(buf), tr("%d nets; times are Turkey time; check with the organiser before you call"), ntShownN);
  else buf[0] = 0;
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 386);
}

// Şu an süren (bütün gün olmayan) çevrim var mı
static bool ntRunningNow() {
  const uint32_t unix = (uint32_t)time(nullptr);
  for (int i = 0; i < ntN; i++) {
    uint32_t secs, st;
    if (ntEvt[i].startMin >= 0 && ntState(i, unix, secs, st) == 1) return true;
  }
  return false;
}

// ---------- Türkçe yayınlar (kısa dalga) ----------
static int swHm(const char* f) {
  if (!(f[0] >= '0' && f[0] <= '2' && f[1] >= '0' && f[1] <= '9' && f[2] == ':' && f[3] >= '0' && f[3] <= '5' && f[4] >= '0' && f[4] <= '9')) return -1;
  const int v = ((f[0] - '0') * 10 + (f[1] - '0')) * 60 + (f[3] - '0') * 10 + (f[4] - '0');
  return v <= 1440 ? v % 1440 : -1;
}

// "2026-10-25" -> o günün başı (UTC), 0: geçersiz
static uint32_t swDate(const char* f) {
  int y, m, d;
  if (sscanf(f, "%d-%d-%d", &y, &m, &d) != 3 || y < 2020 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
  return (uint32_t)(ctDays(y, m, d) * 86400L);
}

static int swParse(const char* text) {
  swPendN = 0;
  if (!ctMem()) return -1;
  if (strncmp(text, "station,language,khz,start,end,tz,", 34) != 0) return -1;
  const char* p = strchr(text, '\n');
  char f[96], g[96];
  while (p != nullptr && swPendN < SW_MAX) {
    while (*p == '\n' || *p == '\r') p++;
    if (!*p) break;
    SwEvt& e = swPend[swPendN];
    memset(&e, 0, sizeof(e));
    ntField(p, f, sizeof(f));                           // station
    rptFold(e.name, sizeof(e.name), f);
    ntField(p, f, sizeof(f));                           // language
    ntField(p, f, sizeof(f));                           // khz
    const int khz = atoi(f);
    ntField(p, f, sizeof(f));                           // start
    ntField(p, g, sizeof(g));                           // end
    int a = swHm(f), b = swHm(g);
    ntField(p, f, sizeof(f));                           // tz
    if (!strcmp(f, "TR") && a >= 0 && b >= 0) {         // Türkiye saati -> UTC
      a = (a + 1440 - 180) % 1440;
      b = (b + 1440 - 180) % 1440;
    }
    ntField(p, f, sizeof(f));                           // target
    rptFold(e.target, sizeof(e.target), f);
    ntField(p, f, sizeof(f));                           // site
    ntField(p, f, sizeof(f));                           // season_from
    e.from = swDate(f);
    ntField(p, f, sizeof(f));                           // season_to
    e.to = swDate(f);
    if (e.to != 0) e.to += 86400UL;                     // (son gün dahil)
    const char* nl = strchr(p, '\n');
    p = nl;
    if (!e.name[0] || khz < 150 || khz > 30000 || a < 0 || b < 0) continue;
    e.khz = (uint16_t)khz;
    e.startMin = (int16_t)a;
    e.endMin = (int16_t)b;
    swPendN++;
  }
  return swPendN;
}

static void swRun() {
  int res = -1;
  if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr) {
    size_t len = 0;
    const int code = satDownload(SW_URL, len);
    if (code != HTTP_CODE_OK) res = code != 0 ? code : -1;
    else {
      if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
      tileBuf[len] = 0;
      res = swParse((const char*)tileBuf) < 0 ? -2 : 0;
    }
  }
  swPendHttp = res;
  Serial.printf("Yayin cizelgesi: %d, %d yayin\n", res, res == 0 ? swPendN : 0);
  swReady = true;
}

static void swRequest() {
  if (swBusy || fetchTaskHandle == nullptr) return;
  swTriedUnix = (uint32_t)time(nullptr);
  swBusy = true;
  swJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// 1: şu an yayında (secs = bitişine kalan), 0: sırada (secs = başlamasına kalan)
static int swState(int idx, uint32_t unix, uint32_t& secs) {
  const SwEvt& e = swEvt[idx];
  const int32_t now = (int32_t)(unix % 86400UL);
  const int32_t st = (int32_t)e.startMin * 60, en = (int32_t)e.endMin * 60;
  const bool on = st < en ? (now >= st && now < en) : (now >= st || now < en);  // (gece yarısını aşan yayın)
  if (on) {
    secs = (uint32_t)((en - now + 86400) % 86400);
    if (secs == 0) secs = 86400;
    return 1;
  }
  secs = (uint32_t)((st - now + 86400) % 86400);
  return 0;
}

// Satırın dönemi geçerli mi (0 = tarih yazılmamış: geçerli sayılır)
static bool swInSeason(int idx, uint32_t unix) {
  return (swEvt[idx].from == 0 || unix >= swEvt[idx].from) && (swEvt[idx].to == 0 || unix < swEvt[idx].to);
}

static void swBuild(uint32_t unix) {
  uint32_t key[SW_MAX];
  swShownN = 0;
  for (int i = 0; i < swN; i++) {
    uint32_t secs;
    const int s = swState(i, unix, secs);
    const uint32_t k = s == 1 ? secs : 0x40000000UL + secs;
    int at = swShownN++;
    while (at > 0 && key[at - 1] > k) {
      key[at] = key[at - 1];
      swShown[at] = swShown[at - 1];
      at--;
    }
    key[at] = k;
    swShown[at] = i;
  }
}

static int swPages() {
  return swShownN <= CT_ROWS ? 1 : (swShownN + CT_ROWS - 1) / CT_ROWS;
}

// Yayın bandının metre adı (0: bilinen bir yayın bandı değil)
static int swMetres(int khz) {
  static const uint16_t LO[12] = {2300, 3200, 3900, 4750, 5900, 7200, 9400, 11600, 13570, 15100, 17480, 21450};
  static const uint16_t HI[12] = {2495, 3400, 4000, 5060, 6200, 7450, 9900, 12100, 13870, 15800, 17900, 21850};
  static const uint8_t  M[12]  = {120, 90, 75, 60, 49, 41, 31, 25, 22, 19, 16, 13};
  for (int i = 0; i < 12; i++) {
    if (khz >= LO[i] && khz <= HI[i]) return M[i];
  }
  return 0;
}

static void drawSwlBody() {
  char buf[112], a[24];
  const uint32_t unix = (uint32_t)time(nullptr);
  ctDrawMs = millis();
  swBuild(unix);
  if (ctPage >= swPages()) ctPage = 0;
  lcd.fillRect(15, 86, 450, 312, TFT_BLACK);
  bool expired = false;
  for (int i = 0; i < swN; i++) if (!swInSeason(i, unix)) expired = true;
  for (int r = 0; r < CT_ROWS; r++) {
    const int k = ctPage * CT_ROWS + r;
    if (k >= swShownN) break;
    const SwEvt& e = swEvt[swShown[k]];
    uint32_t secs;
    const int s = swState(swShown[k], unix, secs);
    const bool good = swInSeason(swShown[k], unix);
    const int y = CT_Y0 + r * CT_DY;
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(!good ? greenDim : s == 1 ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%5u kHz %.25s", (unsigned)e.khz, e.name);
    buf[36] = 0;
    lcd.drawString(buf, 20, y);
    lcd.setTextSize(1);
    lcd.setTextColor(good ? green : greenDim, TFT_BLACK);
    const int m = swMetres(e.khz);
    const int ls = (e.startMin + 180) % 1440, le = (e.endMin + 180) % 1440;
    snprintf(buf, sizeof(buf), "%02d:%02d-%02d:%02d UTC (%02d:%02d-%02d:%02d TR)", e.startMin / 60, e.startMin % 60, e.endMin / 60, e.endMin % 60, ls / 60, ls % 60, le / 60, le % 60);
    if (m) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), " %dm", m);
    snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), " to %.18s", e.target);
    buf[52] = 0;                                        // (sağdaki durum yazısına değmesin)
    lcd.drawString(buf, 20, y + 20);
    ctSpan(secs, a, sizeof(a));
    if (!good)       snprintf(buf, sizeof(buf), tr("old season"));
    else if (s == 1) snprintf(buf, sizeof(buf), tr("ON AIR, %s left"), a);
    else             snprintf(buf, sizeof(buf), "in %s", a);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(!good ? greenDim : s == 1 ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
    lcd.drawString(buf, 460, y + 20);
    lcd.drawFastHLine(20, y + 36, 440, greenDim);
  }
  if (swShownN == 0) {
    if (swBusy)                  uiCenterText(tr("downloading..."), 200, green);
    else if (swHttp != 0)        uiCenterText(tr("could not be downloaded"), 200, green);
    else                         uiCenterText(tr("no list yet"), 200, green);
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  uint16_t color = green;
  if (swBusy) snprintf(buf, sizeof(buf), tr("downloading..."));
  else if (swHttp != 0 && swTriedUnix != 0) {
    snprintf(buf, sizeof(buf), tr("download failed (%d)%s"), swHttp, swFetchedUnix ? tr("; showing the last list") : "");
    color = TFT_YELLOW;
  } else if (expired) {
    snprintf(buf, sizeof(buf), tr("the schedule season has changed: rows marked old may be wrong"));
    color = TFT_YELLOW;
  } else if (swFetchedUnix != 0) snprintf(buf, sizeof(buf), tr("%d broadcasts; schedules change at the end of March and October"), swShownN);
  else buf[0] = 0;
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 386);
}

// Saat ekranındaki şerit için hatırlatma (62_gunun_bilgisi.ino): süren çevrim > bir saat içinde başlayacak çevrim >
// süren yarışma > 24 saat içinde başlayacak yarışma. Yalnızca eldeki listelerden; false: hatırlatılacak bir şey yok
static bool ctReminder(char* out, size_t n) {
  const uint32_t unix = (uint32_t)time(nullptr);
  char a[24];
  int best = -1, bestState = -1;
  uint32_t bestSecs = 0, secs, st;
  for (int i = 0; i < ntN; i++) {
    if (ntEvt[i].startMin < 0) continue;                // (bütün gün süren çevrimler hatırlatılmaz)
    const int s = ntState(i, unix, secs, st);
    if (s < 0 || (s == 0 && secs > 3600UL)) continue;
    if (best < 0 || s > bestState || (s == bestState && secs < bestSecs)) { best = i; bestState = s; bestSecs = secs; }
  }
  if (best >= 0) {
    ctSpan(bestSecs, a, sizeof(a));
    if (bestState == 1) snprintf(out, n, tr("NET NOW: %.30s, %.22s (%s left)"), ntEvt[best].name, ntEvt[best].where, a);
    else                snprintf(out, n, tr("NET in %s: %.30s, %.22s"), a, ntEvt[best].name, ntEvt[best].where);
    return true;
  }
  int w;
  for (int i = 0; i < ctN; i++) {
    const int s = ctState(i, unix, secs, w);
    if (s < 0) continue;
    const uint32_t left = secs > unix ? secs - unix : 0;
    if (s == 0 && left > 86400UL) continue;
    if (best < 0 || s > bestState || (s == bestState && left < bestSecs)) { best = i; bestState = s; bestSecs = left; }
  }
  if (best < 0) return false;
  ctSpan(bestSecs, a, sizeof(a));
  if (bestState == 1) snprintf(out, n, tr("CONTEST NOW: %.36s (%s left)"), ctEvt[best].name, a);
  else                snprintf(out, n, tr("CONTEST in %s: %.36s"), a, ctEvt[best].name);
  return true;
}

// ---------- sayfa ----------
static void drawContestBody() {
  char buf[96], a[24], b[24];
  const uint32_t unix = (uint32_t)time(nullptr);
  ctDrawMs = millis();
  ctBuild(unix);
  if (ctPage >= ctPages()) ctPage = 0;
  lcd.fillRect(15, 86, 450, 312, TFT_BLACK);
  for (int r = 0; r < CT_ROWS; r++) {
    const int k = ctPage * CT_ROWS + r;
    if (k >= ctShownN) break;
    const CtEvt& e = ctEvt[ctShown[k]];
    uint32_t until;
    int w = 0;
    const int s = ctState(ctShown[k], unix, until, w);
    const int y = CT_Y0 + r * CT_DY;
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(s == 1 ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.36s", e.name);
    lcd.drawString(buf, 20, y);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    ctStamp(e.st[w], a, sizeof(a));
    ctStamp(e.en[w], b, sizeof(b));
    if (e.n > 1) snprintf(buf, sizeof(buf), tr("%s - %s UTC (%d sessions)"), a, b, (int)e.n);
    else         snprintf(buf, sizeof(buf), "%s - %s UTC", a, b);
    lcd.drawString(buf, 20, y + 20);
    ctSpan(until > unix ? until - unix : 0, a, sizeof(a));
    if (s == 1) snprintf(buf, sizeof(buf), tr("NOW, %s left"), a);
    else        snprintf(buf, sizeof(buf), "in %s", a);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(s == 1 ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
    lcd.drawString(buf, 460, y + 20);
    lcd.drawFastHLine(20, y + 36, 440, greenDim);
  }
  lcd.setTextDatum(top_center);
  if (ctShownN == 0) {
    if (!CONTEST_RSS_ALLOWED)       uiCenterText(tr("the contest calendar is switched off in this build"), 200, green);
    else if (ctBusy)                uiCenterText(tr("downloading..."), 200, green);
    else if (ctFetchedUnix != 0)    uiCenterText(tr("no contests in the next days"), 200, green);
    else if (ctHttp != 0)           uiCenterText(tr("could not be downloaded"), 200, green);
    else                            uiCenterText(tr("no list yet"), 200, green);
  }
  // durum ve kaynak
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  uint16_t color = green;
  if (ctBusy) snprintf(buf, sizeof(buf), tr("downloading..."));
  else if (ctHttp != 0 && ctTriedUnix != 0) {
    snprintf(buf, sizeof(buf), tr("download failed (%d)%s"), ctHttp, ctFetchedUnix ? tr("; showing the last list") : "");
    color = TFT_YELLOW;
  } else if (ctFetchedUnix != 0 && unix >= ctFetchedUnix) {
    const uint32_t ago = unix - ctFetchedUnix;
    ctSpan(ago, a, sizeof(a));
    snprintf(buf, sizeof(buf), tr("%d contests, updated %s ago; times are UTC"), ctShownN, a);
  } else buf[0] = 0;
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 386);
}

static void drawContests() {
  uiTitle(tr("ON AIR"));
  { static const char* const TAB[3] = {"NETS", "CONTESTS", "SWL"};
    for (int t = 0; t < 3; t++) uiButton(CTT_X[t], CTT_Y, CTT_W, CTT_H, tr(TAB[t]), CTT_VIEW[t] == ctView); }
  lcd.setTextDatum(top_right);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  if (ctView != 2) lcd.drawString(ctView ? tr("compiled from ta73.com.tr") : tr("WA7BNM Contest Calendar"), 460, 30);
  lcd.drawString(ctView == 2 ? tr("from TRT's table: Code/yayinlar.csv") : ctView ? tr("list: Code/cevrimler.csv") : tr("www.contestcalendar.com"), 460, 42);
  if (ctView == 2) drawSwlBody();
  else if (ctView) drawNetsBody();
  else drawContestBody();
  char pg[16];
  snprintf(pg, sizeof(pg), tr("PAGE %d/%d"), ctPage + 1, ctView == 2 ? swPages() : ctView ? ntPages() : ctPages());
  uiButton(CTB_BACK_X, MB_Y, CTB_BACK_W, MB_H, tr("BACK"), false);
  uiButton(CTB_PAGE_X, MB_Y, CTB_PAGE_W, MB_H, pg, false);
  uiButton(CTB_UPD_X, MB_Y, CTB_UPD_W, MB_H, tr("UPDATE"), ctView == 2 ? swBusy : ctView ? ntBusy : ctBusy);
}

// HAM RADIO menüsündeki CONTESTS düğmesi (ana dosya bu sekmenin değişkenlerini göremez: işlevle açar)
static void contestOpen() {
  ctPage = 0;
  showScreen(SCR_HAM_CONTEST);
}

static void contestTap(int x, int y) {
  if (inRect(x, y, CTB_BACK_X, MB_Y, CTB_BACK_W, MB_H)) {
    showScreen(SCR_HAM);
    return;
  }
  for (int t = 0; t < 3; t++) {                          // sekmeler: NETS, CONTESTS, SWL
    if (!inRect(x, y, CTT_X[t], CTT_Y, CTT_W, CTT_H)) continue;
    if (ctView != CTT_VIEW[t]) { ctView = CTT_VIEW[t]; ctPage = 0; drawContests(); }
    return;
  }
  if (inRect(x, y, CTB_PAGE_X, MB_Y, CTB_PAGE_W, MB_H)) {
    ctPage = (ctPage + 1) % (ctView == 2 ? swPages() : ctView ? ntPages() : ctPages());
    drawContests();
    return;
  }
  if (inRect(x, y, CTB_UPD_X, MB_Y, CTB_UPD_W, MB_H)) {  // elle: en çok saatte bir (hatadan sonra 10 dakikada bir)
    const uint32_t unix = (uint32_t)time(nullptr);
    const uint32_t tried = ctView == 2 ? swTriedUnix : ctView ? ntTriedUnix : ctTriedUnix;
    const uint32_t gap = (ctView == 2 ? swHttp : ctView ? ntHttp : ctHttp) != 0 ? CT_RETRY_S : CT_MANUAL_S;
    if (tried == 0 || unix < tried || unix - tried >= gap) {
      if (ctView == 2) swRequest();
      else if (ctView) ntRequest();
      else ctRequest();
      drawContests();
    }
  }
}

// Ana döngüden
static void ctService(uint32_t now) {
  if (!ctMem()) return;
  if (ctReady) {
    ctReady = false;
    ctBusy = false;
    ctHttp = ctPendHttp;
    if (ctPendHttp == 0) {
      memcpy(ctEvt, ctPend, (sizeof(CtEvt) * CT_MAX));
      ctN = ctPendN;
      ctFetchedUnix = (uint32_t)time(nullptr);
    }
    if (screen == SCR_HAM_CONTEST) drawContests();
  }
  if (ntReady) {
    ntReady = false;
    ntBusy = false;
    ntHttp = ntPendHttp;
    if (ntPendHttp == 0) {
      memcpy(ntEvt, ntPend, (sizeof(NtEvt) * NT_MAX));
      ntN = ntPendN;
      ntFetchedUnix = (uint32_t)time(nullptr);
    }
    if (screen == SCR_HAM_CONTEST) drawContests();
  }
  if (swReady) {
    swReady = false;
    swBusy = false;
    swHttp = swPendHttp;
    if (swPendHttp == 0) {
      memcpy(swEvt, swPend, (sizeof(SwEvt) * SW_MAX));
      swN = swPendN;
      swFetchedUnix = (uint32_t)time(nullptr);
    }
    if (screen == SCR_HAM_CONTEST) drawContests();
  }
  if (screen != SCR_HAM_CONTEST) return;
  static uint32_t lastKickMs = 0;                       // görev başka işteyken iş bekliyorsa iki saniyede bir hatırlat
  if ((ctJob || ntJob || swJob) && fetchTaskHandle != nullptr && now - lastKickMs >= 2000UL) {
    lastKickMs = now;
    xTaskNotifyGive(fetchTaskHandle);
  }
  if (now - ctDrawMs >= 30000UL && !ctBusy && !ntBusy && !swBusy) {             // kalan süreler yenilensin
    if (ctView == 2) drawSwlBody();
    else if (ctView) drawNetsBody();
    else drawContestBody();
  }
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL || WiFi.status() != WL_CONNECTED) return;
  if (ctView == 2) {                                    // Türkçe yayınlar: kendi depomuzdaki dosya, 24 saatte bir
    const bool old = swFetchedUnix == 0 || unix - swFetchedUnix >= NT_PAGE_S;
    const uint32_t sgap = swHttp != 0 ? CT_RETRY_S : NT_PAGE_S;
    if (!swBusy && old && (swTriedUnix == 0 || unix < swTriedUnix || unix - swTriedUnix >= sgap)) {
      swRequest();
      if (swBusy) drawContests();
    }
    return;
  }
  if (ctView) {                                         // çevrimler: kendi depomuzdaki dosya, 24 saatte bir
    const bool old = ntFetchedUnix == 0 || unix - ntFetchedUnix >= NT_PAGE_S;
    const uint32_t ngap = ntHttp != 0 ? CT_RETRY_S : NT_PAGE_S;
    if (!ntBusy && old && (ntTriedUnix == 0 || unix < ntTriedUnix || unix - ntTriedUnix >= ngap)) {
      ntRequest();
      if (ntBusy) drawContests();
    }
    return;
  }
  if (ctBusy || !CONTEST_RSS_ALLOWED) return;
  const bool stale = ctFetchedUnix == 0 || unix - ctFetchedUnix >= CT_PAGE_S;
  const uint32_t gap = ctHttp != 0 ? CT_RETRY_S : CT_PAGE_S;
  if (stale && (ctTriedUnix == 0 || unix < ctTriedUnix || unix - ctTriedUnix >= gap)) {
    ctRequest();
    if (ctBusy) drawContests();
  }
}
