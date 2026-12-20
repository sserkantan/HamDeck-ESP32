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
// Kandilli (KOERI) ikinci kaynak olarak istenmişti; sayfası 2026-12-15'te okunamadı (robots.txt cevap vermedi),
// koşulu ve biçimi görülmeden eklenmedi.

#define QK_URL_A "https://deprem.afad.gov.tr/apiv2/event/filter"
#define QK_URL_B "https://servisnet.afad.gov.tr/apigateway/deprem/apiv2/event/filter"
const int      QK_MAX = 24, QK_ROWS = 8;
const uint32_t QK_BG_S = 300, QK_MANUAL_S = 60, QK_NEW_S = 1800, QK_HOME_S = 3600;
const float    QK_MIN_MAG = 3.0f, QK_ALERT_MAG = 4.0f, QK_NEAR_KM = 100.0f;
const int      QKR_Y0 = 60, QKR_DY = 41;
const int      QKB_BACK_X = 16, QKB_BACK_W = 92, QKB_ALERT_X = 114, QKB_ALERT_W = 118, QKB_EMG_X = 238, QKB_EMG_W = 124, QKB_UPD_X = 368, QKB_UPD_W = 96;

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
    p.end();
  }
}

static void qkSave() {
  Preferences p;
  if (p.begin("airradar", false)) {
    p.putUChar("quake", qkOn);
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
    int at;                                             // zamana göre sıralı tut (yeni üstte); dolunca en eski düşer
    if (qkPendN == QK_MAX) {
      if (qkPend[QK_MAX - 1].unix >= e.unix) continue;
      at = QK_MAX - 1;
    } else at = qkPendN++;
    while (at > 0 && qkPend[at - 1].unix < e.unix) {
      qkPend[at] = qkPend[at - 1];
      at--;
    }
    qkPend[at] = e;
  }
  return qkPendN;
}

// Arka plan görevinde (ortak tampon kilidi altında)
static void qkRun() {
  int res = -1;
  if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr) {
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
  Serial.printf("Deprem listesi (AFAD): %d, %d deprem\n", res, res == 0 ? qkPendN : 0);
  qkReady = true;
}

static void qkRequest() {
  if (qkBusy || fetchTaskHandle == nullptr || appMode == MODE_DMR) return;
  qkTriedUnix = (uint32_t)time(nullptr);
  qkBusy = true;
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
  snprintf(out, n, "EARTHQUAKE M%.1f %.26s, %s %s, %lu min ago", qkLast.mag, qkLast.place, d, compass16(bearingDeg(homeLat, homeLon, qkLast.lat, qkLast.lon)), (unsigned long)((unix - qkLast.unix) / 60));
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

// Yeni listeyi uyarı ölçütüne göre tarar
static void qkCheckAlerts() {
  const uint32_t unix = (uint32_t)time(nullptr);
  int best = -1;
  for (int i = 0; i < qkN; i++) {
    const QkEvt& e = qkEvt[i];
    if (e.unix > unix + 600 || unix - (e.unix > unix ? unix : e.unix) > QK_NEW_S || !qkWorthy(i) || qkSeenHas(qkKey(i))) continue;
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
  lcd.fillRect(15, 56, 450, 342, TFT_BLACK);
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
    snprintf(buf, sizeof(buf), "%02d:%02d UTC  %s %s of you  depth %.0f km  %s", g.tm_hour, g.tm_min, d, compass16(bearingDeg(homeLat, homeLon, e.lat, e.lon)), e.depth, e.type);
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
    snprintf(buf, sizeof(buf), "download failed (%d)%s", qkHttp, qkFetchedUnix ? "; showing the last list" : "");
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
  lcd.drawString(buf, 240, 388);
}

static void drawQuakes() {
  qkLoad();
  uiTitle(tr("EARTHQUAKES"));
  lcd.setTextDatum(top_right);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("source: AFAD"), 460, 30);
  lcd.drawString(tr("deprem.afad.gov.tr"), 460, 42);
  drawQuakeBody();
  uiButton(QKB_BACK_X, MB_Y, QKB_BACK_W, MB_H, tr("BACK"), false);
  uiButton(QKB_ALERT_X, MB_Y, QKB_ALERT_W, MB_H, qkOn ? tr("ALERT ON") : tr("ALERT OFF"), qkOn != 0);
  uiButton(QKB_EMG_X, MB_Y, QKB_EMG_W, MB_H, tr("EMERGENCY"), false);
  uiButton(QKB_UPD_X, MB_Y, QKB_UPD_W, MB_H, tr("UPDATE"), qkBusy);
}

static void quakeTap(int x, int y) {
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
