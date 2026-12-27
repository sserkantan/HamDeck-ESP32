// 68_acilimlar.ino - VHF / UHF OPENINGS sayfaları (v5.36): sayfalı liste ve açılım ayrıntısı
//
// Veri ve indirme ana dosyadadır (openEvts[], openParse, openRun, openService, openRequest). Burada yalnızca ekranlar var:
//   drawHamOpen / openTap          (SCR_HAM_OPEN): sayfa başına OPEN_ROWS açılım, PAGE düğmesi; satıra dokununca ayrıntı
//   drawOpenDetail / openDetTap    (SCR_HAM_OPEN_DET): bir açılımın bütün yolları; gönderen ve duyan istasyonun ülkesi,
//                                   cihaz o istasyonu APRS'te duyduysa (stations[]) yeri ve eve uzaklığı
// Akışta istasyonların konumu YOKTUR (yalnızca çağrı işareti, km ve olayın dört harfli karesi). Yer iki yerden gelir:
//   1) v5.37: açılışlarda adı geçen çağrı işaretleri (en çok OPEN_BUD_MAX) APRS-IS giriş satırındaki süzgece "b/..."
//      olarak eklenir; o istasyonların kendi konum paketi gelince yeri openPosTab[] belleğine yazılır. Haritadaki alanın
//      dışındaki böyle bir paket yalnızca bu iş için kullanılır: istasyon tablosuna, haritaya, RF LINKS'e, VHF DX'e ve
//      uyarılara GİRMEZ (openBudLine true döner). Alanın içindeyse her zamanki gibi işlenir.
//   2) cihazın APRS istasyon tablosu (stations[]).
// İkisinde de yoksa "waiting for its APRS beacon" ya da "position not known to this device" denir; yer tahmin edilmez.
// Bellek (en çok OPEN_POS_MAX istasyon) NVS'te "opos" anahtarında saklanır (v5.38): yeni bir istasyon öğrenilince ya da
// bir istasyon 5 km'den çok yer değiştirince, en çok 5 dakikada bir yazılır. Bir günden eski yerin yanına yaşı yazılır.
// 5.36'ya kadar liste sayfaya sığan ilk üç açılımı gösteriyordu; saklanan 12 kaydın gerisi görünmüyordu.

const int OPEN_ROWS = 5, OPEN_Y0 = 74, OPEN_ROW_H = 56;
const int OPB_BACK_X = 16, OPB_BACK_W = 88, OPB_PAGE_X = 108, OPB_PAGE_W = 112, OPB_ALERT_X = 224, OPB_ALERT_W = 132, OPB_UPD_X = 360, OPB_UPD_W = 104;
const int OPD_Y0 = 118, OPD_DY = 52;                    // ayrıntı sayfası: yol blokları
static uint8_t  openShownIdx[OPEN_EVT_MAX];             // listede gösterilen olaylar (openEvts[] sırası)
static uint8_t  openShownRep[OPEN_EVT_MAX];             // aynı karede aynı ilk yol daha önce kaç kez bildirilmiş
static int      openShownN = 0, openPage = 0;
static uint32_t openSelId = 0;                          // ayrıntısı açık olan olayın kimliği

// ----- Açılışlardaki istasyonların yeri: APRS-IS "b/" süzgeci ve konum belleği (v5.37) -----
const int OPEN_BUD_MAX = 20, OPEN_POS_MAX = 32;
const uint32_t OPEN_BUD_GAP_MS = 5UL * 60UL * 1000UL;   // süzgeç değişikliği için yeniden bağlanma: en çok 5 dakikada bir
const uint32_t OPEN_POS_SAVE_GAP_MS = 5UL * 60UL * 1000UL, OPEN_POS_SAVE_WAIT_MS = 60000UL;
struct OpenPos { char call[10]; float lat, lon; uint32_t ms; uint32_t unix; };       // ms: bu açılıştaki son duyulma (0: kayıttan); unix: yerin öğrenildiği an
struct OpenPosStored { char call[10]; float lat, lon; uint32_t unix; };               // NVS "opos"
static OpenPos* openPosTab = nullptr;   // 5.52: PSRAM (memInit)
static int      openPosN = 0;
static bool     openPosDirty = false;                   // yeni bir yer öğrenildi: ayrıntı sayfası yenilensin
static bool     openPosLoaded = false, openPosSaveDue = false;
static uint32_t openPosDueMs = 0, openPosSavedMs = 0;
static bool     openPosEverSaved = false;
static char     openBudWant[OPEN_BUD_MAX * 10 + 4] = "";// şimdiki açılış listesi için istenecek süzgeç: "b/A/B/C" (alfabetik)
static char     openBudSent[OPEN_BUD_MAX * 10 + 4] = "";// kurulu (ya da kurulmakta olan) bağlantının giriş satırındaki
static uint32_t openBudSentMs = 0, openDetDrawMs = 0;
static int      openDetAprsShown = -1;                  // ayrıntı sayfasında yazan APRS-IS durumu

// Süzgece yazılabilir bir çağrı işareti mi: 3-9 harf, yalnızca harf / rakam / tire, harf ve rakam içerir, kendi çağrı işaretimiz değil
static bool openBudCallOk(const char* c) {
  const size_t n = strlen(c);
  if (n < 3 || n > 9) return false;
  bool digit = false, alpha = false;
  size_t base = n;
  for (size_t i = 0; i < n; i++) {
    const unsigned char ch = (unsigned char)c[i];
    if (ch == '-') { if (base == n) base = i; }
    else if (isdigit(ch)) { if (base == n) digit = true; }
    else if (isalpha(ch)) { if (base == n) alpha = true; }
    else return false;
  }
  if (!digit || !alpha) return false;
  const size_t mb = strcspn(cfgCall, "-");
  if (mb > 0 && mb == base && !strncasecmp(c, cfgCall, mb)) return false;
  return true;
}

// Şimdiki açılış listesindeki çağrı işaretlerinden süzgeç yazısını kurar (en yeni açılışlar önce seçilir, sonra alfabetik
// sıralanır: aynı istasyonlar başka sırayla gelince yazı değişmesin, boşuna yeniden bağlanılmasın)
static void openBudRebuild() {
  char calls[OPEN_BUD_MAX][10];
  int n = 0;
  for (int i = 0; i < openCount && n < OPEN_BUD_MAX; i++) {
    for (int k = 0; k < openEvts[i].nPaths && k < OPEN_NPATH && n < OPEN_BUD_MAX; k++) {
      for (int side = 0; side < 2 && n < OPEN_BUD_MAX; side++) {
        const char* c = side == 0 ? openEvts[i].p[k].from : openEvts[i].p[k].to;
        if (!openBudCallOk(c)) continue;
        bool dup = false;
        for (int j = 0; j < n; j++) if (!strcasecmp(calls[j], c)) dup = true;
        if (dup) continue;
        snprintf(calls[n], sizeof(calls[n]), "%s", c);
        n++;
      }
    }
  }
  for (int i = 1; i < n; i++) {                          // alfabetik (eklemeli sıralama)
    char t[10];
    memcpy(t, calls[i], sizeof(t));
    int j = i - 1;
    while (j >= 0 && strcmp(calls[j], t) > 0) { memcpy(calls[j + 1], calls[j], sizeof(t)); j--; }
    memcpy(calls[j + 1], t, sizeof(t));
  }
  size_t len = 0;
  openBudWant[0] = 0;
  for (int i = 0; i < n; i++) len += (size_t)snprintf(openBudWant + len, sizeof(openBudWant) - len, "%s%s", i == 0 ? "b/" : "/", calls[i]);
}

// Kurulu bağlantının süzgeci eskidi mi (aprsService sorar; true ise yeniden bağlanır). İlk kez eklenecekse hemen,
// sonraki değişikliklerde en çok OPEN_BUD_GAP_MS'de bir.
static bool openBudChanged(uint32_t now) {
  if (!strcmp(openBudWant, openBudSent)) return false;
  return openBudSent[0] == 0 || now - openBudSentMs >= OPEN_BUD_GAP_MS;
}

// Giriş satırı kurulurken (aprsService): istenen süzgeci "kurulu" sayar ve yazısını döner (boş olabilir)
static const char* openBudApply(uint32_t now) {
  snprintf(openBudSent, sizeof(openBudSent), "%s", openBudWant);
  openBudSentMs = now;
  return openBudSent;
}

// Çağrı işareti kurulu süzgeçte var mı
static bool openBudHas(const char* call) {
  const size_t n = strlen(call);
  if (n == 0 || openBudSent[0] == 0) return false;
  const char* p = openBudSent + 2;                      // "b/" sonrası
  while (*p) {
    const char* e = strchr(p, '/');
    const size_t tl = e ? (size_t)(e - p) : strlen(p);
    if (tl == n && !strncasecmp(p, call, n)) return true;
    if (!e) break;
    p = e + 1;
  }
  return false;
}

static int openBudCount() {
  if (openBudSent[0] == 0) return 0;
  int n = 1;
  for (const char* p = openBudSent + 2; *p; p++) if (*p == '/') n++;
  return n;
}

// Açılışta bir kez: saklanan yerleri yükler
static OpenPosStored* mt8_st = nullptr;   // 5.52: aşağıdaki işlevin st[OPEN_POS_MAX] tamponu, PSRAM'de
static void openPosLoad() {
  if (openPosLoaded) return;
  openPosLoaded = true;
  OpenPosStored* const st = mt8_st;   // 5.52: PSRAM (memInit)
  Preferences prefs;
  prefs.begin("airradar", true);
  const size_t bytes = prefs.getBytesLength("opos");
  if (bytes >= sizeof(OpenPosStored) && bytes <= (sizeof(OpenPosStored) * (OPEN_POS_MAX)) && bytes % sizeof(OpenPosStored) == 0) {
    prefs.getBytes("opos", st, bytes);
    const int n = (int)(bytes / sizeof(OpenPosStored));
    for (int i = 0; i < n && openPosN < OPEN_POS_MAX; i++) {
      st[i].call[sizeof(st[i].call) - 1] = 0;
      if (!st[i].call[0] || isnan(st[i].lat) || isnan(st[i].lon) || fabsf(st[i].lat) > 90.0f || fabsf(st[i].lon) > 180.0f) continue;
      OpenPos& o = openPosTab[openPosN++];
      snprintf(o.call, sizeof(o.call), "%s", st[i].call);
      o.lat = st[i].lat;
      o.lon = st[i].lon;
      o.unix = st[i].unix;
      o.ms = 0;
    }
  }
  prefs.end();
}

static OpenPosStored* mt9_st = nullptr;   // 5.52: aşağıdaki işlevin st[OPEN_POS_MAX] tamponu, PSRAM'de
static void openPosSave() {
  OpenPosStored* const st = mt9_st;   // 5.52: PSRAM (memInit)
  memset(st, 0, (sizeof(OpenPosStored) * (OPEN_POS_MAX)));
  for (int i = 0; i < openPosN; i++) {
    snprintf(st[i].call, sizeof(st[i].call), "%s", openPosTab[i].call);
    st[i].lat = openPosTab[i].lat;
    st[i].lon = openPosTab[i].lon;
    st[i].unix = openPosTab[i].unix;
  }
  Preferences prefs;
  prefs.begin("airradar", false);
  if (openPosN > 0) prefs.putBytes("opos", st, sizeof(OpenPosStored) * (size_t)openPosN);
  else prefs.remove("opos");
  prefs.end();
  openPosSaveDue = false;
  openPosEverSaved = true;
  openPosSavedMs = millis();
}

static int openPosFind(const char* call) {
  openPosLoad();
  for (int i = 0; i < openPosN; i++) {
    if (!strcasecmp(openPosTab[i].call, call)) return i;
  }
  return -1;
}

static void openPosStore(const char* call, float lat, float lon, uint32_t now) {
  int i = openPosFind(call);
  if (i < 0) {
    if (openPosN < OPEN_POS_MAX) i = openPosN++;
    else {                                              // dolu: en eskisinin yerine
      i = 0;
      for (int k = 1; k < OPEN_POS_MAX; k++) if ((int32_t)(openPosTab[k].ms - openPosTab[i].ms) < 0) i = k;
    }
    snprintf(openPosTab[i].call, sizeof(openPosTab[i].call), "%s", call);
    openPosDirty = true;
    if (!openPosSaveDue) { openPosSaveDue = true; openPosDueMs = now; }
    Serial.printf("Acilis istasyonu yeri: %s %.3f %.3f\n", call, lat, lon);
  } else {
    if (fabsf(openPosTab[i].lat - lat) > 0.01f || fabsf(openPosTab[i].lon - lon) > 0.01f) openPosDirty = true;
    if ((fabsf(openPosTab[i].lat - lat) > 0.05f || fabsf(openPosTab[i].lon - lon) > 0.05f) && !openPosSaveDue) { openPosSaveDue = true; openPosDueMs = now; }   // ~5 km
    if (openPosTab[i].ms == 0) openPosDirty = true;       // kayıttan gelen yer yeniden duyuldu: yaş notu kalksın
  }
  openPosTab[i].lat = lat;
  openPosTab[i].lon = lon;
  openPosTab[i].ms = now ? now : 1;
  openPosTab[i].unix = (uint32_t)time(nullptr);
}

// APRS-IS'ten gelen her satır için (aprsHandleLine başında). Gönderen, açılışlar için süzgece eklediğimiz bir istasyonsa:
// kendi konum paketiyse yeri belleğe yazılır. true: paket haritadaki alanın dışından (ya da yeri henüz bilinmeyen bir
// istasyondan), yalnızca süzgeç yüzünden geldi; arkadaş uyarısı dışında hiçbir yere işlenmez.
// false: her zamanki gibi işlenir (süzgeçte olmayan istasyon, alanın içindeki istasyon, her türlü mesaj).
static bool openBudLine(const char* line, uint32_t now) {
  if (openBudSent[0] == 0) return false;
  const char* gt = strchr(line, '>');
  if (gt == nullptr || gt == line || gt - line > 9) return false;
  char src[10];
  memcpy(src, line, (size_t)(gt - line));
  src[gt - line] = 0;
  if (!openBudHas(src)) return false;
  bool have = false;
  float la = 0, lo = 0;
  const bool parsed = aprsParseLine(line);
  if (parsed && aprsP.isMessage) return false;          // mesajlar (bize yazılmış olabilir) ve bültenler hiçbir zaman yutulmaz
  if (parsed && aprsP.hasPos) {
    la = aprsP.lat;
    lo = aprsP.lon;
    have = true;
    if (!aprsP.isObject && !strcasecmp(aprsP.name, src)) openPosStore(src, la, lo, now);      // (nesnenin yeri istasyonun yeri değildir)
  }
  if (!have) {                                          // konumsuz paket (durum, telemetri): istasyonun bilinen yerine bakılır
    const int ci = openPosFind(src);
    const int si = ci < 0 && stations != nullptr ? aprsFindStation(src) : -1;
    if (ci >= 0)      { la = openPosTab[ci].lat; lo = openPosTab[ci].lon; have = true; }
    else if (si >= 0) { la = stations[si].lat;   lo = stations[si].lon;   have = true; }
  }
  if (have && aprsFilterKm > 0 && distanceKm(aprsFilterLat, aprsFilterLon, la, lo) <= (float)aprsFilterKm) return false;
  friendLine(line, parsed, false);                      // arkadaş uyarısı çağrı işaretine bakar, alana değil: o yine çalışsın (74_arkadas.ino)
  return true;
}

// Ana döngüden (openService): ayrıntı sayfası açıkken yeni bir yer öğrenildiyse ya da APRS-IS durumu değiştiyse yenile
static void openPosTick() {
  const uint32_t now = millis();
  openPosLoad();
  if (openPosSaveDue && now - openPosDueMs >= OPEN_POS_SAVE_WAIT_MS && (!openPosEverSaved || now - openPosSavedMs >= OPEN_POS_SAVE_GAP_MS)) openPosSave();
  if (screen != SCR_HAM_OPEN_DET) return;
  if ((openPosDirty || (int)aprsState != openDetAprsShown) && now - openDetDrawMs >= 2000UL) drawOpenDetail();
}

// Gösterilecek liste: aynı karede aynı ilk yolu taşıyan eski kayıtlar en yenisinin altında sayı olarak toplanır
static void openBuildList() {
  openShownN = 0;
  for (int i = 0; i < openCount; i++) {
    const OpenEvt& ev = openEvts[i];
    int at = -1;
    for (int k = 0; k < openShownN && at < 0; k++) {
      const OpenEvt& o = openEvts[openShownIdx[k]];
      if (!strcmp(o.sq, ev.sq) && !strcmp(o.p[0].from, ev.p[0].from) && !strcmp(o.p[0].to, ev.p[0].to)) at = k;
    }
    if (at >= 0) {
      if (openShownRep[at] < 255) openShownRep[at]++;
      continue;
    }
    openShownIdx[openShownN] = (uint8_t)i;
    openShownRep[openShownN] = 0;
    openShownN++;
  }
}

static int openPages() {
  return openShownN > 0 ? (openShownN + OPEN_ROWS - 1) / OPEN_ROWS : 1;
}

// Seçili olayın openEvts[] sırası (yoksa -1)
static int openSelIndex() {
  for (int i = 0; i < openCount; i++) {
    if (openEvts[i].id == openSelId) return i;
  }
  return -1;
}

// Seçili olayın gösterilen listedeki sırası (toplanmış bir eski kayıtsa ya da yoksa -1)
static int openSelPos() {
  for (int k = 0; k < openShownN; k++) {
    if (openEvts[openShownIdx[k]].id == openSelId) return k;
  }
  return -1;
}

// Ad çağrı işaretine benziyorsa (harf ve rakam içeriyorsa) ülkesi; değilse nullptr ("VEGAS" gibi takma adlar ülke sayılmaz)
static const char* openCountry(const char* name) {
  bool digit = false, alpha = false;
  for (const char* p = name; *p && *p != '-'; p++) {
    if (isdigit((unsigned char)*p)) digit = true;
    else if (isalpha((unsigned char)*p)) alpha = true;
  }
  if (!digit || !alpha) return nullptr;
  return pfxLookup(name, nullptr, 0);
}

// "near Antalya (KM55)" ya da "square KM55" (idx: openEvts[] sırası; imzada kendi yapı türü kullanılmaz: Arduino prototip kuralı)
static void openWhere(int idx, char* out, size_t n) {
  const OpenEvt& ev = openEvts[idx];
  if (ev.prov >= 0) {
    char pn[16];
    snprintf(pn, sizeof(pn), "%s", TR_PROV_NAME[ev.prov]);
    for (char* c = pn + 1; *c; c++) *c = (char)tolower((unsigned char)*c);
    snprintf(out, n, tr("near %s (%s)"), pn, ev.sq);
  } else snprintf(out, n, tr("square %s"), ev.sq);
}

// Ayrıntı sayfasındaki "FROM ..." / "TO ..." satırı. Yer, istasyonun kendi APRS işaretinden öğrenilir (openPosTab[] ya da
// stations[]). true: yer yazıldı (kare, 80 km içindeyse il, eve uzaklık ve yön)
static bool openStationLine(const char* name, bool sender, char* out, size_t n) {
  const char* cty = openCountry(name);
  const char* who = sender ? "FROM" : "TO";
  char head[48];
  if (cty) snprintf(head, sizeof(head), "%-4s %s (%.20s)", who, name, cty);
  else     snprintf(head, sizeof(head), "%-4s %s", who, name);
  const int ci = openPosFind(name);
  const int si = ci < 0 && stations != nullptr ? aprsFindStation(name) : -1;
  if (ci < 0 && (si < 0 || (stations[si].lat == 0.0f && stations[si].lon == 0.0f))) {
    if (aprsState == APRS_ONLINE && openBudHas(name)) snprintf(out, n, tr("%s: waiting for its APRS beacon"), head);
    else                                              snprintf(out, n, tr("%s: position not known to this device"), head);
    return false;
  }
  const double la = ci >= 0 ? openPosTab[ci].lat : stations[si].lat, lo = ci >= 0 ? openPosTab[ci].lon : stations[si].lon;
  char g[8], pn[16] = "";
  maidenhead(la, lo, g);
  float best = 80.0f;
  for (int p = 0; p < TR_PROVS; p++) {
    float pla, plo;
    rptProvLatLon(p, pla, plo);
    const float d = distanceKm(la, lo, pla, plo);
    if (d < best) {
      best = d;
      snprintf(pn, sizeof(pn), "%s", TR_PROV_NAME[p]);
    }
  }
  for (char* c = pn[0] ? pn + 1 : pn; *c; c++) *c = (char)tolower((unsigned char)*c);
  const float km = distanceKm(homeLat, homeLon, la, lo);
  char old[16] = "";                                    // bir günden eski bir yer (ör. kayıttan gelen): yaşı yazılır
  const uint32_t unix = (uint32_t)time(nullptr);
  if (ci >= 0 && openPosTab[ci].unix > 1700000000UL && unix > openPosTab[ci].unix + 86400UL) snprintf(old, sizeof(old), ", %lu d ago", (unsigned long)((unix - openPosTab[ci].unix) / 86400UL));
  snprintf(out, n, "%s: %s%s%s, %.0f km %s of you%s", head, g, pn[0] ? " near " : "", pn, km, compass16(bearingDeg(homeLat, homeLon, la, lo)), old);
  return true;
}

// ----- Liste (HAM RADIO > PROPAGATION > OPENINGS) -----
static void drawHamOpen() {
  char buf[96], age[24], wh[40];
  uiTitle(tr("VHF / UHF OPENINGS"));
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("Long direct APRS paths (144.800) beyond each igate's usual range"), 240, 46);
  lcd.drawString(tr("Source: APRS-Agent by TA3HX, aprsagent.com - type is its automated guess"), 240, 58);
  openBuildList();
  const int pages = openPages();
  if (openPage >= pages) openPage = pages - 1;
  if (openPage < 0) openPage = 0;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (openCount == 0) {
    lcd.setTextSize(2);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(openFetchedUnix ? tr("no openings reported recently") : "", 240, 180);
  }
  for (int r = 0; r < OPEN_ROWS; r++) {
    const int k = openPage * OPEN_ROWS + r, y = OPEN_Y0 + r * OPEN_ROW_H;
    if (k >= openShownN) break;
    const OpenEvt& ev = openEvts[openShownIdx[k]];
    const bool recent = unix >= ev.unix && unix - ev.unix < OPEN_RECENT_S;
    openAge(ev.unix, age, sizeof(age));
    lcd.setTextDatum(top_left);                         // 1. satır: ne zaman, türü; sağda eve uzaklık ve yön
    lcd.setTextSize(2);
    lcd.setTextColor(recent ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s %.12s", age, ev.kind);
    lcd.drawString(buf, 20, y + 2);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%u km %s", (unsigned)ev.distKm, compass16((float)ev.bearing));
    lcd.drawString(buf, 460, y + 2);
    lcd.setTextDatum(top_left);                         // 2. satır: ilk (en uzun) yol; sığarsa ülkeleri
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s>%s %u km", ev.p[0].from, ev.p[0].to, (unsigned)ev.p[0].km);
    lcd.drawString(buf, 20, y + 21);
    const int w = lcd.textWidth(buf);
    const char* c1 = openCountry(ev.p[0].from);
    const char* c2 = openCountry(ev.p[0].to);
    snprintf(buf, sizeof(buf), "%.14s > %.14s", c1 ? c1 : "?", c2 ? c2 : "?");
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    if (20 + w + 8 + lcd.textWidth(buf) <= 466) lcd.drawString(buf, 20 + w + 8, y + 26);
    openWhere(openShownIdx[k], wh, sizeof(wh));         // 3. satır: nerede, kaç yol daha, kaç kez bildirildi
    char more[24] = "", rep2[32] = "";
    if (ev.nPaths > 1) snprintf(more, sizeof(more), tr("  + %d more path%s"), ev.nPaths - 1, trPl(ev.nPaths - 1));
    if (openShownRep[k] > 0) snprintf(rep2, sizeof(rep2), tr("  reported %d more time%s"), openShownRep[k], trPl(openShownRep[k]));
    snprintf(buf, sizeof(buf), "%s%s%s", wh, more, rep2);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(buf, 20, y + 41);
    lcd.setTextDatum(top_right);
    lcd.drawString(tr("details >"), 460, y + 41);
    lcd.drawFastHLine(18, y + OPEN_ROW_H - 3, 444, greenDark);
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  uint16_t color = green;
  if (sdNote(buf, sizeof(buf), color)) {                // izlenen sondanın hava profili: kanallaşma notu (67_balon_takip.ino)
    lcd.setTextColor(color, TFT_BLACK);
    lcd.drawString(buf, 240, 358);
  }
  color = green;
  if (openBusy)                    snprintf(buf, sizeof(buf), tr("APRS-Agent: downloading..."));
  else if (openFetchedUnix == 0) {
    if (openHttp != 0)             { snprintf(buf, sizeof(buf), tr("APRS-Agent: no data (error %d)"), openHttp); color = TFT_YELLOW; }
    else                           snprintf(buf, sizeof(buf), WiFi.status() == WL_CONNECTED ? tr("APRS-Agent: waiting") : tr("APRS-Agent: needs WiFi"));
  } else {
    openAge(openFetchedUnix, age, sizeof(age));
    if (openHttp != 0)             { snprintf(buf, sizeof(buf), tr("grid %s - last try failed (error %d) - list from %s"), openGrids, openHttp, age); color = TFT_YELLOW; }
    else                           snprintf(buf, sizeof(buf), tr("grid %s only - %d opening%s - checked %s, every 30 min"), openGrids, openShownN, trPl(openShownN), age);
  }
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 372);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (openAlert) snprintf(buf, sizeof(buf), tr("ALERT: sound for a new opening within %s (quiet hours apply)"), openAlert == 3 ? tr("the grid") : openAlert == 1 ? "300 km" : "1000 km");
  else snprintf(buf, sizeof(buf), tr("ALERT: off - checked only while this page is open"));
  lcd.drawString(buf, 240, 386);
  uiButton(OPB_BACK_X, SATB_Y, OPB_BACK_W, SATB_H, tr("BACK"), false);
  snprintf(buf, sizeof(buf), tr("PAGE %d/%d"), openPage + 1, pages);
  uiButton(OPB_PAGE_X, SATB_Y, OPB_PAGE_W, SATB_H, buf, false);
  snprintf(buf, sizeof(buf), tr("ALERT %s"), tr(OPEN_ALERT_NAME[openAlert]));
  uiButton(OPB_ALERT_X, SATB_Y, OPB_ALERT_W, SATB_H, buf, false);
  uiButton(OPB_UPD_X, SATB_Y, OPB_UPD_W, SATB_H, tr("UPDATE"), openBusy);
}

static void openTap(int x, int y) {
  if (inRect(x, y, OPB_BACK_X, SATB_Y, OPB_BACK_W, SATB_H)) {
    showScreen(SCR_PROP_MENU);
    return;
  }
  if (inRect(x, y, OPB_PAGE_X, SATB_Y, OPB_PAGE_W, SATB_H)) {
    const int pages = openPages();
    if (pages > 1) {
      openPage = (openPage + 1) % pages;
      drawHamOpen();
    }
    return;
  }
  if (inRect(x, y, OPB_ALERT_X, SATB_Y, OPB_ALERT_W, SATB_H)) {
    openAlert = (uint8_t)((openAlert + 1) % 4);
    lcd.fillScreen(TFT_BLACK);                          // (kayıt sırasında ekran titrer)
    openSave();
    drawHamOpen();
    return;
  }
  if (inRect(x, y, OPB_UPD_X, SATB_Y, OPB_UPD_W, SATB_H)) {
    const uint32_t unix = (uint32_t)time(nullptr);
    if (openTriedUnix == 0 || unix - openTriedUnix >= OPEN_MANUAL_S) { openRequest(); drawHamOpen(); }
    return;
  }
  if (x >= 15 && x < 465 && y >= OPEN_Y0 && y < OPEN_Y0 + OPEN_ROWS * OPEN_ROW_H) {      // satır: ayrıntı
    const int k = openPage * OPEN_ROWS + (y - OPEN_Y0) / OPEN_ROW_H;
    if (k < openShownN) {
      openSelId = openEvts[openShownIdx[k]].id;
      showScreen(SCR_HAM_OPEN_DET);
    }
  }
}

// ----- Ayrıntı (listede bir satıra dokununca) -----
static void drawOpenDetail() {
  char buf[128], age[24], wh[40];
  openDetDrawMs = millis();
  openPosDirty = false;
  openDetAprsShown = (int)aprsState;
  uiTitle(tr("OPENING"));
  openBuildList();
  const int idx = openSelIndex(), pos = openSelPos();
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("Source: APRS-Agent by TA3HX, aprsagent.com - type is its automated guess"), 240, 46);
  if (idx < 0) {
    lcd.setTextSize(2);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(tr("no longer in the list"), 240, 180);
    uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
    return;
  }
  const OpenEvt& ev = openEvts[idx];
  const uint32_t unix = (uint32_t)time(nullptr);
  const bool recent = unix >= ev.unix && unix - ev.unix < OPEN_RECENT_S;
  openAge(ev.unix, age, sizeof(age));
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  lcd.setTextColor(recent ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%s %.15s", age, ev.kind);
  lcd.drawString(buf, 20, 64);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  const time_t tt = (time_t)ev.unix;
  struct tm tmv;
  gmtime_r(&tt, &tmv);
  openWhere(idx, wh, sizeof(wh));
  snprintf(buf, sizeof(buf), tr("%04d-%02d-%02d %02d:%02d UTC - %s - %u km %s of you"), tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min,
           wh, (unsigned)ev.distKm, compass16((float)ev.bearing));
  lcd.drawString(buf, 20, 86);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (pos >= 0 && openShownRep[pos] > 0) {
    snprintf(buf, sizeof(buf), tr("the same first path was reported %d more time%s before"), openShownRep[pos], trPl(openShownRep[pos]));
    lcd.drawString(buf, 20, 100);
  }
  int known = 0;
  for (int k = 0; k < ev.nPaths && k < OPEN_NPATH; k++) {                                // yollar: gönderen > duyan igate
    const int y = OPD_Y0 + k * OPD_DY;
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s > %s", ev.p[k].from, ev.p[k].to);
    lcd.drawString(buf, 20, y);
    lcd.setTextDatum(top_right);
    snprintf(buf, sizeof(buf), "%u km", (unsigned)ev.p[k].km);
    lcd.drawString(buf, 460, y);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(1);
    const bool k1 = openStationLine(ev.p[k].from, true, buf, sizeof(buf));
    lcd.setTextColor(k1 ? green : greenDim, TFT_BLACK);
    lcd.drawString(buf, 20, y + 20);
    const bool k2 = openStationLine(ev.p[k].to, false, buf, sizeof(buf));
    lcd.setTextColor(k2 ? green : greenDim, TFT_BLACK);
    lcd.drawString(buf, 20, y + 32);
    known += (k1 ? 1 : 0) + (k2 ? 1 : 0);
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  (void)known;
  lcd.drawString(tr("sender > igate that heard it directly. Places come from the stations' own"), 240, 334);
  lcd.drawString(tr("APRS beacons, asked for on APRS-IS; a fixed station sends one in 10-30 min."), 240, 346);
  uint16_t color = green;                               // APRS-IS durumu: yerler yalnızca bağlıyken öğrenilir
  openDetAprsShown = (int)aprsState;
  if (aprsState == APRS_ONLINE && openBudSent[0])  snprintf(buf, sizeof(buf), tr("APRS-IS connected: listening for %d station%s of the openings"), openBudCount(), trPl(openBudCount()));
  else if (aprsState == APRS_ONLINE)               snprintf(buf, sizeof(buf), tr("APRS-IS connected"));
  else if (!cfgCall[0])                            { snprintf(buf, sizeof(buf), tr("places need APRS-IS: set your callsign (HOME > SETTINGS)")); color = TFT_YELLOW; }
  else if (WiFi.status() != WL_CONNECTED)          { snprintf(buf, sizeof(buf), tr("places need APRS-IS: no WiFi")); color = TFT_YELLOW; }
  else                                             snprintf(buf, sizeof(buf), tr("APRS-IS: connecting..."));
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 362);
  if (pos >= 0) snprintf(buf, sizeof(buf), tr("opening %d of %d"), pos + 1, openShownN);
  else          snprintf(buf, sizeof(buf), tr("an older report of a path that is in the list"));
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(buf, 240, 378);
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, tr("PREV"), false);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("NEXT"), false);
}

// Yeni liste geldiğinde (openService): seçili açılım hâlâ varsa sayfayı yeniler, yoksa listeye döner
static void openDetRefresh() {
  if (openSelIndex() >= 0) drawOpenDetail();
  else showScreen(SCR_HAM_OPEN);
}

static void openDetTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) {
    showScreen(SCR_HAM_OPEN);
    return;
  }
  const bool prev = inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H), next = inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H);
  if (!prev && !next) return;
  openBuildList();
  const int pos = openSelPos();
  if (pos < 0 || openShownN < 2) return;
  const int np = prev ? pos - 1 : pos + 1;
  if (np < 0 || np >= openShownN) return;               // baştan sona sarmaz
  openSelId = openEvts[openShownIdx[np]].id;
  openPage = np / OPEN_ROWS;                            // BACK'te liste aynı sayfada açılsın
  drawOpenDetail();
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_68_acilimlar() {
  static_assert(std::is_trivially_copyable<OpenPos>::value, "OpenPos PSRAM'e sifirlanarak konur");
  openPosTab = (OpenPos*)memTab((sizeof(OpenPos) * (OPEN_POS_MAX)));
  static_assert(std::is_trivially_copyable<OpenPosStored>::value, "OpenPosStored PSRAM'e sifirlanarak konur");
  mt8_st = (OpenPosStored*)memTab((sizeof(OpenPosStored) * (OPEN_POS_MAX)));
  static_assert(std::is_trivially_copyable<OpenPosStored>::value, "OpenPosStored PSRAM'e sifirlanarak konur");
  mt9_st = (OpenPosStored*)memTab((sizeof(OpenPosStored) * (OPEN_POS_MAX)));
}