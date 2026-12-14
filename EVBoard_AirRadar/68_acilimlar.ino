// 68_acilimlar.ino - VHF / UHF OPENINGS sayfaları (v5.36): sayfalı liste ve açılım ayrıntısı
//
// Veri ve indirme ana dosyadadır (openEvts[], openParse, openRun, openService, openRequest). Burada yalnızca ekranlar var:
//   drawHamOpen / openTap          (SCR_HAM_OPEN): sayfa başına OPEN_ROWS açılım, PAGE düğmesi; satıra dokununca ayrıntı
//   drawOpenDetail / openDetTap    (SCR_HAM_OPEN_DET): bir açılımın bütün yolları; gönderen ve duyan istasyonun ülkesi,
//                                   cihaz o istasyonu APRS'te duyduysa (stations[]) yeri ve eve uzaklığı
// Akışta istasyonların konumu YOKTUR (yalnızca çağrı işareti, km ve olayın dört harfli karesi). Bir istasyonun yeri
// ancak cihazın kendi APRS tablosunda varsa yazılır; yoksa "position not known to this device" denir, tahmin edilmez.
// 5.36'ya kadar liste sayfaya sığan ilk üç açılımı gösteriyordu; saklanan 12 kaydın gerisi görünmüyordu.

const int OPEN_ROWS = 5, OPEN_Y0 = 74, OPEN_ROW_H = 56;
const int OPB_BACK_X = 16, OPB_BACK_W = 88, OPB_PAGE_X = 108, OPB_PAGE_W = 112, OPB_ALERT_X = 224, OPB_ALERT_W = 132, OPB_UPD_X = 360, OPB_UPD_W = 104;
const int OPD_Y0 = 118, OPD_DY = 52;                    // ayrıntı sayfası: yol blokları
static uint8_t  openShownIdx[OPEN_EVT_MAX];             // listede gösterilen olaylar (openEvts[] sırası)
static uint8_t  openShownRep[OPEN_EVT_MAX];             // aynı karede aynı ilk yol daha önce kaç kez bildirilmiş
static int      openShownN = 0, openPage = 0;
static uint32_t openSelId = 0;                          // ayrıntısı açık olan olayın kimliği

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
    snprintf(out, n, "near %s (%s)", pn, ev.sq);
  } else snprintf(out, n, "square %s", ev.sq);
}

// Ayrıntı sayfasındaki "FROM ..." / "TO ..." satırı. Yer yalnızca cihaz o istasyonu APRS'te duyduysa bilinir.
// true: yer yazıldı (kare, 80 km içindeyse il, eve uzaklık ve yön)
static bool openStationLine(const char* name, bool sender, char* out, size_t n) {
  const char* cty = openCountry(name);
  const char* who = sender ? "FROM" : "TO";
  char head[48];
  if (cty) snprintf(head, sizeof(head), "%-4s %s (%.20s)", who, name, cty);
  else     snprintf(head, sizeof(head), "%-4s %s", who, name);
  const int si = stations != nullptr ? aprsFindStation(name) : -1;
  if (si < 0 || (stations[si].lat == 0.0f && stations[si].lon == 0.0f)) {
    snprintf(out, n, "%s: position not known to this device", head);
    return false;
  }
  const double la = stations[si].lat, lo = stations[si].lon;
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
  snprintf(out, n, "%s: %s%s%s, %.0f km %s of you", head, g, pn[0] ? " near " : "", pn, km, compass16(bearingDeg(homeLat, homeLon, la, lo)));
  return true;
}

// ----- Liste (HAM RADIO > PROPAGATION > OPENINGS) -----
static void drawHamOpen() {
  char buf[96], age[24], wh[40];
  uiTitle("VHF / UHF OPENINGS");
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("Long direct APRS paths (144.800) beyond each igate's usual range", 240, 46);
  lcd.drawString("Source: APRS-Agent by TA3HX, aprsagent.com - type is its automated guess", 240, 58);
  openBuildList();
  const int pages = openPages();
  if (openPage >= pages) openPage = pages - 1;
  if (openPage < 0) openPage = 0;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (openCount == 0) {
    lcd.setTextSize(2);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(openFetchedUnix ? "no openings reported recently" : "", 240, 180);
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
    if (ev.nPaths > 1) snprintf(more, sizeof(more), "  + %d more path%s", ev.nPaths - 1, ev.nPaths > 2 ? "s" : "");
    if (openShownRep[k] > 0) snprintf(rep2, sizeof(rep2), "  reported %d more time%s", openShownRep[k], openShownRep[k] > 1 ? "s" : "");
    snprintf(buf, sizeof(buf), "%s%s%s", wh, more, rep2);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(buf, 20, y + 41);
    lcd.setTextDatum(top_right);
    lcd.drawString("details >", 460, y + 41);
    lcd.drawFastHLine(18, y + OPEN_ROW_H - 3, 444, greenDark);
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  uint16_t color = green;
  if (openBusy)                    snprintf(buf, sizeof(buf), "APRS-Agent: downloading...");
  else if (openFetchedUnix == 0) {
    if (openHttp != 0)             { snprintf(buf, sizeof(buf), "APRS-Agent: no data (error %d)", openHttp); color = TFT_YELLOW; }
    else                           snprintf(buf, sizeof(buf), WiFi.status() == WL_CONNECTED ? "APRS-Agent: waiting" : "APRS-Agent: needs WiFi");
  } else {
    openAge(openFetchedUnix, age, sizeof(age));
    if (openHttp != 0)             { snprintf(buf, sizeof(buf), "grid %s - last try failed (error %d) - list from %s", openGrids, openHttp, age); color = TFT_YELLOW; }
    else                           snprintf(buf, sizeof(buf), "grid %s only - %d opening%s - checked %s, every 30 min", openGrids, openShownN, openShownN == 1 ? "" : "s", age);
  }
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 372);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (openAlert) snprintf(buf, sizeof(buf), "ALERT: sound for a new opening within %s (quiet hours apply)", openAlert == 3 ? "the grid" : openAlert == 1 ? "300 km" : "1000 km");
  else snprintf(buf, sizeof(buf), "ALERT: off - checked only while this page is open");
  lcd.drawString(buf, 240, 386);
  uiButton(OPB_BACK_X, SATB_Y, OPB_BACK_W, SATB_H, "BACK", false);
  snprintf(buf, sizeof(buf), "PAGE %d/%d", openPage + 1, pages);
  uiButton(OPB_PAGE_X, SATB_Y, OPB_PAGE_W, SATB_H, buf, false);
  snprintf(buf, sizeof(buf), "ALERT %s", OPEN_ALERT_NAME[openAlert]);
  uiButton(OPB_ALERT_X, SATB_Y, OPB_ALERT_W, SATB_H, buf, false);
  uiButton(OPB_UPD_X, SATB_Y, OPB_UPD_W, SATB_H, "UPDATE", openBusy);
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
  uiTitle("OPENING");
  openBuildList();
  const int idx = openSelIndex(), pos = openSelPos();
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("Source: APRS-Agent by TA3HX, aprsagent.com - type is its automated guess", 240, 46);
  if (idx < 0) {
    lcd.setTextSize(2);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString("no longer in the list", 240, 180);
    uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, "BACK", false);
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
  snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d UTC - %s - %u km %s of you", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min,
           wh, (unsigned)ev.distKm, compass16((float)ev.bearing));
  lcd.drawString(buf, 20, 86);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (pos >= 0 && openShownRep[pos] > 0) {
    snprintf(buf, sizeof(buf), "the same first path was reported %d more time%s before", openShownRep[pos], openShownRep[pos] > 1 ? "s" : "");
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
  lcd.drawString("sender > igate that heard it directly. The feed has call signs and km only:", 240, 336);
  lcd.drawString(known ? "a place is shown when this device has heard that station on APRS." :
                         "a place appears once this device has heard that station on APRS.", 240, 348);
  if (pos >= 0) snprintf(buf, sizeof(buf), "opening %d of %d", pos + 1, openShownN);
  else          snprintf(buf, sizeof(buf), "an older report of a path that is in the list");
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(buf, 240, 376);
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, "BACK", false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, "PREV", false);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, "NEXT", false);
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
