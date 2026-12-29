// =====================================================================================================
// MODÜL: Kutulu menüler                                                               sürüm 5.24
// HOME, HAM RADIO ve HAM TOOLS'taki 3 sütunlu simgeli kutu düzeni üç menüye daha uygulanır:
//   PROPAGATION (SCR_PROP_MENU): INDICES, OPENINGS, VHF DX, AURORA; boş kutular yeni sayfalar içindir
//   SETTINGS    (SCR_COMMON):    dokuz kutu; her kutunun altında o ayarın şimdiki değeri
//   Mod menüsü  (SCR_MENU):      moda özgü sayfalar; BACK, HOME ve o modun SETTINGS'i altta düğme (5.72)
// Değer gösteren ayar listeleri (APRS SETTINGS, SOUND...) satır düzeninde kalır: kutuda değer okunmaz.
//
// Ana dosyayla bağlantısı: drawCommon -> drawCommonTiles, SCR_UNITS / SCR_TZ -> seçim sayfaları,
// SCR_COMMON dokunuşu -> commonTilesTap; drawMenu -> drawMenuTiles, SCR_MENU dokunuşu -> menuTileAt;
// SCR_PROP_MENU -> drawPropMenu / propMenuTap. Kutu geometrisi HAM RADIO ile aynıdır (hamTileX/Y).
// =====================================================================================================

// (TI_ simge numaraları ana dosyanın başındadır: 73_aprs_ag.ino da kullanır)

// Kutu simgeleri; (cx, cy) simgenin ortası
static void tileIcon(int kind, int cx, int cy, uint16_t c) {
  switch (kind) {
    case TI_WIFI:                                       // yaylar ve nokta
      for (int r = 8; r <= 22; r += 7) { lcd.drawArc(cx, cy + 12, r, r - 2, 225, 315, c); }
      lcd.fillCircle(cx, cy + 12, 3, c);
      break;
    case TI_PIN:                                        // konum iğnesi
      lcd.fillCircle(cx, cy - 6, 10, c);
      lcd.fillTriangle(cx - 9, cy - 1, cx + 9, cy - 1, cx, cy + 17, c);
      lcd.fillCircle(cx, cy - 6, 4, TFT_BLACK);
      break;
    case TI_CALL:                                       // kimlik kartı
      lcd.drawRoundRect(cx - 22, cy - 14, 44, 28, 4, c);
      lcd.fillCircle(cx - 11, cy - 3, 5, c);
      lcd.fillRect(cx - 17, cy + 4, 12, 5, c);
      lcd.drawFastHLine(cx + 1, cy - 6, 15, c); lcd.drawFastHLine(cx + 1, cy, 15, c); lcd.drawFastHLine(cx + 1, cy + 6, 10, c);
      break;
    case TI_UNITS:                                      // cetvel
      lcd.drawRect(cx - 22, cy - 8, 44, 16, c);
      for (int k = 0; k < 7; k++) lcd.drawFastVLine(cx - 18 + k * 6, cy - 8, (k & 1) ? 6 : 10, c);
      break;
    case TI_TZ:                                         // küre: meridyenler
      lcd.drawCircle(cx, cy, 17, c);
      lcd.drawEllipse(cx, cy, 8, 17, c);
      lcd.drawFastHLine(cx - 17, cy, 34, c);
      lcd.drawFastHLine(cx - 14, cy - 9, 28, c); lcd.drawFastHLine(cx - 14, cy + 9, 28, c);
      break;
    case TI_SCREEN:                                     // ekran ve ayağı
      lcd.drawRoundRect(cx - 20, cy - 15, 40, 26, 3, c);
      lcd.drawRect(cx - 19, cy - 14, 38, 24, c);
      lcd.fillRect(cx - 3, cy + 11, 6, 5, c);
      lcd.drawFastHLine(cx - 10, cy + 16, 20, c);
      break;
    case TI_THEME:                                      // yarısı dolu daire: gündüz / gece
      lcd.drawCircle(cx, cy, 16, c);
      lcd.fillArc(cx, cy, 16, 0, 90, 270, c);
      for (int k = 0; k < 4; k++) { const float a = (-60 + k * 40) * DEG_TO_RAD; lcd.drawLine(cx + (int)(cosf(a) * 19), cy + (int)(sinf(a) * 19), cx + (int)(cosf(a) * 24), cy + (int)(sinf(a) * 24), c); }
      break;
    case TI_SOUND:                                      // hoparlör ve dalgalar
      lcd.fillRect(cx - 18, cy - 5, 8, 10, c);
      lcd.fillTriangle(cx - 10, cy - 5, cx - 10, cy + 5, cx + 2, cy + 14, c);
      lcd.fillTriangle(cx - 10, cy - 5, cx + 2, cy - 14, cx + 2, cy + 14, c);
      lcd.drawArc(cx + 2, cy, 10, 8, 310, 50, c);
      lcd.drawArc(cx + 2, cy, 18, 16, 315, 45, c);
      break;
    case TI_INFO:                                       // daire içinde i
      lcd.drawCircle(cx, cy, 17, c); lcd.drawCircle(cx, cy, 16, c);
      lcd.fillCircle(cx, cy - 8, 2, c);
      lcd.fillRect(cx - 2, cy - 3, 4, 13, c);
      break;
    case TI_HOME:                                       // ev
      lcd.fillTriangle(cx - 20, cy - 2, cx + 20, cy - 2, cx, cy - 18, c);
      lcd.drawRect(cx - 13, cy - 2, 26, 18, c);
      lcd.fillRect(cx - 4, cy + 5, 8, 11, c);
      break;
    case TI_GEAR:                                       // dişli
      lcd.fillCircle(cx, cy, 12, c);
      for (int k = 0; k < 8; k++) { const float a = k * 45 * DEG_TO_RAD; lcd.fillCircle(cx + (int)lroundf(cosf(a) * 15), cy + (int)lroundf(sinf(a) * 15), 3, c); }
      lcd.fillCircle(cx, cy, 5, TFT_BLACK);
      break;
    case TI_MAIL:                                       // zarf
      lcd.drawRect(cx - 20, cy - 13, 40, 26, c);
      lcd.drawLine(cx - 20, cy - 13, cx, cy + 2, c); lcd.drawLine(cx + 19, cy - 13, cx, cy + 2, c);
      break;
    case TI_WAVE:                                       // ses dalgası (AFSK)
      for (int k = -20; k < 20; k++) lcd.drawLine(cx + k, cy + (int)lroundf(sinf(k * 0.45f) * (k < 0 ? 12 : 6)), cx + k + 1, cy + (int)lroundf(sinf((k + 1) * 0.45f) * (k + 1 < 0 ? 12 : 6)), c);
      lcd.drawFastHLine(cx - 22, cy + 16, 44, c);
      break;
    case TI_LIST:                                       // liste
      for (int k = 0; k < 4; k++) { lcd.fillRect(cx - 20, cy - 14 + k * 9, 4, 4, c); lcd.drawFastHLine(cx - 12, cy - 12 + k * 9, 32, c); }
      break;
    case TI_CLOUD:                                      // bulut (meydan hava raporu)
      lcd.fillCircle(cx - 9, cy + 2, 8, c); lcd.fillCircle(cx + 1, cy - 5, 10, c); lcd.fillCircle(cx + 11, cy + 3, 7, c);
      lcd.fillRect(cx - 9, cy + 2, 21, 9, c);
      break;
    case TI_SUN:                                        // güneş (SFI, Kp)
      lcd.fillCircle(cx, cy, 9, c);
      for (int k = 0; k < 8; k++) { const float a = k * 45 * DEG_TO_RAD; lcd.drawLine(cx + (int)(cosf(a) * 13), cy + (int)(sinf(a) * 13), cx + (int)(cosf(a) * 20), cy + (int)(sinf(a) * 20), c); }
      break;
    case TI_OPEN:                                       // iki istasyon ve aradaki yay (açılım)
      lcd.fillCircle(cx - 18, cy + 10, 3, c); lcd.fillCircle(cx + 18, cy + 10, 3, c);
      lcd.drawArc(cx, cy + 22, 24, 22, 210, 330, c);
      lcd.drawArc(cx, cy + 22, 34, 32, 225, 315, c);
      break;
    case TI_VHF:                                        // yagi anten
      lcd.drawFastHLine(cx - 20, cy, 40, c); lcd.drawFastHLine(cx - 20, cy + 1, 40, c);
      for (int k = 0; k < 5; k++) lcd.drawFastVLine(cx - 18 + k * 9, cy - (14 - k * 2), 2 * (14 - k * 2), c);
      break;
    case TI_ALL:                                        // dört panel
      for (int k = 0; k < 4; k++) lcd.drawRoundRect(cx - 20 + (k % 2) * 21, cy - 16 + (k / 2) * 17, 19, 15, 2, c);
      lcd.fillRect(cx - 16, cy - 12, 11, 7, c);
      break;
    case TI_LINK:                                       // üç istasyon ve aralarındaki bağlantılar
      lcd.drawLine(cx - 16, cy + 10, cx, cy - 12, c); lcd.drawLine(cx, cy - 12, cx + 17, cy + 6, c); lcd.drawLine(cx - 16, cy + 10, cx + 17, cy + 6, c);
      lcd.fillCircle(cx - 16, cy + 10, 4, c); lcd.fillCircle(cx, cy - 12, 4, c); lcd.fillCircle(cx + 17, cy + 6, 4, c);
      break;
    case TI_MOON:                                       // hilal
      lcd.fillCircle(cx, cy, 16, c);
      lcd.fillCircle(cx + 8, cy - 4, 14, TFT_BLACK);
      break;
    case TI_BALLOON:                                    // balon, ipi ve sondası
      lcd.drawCircle(cx, cy - 6, 12, c); lcd.drawCircle(cx, cy - 6, 11, c);
      lcd.drawFastVLine(cx, cy + 6, 8, c);
      lcd.fillRect(cx - 4, cy + 13, 8, 6, c);
      break;
    default:                                            // TI_AURORA: perdeler
      for (int k = 0; k < 5; k++) { const int x = cx - 18 + k * 9; lcd.drawLine(x, cy - 14 + (k & 1) * 4, x + 3, cy + 14 - (k % 3) * 3, c); lcd.drawLine(x + 1, cy - 14 + (k & 1) * 4, x + 4, cy + 14 - (k % 3) * 3, c); }
      lcd.drawArc(cx, cy + 34, 38, 36, 245, 295, c);
      break;
  }
}

// Bir kutu: çerçeve, simge, ad, alt satır. y0: ızgaranın üst kenarı (HAM_Y0 ya da mod menüsünde daha aşağı)
static void tileBox(int i, int y0, int icon, const char* name, const char* hint, uint16_t hintCol, bool lit) {
  const int x = hamTileX(i), y = y0 + (i / HAM_COLS) * HAM_DY;
  lcd.fillRect(x, y, HAM_W, HAM_H, TFT_BLACK);
  if (icon < 0) { uiBosKutucuk(x, y, HAM_W, HAM_H); return; }                 // boş kutu
  const uint16_t c = lit ? (uint16_t)TFT_YELLOW : greenBright;
  uiKutucuk(x, y, HAM_W, HAM_H, c);
  ary.ince = true;
  tileIcon(icon, x + HAM_W / 2, y + 34, c);
  ary.ince = false;
  uiKutucukYazi(x, y, HAM_W, name, hint, c, hintCol);
}

static int tileAt(int x, int y, int y0, int count) {
  for (int i = 0; i < count; i++) if (inRect(x, y, hamTileX(i), y0 + (i / HAM_COLS) * HAM_DY, HAM_W, HAM_H)) return i;
  return -1;
}

// ---------- PROPAGATION ----------
const int PM_ITEMS = 7;                                 // 5.49: yedi kutu. IONOSONDE: HF INDICES sayfasında; WEATHER: STATION sayfasında; RF LINKS: APRS > NETWORK

static void drawPropMenu() {
  char h[32];
  uiTitle(tr("PROPAGATION"));
  const float kp = propKpCount > 0 ? propKp[propKpCount - 1] : NAN;
  if (!isnan(propSfi) && !isnan(kp)) snprintf(h, sizeof(h), "SFI %.0f  Kp %.1f", propSfi, kp); else snprintf(h, sizeof(h), tr("SFI, Kp, HF bands"));
  tileBox(0, HAM_Y0, TI_ALL, tr("ALL VIEW"), tr("everything on one page"), green, false);
  { char xr[112];                                       // X-ışını patlaması (M5 ve üstü, son bir saat): kutu sarı
    if (propXrayLine(xr, sizeof(xr)) >= 3) { snprintf(h, sizeof(h), tr("X-RAY %s: HF fade-out"), propXrNow); tileBox(1, HAM_Y0, TI_SUN, tr("HF INDICES"), h, TFT_YELLOW, true); }
    else tileBox(1, HAM_Y0, TI_SUN, tr("HF INDICES"), h, green, false); }
  tileBox(2, HAM_Y0, TI_WAVE, tr("BEACONS"), tr("NCDXF / IARU beacons"), green, false);
  const bool openNow = openRecentNear();
  tileBox(3, HAM_Y0, TI_OPEN, tr("OPENINGS"), openNow ? tr("opening near you") : tr("VHF / UHF, APRS paths"), openNow ? (uint16_t)TFT_YELLOW : green, openNow);
  const int lv = vhfLevel[0] > vhfLevel[1] ? vhfLevel[0] : vhfLevel[1];
  if (lv > 0) snprintf(h, sizeof(h), "%s %s", vhfLevel[0] >= vhfLevel[1] ? "6 m" : "2 m", lv == 2 ? tr("OPEN") : tr("active")); else snprintf(h, sizeof(h), tr("6 m / 2 m, tropo"));
  tileBox(4, HAM_Y0, TI_VHF, tr("VHF DX"), h, lv > 0 ? (uint16_t)TFT_YELLOW : green, lv == 2);
  tileBox(5, HAM_Y0, TI_AURORA, tr("AURORA"), tr("oval and Kp now"), green, false);
  moonTileHint(h, sizeof(h));                           // (79_yayilim_ozet.ino)
  tileBox(6, HAM_Y0, TI_MOON, tr("MOON / EME"), h, green, false);
  for (int i = PM_ITEMS; i < 9; i++) tileBox(i, HAM_Y0, -1, "", "", green, false);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void propMenuTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_HAM); return; }
  switch (tileAt(x, y, HAM_Y0, PM_ITEMS)) {
    case 0: showScreen(SCR_PROP_ALL);    break;
    case 1: showScreen(SCR_HAM_PROP);    break;         // IONOSONDE düğmesi bu sayfada
    case 2: showScreen(SCR_HAM_BEACONS); break;
    case 3: showScreen(SCR_HAM_OPEN);    break;
    case 4: showScreen(SCR_HAM_VHFDX);   break;
    case 5: showScreen(SCR_HAM_AURORA);  break;
    case 6: showScreen(SCR_MOON);        break;
    default: break;
  }
}

// ---------- DX & LOG (HAM RADIO > DX & LOG) ----------                                sürüm 5.49
// DX CLUSTER, POTA, LOGBOOK ve PREFIX tek öbek: küme "yeni ülke" için deftere bakar, PREFIX aynı işin başvurusudur.
const int DXMENU_ITEMS = 5;

static void drawDxMenu() {
  static const char* const NAMES[DXMENU_ITEMS] = {"DX CLUSTER", "POTA", "LOGBOOK", "PREFIX", "KIWISDR"};
  static const char* const HINT[DXMENU_ITEMS] = {"live DX, RBN, watch", "parks on the air now", "your contacts, ADIF", "callsign to country", "listen to HF online"};
  uiTitle(tr("DX & LOG"));
  for (int i = 0; i < 9; i++) {
    const int x = hamTileX(i), y = hamTileY(i);
    if (i >= DXMENU_ITEMS) { uiBosKutucuk(x, y, HAM_W, HAM_H); continue; }   // boş kutu
    uiKutucuk(x, y, HAM_W, HAM_H, greenBright);
    ary.ince = true;
    const int cx = x + HAM_W / 2, cy = y + 34;
    if (i == 0)      drawHamIcon(9, cx, cy, greenBright);
    else if (i == 1) drawPotaIcon(cx, cy, greenBright);
    else if (i == 2) drawHamIcon(6, cx, cy, greenBright);
    else if (i == 3) drawToolIcon(5, cx, cy, greenBright);
    else             tileIcon(TI_WAVE, cx, cy, greenBright);
    ary.ince = false;
    uiKutucukYazi(x, y, HAM_W, tr(NAMES[i]), tr(HINT[i]), greenBright, green);
  }
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void dxMenuTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_HAM); return; }
  switch (tileAt(x, y, HAM_Y0, DXMENU_ITEMS)) {
    case 0: dxcPage = 0; showScreen(SCR_DXC); break;
    case 1: potaPage = 0; showScreen(SCR_SPOTS); break;
    case 2: qsoPage = 0; showScreen(SCR_LOG); break;
    case 3: showScreen(SCR_HAM_PREFIX); break;
    case 4: kwOpen(); break;                             // KiwiSDR dinleme (85_kiwisdr.ino)
    default: break;
  }
}

// ---------- SETTINGS ----------
// 5.49: yedi kutu = CSET_WIFI..CSET_SOUND (ortak ayar sırası). THEME & CYCLE, DISPLAY sayfasındaki düğmedir; SYS INFO alttaki düğme.
static void drawCommonTile(int i) {
  char h[32];
  switch (i) {
    case 0:
      if (WiFi.status() == WL_CONNECTED) { snprintf(h, sizeof(h), "%.22s", WiFi.SSID().c_str()); tileBox(i, HAM_Y0, TI_WIFI, tr("WIFI"), h, green, false); }
      else tileBox(i, HAM_Y0, TI_WIFI, tr("WIFI"), tr("not connected"), TFT_YELLOW, false);
      break;
    case 1: snprintf(h, sizeof(h), "%.22s", homeName); tileBox(i, HAM_Y0, TI_PIN, tr("LOCATION"), h, green, false); break;
    case 2: {                                             // 5.56: CALLSIGN kutusu ACCOUNTS oldu (59_hesaplar.ino)
      const bool allSet = accTileHint(h, sizeof(h));
      tileBox(i, HAM_Y0, TI_CALL, tr("ACCOUNTS"), h, allSet ? green : (uint16_t)TFT_YELLOW, false);
      break;
    }
    case 3: tileBox(i, HAM_Y0, TI_UNITS, tr("UNITS"), unitPreset() >= 0 ? UNIT_PRESET_NAME[unitPreset()] : tr("custom"), green, false); break;
    case 4: {
      const int idx = tzPresetIndex();
      if (idx >= 0) snprintf(h, sizeof(h), "%.22s", TZ_PRESETS[idx].label); else snprintf(h, sizeof(h), "%.14s", tzInfo);
      tileBox(i, HAM_Y0, TI_TZ, tr("TIME ZONE"), h, green, false);
      break;
    }
    case 5:
      if (SLEEP_MIN[sleepIdx] == 0) snprintf(h, sizeof(h), tr("screen always on")); else snprintf(h, sizeof(h), tr("screen off: %d min"), (int)SLEEP_MIN[sleepIdx]);
      tileBox(i, HAM_Y0, TI_SCREEN, tr("DISPLAY"), h, green, false);
      break;
    case 6:
      if (sndVol == 0) tileBox(i, HAM_Y0, TI_SOUND, tr("SOUND"), tr("muted"), TFT_YELLOW, false);
      else { snprintf(h, sizeof(h), tr("volume %d of 6"), (int)sndVol); tileBox(i, HAM_Y0, TI_SOUND, tr("SOUND"), h, green, false); }
      break;
    case 7: {                                             // 5.53: yardımcı kart (58_yardimci_kart.ino); sekizinci kutu
      const bool up = hkTileHint(h, sizeof(h));
      tileBox(i, HAM_Y0, TI_WAVE, tr("C6 BOARD"), h, up ? greenBright : green, false);
      break;
    }
    default: tileBox(i, HAM_Y0, -1, "", "", green, false); break;                  // boş kutu
  }
}

static void drawCommonTiles() {
  for (int i = 0; i < 9; i++) drawCommonTile(i);
}

static void commonTilesTap(int x, int y) {
  const int i = tileAt(x, y, HAM_Y0, 9);
  if (i < 0) return;
  if (i == 7) { showScreen(SCR_HELPER); return; }
  if (i < CSET_ROWS) commonTap(i);
}

// ---------- SETTINGS > UNITS ve TIME ZONE: seçim sayfaları ----------
// Eskiden kutuya her dokunuş sıradaki seçeneğe geçiyordu; yanlışlıkla dokunulunca değişiklik fark edilmiyordu.
// Şimdi kutu yalnızca sayfayı açar. Seçilen kutu dolu çizilir, sayfa BACK'e kadar açık kalır.
const int UPK_Y0 = 88, UPK_H = 84, UPK_DY = 98;         // UNITS: alt alta üç kutu
const int TPK_Y0 = 54, TPK_H = 60, TPK_DY = 68, TPK_W = 214, TPK_DX = 226;   // TIME ZONE: iki sütun, beş sıra

static void pickBox(int x, int y, int w, int h, const char* name, const char* sub, bool sel) {
  uiButton(x, y, w, h, "", sel);
  const uint16_t c = !sel ? lcd.yaziRenk(greenBright) : uiDolgulu() ? ary.renk.vurguYazi : (uint16_t)TFT_BLACK;
  lcd.yaz(name, x + w / 2, y + h / 2 - 11, 1, YB_17, c, w - 12);
  lcd.yaz(sub, x + w / 2, y + h / 2 + 13, 1, YB_13, c, w - 12);
}

static void drawUnitsPick() {
  static const char* const SUB[UNIT_PRESETS] = {"kilometres, feet, knots", "nautical miles, feet, knots", "kilometres, metres, km/h"};
  uiTitle(tr("UNITS"));
  uiCenterText(tr("distance / altitude / speed"), 58, green);
  const int cur = unitPreset();
  for (int i = 0; i < UNIT_PRESETS; i++) pickBox(SET_X, UPK_Y0 + i * UPK_DY, SET_W, UPK_H, UNIT_PRESET_NAME[i], tr(SUB[i]), i == cur);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void unitsPickTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_COMMON); return; }
  for (int i = 0; i < UNIT_PRESETS; i++) {
    if (!inRect(x, y, SET_X, UPK_Y0 + i * UPK_DY, SET_W, UPK_H)) continue;
    if (i == unitPreset()) return;                      // zaten seçili: flaşa yazma
    lcd.fillScreen(TFT_BLACK);                          // (ayar flaşa yazılırken ekran titrer)
    // Mesafe birimi değişiyorsa radarın menzili de değişir ve veri yenilenir
    if (UNIT_PRESET[i][0] != unitDist) applyRange(rangeIdx, UNIT_PRESET[i][0]);
    unitAlt = UNIT_PRESET[i][1];
    unitSpd = UNIT_PRESET[i][2];
    saveSettings();
    drawUnitsPick();
    return;
  }
}

static void drawTzPick() {
  static const char* const PLACE[] = {"Turkey", "universal time", "Central Europe", "United Kingdom", "US Eastern", "US Central", "US Mountain", "US Pacific", "Japan", "Eastern Australia"};
  static_assert(sizeof(PLACE) / sizeof(PLACE[0]) == TZ_PRESET_COUNT && TZ_PRESET_COUNT <= 10, "TZ_PRESETS ile ayni sira; sayfaya 10 kutu sigar");
  uiTitle(tr("TIME ZONE"));
  const int cur = tzPresetIndex();                      // -1: web panelinden özel dize; hiçbir kutu dolu olmaz
  for (int i = 0; i < TZ_PRESET_COUNT; i++) {
    pickBox(SET_X + (i % 2) * TPK_DX, TPK_Y0 + (i / 2) * TPK_DY, TPK_W, TPK_H, TZ_PRESETS[i].label, tr(PLACE[i]), i == cur);
  }
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void tzPickTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_COMMON); return; }
  for (int i = 0; i < TZ_PRESET_COUNT; i++) {
    if (!inRect(x, y, SET_X + (i % 2) * TPK_DX, TPK_Y0 + (i / 2) * TPK_DY, TPK_W, TPK_H)) continue;
    if (i == tzPresetIndex()) return;
    lcd.fillScreen(TFT_BLACK);
    applyTimezone(TZ_PRESETS[i].posix);
    saveSettings();
    drawTzPick();
    return;
  }
}

// ---------- Mod menüsü ----------
const int MT_Y0 = 142;                                  // WiFi durum satırlarının altı; iki sıra kutu (en çok altı)

// menuItems() listesindeki sayfalar kutu; BACK, HOME ve SETTINGS alttaki üç düğmedir (5.72; ondan önce HOME ve SETTINGS da kutuydu).
// Kendi sayfası olmayan modlarda (DMR, uydu) boş kutu çizilmez.
static bool menuIsTile(int id) {
  return id != MI_BACK && id != MI_HOME && id != MI_SETTINGS;
}

static void drawMenuTiles() {
  int ids[6];
  char h[32];
  const int n = menuItems(ids);
  int t = 0;
  for (int i = 0; i < n; i++) {
    if (!menuIsTile(ids[i])) continue;
    switch (ids[i]) {
      case MI_MESSAGES: { const int u = msgUnread(); if (u > 0) snprintf(h, sizeof(h), tr("%d new"), u); else snprintf(h, sizeof(h), tr("inbox and sent"));
                        tileBox(t, MT_Y0, TI_MAIL, tr("MESSAGES"), h, u > 0 ? (uint16_t)TFT_YELLOW : green, u > 0); break; }
      case MI_AFSK:     tileBox(t, MT_Y0, TI_WAVE, tr("RF DECODER"), tr("AFSK from the radio"), green, false); break;
      case MI_RFLINKS:  { int farN, lg; rfLinksStats(farN, lg); aprsNetTileHint(h, sizeof(h)); tileBox(t, MT_Y0, TI_LINK, tr("NETWORK"), h, farN ? (uint16_t)TFT_YELLOW : green, false); break; }
      case MI_PACKETS:  tileBox(t, MT_Y0, TI_LIST, tr("PACKET LOG"), tr("what the mesh sends"), green, false); break;
      case MI_GLIDERS:  ognTileHint(h, sizeof(h)); tileBox(t, MT_Y0, TI_VHF, tr("GLIDERS"), h, green, false); break;
      case MI_BALLOONS: sondeTileHint(h, sizeof(h)); tileBox(t, MT_Y0, TI_BALLOON, tr("BALLOONS"), h, green, false); break;
      default:          tileBox(t, MT_Y0, TI_CLOUD, tr("AIRPORT WX"), tr("METAR and TAF"), green, false); break;
    }
    t++;
  }
  for (; t > 0 && t < 6; t++) tileBox(t, MT_Y0, -1, "", "", green, false);
  uiButton(SP3_BACK_X, MB_Y, SP3_W, MB_H, tr("BACK"), false);
  uiButton(SP3_DOP_X, MB_Y, SP3_W, MB_H, tr("HOME"), false);
  uiButton(SP3_ALARM_X, MB_Y, SP3_W, MB_H, tr("SETTINGS"), false);
}

// Dokunulan öğenin menuItems() listesindeki sırası (yoksa -1)
static int menuTileAt(int x, int y) {
  int ids[6];
  const int n = menuItems(ids);
  const int btn = inRect(x, y, SP3_BACK_X, MB_Y, SP3_W, MB_H) ? MI_BACK : inRect(x, y, SP3_DOP_X, MB_Y, SP3_W, MB_H) ? MI_HOME : inRect(x, y, SP3_ALARM_X, MB_Y, SP3_W, MB_H) ? MI_SETTINGS : -1;
  if (btn >= 0) { for (int i = 0; i < n; i++) if (ids[i] == btn) return i; return -1; }
  const int hit = tileAt(x, y, MT_Y0, 6);
  if (hit < 0) return -1;
  int t = 0;
  for (int i = 0; i < n; i++) { if (!menuIsTile(ids[i])) continue; if (t == hit) return i; t++; }
  return -1;
}
