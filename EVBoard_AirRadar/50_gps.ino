// =====================================================================================================
// MODÜL: GPS (HOME > GPS)
// NMEA alıcısı (IO19, yalnızca alış), konum / saat / uydu cümlelerinin çözümü, konumun kendiliğinden
// izlenmesi, saatin GPS'ten kurulması, GPS sayfası ve gökyüzü görünümü.
// Ana dosyadan ayrıldı (5.26); kod değişmedi.
// =====================================================================================================

// ---------- GPS (HOME > GPS) ----------
// Kartta boşta kalan tek uç IO19'dur: ikinci USB girişinin ("USB" yazan) D- hattı, J5 bağlantısında da var.
// GPS modülünün TX ucu oraya bağlanır (VCC -> 3V3, GND -> GND). Kart "UART" girişinden beslenir ve
// programlanır; "USB" girişine bir şey takılmaz. NMEA; hız kendiliğinden bulunur (önce son çalışan hız, sonra
// sırayla ötekiler). Alıcı ayarı kapalıyken uca dokunulmaz. GPS sayfası açıkken gelen cümleler seri porta yazılır.
static bool     gpsClockSet = false;                     // sistem saati en son GPS'ten kuruldu
static uint32_t gpsClockMs = 0;
const float     GPS_AUTO_KM = 0.5f;                      // bu kadar uzaklaşınca konum ayarı yenilenir
const int       GPS_SKY_MAX = 40;
static GpsSat   gpsSky[GPS_SKY_MAX], gpsSkyPend[GPS_SKY_MAX];
static int      gpsSkyN = 0, gpsSkyPendN = 0, gpsSkyPendSys = -1;
static uint32_t gpsSkySysMs[5] = {0, 0, 0, 0, 0};
struct GpsUsedSat { uint8_t sys; uint8_t prn; };
static GpsUsedSat gpsUsed[32];                           // GSA: konumda kullanılan uydular (sistem + PRN)
static int      gpsUsedN = 0, gpsFixType = 0;            // 1 yok, 2 2D, 3 3D
static uint8_t  gpsGsaSeenMask = 0;
static bool     gpsGsaNewCycle = true;
static uint32_t gpsConsecBad = 0;                        // arka arkaya bozuk bayt/cümle (hız kilidini korumak için)
static uint32_t gpsGsaMs = 0, gpsSkyDrawMs = 0;
static bool     gpsSkyDirty = false;
static uint8_t  gpsSample[32];                           // hız ararken gelen ilk baytlar (tanı için seri porta)
static int      gpsSampleN = 0;

// Hız ararken o hızda gelen ilk baytları yazar: "$GP..." görünmüyorsa kablo, toprak ya da hız sorunudur
// Ayrıntılı GPS günlüğü (cümleler, ham baytlar, hız denemeleri) seri porta yazılsın mı. Kapalıyken yalnızca
// alıcının açılması, hızın bulunması, saatin ve konumun kurulması yazılır.
const bool GPS_SERIAL_LOG = false;

static void gpsDumpSample(uint32_t n) {
  if (!GPS_SERIAL_LOG) return;
  char hex[32 * 3 + 1], asc[33];
  for (int i = 0; i < gpsSampleN; i++) {
    snprintf(hex + i * 3, 4, "%02X ", gpsSample[i]);
    asc[i] = gpsSample[i] >= 32 && gpsSample[i] < 127 ? (char)gpsSample[i] : '.';
  }
  hex[gpsSampleN * 3] = 0;
  asc[gpsSampleN] = 0;
  Serial.printf("GPS: %lu baud, 2.5 s'de %lu bayt: %s| %s\n", (unsigned long)GPS_BAUD[gpsBaudIdx], (unsigned long)n, hex, asc);
}

static void gpsOpen() {
  if (hkEnabled()) {                                     // 5.53: IO19 yardımcı kart bağlantısında (58_yardimci_kart.ino)
    if (gpsStarted) Serial1.end();
    gpsStarted = false;
    gpsValid = false;
    gpsLocked = false;
    Serial.println("GPS: IO19 yardimci kart baglantisinda; S3'teki GPS girisi acilmadi");
    return;
  }
  if (gpsStarted) Serial1.end();
  Serial1.setRxBufferSize(1024);                         // uzun loop() duraklamalarında FIFO taşmasın
  Serial1.begin(GPS_BAUD[gpsBaudIdx], SERIAL_8N1, PIN_GPS_RX, -1);
  gpsStarted = true;
  gpsLocked = false;
  gpsLen = 0;
  gpsConsecBad = 0;
  gpsScanMs = millis();
  gpsScanBytes = gpsBytes;
  gpsSampleN = 0;
}

static void gpsBegin() {
  if (gpsStarted) return;
  pinMode(PIN_GPS_RX, INPUT_PULLUP);                    // (ucu USB'den alıp giriş yapar)
  gpsBytes = gpsSentences = gpsBad = 0;
  gpsConsecBad = 0;
  gpsValid = false;
  gpsSats = -1;
  gpsOpen();
  Serial.printf("GPS: alici acildi (IO19, %lu baud ile basliyor)\n", (unsigned long)GPS_BAUD[gpsBaudIdx]);
}

static void gpsEnd() {
  if (!gpsStarted) return;
  Serial1.end();
  gpsStarted = false;
  gpsValid = false;
}

static void gpsLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  gpsOn = prefs.getUChar("gps", 0) != 0;
  gpsBaudIdx = prefs.getUChar("gpsbd", 0) % GPS_BAUDS;
  gpsAuto = prefs.getUChar("gpsauto", 0) != 0;
  prefs.end();
  if (gpsOn) gpsBegin();
}

// Konum şu an güvenilir mi? (son 5 saniyede geçerli bir konum cümlesi geldi)
// 5.55: bağlantı açıkken GPS cümleleri C6'dan gelir (alıcı C6'nın IO10 ucunda)
static bool gpsViaC6() {
  return gpsOn && hkEnabled();
}

static bool gpsHasFix() {
  return (gpsStarted || gpsViaC6()) && gpsValid && millis() - gpsFixMs < 5000;
}
static double gpsAltitudeM() {
  if (gpsHasFix() && !isnan(gpsAltM) && gpsAltM > -500.0f && gpsAltM < 10000.0f) return (double)gpsAltM;
  return 0.0;
}

static void gpsMyPos(double& lat, double& lon, uint8_t& src) {
  if (gpsHasFix()) { lat = gpsLat; lon = gpsLon; src = 2; }
  else             { lat = homeLat; lon = homeLon; src = 1; }
}

// 1970'ten beri gün (proleptik Gregoryen; timegm yerine)
static int64_t gpsDaysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

// Geçerli RMC'nin saatiyle sistem saatini kurar: saat hiç kurulmamışsa ya da 2 saniyeden çok kaymışsa
// (WiFi yokken internet saati gelmez). En çok dakikada bir.
static void gpsSetClock(const char* hhmmss, const char* ddmmyy) {
  auto d2 = [](const char* p) { return (p[0] - '0') * 10 + (p[1] - '0'); };
  for (int i = 0; i < 6; i++) if (!isdigit((unsigned char)hhmmss[i]) || !isdigit((unsigned char)ddmmyy[i])) return;
  const int hh = d2(hhmmss), mi = d2(hhmmss + 2), ss = d2(hhmmss + 4), dd = d2(ddmmyy), mo = d2(ddmmyy + 2), yy = d2(ddmmyy + 4);
  if (yy < 24 || mo < 1 || mo > 12 || dd < 1 || dd > 31 || hh > 23 || mi > 59 || ss > 60) return;
  const int64_t epoch = gpsDaysFromCivil(2000 + yy, (unsigned)mo, (unsigned)dd) * 86400 + hh * 3600 + mi * 60 + ss;
  const time_t cur = time(nullptr);
  const bool unset = cur < 1700000000;
  const int64_t diff = (int64_t)cur - epoch;
  if (!unset && diff > -2 && diff < 2) return;
  if (!unset && gpsClockMs != 0 && millis() - gpsClockMs < 60000) return;
  struct timeval tv;
  tv.tv_sec = (time_t)epoch;
  tv.tv_usec = 0;
  settimeofday(&tv, nullptr);
  gpsClockSet = true;
  gpsClockMs = millis();
  if (unset) Serial.printf("Saat GPS'ten kuruldu: 20%02d-%02d-%02d %02d:%02d:%02d UTC (saat kurulmamisti)\n", yy, mo, dd, hh, mi, ss);
  else       Serial.printf("Saat GPS'ten duzeltildi: 20%02d-%02d-%02d %02d:%02d:%02d UTC (fark %lld s)\n", yy, mo, dd, hh, mi, ss, (long long)diff);
}

static int gpsSysOf(const char* talker) {
  if (!strncmp(talker, "GP", 2)) return 0;
  if (!strncmp(talker, "GL", 2)) return 1;
  if (!strncmp(talker, "GA", 2)) return 2;
  if (!strncmp(talker, "GB", 2) || !strncmp(talker, "BD", 2)) return 3;
  return 4;
}

// GSV: her sistemin mesaj dizisi tamamlanınca o sistemin uyduları gökyüzü tablosunda yenilenir
static void gpsParseGsv(char** f, int n, int sys) {
  const int total = atoi(f[1]), num = atoi(f[2]);
  if (total < 1 || num < 1 || num > total) return;
  if (num == 1 || gpsSkyPendSys != sys) { gpsSkyPendN = 0; gpsSkyPendSys = sys; }
  const int cnt = (n - 4) / 4 < 4 ? (n - 4) / 4 : 4;      // (NMEA 4.1: sonda sinyal numarası alanı)
  for (int j = 0; j < cnt; j++) {
    const int k = 4 + 4 * j;
    if (!f[k][0] || gpsSkyPendN >= GPS_SKY_MAX) continue;
    GpsSat& g = gpsSkyPend[gpsSkyPendN];
    g.prn = (uint8_t)constrain(atoi(f[k]), 0, 255);
    g.el = (k + 1 < n && f[k + 1][0]) ? (uint8_t)constrain(atoi(f[k + 1]), 0, 90) : 255;      // 255: bilinmiyor
    g.az = (k + 2 < n && f[k + 2][0]) ? (uint16_t)(atoi(f[k + 2]) % 360) : 0xFFFF;
    g.snr = (k + 3 < n && f[k + 3][0]) ? (uint8_t)constrain(atoi(f[k + 3]), 0, 99) : 0;
    g.sys = (uint8_t)sys;
    gpsSkyPendN++;
  }
  if (num != total) return;
  int w = 0;                                             // bu sistemin eski uydularını at, yenilerini ekle
  for (int i = 0; i < gpsSkyN; i++) if (gpsSky[i].sys != sys) gpsSky[w++] = gpsSky[i];
  for (int i = 0; i < gpsSkyPendN && w < GPS_SKY_MAX; i++) gpsSky[w++] = gpsSkyPend[i];
  gpsSkyN = w;
  gpsSkySysMs[sys] = millis();
  gpsSkyPendN = 0;
  gpsSkyDirty = true;
}

static void gpsParseGsa(char** f, int n, int talkerSys) {
  int sys = talkerSys;
  if (n >= 19 && f[18][0]) {                             // NMEA 4.11 System ID: 1=GPS, 2=GLONASS, 3=Galileo, 4=BeiDou
    const int sid = atoi(f[18]);
    if (sid >= 1 && sid <= 4) sys = sid - 1;
  }
  const uint8_t bit = (uint8_t)(1u << (sys & 7));
  if (gpsGsaNewCycle || (gpsGsaSeenMask & bit) != 0 || millis() - gpsGsaMs > 300) {
    gpsUsedN = 0;
    gpsGsaSeenMask = 0;
    gpsGsaNewCycle = false;
  }
  gpsGsaSeenMask |= bit;
  gpsGsaMs = millis();
  gpsFixType = atoi(f[2]);
  for (int k = 3; k <= 14 && k < n; k++) {
    if (f[k][0] && gpsUsedN < (int)(sizeof(gpsUsed) / sizeof(gpsUsed[0]))) {
      gpsUsed[gpsUsedN].sys = (uint8_t)sys;
      gpsUsed[gpsUsedN].prn = (uint8_t)constrain(atoi(f[k]), 0, 255);
      gpsUsedN++;
    }
  }
}

static bool gpsSatUsed(uint8_t sys, uint8_t prn) {
  for (int i = 0; i < gpsUsedN; i++) {
    if (gpsUsed[i].prn != prn) continue;
    if (gpsUsed[i].sys == sys || gpsUsed[i].sys == 4) return true;
  }
  return false;
}

// Konum ayarı otomatikse: GPS konumu ayardaki yerden 500 m'den çok uzaksa ayarı yeniler (yalnızca bellekte;
// flaş yazımı ekranı titrettiği için kalıcı kaydı açıp kaparken ve elle yapılır, açılışta GPS yine bulur)
static void gpsAutoService(uint32_t now) {
  if (!gpsAuto || !gpsHasFix() || (gpsAutoMs != 0 && now - gpsAutoMs < 30000)) return;
  if (distanceKm(homeLat, homeLon, gpsLat, gpsLon) < GPS_AUTO_KM) return;
  gpsAutoMs = now;
  snprintf(homeName, sizeof(homeName), "GPS");
  applyLocation(round(gpsLat * 1e5) / 1e5, round(gpsLon * 1e5) / 1e5);
  Serial.printf("GPS: konum ayari kendiliginden yenilendi %.5f / %.5f\n", gpsLat, gpsLon);
}

// "ddmm.mmmm" / "dddmm.mmmm" -> derece
static double gpsDeg(const char* f, char hemi) {
  const double v = atof(f);
  const int d = (int)(v / 100.0);
  const double deg = d + (v - d * 100.0) / 60.0;
  return (hemi == 'S' || hemi == 'W') ? -deg : deg;
}

// Tam bir NMEA cümlesi ("$" ile başlar, satır sonu yok). Sağlama toplamı tutmayan atılır.
static void gpsSentence(char* s) {
  const bool show = GPS_SERIAL_LOG && screen == SCR_GPS;   // (GPS_SERIAL_LOG açıksa) sayfa açıkken cümleler seri porta da yazılır
  if (!nmeaChecksumValid(s)) {
    gpsBad++;
    gpsConsecBad++;
    if (show && gpsLocked) Serial.printf("NMEA ?? %.80s  (saglama toplami tutmuyor)\n", s);
    return;
  }
  char* star = strchr(s, '*');
  if (show) Serial.printf("NMEA %s\n", s);
  *star = 0;
  gpsSentences++;
  gpsConsecBad = 0;
  gpsGoodMs = millis();
  if (!gpsLocked) {                                      // bu hız doğru: kilitlen ve hatırla
    gpsLocked = true;
    Serial.printf("GPS: %lu baud ile okunuyor\n", (unsigned long)GPS_BAUD[gpsBaudIdx]);
    Preferences prefs;
    prefs.begin("airradar", true);
    const uint8_t saved = prefs.getUChar("gpsbd", 0);
    prefs.end();
    if (saved != gpsBaudIdx) { prefs.begin("airradar", false); prefs.putUChar("gpsbd", gpsBaudIdx); prefs.end(); }
  }
  char* f[24];
  int n = 0;
  f[n++] = s;
  for (char* c = s; *c && n < 24; c++) if (*c == ',') { *c = 0; f[n++] = c + 1; }
  if (strlen(f[0]) < 6) return;
  const char* type = f[0] + 3;                           // "$GPRMC", "$GNRMC" ... : konuşan sistem önemsiz
  if (!strcmp(type, "RMC") && n >= 10) {
    gpsGsaNewCycle = true;
    const bool statusA = (f[2][0] == 'A');
    const bool hasCoords = f[3][0] && f[4][0] && f[5][0] && f[6][0];
    if (statusA && hasCoords) {
      gpsLat = gpsDeg(f[3], f[4][0]);
      gpsLon = gpsDeg(f[5], f[6][0]);
      gpsKmh = f[7][0] ? (float)(atof(f[7]) * 1.852) : NAN;
      gpsCourse = f[8][0] ? (float)atof(f[8]) : NAN;
      gpsValid = true;
      gpsFixMs = millis();
    } else if (!statusA) {
      gpsValid = false;
    }
    if (statusA && strlen(f[1]) >= 6 && strlen(f[9]) == 6) gpsSetClock(f[1], f[9]);
    if (strlen(f[1]) >= 6 && strlen(f[9]) == 6)
      snprintf(gpsUtc, sizeof(gpsUtc), "20%.2s-%.2s-%.2s %.2s:%.2s:%.2s", f[9] + 4, f[9] + 2, f[9], f[1], f[1] + 2, f[1] + 4);
  } else if (!strcmp(type, "GGA") && n >= 10) {
    gpsGsaNewCycle = true;
    const int fixQ = atoi(f[6]);
    gpsSats = f[7][0] ? atoi(f[7]) : -1;
    gpsHdop = f[8][0] ? (float)atof(f[8]) : NAN;
    gpsAltM = (fixQ > 0 && f[9][0]) ? (float)atof(f[9]) : NAN;
    if (fixQ > 0 && f[2][0] && f[3][0] && f[4][0] && f[5][0]) {   // GGA-only fix desteği
      gpsLat = gpsDeg(f[2], f[3][0]);
      gpsLon = gpsDeg(f[4], f[5][0]);
      gpsValid = true;
      gpsFixMs = millis();
    } else if (fixQ == 0 && millis() - gpsFixMs >= 5000) {
      gpsValid = false;
    }
  } else if (!strcmp(type, "GSV") && n >= 4) {
    gpsParseGsv(f, n, gpsSysOf(f[0] + 1));
  } else if (!strcmp(type, "GSA") && n >= 15) {
    gpsParseGsa(f, n, gpsSysOf(f[0] + 1));
  }
}

static void drawGpsRow(int row) {
  char v[40], g[12];
  const bool fix = gpsHasFix();
  switch (row) {
    case GSET_RX:
      if (!gpsOn)          snprintf(v, sizeof(v), tr("OFF"));
      else if (hkEnabled() && hkGpsLockedNow()) snprintf(v, sizeof(v), "ON  C6 IO10  %lu baud", (unsigned long)hkGpsBaudNow());
      else if (hkEnabled() && hkGpsBaudNow())   snprintf(v, sizeof(v), tr("ON  C6 IO10  trying %lu"), (unsigned long)hkGpsBaudNow());
      else if (hkEnabled())                     snprintf(v, sizeof(v), tr("ON  waiting for the C6"));
      else if (gpsLocked)  snprintf(v, sizeof(v), "ON  IO19  %lu baud", (unsigned long)GPS_BAUD[gpsBaudIdx]);
      else                 snprintf(v, sizeof(v), tr("ON  IO19  trying %lu"), (unsigned long)GPS_BAUD[gpsBaudIdx]);
      drawValueRow(row, tr("RECEIVER"), v);
      break;
    case GSET_STATUS:
      if (!gpsOn)                                       snprintf(v, sizeof(v), "-");
      else if (gpsBytes == 0)                           snprintf(v, sizeof(v), tr("NO DATA: check wiring"));
      else if (millis() - gpsLastByteMs > 3000)         snprintf(v, sizeof(v), tr("DATA STOPPED"));
      else if (!gpsLocked)                              snprintf(v, sizeof(v), gpsSentences == 0 ? tr("FINDING THE SPEED") : tr("UNREADABLE DATA"));
      else if (!fix && gpsSats >= 0)                    snprintf(v, sizeof(v), tr("SEARCHING  %d sats"), gpsSats);
      else if (!fix)                                    snprintf(v, sizeof(v), tr("SEARCHING"));
      else if (gpsSats >= 0)                            snprintf(v, sizeof(v), tr("FIX  %d sats"), gpsSats);
      else                                              snprintf(v, sizeof(v), "FIX");
      drawValueRow(row, tr("STATUS"), v);
      break;
    case GSET_POS:
      if (fix) snprintf(v, sizeof(v), "%.5f / %.5f", gpsLat, gpsLon); else snprintf(v, sizeof(v), "-");
      drawValueRow(row, tr("POSITION"), v);
      break;
    case GSET_GRID:
      if (fix) { maidenhead(gpsLat, gpsLon, g); if (isnan(gpsAltM)) snprintf(v, sizeof(v), "%s", g); else snprintf(v, sizeof(v), "%s   %d m", g, (int)lroundf(gpsAltM)); }
      else snprintf(v, sizeof(v), "-");
      drawValueRow(row, tr("LOCATOR, ALTITUDE"), v);
      break;
    case GSET_MOVE:
      if (fix && !isnan(gpsKmh)) { if (isnan(gpsCourse) || gpsKmh < 2.0f) snprintf(v, sizeof(v), "%d km/h", (int)lroundf(gpsKmh)); else snprintf(v, sizeof(v), "%d km/h  %03d deg", (int)lroundf(gpsKmh), ((int)lroundf(gpsCourse)) % 360); }
      else snprintf(v, sizeof(v), "-");
      drawValueRow(row, tr("SPEED, COURSE"), v);
      break;
    case GSET_TIME:                                     // sonda: sistem saatini kim kurdu
      if (gpsOn && gpsUtc[0]) snprintf(v, sizeof(v), "%s %s", gpsUtc, gpsClockSet ? "GPS" : time(nullptr) > 1700000000 ? "NTP" : "");
      else snprintf(v, sizeof(v), "-");
      drawValueRow(row, tr("UTC TIME"), v);
      break;
    default:
      if (gpsNote[0]) snprintf(v, sizeof(v), "%s", gpsNote);
      else snprintf(v, sizeof(v), "%s", gpsAuto ? tr("AUTO") : tr("OFF"));
      drawValueRow(row, tr("MY LOCATION FROM GPS"), v);
      break;
  }
}

static void drawGps() {
  uiTitle(tr("GPS"));
  gpsDrawMs = millis();
  for (int i = 0; i < GSET_ROWS; i++) drawGpsRow(i);
  uiButton(GSKY_BTN_X, SET_BACK_Y, GSKY_BTN_W, SET_BACK_H, tr("SKY"), false);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.fillRect(SET_X, SET_Y0 + GSET_ROWS * SET_DY - 4, SET_W, 10, TFT_BLACK);
  lcd.drawString(gpsAuto ? tr("AUTO: my location follows the GPS when it moves more than 500 m") : tr("OFF: my location stays as set; tap to follow the GPS"), 240, SET_Y0 + GSET_ROWS * SET_DY - 4);
}

// ---------- GPS gökyüzü (HOME > GPS > SKY) ----------
const int GSKY_CX = 160, GSKY_CY = 232, GSKY_R = 140, GSKY_LX = 318, GSKY_LY = 100, GSKY_LH = 19, GSKY_ROWS = 14;
static const char* const GPS_SYS_TAG[5] = {"G", "R", "E", "C", "?"};

static uint16_t gpsSatColor(const GpsSat& g) {
  if (gpsSatUsed(g.sys, g.prn)) return greenBright;
  if (g.snr > 0) return (uint16_t)TFT_YELLOW;
  return greenDim;
}

static void drawGpsSky() {
  char buf[72];
  const uint32_t now = millis();
  gpsSkyDrawMs = now;
  gpsSkyDirty = false;
  uiTitle(tr("GPS SKY"));
  lcd.fillRect(15, 44, 450, 356, TFT_BLACK);
  int inView = 0, heard = 0;
  for (int i = 0; i < gpsSkyN; i++) if (now - gpsSkySysMs[gpsSky[i].sys] < 10000) { inView++; if (gpsSky[i].snr > 0) heard++; }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(green, TFT_BLACK);
  if (!gpsOn) snprintf(buf, sizeof(buf), tr("receiver is OFF - turn it on on the GPS page"));
  else if (inView == 0) snprintf(buf, sizeof(buf), tr("no satellite list yet (GSV sentences)"));
  else snprintf(buf, sizeof(buf), tr("in view %d, heard %d, used %d - fix %s%s%.1f"), inView, heard, gpsUsedN,
                gpsFixType >= 3 ? "3D" : gpsFixType == 2 ? "2D" : "none", isnan(gpsHdop) ? "" : " - HDOP ", isnan(gpsHdop) ? 0.0f : gpsHdop);
  if (inView && isnan(gpsHdop)) snprintf(buf + strlen(buf) - 3, 4, "   ");
  lcd.drawString(buf, 240, 48);
  // Gök kubbe: dış çember ufuk, içtekiler 30 ve 60 derece yükseklik; kuzey yukarıda
  lcd.drawCircle(GSKY_CX, GSKY_CY, GSKY_R, greenDim);
  lcd.drawCircle(GSKY_CX, GSKY_CY, GSKY_R * 2 / 3, greenDark);
  lcd.drawCircle(GSKY_CX, GSKY_CY, GSKY_R / 3, greenDark);
  lcd.drawFastHLine(GSKY_CX - GSKY_R, GSKY_CY, 2 * GSKY_R, greenDark);
  lcd.drawFastVLine(GSKY_CX, GSKY_CY - GSKY_R, 2 * GSKY_R, greenDark);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.setTextDatum(bottom_center); lcd.drawString("N", GSKY_CX, GSKY_CY - GSKY_R - 2);
  lcd.setTextDatum(top_center);    lcd.drawString("S", GSKY_CX, GSKY_CY + GSKY_R + 3);
  lcd.setTextDatum(middle_left);   lcd.drawString("E", GSKY_CX + GSKY_R + 4, GSKY_CY);
  lcd.setTextDatum(middle_right);  lcd.drawString("W", GSKY_CX - GSKY_R - 4, GSKY_CY);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.setTextDatum(top_left);
  lcd.drawString("30", GSKY_CX + 3, GSKY_CY - GSKY_R * 2 / 3 + 2);
  lcd.drawString("60", GSKY_CX + 3, GSKY_CY - GSKY_R / 3 + 2);
  for (int i = 0; i < gpsSkyN; i++) {
    const GpsSat& g = gpsSky[i];
    if (now - gpsSkySysMs[g.sys] >= 10000 || g.el > 90 || g.az >= 360) continue;
    const float r = GSKY_R * (90.0f - g.el) / 90.0f, a = g.az * (float)M_PI / 180.0f;
    const int x = GSKY_CX + (int)lroundf(r * sinf(a)), y = GSKY_CY - (int)lroundf(r * cosf(a));
    const uint16_t c = gpsSatColor(g);
    if (g.snr > 0) lcd.fillCircle(x, y, 7, c); else lcd.drawCircle(x, y, 7, c);
    lcd.setTextColor(c, TFT_BLACK);
    lcd.setTextDatum(middle_left);
    snprintf(buf, sizeof(buf), "%s%d", g.sys ? GPS_SYS_TAG[g.sys] : "", g.prn);
    lcd.drawString(buf, x + 10, y);
  }
  // Sağda: sinyal gücü (SNR, dB-Hz), güçlüden zayıfa
  int ord[GPS_SKY_MAX], m = 0;
  for (int i = 0; i < gpsSkyN; i++) if (now - gpsSkySysMs[gpsSky[i].sys] < 10000) ord[m++] = i;
  for (int a = 1; a < m; a++) for (int b = a; b > 0 && gpsSky[ord[b]].snr > gpsSky[ord[b - 1]].snr; b--) { const int t = ord[b]; ord[b] = ord[b - 1]; ord[b - 1] = t; }
  lcd.setTextDatum(top_left);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("SAT  EL  SNR"), GSKY_LX, GSKY_LY - 18);
  for (int k = 0; k < m && k < GSKY_ROWS; k++) {
    const GpsSat& g = gpsSky[ord[k]];
    const int y = GSKY_LY + k * GSKY_LH;
    const uint16_t c = gpsSatColor(g);
    lcd.setTextColor(c, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s%-3d %2s", g.sys ? GPS_SYS_TAG[g.sys] : " ", g.prn, "");
    lcd.drawTablo(buf, GSKY_LX, y + 4);
    if (g.el <= 90) { snprintf(buf, sizeof(buf), "%2d", g.el); lcd.drawString(buf, GSKY_LX + 30, y + 4); }
    const int w = g.snr * 80 / 50;
    lcd.fillRect(GSKY_LX + 50, y + 2, w > 80 ? 80 : w, GSKY_LH - 6, c);
    if (g.snr > 0) { snprintf(buf, sizeof(buf), "%d", g.snr); lcd.setTextColor(TFT_WHITE, TFT_BLACK); lcd.drawString(buf, GSKY_LX + 50 + (w > 80 ? 80 : w) + 3, y + 4); }
  }
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.drawString(tr("green: used for the fix   yellow: heard   ring: not heard   SNR dB-Hz"), 240, 384);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void gpsSkyTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) showScreen(SCR_GPS);
}

// C6'dan gelen, sağlama toplamı C6'da doğrulanmış bir NMEA cümlesi (58_yardimci_kart.ino çağırır).
// Burada yeniden doğrulanır ve S3'e doğrudan bağlı alıcıdan gelmiş gibi işlenir.
static void gpsFeedC6(const char* s, uint32_t now) {
  if (!gpsOn) return;                                    // GPS kapalıysa cümleler yok sayılır
  const size_t n = strlen(s);
  if (n == 0 || n >= sizeof(gpsLine)) { gpsBad++; return; }
  gpsBytes += (uint32_t)n + 2;
  gpsLastByteMs = now;
  if (!gpsLocked) {
    gpsLocked = true;                                    // (hızı C6 bulur; buradaki hız araması çalışmaz)
    Serial.println("GPS: cumleler C6 uzerinden geliyor");
  }
  memcpy(gpsLine, s, n + 1);
  gpsSentence(gpsLine);
}

// Ana döngüden: gelen baytları okur; GPS sayfası açıkken satırları saniyede bir yeniler
static void gpsService(uint32_t now) {
  if (gpsStarted) {
    for (int k = 0; k < 256 && Serial1.available() > 0; k++) {
      const int ch = Serial1.read();
      if (ch < 0) break;
      gpsBytes++;
      gpsLastByteMs = now;
      if (!gpsLocked && gpsSampleN < (int)sizeof(gpsSample)) gpsSample[gpsSampleN++] = (uint8_t)ch;
      if ((ch < 0x09) || (ch > 0x0D && ch < 0x20) || ch > 0x7E) gpsConsecBad++;
      if (ch == '$') gpsLen = 0;                         // yeni cümle
      if (ch == '\r' || ch == '\n') {
        if (gpsLen > 0) { gpsLine[gpsLen] = 0; gpsSentence(gpsLine); }
        gpsLen = 0;
      } else if (gpsLen < (int)sizeof(gpsLine) - 1) {
        gpsLine[gpsLen++] = (char)ch;
      } else {
        gpsLen = 0;                                      // çok uzun: bozuk
        gpsBad++;
        gpsConsecBad++;
      }
    }
  }
  if (gpsStarted) {
    // Hız arama: veri geliyor ama 2,5 saniyedir anlaşılır cümle yoksa sıradaki hız denenir.
    // Kilitliyken yalnızca gerçek bozuk/çerçeveleme hatası birikirse hız kilidi açılır (loop() gecikmeleri kilidi bozmaz).
    if (!gpsLocked && now - gpsScanMs >= 2500 && gpsBytes - gpsScanBytes >= 20) {
      gpsDumpSample(gpsBytes - gpsScanBytes);
      gpsBaudIdx = (uint8_t)((gpsBaudIdx + 1) % GPS_BAUDS);
      if (GPS_SERIAL_LOG) Serial.printf("GPS: okunamayan veri, %lu baud deneniyor\n", (unsigned long)GPS_BAUD[gpsBaudIdx]);
      gpsOpen();
    } else if (!gpsLocked && now - gpsScanMs >= 2500) {
      if (gpsBytes != gpsScanBytes) gpsDumpSample(gpsBytes - gpsScanBytes);
      gpsScanMs = now;                                   // (hiç ya da çok az veri: aynı hızda beklenir)
      gpsScanBytes = gpsBytes;
      gpsSampleN = 0;
    } else if (gpsLocked && gpsConsecBad >= 32 && (int32_t)(now - gpsGoodMs) >= 6000 && (int32_t)(now - gpsLastByteMs) < 1000) {
      gpsLocked = false;
      gpsConsecBad = 0;
      gpsScanMs = now;
      gpsScanBytes = gpsBytes;
    }
  }
  gpsAutoService(now);
  if (screen == SCR_GPS && now - gpsDrawMs >= 1000) {
    gpsDrawMs = now;
    for (int i = GSET_RX; i <= GSET_TIME; i++) drawGpsRow(i);
  }
  if (screen == SCR_GPS_SKY && (gpsSkyDirty || now - gpsSkyDrawMs >= 5000) && now - gpsSkyDrawMs >= 1000) drawGpsSky();
}

static void gpsTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { gpsNote[0] = 0; showScreen(SCR_HAM_CLOCK); return; }   // 5.49: GPS, STATION (saat) sayfasından açılır
  if (inRect(x, y, GSKY_BTN_X, SET_BACK_Y, GSKY_BTN_W, SET_BACK_H)) { gpsNote[0] = 0; showScreen(SCR_GPS_SKY); return; }
  if (inRect(x, y, SET_X, SET_Y0 + GSET_RX * SET_DY, SET_W, SET_H)) {
    gpsOn = !gpsOn;
    if (gpsOn) gpsBegin(); else gpsEnd();
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putUChar("gps", gpsOn ? 1 : 0);
    prefs.end();
    gpsNote[0] = 0;
    drawGps();
    return;
  }
  if (inRect(x, y, SET_X, SET_Y0 + GSET_USE * SET_DY, SET_W, SET_H)) {     // OFF <-> AUTO; AUTO'ya geçerken konum hemen alınır ve saklanır
    gpsAuto = !gpsAuto;
    gpsNote[0] = 0;
    lcd.fillScreen(TFT_BLACK);                          // (kayıt sırasında ekran titrer)
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putUChar("gpsauto", gpsAuto ? 1 : 0);
    prefs.end();
    if (gpsAuto) {
      if (gpsHasFix()) {
        const double lat = round(gpsLat * 1e5) / 1e5, lon = round(gpsLon * 1e5) / 1e5;
        snprintf(homeName, sizeof(homeName), "GPS");
        applyLocation(lat, lon);
        saveSettings();
        gpsAutoMs = millis();
        snprintf(gpsNote, sizeof(gpsNote), tr("AUTO, SET"));
        Serial.printf("GPS: konum ayarlandi %.5f / %.5f\n", lat, lon);
      } else {
        snprintf(gpsNote, sizeof(gpsNote), tr("AUTO, NO FIX"));
      }
    }
    drawGps();
  }
}
