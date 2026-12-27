// =====================================================================================================
// MODÜL: Tema ve otomatik sayfa döngüsü (HOME > SETTINGS > SCREEN & LED > THEME & CYCLE)   sürüm 5.23
//
// TEMA: GREEN (özgün), AMBER, RED (gece: karanlıkta göz kamaştırmayan kırmızı tonlar), AUTO NIGHT
// (konumunuzda güneş battıktan doğana kadar RED, gündüz GREEN; saat bilinmiyorsa GREEN).
// Renklerin kendisi ana dosyadaki süzgeçten geçer (uiTintRgb / uiRgb / TFT_WHITE, TFT_YELLOW, TFT_CYAN
// tanımları); burası yalnızca seçimi, kaydı ve geçişi yönetir.
//
// OTOMATİK DÖNGÜ: masada istasyon ekranı olarak kullanırken seçilen sayfalar arasında 15 / 30 / 60
// saniyede bir geçer. Dokunuş ya da BOOT döngüyü 2 dakika duraklatır. Döngü yalnızca döngüdeki bir
// sayfada ya da HOME'dayken çalışır (ayar, klavye, defter gibi sayfalardayken kullanıcıyı çekip almaz);
// ekran uykudayken, WiFi kurulurken, SSTV gönderirken ve DMR modunda çalışmaz.
// Mod değiştiren adımlar (RADAR, APRS, SATELLITES, MESH) o modun bağlantısını açar; önceki modunki kapanır
// (APRS ve MESH için BACKGROUND ayarı açıksa bağlantı sürer).
//
// Ana dosyayla bağlantısı: themeLoad (setup, renklerden önce), themeService (loop), drawTheme / themeTap
// (SCR_THEME), SCREEN & LED sayfasındaki "THEME & CYCLE" düğmesi.
// =====================================================================================================

static uint8_t themeSel = THEME_GREEN;                  // NVS "theme": seçilen (AUTO dahil)
static const char* const THEME_NAME[THEME_COUNT] = {"GREEN", "AMBER", "RED (NIGHT)", "AUTO NIGHT"};

const int CYC_N = 8;
static const char* const CYC_NAME[CYC_N] = {"CLOCK", "PROP", "VHF DX", "DXC", "RADAR", "APRS", "SAT", "MESH"};
static const uint8_t CYC_MODE[CYC_N] = {MODE_HOME, MODE_HOME, MODE_HOME, MODE_HOME, MODE_RADAR, MODE_APRS, MODE_SAT, MODE_MESH};
static const int16_t CYC_SCREEN[CYC_N] = {SCR_HAM_CLOCK, SCR_PROP_ALL, SCR_HAM_VHFDX, SCR_DXC, SCR_RADAR, SCR_APRS, SCR_SAT, SCR_MESH};
static const uint8_t CYC_SEC[4] = {0, 15, 30, 60};
static uint8_t  cycIdx = 0;                             // NVS "acyc": CYC_SEC dizini (0 kapalı)
static uint8_t  cycMask = 0x0F;                         // NVS "acmsk": döngüdeki sayfalar (varsayılan: dört HAM sayfası)
static int      cycPos = -1;                            // son gösterilen döngü adımı
static uint32_t cycLastMs = 0, themeCheckMs = 0;
static bool     themePending = false;                   // tema değişti ama o sayfa yeniden çizilemedi: ilk fırsatta
const uint32_t  CYC_PAUSE_MS = 120000UL;                // dokunuştan sonra bekleme

const int TH_GRID_Y = 190, TH_BTN_W = 104, TH_BTN_H = 48, TH_BTN_DX = 112, TH_BTN_DY = 58;

// Seçime ve (AUTO ise) güneşe göre o an geçerli tema
static uint8_t themeEffective() {
  if (themeSel != THEME_AUTO) return themeSel;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL) return THEME_GREEN;          // saat bilinmiyor
  uint32_t rise = 0, set = 0;
  if (!sunRiseSet((double)unix, homeLat, homeLon, rise, set)) return THEME_GREEN;   // (kutup gündüzü / gecesi: hesap yok)
  return (unix >= rise && unix < set) ? THEME_GREEN : THEME_RED;
}

// Bu sayfa şu an baştan çizilebilir mi (yazılan metin, dinleme ya da gönderim bozulmasın)
static bool themeCanRedraw() {
  if (wifiSetupActive || sstvTxOn || sstvTxCountMs) return false;
  switch (screen) {
    case SCR_KEYBOARD: case SCR_SLEEP: case SCR_WEB: case SCR_TOUCH_TEST:
    case SCR_HAM_CWRX: case SCR_HAM_DTMF: case SCR_HAM_SSTV: case SCR_SSTV_GAL: case SCR_SSTV_VIEW: case SCR_SSTV_SEND: case SCR_APRS_RF:
      return false;
    default: return true;
  }
}

// Temayı uygular: renkler ve radar paleti yeniden kurulur, harita yeniden boyanır
static void themeApply(uint8_t eff, bool redraw) {
  if (eff == uiTheme) return;
  uiTheme = eff;
  setupColors();
  setupPalette();
  mapBuiltZoom = -1;                                    // APRS taban haritası yeni tonla yeniden kurulsun
  uiBadgeKey = -1;
  Serial.printf("Tema: %s\n", THEME_NAME[eff]);
  if (!redraw) return;
  if (themeCanRedraw()) { themePending = false; showScreen(screen); }
  else themePending = true;
}

// setup'tan, renkler kurulmadan önce
static void themeLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  themeSel = prefs.getUChar("theme", THEME_GREEN) % THEME_COUNT;
  cycIdx = prefs.getUChar("acyc", 0) % 4;
  cycMask = prefs.getUChar("acmsk", 0x0F);
  prefs.end();
  uiTheme = themeSel == THEME_AUTO ? (uint8_t)THEME_GREEN : themeSel;       // (AUTO: saat gelince themeService geçirir)
}

static void themeSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("theme", themeSel);
  prefs.putUChar("acyc", cycIdx);
  prefs.putUChar("acmsk", cycMask);
  prefs.end();
}

// Döngü şu an bu sayfadan ayrılabilir mi
static bool cycAllowed() {
  if (CYC_SEC[cycIdx] == 0 || cycMask == 0) return false;
  if (wifiSetupActive || sstvTxOn || sstvTxCountMs || appMode == MODE_DMR) return false;
  if (screen == SCR_HOME) return true;
  for (int i = 0; i < CYC_N; i++) if ((cycMask >> i & 1) && screen == CYC_SCREEN[i] && appMode == CYC_MODE[i]) return true;
  return false;
}

static void cycStep() {
  for (int k = 1; k <= CYC_N; k++) {
    const int i = (cycPos + k + CYC_N) % CYC_N;
    if (!(cycMask >> i & 1)) continue;
    if (i == cycPos && screen == CYC_SCREEN[i]) return; // tek sayfa seçili: yerinde kal
    cycPos = i;
    if (CYC_SCREEN[i] == SCR_DXC) dxcPage = 0;
    if (appMode != CYC_MODE[i]) { setMode(CYC_MODE[i]); if (screen != CYC_SCREEN[i]) showScreen(CYC_SCREEN[i]); }
    else showScreen(CYC_SCREEN[i]);
    return;
  }
}

// Ana döngüden
static void themeService(uint32_t now) {
  if (now - themeCheckMs >= 20000UL || themeCheckMs == 0) {              // AUTO NIGHT: 20 saniyede bir bak
    themeCheckMs = now ? now : 1;
    themeApply(themeEffective(), true);
  }
  if (themePending && themeCanRedraw()) { themePending = false; showScreen(screen); }
  if (!cycAllowed()) { cycLastMs = now; return; }
  if ((int32_t)(now - lastActivityMs) >= 0 && now - lastActivityMs < CYC_PAUSE_MS && lastActivityMs != 0) { cycLastMs = now; return; }   // dokunuştan sonra bekle
  if (now - cycLastMs < (uint32_t)CYC_SEC[cycIdx] * 1000UL) return;
  cycLastMs = now;
  cycStep();
}

static void drawTheme() {
  char v[20];
  uiTitle(tr("THEME & CYCLE"));
  drawValueRow(0, tr("COLOUR THEME"), tr(THEME_NAME[themeSel]));
  if (CYC_SEC[cycIdx] == 0) snprintf(v, sizeof(v), tr("OFF")); else snprintf(v, sizeof(v), tr("EVERY %d S"), (int)CYC_SEC[cycIdx]);
  drawValueRow(1, tr("AUTO CYCLE"), v);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("pages in the cycle (tap to switch on or off):"), 240, TH_GRID_Y - 18);
  for (int i = 0; i < CYC_N; i++) uiButton(20 + (i % 4) * TH_BTN_DX, TH_GRID_Y + (i / 4) * TH_BTN_DY, TH_BTN_W, TH_BTN_H, tr(CYC_NAME[i]), (cycMask >> i & 1) != 0);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("AUTO NIGHT: red from sunset to sunrise at your location, green by day"), 240, 316);
  lcd.drawString(tr("the cycle starts from HOME or any page in it; a touch pauses it for 2 minutes"), 240, 332);
  lcd.drawString(tr("RADAR / APRS / SAT / MESH switch the mode: its connection opens,"), 240, 348);
  lcd.drawString(tr("the previous mode's closes (unless its BACKGROUND setting is on)"), 240, 362);
  lcd.drawString(tr("pictures (SSTV) keep their own colours"), 240, 380);
  uiButton(XSET_BACK_X, SET_BACK_Y, XSET_BTN_W, SET_BACK_H, tr("BACK"), false);
  uiButton(XSET_THEME_X, SET_BACK_Y, XSET_BTN_W, SET_BACK_H, tr("LOOK"), false);      // biçim, köşe, yazı tipi (05_arayuz.ino)
}

static void themeTap(int x, int y) {
  if (inRect(x, y, XSET_BACK_X, SET_BACK_Y, XSET_BTN_W, SET_BACK_H)) { showScreen(SCR_SCREEN_LED); return; }
  if (inRect(x, y, XSET_THEME_X, SET_BACK_Y, XSET_BTN_W, SET_BACK_H)) { lookOpen(SCR_THEME); return; }
  bool changed = false;
  if (inRect(x, y, SET_X, SET_Y0, SET_W, SET_H)) { themeSel = (uint8_t)((themeSel + 1) % THEME_COUNT); changed = true; }
  else if (inRect(x, y, SET_X, SET_Y0 + SET_DY, SET_W, SET_H)) { cycIdx = (uint8_t)((cycIdx + 1) % 4); cycPos = -1; changed = true; }
  else for (int i = 0; i < CYC_N; i++)
    if (inRect(x, y, 20 + (i % 4) * TH_BTN_DX, TH_GRID_Y + (i / 4) * TH_BTN_DY, TH_BTN_W, TH_BTN_H)) { cycMask ^= (uint8_t)(1 << i); changed = true; }
  if (!changed) return;
  lcd.fillScreen(TFT_BLACK);                            // (ayar flaşa yazılırken ekran titrer)
  themeSave();
  themeApply(themeEffective(), false);
  drawTheme();
}

// GÖRÜNÜM sayfası için (05_arayuz.ino bu dosyadan önce birleşir, themeSel'i göremez)
static const char* themeName() {
  return THEME_NAME[themeSel];
}
static void themeNext() {
  themeSel = (uint8_t)((themeSel + 1) % THEME_COUNT);
  themeSave();
  themeApply(themeEffective(), false);
}
