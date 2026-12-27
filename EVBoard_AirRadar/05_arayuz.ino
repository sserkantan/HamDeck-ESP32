// =====================================================================================================
// MODÜL: ARAYÜZ PARÇALARI (5.78)   başlık, düğme, kutu, ayar satırı, menü kutucuğu; GÖRÜNÜM sayfası; hızlı ayar paneli
//
// Görünümün tamamı iki yerdedir: src/arayuz/arayuz.h (renkler, yazı tipleri, köşeler, yazı çizimi) ve bu dosya
// (parçaların biçimi). Sayfalar yalnızca buradaki işlevleri çağırır; bir parçanın görünümü burada değişince bütün
// sayfalarda değişir. Yeni sayfada lcd.drawRect ile kutu / düğme çizme: uiKutu, uiButton, drawValueRow, uiKutucuk kullan.
//
// GÖRÜNÜM (SCR_LOOK): SETTINGS > DISPLAY > THEME & CYCLE > LOOK ya da hızlı ayar paneli. NVS "gor":
// bit 0-1 biçim, bit 2 keskin köşe, bit 3-4 yazı tipi.
//
// HIZLI AYAR PANELİ: ekranın üst kenarından aşağı çekince açılır (hp*). Alttaki sayfa değişmez, bağlantısı ve sesi
// sürer; panel açıkken sayfa yalnızca panelin altındaki alana çizebilir (lcd.perde). Üst kenardaki dokunuş, parmak
// kalkınca (çekilmediyse) sayfaya iletilir.
// =====================================================================================================

// Tema ya da biçim değişince (setupColors çağırır)
static void uiRenkler() {
  ArayuzRenk& r = ary.renk;
  r.yuzey      = uiRgb(5, 34, 13);
  r.yuzeySonuk = uiRgb(2, 18, 6);
  r.dugme      = uiRgb(12, 62, 25);
  r.vurgu      = greenBright;
  r.vurguYazi  = uiRgb(0, 26, 4);
  r.yazi       = uiRgb(200, 250, 208);
  r.yazi2      = uiRgb(118, 214, 134);
  r.sonuk      = uiRgb(84, 158, 98);
  r.eskiParlak = greenBright; r.eskiOrta = green; r.eskiSonuk = greenDim; r.eskiKoyu = greenDark;
}

static bool uiDolgulu() {
  return ary.bicim == ARY_DOLGULU;
}

// Sayfanın dış çerçevesi (yalnızca çerçeveli biçimde)
static void uiCerceve() {
  if (!uiDolgulu()) lcd.drawRect(MARGIN, MARGIN, 470, 470, green);
}

// Bilgi kutusu / liste satırı. c, çerçeveli biçimdeki çizgi rengidir; dolgulu biçimde greenDark sönük, greenBright düğme
// yüzeyi demektir, sarı gibi anlam taşıyan renkler çerçeve olarak kalır. İçerikten ÖNCE çağrılır.
static void uiKutu(int x, int y, int w, int h, int r, uint16_t c) {
  if (!uiDolgulu()) {
    if (r > 0 && !ary.keskin) lcd.drawRoundRect(x, y, w, h, r, c); else lcd.drawRect(x, y, w, h, c);
    return;
  }
  const int k = h < 34 ? ARY_R_KUCUK : ARY_R_KUTU;
  const bool yesil = c == greenBright || c == green || c == greenDim || c == greenDark;
  lcd.kutu(x, y, w, h, k, c == greenDark ? ary.renk.yuzeySonuk : c == greenBright ? ary.renk.dugme : ary.renk.yuzey);
  if (!yesil) { if (ary.keskin) lcd.drawRect(x, y, w, h, c); else lcd.drawRoundRect(x, y, w, h, k, c); }
}

// Düğme; "active" ise vurgu rengiyle dolu. Çağıran, üstüne aynı renklerle yazabilir (klavye tuşları)
static void uiButton(int x, int y, int w, int h, const char* label, bool active) {
  lcd.setTextDatum(middle_center);
  if (uiDolgulu()) {
    const uint16_t z = active ? ary.renk.vurgu : ary.renk.dugme, c = active ? ary.renk.vurguYazi : ary.renk.yazi;
    lcd.kutu(x, y, w, h, h < 34 ? ARY_R_KUCUK : ARY_R_DUGME, z);
    if (*label) lcd.yaz(label, x + w / 2, y + h / 2, 1, !label[1] && h >= 34 && w >= 34 ? YB_20 : YB_17, c, w - 8);
    lcd.setTextColor(c, z);
  } else {
    const uint16_t z = active ? green : (uint16_t)TFT_BLACK, c = active ? (uint16_t)TFT_BLACK : greenBright;
    lcd.fillRect(x, y, w, h, z);
    lcd.yuzeyEkle(x, y, w, h, 0, z);
    lcd.drawRect(x, y, w, h, greenBright);
    if (*label) lcd.yaz(label, x + w / 2, y + h / 2, 1, YB_17, c, w - 4);
    lcd.setTextColor(c, z);
  }
  lcd.setTextSize(2);
}

// Haritanın (aprsFrame) üstündeki düğme; label boşsa yalnızca kutu
static void uiHaritaDugme(int x, int y, int w, int h, const char* label, uint16_t c) {
  if (uiDolgulu()) {
    aprsFrame.kutu(x, y, w, h, h < 34 || w < 34 ? ARY_R_KUCUK : ARY_R_DUGME, ary.renk.dugme);
    if (c != greenBright && c != greenDim) { if (ary.keskin) aprsFrame.drawRect(x, y, w, h, c); else aprsFrame.drawRoundRect(x, y, w, h, ARY_R_DUGME, c); }
  } else {
    aprsFrame.fillRect(x, y, w, h, TFT_BLACK);
    aprsFrame.drawRect(x, y, w, h, c);
  }
  if (*label) aprsFrame.yaz(label, x + w / 2, y + h / 2, 1, YB_17, aprsFrame.yaziRenk(c == greenDim ? greenBright : c), w - 6);
}

static void uiTitle(const char* title) {
  uiTitledScreen = screen;                              // etiket yeniden çizilsin
  uiBadgeKey = -1;
  lcd.fillScreen(TFT_BLACK);
  uiCerceve();
  lcd.yaz(title, 240, 24, 1, uiDolgulu() ? YB_20 : YB_17, lcd.yaziRenk(greenBright), 244);      // 244: sol üstteki etikete binmesin
  if (!uiDolgulu()) lcd.drawFastHLine(15, 44, 450, greenDark);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
}

static void uiCenterText(const char* text, int y, uint16_t color) {
  lcd.yaz(text, 240, y + 7, 1, YB_17, lcd.yaziRenk(color), 456);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(color, TFT_BLACK);
}

// Açık / kapalı anahtarı; (x, y) sağ kenarın ortası
static void uiAnahtar(int x, int y, bool on) {
  const uint16_t z = lcd.zemin(x - 4, y), c = on ? ary.renk.vurgu : ary.renk.sonuk;
  lcd.fillSmoothRoundRect(x - 44, y - 12, 44, 24, ary.keskin ? 2 : 11, c);
  if (!on) lcd.fillSmoothRoundRect(x - 42, y - 10, 40, 20, ary.keskin ? 1 : 9, z);
  if (ary.keskin) lcd.fillRect(on ? x - 21 : x - 39, y - 8, 18, 16, on ? ary.renk.vurguYazi : c);
  else lcd.halka(on ? x - 12 : x - 32, y, 8, -1, on ? ary.renk.vurguYazi : c);
}

// Etiket ve değer satırı: ON / OFF anahtar olur, sondaki ">" ok olarak çizilir
static void uiSatir(int x, int y, int w, int h, const char* label, const char* value, uint16_t valueCol) {
  if (!uiDolgulu()) {
    lcd.fillRect(x, y, w, h, TFT_BLACK);
    lcd.drawRect(x, y, w, h, greenDim);
    int b = YB_17;
    if (lcd.yaziGen(label, b) + lcd.yaziGen(value, b) > w - 36) b = YB_13;
    lcd.yaz(label, x + 12, y + h / 2, 0, b, greenBright);
    lcd.yaz(value, x + w - 12, y + h / 2, 2, b, valueCol);
    return;
  }
  lcd.kutu(x, y, w, h, ARY_R_KUTU, ary.renk.yuzey);
  char v[64];
  snprintf(v, sizeof(v), "%s", value);
  size_t n = strlen(v);
  const bool ok = n > 0 && v[n - 1] == '>';
  if (ok) { v[--n] = 0; while (n > 0 && v[n - 1] == ' ') v[--n] = 0; }
  int sag = x + w - 14;
  const int my = y + h / 2;
  if (ok) {
    lcd.drawWideLine(sag - 7, my - 6, sag - 1, my, 1.0f, ary.renk.vurgu);
    lcd.drawWideLine(sag - 1, my, sag - 7, my + 6, 1.0f, ary.renk.vurgu);
    sag -= 18;
  } else if (!strcmp(v, tr("ON")) || !strcmp(v, tr("OFF"))) {
    uiAnahtar(sag + 2, my, !strcmp(v, tr("ON")));
    sag -= 52;
  }
  int b = YB_17;
  while (b > YB_11 && lcd.yaziGen(label, b) + lcd.yaziGen(v, b) > sag - x - 26) b--;
  lcd.yaz(label, x + 14, my, 0, b, ary.renk.yazi);
  lcd.yaz(v, sag, my, 2, b, valueCol == TFT_YELLOW ? ary.renk.yazi2 : lcd.yaziRenk(valueCol));
}

static void drawValueRow(int row, const char* label, const char* value) {
  uiSatir(SET_X, SET_Y0 + row * SET_DY, SET_W, SET_H, label, value, TFT_YELLOW);
}

// Menü kutucuğu: yüzey (simgeyi çağıran çizer) ve yazılar. c: çizgi / simge rengi (sarı: dikkat)
static void uiKutucuk(int x, int y, int w, int h, uint16_t c) {
  if (!uiDolgulu()) { if (ary.keskin) lcd.drawRect(x, y, w, h, c); else lcd.drawRoundRect(x, y, w, h, 8, c); return; }
  lcd.kutu(x, y, w, h, ARY_R_KUTU + 2, ary.renk.yuzey);
  if (c == TFT_YELLOW) { if (ary.keskin) lcd.drawRect(x, y, w, h, c); else lcd.drawRoundRect(x, y, w, h, ARY_R_KUTU + 2, c); }
}
static void uiBosKutucuk(int x, int y, int w, int h) {
  if (!uiDolgulu()) uiKutucuk(x, y, w, h, greenDim);
}
static void uiKutucukYazi(int x, int y, int w, const char* name, const char* hint, uint16_t c, uint16_t hintCol) {
  lcd.yaz(name, x + w / 2, y + (hint ? 71 : 87), 1, YB_17, lcd.yaziRenk(c), w - 8);
  if (hint) lcd.yaz(hint, x + w / 2, y + 93, 1, YB_13, lcd.yaziRenk(hintCol), w - 8);
}

// ---------- GÖRÜNÜM sayfası ----------
static const char* const LOOK_STYLE[ARY_BICIM_SAYI] = {"FILLED", "OUTLINE"};
static const char* const LOOK_FONT[ARY_YAZI_SAYI] = {"MODERN", "MONO", "CLASSIC"};
enum { LSET_STYLE = 0, LSET_CORNER, LSET_FONT, LSET_THEME, LSET_ROWS };
static int lookBack = SCR_THEME;                        // BACK nereye döner

static void lookLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  const uint8_t v = prefs.getUChar("gor", 0);
  prefs.end();
  ary.bicim = (v & 3) % ARY_BICIM_SAYI;
  ary.keskin = (v & 4) != 0;
  ary.yazi = (v >> 3 & 3) % ARY_YAZI_SAYI;
}

static void lookSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("gor", (uint8_t)(ary.bicim | (ary.keskin ? 4 : 0) | ary.yazi << 3));
  prefs.end();
}

static void drawLook() {
  uiTitle(tr("LOOK"));
  drawValueRow(LSET_STYLE, tr("STYLE"), tr(LOOK_STYLE[ary.bicim]));
  drawValueRow(LSET_CORNER, tr("CORNERS"), tr(ary.keskin ? "SQUARE" : "ROUND"));
  drawValueRow(LSET_FONT, tr("FONT"), tr(LOOK_FONT[ary.yazi]));
  drawValueRow(LSET_THEME, tr("COLOUR THEME"), tr(themeName()));
  // örnek: büyük sayı, Türkçe harfler, küçük yazı, düğmeler
  uiKutu(SET_X, 262, SET_W, 122, 0, greenDim);
  lcd.yaz("145.500", 240, 288, 1, YB_36, TFT_WHITE);
  lcd.yaz("TA6SST  Ğğ İı Şş Çç Öö Üü  0123", 240, 319, 1, YB_17, lcd.yaziRenk(greenBright), SET_W - 20);
  uiButton(SET_X + 12, 338, 202, 34, tr("BUTTON"), false);
  uiButton(SET_X + 226, 338, 202, 34, tr("SELECTED"), true);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void lookTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(lookBack); return; }
  int row = -1;
  for (int i = 0; i < LSET_ROWS; i++) if (inRect(x, y, SET_X, SET_Y0 + i * SET_DY, SET_W, SET_H)) row = i;
  if (row < 0) return;
  lcd.fillScreen(TFT_BLACK);                            // (ayar flaşa yazılırken ekran titrer)
  if (row == LSET_STYLE)       ary.bicim = (uint8_t)((ary.bicim + 1) % ARY_BICIM_SAYI);
  else if (row == LSET_CORNER) ary.keskin = !ary.keskin;
  else if (row == LSET_FONT)   ary.yazi = (uint8_t)((ary.yazi + 1) % ARY_YAZI_SAYI);
  if (row == LSET_THEME) themeNext(); else lookSave();
  drawLook();
}

static void lookOpen(int back) {
  lookBack = back;
  showScreen(SCR_LOOK);
}

// ---------- hızlı ayar paneli ----------
const int HP_H = 196, HP_EDGE = 26, HP_PULL = 40;       // panelin boyu; çekmenin başladığı üst şerit; açan yol
const int HP_VOL_Y = 52, HP_VOL_H = 52, HP_BTN_Y = 118, HP_BTN_H = 48;
static uint16_t* hpArka = nullptr;                      // panelin altında kalan görüntü (PSRAM, yalnızca açıkken)
static bool     hpAcik = false, hpSesDegisti = false, hpBekle = false, hpYut = false;
static int      hpX0 = 0, hpY0 = 0, hpSon = 0;
static uint8_t  hpEskiSes = 4;                          // MUTE'tan önceki düzey
static uint32_t hpDrawMs = 0;

// Bu sayfada panel açılabilir mi (yazılan metin, gönderim, kurulum bozulmasın)
static bool hpAllowed() {
  if (wifiSetupActive || sstvTxOn || sstvTxCountMs || rdTxOn || splitScreen) return false;
  return screen != SCR_SLEEP && screen != SCR_KEYBOARD && screen != SCR_TOUCH_TEST && screen != SCR_WEB && screen != SCR_WIFI_RESULT && screen != SCR_RESET;
}

static void hpDrawVolume() {
  char s[8];
  uiButton(16, HP_VOL_Y, 74, HP_VOL_H, "-", false);
  uiButton(300, HP_VOL_Y, 74, HP_VOL_H, "+", false);
  uiButton(384, HP_VOL_Y, 80, HP_VOL_H, tr("MUTE"), sndVol == 0);
  lcd.fillRect(94, HP_VOL_Y, 202, HP_VOL_H, TFT_BLACK);
  if (sndVol == 0) lcd.yaz(tr("MUTED"), 195, HP_VOL_Y + 14, 1, YB_15, TFT_YELLOW, 190);
  else { snprintf(s, sizeof(s), "%d / 6", (int)sndVol); lcd.yaz(s, 195, HP_VOL_Y + 14, 1, YB_17, lcd.yaziRenk(greenBright)); }
  for (int i = 0; i < 6; i++) {
    const int x = 102 + i * 32;
    if (i < sndVol) lcd.fillRect(x, HP_VOL_Y + 32, 27, 12, greenBright);
    else lcd.drawRect(x, HP_VOL_Y + 32, 27, 12, greenDim);
  }
}

static void hpDrawHead() {
  char s[64];
  const time_t t = time(nullptr);
  struct tm tmv;
  lcd.fillRect(8, 8, 464, 34, TFT_BLACK);
  if (t > 1700000000 && localtime_r(&t, &tmv)) { snprintf(s, sizeof(s), "%02d:%02d", tmv.tm_hour, tmv.tm_min); lcd.yaz(s, 18, 25, 0, YB_20, lcd.yaziRenk(greenBright)); }
  const bool on = WiFi.status() == WL_CONNECTED;
  if (on) snprintf(s, sizeof(s), "%.24s  %d dBm", WiFi.SSID().c_str(), (int)WiFi.RSSI()); else snprintf(s, sizeof(s), "%s", tr("WiFi: NOT CONNECTED"));
  lcd.yaz(s, 462, 25, 2, YB_15, on ? lcd.yaziRenk(green) : uiRgb(255, 80, 80), 350);
}

static void hpDraw() {
  static const char* const AD[4] = {"SOUND", "LOOK", "SCREEN OFF", "HOME"};
  lcd.fillRect(0, 0, 480, HP_H, TFT_BLACK);
  hpDrawHead();
  hpDrawVolume();
  for (int i = 0; i < 4; i++) uiButton(16 + i * 114, HP_BTN_Y, 106, HP_BTN_H, tr(AD[i]), false);
  lcd.fillRect(200, HP_H - 16, 80, 5, greenDim);         // tutamak
  lcd.fillRect(0, HP_H - 3, 480, 3, green);
  hpDrawMs = millis();
}

// Panel çizimi perdeyi geçici olarak kaldırır
static void hpPaint(int what) {
  lcd.perde(0);
  if (what == 0) hpDraw(); else if (what == 1) hpDrawVolume(); else hpDrawHead();
  lcd.perde(HP_H);
}

static void hpOpen() {
  if (hpAcik || !hpAllowed()) return;
  hpArka = (uint16_t*)ps_malloc(480 * HP_H * 2);
  if (hpArka == nullptr) return;
  lcd.readRect(0, 0, 480, HP_H, (lgfx::rgb565_t*)hpArka);
  lcd.yuzeySakla(true);                                 // sayfanın kutuları bir kenara
  hpAcik = true;
  ary.perdeAlti = false;
  hpPaint(0);
}

// geri: alttaki sayfayı geri getir (başka sayfaya geçiliyorsa gerekmez)
static void hpClose(bool geri) {
  if (!hpAcik) return;
  hpAcik = false;
  lcd.perde(0);
  lcd.yuzeySakla(false);
  if (geri && hpArka) lcd.pushImage(0, 0, 480, HP_H, (const lgfx::rgb565_t*)hpArka);
  free(hpArka);
  hpArka = nullptr;
  if (screen == SCR_RADAR) needFullPush = true;
  // Sayfa yalnızca gerekiyorsa baştan çizilir (listelerde açık olan sayfa numarası kalsın)
  const bool yenile = ary.perdeAlti || screen == SCR_APRS || (hpSesDegisti && (screen == SCR_KIWI || screen == SCR_WEBRADIO || screen == SCR_SOUND));
  if (hpSesDegisti) {                                   // flaşa bir kez, kapanırken
    hpSesDegisti = false;
    if (kwLive()) kwVolLater();                   // (ses akarken yazma: KIWISDR / WEB RADIO çıkışta saklar)
    else if (wrLive()) wrVolLater();
    else sndSave();
  }
  if (geri && yenile && themeCanRedraw()) showScreen(screen);
}

static void hpSetVol(int v) {
  if (v < 0) v = 0;
  if (v > 6) v = 6;
  if (sndVol > 0) hpEskiSes = sndVol;
  if (v == (int)sndVol) return;
  sndVol = (uint8_t)v;
  hpSesDegisti = true;
  if (sndBegin() && !kwLive() && !wrLive() && !dmrListen) audioBeep(1319, 80);
  hpPaint(1);
}

static void hpTap(int x, int y) {
  if (y >= HP_H) { hpClose(true); return; }
  if (inRect(x, y, 16, HP_VOL_Y, 74, HP_VOL_H))        { hpSetVol(sndVol - 1); return; }
  if (inRect(x, y, 300, HP_VOL_Y, 74, HP_VOL_H))       { hpSetVol(sndVol + 1); return; }
  if (inRect(x, y, 384, HP_VOL_Y, 80, HP_VOL_H))       { hpSetVol(sndVol == 0 ? hpEskiSes : 0); return; }
  if (inRect(x, y, 98, HP_VOL_Y, 194, HP_VOL_H))       { hpSetVol((x - 102) / 32 + 1); return; }
  for (int i = 0; i < 4; i++) if (inRect(x, y, 16 + i * 114, HP_BTN_Y, 106, HP_BTN_H)) {
    const int from = screen;
    hpClose(false);
    if (i == 0)      showScreen(SCR_SOUND);
    else if (i == 1) lookOpen(from == SCR_LOOK ? lookBack : from);
    else if (i == 2) screenSleep();
    else             { endWifiSetup(); if (appMode != MODE_HOME) setMode(MODE_HOME); showScreen(SCR_HOME); }
    return;
  }
}

// pollInput'tan, her yoklamada. true: dokunuşu panel aldı, sayfaya iletilmez
static bool hpInput(bool down, bool bas, int x, int y) {
  if (bas) {
    hpYut = false;
    if (hpAcik) { hpBekle = false; hpYut = true; hpX0 = x; hpY0 = hpSon = y; return true; }
    if (y < HP_EDGE && hpAllowed()) { hpBekle = true; hpX0 = x; hpY0 = hpSon = y; return true; }
    return false;
  }
  if (down) {
    if (!hpBekle && !hpYut) return false;
    hpSon = y;
    if (hpBekle && y - hpY0 >= HP_PULL) { hpBekle = false; hpOpen(); }
    return true;
  }
  if (hpBekle) { hpBekle = false; handleTap(hpX0, hpY0); return true; }     // çekilmedi: olağan dokunuş
  if (hpYut) {
    hpYut = false;
    if (hpAcik) { if (hpY0 - hpSon >= HP_PULL) hpClose(true); else hpTap(hpX0, hpY0); }
    return true;
  }
  return false;
}

static void hpService(uint32_t now) {
  if (!hpAcik) return;
  if ((int32_t)(now - lastActivityMs) > 15000) { hpClose(true); return; }     // 15 sn dokunulmadı: kapanır
  if ((int32_t)(now - hpDrawMs) >= 1000) { hpDrawMs = now; hpPaint(2); }
}

static void memInit_05_arayuz() {
  ary.yuzey = (ArayuzYuzey*)memTab(sizeof(ArayuzYuzey) * ARY_YUZEY_SAYI);
  ary.yuzeyYedek = (ArayuzYuzey*)memTab(sizeof(ArayuzYuzey) * ARY_YUZEY_SAYI);
  ary.satir = (uint16_t*)memTab(sizeof(uint16_t) * 800);
}
