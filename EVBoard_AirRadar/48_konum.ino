// =====================================================================================================
// MODÜL: Konum ve yükseklik (HOME > SETTINGS > LOCATION)                                sürüm 5.26
// Konum sayfası (ad, enlem, boylam, yükseklik) ve istasyonun deniz seviyesinden yüksekliği.
//
// Yükseklik üç kaynaktan gelir; öncelik sırasıyla:
//   MANUAL  : kullanıcının LOCATION sayfasında yazdığı değer (ör. anten bir binanın tepesindeyse).
//   GPS     : GPS alıcısı ayarlı konumun 300 m yakınındayken ölçtüğü yüksekliğin ortalaması. Tek ölçüm
//             10-20 m oynar; en az 30 saniyelik ortalama alınır ve yavaşça güncellenir.
//   TERRAIN : konum elle girildiyse (ya da GPS yoksa) arazi modelinden: Open-Meteo elevation servisi
//             (Copernicus DEM GLO-90, CC BY 4.0), konum başına TEK istek; hata olursa 10 dakikada bir
//             yeniden denenir. Zemin yüksekliğidir, bina ya da direk yüksekliğini içermez.
// Konum 200 m'den fazla değişince eski yükseklik geçersiz sayılır ve yeniden bulunur.
//
// siteAltM() bu değeri verir (hiçbiri yoksa canlı GPS yüksekliği, o da yoksa 0). Kullanan yerler: uydu
// geçiş ve bakış açısı hesapları (40_uydu_ekran.ino, satJobAltM). Röle görüş hattı (PATH) iki ucun zemin
// yüksekliğini kendi arazi profilinden alır; oraya karışmaz.
//
// Ana dosyayla bağlantısı: altJob bayrağı ve altRun (indirme görevi), altService (loop),
// drawLocation / locationTap (SCR_LOCATION), altKeyboardDone (KB_LOC_ALT), siteAltM.
// =====================================================================================================

enum { ALT_NONE = 0, ALT_TERRAIN, ALT_GPS, ALT_MANUAL };
static float    homeAltM = NAN;                         // NVS "halt"
static uint8_t  homeAltSrc = ALT_NONE;                  // NVS "halts"
static double   altRefLat = 0, altRefLon = 0;           // yüksekliğin ait olduğu konum (NVS "haltla", "haltlo")
static uint32_t altDistCount = 0;                       // 5.60.2: altService'in konum değişti mi hesabı (simülatör testi için)
static bool     altLoaded = false;
static volatile bool altBusy = false, altReady = false;
static double   altJobLat = 0, altJobLon = 0;
static float    altPendM = NAN;
static int      altPendHttp = 0, altHttp = 0;
static uint32_t altTriedMs = 0, altSavedMs = 0, altGpsSampleMs = 0;
static float    altSavedM = NAN;
static uint8_t  altSavedSrc = ALT_NONE;
static float    altGpsAvg = NAN;
static int      altGpsN = 0;
const float     ALT_MOVE_KM = 0.2f, ALT_GPS_NEAR_KM = 0.3f;

// İstasyonun deniz seviyesinden yüksekliği, metre
static double siteAltM() {
  if (homeAltSrc != ALT_NONE && !isnan(homeAltM)) return (double)homeAltM;
  return gpsAltitudeM();                                // (konum sabitlenmemişse canlı GPS; o da yoksa 0)
}

static void altSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putFloat("halt", isnan(homeAltM) ? -9999.0f : homeAltM);
  prefs.putUChar("halts", homeAltSrc);
  prefs.putDouble("haltla", altRefLat);
  prefs.putDouble("haltlo", altRefLon);
  prefs.end();
  altSavedM = homeAltM;
  altSavedSrc = homeAltSrc;
  altSavedMs = millis();
}

// Görevde: ayarlı konumun arazi yüksekliği (tek nokta)
static void altRun() {
  altPendHttp = 0;
  altPendM = NAN;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { altPendHttp = -1; altReady = true; return; }
  char url[120];
  snprintf(url, sizeof(url), "https://api.open-meteo.com/v1/elevation?latitude=%.5f&longitude=%.5f", altJobLat, altJobLon);
  size_t len = 0;
  const int code = satDownload(url, len);
  if (code != HTTP_CODE_OK) { altPendHttp = code != 0 ? code : -1; altReady = true; return; }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<256> doc;
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len) || doc["elevation"][0].isNull()) { altPendHttp = -2; altReady = true; return; }
  const float m = doc["elevation"][0].as<float>();
  if (isnan(m) || m < -500.0f || m > 9000.0f) { altPendHttp = -2; altReady = true; return; }
  altPendM = m;
  Serial.printf("Konum yuksekligi (arazi modeli): %.0f m\n", m);
  altReady = true;
}

static void drawLocationRow(int row);

// Ana döngüden
static void altService(uint32_t now) {
  if (!altLoaded) {
    altLoaded = true;
    Preferences prefs;
    prefs.begin("airradar", true);
    const float m = prefs.getFloat("halt", -9999.0f);
    homeAltSrc = prefs.getUChar("halts", ALT_NONE) % 4;
    altRefLat = prefs.getDouble("haltla", 0);
    altRefLon = prefs.getDouble("haltlo", 0);
    prefs.end();
    homeAltM = m < -9000.0f ? NAN : m;
    if (isnan(homeAltM)) homeAltSrc = ALT_NONE;
    altSavedM = homeAltM;
    altSavedSrc = homeAltSrc;
  }
  bool changed = false;
  // Konum değişti mi: eski yükseklik artık bu yere ait değil
  // (5.60.2: uzaklık yalnızca ev konumu ya da yüksekliğin ait olduğu konum değişince hesaplanır, her turda değil;
  //  S3'te çift duyarlıklı trigonometri yazılımla yapılır)
  static double lastHomeLat = NAN, lastHomeLon = NAN, lastRefLat = NAN, lastRefLon = NAN;
  static bool   moved = false;
  if (homeLat != lastHomeLat || homeLon != lastHomeLon || altRefLat != lastRefLat || altRefLon != lastRefLon) {
    lastHomeLat = homeLat; lastHomeLon = homeLon; lastRefLat = altRefLat; lastRefLon = altRefLon;
    altDistCount++;
    moved = distanceKm(homeLat, homeLon, altRefLat, altRefLon) > ALT_MOVE_KM;
  }
  if (moved) {
    moved = false;                                      // (altRefLat / altRefLon aşağıda değişir; sonraki turda yeniden bakılır)
    if (homeAltSrc != ALT_NONE) Serial.println("Konum degisti: yukseklik yeniden bulunacak");
    homeAltSrc = ALT_NONE;
    homeAltM = NAN;
    altRefLat = homeLat; altRefLon = homeLon;
    altTriedMs = 0;
    altGpsN = 0;
    altHttp = 0;
    changed = true;
  }
  // Arazi modelinden gelen yanıt
  if (altReady) {
    altReady = false;
    altBusy = false;
    altHttp = altPendHttp;
    const bool same = distanceKm(homeLat, homeLon, altJobLat, altJobLon) <= ALT_MOVE_KM;
    if (altPendHttp == 0 && same && homeAltSrc == ALT_NONE) {
      homeAltM = altPendM;
      homeAltSrc = ALT_TERRAIN;
      if (screen == SCR_LOCATION) lcd.fillScreen(TFT_BLACK);            // (flaşa yazarken ekran titrer)
      altSave();
      if (screen == SCR_LOCATION) showScreen(SCR_LOCATION);
    }
    changed = true;
  }
  // GPS: ayarlı konumun yakınındaysa ölçtüğü yükseklik ortalanır (saniyede bir örnek)
  if (homeAltSrc != ALT_MANUAL && gpsHasFix() && !isnan(gpsAltM) && gpsAltM > -500.0f && gpsAltM < 9000.0f && now - altGpsSampleMs >= 1000UL) {
    altGpsSampleMs = now;
    if (distanceKm(homeLat, homeLon, gpsLat, gpsLon) <= ALT_GPS_NEAR_KM) {
      if (altGpsN == 0) altGpsAvg = gpsAltM;
      else { const float k = altGpsN < 120 ? 1.0f / (altGpsN + 1) : 1.0f / 120.0f; altGpsAvg += (gpsAltM - altGpsAvg) * k; }
      if (altGpsN < 100000) altGpsN++;
      if (altGpsN >= 30 && (homeAltSrc != ALT_GPS || fabsf(altGpsAvg - homeAltM) >= 2.0f)) {
        homeAltM = roundf(altGpsAvg);
        homeAltSrc = ALT_GPS;
        changed = true;
      }
    } else altGpsN = 0;
  }
  // Kayıt: kaynak değiştiğinde hemen; GPS ortalaması kaydı 15 m'den çok ve yarım saatten seyrek değiştiğinde
  if (homeAltSrc == ALT_GPS && !isnan(homeAltM)) {
    const bool first = altSavedSrc != ALT_GPS;
    const bool drift = !isnan(altSavedM) && fabsf(homeAltM - altSavedM) >= 15.0f && now - altSavedMs >= 1800000UL;
    if ((first || drift) && screen != SCR_KEYBOARD && !sstvTxOn && !sstvTxCountMs) altSave();
  }
  // Arazi modelinden iste: yükseklik bilinmiyorsa, konum başına bir kez (hata olursa 10 dakikada bir)
  // (GPS zaten bu konumdaysa sorulmaz: yarım dakikada kendi ortalaması gelir; o zamana dek canlı GPS yüksekliği kullanılır)
  // (5.60.2: GPS'e uzaklık yalnızca yükseklik bilinmiyorken hesaplanır)
  const bool gpsHere = homeAltSrc == ALT_NONE && gpsHasFix() && !isnan(gpsAltM) && distanceKm(homeLat, homeLon, gpsLat, gpsLon) <= ALT_GPS_NEAR_KM;
  if (homeAltSrc == ALT_NONE && !gpsHere && !altBusy && WiFi.status() == WL_CONNECTED && fetchTaskHandle != nullptr && !wifiSetupActive && !rptBusy &&
      (altTriedMs == 0 || now - altTriedMs >= 600000UL)) {
    altTriedMs = now ? now : 1;
    altJobLat = homeLat; altJobLon = homeLon;
    altBusy = true;
    altJob = true;
    xTaskNotifyGive(fetchTaskHandle);
    changed = true;
  }
  if (altJob && !rptReady && fetchTaskHandle != nullptr && screen == SCR_LOCATION) xTaskNotifyGive(fetchTaskHandle);
  if (changed && screen == SCR_LOCATION) drawLocationRow(LOC_ALT);
}

// ---------- LOCATION sayfası ----------
static void drawLocationRow(int row) {
  char v[28];
  if (row == LOC_NAME)      { snprintf(v, sizeof(v), "%.16s", homeName); drawValueRow(row, tr("NAME"), v); }
  else if (row == LOC_LAT)  { snprintf(v, sizeof(v), "%.4f", homeLat);   drawValueRow(row, tr("LATITUDE"), v); }
  else if (row == LOC_LON)  { snprintf(v, sizeof(v), "%.4f", homeLon);   drawValueRow(row, tr("LONGITUDE"), v); }
  else {
    if (homeAltSrc == ALT_NONE || isnan(homeAltM)) snprintf(v, sizeof(v), "%s", altBusy ? tr("looking up...") : gpsHasFix() ? tr("GPS averaging...") : WiFi.status() == WL_CONNECTED ? (altHttp ? tr("not found, retrying") : tr("unknown")) : tr("unknown (no WiFi)"));
    else snprintf(v, sizeof(v), "%.0f m %s", homeAltM, homeAltSrc == ALT_MANUAL ? tr("MANUAL") : homeAltSrc == ALT_GPS ? "(GPS)" : tr("(terrain)"));
    drawValueRow(row, tr("ALTITUDE"), v);
  }
}

static void drawLocation() {
  uiTitle(tr("LOCATION"));
  for (int i = 0; i < LOC_ROWS; i++) drawLocationRow(i);
  uiCenterText(tr("Decimal degrees, e.g. 41.0082"), 262, green);
  uiCenterText(tr("South and West are negative."), 286, green);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("This is the centre of the radar and of the APRS map."), 240, 318);
  lcd.drawString(tr("ALTITUDE above sea level is found by itself: from the GPS when"), 240, 338);
  lcd.drawString(tr("it is here, else from a terrain model (ground level, Open-Meteo)."), 240, 352);
  lcd.drawString(homeAltSrc == ALT_MANUAL ? tr("MANUAL: tap ALTITUDE to return to automatic.") : tr("Tap ALTITUDE to type your own (antenna on a roof). For satellites."), 240, 366);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, tr("BACK"), false);
}

static void locationTap(int row) {
  char now[40];
  if (row == LOC_NAME) {
    snprintf(now, sizeof(now), tr("now: %.16s"), homeName);
    openKeyboard(KB_LOC_NAME, "LOCATION NAME", now, "", 16, 1);
  } else if (row == LOC_LAT) {
    snprintf(now, sizeof(now), tr("now %.4f  (-90 .. 90)"), homeLat);
    openKeyboard(KB_LOC_LAT, "LATITUDE", now, "", 10, 2);
  } else if (row == LOC_LON) {
    snprintf(now, sizeof(now), tr("now %.4f  (-180 .. 180)"), homeLon);
    openKeyboard(KB_LOC_LON, "LONGITUDE", now, "", 11, 2);
  } else if (homeAltSrc == ALT_MANUAL) {                 // elle girilmişse: dokununca otomatiğe döner
    homeAltSrc = ALT_NONE;
    homeAltM = NAN;
    altTriedMs = 0;
    altGpsN = 0;
    lcd.fillScreen(TFT_BLACK);
    altSave();
    showScreen(SCR_LOCATION);
  } else {
    if (isnan(homeAltM)) snprintf(now, sizeof(now), tr("metres above sea level"));
    else snprintf(now, sizeof(now), tr("now %.0f m  (-400 .. 9000)"), homeAltM);
    openKeyboard(KB_LOC_ALT, "ALTITUDE (m)", now, "", 5, 2);
  }
}

// Klavyeden: elle yükseklik. Boş bırakılıp OK denirse değişmez.
static void altKeyboardDone(bool ok) {
  if (ok && kbText[0]) {
    char* end = nullptr;
    const double v = strtod(kbText, &end);
    if (end == kbText || *end != '\0' || v < -400.0 || v > 9000.0) { kbShowError("INVALID: USE -400 .. 9000"); return; }
    homeAltM = (float)round(v);
    homeAltSrc = ALT_MANUAL;
    altRefLat = homeLat; altRefLon = homeLon;
    lcd.fillScreen(TFT_BLACK);
    altSave();
  }
  showScreen(SCR_LOCATION);
}
