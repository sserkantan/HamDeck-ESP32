// =====================================================================================================
// MODÜL: Uydu haritası ve karşı istasyon (SATELLITES > uydu > MAP)                       sürüm 5.27
// SCR_SAT_MAP: dünya haritasında uydunun altındaki nokta, kapsama alanı (footprint: uydunun ufkun
// üstünde göründüğü bölge), yer izi (yaklaşık bir tur) ve seçili geçişin parçası.
//
// Karşı istasyon (DX LOC): bir lokatör girilir; seçili geçişte iki istasyonun da uyduyu ufkun üstünde
// gördüğü ortak süre ve listedeki geçişler içinde ilk ortak geçiş bulunur. Hesap geometriktir: 0 derece
// ufuk, dağlar ve binalar sayılmaz. Karşı istasyonun yüksekliği 0 m alınır.
//
// Güneşin gökyüzündeki yeri (sunAzEl) geçiş sayfasındaki gökyüzü çiziminde de kullanılır.
// Fikir: Look4Sat ve Gpredict'teki harita / footprint görünümü (kod alınmadı).
//
// Ana dosyayla bağlantısı: drawSatMap (showScreen), satMapTap (dokunma), satMapTick (saniyede bir),
// satDxKeyboardDone (KB_SAT_DX), openSatMap (40_uydu_ekran.ino'dan), worldMapBase (ana dosyada).
// =====================================================================================================

const int SM_X = 20, SM_Y = 50;                           // 440 x 220 harita
const double SM_RE_KM = 6371.0;

static char     satDxGrid[7] = "";                        // NVS "satdx": karşı istasyonun lokatörü
static bool     satDxLoaded = false, satDxSet = false;
static double   satDxLat = 0, satDxLon = 0;
static bool     satMapFromPass = false;                   // geçiş sayfasından açıldı: o geçiş vurgulanır
static bool     satMapPeak = false;                       // harita geçişin en yüksek anını gösteriyor (false: şu an)
static uint32_t satMapDrawnUnix = 0;
// Ortak görüş sonuçları
static uint32_t satMutA = 0, satMutB = 0;                 // satMutualScan'in bulduğu aralık
static float    satMutEl = 0;                             // o aralıkta karşı istasyondaki en büyük yükseklik
static uint32_t satMutElUnix = 0;
static bool     satMutSelHave = false;                    // seçili geçişte ortak süre var
static uint32_t satMutSelA = 0, satMutSelB = 0, satMutSelElUnix = 0;
static float    satMutSelEl = 0;
static int      satMutNextIdx = -1;                       // listedeki ilk ortak geçiş (satPasses sırası)
static uint32_t satMutNextA = 0, satMutNextB = 0;
static bool     satMutTooFar = false;
static float    satMutMaxKm = 0;

// Güneşin gözlemciden yönü ve yüksekliği (derece). Kırılma katılmaz.
static void sunAzEl(double unixTime, double latDeg, double lonDeg, double& azDeg, double& elDeg) {
  double decl, subLon;
  sunPosition(unixTime, decl, subLon);
  const double ha = (lonDeg - subLon) * SAT_DEG, la = latDeg * SAT_DEG, de = decl * SAT_DEG;
  elDeg = asin(sin(la) * sin(de) + cos(la) * cos(de) * cos(ha)) / SAT_DEG;
  azDeg = atan2(-sin(ha) * cos(de), cos(la) * sin(de) - sin(la) * cos(de) * cos(ha)) / SAT_DEG;
  if (azDeg < 0) azDeg += 360.0;
}

static void satDxLoad() {
  if (satDxLoaded) return;
  satDxLoaded = true;
  Preferences prefs;
  prefs.begin("airradar", true);
  satDxGrid[0] = 0;
  if (prefs.isKey("satdx")) prefs.getString("satdx", satDxGrid, sizeof(satDxGrid));
  prefs.end();
  satDxSet = satDxGrid[0] && gridToLatLon(satDxGrid, satDxLat, satDxLon);
  if (!satDxSet) satDxGrid[0] = 0;
}

// Bir zaman aralığında karşı istasyonun da uyduyu gördüğü parça (10 saniyelik adımlarla).
// Sonuç satMutA / satMutB / satMutEl / satMutElUnix'e yazılır; ortak süre yoksa false.
static bool satMutualScan(int sat, uint32_t aos, uint32_t los) {
  satMutA = satMutB = satMutElUnix = 0;
  satMutEl = -90.0f;
  if (!satDxSet || los <= aos) return false;
  SatLook k;
  for (uint32_t t = aos; t <= los; t += 10) {
    if (!satLookAt(satOrbits[sat], (double)t, satDxLat, satDxLon, 0.0, k)) return false;
    if (k.elDeg > 0.0) {
      if (satMutA == 0) satMutA = t;
      satMutB = t;
      if ((float)k.elDeg > satMutEl) { satMutEl = (float)k.elDeg; satMutElUnix = t; }
    } else if (satMutA != 0) break;
  }
  return satMutA != 0 && satMutB > satMutA;
}

// Seçili geçiş ve listedeki ilk ortak geçiş. Sayfa açılınca ve lokatör değişince bir kez.
static void satMutualCompute() {
  satMutSelHave = false;
  satMutNextIdx = -1;
  satMutTooFar = false;
  satDxLoad();
  if (!satDxSet || !(satHaveMask & (1u << satSelSat))) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  SatLook k;
  if (!satLookAt(satOrbits[satSelSat], (double)unix, homeLat, homeLon, 0.0, k)) return;
  // İki istasyon arası, iki kapsama yarıçapından büyükse hiçbir zaman ortak görüş olmaz
  satMutMaxKm = (float)(2.0 * acos(SM_RE_KM / (SM_RE_KM + k.altKm)) * SM_RE_KM);
  if (distanceKm(homeLat, homeLon, satDxLat, satDxLon) > satMutMaxKm * 1.08f) { satMutTooFar = true; return; }   // (yörünge tam daire değil: pay)
  if (satMapFromPass && satMutualScan(satSelSat, satSelPass.aos, satSelPass.los)) {
    satMutSelHave = true;
    satMutSelA = satMutA; satMutSelB = satMutB; satMutSelEl = satMutEl; satMutSelElUnix = satMutElUnix;
  }
  if (satPasses == nullptr) return;
  for (int i = 0; i < satPassCount; i++) {
    if (satPasses[i].sat != satSelSat || satPasses[i].los <= unix) continue;
    if (satMapFromPass && satPasses[i].aos == satSelPass.aos) continue;
    if (satMutualScan(satSelSat, satPasses[i].aos, satPasses[i].los) && satMutB - satMutA >= 30) {
      satMutNextIdx = i;
      satMutNextA = satMutA; satMutNextB = satMutB;
      break;
    }
  }
}

static uint32_t satMapTime() {
  return satMapPeak ? satSelPass.tca : (uint32_t)time(nullptr);
}

static bool satMapXY(double latDeg, double lonDeg, int& x, int& y) {
  while (lonDeg > 180.0) lonDeg -= 360.0;
  while (lonDeg < -180.0) lonDeg += 360.0;
  x = SM_X + (int)((lonDeg + 180.0) * WORLD_W / 360.0);
  y = SM_Y + (int)((90.0 - latDeg) * WORLD_H / 180.0);
  if (x >= SM_X + WORLD_W) x = SM_X + WORLD_W - 1;
  if (y >= SM_Y + WORLD_H) y = SM_Y + WORLD_H - 1;
  return true;
}

// Yer izinin bir parçası (60 saniyelik adımlar; haritanın kenarından dolanan parça çizilmez)
static void satMapTrack(uint32_t t0, uint32_t t1, int stepS, uint16_t color, bool thick) {
  SatLook k;
  int px = -1, py = -1;
  for (uint32_t t = t0; t <= t1; t += stepS) {
    if (!satLookAt(satOrbits[satSelSat], (double)t, homeLat, homeLon, 0.0, k)) break;
    int x, y;
    satMapXY(k.subLatDeg, k.subLonDeg, x, y);
    if (px >= 0 && abs(x - px) < WORLD_W / 2) {
      lcd.drawLine(px, py, x, y, color);
      if (thick) lcd.drawLine(px, py + 1, x, y + 1, color);
    }
    px = x; py = y;
  }
}

// Kapsama alanı: uydunun altındaki noktadan, uydunun ufukta göründüğü uzaklıktaki çember
static void satMapFootprint(double subLat, double subLon, double altKm, uint16_t color) {
  const double psi = acos(SM_RE_KM / (SM_RE_KM + altKm));
  const double la = subLat * SAT_DEG;
  int px = -1, py = -1;
  for (int b = 0; b <= 360; b += 5) {
    const double br = b * SAT_DEG;
    const double la2 = asin(sin(la) * cos(psi) + cos(la) * sin(psi) * cos(br));
    const double lo2 = subLon + atan2(sin(br) * sin(psi) * cos(la), cos(psi) - sin(la) * sin(la2)) / SAT_DEG;
    int x, y;
    satMapXY(la2 / SAT_DEG, lo2, x, y);
    if (px >= 0 && abs(x - px) < WORLD_W / 2) lcd.drawLine(px, py, x, y, color);
    px = x; py = y;
  }
}

static void satMapClock(char* out, size_t n, uint32_t unix, bool seconds) {
  const time_t t = (time_t)unix;
  struct tm tmv;
  localtime_r(&t, &tmv);
  if (seconds) snprintf(out, n, "%02d:%02d:%02d", tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
  else         snprintf(out, n, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
}

// Harita ve altındaki yazılar (şu anı gösterirken 15 saniyede bir yenilenir)
static void drawSatMapBody() {
  char buf[96], a[12], b[12];
  const uint32_t tm = satMapTime();
  satMapDrawnUnix = (uint32_t)time(nullptr);
  lcd.fillRect(10, 274, 460, 126, TFT_BLACK);
  SatLook k;
  if (!(satHaveMask & (1u << satSelSat)) || tm < 1700000000UL || !satLookAt(satOrbits[satSelSat], (double)tm, homeLat, homeLon, siteAltM(), k)) {
    lcd.fillRect(SM_X, SM_Y, WORLD_W, WORLD_H, TFT_BLACK);
    lcd.drawRect(SM_X - 1, SM_Y - 1, WORLD_W + 2, WORLD_H + 2, greenDim);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(tm < 1700000000UL ? tr("WAITING FOR TIME SYNC") : tr("no orbit data for this satellite"), SM_X + WORLD_W / 2, SM_Y + WORLD_H / 2);
    return;
  }
  worldMapBase(SM_X, SM_Y, (double)tm);
  // Yer izi: 10 dakika geriden yaklaşık bir tur ileriye; seçili geçişin parçası kalın
  satMapTrack(tm - 600, tm, 60, greenDim, false);
  satMapTrack(tm, tm + 5700, 60, TFT_WHITE, false);
  if (satMapFromPass) satMapTrack(satSelPass.aos, satSelPass.los, 20, TFT_YELLOW, true);
  const uint16_t fpColor = TFT_YELLOW;
  satMapFootprint(k.subLatDeg, k.subLonDeg, k.altKm, fpColor);
  // Karşı istasyon: eşkenar dörtgen
  SatLook kd;
  bool dxUp = false;
  if (satDxSet) {
    int x, y;
    satMapXY(satDxLat, satDxLon, x, y);
    const uint16_t c = TFT_CYAN;
    lcd.drawLine(x - 5, y, x, y - 5, c); lcd.drawLine(x, y - 5, x + 5, y, c);
    lcd.drawLine(x + 5, y, x, y + 5, c); lcd.drawLine(x, y + 5, x - 5, y, c);
    lcd.drawPixel(x, y, c);
    dxUp = satLookAt(satOrbits[satSelSat], (double)tm, satDxLat, satDxLon, 0.0, kd) && kd.elDeg > 0.0;
  }
  // Uydu
  int sx, sy;
  satMapXY(k.subLatDeg, k.subLonDeg, sx, sy);
  lcd.fillCircle(sx, sy, 5, k.sunlit ? (uint16_t)TFT_YELLOW : uiRgb(90, 145, 255));
  lcd.drawCircle(sx, sy, 6, TFT_BLACK);
  lcd.drawCircle(sx, sy, 7, TFT_WHITE);
  lcd.drawRect(SM_X - 1, SM_Y - 1, WORLD_W + 2, WORLD_H + 2, greenDim);

  // Yazılar
  const double fpKm = acos(SM_RE_KM / (SM_RE_KM + k.altKm)) * SM_RE_KM;
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(k.elDeg > 0.0 ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
  satMapClock(a, sizeof(a), tm, true);
  snprintf(buf, sizeof(buf), "%s %s  %.1f%c %.1f%c", satMapPeak ? tr("PEAK") : tr("NOW"), a, fabs(k.subLatDeg), k.subLatDeg >= 0 ? 'N' : 'S', fabs(k.subLonDeg), k.subLonDeg >= 0 ? 'E' : 'W');
  lcd.drawString(buf, 240, 276);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("height %d km, footprint radius %d km (yellow line: where it is in view)"), (int)lround(k.altKm), (int)lround(fpKm));
  lcd.drawString(buf, 240, 298);

  lcd.setTextSize(2);
  if (!satDxSet) {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("OTHER STATION: not set"), 240, 316);
    lcd.setTextSize(1);
    lcd.drawString(tr("DX LOC: type the other station's locator to see when you both"), 240, 342);
    lcd.drawString(tr("have this satellite above the horizon."), 240, 356);
    return;
  }
  const float dKm = distanceKm(homeLat, homeLon, satDxLat, satDxLon);
  lcd.setTextColor(dxUp ? (uint16_t)TFT_CYAN : (uint16_t)TFT_WHITE, TFT_BLACK);
  if (dxUp) snprintf(buf, sizeof(buf), "DX %s %d km  EL %d", satDxGrid, (int)lroundf(dKm), (int)lround(kd.elDeg));
  else      snprintf(buf, sizeof(buf), tr("DX %s %d km  no view"), satDxGrid, (int)lroundf(dKm));
  lcd.drawString(buf, 240, 316);
  if (satMutTooFar) {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("TOO FAR: MAX ABOUT %d km"), (int)(satMutMaxKm / 100.0f) * 100);
    lcd.drawString(buf, 240, 340);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("this satellite is too low to be seen from both places at once"), 240, 364);
    return;
  }
  int y = 340;
  if (satMapFromPass) {
    if (satMutSelHave) {
      lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
      satMapClock(a, sizeof(a), satMutSelA, true);
      satMapClock(b, sizeof(b), satMutSelB, true);
      snprintf(buf, sizeof(buf), tr("BOTH %s-%s %lu:%02lu"), a, b, (unsigned long)((satMutSelB - satMutSelA) / 60), (unsigned long)((satMutSelB - satMutSelA) % 60));
    } else {
      lcd.setTextColor(TFT_WHITE, TFT_BLACK);
      snprintf(buf, sizeof(buf), tr("NO COMMON TIME IN THIS PASS"));
    }
    lcd.drawString(buf, 240, y);
    y += 22;
  }
  if (satMapFromPass && satMutSelHave) {
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    satMapClock(a, sizeof(a), satMutSelElUnix, false);
    snprintf(buf, sizeof(buf), tr("the other station sees it up to %d deg high (at %s)"), (int)lroundf(satMutSelEl), a);
    lcd.drawString(buf, 240, y + 2);
  } else if (satMutNextIdx >= 0) {
    const time_t ta = (time_t)satMutNextA;
    struct tm tmv;
    localtime_r(&ta, &tmv);
    satMapClock(a, sizeof(a), satMutNextA, false);
    satMapClock(b, sizeof(b), satMutNextB, false);
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("NEXT %02d.%02d %s-%s %lu:%02lu >"), tmv.tm_mday, tmv.tm_mon + 1, a, b, (unsigned long)((satMutNextB - satMutNextA) / 60), (unsigned long)((satMutNextB - satMutNextA) % 60));
    lcd.drawString(buf, 240, y);
  } else {
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(satMapFromPass ? tr("no other common pass in the list") : tr("no common pass in the list"), 240, y + 2);
  }
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("common time: both above a flat horizon (0 deg); hills are not counted"), 240, 388);
}

static void drawSatMapButtons() {
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, tr("DX LOC"), false);
  if (satMapFromPass) uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, satMapPeak ? tr("SHOW NOW") : tr("SHOW PEAK"), false);
}

static void drawSatMap() {
  char buf[40];
  snprintf(buf, sizeof(buf), tr("%s MAP"), SAT_LIST[satSelSat].name);
  uiTitle(buf);
  drawSatMapBody();
  drawSatMapButtons();
}

// fromPass: geçiş sayfasından (o geçiş vurgulanır; geçiş sürmüyorsa en yüksek anı gösterilir)
static void openSatMap(bool fromPass) {
  const uint32_t unix = (uint32_t)time(nullptr);
  satMapFromPass = fromPass;
  satMapPeak = fromPass && !(unix >= satSelPass.aos && unix <= satSelPass.los);
  satMutualCompute();
  showScreen(SCR_SAT_MAP);
}

static void satMapTick() {
  const uint32_t unix = (uint32_t)time(nullptr);
  if (!satMapPeak && unix - satMapDrawnUnix >= 15) drawSatMapBody();
}

static void satMapTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) {
    showScreen(satMapFromPass ? (int)SCR_SAT_PASS : (int)SCR_SAT_INFO);
  } else if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {
    openKeyboard(KB_SAT_DX, "DX LOCATOR", "other station, e.g. PM95 or KM68ab; empty: none", satDxGrid, 6, 0);
  } else if (satMapFromPass && inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) {
    satMapPeak = !satMapPeak;
    drawSatMapBody();
    drawSatMapButtons();
  } else if (y >= 334 && y < 386 && satMutNextIdx >= 0 && !(satMapFromPass && satMutSelHave) && satPasses != nullptr && satMutNextIdx < satPassCount &&
             satPasses[satMutNextIdx].sat == satSelSat && satMutNextA >= satPasses[satMutNextIdx].aos && satMutNextA <= satPasses[satMutNextIdx].los) {
    openSatPass(satMutNextIdx);                           // "NEXT ..." satırı: o geçişin sayfası (liste yenilenmişse açılmaz)
  }
}

// Klavyeden: karşı istasyonun lokatörü. Boş + OK: silinir.
static void satDxKeyboardDone(bool ok) {
  if (ok) {
    double la = 0, lo = 0;
    if (kbText[0] && !gridToLatLon(kbText, la, lo)) { kbShowError("INVALID: e.g. PM95 or KM68ab"); return; }
    snprintf(satDxGrid, sizeof(satDxGrid), "%.6s", kbText);
    for (int i = 0; i < 4 && satDxGrid[i]; i++) satDxGrid[i] = (char)toupper((unsigned char)satDxGrid[i]);
    for (int i = 4; i < 6 && satDxGrid[i]; i++) satDxGrid[i] = (char)tolower((unsigned char)satDxGrid[i]);
    satDxSet = satDxGrid[0] != 0;
    satDxLat = la; satDxLon = lo;
    satDxLoaded = true;
    lcd.fillScreen(TFT_BLACK);                            // (flaşa yazarken ekran titrer)
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putString("satdx", satDxGrid);
    prefs.end();
    satMutualCompute();
  }
  showScreen(SCR_SAT_MAP);
}
