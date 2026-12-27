// =====================================================================================================
// MODÜL: Yayılım özeti, Ay / EME ve gösterge açıklamaları (HAM RADIO > PROPAGATION)      sürüm 5.25
//
//  ALL VIEW  (SCR_PROP_ALL):  altı panelde bütün yayılım sayfalarının özeti: güneş göstergeleri, HF
//            bantları, VHF DX, açılışlar, aurora, Ay. Panele dokununca o sayfa açılır. Sayfa açıkken alt
//            sayfaların verileri kendi aralıklarıyla indirilir (ana dosyadaki servislerde bu ekran
//            "sayfa açık" sayılır); yeni istek türü ya da daha sık istek yoktur.
//  MOON/EME  (SCR_MOON):      Ay evresi, aydınlanma, yaş, konumunuzdan yön / yükseklik, doğuş / batış,
//            uzaklık ve EME (aydan yansıma) yol kaybı. Tamamen çevrimdışı hesap (internet gerekmez),
//            yalnızca saat ve konum ister. Düşük duyarlıklı seri (Paul Schlyter'in yayımladığı yörünge
//            elemanları ve başlıca düzeltme terimleri): konum hatası ~0,1-0,3 derece, evre zamanı ~15 dk.
//            Anten yönlendirmek için değil, "Ay yukarıda mı, ne zaman doğacak" sorusu içindir.
//  Gösterge açıklamaları (SCR_PROP_INFO): INDICES sayfasında SFI, Kp, WIND, Bz, Bt değerine dokununca
//            o göstergenin ne anlama geldiği ve aralıkları; şimdiki değerin düştüğü satır sarıdır.
//
// Ana dosyayla bağlantısı: drawPropAll / propAllTap, drawMoon / moonTap, drawPropInfo / propInfoTap,
// propExtraService (loop), propInfoHit (propTap'in başında).
// =====================================================================================================

struct MoonNow {
  double az, el;                                        // konumdan yön ve (toposantrik) yükseklik, derece
  double illum;                                         // aydınlanan oran 0..1
  double ageDays;                                       // yeni aydan bu yana gün
  double elong;                                         // güneşten doğuya açı 0..360 (0 yeni, 180 dolunay)
  double distKm;
};

static double moonNorm(double d) { d = fmod(d, 360.0); return d < 0 ? d + 360.0 : d; }

static MoonNow moonR;                                   // moonCompute'un sonucu (tür işlev imzasına girmesin diye: Arduino prototipleri)

// unix zamanı ve gözlemci konumu için Ay; sonuç moonR'de
static void moonCompute(double unix, double latDeg, double lonDeg) {
  MoonNow& m = moonR;
  const double RAD = M_PI / 180.0;
  const double d = unix / 86400.0 - 10956.0;            // 2000 Ocak 0.0 UT'den bu yana gün
  // Güneş
  const double ws = 282.9404 + 4.70935e-5 * d, es = 0.016709 - 1.151e-9 * d, Ms = moonNorm(356.0470 + 0.9856002585 * d);
  const double Es = Ms + es * (180.0 / M_PI) * sin(Ms * RAD) * (1.0 + es * cos(Ms * RAD));
  const double xs = cos(Es * RAD) - es, ys = sqrt(1.0 - es * es) * sin(Es * RAD);
  const double slon = moonNorm(atan2(ys, xs) / RAD + ws);
  // Ay: yörünge elemanları
  const double N = moonNorm(125.1228 - 0.0529538083 * d), inc = 5.1454, w = moonNorm(318.0634 + 0.1643573223 * d);
  const double a = 60.2666, e = 0.054900, M = moonNorm(115.3654 + 13.0649929509 * d);
  double E = M * RAD + e * sin(M * RAD) * (1.0 + e * cos(M * RAD));
  for (int k = 0; k < 4; k++) E = E - (E - e * sin(E) - M * RAD) / (1.0 - e * cos(E));
  const double xv = a * (cos(E) - e), yv = a * sqrt(1.0 - e * e) * sin(E);
  const double v = atan2(yv, xv), r0 = sqrt(xv * xv + yv * yv);
  const double vw = v + w * RAD;
  const double xh = r0 * (cos(N * RAD) * cos(vw) - sin(N * RAD) * sin(vw) * cos(inc * RAD));
  const double yh = r0 * (sin(N * RAD) * cos(vw) + cos(N * RAD) * sin(vw) * cos(inc * RAD));
  const double zh = r0 * sin(vw) * sin(inc * RAD);
  double lon = atan2(yh, xh) / RAD, lat = atan2(zh, sqrt(xh * xh + yh * yh)) / RAD, r = r0;
  // Başlıca düzeltmeler (evection, variation, yıllık eşitsizlik...)
  const double Ls = Ms + ws, Lm = M + w + N, D = (Lm - Ls) * RAD, F = (Lm - N) * RAD, Mm = M * RAD, Msr = Ms * RAD;
  lon += -1.274 * sin(Mm - 2 * D) + 0.658 * sin(2 * D) - 0.186 * sin(Msr) - 0.059 * sin(2 * Mm - 2 * D) - 0.057 * sin(Mm - 2 * D + Msr)
       + 0.053 * sin(Mm + 2 * D) + 0.046 * sin(2 * D - Msr) + 0.041 * sin(Mm - Msr) - 0.035 * sin(D) - 0.031 * sin(Mm + Msr)
       - 0.015 * sin(2 * F - 2 * D) + 0.011 * sin(Mm - 4 * D);
  lat += -0.173 * sin(F - 2 * D) - 0.055 * sin(Mm - F - 2 * D) - 0.046 * sin(Mm + F - 2 * D) + 0.033 * sin(F + 2 * D) + 0.017 * sin(2 * Mm + F);
  r += -0.58 * cos(Mm - 2 * D) - 0.46 * cos(2 * D);
  lon = moonNorm(lon);
  // Evre
  m.elong = moonNorm(lon - slon);
  const double sep = acos(cos((lon - slon) * RAD) * cos(lat * RAD));           // güneşten açısal uzaklık
  m.illum = (1.0 - cos(sep)) / 2.0;
  m.ageDays = m.elong / 360.0 * 29.530588;
  m.distKm = r * 6378.14;
  // Ekvator koordinatları, yerel saat açısı, ufuk koordinatları
  const double ecl = (23.4393 - 3.563e-7 * d) * RAD;
  const double x = cos(lon * RAD) * cos(lat * RAD), y = sin(lon * RAD) * cos(lat * RAD), z = sin(lat * RAD);
  const double ye = y * cos(ecl) - z * sin(ecl), ze = y * sin(ecl) + z * cos(ecl);
  const double ra = atan2(ye, x), dec = atan2(ze, sqrt(x * x + ye * ye));
  const double ut = fmod(unix, 86400.0) / 3600.0;
  const double lst = moonNorm(Ls + 180.0 + ut * 15.0 + lonDeg) * RAD;
  const double ha = lst - ra;
  const double xx = cos(ha) * cos(dec), yy = sin(ha) * cos(dec), zz = sin(dec);
  const double la = latDeg * RAD;
  const double xhor = xx * sin(la) - zz * cos(la), zhor = xx * cos(la) + zz * sin(la);
  m.az = moonNorm(atan2(yy, xhor) / RAD + 180.0);
  const double alt = asin(zhor);
  m.el = (alt - asin(1.0 / r) * cos(alt)) / RAD;        // paralaks: gözlemci yerin yüzeyinde
}

static const char* moonPhaseName(double elong) {
  return elong < 12 || elong >= 348 ? "NEW MOON" : elong < 78 ? "WAXING CRESCENT" : elong < 102 ? "FIRST QUARTER" : elong < 168 ? "WAXING GIBBOUS"
       : elong < 192 ? "FULL MOON" : elong < 258 ? "WANING GIBBOUS" : elong < 282 ? "LAST QUARTER" : "WANING CRESCENT";
}

// EME (aydan yansıma) toplam yol kaybı, dB: radar denklemi, Ay'ın yansıtıcılığı %6,5
// (4 pi)^3 d^4 / (lambda^2 sigma), sigma = 0,065 x pi x (1738 km)^2  ->  20 log f(MHz) + 40 log d(km) - 14,49
static double moonEmeLossDb(double fMHz, double distKm) {
  return 20.0 * log10(fMHz) + 40.0 * log10(distKm) - 14.49;
}

// Sonraki doğuş ve batış (25 saat içinde; yoksa 0). 5 dakikalık adımlarla aranır, geçiş doğrusal kestirilir.
static void moonRiseSet(uint32_t unix, double latDeg, double lonDeg, uint32_t& rise, uint32_t& set) {
  rise = set = 0;
  moonCompute(unix, latDeg, lonDeg);
  double prev = moonR.el + 0.83;                            // üst kenar ufukta: merkez -0,83 derece (kırılma + yarıçap)
  for (uint32_t t = unix + 300; t <= unix + 25UL * 3600UL && (!rise || !set); t += 300) {
    moonCompute(t, latDeg, lonDeg);
    const double cur = moonR.el + 0.83;
    if ((prev < 0) != (cur < 0)) {
      const uint32_t cross = t - 300 + (uint32_t)lround(300.0 * fabs(prev) / (fabs(prev) + fabs(cur)));
      if (prev < 0 && !rise) rise = cross;
      if (prev >= 0 && !set) set = cross;
    }
    prev = cur;
  }
}

// Ay diski: (cx, cy) merkez, R yarıçap. Kuzey yarımkürede büyüyen ay sağdan dolar; güneyde ters görünür.
static void moonDisc(int cx, int cy, int R, double illum, double elong) {
  const bool waxing = elong < 180.0;
  const bool rightLit = (homeLat >= 0) ? waxing : !waxing;
  const uint16_t lit = uiRgb(235, 235, 215), dark = uiRgb(34, 38, 34);
  for (int dy = -R; dy <= R; dy++) {
    const int half = (int)lround(sqrt((double)(R * R - dy * dy)));
    const int xt = (int)lround(half * (1.0 - 2.0 * illum));                  // terminatör (aydınlık taraftan ölçülür)
    lcd.drawFastHLine(cx - half, cy + dy, 2 * half + 1, dark);
    if (rightLit) { if (half - xt > 0) lcd.drawFastHLine(cx + xt, cy + dy, half - xt + 1, lit); }
    else          { if (half - xt > 0) lcd.drawFastHLine(cx - half, cy + dy, half - xt + 1, lit); }
  }
  lcd.drawCircle(cx, cy, R, greenDim);
}

static bool moonClockOk() { return (uint32_t)time(nullptr) > 1700000000UL; }

static void moonHm(uint32_t t, char* out, size_t cap) {
  if (t == 0) { snprintf(out, cap, "--:--"); return; }
  time_t tt = (time_t)t;
  struct tm tmv;
  localtime_r(&tt, &tmv);
  snprintf(out, cap, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
}

// PROPAGATION kutusunun alt yazısı
static void moonTileHint(char* out, size_t cap) {
  if (!moonClockOk()) { snprintf(out, cap, tr("phase, rise and set")); return; }
  moonCompute((double)time(nullptr), homeLat, homeLon);
  snprintf(out, cap, tr("%.0f%% lit, %s"), moonR.illum * 100.0, moonR.el > 0 ? tr("above horizon") : tr("below horizon"));
}

// ---------- MOON / EME sayfası ----------
static uint32_t moonDrawMs = 0;

// 5.60.5: sayfanın hesabı önbellekte (inceleme bulgusu 6: doğuş / batış araması çizim başına 300'e kadar ay hesabı,
// ilk çizim 227 ms). Hesap sayfa açılırken bir kez, dakikalık tazelemede, konum değişince ya da saat geri gidince /
// bir dakikadan çok ilerleyince yapılır; öteki yeniden çizimler (tema, kayıt sonrası) önbellekten okur.
static uint32_t moonCacheUnix = 0;                      // 0: boş (sayfadan çıkınca boşalır)
static double   moonCacheLat = 0, moonCacheLon = 0;
static MoonNow  moonCacheM;
static uint32_t moonCacheRise = 0, moonCacheSet = 0;
static uint32_t moonCalcs = 0;                          // hesap kaç kez yapıldı (simülatör denetimi)

static void moonCacheUpdate(uint32_t unix, bool force) {
  if (!force && moonCacheUnix != 0 && moonCacheLat == homeLat && moonCacheLon == homeLon && unix >= moonCacheUnix
      && unix - moonCacheUnix < 60) return;
  moonCompute(unix, homeLat, homeLon);
  moonCacheM = moonR;
  moonRiseSet(unix, homeLat, homeLon, moonCacheRise, moonCacheSet);
  moonCacheUnix = unix;
  moonCacheLat = homeLat;
  moonCacheLon = homeLon;
  moonCalcs++;
}

static void drawMoonBody(bool fresh) {
  char buf[96], a[8], b[8];
  lcd.fillRect(MARGIN + 1, 44, 468, 356, TFT_BLACK);
  lcd.setTextDatum(top_center);
  if (!moonClockOk()) {
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(tr("CLOCK NOT SET"), 240, 180);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("the Moon is calculated from the time: connect WiFi or a GPS"), 240, 210);
    return;
  }
  moonCacheUpdate((uint32_t)time(nullptr), fresh);
  const MoonNow m = moonCacheM;
  moonDisc(110, 130, 62, m.illum, m.elong);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(tr(moonPhaseName(m.elong)), 200, 62);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("%.0f%% lit"), m.illum * 100.0);
  lcd.drawString(buf, 200, 92);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("age %.1f days of 29.5"), m.ageDays);
  lcd.drawString(buf, 200, 122);
  const double toFull = moonNorm(180.0 - m.elong) / 360.0 * 29.530588, toNew = moonNorm(360.0 - m.elong) / 360.0 * 29.530588;
  snprintf(buf, sizeof(buf), tr("full moon in %.1f days"), toFull);
  lcd.drawString(buf, 200, 138);
  snprintf(buf, sizeof(buf), tr("new moon in %.1f days"), toNew);
  lcd.drawString(buf, 200, 154);
  snprintf(buf, sizeof(buf), tr("distance %.0f km (%s)"), m.distKm, m.distKm < 370000 ? tr("near perigee") : m.distKm > 400000 ? tr("near apogee") : tr("average"));
  lcd.drawString(buf, 200, 170);
  // Gökyüzündeki yeri
  lcd.drawFastHLine(20, 206, 440, greenDim);
  const bool up = m.el > 0.0;
  lcd.setTextDatum(top_center);
  lcd.setTextSize(3);
  lcd.setTextColor(up ? greenBright : greenDim, TFT_BLACK);
  snprintf(buf, sizeof(buf), "AZ %03.0f  EL %+.0f", m.az, m.el);
  lcd.drawString(buf, 240, 216);
  lcd.setTextSize(2);
  const uint32_t rise = moonCacheRise, set = moonCacheSet;
  moonHm(rise, a, sizeof(a)); moonHm(set, b, sizeof(b));
  if (up) { lcd.setTextColor(TFT_YELLOW, TFT_BLACK); snprintf(buf, sizeof(buf), tr("ABOVE THE HORIZON, sets %s"), b); }
  else    { lcd.setTextColor(green, TFT_BLACK);      snprintf(buf, sizeof(buf), tr("below the horizon, rises %s"), a); }
  lcd.drawString(buf, 240, 252);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("next rise %s   next set %s   (local time, at %s)"), a, b, homeName);
  lcd.drawString(buf, 240, 278);
  // EME
  lcd.drawFastHLine(20, 296, 440, greenDim);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("EME (moonbounce) path loss, both ways:"), 240, 304);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  snprintf(buf, sizeof(buf), "144: %.1f  432: %.1f dB", moonEmeLossDb(144.1, m.distKm), moonEmeLossDb(432.1, m.distKm));
  lcd.drawString(buf, 240, 320);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("%.1f dB more than at perigee (356 500 km); apogee adds up to 2.3 dB"), 40.0 * log10(m.distKm / 356500.0));
  lcd.drawString(buf, 240, 346);
  lcd.drawString(up ? tr("EME needs the Moon above the horizon at both stations") : tr("no EME from here until the Moon rises"), 240, 360);
  lcd.drawString(tr("calculated on the device, about 0.3 degrees accurate: not for aiming a dish"), 240, 378);
}

static void drawMoon() {
  uiTitle(tr("MOON / EME"));
  drawMoonBody(false);                                  // (sayfa yeni açıldıysa önbellek boştur: hesaplanır)
  moonDrawMs = millis();
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void moonTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) showScreen(SCR_PROP_MENU);
}

// ---------- Gösterge açıklamaları ----------
enum { PI_SFI = 0, PI_KP, PI_WIND, PI_BZ, PI_BT, PI_COUNT };
static int propInfoSel = PI_SFI;
struct PropInfoRow { float lo, hi; const char* range; const char* text; };

static const char* const PI_TITLE[PI_COUNT] = {"SOLAR FLUX (SFI)", "PLANETARY K INDEX (Kp)", "SOLAR WIND SPEED", "MAGNETIC FIELD Bz", "MAGNETIC FIELD Bt"};
static const char* const PI_WHAT[PI_COUNT][2] = {
  {"Radio noise from the Sun at 10.7 cm. It follows the ultraviolet light", "that ionises the F layer: the higher, the higher the bands that open."},
  {"How disturbed the Earth's magnetic field is, 0 to 9, over three hours.", "Quiet is good for HF. Storms weaken HF but bring aurora and VHF scatter."},
  {"Speed of the particle stream from the Sun, measured before it arrives.", "A fast stream shakes the magnetic field: Kp usually rises soon after."},
  {"North-south part of the Sun's magnetic field at the Earth, in nT.", "South (negative) lets energy in: the main trigger of storms and aurora."},
  {"Total strength of the Sun's magnetic field at the Earth, in nT.", "A strong field does little by itself; it matters when Bz turns south."}};
static const PropInfoRow PI_ROWS[PI_COUNT][5] = {
  { {-1e9f, 80, "below 80", "low: 80-20 m carry the traffic, 15-10 m mostly closed"},
    {80, 120, "80 - 120", "moderate: 17 and 15 m open by day, 10 m now and then"},
    {120, 150, "120 - 150", "good: 15 and 12 m daily, 10 m often open"},
    {150, 200, "150 - 200", "high: 10 m open most days, long paths on the high bands"},
    {200, 1e9f, "over 200", "very high: 10 m world-wide, 6 m F2 openings possible"} },
  { {-1e9f, 3, "0 - 2", "quiet: best HF conditions, low noise"},
    {3, 4, "3", "unsettled: little effect"},
    {4, 5, "4", "active: polar and high-latitude paths get weaker"},
    {5, 7, "5 - 6", "storm G1-G2: HF fades and flutters; aurora, VHF aurora scatter"},
    {7, 1e9f, "7 - 9", "severe storm: HF may black out for hours; aurora far south"} },
  { {-1e9f, 400, "below 400", "slow: calm"},
    {400, 500, "400 - 500", "normal"},
    {500, 600, "500 - 600", "fast: Kp may rise in the next hours"},
    {600, 800, "600 - 800", "very fast: geomagnetic storm likely if Bz is south"},
    {800, 1e9f, "over 800", "extreme: strong storm conditions"} },
  { {0, 1e9f, "positive", "north: the field is closed, quiet conditions"},
    {-5, 0, "0 to -5", "slightly south: little effect"},
    {-10, -5, "-5 to -10", "south: energy enters, Kp rises within about an hour"},
    {-20, -10, "-10 to -20", "strongly south: storm and aurora likely"},
    {-1e9f, -20, "below -20", "extreme: severe storm if it lasts"} },
  { {-1e9f, 5, "below 5", "weak: normal quiet solar wind"},
    {5, 10, "5 - 10", "moderate"},
    {10, 20, "10 - 20", "strong: a big effect if Bz turns south"},
    {20, 30, "20 - 30", "very strong: usually a solar eruption passing"},
    {30, 1e9f, "over 30", "extreme"} }};

static float propInfoValue(int sel) {
  switch (sel) {
    case PI_SFI:  return propSfi;
    case PI_KP:   return propKpCount > 0 ? propKp[propKpCount - 1] : NAN;
    case PI_WIND: return propWind;
    case PI_BZ:   return propBz;
    default:      return propBt;
  }
}

static int propInfoRowFor(int sel, float v) {
  if (isnan(v)) return -1;
  for (int i = 0; i < 5; i++) if (v >= PI_ROWS[sel][i].lo && v < PI_ROWS[sel][i].hi) return i;
  return -1;
}

static void drawPropInfo() {
  char buf[48];
  uiTitle(tr(PI_TITLE[propInfoSel]));
  const float v = propInfoValue(propInfoSel);
  const int cur = propInfoRowFor(propInfoSel, v);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(4);
  if (isnan(v)) { lcd.setTextColor(greenDim, TFT_BLACK); lcd.drawString("--", 240, 54); }
  else {
    if (propInfoSel == PI_KP) snprintf(buf, sizeof(buf), "%.1f", v);
    else if (propInfoSel == PI_BZ || propInfoSel == PI_BT) snprintf(buf, sizeof(buf), "%+.0f nT", v);
    else if (propInfoSel == PI_WIND) snprintf(buf, sizeof(buf), "%.0f km/s", v);
    else snprintf(buf, sizeof(buf), "%.0f", v);
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString(buf, 240, 54);
  }
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr(PI_WHAT[propInfoSel][0]), 240, 104);
  lcd.drawString(tr(PI_WHAT[propInfoSel][1]), 240, 120);
  for (int i = 0; i < 5; i++) {
    const int y = 148 + i * 46;
    const bool on = i == cur;
    const uint16_t c = on ? (uint16_t)TFT_YELLOW : green;
    uiKutu(20, y, 440, 42, 5, on ? c : greenDim);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(c, TFT_BLACK);
    lcd.drawString(tr(PI_ROWS[propInfoSel][i].range), 30, y + 5);
    lcd.setTextSize(1);
    lcd.setTextColor(on ? (uint16_t)TFT_WHITE : green, TFT_BLACK);
    lcd.drawString(tr(PI_ROWS[propInfoSel][i].text), 30, y + 27);
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(cur >= 0 ? tr("the yellow row is the value now - a guide, not a forecast") : tr("no value yet: open INDICES with WiFi connected"), 240, 386);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void propInfoTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) showScreen(SCR_HAM_PROP);
}

// INDICES sayfasında bir göstergeye dokunuldu mu (propTap'in başında çağrılır)
static bool propInfoHit(int x, int y) {
  int sel = -1;
  if (inRect(x, y, 20, 48, 215, 92)) sel = PI_SFI;
  else if (inRect(x, y, 245, 48, 215, 92)) sel = PI_KP;
  else if (y >= 140 && y < 166) sel = x < 180 ? PI_WIND : x < 320 ? PI_BZ : PI_BT;
  if (sel < 0) return false;
  propInfoSel = sel;
  showScreen(SCR_PROP_INFO);
  return true;
}

// ---------- ALL VIEW ----------
const int PA_X0 = 12, PA_W = 224, PA_DX = 232, PA_Y0 = 46, PA_H = 112, PA_DY = 118;
static uint32_t propAllDrawMs = 0, propAllSig = 0;

static void propAllPanel(int i, const char* title) {
  title = tr(title);   // v5.60: language
  const int x = PA_X0 + (i % 2) * PA_DX, y = PA_Y0 + (i / 2) * PA_DY;
  lcd.fillRect(x, y, PA_W, PA_H, TFT_BLACK);
  uiKutu(x, y, PA_W, PA_H, 6, greenDim);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(title, x + 8, y + 6);
}

static bool propAllIsDay() {
  uint32_t rise = 0, set = 0;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL || !sunRiseSet((double)unix, homeLat, homeLon, rise, set)) return true;
  return unix >= rise && unix < set;
}

static void drawPropAllBody() {
  char buf[64];
  const float kp = propKpCount > 0 ? propKp[propKpCount - 1] : NAN;
  // 0: güneş göstergeleri
  {
    const int x = PA_X0, y = PA_Y0;
    propAllPanel(0, "SUN AND MAGNETIC FIELD");
    lcd.setTextSize(3);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(isnan(propSfi) ? greenDim : greenBright, TFT_BLACK);
    if (isnan(propSfi)) snprintf(buf, sizeof(buf), "SFI --"); else snprintf(buf, sizeof(buf), "SFI %.0f", propSfi);
    lcd.drawString(buf, x + 8, y + 22);
    lcd.setTextSize(2);
    lcd.setTextColor(isnan(kp) ? greenDim : propKpColor(kp), TFT_BLACK);
    if (isnan(kp)) snprintf(buf, sizeof(buf), "Kp --"); else snprintf(buf, sizeof(buf), "Kp %.1f %s", kp, tr(propKpWord(kp)));
    lcd.drawString(buf, x + 8, y + 54);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    if (isnan(propWind)) snprintf(buf, sizeof(buf), propBusy ? tr("downloading...") : tr("no data yet"));
    else snprintf(buf, sizeof(buf), tr("wind %.0f km/s  Bz %+.0f  Bt %.0f nT"), propWind, isnan(propBz) ? 0.0f : propBz, isnan(propBt) ? 0.0f : propBt);
    lcd.drawString(buf, x + 8, y + 82);
    char xr[40];                                        // dördüncü satır: X-ışını uyarısı > güneye dönük Bz > X-ışını bilgisi (v5.38)
    const int xl = propXrayShort(xr, sizeof(xr));
    if (xl >= 2) {
      lcd.setTextColor(xl == 3 ? uiRgb(255, 80, 80) : (uint16_t)TFT_YELLOW, TFT_BLACK);
      lcd.drawString(xr, x + 8, y + 96);
    } else if (!isnan(propBz) && propBz <= -5.0f) {
      lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
      lcd.drawString(tr("Bz south: Kp may rise"), x + 8, y + 96);
    } else if (xl == 1) {
      lcd.setTextColor(greenDim, TFT_BLACK);
      lcd.drawString(xr, x + 8, y + 96);
    }
  }
  // 1: HF bantları (şimdi gündüz mü gece mi ise o sütun)
  {
    const int x = PA_X0 + PA_DX, y = PA_Y0;
    const bool day = propAllIsDay();
    snprintf(buf, sizeof(buf), tr("HF BANDS NOW (%s)"), day ? tr("day") : tr("night"));
    propAllPanel(1, buf);
    if (isnan(propSfi) || isnan(kp)) { lcd.setTextColor(greenDim, TFT_BLACK); lcd.drawString(tr("needs SFI and Kp"), x + 8, y + 50); }
    else {
      HfBandCond bands[8];
      hamComputeHfBands(propSfi, kp, propBz, bands);
      for (int i = 0; i < 8; i++) {
        const uint8_t r = day ? bands[i].dayRating : bands[i].nightRating;
        const uint16_t bg = r == HAM_BAND_GOOD ? uiRgb(0, 96, 32) : r == HAM_BAND_FAIR ? uiRgb(104, 84, 0) : uiRgb(116, 22, 22);
        const uint16_t fg = r == HAM_BAND_GOOD ? greenBright : r == HAM_BAND_FAIR ? (uint16_t)TFT_YELLOW : uiRgb(255, 110, 110);
        const int bx = x + 8 + (i % 4) * 53, by = y + 24 + (i / 4) * 42;
        lcd.fillRoundRect(bx, by, 49, 36, 4, bg);
        lcd.setTextDatum(middle_center);
        lcd.setTextSize(2);
        lcd.setTextColor(fg, bg);
        snprintf(buf, sizeof(buf), "%.2s", bands[i].band);
        lcd.drawString(buf, bx + 24, by + 13);
        lcd.setTextSize(1);
        lcd.drawString(r == HAM_BAND_GOOD ? tr("GOOD") : r == HAM_BAND_FAIR ? tr("FAIR") : tr("POOR"), bx + 24, by + 28);
      }
    }
  }
  // 2: VHF DX
  {
    const int x = PA_X0, y = PA_Y0 + PA_DY;
    propAllPanel(2, "VHF DX (6 m / 2 m)");
    for (int b = 0; b < VHF_BANDS; b++) {
      const int lvl = vhfLevel[b];
      lcd.setTextDatum(top_left);
      lcd.setTextSize(2);
      lcd.setTextColor(lvl == 2 ? uiRgb(255, 90, 90) : lvl == 1 ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
      snprintf(buf, sizeof(buf), "%s %s", VHF_BAND_NAME[b], vhfState != VHF_ONLINE && vhfCount == 0 ? "--" : lvl == 2 ? tr("OPEN") : lvl == 1 ? tr("ACTIVE") : tr("QUIET"));
      lcd.drawString(buf, x + 8, y + 22 + b * 24);
    }
    const float ti = vhfTropoNow();
    lcd.setTextSize(1);
    if (ti < 0) { lcd.setTextColor(greenDim, TFT_BLACK); snprintf(buf, sizeof(buf), tr("tropo index: --")); }
    else { lcd.setTextColor(vhfTropoColor(ti), TFT_BLACK); snprintf(buf, sizeof(buf), tr("tropo index %.1f %s"), ti, vhfTropoWord(ti)); }
    lcd.drawString(buf, x + 8, y + 74);
    const int an = vhfAprsRecent();
    lcd.setTextColor(an ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("APRS direct > %u km: %d"), (unsigned)VHF_APRS_KM, an);
    lcd.drawString(buf, x + 8, y + 90);
  }
  // 3: açılışlar
  {
    const int x = PA_X0 + PA_DX, y = PA_Y0 + PA_DY;
    propAllPanel(3, "VHF / UHF OPENINGS");
    const uint32_t unix = (uint32_t)time(nullptr);
    int recent = 0, nearest = -1;
    for (int i = 0; i < openCount; i++) {
      if (unix < openEvts[i].unix || unix - openEvts[i].unix >= OPEN_RECENT_S) continue;
      recent++;
      if (nearest < 0 || openEvts[i].distKm < openEvts[nearest].distKm) nearest = i;
    }
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    const bool nearNow = openRecentNear();
    lcd.setTextColor(nearNow ? (uint16_t)TFT_YELLOW : recent ? greenBright : green, TFT_BLACK);
    if (openCount == 0 && openHttp == 0 && !openBusy && recent == 0) snprintf(buf, sizeof(buf), tr("none reported"));
    else snprintf(buf, sizeof(buf), tr("%d recent"), recent);
    lcd.drawString(buf, x + 8, y + 22);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    if (nearest >= 0) {
      snprintf(buf, sizeof(buf), tr("nearest: %s, %u km from you"), openEvts[nearest].sq, (unsigned)openEvts[nearest].distKm);
      lcd.drawString(buf, x + 8, y + 50);
      snprintf(buf, sizeof(buf), tr("%.15s, paths up to %u km"), openEvts[nearest].kind, (unsigned)openEvts[nearest].maxKm);
      lcd.drawString(buf, x + 8, y + 66);
    } else lcd.drawString(openBusy ? tr("downloading...") : tr("no opening in the last hours"), x + 8, y + 50);
    if (nearNow) { lcd.setTextColor(TFT_YELLOW, TFT_BLACK); lcd.drawString(tr("OPENING NEAR YOU"), x + 8, y + 90); }
  }
  // 4: aurora
  {
    const int x = PA_X0, y = PA_Y0 + 2 * PA_DY;
    propAllPanel(4, "AURORA");
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    const int lvl = auroraLevel;
    lcd.setTextColor(lvl == 2 ? uiRgb(255, 90, 90) : lvl == 1 ? (uint16_t)TFT_YELLOW : lvl == 0 ? green : greenDim, TFT_BLACK);
    lcd.drawString(lvl == 2 ? tr("MAY BE VISIBLE") : lvl == 1 ? tr("VHF POSSIBLE") : lvl == 0 ? tr("NOT HERE") : "--", x + 8, y + 22);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    if (isnan(auroraKp)) snprintf(buf, sizeof(buf), auroraBusy ? tr("downloading...") : tr("no data yet"));
    else snprintf(buf, sizeof(buf), tr("Kp now %.1f, oval edge at %.0f deg"), auroraKp, auroraEdge(auroraKp));
    lcd.drawString(buf, x + 8, y + 50);
    snprintf(buf, sizeof(buf), tr("you are at %.0f deg geomagnetic"), fabsf(auroraGeomagLat(homeLat, homeLon)));
    lcd.drawString(buf, x + 8, y + 66);
  }
  // 5: Ay
  {
    const int x = PA_X0 + PA_DX, y = PA_Y0 + 2 * PA_DY;
    propAllPanel(5, "MOON / EME");
    if (!moonClockOk()) { lcd.setTextColor(greenDim, TFT_BLACK); lcd.drawString(tr("clock not set"), x + 8, y + 50); }
    else {
      moonCompute((double)time(nullptr), homeLat, homeLon);
      const MoonNow m = moonR;
      moonDisc(x + 44, y + 62, 32, m.illum, m.elong);
      lcd.setTextDatum(top_left);
      lcd.setTextSize(2);
      lcd.setTextColor(greenBright, TFT_BLACK);
      snprintf(buf, sizeof(buf), "%.0f%% %s", m.illum * 100.0, m.elong < 180 ? tr("wax") : tr("wane"));
      lcd.drawString(buf, x + 88, y + 26);
      lcd.setTextColor(m.el > 0 ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
      snprintf(buf, sizeof(buf), "EL %+.0f", m.el);
      lcd.drawString(buf, x + 88, y + 50);
      lcd.setTextSize(1);
      lcd.setTextColor(green, TFT_BLACK);
      snprintf(buf, sizeof(buf), "AZ %03.0f  %s", m.az, m.el > 0 ? tr("above horizon") : tr("below horizon"));
      lcd.drawString(buf, x + 88, y + 76);
      snprintf(buf, sizeof(buf), "%.0f km", m.distKm);
      lcd.drawString(buf, x + 88, y + 90);
    }
  }
}

// Paneller yalnızca içerik değişince yeniden çizilsin diye değerlerin kaba özeti
static uint32_t propAllSignature() {
  const float kp = propKpCount > 0 ? propKp[propKpCount - 1] : -1;
  uint32_t s = (uint32_t)(isnan(propSfi) ? 0 : propSfi) * 31u + (uint32_t)(kp * 10) * 131u + (uint32_t)(isnan(propWind) ? 0 : propWind) * 7u + (uint32_t)(isnan(propBz) ? 99 : propBz + 50) * 1009u;
  s = s * 33u + (uint32_t)(vhfLevel[0] * 3 + vhfLevel[1]) + (uint32_t)vhfState * 11u + (uint32_t)(vhfTropoNow() * 10 + 20) * 17u + (uint32_t)vhfAprsRecent() * 5u;
  s = s * 33u + (uint32_t)openCount * 3u + (openRecentNear() ? 1u : 0u) + (openBusy ? 2u : 0u) + (uint32_t)(auroraLevel + 2) * 19u + (uint32_t)(isnan(auroraKp) ? 0 : auroraKp * 10) * 23u;
  { char xr[40]; const int xl = propXrayShort(xr, sizeof(xr)); for (const char* p = xr; *p; p++) s = s * 31u + (uint8_t)*p; s += (uint32_t)xl * 977u; }      // X-ışını satırı
  s = s * 33u + (uint32_t)(time(nullptr) / 120) + (propBusy ? 7u : 0u) + (auroraBusy ? 13u : 0u) + (propAllIsDay() ? 29u : 0u);
  return s;
}

static void drawPropAll() {
  uiTitle(tr("PROPAGATION: ALL VIEW"));
  drawPropAllBody();
  propAllSig = propAllSignature();
  propAllDrawMs = millis();
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void propAllTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_PROP_MENU); return; }
  static const int16_t TARGET[6] = {SCR_HAM_PROP, SCR_HAM_PROP, SCR_HAM_VHFDX, SCR_HAM_OPEN, SCR_HAM_AURORA, SCR_MOON};
  for (int i = 0; i < 6; i++) if (inRect(x, y, PA_X0 + (i % 2) * PA_DX, PA_Y0 + (i / 2) * PA_DY, PA_W, PA_H)) { showScreen(TARGET[i]); return; }
}

// Ana döngüden: açık sayfayı tazeler
static void propExtraService(uint32_t now) {
  if (screen != SCR_MOON) moonCacheUnix = 0;            // 5.60.5: sayfa yeniden açılınca baştan hesaplansın
  if (screen == SCR_PROP_ALL && now - propAllDrawMs >= 2000UL) {
    propAllDrawMs = now;
    const uint32_t sig = propAllSignature();
    if (sig != propAllSig) { propAllSig = sig; drawPropAllBody(); }
  } else if (screen == SCR_MOON && now - moonDrawMs >= 60000UL) {
    moonDrawMs = now;
    drawMoonBody(true);                                 // dakikalık tazeleme: yeni hesap
  }
}
