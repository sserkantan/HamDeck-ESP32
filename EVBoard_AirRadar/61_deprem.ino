// 61_deprem.ino - son depremler ve deprem uyarısı (HAM RADIO > QUAKES)                         sürüm 5.47
//
// Kaynak: AFAD'ın resmî deprem veri servisi (deprem.afad.gov.tr/apiv2/event/filter; cevap bir JSON dizisi, sayılar
// metin olarak gelir: eventID, location, latitude, longitude, depth, type, magnitude, province, district, date).
// Adres servisnet.afad.gov.tr'deki ağ geçidine yönlendirir; ortak indirme işlevi yönlendirme izlemediği için önce
// belgelenen adres, 3xx gelirse ağ geçidi adresi denenir (çalışan hatırlanır). Biçim 2026-12-15'te gerçek cevaptan
// okundu. TARİHLER UTC SAYILDI (cevapta saat dilimi yazmıyor; kartta AFAD sitesiyle karşılaştırılıp doğrulanacak).
// AFAD ticari kullanım için kendisine başvurulmasını istiyor (deprem@afad.gov.tr); proje ticari değildir.
// İstek: son 24 saat, M >= 3.0. ALERT açıkken arka planda QK_BG_S'de (5 dk; veri tasarrufunda 15 dk) bir; ALERT
// kapalıyken yalnızca sayfa açıkken. UPDATE elle: dakikada en çok bir. DMR modunda istenmez.
// UYARI (ses + ekran uyanır; HOME'da ve saat ekranındayken sayfa açılır): son 30 dakikada olmuş, daha önce
// bildirilmemiş ve (M >= 4.0) ya da (M >= 3.0 ve QK_NEAR_KM içinde) olan deprem. Ses sessiz saatlere uyar.
// BU BİR ERKEN UYARI DEĞİLDİR: veri depremden dakikalar sonra yayımlanır.
// KANDİLLİ (5.77, isteğe bağlı ikinci kaynak; sağ üstteki düğme, NVS "quakesrc"): Boğaziçi Üniversitesi KRDAE'nin son 500
// deprem sayfası (scripts/lst0.asp). Düz metin satırları: tarih saat (TÜRKİYE SAATİ) enlem boylam derinlik MD ML Mw yer,
// "-.-" yok demek. Koşulu (KRDAE telif sayfası, 2026-12-27'de arama sonucundan okundu): kaynak gösterilerek kullanılır,
// ticari kullanım yazılı izin ister; kaynak adı sayfada yazar. Sayfanın kendisi buluttan açılamadı: BİÇİM KARTTA DOĞRULANACAK.
// Beklenen satır hiç yoksa liste "okunamadı" sayılır, boş sayılmaz.

#define QK_URL_A "https://deprem.afad.gov.tr/apiv2/event/filter"
#define QK_KAN_A "http://www.koeri.boun.edu.tr/scripts/lst0.asp"
#define QK_KAN_B "https://koeri.boun.edu.tr/scripts/lst0.asp"      // (ilki yönlendirir ya da açılmazsa)
#define QK_URL_B "https://servisnet.afad.gov.tr/apigateway/deprem/apiv2/event/filter"
const int      QK_MAX = 24, QK_ROWS = 8;
const uint32_t QK_BG_S = 300, QK_MANUAL_S = 60, QK_NEW_S = 1800, QK_HOME_S = 3600;
const float    QK_MIN_MAG = 3.0f, QK_ALERT_MAG = 4.0f, QK_NEAR_KM = 100.0f;
const int      QKR_Y0 = 60, QKR_DY = 41;
const int      QKB_BACK_X = 16, QKB_BACK_W = 92, QKB_ALERT_X = 114, QKB_ALERT_W = 118, QKB_EMG_X = 238, QKB_EMG_W = 124, QKB_UPD_X = 368, QKB_UPD_W = 96;
const int      QKB_SRC_X = 356, QKB_SRC_Y = 14, QKB_SRC_W = 108, QKB_SRC_H = 28;

struct QkEvt { uint32_t id, unix; float mag, lat, lon, depth, km; char place[30], type[4]; };
// (tablolar PSRAM'de: iç RAM'deki sabit diziler şifreli bağlantılara kalan belleği bitiriyordu, bkz. 63_yarismalar.ino)
static QkEvt*   qkEvt = nullptr;                        // QK_MAX kayıt (qkMem ayırır)
static QkEvt*   qkPend = nullptr;
static int      qkN = 0, qkPendN = 0;
static volatile bool qkReady = false;                   // (qkJob ana dosyadadır)
static volatile int  qkPendHttp = 0;
static bool     qkBusy = false, qkUseB = false;
static int      qkHttp = 0;
static uint32_t qkFetchedUnix = 0, qkTriedUnix = 0, qkAlertedUnix = 0;
static uint8_t  qkOn = 1;                               // ALERT (NVS "quake"): arka planda izle ve uyar
static uint8_t  qkSrc = 0, qkJobSrc = 0;                // 0 AFAD, 1 Kandilli; qkJobSrc: süren isteğin kaynağı
static bool     qkLoaded = false;
static QkEvt    qkLast;                                 // son uyarılan deprem (HOME satırı için)
static uint32_t qkLastAlertUnix = 0, qkAlerts = 0;

static bool qkMem() {
  if (qkEvt == nullptr) {
    qkEvt = (QkEvt*)ps_malloc(sizeof(QkEvt) * QK_MAX);
    if (qkEvt == nullptr) qkEvt = (QkEvt*)malloc(sizeof(QkEvt) * QK_MAX);
    if (qkEvt != nullptr) memset(qkEvt, 0, sizeof(QkEvt) * QK_MAX);
  }
  if (qkPend == nullptr) {
    qkPend = (QkEvt*)ps_malloc(sizeof(QkEvt) * QK_MAX);
    if (qkPend == nullptr) qkPend = (QkEvt*)malloc(sizeof(QkEvt) * QK_MAX);
    if (qkPend != nullptr) memset(qkPend, 0, sizeof(QkEvt) * QK_MAX);
  }
  return qkEvt != nullptr && qkPend != nullptr;
}

static void qkLoad() {
  if (qkLoaded) return;
  qkLoaded = true;
  Preferences p;
  if (p.begin("airradar", true)) {
    qkOn = p.getUChar("quake", 1) ? 1 : 0;
    qkSrc = p.getUChar("quakesrc", 0) == 1 ? 1 : 0;
    p.end();
  }
}

static void qkSave() {
  Preferences p;
  if (p.begin("airradar", false)) {
    p.putUChar("quake", qkOn);
    p.putUChar("quakesrc", qkSrc);
    p.end();
  }
}

// "2026-12-15T15:26:52" (UTC sayılır) -> unix; 0: geçersiz
static uint32_t qkIso(const char* s) {
  int y, mo, d, h, mi, se;
  if (sscanf(s, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &se) != 6) return 0;
  if (y < 2020 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 60) return 0;
  return (uint32_t)(ctDays(y, mo, d) * 86400L + h * 3600L + mi * 60L + se);
}

// Alan metin ya da sayı olabilir
static float qkNum(JsonVariantConst v) {
  if (v.is<const char*>()) {
    const char* s = v.as<const char*>();
    return s && *s ? (float)atof(s) : NAN;
  }
  return v.is<float>() ? v.as<float>() : NAN;
}

// qkPend'i zamana göre sıralı tutar (yeni üstte); dolunca en eski düşer
// (evt: QkEvt; başta üretilen bildirimler türü henüz görmez)
static void qkPut(const void* evt) {
  const QkEvt& e = *(const QkEvt*)evt;
  int at;
  if (qkPendN == QK_MAX) {
    if (qkPend[QK_MAX - 1].unix >= e.unix) return;
    at = QK_MAX - 1;
  } else at = qkPendN++;
  while (at > 0 && qkPend[at - 1].unix < e.unix) {
    qkPend[at] = qkPend[at - 1];
    at--;
  }
  qkPend[at] = e;
}

// Cevabı qkPend'e işler (yeniden eskiye). <0: beklenen cevap değil
static int qkParse(const char* text, size_t n) {
  qkPendN = 0;
  if (!qkMem()) return -1;
  JsonDocument doc(&psramAllocator);
  if (deserializeJson(doc, text, n) || !doc.is<JsonArrayConst>()) return -1;
  for (JsonObjectConst o : doc.as<JsonArrayConst>()) {
    QkEvt e;
    memset(&e, 0, sizeof(e));
    e.mag = qkNum(o["magnitude"]);
    e.lat = qkNum(o["latitude"]);
    e.lon = qkNum(o["longitude"]);
    e.depth = qkNum(o["depth"]);
    e.unix = qkIso(o["date"] | "");
    e.id = (uint32_t)strtoul(o["eventID"] | "0", nullptr, 10);          // 5.51.1: tamsayı olarak (float 16 milyondan sonra yuvarlar)
    if (e.id == 0) { const float idf = qkNum(o["eventID"]); e.id = isnan(idf) ? 0 : (uint32_t)idf; }      // (sayı olarak gelirse)
    if (isnan(e.mag) || isnan(e.lat) || isnan(e.lon) || e.unix == 0 || e.mag < 0.0f || e.mag > 10.0f || fabsf(e.lat) > 90.0f || fabsf(e.lon) > 180.0f) continue;
    rptFold(e.place, sizeof(e.place), o["location"] | "");
    snprintf(e.type, sizeof(e.type), "%.3s", o["type"] | "");
    e.km = distanceKm(homeLat, homeLon, e.lat, e.lon);
    qkPut(&e);
  }
  return qkPendN;
}

// Kandilli sayfası windows-1254'tür; Türkçe harfler ASCII'ye (UTF-8 gelirse rptFold çevirir)
static void qkPlace(char* out, size_t cap, const char* in, size_t n) {
  static const char FROM[] = "\xDD\xDE\xD0\xC7\xD6\xDC\xFD\xFE\xF0\xE7\xF6\xFC", TO[] = "ISGCOUisgcou";
  char t[64];
  size_t k = 0;
  for (size_t i = 0; i < n && k < sizeof(t) - 1; i++) {
    const char c = in[i];
    const bool utf = (uint8_t)c >= 0x80 && i > 0 && ((uint8_t)in[i - 1] == 0xC3 || (uint8_t)in[i - 1] == 0xC4 || (uint8_t)in[i - 1] == 0xC5);
    const char* f = (uint8_t)c >= 0x80 && !utf ? strchr(FROM, c) : nullptr;
    t[k++] = f != nullptr ? TO[f - FROM] : c;
  }
  t[k] = 0;
  rptFold(out, cap, t);
}

// Kandilli listesi: son 24 saatin M3+ depremleri qkPend'e. Metin sıfırla bitmeli. <0: hiç deprem satırı yok
static int qkParseKan(const char* text) {
  qkPendN = 0;
  if (!qkMem()) return -1;
  const uint32_t unix = (uint32_t)time(nullptr);
  int rows = 0;
  for (const char* p = text; p != nullptr && *p;) {
    const char* const end = strchr(p, '\n');
    const size_t len = end != nullptr ? (size_t)(end - p) : strlen(p);
    char line[176];
    snprintf(line, sizeof(line), "%.*s", (int)(len < sizeof(line) - 1 ? len : sizeof(line) - 1), p);
    p = end != nullptr ? end + 1 : nullptr;
    const char* s = line;
    while (*s == ' ' || *s == '\r') s++;
    int y, mo, d, h, mi, se, used = 0;
    float la, lo, dep;
    char md[8], ml[8], mw[8];
    if (sscanf(s, "%4d.%2d.%2d %2d:%2d:%2d %f %f %f %7s %7s %7s %n", &y, &mo, &d, &h, &mi, &se, &la, &lo, &dep, md, ml, mw, &used) != 12 || used == 0) continue;
    if (y < 2020 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 60 || fabsf(la) > 90.0f || fabsf(lo) > 180.0f) continue;
    rows++;
    QkEvt e;
    memset(&e, 0, sizeof(e));
    const char* const mag[3] = {mw, ml, md};
    static const char* const NAME[3] = {"Mw", "ML", "MD"};
    for (int k = 0; k < 3 && e.mag == 0.0f; k++) if (isdigit((unsigned char)mag[k][0])) { e.mag = (float)atof(mag[k]); snprintf(e.type, sizeof(e.type), "%s", NAME[k]); }
    e.unix = (uint32_t)(ctDays(y, mo, d) * 86400L + h * 3600L + mi * 60L + se) - 10800UL;      // Türkiye saati: UTC+3
    if (e.mag < QK_MIN_MAG - 0.001f || e.mag > 10.0f || e.unix > unix + 3600UL || e.unix + 86400UL < unix) continue;
    e.lat = la;
    e.lon = lo;
    e.depth = dep;
    const char* const place = s + used;
    size_t n = 0;                                       // yer, iki boşluğa kadar (sonrası çözüm niteliği)
    while (place[n] && place[n] != '\r' && place[n] != '<' && !(place[n] == ' ' && place[n + 1] == ' ')) n++;
    qkPlace(e.place, sizeof(e.place), place, n);
    e.km = distanceKm(homeLat, homeLon, e.lat, e.lon);
    qkPut(&e);
  }
  return rows == 0 ? -1 : qkPendN;
}

// Şifresiz adresten tileBuf'a (satDownload yalnızca https açar)
static int qkGetPlain(const char* url, size_t& len) {
  len = 0;
  WiFiClient client;
  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(USER_AGENT);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    MemStream ms;
    ms.data = tileBuf;
    ms.cap  = TILE_BUF_SIZE - 1;
    if (http.writeToStream(&ms) < 0 || ms.overflow) code = -3;
    else len = ms.len;
  }
  http.end();
  return code;
}

static int qkRunKan() {
  size_t len = 0;
  int code = qkGetPlain(QK_KAN_A, len);
  if (code != HTTP_CODE_OK) code = satDownload(QK_KAN_B, len);
  if (code != HTTP_CODE_OK) return code != 0 ? code : -1;
  if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
  tileBuf[len] = 0;
  return qkParseKan((const char*)tileBuf) < 0 ? -2 : 0;
}

// Arka plan görevinde (ortak tampon kilidi altında)
static void qkRun() {
  int res = -1;
  if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr && qkJobSrc == 1) res = qkRunKan();
  else if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr) {
    const time_t now = time(nullptr), from = now - 86400, to = now + 3600;
    struct tm a, b;
    gmtime_r(&from, &a);
    gmtime_r(&to, &b);
    char url[260];
    size_t len = 0;
    int code = 0;
    for (int attempt = 0; attempt < 2; attempt++) {
      snprintf(url, sizeof(url), "%s?start=%04d-%02d-%02d%%20%02d:%02d:%02d&end=%04d-%02d-%02d%%20%02d:%02d:%02d&minmag=%.1f&orderby=timedesc", qkUseB ? QK_URL_B : QK_URL_A,
               a.tm_year + 1900, a.tm_mon + 1, a.tm_mday, a.tm_hour, a.tm_min, a.tm_sec, b.tm_year + 1900, b.tm_mon + 1, b.tm_mday, b.tm_hour, b.tm_min, b.tm_sec, QK_MIN_MAG);
      code = satDownload(url, len);
      if (code >= 300 && code < 400 && !qkUseB) qkUseB = true;                   // yönlendirme: ağ geçidi adresiyle bir kez daha
      else break;
    }
    if (code == 204) {                                  // boş cevap: son 24 saatte M3+ yok
      qkPendN = 0;
      res = 0;
    } else if (code != HTTP_CODE_OK) res = code != 0 ? code : -1;
    else {
      if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
      tileBuf[len] = 0;
      res = qkParse((const char*)tileBuf, len) < 0 ? -2 : 0;
    }
  }
  qkPendHttp = res;
  Serial.printf("Deprem listesi (%s): %d, %d deprem\n", qkJobSrc == 1 ? "Kandilli" : "AFAD", res, res == 0 ? qkPendN : 0);
  qkReady = true;
}

static void qkRequest() {
  if (qkBusy || fetchTaskHandle == nullptr || appMode == MODE_DMR) return;
  qkTriedUnix = (uint32_t)time(nullptr);
  qkBusy = true;
  qkJobSrc = qkSrc;
  qkJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// 5.51.1: liste 30 dakikadan eskiyse güncel sayılmaz (arka planda 5 - 15 dakikada bir yenilenir)
const uint32_t QK_STALE_S = 1800;
static bool qkStale() {
  const uint32_t unix = (uint32_t)time(nullptr);
  return qkFetchedUnix == 0 || unix < qkFetchedUnix || unix - qkFetchedUnix > QK_STALE_S;
}

// Uyarı ölçütü
static bool qkWorthy(int i) {
  return qkEvt[i].mag >= QK_ALERT_MAG || (qkEvt[i].mag >= QK_MIN_MAG && qkEvt[i].km <= QK_NEAR_KM);
}

static uint16_t qkColor(float mag) {
  return mag >= 5.0f ? uiRgb(255, 80, 80) : mag >= 4.0f ? (uint16_t)TFT_YELLOW : greenBright;
}

// HOME ekranının alt satırı için: son bir saatte uyarılmış deprem. false: yok
static bool qkHomeLine(char* out, size_t n) {
  const uint32_t unix = (uint32_t)time(nullptr);
  if (qkLastAlertUnix == 0 || unix < qkLast.unix || unix - qkLast.unix > QK_HOME_S) return false;
  char d[16];
  fmtDistance(d, sizeof(d), qkLast.km);
  snprintf(out, n, tr("EARTHQUAKE M%.1f %.26s, %s %s, %lu min ago"), qkLast.mag, qkLast.place, d, compass16(bearingDeg(homeLat, homeLon, qkLast.lat, qkLast.lon)), (unsigned long)((unix - qkLast.unix) / 60));
  return true;
}

static bool qkAlertActive() {
  char b[96];
  return qkHomeLine(b, sizeof(b));
}

// 5.51.1: bildirilen depremler olay saatine göre değil AFAD olay kimliğine göre ayrılır. Saat eşiği, listeye geç giren
// (daha yeni bir deprem bildirildikten sonra yayımlanan) ya da aynı saniyeye düşen ikinci depremi atlıyordu.
const int QK_SEEN = 24;
static uint32_t qkSeen[QK_SEEN];                         // bildirilmiş (ya da bildirilenle aynı listede görülmüş) olay kimlikleri
static int      qkSeenN = 0, qkSeenAt = 0;

static bool qkSeenHas(uint32_t id) {
  for (int i = 0; i < qkSeenN; i++) if (qkSeen[i] == id) return true;
  return false;
}

static void qkSeenAdd(uint32_t id) {
  if (qkSeenHas(id)) return;
  qkSeen[qkSeenAt] = id;
  qkSeenAt = (qkSeenAt + 1) % QK_SEEN;
  if (qkSeenN < QK_SEEN) qkSeenN++;
}

// Olayın ayırt edici kimliği: AFAD kimliği; yoksa saat ve büyüklükten türetilir
static uint32_t qkKey(int i) {
  return qkEvt[i].id ? qkEvt[i].id : (qkEvt[i].unix ^ ((uint32_t)lroundf(qkEvt[i].mag * 10.0f) << 24) ^ 0x80000000UL);
}

// Son bildirilenle aynı deprem mi: Kandilli'de kimlik yoktur, düzeltilen kaydın saati ve büyüklüğü değişir; kaynak değişince de olur
static bool qkSameAsLast(int i) {
  const QkEvt& e = qkEvt[i];
  return qkLastAlertUnix != 0 && (e.unix > qkLast.unix ? e.unix - qkLast.unix : qkLast.unix - e.unix) <= 60 && distanceKm(e.lat, e.lon, qkLast.lat, qkLast.lon) <= 50.0f;
}

// Yeni listeyi uyarı ölçütüne göre tarar
static void qkCheckAlerts() {
  const uint32_t unix = (uint32_t)time(nullptr);
  int best = -1;
  for (int i = 0; i < qkN; i++) {
    const QkEvt& e = qkEvt[i];
    if (e.unix > unix + 600 || unix - (e.unix > unix ? unix : e.unix) > QK_NEW_S || !qkWorthy(i) || qkSeenHas(qkKey(i)) || (qkSrc == 1 && qkSameAsLast(i))) continue;
    if (best < 0 || e.mag > qkEvt[best].mag) best = i;  // aynı listede birden çoksa en büyüğü bildirilir
  }
  if (best < 0) return;
  for (int i = 0; i < qkN; i++) {                        // bu listede ölçütü tutanların hepsi görülmüş sayılır (tek uyarı)
    const QkEvt& e = qkEvt[i];
    if (e.unix <= unix + 600 && unix - (e.unix > unix ? unix : e.unix) <= QK_NEW_S && qkWorthy(i)) qkSeenAdd(qkKey(i));
  }
  if (qkEvt[best].unix > qkAlertedUnix) qkAlertedUnix = qkEvt[best].unix;
  qkLast = qkEvt[best];
  qkLastAlertUnix = unix;
  qkAlerts++;
  char d[16];
  fmtDistance(d, sizeof(d), qkLast.km);
  Serial.printf("Deprem uyarisi: M%.1f %s, %s %s, derinlik %.0f km\n", qkLast.mag, qkLast.place, d, compass16(bearingDeg(homeLat, homeLon, qkLast.lat, qkLast.lon)), qkLast.depth);
  screenWake();
  if (!sndQuietNow() && sndVol > 0 && sndBegin()) {
    audioBeep(659, 180);
    audioBeep(523, 180);
    audioBeep(659, 180);
    audioBeep(523, 320);
  }
  if (screen == SCR_HOME || screen == SCR_HAM_CLOCK) showScreen(SCR_QUAKE);
}

// ---------- sayfa ----------
static void drawQuakeBody() {
  char buf[112], d[16];
  const uint32_t unix = (uint32_t)time(nullptr);
  lcd.fillRect(15, 56, 450, 347, TFT_BLACK);
  for (int r = 0; r < QK_ROWS && r < qkN; r++) {
    const QkEvt& e = qkEvt[r];
    const int y = QKR_Y0 + r * QKR_DY;
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(qkColor(e.mag), TFT_BLACK);
    snprintf(buf, sizeof(buf), "M%.1f %.29s", e.mag, e.place);
    lcd.drawString(buf, 20, y);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    const time_t tt = (time_t)e.unix;
    struct tm g;
    gmtime_r(&tt, &g);
    fmtDistance(d, sizeof(d), e.km);
    snprintf(buf, sizeof(buf), tr("%02d:%02d UTC  %s %s of you  depth %.0f km  %s"), g.tm_hour, g.tm_min, d, compass16(bearingDeg(homeLat, homeLon, e.lat, e.lon)), e.depth, e.type);
    lcd.drawString(buf, 20, y + 20);
    const uint32_t ago = unix > e.unix ? unix - e.unix : 0;
    if (ago >= 3600) snprintf(buf, sizeof(buf), tr("%luh %02lum ago"), (unsigned long)(ago / 3600), (unsigned long)((ago % 3600) / 60));
    else             snprintf(buf, sizeof(buf), tr("%lu min ago"), (unsigned long)(ago / 60));
    lcd.setTextDatum(top_right);
    lcd.setTextColor(ago <= QK_NEW_S ? (uint16_t)TFT_WHITE : green, TFT_BLACK);
    lcd.drawString(buf, 460, y + 20);
    lcd.drawFastHLine(20, y + 34, 440, greenDim);
  }
  if (qkN == 0) {
    if (qkBusy)                uiCenterText(tr("downloading..."), 190, green);
    else if (qkFetchedUnix && qkStale())  uiCenterText(tr("the list is out of date"), 190, TFT_YELLOW);     // 5.51.1: eski boş liste "deprem yok" demez
    else if (qkFetchedUnix)    uiCenterText(tr("no M3+ earthquake in the last 24 h"), 190, green);
    else if (qkHttp != 0)      uiCenterText(tr("could not be downloaded"), 190, green);
    else                       uiCenterText(tr("no list yet"), 190, green);
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  uint16_t color = green;
  if (qkBusy) snprintf(buf, sizeof(buf), tr("downloading..."));
  else if (qkHttp != 0 && qkTriedUnix != 0) {
    snprintf(buf, sizeof(buf), tr("download failed (%d)%s"), qkHttp, qkFetchedUnix ? tr("; showing the last list") : "");
    color = TFT_YELLOW;
  } else if (qkFetchedUnix != 0 && qkStale()) {         // 5.51.1: liste eski (çevrimdışı, DMR modu ya da uyarı kapalı)
    const uint32_t ageMin = (unix > qkFetchedUnix ? unix - qkFetchedUnix : 0) / 60;
    if (ageMin >= 120) snprintf(buf, sizeof(buf), tr("NOT CURRENT: last updated %lu h ago - press UPDATE"), (unsigned long)(ageMin / 60));
    else               snprintf(buf, sizeof(buf), tr("NOT CURRENT: last updated %lu min ago - press UPDATE"), (unsigned long)ageMin);
    color = TFT_YELLOW;
  } else if (qkFetchedUnix != 0) {
    snprintf(buf, sizeof(buf), tr("%d in 24 h (M3+), updated %lu min ago; not an early warning"), qkN, (unsigned long)((unix > qkFetchedUnix ? unix - qkFetchedUnix : 0) / 60));
  } else buf[0] = 0;
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 382);
  lcd.setTextColor(greenDim, TFT_BLACK);                // kaynak adı (iki kurumun da koşulu)
  lcd.drawString(qkSrc == 1 ? tr("source: Bogazici University Kandilli Observatory (KOERI)") : tr("source: AFAD, deprem.afad.gov.tr"), 240, 393);
}

static void drawQuakes() {
  qkLoad();
  uiTitle(tr("EARTHQUAKES"));
  drawQuakeBody();
  uiButton(QKB_SRC_X, QKB_SRC_Y, QKB_SRC_W, QKB_SRC_H, qkSrc == 1 ? "KANDILLI" : "AFAD", false);
  uiButton(QKB_BACK_X, MB_Y, QKB_BACK_W, MB_H, tr("BACK"), false);
  uiButton(QKB_ALERT_X, MB_Y, QKB_ALERT_W, MB_H, qkOn ? tr("ALERT ON") : tr("ALERT OFF"), qkOn != 0);
  uiButton(QKB_EMG_X, MB_Y, QKB_EMG_W, MB_H, tr("EMERGENCY"), false);
  uiButton(QKB_UPD_X, MB_Y, QKB_UPD_W, MB_H, tr("UPDATE"), qkBusy);
}

static void quakeTap(int x, int y) {
  if (inRect(x, y, QKB_SRC_X - 8, 0, QKB_SRC_W + 16, QKB_SRC_Y + QKB_SRC_H + 6)) {      // kaynak: AFAD / KANDILLI
    if (qkBusy) return;
    qkSrc = qkSrc == 1 ? 0 : 1;
    qkSave();
    qkN = 0;
    qkFetchedUnix = 0;
    qkHttp = 0;
    qkRequest();
    drawQuakes();
    return;
  }
  if (inRect(x, y, QKB_BACK_X, MB_Y, QKB_BACK_W, MB_H)) {
    showScreen(SCR_HAM);
    return;
  }
  if (inRect(x, y, QKB_EMG_X, MB_Y, QKB_EMG_W, MB_H)) {  // acil durum frekansları
    showScreen(SCR_HAM_EMG);
    return;
  }
  if (inRect(x, y, QKB_ALERT_X, MB_Y, QKB_ALERT_W, MB_H)) {
    qkOn = qkOn ? 0 : 1;
    qkSave();
    drawQuakes();
    return;
  }
  if (inRect(x, y, QKB_UPD_X, MB_Y, QKB_UPD_W, MB_H)) {
    const uint32_t unix = (uint32_t)time(nullptr);
    if (qkTriedUnix == 0 || unix < qkTriedUnix || unix - qkTriedUnix >= QK_MANUAL_S) {
      qkRequest();
      drawQuakes();
    }
  }
}

// Ana döngüden
static void qkService(uint32_t now) {
  if (!qkMem()) return;
  qkLoad();
  if (qkReady) {
    qkReady = false;
    qkBusy = false;
    qkHttp = qkPendHttp;
    if (qkPendHttp == 0) {
      memcpy(qkEvt, qkPend, (sizeof(QkEvt) * QK_MAX));
      qkN = qkPendN;
      qkFetchedUnix = (uint32_t)time(nullptr);
      if (qkOn) qkCheckAlerts();
    }
    if (screen == SCR_QUAKE) drawQuakes();
  }
  static uint32_t lastKickMs = 0, lastDrawMs = 0;
  if (qkJob && fetchTaskHandle != nullptr && now - lastKickMs >= 2000UL) {
    lastKickMs = now;
    xTaskNotifyGive(fetchTaskHandle);
  }
  if (screen == SCR_QUAKE && !qkBusy && now - lastDrawMs >= 60000UL) {           // "N min ago" yenilensin
    lastDrawMs = now;
    drawQuakeBody();
  }
  if (qkBusy || appMode == MODE_DMR || (!qkOn && screen != SCR_QUAKE)) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL || WiFi.status() != WL_CONNECTED) return;
  const uint32_t gap = wifiMetered ? QK_BG_S * 3 : QK_BG_S;
  if (qkTriedUnix == 0 || unix < qkTriedUnix || unix - qkTriedUnix >= gap) {
    qkRequest();
    if (qkBusy && screen == SCR_QUAKE) drawQuakes();
  }
}
