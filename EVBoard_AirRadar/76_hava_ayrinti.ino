// =====================================================================================================
// 76_hava_ayrinti.ino - WEATHER > MORE: çiy noktası, bulut, görüş, kar, fırtına enerjisi, hava kalitesi, görülen şimşek (5.81)
//
//   Kaynak : Open-Meteo tahmini (api.open-meteo.com/v1/forecast) ve Open-Meteo hava kalitesi (air-quality-api.open-meteo.com; veri
//            Copernicus CAMS; "CAMS ENSEMBLE" yazısı koşul, KALDIRILMAZ). Yalnızca bu sayfa açıkken, en sık 30 dakikada bir, iki istek; hatada 10 dakika sonra. WEATHER'ın kendi
//            isteği değişmedi. Biri alınamazsa öteki yine gösterilir. Şimşek satırı: 47_radar_yildirim.ino (EUMETSAT).
//   Ekran  : SCR_FORECAST'in ikinci görünümü; WEATHER'daki MORE açar, BACK WEATHER'a döner.
//   CAPE sözleri (LOW / MODERATE / HIGH: 1000 ve 2500 J/kg) yaygın kaba sınırlardır, resmî uyarı değildir.
//   Avrupa hava kalitesi endeksi: 0-20 iyi, 20-40 orta altı, 40-60 orta, 60-80 kötü, 80-100 çok kötü, üstü aşırı kötü.
// =====================================================================================================

const uint32_t FD_PAGE_S = 1800, FD_RETRY_S = 600;

struct FdData {
  float    dew, cloud, vis;                             // şimdi: C, %, m
  float    snow, cape, visMin;                          // önümüzdeki 24 saat: cm, J/kg, m
  uint32_t capeAt, visAt;
  float    aqi, pm25, pm10, dust;                       // ug/m3
};
struct FdState {                                        // PSRAM
  FdData   cur, pend;
  int      http, aqHttp, pendHttp, pendAqHttp;
  float    lat, lon;
  uint32_t fetchedUnix, triedUnix, kickMs;
};
static FdState* fd = nullptr;
static bool     fdOpen = false, fdBusy = false;
static volatile bool fdReady = false;

static void memInit_76_hava_ayrinti() {
  fd = (FdState*)memTab(sizeof(FdState));
}

static bool fdShown() {
  return fdOpen && screen == SCR_FORECAST;
}

static bool fdIsOpen() {
  return fdOpen;
}

static void fdSetOpen(bool on) {
  fdOpen = on;
}

// ---------- İndirme (çekirdek 0, TileBufLock alınmış) ----------
static float fdNum(JsonArray a, size_t i) {
  return a.isNull() || a[i].isNull() ? NAN : a[i].as<float>();
}

static int fdForecast() {
  char url[260];
  snprintf(url, sizeof(url), "https://api.open-meteo.com/v1/forecast?hourly=dew_point_2m,cloud_cover,visibility,cape,snowfall"
           "&latitude=%.3f&longitude=%.3f&timezone=auto&timeformat=unixtime&forecast_days=3", fd->lat, fd->lon);
  size_t len = 0;
  const int code = satDownload(url, len);
  if (code != HTTP_CODE_OK) return code != 0 ? code : -1;
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(32768);
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len)) return -2;
  JsonObject h = doc["hourly"].as<JsonObject>();
  JsonArray ht = h["time"].as<JsonArray>(), dw = h["dew_point_2m"].as<JsonArray>(), cc = h["cloud_cover"].as<JsonArray>();
  JsonArray vs = h["visibility"].as<JsonArray>(), cp = h["cape"].as<JsonArray>(), sn = h["snowfall"].as<JsonArray>();
  if (ht.isNull()) return -2;
  const uint32_t unix = (uint32_t)time(nullptr);
  int n = 0;
  for (size_t i = 0; i < ht.size(); i++) {
    const uint32_t t = ht[i] | 0u;
    if (t + 3600UL <= unix) continue;
    if (t >= unix + 86400UL) break;
    const float v = fdNum(vs, i), c = fdNum(cp, i), s = fdNum(sn, i);
    if (n == 0) { fd->pend.dew = fdNum(dw, i); fd->pend.cloud = fdNum(cc, i); fd->pend.vis = v; }
    else if (!isnan(s)) fd->pend.snow = (isnan(fd->pend.snow) ? 0 : fd->pend.snow) + s;     // (saatin değeri ÖNCEKİ saatin toplamıdır)
    if (!isnan(c) && (isnan(fd->pend.cape) || c > fd->pend.cape)) { fd->pend.cape = c; fd->pend.capeAt = t; }
    if (!isnan(v) && (isnan(fd->pend.visMin) || v < fd->pend.visMin)) { fd->pend.visMin = v; fd->pend.visAt = t; }
    n++;
  }
  return n > 0 ? 0 : -2;
}

static int fdAir() {
  char url[220];
  snprintf(url, sizeof(url), "https://air-quality-api.open-meteo.com/v1/air-quality?current=european_aqi,pm2_5,pm10,dust&latitude=%.3f&longitude=%.3f", fd->lat, fd->lon);
  size_t len = 0;
  const int code = satDownload(url, len);
  if (code != HTTP_CODE_OK) return code != 0 ? code : -1;
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(4096);
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len)) return -2;
  JsonObject c = doc["current"].as<JsonObject>();
  if (c.isNull()) return -2;
  fd->pend.aqi = c["european_aqi"] | NAN;
  fd->pend.pm25 = c["pm2_5"] | NAN;
  fd->pend.pm10 = c["pm10"] | NAN;
  fd->pend.dust = c["dust"] | NAN;
  return 0;
}

static void fdRun() {
  fd->pend.dew = fd->pend.cloud = fd->pend.vis = fd->pend.snow = fd->pend.cape = fd->pend.visMin = NAN;
  fd->pend.aqi = fd->pend.pm25 = fd->pend.pm10 = fd->pend.dust = NAN;
  fd->pend.capeAt = fd->pend.visAt = 0;
  fd->pendHttp = fd->pendAqHttp = -1;
  if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr) {
    fd->pendHttp = fdForecast();
    fd->pendAqHttp = fdAir();
  }
  Serial.printf("Hava ayrintisi: tahmin %d, hava kalitesi %d\n", fd->pendHttp, fd->pendAqHttp);
  fdReady = true;
}

// ---------- Ana döngü ----------
static void fdService() {
  if (fdReady) {
    fdReady = false;
    fdBusy = false;
    fd->http = fd->pendHttp;
    fd->aqHttp = fd->pendAqHttp;
    if (fd->http == 0 || fd->aqHttp == 0) {                 // (alınamayan yarı "-" yazar)
      fd->cur = fd->pend;
      fd->fetchedUnix = (uint32_t)time(nullptr);
    }
    if (fdShown()) drawForecastBody();
  }
  if (fdJob && !rptReady && fetchTaskHandle != nullptr && millis() - fd->kickMs >= 2000UL) { fd->kickMs = millis(); xTaskNotifyGive(fetchTaskHandle); }
  if (!fdShown() || fdBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL) return;
  const bool moved = fabs(fd->lat - homeLat) > 0.2 || fabs(fd->lon - homeLon) > 0.2;
  if (moved) fd->fetchedUnix = 0;
  if (fd->triedUnix != 0 && !moved && unix - fd->triedUnix < (fd->http != 0 || fd->aqHttp != 0 ? FD_RETRY_S : FD_PAGE_S)) return;
  fd->lat = homeLat;
  fd->lon = homeLon;
  fd->triedUnix = unix;
  fdBusy = true;
  fdJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// ---------- Sayfa ----------
static const char* fdAqiName(float v) {
  return v <= 20 ? "good" : v <= 40 ? "fair" : v <= 60 ? "moderate" : v <= 80 ? "poor" : v <= 100 ? "very poor" : "extremely poor";
}

static void fdKm(float m, char* out, size_t cap) {      // görüş: seçili uzaklık birimi
  const float d = m / (unitDist ? 1852.0f : 1000.0f);
  snprintf(out, cap, d < 10 ? "%.1f %s" : "%.0f %s", d, unitDist ? "NM" : "km");
}

static void fdHour(uint32_t t, char* out, size_t cap) {
  const time_t tt = (time_t)t;
  struct tm lt;
  localtime_r(&tt, &lt);
  snprintf(out, cap, "%02d:00", lt.tm_hour);
}

static void fdDrawBody() {
  const int X = 14, W = 452, H = 29, DY = 32;
  int y = 48;
  char v[64], t[24], h[8];
  auto row = [&](const char* label, bool warn) {
    uiSatir(X, y, W, H, label, v, warn ? uiRgb(255, 170, 0) : (uint16_t)TFT_YELLOW);
    y += DY;
  };
  const char* const none = fdBusy || fd->triedUnix == 0 ? "..." : "-";
  if (fd->fetchedUnix == 0) fd->cur.dew = fd->cur.cloud = fd->cur.vis = fd->cur.snow = fd->cur.cape = fd->cur.visMin = fd->cur.aqi = fd->cur.pm25 = fd->cur.pm10 = fd->cur.dust = NAN;
  // Şimşek
  bool warn = false;
  if (ylText(v, sizeof(v))) warn = ylClose();
  else if (ylHave()) snprintf(v, sizeof(v), tr("none seen within %d km"), 500);
  else snprintf(v, sizeof(v), "%s", ylStateText());
  row(tr("LIGHTNING (SATELLITE)"), warn);
  // Şimdi
  if (isnan(fd->cur.dew)) snprintf(v, sizeof(v), "%s", none); else fcTempStr(fd->cur.dew, v, sizeof(v));
  row(tr("DEW POINT"), false);
  if (isnan(fd->cur.cloud)) snprintf(v, sizeof(v), "%s", none); else snprintf(v, sizeof(v), "%d%%", (int)lroundf(fd->cur.cloud));
  row(tr("CLOUD COVER"), false);
  if (isnan(fd->cur.vis)) snprintf(v, sizeof(v), "%s", none); else fdKm(fd->cur.vis, v, sizeof(v));
  row(tr("VISIBILITY"), !isnan(fd->cur.vis) && fd->cur.vis < 1000);
  // Önümüzdeki 24 saat
  if (isnan(fd->cur.visMin)) snprintf(v, sizeof(v), "%s", none);
  else { fdKm(fd->cur.visMin, t, sizeof(t)); fdHour(fd->cur.visAt, h, sizeof(h)); snprintf(v, sizeof(v), "%s  %s", t, h); }
  row(tr("LOWEST VISIBILITY, 24 H"), !isnan(fd->cur.visMin) && fd->cur.visMin < 1000);
  if (isnan(fd->cur.snow)) snprintf(v, sizeof(v), "%s", none); else snprintf(v, sizeof(v), fd->cur.snow > 0 && fd->cur.snow < 10 ? "%.1f cm" : "%.0f cm", fd->cur.snow);
  row(tr("SNOWFALL, 24 H"), !isnan(fd->cur.snow) && fd->cur.snow >= 1);
  if (isnan(fd->cur.cape)) snprintf(v, sizeof(v), "%s", none);
  else if (fd->cur.cape < 100) snprintf(v, sizeof(v), "%d J/kg  %s", (int)lroundf(fd->cur.cape), tr("LOW"));
  else { fdHour(fd->cur.capeAt, h, sizeof(h)); snprintf(v, sizeof(v), "%d J/kg  %s  %s", (int)lroundf(fd->cur.cape), fd->cur.cape < 1000 ? tr("LOW") : fd->cur.cape < 2500 ? tr("MODERATE") : tr("HIGH"), h); }
  row(tr("STORM ENERGY, 24 H"), !isnan(fd->cur.cape) && fd->cur.cape >= 1000);
  // Hava kalitesi
  if (isnan(fd->cur.aqi)) snprintf(v, sizeof(v), "%s", none); else snprintf(v, sizeof(v), "%d  %s", (int)lroundf(fd->cur.aqi), tr(fdAqiName(fd->cur.aqi)));
  row(tr("AIR QUALITY (EU INDEX)"), !isnan(fd->cur.aqi) && fd->cur.aqi > 60);
  if (isnan(fd->cur.pm25) || isnan(fd->cur.pm10)) snprintf(v, sizeof(v), "%s", none); else snprintf(v, sizeof(v), "%d / %d ug/m3", (int)lroundf(fd->cur.pm25), (int)lroundf(fd->cur.pm10));
  row(tr("PM2.5 / PM10"), false);
  if (isnan(fd->cur.dust)) snprintf(v, sizeof(v), "%s", none); else snprintf(v, sizeof(v), "%d ug/m3", (int)lroundf(fd->cur.dust));
  row(tr("DESERT DUST"), false);
  // Kaynaklar
  lcd.setTextSize(1);
  lcd.setTextDatum(bottom_center);
  lcd.setTextColor(fd->http != 0 || fd->aqHttp != 0 ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  char age[12], line[110];
  if (fd->fetchedUnix != 0) axFmtAge(fd->fetchedUnix, age, sizeof(age)); else snprintf(age, sizeof(age), "-");
  if (fd->http != 0 || fd->aqHttp != 0) snprintf(line, sizeof(line), tr("Open-Meteo.com, CAMS ENSEMBLE  %s ago, last try failed (%d / %d)"), age, fd->http, fd->aqHttp);
  else snprintf(line, sizeof(line), tr("Forecast: Open-Meteo.com, CAMS ENSEMBLE  %s ago"), age);
  lcd.drawString(line, 240, SATB_Y - 18);
  time_t at = time(nullptr);
  struct tm g;
  gmtime_r(&at, &g);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (ylHave()) {                                       // (zorunlu kaynak yazısı; çevrilmez)
    snprintf(line, sizeof(line), "Contains modified EUMETSAT data %d", g.tm_year + 1900);
    lcd.drawString(line, 240, SATB_Y - 5);
  }
}

// yeni şimşek görüntüsü (47): açık olan hava sayfası yenilenir
static void ylPagesChanged() {
  if (screen == SCR_FORECAST) drawForecastBody();
  else if (screen == SCR_HAM_CLOCK) fcClockLine();
}
