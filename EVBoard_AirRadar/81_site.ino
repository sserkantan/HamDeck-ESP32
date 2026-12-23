// =====================================================================================================
// MODÜL: site verisi (APRS SETTINGS > SITE DATA)                                          sürüm 5.62
// Projenin sitesindeki APRS toplayıcısından (hamdeck.serkantan.com.tr/hdapi, site/hdapi) üç şey alınır:
//
//   Harita   : APRS'e girince çevredeki istasyonlar (q=yakin). Kart istasyonları tek tek duymayı beklemez.
//   İz       : istasyon sayfasındaki TRAIL düğmesi, o istasyonun son 24 saatini haritada çizer (q=iz).
//   Duyanlar : MY PACKETS sayfasında bizi radyodan duyanlar ve en uzak doğrudan duyuş (q=duyan).
//
//   Ayar     : varsayılan KAPALI (kullanıcı kararı, 2026-12-22; NVS "sited"). Kapalıyken siteye hiçbir istek gitmez.
//   Giden    : harita için konum (iki ondalık, ~1 km) ve yarıçap; iz için bakılan istasyonun adı; duyanlar için kendi
//              çağrı işaretimiz. Şifre, giriş kodu gitmez.
//   Site yok : kısa zaman aşımı, artan aralıkla yeniden deneme, hata ekranı yok; canlı APRS-IS akışı etkilenmez. İlk
//              istek APRS-IS bağlandıktan sonra gider (indirme görevi bağlantıyı bekletmesin); APRS-IS 15 saniyede
//              bağlanamazsa yine de istenir.
//   Kural    : siteden gelen kayıt canlı paketin üstüne yazmaz, dolu tabloda canlı istasyonu atmaz, uyarı (arkadaş,
//              yaklaşma, acil durum) ve hava geçmişi üretmez. packets == 0: yalnızca siteden bilinen istasyon.
//
// Ana dosyayla bağlantısı: siteJob / siteRun (fetchTask), siteService (loop), siteDrawMap (drawAprsScreen), siteTrackOpen
// (SCR_STATION), siteRowValue (APRS SETTINGS); 73_aprs_ag.ino: siteHeardOpen, siteDrawHeard. İstek kalıbı: tek istek
// uçar, cevap ortak tampona (tileBuf) iner, çözülen kayıtlar PSRAM'de bekler, ana döngü alınca bırakılır.
// =====================================================================================================

static const char SITE_API[] = "https://hamdeck.serkantan.com.tr/hdapi/api.php";
enum { SQ_NONE = 0, SQ_NEAR, SQ_TRACK, SQ_HEARD };
const int      SITE_NEAR_MAX = 100, SITE_TRK_MAX = 300, SITE_HEARD_ROWS = 6, SITE_NAMES = 3;
const uint32_t SITE_NEAR_WAIT_MS = 15000;                 // APRS-IS bağlanamıyorsa haritayı bu kadar sonra yine de iste
const uint32_t SITE_VIEW_WAIT_MS = 4000;                  // yakınlaştırma bu kadar durunca iste
const uint32_t SITE_GAP_MS = 600000;                      // bu kadar süre APRS kapalı kaldıysa harita yeniden doldurulur
const uint32_t SITE_HEARD_MS = 300000;                    // duyanlar listesi en çok bu sıklıkta istenir
const float    SITE_MOVE_KM = 5.0f;                       // konum bu kadar değişirse harita yeniden doldurulur

struct SiteSt {                                           // haritaya eklenecek istasyon (çözülmüş)
  char     name[10], from[10], text[64];
  float    lat, lon, speedKmh;
  int      altM;
  int16_t  course;
  uint32_t ageS;
  char     symTable, symCode;
  bool     isObject;
};
struct SitePt { uint32_t unix; float lat, lon; };         // izin bir noktası
struct SiteHr { char gate[10], me[10]; uint32_t unix, n; int km; bool direct; };   // km -1: bilinmiyor
struct SiteHeard { SiteHr row[SITE_HEARD_ROWS], far; int n; bool hasFar, hasDirect; };

// İstek (ana döngü yazar, siteBusy iken görev okur)
static int      siteKind = SQ_NONE;
static float    siteReqLat = 0, siteReqLon = 0;
static int      siteReqKm = 0, siteReqNames = 0, siteReqAgeS = 3600;
static char     siteReqName[SITE_NAMES][10];
static volatile bool siteBusy = false, siteReady = false;
// Sonuç (görev yazar, siteReady'den sonra ana döngü okur)
static int      sitePendCode = 0, sitePendN = 0;
static SiteSt*  sitePendSt = nullptr;
static SitePt*  sitePendPt = nullptr;
static SiteHeard* sitePendHr = nullptr;

static uint8_t  siteFails = 0;                            // art arda başarısız istek
static uint32_t siteNextMs = 0, siteHoldMs = 0;           // haritanın sonraki denemesi; 429'dan sonra her istek için bekleme
static bool     siteHeld = false;
static bool     siteNearOk = false, siteWasOn = false;
static uint32_t siteEnterMs = 0, siteOnMs = 0, siteViewMs = 0;
static int      siteViewKm = 0, siteNearKm = 0;
static double   siteNearLat = 0, siteNearLon = 0;
static bool     siteWantTrack = false, siteWantHeard = false;
static char     siteTrkName[10] = "";                     // haritada izi gösterilen istasyon
static double   siteTrkLat = 0, siteTrkLon = 0;
static SitePt*  siteTrk = nullptr;                        // PSRAM; iz kapanınca bırakılır
static int      siteTrkN = 0;
static SiteHeard* siteHeard = nullptr;                    // PSRAM; ilk cevapta ayrılır
static uint32_t siteHeardMs = 0;
static bool     siteHeardOk = false, siteHeardBad = false;

// ---------- Görevde (çekirdek 0) ----------
// Tek deneme, kısa zaman aşımı: site yavaşsa öteki indirmeler ve APRS bağlantısı beklemesin
static int siteGet(const char* url, size_t& len) {
  len = 0;
  WiFiClientSecure client;
  client.setInsecure();
  client.setHandshakeTimeout(5);
  HTTPClient http;
  http.setConnectTimeout(4000);
  http.setTimeout(4000);
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(USER_AGENT);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    MemStream ms;
    ms.data = tileBuf;
    ms.cap  = TILE_BUF_SIZE;
    const int written = http.writeToStream(&ms);
    if (ms.overflow || written <= 0) code = -3;
    else                             len = ms.len;
  }
  http.end();
  return code;
}

// Adı adrese yazar: harf, rakam ve - . _ dışındakiler %XX olur
static void siteEncode(const char* s, char* out, size_t cap) {
  size_t n = 0;
  for (; *s && n + 4 < cap; s++) {
    const unsigned char c = (unsigned char)*s;
    if (isalnum(c) || c == '-' || c == '.' || c == '_') out[n++] = (char)c;
    else n += snprintf(out + n, cap - n, "%%%02X", c);
  }
  out[n] = 0;
}

static bool siteGoodPos(double la, double lo) {
  return la >= -90 && la <= 90 && lo >= -180 && lo <= 180 && !(la == 0 && lo == 0);
}

static void siteRunNear(size_t len) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(65536);
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len) || !doc["ist"].is<JsonArray>()) { sitePendCode = -2; return; }
  sitePendSt = (SiteSt*)ps_malloc(sizeof(SiteSt) * SITE_NEAR_MAX);
  if (sitePendSt == nullptr) { sitePendCode = -4; return; }
  for (JsonObject o : doc["ist"].as<JsonArray>()) {
    if (sitePendN >= SITE_NEAR_MAX) break;
    const char* name = o["ad"] | "";
    const char* tab = o["tab"] | "";
    const char* sym = o["sim"] | "";
    const double la = o["lat"] | 0.0, lo = o["lon"] | 0.0;
    const long age = o["once_s"] | -1L;
    if (!name[0] || strlen(name) > 9 || !siteGoodPos(la, lo) || age < 0) continue;
    SiteSt& s = sitePendSt[sitePendN++];
    memset(&s, 0, sizeof(SiteSt));
    snprintf(s.name, sizeof(s.name), "%s", name);
    snprintf(s.from, sizeof(s.from), "%.9s", (const char*)(o["sahip"] | ""));
    snprintf(s.text, sizeof(s.text), "%.63s", (const char*)(o["yazi"] | ""));
    s.lat = (float)la;
    s.lon = (float)lo;
    s.symTable = tab[0] > 32 && tab[0] < 127 ? tab[0] : '/';
    s.symCode  = sym[0] > 32 && sym[0] < 127 ? sym[0] : '.';
    s.course   = (int16_t)(o["yon"] | -1);
    s.speedKmh = o["hiz"] | -1.0f;
    s.altM     = o["irt"] | (int)NO_VALUE;
    s.isObject = (o["nesne"] | 0) != 0;
    s.ageS     = (uint32_t)age;
  }
}

static void siteRunTrack(size_t len) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(32768);
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len) || !doc["nokta"].is<JsonArray>()) { sitePendCode = -2; return; }
  JsonArray a = doc["nokta"].as<JsonArray>();
  if (a.size() == 0) return;                              // site bu istasyonun izini bilmiyor
  sitePendPt = (SitePt*)ps_malloc(sizeof(SitePt) * SITE_TRK_MAX);
  if (sitePendPt == nullptr) { sitePendCode = -4; return; }
  for (JsonArray p : a) {
    if (sitePendN >= SITE_TRK_MAX) break;
    const double la = p[1] | 0.0, lo = p[2] | 0.0;
    if (!siteGoodPos(la, lo)) continue;
    SitePt& q = sitePendPt[sitePendN++];
    q.unix = p[0] | 0UL;
    q.lat = (float)la;
    q.lon = (float)lo;
  }
}

// Bir adımızı duyanlar sonuca eklenir: en yeni SITE_HEARD_ROWS satır ve hepsinin içindeki en uzak doğrudan duyuş
static void siteRunHeard(size_t len, const char* me) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(32768);
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len) || !doc["duyan"].is<JsonArray>()) { sitePendCode = -2; return; }
  const uint32_t unix = (uint32_t)time(nullptr);
  SiteHeard& h = *sitePendHr;
  for (JsonObject o : doc["duyan"].as<JsonArray>()) {
    const char* gate = o["duyan"] | "";
    const long age = o["son_once_s"] | -1L;
    if (!gate[0] || strlen(gate) > 9 || age < 0) continue;
    SiteHr r;
    memset(&r, 0, sizeof(r));
    snprintf(r.gate, sizeof(r.gate), "%s", gate);
    snprintf(r.me, sizeof(r.me), "%s", me);
    r.direct = strcmp(o["tur"] | "", "D") == 0;
    r.n = o["n"] | 0UL;
    r.km = o["km"].is<float>() ? (int)lroundf(o["km"].as<float>()) : -1;
    r.unix = unix > (uint32_t)age ? unix - (uint32_t)age : 0;
    if (r.direct) h.hasDirect = true;
    if (r.direct && r.km >= 0 && (!h.hasFar || r.km > h.far.km)) { h.far = r; h.hasFar = true; }
    int at;
    if (h.n < SITE_HEARD_ROWS) at = h.n++;
    else if (r.unix > h.row[SITE_HEARD_ROWS - 1].unix) at = SITE_HEARD_ROWS - 1;
    else continue;
    while (at > 0 && h.row[at - 1].unix < r.unix) { h.row[at] = h.row[at - 1]; at--; }
    h.row[at] = r;
  }
}

static void siteRun() {
  char url[200], name[32];
  size_t len = 0;
  sitePendN = 0;
  sitePendCode = -1;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { siteReady = true; return; }
  const uint32_t t0 = millis();
  if (siteKind == SQ_NEAR) {
    snprintf(url, sizeof(url), "%s?q=yakin&lat=%.2f&lon=%.2f&km=%d&yas=%d&max=%d", SITE_API, siteReqLat, siteReqLon, siteReqKm, siteReqAgeS, SITE_NEAR_MAX);
    sitePendCode = siteGet(url, len);
    if (sitePendCode == HTTP_CODE_OK) siteRunNear(len);
  } else if (siteKind == SQ_TRACK) {
    siteEncode(siteReqName[0], name, sizeof(name));
    snprintf(url, sizeof(url), "%s?q=iz&ad=%s&saat=24", SITE_API, name);
    sitePendCode = siteGet(url, len);
    if (sitePendCode == 400) sitePendCode = HTTP_CODE_OK; // sitenin kabul etmediği nesne adı: izi yok
    else if (sitePendCode == HTTP_CODE_OK) siteRunTrack(len);
  } else {
    sitePendHr = (SiteHeard*)ps_malloc(sizeof(SiteHeard));
    if (sitePendHr == nullptr) sitePendCode = -4;
    else {
      memset(sitePendHr, 0, sizeof(SiteHeard));
      for (int k = 0; k < siteReqNames; k++) {
        siteEncode(siteReqName[k], name, sizeof(name));
        snprintf(url, sizeof(url), "%s?q=duyan&ad=%s&saat=168", SITE_API, name);
        sitePendCode = siteGet(url, len);
        if (sitePendCode == HTTP_CODE_OK) siteRunHeard(len, siteReqName[k]);
        if (sitePendCode != HTTP_CODE_OK) break;
      }
      sitePendN = sitePendHr->n;
    }
  }
  Serial.printf("Site: %s, sonuc %d, %u bayt, %d kayit, %lu ms\n", siteKind == SQ_NEAR ? "yakin" : siteKind == SQ_TRACK ? "iz" : "duyan",
                sitePendCode, (unsigned)len, sitePendN, (unsigned long)(millis() - t0));
  siteReady = true;
}

// ---------- Ana döngüde ----------
// Bekleyen istasyonları tabloya işler. Dönüş: eklenen ya da yenilenen sayısı
static int siteApplyNear(uint32_t now) {
  int used = 0;
  for (int k = 0; k < sitePendN; k++) {
    const SiteSt& s = sitePendSt[k];
    int i = aprsFindStation(s.name);
    if (i >= 0) {                                         // biliniyor: yalnızca site belirgin biçimde daha yeniyse yenile
      if ((uint32_t)(now - stations[i].heardMs) / 1000 < s.ageS + 60) continue;
    } else {
      if (stationCount >= MAX_STATIONS) continue;         // dolu tabloda canlı istasyon atılmaz
      i = aprsNewStation(stationCount++, s.name);
    }
    AprsStation& st = stations[i];
    aprsPlaceStation(i, s.lat, s.lon);
    snprintf(st.from, sizeof(st.from), "%s", s.from);
    st.symTable = s.symTable;
    st.symCode  = s.symCode;
    st.course   = s.course;
    st.speedKmh = s.speedKmh;
    st.altM     = s.altM;
    st.isObject = s.isObject;
    st.emergency = false;
    aprsSetText(s.text);
    if (aprsP.text[0]) snprintf(st.comment, sizeof(st.comment), "%.47s", aprsP.text);
    st.heardMs = now - s.ageS * 1000UL;
    used++;
  }
  return used;
}

static void siteTrackFree() {
  if (siteTrk) free(siteTrk);
  siteTrk = nullptr;
  siteTrkN = 0;
  siteTrkName[0] = 0;
  siteWantTrack = false;
}

// harita hâlâ izi istenen istasyonu mu ortalıyor
static bool siteTrackShown() {
  return siteTrkName[0] && appMode == MODE_APRS && mapPeek && mapPeekLat == siteTrkLat && mapPeekLon == siteTrkLon;
}

// Haritadaki halkanın altındaki yazı
static void siteTrackNote() {
  if (siteWantTrack)     snprintf(mapPeekName, sizeof(mapPeekName), "%s ...", siteTrkName);
  else if (siteTrkN < 0) snprintf(mapPeekName, sizeof(mapPeekName), tr("%s no answer"), siteTrkName);
  else if (siteTrkN == 0) snprintf(mapPeekName, sizeof(mapPeekName), tr("%s no trail"), siteTrkName);
  else {
    const uint32_t span = siteTrk[siteTrkN - 1].unix > siteTrk[0].unix ? siteTrk[siteTrkN - 1].unix - siteTrk[0].unix : 0;
    snprintf(mapPeekName, sizeof(mapPeekName), tr("%s %d pts %dh"), siteTrkName, siteTrkN, (int)((span + 1800) / 3600));
  }
}

// İstasyon sayfasındaki TRAIL: harita istasyonu ortalar, iz gelince çizilir
static void siteTrackOpen() {
  siteTrackFree();
  snprintf(siteTrkName, sizeof(siteTrkName), "%s", selStation.name);
  siteTrkLat = mapPeekLat = selStation.lat;
  siteTrkLon = mapPeekLon = selStation.lon;
  siteWantTrack = true;
  siteTrackNote();
  mapPeekNext = true;
  setMode(MODE_APRS);
}

static void siteDrawMap() {
  if (siteTrkN <= 0 || siteTrk == nullptr || !siteTrackShown()) return;
  const uint16_t c = uiRgb(255, 90, 255);
  const double world = 256.0 * (double)(1L << mapZoom);
  int px = 0, py = 0;
  bool have = false;
  for (int i = 0; i < siteTrkN; i++) {
    double dx = mapWorldX(siteTrk[i].lon, mapZoom) - (double)mapOriginX;
    if (dx < -world * 0.5) dx += world; else if (dx > world * 0.5) dx -= world;
    const double dy = mapWorldY(siteTrk[i].lat, mapZoom) - (double)mapOriginY;
    if (fabs(dx) > 4000 || fabs(dy) > 4000) { have = false; continue; }
    const int x = (int)lround(dx), y = (int)lround(dy);
    if (have) {
      aprsFrame.drawLine(px, py, x, y, c);
      if (abs(x - px) >= abs(y - py)) aprsFrame.drawLine(px, py + 1, x, y + 1, c);
      else                            aprsFrame.drawLine(px + 1, py, x + 1, y, c);
    }
    aprsFrame.fillRect(x - 1, y - 1, 4, 4, c);
    px = x; py = y; have = true;
  }
}

// APRS SETTINGS satırının değeri
static const char* siteRowValue() {
  return !siteData ? tr("OFF") : siteFails ? tr("ON, no answer") : tr("ON");
}

// MY PACKETS açıldı: bizi duyanları iste (en çok 5 dakikada bir)
static void siteHeardOpen() {
  if (!siteData || siteWantHeard) return;
  if (siteHeardOk && !siteHeardBad && millis() - siteHeardMs < SITE_HEARD_MS) return;
  siteWantHeard = true;
}

// Sorulacak adlar: çağrı işaretimiz ve tabloda görülen öteki SSID'lerimiz (site yalnızca tam adı bilir)
static void siteHeardNames() {
  char mine[10], b[10];
  siteReqNames = 0;
  axBase(cfgCall, mine, sizeof(mine));
  if (strlen(mine) < 4) return;
  snprintf(siteReqName[siteReqNames++], 10, "%.9s", cfgCall);
  for (int i = 0; i < stationCount && siteReqNames < SITE_NAMES; i++) {
    if (stations[i].isObject || strcasecmp(stations[i].name, cfgCall) == 0) continue;
    axBase(stations[i].name, b, sizeof(b));
    if (strcmp(b, mine) == 0) snprintf(siteReqName[siteReqNames++], 10, "%s", stations[i].name);
  }
}

// MY PACKETS sayfasının üst bölümü. Dönüş: altındaki yol listesinin başlayacağı y
static int siteDrawHeard() {
  char buf[96], a[12], d[12];
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  const bool any = siteHeard != nullptr && siteHeardOk;
  if (any && siteHeard->hasFar) {
    fmtDistance(d, sizeof(d), siteHeard->far.km);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("FARTHEST: %s %s"), siteHeard->far.gate, d);
  } else {
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s", siteWantHeard || (siteBusy && siteKind == SQ_HEARD) ? tr("ASKING THE SITE...") : siteHeardBad ? tr("THE SITE DID NOT ANSWER")
                                   : !any ? tr("ASKING THE SITE...") : siteHeard->hasDirect ? tr("HEARD, DISTANCE UNKNOWN") : siteHeard->n ? tr("NOT HEARD DIRECTLY") : tr("NOT HEARD BY RADIO"));
  }
  lcd.drawString(buf, 20, 48);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("who heard your radio packets, last 7 days (hamdeck.serkantan.com.tr)"), 20, 70);
  if (any) {
    for (int r = 0; r < siteHeard->n; r++) {
      const SiteHr& h = siteHeard->row[r];
      if (h.km >= 0) fmtDistance(d, sizeof(d), h.km); else snprintf(d, sizeof(d), "-");
      axFmtAge(h.unix, a, sizeof(a));
      lcd.setTextColor(h.direct ? (uint16_t)TFT_WHITE : green, TFT_BLACK);
      snprintf(buf, sizeof(buf), "%-9s  %s  %7s  %5lux  %6s  %s", h.gate, h.direct ? tr("direct   ") : tr("via relay"), d, (unsigned long)h.n, a, h.me);
      lcd.drawString(buf, 20, 86 + r * 15);
    }
  }
  lcd.drawFastHLine(15, 180, 450, greenDark);
  return 186;
}

// ayar değişti: eldeki her şey geçersiz
static void siteReset() {
  if (siteTrackShown()) snprintf(mapPeekName, sizeof(mapPeekName), "%s", siteTrkName);
  siteTrackFree();
  if (siteHeard) free(siteHeard);
  siteHeard = nullptr;
  siteHeardOk = siteHeardBad = siteWantHeard = false;
  siteNearOk = siteWasOn = siteHeld = false;
  siteFails = 0;
  siteNextMs = millis();
}

static void siteDone(uint32_t now) {
  const bool ok = sitePendCode == HTTP_CODE_OK;
  if (siteData) {
    if (ok) siteFails = 0;
    else {
      if (siteFails < 250) siteFails++;
      siteNextMs = now + (siteFails == 1 ? 60000UL : siteFails == 2 ? 300000UL : 1800000UL);
      if (sitePendCode == 429) { siteHeld = true; siteHoldMs = now + 120000UL; }
    }
    if (siteKind == SQ_NEAR && ok) {
      siteNearOk = true;
      siteNearKm = siteReqKm;
      siteNearLat = siteReqLat;
      siteNearLon = siteReqLon;
      const int used = siteApplyNear(now);
      if (used) aprsDirty = true;
      Serial.printf("Site: haritaya %d istasyon islendi (tabloda %d)\n", used, stationCount);
    } else if (siteKind == SQ_TRACK && strcmp(siteReqName[0], siteTrkName) == 0) {
      siteWantTrack = false;
      siteTrkN = ok ? sitePendN : -1;
      siteTrk = sitePendPt;
      sitePendPt = nullptr;
      if (siteTrackShown()) { siteTrackNote(); aprsDirty = true; }
    } else if (siteKind == SQ_HEARD) {
      siteHeardMs = now;
      siteHeardBad = !ok;
      if (ok) {
        if (siteHeard) free(siteHeard);
        siteHeard = sitePendHr;
        sitePendHr = nullptr;
        siteHeardOk = true;
      }
      siteWantHeard = false;
      siteHeardRedraw();
    }
  }
  if (sitePendSt) free(sitePendSt);
  if (sitePendPt) free(sitePendPt);
  if (sitePendHr) free(sitePendHr);
  sitePendSt = nullptr;
  sitePendPt = nullptr;
  sitePendHr = nullptr;
}

static void siteLaunch(int kind) {
  siteKind = kind;
  siteBusy = true;
  siteJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

static void siteService(uint32_t now) {
  if (siteReady) {
    siteReady = false;
    siteBusy = false;
    siteDone(now);
  }
  if (!siteData) return;
  if (siteTrkName[0] && !siteTrackShown()) siteTrackFree();       // haritada başka yere dönüldü ya da APRS'ten çıkıldı
  if (siteBusy) {                                                 // ortak tampon doluyken bekleyen iş: görevi yeniden uyandır
    if (siteJob && !rptReady && !tileInUse) xTaskNotifyGive(fetchTaskHandle);
    return;
  }
  const bool wifi = WiFi.status() == WL_CONNECTED && !wifiSetupActive && fetchTaskHandle != nullptr;
  if (siteHeld && (int32_t)(now - siteHoldMs) >= 0) siteHeld = false;
  if (siteWantTrack || siteWantHeard) {
    if (!wifi || siteHeld) {                                      // sorulamıyor: beklemeden söyle
      if (siteWantTrack) { siteWantTrack = false; siteTrkN = -1; siteTrackNote(); aprsDirty = true; }
      if (siteWantHeard) { siteWantHeard = false; siteHeardBad = true; siteHeardRedraw(); }
    } else if (siteWantTrack) {
      snprintf(siteReqName[0], sizeof(siteReqName[0]), "%s", siteTrkName);
      siteLaunch(SQ_TRACK);
      return;
    } else {
      siteHeardNames();
      if (siteReqNames == 0) siteWantHeard = false;
      else { siteLaunch(SQ_HEARD); return; }
    }
  }
  // Harita: APRS'e girişte, konum değişince ya da görünen alan büyüyünce
  if (!wifi || !aprsActive()) { siteWasOn = false; return; }
  if (!siteWasOn) {
    siteWasOn = true;
    siteEnterMs = siteViewMs = now;
    if (siteNearOk && (uint32_t)(now - siteOnMs) > SITE_GAP_MS) siteNearOk = false;
  }
  siteOnMs = now;
  const int km = min(500, aprsViewRadiusKm());
  if (km != siteViewKm) { siteViewKm = km; siteViewMs = now; }
  if (siteHeld || (siteFails && (int32_t)(now - siteNextMs) < 0) || (int32_t)(now - siteViewMs) < (int32_t)SITE_VIEW_WAIT_MS) return;
  if (aprsState != APRS_ONLINE && (int32_t)(now - siteEnterMs) < (int32_t)SITE_NEAR_WAIT_MS) return;
  // Uzaklık için kaba bakış yeter (her turda trigonometri yok); bir derece enlem 111 km
  if (siteNearOk && km <= siteNearKm && fabs(homeLat - siteNearLat) * 111.0 < SITE_MOVE_KM && fabs(homeLon - siteNearLon) * 85.0 < SITE_MOVE_KM) return;
  siteReqLat = (float)homeLat;
  siteReqLon = (float)homeLon;
  siteReqKm = km;
  siteReqAgeS = APRS_KEEP_H[aprsKeepIdx] * 3600;
  siteLaunch(SQ_NEAR);
}
