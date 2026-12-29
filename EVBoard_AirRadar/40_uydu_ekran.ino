// =====================================================================================================
// MODÜL: Uydular: işleyiş ve ekranlar (HOME > SATELLITES)
// Geçiş listesi, uydu sayfası, geçiş sayfası (gökyüzü yolu), Doppler tablosu, izlenecek uyduların seçimi,
// geçiş uyarıları. Yörünge hesabı (SGP4, satLookAt, satFindPassesFast / Precise) ve TLE indirme ana dosyadadır.
// Ana dosyadan ayrıldı (5.26); kod değişmedi.
// =====================================================================================================

// ---------- Uydular: işleyiş ve ekranlar ----------
// SCR_SAT       bütün seçili uyduların geçişleri, zamana göre tek listede
// SCR_SAT_INFO  bir uydu: frekanslar, şu anki yeri, sıradaki geçişleri
// SCR_SAT_PASS  bir geçiş: gökyüzündeki yolu, saatler, Doppler'e göre frekanslar
// SCR_SAT_PICK  izlenecek uyduların seçimi (ayarlardan açılır)
static const char* compass16(float azDeg) {
  static const char* const N[16] = {"N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE", "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"};
  return N[((int)((azDeg + 11.25f) / 22.5f)) & 15];
}

const int SATL_ROWS = 10, SATL_Y0 = 68, SATL_H = 31;            // geçiş listesi
const int SATI_ROWS = 6,  SATI_Y0 = 212, SATI_H = 31;           // uydu sayfasındaki geçişler
const int SATP_CX = 130, SATP_CY = 170, SATP_R = 98;            // gökyüzü çizimi
const int SATP_ARC = 48;                                        // yolun kaç parçayla çizildiği
const int SATK_ROWS = 7;                                        // seçim sayfasında bir sayfadaki uydu

static int      satSelSat = 0;                    // uydu / geçiş sayfasında gösterilen uydu
static SatPass  satSelPass;                       // geçiş sayfasında gösterilen geçiş (liste yenilense de kalır)
static double   satSelRrAos = 0, satSelRrLos = 0; // doğuşta ve batışta uzaklaşma hızı (km/sn)
static int16_t  satArcX[SATP_ARC + 1], satArcY[SATP_ARC + 1];
static int      satArcN = 0;
static int      satPassState = -1;                // geçiş sayfasında çizili durum: 0 bekliyor, 1 sürüyor, 2 bitti
static uint32_t satShownSig = 0;                  // listenin ekrandaki hali (değişince yeniden çizilir)

static double siteAltM();                         // istasyonun yüksekliği (48_konum.ino): elle / GPS / arazi modeli

static bool satIsLinear(int sat) {
  if (sat < 0 || sat >= SAT_COUNT) return false;
  return strstr(SAT_LIST[sat].mode, "SSB") != nullptr || strstr(SAT_LIST[sat].mode, "CW") != nullptr;
}

// Uyarılar: geçiş sayfasındaki ALARM düğmesiyle kurulur; NVS "salm" ile yeniden başlatmada korunur
const int SAT_ALARMS = 6;
const uint32_t SAT_ALARM_MAGIC = 0x5A1A0001UL;
struct SatAlarmBlob {
  uint32_t magic;
  uint32_t catnr[SAT_ALARMS];
  uint32_t aos[SAT_ALARMS];
  uint8_t  stage[SAT_ALARMS];
};
static uint8_t  satAlarmSat[SAT_ALARMS];
static uint32_t satAlarmAos[SAT_ALARMS];          // 0: boş
static uint8_t  satAlarmStage[SAT_ALARMS];        // 1: ön uyarı çalındı
static uint32_t satAlarmFullMs = 0;               // 6/6 dolu uyarısının başlangıcı

static void satAlarmsSave() {
  SatAlarmBlob b;
  memset(&b, 0, sizeof(b));
  b.magic = SAT_ALARM_MAGIC;
  for (int i = 0; i < SAT_ALARMS; i++) {
    if (satAlarmAos[i] != 0 && satAlarmSat[i] < SAT_COUNT && SAT_LIST[satAlarmSat[i]].catnr != 0) {
      b.catnr[i] = SAT_LIST[satAlarmSat[i]].catnr;
      b.aos[i]   = satAlarmAos[i];
      b.stage[i] = satAlarmStage[i];
    }
  }
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putBytes("salm", &b, sizeof(b));
  prefs.end();
}

static void satAlarmsLoad() {
  memset(satAlarmSat, 0, sizeof(satAlarmSat));
  memset(satAlarmAos, 0, sizeof(satAlarmAos));
  memset(satAlarmStage, 0, sizeof(satAlarmStage));
  SatAlarmBlob b;
  Preferences prefs;
  prefs.begin("airradar", true);
  const size_t n = prefs.getBytesLength("salm");
  if (n == sizeof(b)) {
    prefs.getBytes("salm", &b, sizeof(b));
    if (b.magic == SAT_ALARM_MAGIC) {
      for (int i = 0; i < SAT_ALARMS; i++) {
        if (b.aos[i] == 0 || b.catnr[i] == 0) continue;
        for (int k = 0; k < SAT_COUNT; k++) {
          if (SAT_LIST[k].catnr == b.catnr[i]) {
            satAlarmSat[i]   = (uint8_t)k;
            satAlarmAos[i]   = b.aos[i];
            satAlarmStage[i] = b.stage[i];
            break;
          }
        }
      }
    }
  }
  prefs.end();
}

static int satAlarmFind(int sat, uint32_t aos) {
  for (int i = 0; i < SAT_ALARMS; i++) {
    // Liste yeniden hesaplanınca doğuş anı bir iki saniye oynayabilir
    if (satAlarmAos[i] != 0 && satAlarmSat[i] == sat && labs((long)satAlarmAos[i] - (long)aos) < 120) return i;
  }
  return -1;
}

// Dönüş: 1 = kuruldu, 0 = kaldırıldı, -1 = dolu (6/6)
static int satAlarmToggle(int sat, uint32_t aos) {
  const int i = satAlarmFind(sat, aos);
  if (i >= 0) { satAlarmAos[i] = 0; satAlarmFullMs = 0; satAlarmsSave(); return 0; }
  for (int k = 0; k < SAT_ALARMS; k++) {
    if (satAlarmAos[k] == 0) {
      satAlarmSat[k] = (uint8_t)sat;
      satAlarmAos[k] = aos;
      satAlarmStage[k] = 0;
      satAlarmFullMs = 0;
      satAlarmsSave();
      return 1;
    }
  }
  satAlarmFullMs = millis() ? millis() : 1;
  return -1;                                            // yer yok (6/6 dolu)
}

// Kurulu uyarıların zamanı geldiyse hoparlörden ses verir (hangi modda olursak olalım)
static void satAlarmService(uint32_t unix) {
  if (unix < 1700000000UL) return;
  bool changed = false;
  for (int i = 0; i < SAT_ALARMS; i++) {
    if (satAlarmAos[i] == 0) continue;
    const uint32_t lead = (uint32_t)SAT_ALARM_MIN[satAlarmIdx] * 60UL;
    if (unix >= satAlarmAos[i]) {                       // doğuş anı: uzun tek ses
      if (unix < satAlarmAos[i] + 60 && sndSat && sndBegin()) { audioBeep(1175, 250); audioBeep(1568, 500); }
      Serial.printf("Uydu uyarisi: %s dogdu\n", SAT_LIST[satAlarmSat[i]].name);
      screenWake();
      satAlarmAos[i] = 0;
      changed = true;
    } else if (satAlarmStage[i] == 0 && unix + lead >= satAlarmAos[i]) {      // ön uyarı: üç kısa ses
      satAlarmStage[i] = 1;
      if (sndSat && sndBegin()) { audioBeep(880, 160); audioBeep(1175, 160); audioBeep(880, 160); }
      Serial.printf("Uydu uyarisi: %s %lu sn sonra doguyor\n", SAT_LIST[satAlarmSat[i]].name, (unsigned long)(satAlarmAos[i] - unix));
      screenWake();
      changed = true;
    }
  }
  if (changed) satAlarmsSave();
}

// Bitmemiş geçişler arasında k'ıncı olanın satPasses[] içindeki yeri (yoksa -1).
// sat >= 0 ise yalnızca o uydunun geçişleri sayılır.
static int satNth(int k, int sat, uint32_t unix) {
  for (int i = 0; i < satPassCount; i++) {
    if (satPasses[i].los <= unix || (sat >= 0 && satPasses[i].sat != sat)) continue;
    if (k-- == 0) return i;
  }
  return -1;
}

static int satCountFor(int sat, uint32_t unix) {
  int n = 0;
  for (int i = 0; i < satPassCount; i++) {
    if (satPasses[i].los > unix && (sat < 0 || satPasses[i].sat == sat)) n++;
  }
  return n;
}

// Sırası gelen işi (veri indirme, geçiş hesabı) arka plan görevine verir ve sonucunu alır
static void satService(uint32_t now) {
  static bool loaded = false;
  static uint32_t lastAlarmMs = 0;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (now - lastAlarmMs >= 1000) { lastAlarmMs = now; satAlarmService(unix); }
  if (appMode != MODE_SAT || wifiSetupActive) return;
  if (!satAlloc()) return;
  if (!loaded) {                                        // saklanan öğeler ilk girişte okunur
    loaded = true;
    satLoad();
  }

  if (satReady) {                                       // arka plan işi bitti
    satReady = false;
    satBusy = false;
    if (satNewElements) {
      memcpy(satOrbits, satPendOrbits, sizeof(SatOrbit) * SAT_COUNT);
      satHaveMask = satPendMask;
      satFetchedUnix = unix;
      satPartialMissing = satPendPartial;
      satHttp = satPendPartial ? satPendHttp : 0;
      if (satPendPartial) satRetryUnix = unix + SAT_PARTIAL_RETRY_S;
      satPassesUnix = 0;                                // yeni öğelerle geçişleri yeniden hesapla
      // Flaşa yazarken görüntü bozulduğu için (bkz. tileRun) ekran o an düz siyah tutulur
      const bool ours = screen == SCR_SAT || screen == SCR_SAT_INFO || screen == SCR_SAT_PASS || screen == SCR_SAT_DOPPLER || screen == SCR_SAT_MAP;
      if (ours) lcd.fillScreen(TFT_BLACK);
      satSave();
      if (ours) showScreen(screen);
    } else if (satPendHttp != 0) {                      // CelesTrak'ın kuralı: hatada üsteleme
      satHttp = satPendHttp;
      satRetryUnix = unix + SAT_BACKOFF_S;
    }
    if (!satPendFetchOnly) {
      satPassCount = satPendCount;
      memcpy(satPasses, satPendPasses, sizeof(SatPass) * SAT_MAX_PASSES);
      satPassesUnix = unix;
      satPassLat = satJobLat;
      satPassLon = satJobLon;
      satPassMinEl = satJobMinEl;
      satPassMask = satJobMask;
      satPassPrecise = satJobPrecise;
    }
    if (screen == SCR_SAT)           { uiButton(8, LB_Y, 94, LB_H, tr("REF TLE"), false); drawSatRows(); drawSatFooter(); }
    else if (screen == SCR_SAT_INFO) drawSatInfoPasses();
  }

  if (unix < 1700000000UL || satBusy || fetchTaskHandle == nullptr) return;     // saat henüz ayarlanmadı ya da iş sürüyor
  const bool online = WiFi.status() == WL_CONNECTED;
  const bool stale = satHaveMask == 0 || (unix > satFetchedUnix && unix - satFetchedUnix > SAT_REFRESH_S) || satPartialMissing;
  const bool triedLately = satAttemptMagic == SAT_ATTEMPT_MAGIC && unix >= satAttemptUnix && unix - satAttemptUnix < SAT_ATTEMPT_GAP_S;
  const bool needFetch = online && (satForceFetch || (stale && unix >= satRetryUnix && (!triedLately || satPartialMissing)));
  const bool needPasses = satHaveMask != 0 && (satPassesUnix == 0 || satPassLat != homeLat || satPassLon != homeLon ||
                                               satPassMinEl != SAT_MIN_EL[satMinElIdx] || satPassMask != satEnabled || satPassPrecise != satPrecise ||
                                               unix - satPassesUnix > SAT_RECALC_S);
  if (needFetch || needPasses) {
    satWantFetch = needFetch;
    if (needFetch) {
      satForceFetch = false;
      satAttemptUnix = unix;
      satAttemptMagic = SAT_ATTEMPT_MAGIC;
    }
    satJobLat = homeLat;
    satJobLon = homeLon;
    satJobAltM = siteAltM();
    satJobMinEl = SAT_MIN_EL[satMinElIdx];
    satJobMask = satEnabled;
    satJobPrecise = satPrecise;
    satBusy = true;
    satJob = true;
    xTaskNotifyGive(fetchTaskHandle);
    if (screen == SCR_SAT && needFetch) uiButton(8, LB_Y, 94, LB_H, tr("REF TLE"), true);
  }
}

// "1h05m", "12:05" ya da geçiş sürüyorsa "NOW"
static void satFmtWait(char* buf, size_t n, const SatPass& p, uint32_t unix) {
  if (p.aos <= unix) { snprintf(buf, n, tr("NOW")); return; }
  const uint32_t w = p.aos - unix;
  if (w >= 3600) snprintf(buf, n, "%luh%02lum", (unsigned long)(w / 3600), (unsigned long)((w / 60) % 60));
  else           snprintf(buf, n, "%lu:%02lu", (unsigned long)(w / 60), (unsigned long)(w % 60));
}

static uint16_t satPassColor(const SatPass& p) {        // yüksek geçişler (en elverişlileri) sarı, alçaklar soluk
  return p.maxElDeg >= 40.0f ? (uint16_t)TFT_YELLOW : p.maxElDeg >= 15.0f ? greenBright : green;
}

// ----- Geçiş listesi (ana ekran) -----
static int satListPages(uint32_t unix) {
  const int n = satCountFor(-1, unix);
  return n > 0 ? (n + SATL_ROWS - 1) / SATL_ROWS : 1;
}

// Yalnızca "kalan süre" sütunu; saniyede bir yenilenir
static void drawSatWaits() {
  char buf[16];
  const uint32_t unix = (uint32_t)time(nullptr);
  lcd.setTextSize(2);
  lcd.setTextDatum(top_right);
  for (int r = 0; r < SATL_ROWS; r++) {
    const int i = satNth(satListPage * SATL_ROWS + r, -1, unix);
    if (i < 0) break;
    const SatPass& p = satPasses[i];
    satFmtWait(buf, sizeof(buf), p, unix);
    lcd.setTextPadding(92);
    lcd.setTextColor(p.aos <= unix ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
    lcd.drawString(buf, 466, SATL_Y0 + r * SATL_H + 7);
  }
  lcd.setTextPadding(0);
}

static void drawSatRows() {
  char buf[40];
  const uint32_t unix = (uint32_t)time(nullptr);
  const int total = satCountFor(-1, unix);
  if (satListPage >= satListPages(unix)) satListPage = satListPages(unix) - 1;
  if (satListPage < 0) satListPage = 0;
  const int first = satListPage * SATL_ROWS;
  const int last = first + SATL_ROWS < total ? first + SATL_ROWS : total;
  satShownSig = (uint32_t)total * 2654435761UL ^ (uint32_t)satNth(0, -1, unix);

  // Üst çubuğun ortası: hangi geçişlerin göründüğü ("1-10/87")
  const int midX = LB_PREV_X + LB_PREV_W + 2;
  lcd.fillRect(midX, LB_Y, LB_NEXT_X - midX - 2, LB_H, TFT_BLACK);
  if (total > 0) snprintf(buf, sizeof(buf), "%d-%d/%d", first + 1, last, total);
  else           snprintf(buf, sizeof(buf), tr("NO PASSES"));
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(buf, 240, LB_Y + LB_H / 2);

  lcd.fillRect(MARGIN + 1, SATL_Y0 - 16, 468, SATL_ROWS * SATL_H + 18, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("SATELLITE"), 14, SATL_Y0 - 13);
  lcd.drawString(tr("DAY"), 104, SATL_Y0 - 13);
  lcd.drawString(tr("RISE"), 172, SATL_Y0 - 13);
  lcd.drawString(tr("EL"), 244, SATL_Y0 - 13);
  lcd.drawString(tr("DUR"), 278, SATL_Y0 - 13);
  lcd.drawString(tr("SUN"), 324, SATL_Y0 - 13);
  lcd.setTextDatum(top_right);
  lcd.drawString(tr("STARTS IN"), 466, SATL_Y0 - 13);

  if (total == 0) {
    const char* msg = tr("No passes in the next 48 hours");
    if (unix < 1700000000UL)                        msg = tr("Waiting for the clock (needs WiFi)");
    else if (satHaveMask == 0)                      msg = satHttp != 0 ? tr("Orbit data could not be downloaded") : satBusy ? tr("Downloading orbit data...") : tr("Waiting to download orbit data");
    else if ((satEnabled & satHaveMask) == 0)       msg = tr("No satellite selected (MENU > SETTINGS)");
    else if (satBusy || satPassesUnix == 0)         msg = tr("Calculating passes...");
    lcd.setTextSize(2);
    lcd.setTextDatum(middle_center);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(msg, 240, SATL_Y0 + 4 * SATL_H);
    return;
  }
  const uint16_t eclColor = uiRgb(90, 145, 255);
  for (int r = 0; r < last - first; r++) {
    const SatPass& p = satPasses[satNth(first + r, -1, unix)];
    const int y = SATL_Y0 + r * SATL_H + 7;
    const time_t ta = (time_t)p.aos;
    struct tm a;
    localtime_r(&ta, &a);
    lcd.setTextSize(2);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(satAlarmFind(p.sat, p.aos) >= 0 ? (uint16_t)TFT_CYAN : (uint16_t)TFT_YELLOW, TFT_BLACK);
    lcd.drawString(SAT_LIST[p.sat].name, 14, y);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%02d.%02d", a.tm_mday, a.tm_mon + 1);
    lcd.drawString(buf, 104, y);
    if (p.inProgress && p.aos <= unix) {
      lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
      lcd.drawString(tr("LIVE"), 172, y);
    } else {
      snprintf(buf, sizeof(buf), "%02d:%02d", a.tm_hour, a.tm_min);
      lcd.drawString(buf, 172, y);
    }
    lcd.setTextColor(satPassColor(p), TFT_BLACK);
    snprintf(buf, sizeof(buf), "%2d", (int)lroundf(p.maxElDeg));
    lcd.drawString(buf, 240, y);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%2lum", (unsigned long)((p.los - p.aos + 30) / 60));
    lcd.drawString(buf, 274, y);
    // Güneşlenme / Gölge rozeti (AO-91 ve görsel ISS geçişleri için kritik)
    lcd.setTextSize(1);
    lcd.drawRect(320, y + 1, 28, 13, p.sunlit ? (uint16_t)TFT_YELLOW : eclColor);
    lcd.setTextDatum(middle_center);
    lcd.setTextColor(p.sunlit ? (uint16_t)TFT_YELLOW : eclColor, TFT_BLACK);
    lcd.drawString(p.sunlit ? tr("SUN") : tr("ECL"), 334, y + 8);
    lcd.drawFastHLine(12, y + SATL_H - 9, 456, greenDark);
  }
  drawSatWaits();
}

// Alt bölüm: sıradaki geçiş, veri durumu, konum ve saat. Saniyede bir yenilenir.
static void drawSatFooter() {
  char buf[96];
  const uint32_t unix = (uint32_t)time(nullptr);
  lcd.fillRect(MARGIN + 1, 382, 468, 86, TFT_BLACK);
  lcd.setTextDatum(top_center);

  lcd.setTextSize(2);
  const int i = satNth(0, -1, unix);
  if (i >= 0) {
    const SatPass& p = satPasses[i];
    if (p.aos <= unix) {
      const uint32_t left = p.los - unix;
      snprintf(buf, sizeof(buf), tr("%s IS UP - sets in %lu:%02lu"), SAT_LIST[p.sat].name, (unsigned long)(left / 60), (unsigned long)(left % 60));
      lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    } else {
      const uint32_t w = p.aos - unix;
      snprintf(buf, sizeof(buf), tr("NEXT: %s in %lu:%02lu:%02lu"), SAT_LIST[p.sat].name, (unsigned long)(w / 3600), (unsigned long)((w / 60) % 60), (unsigned long)(w % 60));
      lcd.setTextColor(w < 600 ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
    }
    lcd.drawString(buf, 240, 388);
  }
  const time_t t = (time_t)unix;
  struct tm tmv;
  if (unix > 1700000000UL && localtime_r(&t, &tmv)) snprintf(buf, sizeof(buf), "%.16s  %02d:%02d:%02d", homeName, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
  else                                              snprintf(buf, sizeof(buf), "%.16s  --:--:--", homeName);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(buf, 240, 414);

  // Durum satırı: yörünge verisinin yaşı (en eski uydunun) ya da sorun
  lcd.setTextSize(1);
  uint16_t color = greenDim;
  if (unix < 1700000000UL) {
    snprintf(buf, sizeof(buf), tr("waiting for the clock (needs WiFi)"));
    color = TFT_YELLOW;
  } else if (satHaveMask == 0) {
    color = TFT_YELLOW;
    if (satHttp != 0)                           snprintf(buf, sizeof(buf), tr("CELESTRAK: ERROR %d - tap REF TLE to retry"), satHttp);
    else if (WiFi.status() != WL_CONNECTED)     snprintf(buf, sizeof(buf), tr("no WiFi - orbit data not downloaded yet"));
    else if (!satBusy && satAttemptMagic == SAT_ATTEMPT_MAGIC && unix >= satAttemptUnix && unix - satAttemptUnix < SAT_ATTEMPT_GAP_S)
      snprintf(buf, sizeof(buf), tr("orbit data: next download attempt in %lu min (or tap REF TLE)"), (unsigned long)((SAT_ATTEMPT_GAP_S - (unix - satAttemptUnix)) / 60 + 1));
    else                                        snprintf(buf, sizeof(buf), tr("downloading orbit data..."));
  } else {
    double oldest = 0;
    int have = 0, totalActive = 0;
    for (int k = 0; k < SAT_COUNT; k++) {
      if (SAT_LIST[k].catnr == 0) continue;
      totalActive++;
      if (!(satHaveMask & (1u << k))) continue;
      have++;
      if (oldest == 0 || satOrbits[k].epochUnix < oldest) oldest = satOrbits[k].epochUnix;
    }
    const uint32_t ageH = (double)unix > oldest ? (uint32_t)(((double)unix - oldest) / 3600.0) : 0;
    if (ageH > 14 * 24)    { snprintf(buf, sizeof(buf), tr("orbit data up to %lu days old: times may be off"), (unsigned long)(ageH / 24)); color = TFT_YELLOW; }
    else if (satHttp != 0) { snprintf(buf, sizeof(buf), tr("%d/%d sats - %lu h old - partial/failed (%d)"), have, totalActive, (unsigned long)ageH, satHttp); color = TFT_YELLOW; }
    else if (satBusy)      snprintf(buf, sizeof(buf), tr("updating..."));
    else                   snprintf(buf, sizeof(buf), tr("%d of %d satellites - orbit data up to %lu h old - CelesTrak"), have, totalActive, (unsigned long)ageH);
  }
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 440);
  lcd.setTextColor(greenDim, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("passes above %d deg, next %d h, local time - tap a row for the satellite"), (int)SAT_MIN_EL[satMinElIdx], SAT_WINDOW_H);
  if (msgUnread() > 0 || meshUnread > 0) {              // başka moddan gelen mesajlar: bu satırın yerine
    buf[0] = 0;
    if (msgUnread() > 0) snprintf(buf, sizeof(buf), tr("APRS: %d NEW MESSAGE%s"), msgUnread(), (msgUnread() > 1 && uiLang == LANG_EN ? "S" : ""));
    if (meshUnread > 0)  snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), tr("%sMESH: %d NEW MESSAGE%s"), buf[0] ? "  -  " : "", (int)meshUnread, (meshUnread > 1 && uiLang == LANG_EN ? "S" : ""));
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  }
  lcd.setTextPadding(440);
  lcd.drawString(buf, 240, 454);
  lcd.setTextPadding(0);
}

static void drawSatScreen() {
  lcd.fillScreen(TFT_BLACK);
  uiCerceve();
  uiButton(8, LB_Y, 94, LB_H, tr("REF TLE"), satBusy);
  uiButton(LB_PREV_X, LB_Y, LB_PREV_W, LB_H, "<", false);
  uiButton(LB_NEXT_X, LB_Y, LB_NEXT_W, LB_H, ">", false);
  uiButton(LB_MENU_X, LB_Y, LB_MENU_W, LB_H, tr("MENU"), false);
  if (satPasses == nullptr) return;                     // (bellek ayrılamadı)
  drawSatRows();
  drawSatFooter();
}

// Saniyede bir: süreler ilerler; bir geçiş bitince liste kayar
static void satListTick() {
  if (satPasses == nullptr) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t sig = (uint32_t)satCountFor(-1, unix) * 2654435761UL ^ (uint32_t)satNth(0, -1, unix);
  if (sig != satShownSig) drawSatRows(); else drawSatWaits();
  drawSatFooter();
}

// ----- Uydu sayfası -----
static void satFmtMHz(char* buf, size_t n, double khz, int decimals) {
  if (khz <= 0.0) { snprintf(buf, n, "-"); return; }
  snprintf(buf, n, "%.*f", decimals, khz / 1000.0);
}

// Şu anki yön ve yer; saniyede bir yenilenir
static void drawSatInfoNow() {
  char buf[72];
  const uint32_t unix = (uint32_t)time(nullptr);
  lcd.fillRect(15, 146, 450, 44, TFT_BLACK);
  uiKutu(15, 146, 450, 44, 0, greenDim);
  lcd.setTextDatum(top_center);
  SatLook k;
  if (!(satHaveMask & (1u << satSelSat)) || unix < 1700000000UL || !satLookAt(satOrbits[satSelSat], (double)unix, homeLat, homeLon, siteAltM(), k)) {
    lcd.setTextSize(2);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("no orbit data for this satellite"), 240, 160);
    return;
  }
  lcd.setTextSize(2);
  lcd.setTextColor(k.elDeg > 0.0 ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
  snprintf(buf, sizeof(buf), "AZ %03d %-3s  EL %3d  %5d km", ((int)lround(k.azDeg)) % 360, compass16((float)k.azDeg), (int)lround(k.elDeg), (int)lround(k.rangeKm));
  lcd.drawString(buf, 240, 151);
  lcd.setTextSize(1);
  lcd.setTextColor(k.sunlit ? (uint16_t)TFT_YELLOW : uiRgb(90, 145, 255), TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("over %.1f%c %.1f%c, %d km [%s]%s"), fabs(k.subLatDeg), k.subLatDeg >= 0 ? 'N' : 'S', fabs(k.subLonDeg), k.subLonDeg >= 0 ? 'E' : 'W',
           (int)lround(k.altKm), k.sunlit ? "SUN" : "ECL", k.elDeg > 0.0 ? tr(" - ABOVE HORIZON") : "");
  lcd.drawString(buf, 240, 175);
  lcd.setTextDatum(top_right);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(tr("MAP >"), 460, 175);                    // kutuya dokununca harita (42_uydu_harita.ino)
}

static void drawSatInfoPasses() {
  char buf[96];
  const uint32_t unix = (uint32_t)time(nullptr);
  const int total = satCountFor(satSelSat, unix);
  const int pages = total > 0 ? (total + SATI_ROWS - 1) / SATI_ROWS : 1;
  if (satInfoPage >= pages) satInfoPage = pages - 1;
  if (satInfoPage < 0) satInfoPage = 0;
  const int first = satInfoPage * SATI_ROWS;
  const int last = first + SATI_ROWS < total ? first + SATI_ROWS : total;

  lcd.fillRect(15, 194, 450, SATI_Y0 - 194 + SATI_ROWS * SATI_H + 2, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (total > 0) snprintf(buf, sizeof(buf), tr("PASSES %d-%d OF %d     DAY, RISE - SET, MAX EL, DIR, SUN/ECL"), first + 1, last, total);
  else           snprintf(buf, sizeof(buf), tr("PASSES"));
  lcd.drawString(buf, 18, 198);
  lcd.setTextSize(2);
  if (total == 0) {
    const char* msg = tr("none in the next 48 hours");
    if (!(satHaveMask & (1u << satSelSat)))       msg = tr("no orbit data");
    else if (!(satEnabled & (1u << satSelSat)))   msg = tr("switched off in SETTINGS");
    else if (satBusy || satPassesUnix == 0)       msg = tr("calculating...");
    lcd.setTextDatum(middle_center);
    lcd.drawString(msg, 240, SATI_Y0 + 2 * SATI_H);
    return;
  }
  const uint16_t eclColor = uiRgb(90, 145, 255);
  for (int r = 0; r < last - first; r++) {
    const SatPass& p = satPasses[satNth(first + r, satSelSat, unix)];
    const int y = SATI_Y0 + r * SATI_H + 7;
    const time_t ta = (time_t)p.aos, tl = (time_t)p.los;
    struct tm a, l;
    localtime_r(&ta, &a);
    localtime_r(&tl, &l);
    lcd.setTextSize(2);
    if (p.inProgress && p.aos <= unix) {
      snprintf(buf, sizeof(buf), "NOW   -%02d:%02d  %2d  %3s>%s", l.tm_hour, l.tm_min,
               (int)lroundf(p.maxElDeg), compass16(p.azAosDeg), compass16(p.azLosDeg));
    } else {
      snprintf(buf, sizeof(buf), "%02d.%02d %02d:%02d-%02d:%02d %2d %3s>%s", a.tm_mday, a.tm_mon + 1, a.tm_hour, a.tm_min, l.tm_hour, l.tm_min,
               (int)lroundf(p.maxElDeg), compass16(p.azAosDeg), compass16(p.azLosDeg));
    }
    lcd.setTextDatum(top_left);
    lcd.setTextColor(p.aos <= unix ? (uint16_t)TFT_WHITE : satPassColor(p), TFT_BLACK);
    lcd.drawTablo(buf, 18, y);
    lcd.setTextSize(1);
    lcd.setTextDatum(middle_right);
    lcd.setTextColor(p.sunlit ? (uint16_t)TFT_YELLOW : eclColor, TFT_BLACK);
    lcd.drawString(p.sunlit ? tr("SUN") : tr("ECL"), 460, y + 8);
    lcd.drawFastHLine(18, y + SATI_H - 9, 444, greenDark);
  }
}

static void drawSatInfo() {
  char buf[72], f1[16], f2[16];
  const SatInfo& s = SAT_LIST[satSelSat];
  uiTitle(s.name);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(tr(s.mode), 240, 52);
  satFmtMHz(f1, sizeof(f1), s.downKHz, 3);
  satFmtMHz(f2, sizeof(f2), s.upKHz, 3);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  if (s.downKHz > 0) snprintf(buf, sizeof(buf), tr("LISTEN   %s MHz"), f1);
  else               snprintf(buf, sizeof(buf), tr("NORAD %lu (no freq set)"), (unsigned long)s.catnr);
  lcd.drawString(buf, 240, 76);
  if (s.upKHz > 0 && s.toneDHz) snprintf(buf, sizeof(buf), tr("TRANSMIT %s MHz  TONE %d.%d"), f2, s.toneDHz / 10, s.toneDHz % 10);
  else if (s.upKHz > 0)         snprintf(buf, sizeof(buf), tr("TRANSMIT %s MHz"), f2);
  else                          snprintf(buf, sizeof(buf), tr("set freq in Web Panel"));
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(buf, 240, 100);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr(s.note), 240, 126);
  drawSatInfoNow();
  drawSatInfoPasses();
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, tr("BACK"), false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
}

static void openSatInfo(int sat) {
  satSelSat = sat;
  satInfoPage = 0;
  showScreen(SCR_SAT_INFO);
}

// ----- Geçiş sayfası -----
// Gökyüzü çizimi: ortası tepe noktası, dış halka ufuk, kuzey yukarıda
static void satSkyPoint(double azDeg, double elDeg, int& x, int& y) {
  double e = elDeg < 0.0 ? 0.0 : elDeg;
  const double r = SATP_R * (90.0 - e) / 90.0;
  x = SATP_CX + (int)lround(r * sin(azDeg * SAT_DEG));
  y = SATP_CY - (int)lround(r * cos(azDeg * SAT_DEG));
}

static void drawSatSky() {
  const uint32_t unix = (uint32_t)time(nullptr);
  lcd.fillRect(15, 50, 232, 240, TFT_BLACK);
  lcd.drawCircle(SATP_CX, SATP_CY, SATP_R, green);                      // ufuk
  lcd.drawCircle(SATP_CX, SATP_CY, SATP_R * 2 / 3, greenDark);          // 30 derece
  lcd.drawCircle(SATP_CX, SATP_CY, SATP_R / 3, greenDark);              // 60 derece
  lcd.drawFastHLine(SATP_CX - SATP_R, SATP_CY, 2 * SATP_R, greenDark);
  lcd.drawFastVLine(SATP_CX, SATP_CY - SATP_R, 2 * SATP_R, greenDark);
  lcd.setTextSize(2);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString("N", SATP_CX, SATP_CY - SATP_R - 11);
  lcd.drawString("S", SATP_CX, SATP_CY + SATP_R + 12);
  lcd.drawString("E", SATP_CX + SATP_R + 10, SATP_CY);
  lcd.drawString("W", SATP_CX - SATP_R - 10, SATP_CY);
  for (int i = 1; i < satArcN; i++) {                                   // geçişin yolu (iki piksel kalın)
    lcd.drawLine(satArcX[i - 1], satArcY[i - 1], satArcX[i], satArcY[i], TFT_WHITE);
    lcd.drawLine(satArcX[i - 1] + 1, satArcY[i - 1], satArcX[i] + 1, satArcY[i], TFT_WHITE);
  }
  if (satArcN > 1) {
    lcd.fillCircle(satArcX[0], satArcY[0], 5, greenBright);             // doğuş: dolu, batış: boş halka
    lcd.fillCircle(satArcX[satArcN - 1], satArcY[satArcN - 1], 5, TFT_BLACK);
    lcd.drawCircle(satArcX[satArcN - 1], satArcY[satArcN - 1], 5, greenBright);
  }
  // Güneş (ufkun üstündeyse): geçiş sürerken şu anki, değilse geçişin en yüksek anındaki yeri
  {
    const bool liveNow = unix >= satSelPass.aos && unix <= satSelPass.los;
    double saz, sel;
    sunAzEl(liveNow ? (double)unix : (double)satSelPass.tca, homeLat, homeLon, saz, sel);
    if (sel > 0.0) {
      int x, y;
      satSkyPoint(saz, sel, x, y);
      const uint16_t c = uiRgb(255, 170, 0);
      lcd.drawCircle(x, y, 4, c);
      lcd.drawFastHLine(x - 8, y, 3, c); lcd.drawFastHLine(x + 6, y, 3, c);
      lcd.drawFastVLine(x, y - 8, 3, c); lcd.drawFastVLine(x, y + 6, 3, c);
    }
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(tr("MAP >"), 18, 54);
  SatLook k;
  if (unix >= satSelPass.aos && unix <= satSelPass.los && satLookAt(satOrbits[satSelSat], (double)unix, homeLat, homeLon, siteAltM(), k)) {
    int x, y;
    satSkyPoint(k.azDeg, k.elDeg, x, y);
    lcd.fillCircle(x, y, 7, k.sunlit ? (uint16_t)TFT_YELLOW : uiRgb(90, 145, 255));
    lcd.drawCircle(x, y, 8, TFT_BLACK);
  }
}

// Saniyede bir yenilenen bölümler: geri sayım, anlık yön, güneşlenme, ayarlanacak frekanslar, zaman çubuğu
static void drawSatPassLive() {
  char buf[96], f1[16], f2[16];
  const SatInfo& s = SAT_LIST[satSelSat];
  const SatPass& p = satSelPass;
  const uint32_t unix = (uint32_t)time(nullptr);
  const bool up = unix >= p.aos && unix <= p.los, over = unix > p.los;
  const int state = over ? 2 : up ? 1 : 0;
  if (state != satPassState) {                          // sayfa yeni açıldı ya da geçiş başladı / bitti
    satPassState = state;
    drawSatSky();
    drawSatAlarmButton();
  } else if (up) {
    drawSatSky();                                       // nokta ilerler
  }
  if (satAlarmFullMs != 0 && millis() - satAlarmFullMs >= 3000) {
    satAlarmFullMs = 0;
    drawSatAlarmButton();
  }

  // Geri sayım + SUN/ECL rozeti
  lcd.fillRect(250, 50, 215, 56, TFT_BLACK);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(over ? tr("THIS PASS") : up ? tr("IN PROGRESS - SETS IN") : tr("RISES IN"), 252, 54);
  SatLook k;
  const bool live = up && satLookAt(satOrbits[satSelSat], (double)unix, homeLat, homeLon, siteAltM(), k);
  const bool sunNow = live ? k.sunlit : p.sunlit;
  const uint16_t eclColor = uiRgb(90, 145, 255);
  lcd.drawRect(422, 51, 40, 14, sunNow ? (uint16_t)TFT_YELLOW : eclColor);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(sunNow ? (uint16_t)TFT_YELLOW : eclColor, TFT_BLACK);
  lcd.drawString(sunNow ? tr("SUN") : tr("ECL"), 442, 58);

  lcd.setTextDatum(top_left);
  lcd.setTextSize(3);
  if (over) {
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("ENDED"));
  } else {
    const uint32_t w = up ? p.los - unix : p.aos - unix;
    lcd.setTextColor(up || w < 600 ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
    if (w >= 3600) snprintf(buf, sizeof(buf), "%lu:%02lu:%02lu", (unsigned long)(w / 3600), (unsigned long)((w / 60) % 60), (unsigned long)(w % 60));
    else           snprintf(buf, sizeof(buf), "%lu:%02lu", (unsigned long)(w / 60), (unsigned long)(w % 60));
  }
  lcd.drawString(buf, 252, 70);

  // Frekanslar. Uydu yaklaşırken sesi daha yüksek frekansta duyulur, uzaklaşırken daha
  // alçakta (Doppler); gönderirken tersine ayarlanır. Geçiş sürerken o anki değerler,
  // öncesinde doğuştaki ve batıştaki değerler yazılır.
  const double C_KMS = 299792.458;
  lcd.fillRect(15, 294, 450, 84, TFT_BLACK);
  lcd.setTextSize(2);
  lcd.setTextDatum(top_left);
  satFmtMHz(f1, sizeof(f1), s.downKHz, 3);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("LISTEN %s"), f1);
  lcd.drawString(buf, 18, 296);
  satFmtMHz(f2, sizeof(f2), s.upKHz, 3);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("SEND   %s"), f2);
  lcd.drawString(buf, 18, 320);
  if (s.toneDHz && s.upKHz > 0) {                       // CTCSS: gönderme frekansının yanında (5.27)
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(tr("CTCSS"), 194, 319);
    snprintf(buf, sizeof(buf), "%d.%d Hz", s.toneDHz / 10, s.toneDHz % 10);
    lcd.drawString(buf, 194, 329);
    lcd.setTextSize(2);
  }
  lcd.setTextDatum(top_right);
  if (live) {
    satFmtMHz(f1, sizeof(f1), s.downKHz * (1.0 - k.rangeRateKmS / C_KMS), 4);
    satFmtMHz(f2, sizeof(f2), s.upKHz * (1.0 + k.rangeRateKmS / C_KMS), 4);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("tune %s"), f1);
    lcd.drawString(buf, 462, 296);
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("tune %s"), f2);
    lcd.drawString(buf, 462, 320);
  } else if (s.downKHz > 0) {
    satFmtMHz(f1, sizeof(f1), s.downKHz * (1.0 - satSelRrAos / C_KMS), 3);
    satFmtMHz(f2, sizeof(f2), s.downKHz * (1.0 - satSelRrLos / C_KMS), 3);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s > %s", f1, f2);
    lcd.drawString(buf, 462, 296);
    if (s.upKHz > 0) {
      satFmtMHz(f1, sizeof(f1), s.upKHz * (1.0 + satSelRrAos / C_KMS), 3);
      satFmtMHz(f2, sizeof(f2), s.upKHz * (1.0 + satSelRrLos / C_KMS), 3);
      snprintf(buf, sizeof(buf), "%s > %s", f1, f2);
      lcd.drawString(buf, 462, 320);
    }
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(green, TFT_BLACK);
  if (s.toneDHz) snprintf(buf, sizeof(buf), tr("%s, tone %d.%d Hz  |  right: %s"), tr(s.mode), s.toneDHz / 10, s.toneDHz % 10, live ? tr("corrected for Doppler, now") : tr("MHz at rise > at set"));
  else           snprintf(buf, sizeof(buf), tr("%s  |  right: %s"), tr(s.mode), live ? tr("corrected for Doppler, now") : tr("MHz at rise > at set"));
  lcd.drawString(buf, 18, 343);
  lcd.setTextSize(2);
  lcd.setTextDatum(top_center);
  if (live) {
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "AZ %03d %-3s  EL %2d  %4d km", ((int)lround(k.azDeg)) % 360, compass16((float)k.azDeg), (int)lround(k.elDeg), (int)lround(k.rangeKm));
    lcd.drawString(buf, 240, 358);
  }

  // Zaman çubuğu: doğuştan batışa; işaret şu anı gösterir
  lcd.fillRect(15, 380, 450, 20, TFT_BLACK);
  lcd.drawRect(20, 384, 440, 10, green);
  const int xm = 20 + (int)(440.0f * (float)(p.tca - p.aos) / (float)(p.los - p.aos + 1));
  lcd.drawFastVLine(xm, 381, 16, greenBright);                          // en yüksek an
  if (up) {
    const int w = (int)(438.0f * (float)(unix - p.aos) / (float)(p.los - p.aos + 1));
    lcd.fillRect(21, 385, w, 8, TFT_YELLOW);
  } else if (over) {
    lcd.fillRect(21, 385, 438, 8, greenDark);
  }
}

static void drawSatAlarmButton() {
  if (satAlarmFullMs != 0 && millis() - satAlarmFullMs < 3000) {
    uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("FULL 6/6"), true);
    lcd.setTextDatum(top_center);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(tr("ALARMS FULL (6/6)"), SP3_ALARM_X + SP3_W / 2, SATB_Y - 12);
    return;
  }
  lcd.fillRect(SP3_ALARM_X - 8, SATB_Y - 13, SP3_W + 16, 12, TFT_BLACK);
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix >= satSelPass.aos) { uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("ALARM -"), false); return; }
  const bool on = satAlarmFind(satSelSat, satSelPass.aos) >= 0;
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, on ? tr("ALARM ON") : tr("ALARM OFF"), on);
}

static void drawSatPass() {
  char buf[64];
  const SatPass& p = satSelPass;
  const time_t ta = (time_t)p.aos, tt = (time_t)p.tca, tl = (time_t)p.los;
  struct tm a, t, l;
  localtime_r(&ta, &a);
  localtime_r(&tt, &t);
  localtime_r(&tl, &l);
  if (p.inProgress) snprintf(buf, sizeof(buf), tr("%s  IN PROGRESS"), SAT_LIST[satSelSat].name);
  else              snprintf(buf, sizeof(buf), "%s  %02d.%02d  %02d:%02d", SAT_LIST[satSelSat].name, a.tm_mday, a.tm_mon + 1, a.tm_hour, a.tm_min);
  uiTitle(buf);

  lcd.setTextSize(2);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(satPassColor(p), TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("MAX %d deg"), (int)lroundf(p.maxElDeg));
  lcd.drawString(buf, 252, 110);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("at %02d:%02d:%02d %s"), t.tm_hour, t.tm_min, t.tm_sec, compass16(p.azTcaDeg));
  lcd.drawString(buf, 252, 132);
  if (p.inProgress) {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(tr("IN PROGRESS"), 252, 162);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("started before calc"));
    lcd.drawString(buf, 252, 184);
  } else {
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("RISE %02d:%02d:%02d"), a.tm_hour, a.tm_min, a.tm_sec);
    lcd.drawString(buf, 252, 162);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("from %s (%03d)"), compass16(p.azAosDeg), ((int)lroundf(p.azAosDeg)) % 360);
    lcd.drawString(buf, 252, 184);
  }
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("SET  %02d:%02d:%02d"), l.tm_hour, l.tm_min, l.tm_sec);
  lcd.drawString(buf, 252, 214);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("toward %s (%03d)"), compass16(p.azLosDeg), ((int)lroundf(p.azLosDeg)) % 360);
  lcd.drawString(buf, 252, 236);
  lcd.setTextColor(green, TFT_BLACK);
  if (p.inProgress) snprintf(buf, sizeof(buf), tr("REM  %lu:%02lu"), (unsigned long)((p.los - p.aos) / 60), (unsigned long)((p.los - p.aos) % 60));
  else              snprintf(buf, sizeof(buf), tr("LASTS %lu:%02lu"), (unsigned long)((p.los - p.aos) / 60), (unsigned long)((p.los - p.aos) % 60));
  lcd.drawString(buf, 252, 266);

  satPassState = -1;                                    // gökyüzü çizimi ve ALARM düğmesi de çizilsin
  drawSatPassLive();
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, tr("DOPPLER"), false);
}

// ----- Doppler adım tablosu & Doğrusal Aktarıcı (Linear Transponder) modu -----
// Frekanslar 100 Hz biriminde tutulur: 5 kHz, 2.5 kHz, 1 kHz adımlar veya 100 Hz doğrusal çift.
struct DopRow { uint32_t unixTime; int32_t down100Hz, up100Hz; };
const int DOP_ROWS = 12, DOP_Y0 = 136, DOP_H = 21;
static DopRow  dopRows[DOP_ROWS];
static int     dopCount = 0;
static uint8_t dopViewMode = DOP_5K;

static void satDopplerBuild() {
  const SatInfo& s = SAT_LIST[satSelSat];
  const double C_KMS = 299792.458;
  const double altM = siteAltM();
  dopCount = 0;
  if (s.downKHz == 0) return;

  if (dopViewMode == DOP_LIN) {
    // Doğrusal aktarıcı (SSB/CW, RS-44 / FO-29): geçiş boyunca eşit aralıklı 100 Hz kesin çiftler
    const uint32_t span = satSelPass.los > satSelPass.aos ? (satSelPass.los - satSelPass.aos) : 1;
    for (int i = 0; i < DOP_ROWS; i++) {
      const uint32_t t = satSelPass.aos + (uint32_t)(((uint64_t)span * (uint64_t)i) / (uint64_t)(DOP_ROWS - 1));
      SatLook k;
      if (!satLookAt(satOrbits[satSelSat], (double)t, homeLat, homeLon, altM, k)) continue;
      dopRows[dopCount].unixTime  = t;
      dopRows[dopCount].down100Hz = (int32_t)llround(s.downKHz * (1.0 - k.rangeRateKmS / C_KMS) * 10.0);
      dopRows[dopCount].up100Hz   = s.upKHz > 0 ? (int32_t)llround(s.upKHz * (1.0 + k.rangeRateKmS / C_KMS) * 10.0) : 0;
      dopCount++;
    }
    return;
  }

  const double  stepKhz = (dopViewMode == DOP_5K) ? 5.0 : (dopViewMode == DOP_2K5) ? 2.5 : 1.0;
  const int32_t step100 = (dopViewMode == DOP_5K) ? 50  : (dopViewMode == DOP_2K5) ? 25  : 10;
  for (uint32_t t = satSelPass.aos; t <= satSelPass.los && dopCount < DOP_ROWS; t += 3) {
    SatLook k;
    if (!satLookAt(satOrbits[satSelSat], (double)t, homeLat, homeLon, altM, k)) continue;
    const int32_t dn100 = (int32_t)llround(s.downKHz * (1.0 - k.rangeRateKmS / C_KMS) / stepKhz) * step100;
    const int32_t up100 = s.upKHz > 0 ? (int32_t)llround(s.upKHz * (1.0 + k.rangeRateKmS / C_KMS) / stepKhz) * step100 : 0;
    if (dopCount > 0 && dopRows[dopCount - 1].down100Hz == dn100 && dopRows[dopCount - 1].up100Hz == up100) continue;
    dopRows[dopCount].unixTime  = t;
    dopRows[dopCount].down100Hz = dn100;
    dopRows[dopCount].up100Hz   = up100;
    dopCount++;
  }
}

static void drawSatDopplerLive() {
  char buf[72], f1[16], f2[16];
  const SatInfo& s = SAT_LIST[satSelSat];
  const uint32_t unix = (uint32_t)time(nullptr);
  const bool up = unix >= satSelPass.aos && unix <= satSelPass.los, over = unix > satSelPass.los;
  SatLook k;
  const bool have = satLookAt(satOrbits[satSelSat], (double)unix, homeLat, homeLon, siteAltM(), k);
  lcd.setTextDatum(top_center);
  lcd.setTextPadding(450);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (over)    snprintf(buf, sizeof(buf), tr("PASS ENDED - where the satellite is now"));
  else if (up) snprintf(buf, sizeof(buf), tr("POINT THE ANTENNA HERE - sets in %lu:%02lu [%s]"), (unsigned long)((satSelPass.los - unix) / 60), (unsigned long)((satSelPass.los - unix) % 60), (have && k.sunlit) ? "SUN" : "ECL");
  else         snprintf(buf, sizeof(buf), tr("BELOW THE HORIZON - rises in %lu:%02lu from %s (%03d)"), (unsigned long)((satSelPass.aos - unix) / 60), (unsigned long)((satSelPass.aos - unix) % 60), compass16(satSelPass.azAosDeg), ((int)lroundf(satSelPass.azAosDeg)) % 360);
  lcd.drawString(buf, 240, 50);
  lcd.setTextSize(3);
  lcd.setTextColor(up ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  if (have) snprintf(buf, sizeof(buf), "AZ %03d %-3s  EL %+d", ((int)lround(k.azDeg)) % 360, compass16((float)k.azDeg), (int)lround(k.elDeg));
  else      snprintf(buf, sizeof(buf), "AZ ---  EL --");
  lcd.drawString(buf, 240, 64);
  lcd.setTextSize(1);
  lcd.setTextColor(up ? (dopViewMode == DOP_LIN ? (uint16_t)TFT_YELLOW : greenBright) : greenDim, TFT_BLACK);
  if (up && have && s.downKHz > 0) {
    const double C_KMS = 299792.458;
    satFmtMHz(f1, sizeof(f1), s.downKHz * (1.0 - k.rangeRateKmS / C_KMS), 4);
    satFmtMHz(f2, sizeof(f2), s.upKHz * (1.0 + k.rangeRateKmS / C_KMS), 4);
    if (s.upKHz > 0) snprintf(buf, sizeof(buf), "%s: RX %s  TX %s MHz (100 Hz)", dopViewMode == DOP_LIN ? tr("LINEAR NOW") : tr("exact now"), f1, f2);
    else             snprintf(buf, sizeof(buf), tr("exact now: RX %s MHz"), f1);
  } else {
    snprintf(buf, sizeof(buf), tr("AZ: compass direction, EL: degrees above the horizon"));
  }
  lcd.drawString(buf, 240, 96);
  lcd.setTextPadding(0);

  // Tablo: şu an geçerli satır sarı
  const int dec = (dopViewMode == DOP_LIN || dopViewMode == DOP_2K5) ? 4 : 3;
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  for (int i = 0; i < dopCount; i++) {
    const bool cur = up && unix >= dopRows[i].unixTime && (i + 1 == dopCount || unix < dopRows[i + 1].unixTime);
    const bool past = over || (unix >= dopRows[i].unixTime && !cur);
    const time_t tt = (time_t)dopRows[i].unixTime;
    struct tm tmv;
    localtime_r(&tt, &tmv);
    satFmtMHz(f1, sizeof(f1), (double)dopRows[i].down100Hz / 10.0, dec);
    if (dopRows[i].up100Hz > 0) satFmtMHz(f2, sizeof(f2), (double)dopRows[i].up100Hz / 10.0, dec); else snprintf(f2, sizeof(f2), "-");
    snprintf(buf, sizeof(buf), "%c %02d:%02d:%02d  %-9s %-9s", cur ? '>' : ' ', tmv.tm_hour, tmv.tm_min, tmv.tm_sec, f1, f2);
    lcd.setTextColor(cur ? (uint16_t)TFT_YELLOW : past ? greenDim : greenBright, TFT_BLACK);
    lcd.drawTablo(buf, 22, DOP_Y0 + i * DOP_H);
  }
}

static void drawSatDoppler() {
  char buf[48];
  snprintf(buf, sizeof(buf), "%s DOPPLER", SAT_LIST[satSelSat].name);
  uiTitle(buf);
  satDopplerBuild();
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("FROM (local)"), 46, DOP_Y0 - 14);
  lcd.drawString(tr("LISTEN MHz"), 166, DOP_Y0 - 14);
  lcd.drawString(tr("SEND MHz"), 286, DOP_Y0 - 14);
  lcd.setTextColor(dopViewMode == DOP_LIN ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  lcd.drawString(dopViewMode == DOP_LIN ? tr("100 Hz LIN") : DOP_MODE_LABEL[dopViewMode], 392, DOP_Y0 - 14);
  if (dopCount == 0) uiCenterText(SAT_LIST[satSelSat].downKHz ? tr("No orbit data for this pass.") : tr("No frequency configured."), 220, greenDim);
  drawSatDopplerLive();
  uiButton(SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H, tr("BACK"), false);
  snprintf(buf, sizeof(buf), tr("STEP: %s"), DOP_MODE_LABEL[dopViewMode]);
  uiButton(SATP_ALARM_X, SATB_Y, SATP_BTN_W, SATB_H, buf, dopViewMode == DOP_LIN);
}

static void openSatPass(int index) {
  if (index < 0 || index >= satPassCount) return;
  satSelPass = satPasses[index];
  satSelSat = satSelPass.sat;
  dopViewMode = satIsLinear(satSelSat) ? (uint8_t)DOP_LIN : satDopStepIdx;
  // Yol ve doğuş/batıştaki Doppler bir kez hesaplanır
  const SatOrbit& o = satOrbits[satSelSat];
  const double altM = siteAltM();
  SatLook k;
  satArcN = 0;
  for (int i = 0; i <= SATP_ARC; i++) {
    const double t = satSelPass.aos + (double)(satSelPass.los - satSelPass.aos) * i / SATP_ARC;
    if (!satLookAt(o, t, homeLat, homeLon, altM, k)) break;
    int x, y;
    satSkyPoint(k.azDeg, k.elDeg, x, y);
    satArcX[satArcN] = (int16_t)x;
    satArcY[satArcN] = (int16_t)y;
    satArcN++;
    if (i == 0)        satSelRrAos = k.rangeRateKmS;
    if (i == SATP_ARC) satSelRrLos = k.rangeRateKmS;
  }
  showScreen(SCR_SAT_PASS);
}

// ----- İzlenecek uyduların seçimi -----
static int satPickPages() { return (SAT_COUNT + SATK_ROWS - 1) / SATK_ROWS; }

static void drawSatPickRow(int row) {
  char label[40];
  const int k = satPickPage * SATK_ROWS + row;
  const int y = SET_Y0 + row * SET_DY;
  if (k >= SAT_COUNT) { lcd.fillRect(SET_X, y, SET_W, SET_H, TFT_BLACK); return; }
  snprintf(label, sizeof(label), "%-7s %.30s", SAT_LIST[k].name, tr(SAT_LIST[k].mode));
  drawValueRow(row, label, SAT_LIST[k].catnr == 0 ? "-" : ((satEnabled & (1u << k)) ? tr("ON") : tr("OFF")));
}

static void drawSatPick() {
  char buf[32];
  snprintf(buf, sizeof(buf), tr("SATELLITES  %d/%d"), satPickPage + 1, satPickPages());
  uiTitle(buf);
  for (int r = 0; r < SATK_ROWS; r++) drawSatPickRow(r);
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, tr("BACK"), false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
}

// Uydu ekranlarındaki dokunmalar
static void satTap(int x, int y) {
  const uint32_t unix = (uint32_t)time(nullptr);
  if (satPasses == nullptr) { if (screen == SCR_SAT && inRect(x, y, LB_MENU_X, LB_Y, LB_MENU_W, LB_H)) showScreen(SCR_MENU); return; }
  switch (screen) {
    case SCR_SAT:
      if (y < SATL_Y0 - 18) {                                     // üst çubuk
        if (x >= LB_MENU_X - 4)                    showScreen(SCR_MENU);
        else if (x < LB_PREV_X - 4) {                             // REF TLE düğmesi
          const uint32_t nowMs = millis();
          if (WiFi.status() == WL_CONNECTED && !satBusy && (satManualReqMs == 0 || nowMs - satManualReqMs >= 15000)) {
            satManualReqMs = nowMs ? nowMs : 1;
            satForceFetch = true;
            satRetryUnix = 0;
            satAttemptMagic = 0;
            uiButton(8, LB_Y, 94, LB_H, tr("REF TLE"), true);
          }
        }
        else if (x >= LB_NEXT_X - 20)              { if (satListPage + 1 < satListPages(unix)) { satListPage++; drawSatRows(); } }
        else if (x >= LB_PREV_X - 4 && x < LB_PREV_X + LB_PREV_W + 20) { if (satListPage > 0) { satListPage--; drawSatRows(); } }
      } else if (y >= SATL_Y0 && y < SATL_Y0 + SATL_ROWS * SATL_H) {
        const int i = satNth(satListPage * SATL_ROWS + (y - SATL_Y0) / SATL_H, -1, unix);
        if (i >= 0) openSatInfo(satPasses[i].sat);                // satır: o uydunun sayfası
      }
      break;

    case SCR_SAT_INFO:
      if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) {
        showScreen(SCR_SAT);
      } else if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) {
        if (satInfoPage > 0) { satInfoPage--; drawSatInfoPasses(); }
      } else if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) {
        if ((satInfoPage + 1) * SATI_ROWS < satCountFor(satSelSat, unix)) { satInfoPage++; drawSatInfoPasses(); }
      } else if (inRect(x, y, 15, 146, 450, 44)) {
        if (satHaveMask & (1u << satSelSat)) openSatMap(false);   // şu anki yer kutusu: harita
      } else if (y >= SATI_Y0 && y < SATI_Y0 + SATI_ROWS * SATI_H) {
        const int i = satNth(satInfoPage * SATI_ROWS + (y - SATI_Y0) / SATI_H, satSelSat, unix);
        if (i >= 0) openSatPass(i);
      }
      break;

    case SCR_SAT_DOPPLER:
      if (inRect(x, y, SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H)) {
        showScreen(SCR_SAT_PASS);
      } else if (inRect(x, y, SATP_ALARM_X, SATB_Y, SATP_BTN_W, SATB_H)) {
        dopViewMode = (uint8_t)((dopViewMode + 1) % DOP_MODES);
        drawSatDoppler();
      }
      break;
    case SCR_SAT_PASS:
      if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) {
        showScreen(SCR_SAT_INFO);
      } else if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {
        dopViewMode = satIsLinear(satSelSat) ? (uint8_t)DOP_LIN : satDopStepIdx;
        showScreen(SCR_SAT_DOPPLER);
      } else if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) {
        if (unix < satSelPass.aos) {
          const int res = satAlarmToggle(satSelSat, satSelPass.aos);
          if (res == 1 && sndSat && sndBegin()) audioBeep(1175, 120);
          else if (res < 0 && sndSat && sndBegin()) { audioBeep(440, 100); audioBeep(0, 50); audioBeep(330, 120); }
          drawSatAlarmButton();
        }
      } else if (y < 290 && x < 244) {
        openSatMap(true);                                         // gökyüzü çizimine dokunmak: harita (5.27; önceden uydu sayfası)
      }
      break;

    default:                                                      // SCR_SAT_PICK
      if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) {
        showScreen(SCR_SETTINGS);
      } else if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) {
        if (satPickPage > 0) { satPickPage--; drawSatPick(); }
      } else if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) {
        if (satPickPage + 1 < satPickPages()) { satPickPage++; drawSatPick(); }
      } else {
        for (int r = 0; r < SATK_ROWS; r++) {
          const int k = satPickPage * SATK_ROWS + r;
          if (k < SAT_COUNT && SAT_LIST[k].catnr != 0 && inRect(x, y, SET_X, SET_Y0 + r * SET_DY, SET_W, SET_H)) {
            satEnabled ^= (uint16_t)(1u << k);
            saveSettings();
            drawSatPickRow(r);
            break;
          }
        }
      }
      break;
  }
}
