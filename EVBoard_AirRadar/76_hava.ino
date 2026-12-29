// =====================================================================================================
// MODÜL: hava durumu ve yıldırım uyarısı (HAM RADIO > PROPAGATION > WEATHER)            sürüm 5.32
// Ev konumu için Open-Meteo tahmini: şimdiki hava, önümüzdeki saatler, dört günlük tahmin. Tahminde
// şimdiki ya da gelecek saat için gök gürültülü fırtına (WMO hava kodu 95, 96, 99) varsa uyarı.
//
//   Kaynak  : api.open-meteo.com/v1/forecast (ücretsiz, ticari olmayan kullanım, CC BY 4.0: sayfada
//             "Open-Meteo.com" yazar). Tek istek: current + hourly + daily, timezone=auto.
//   Sıklık  : yalnızca gerektiğinde; WEATHER, HOME ya da STATION CLOCK sayfası açıkken ya da
//             uyarı açıkken 30 dakikada bir (veri tasarrufunda 90 dakika), hata olursa 10 dakika sonra,
//             konum değişirse bir dakika sonra.
//   Uyarı   : SOUND (ses + ekranı uyandırır), SILENT (yalnızca ekranda), OFF (varsayılan). Bir fırtına
//             dönemi için bir kez; tahminde fırtına kalmayınca yeniden kurulur. Ses düzeyi ve sessiz
//             saatler SETTINGS > SOUND'daki gibidir. Üç saatten eski tahmin uyarı vermez.
//   Saklama : NVS "fcal" (uyarı türü). Tahmin yalnızca bellekte.
//
// Ana dosyayla bağlantısı: fcJob bayrağı ve fcRun (indirme görevi), fcService (loop), fcTick (saniyede bir),
// drawForecast / forecastTap (SCR_FORECAST), fcTileHint (PROPAGATION kutusu), fcHomeText (HOME durum
// satırı), fcStormNow / fcBadge / fcBadgeKey (köşe etiketi), fcClockLine / fcClockTap (STATION CLOCK).
// =====================================================================================================

const int FC_H_N = 48;                                    // saklanan saatlik tahmin (iki gün)
const int FC_D_N = 4;                                     // günlük tahmin
const uint32_t FC_PAGE_S = 1800, FC_RETRY_S = 600, FC_STALE_S = 10800;
enum { FCA_OFF = 0, FCA_SOUND, FCA_SILENT };
const int FC_ALERT_X = 170, FC_ALERT_W = 140;           // sağında WARN düğmesi (76_hava_uyari.ino)
const int FD_MORE_X = 408, FD_MORE_W = 60, FD_MORE_H = 48;    // WEATHER'daki MORE düğmesi
const int FC_CLOCK_Y = 395, FC_CLOCK_H = 12;              // STATION CLOCK'taki hava satırı (dokununca sayfa)

// İndirme görevinin yazdıkları (fcReady ile ana döngüye geçer)
static volatile bool fcReady = false;
static int      fcPendHttp = 0;
static float    fcPendCur[8];                             // sıcaklık, hissedilen, nem, basınç, rüzgâr, yön, hamle, gündüz
static uint8_t  fcPendCode = 0;
static uint32_t fcPendHt[FC_H_N];
static int16_t  fcPendHtemp[FC_H_N];                      // 0,1 °C
static uint8_t  fcPendHcode[FC_H_N], fcPendHpop[FC_H_N];
static int      fcPendHn = 0;
static uint32_t fcPendDt[FC_D_N];
static int16_t  fcPendDmin[FC_D_N], fcPendDmax[FC_D_N];   // 0,1 °C
static uint8_t  fcPendDcode[FC_D_N], fcPendDpop[FC_D_N];
static uint16_t fcPendDwind[FC_D_N];                      // km/h
static int      fcPendDn = 0;
static int32_t  fcPendUtcOff = 0;

// Ana döngünün kopyası
static int      fcHttp = 0;
static float    fcCur[8];
static uint8_t  fcCode = 0;
static uint32_t fcHt[FC_H_N];
static int16_t  fcHtemp[FC_H_N];
static uint8_t  fcHcode[FC_H_N], fcHpop[FC_H_N];
static int      fcHn = 0;
static uint32_t fcDt[FC_D_N];
static int16_t  fcDmin[FC_D_N], fcDmax[FC_D_N];
static uint8_t  fcDcode[FC_D_N], fcDpop[FC_D_N];
static uint16_t fcDwind[FC_D_N];
static int      fcDn = 0;
static int32_t  fcUtcOff = 0;

static uint8_t  fcAlert = FCA_OFF;
static bool     fcLoaded = false, fcBusy = false, fcDirty = false;
static float    fcLat = 0, fcLon = 0;                     // istenen yer (görev bunu okur)
static uint32_t fcFetchedUnix = 0, fcTriedUnix = 0;
static bool     fcStormArmed = true;                      // bu fırtına dönemi için uyarı henüz verilmedi
static uint32_t fcStormAlerts = 0;
static int      fcBackTo = -1;                            // sayfadan BACK ile dönülecek yer

static void fcLoad() {
  fcLoaded = true;
  fwLoad();
  Preferences pf;
  pf.begin("airradar", true);
  fcAlert = pf.getUChar("fcal", FCA_OFF);
  pf.end();
  if (fcAlert > FCA_SILENT) fcAlert = FCA_OFF;
}

static void fcSave() {
  Preferences pf;
  pf.begin("airradar", false);
  pf.putUChar("fcal", fcAlert);
  pf.end();
}

// WMO hava kodu: kısa ad (ekranda), fırtına mı
static const char* fcCodeName(int c) {
  switch (c) {
    case 0:  return "clear";
    case 1:  return "mainly clear";
    case 2:  return "partly cloudy";
    case 3:  return "overcast";
    case 45: case 48: return "fog";
    case 51: case 53: case 55: return "drizzle";
    case 56: case 57: return "freezing drizzle";
    case 61: return "light rain";
    case 63: return "rain";
    case 65: return "heavy rain";
    case 66: case 67: return "freezing rain";
    case 71: return "light snow";
    case 73: return "snow";
    case 75: return "heavy snow";
    case 77: return "snow grains";
    case 80: case 81: return "showers";
    case 82: return "heavy showers";
    case 85: case 86: return "snow showers";
    case 95: return "thunderstorm";
    case 96: case 99: return "storm with hail";
    default: return "?";
  }
}

static bool fcIsStorm(int c) {
  return c == 95 || c == 96 || c == 99;
}

// Rüzgâr: km/h ya da kt (SETTINGS > UNITS'teki hız birimi)
static int fcWind(float kmh) {
  return (int)lroundf(unitSpd == 1 ? kmh : kmh / 1.852f);
}

static const char* fcWindUnit() {
  return unitSpd == 1 ? "km/h" : "kt";
}

// ---------- İndirme (çekirdek 0, TileBufLock alınmış) ----------
static void fcRun() {
  fcPendHttp = 0;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { fcPendHttp = -1; fcReady = true; return; }
  char url[600];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,weather_code,pressure_msl,wind_speed_10m,wind_direction_10m,wind_gusts_10m"
           "&hourly=temperature_2m,weather_code,precipitation_probability,wind_gusts_10m,precipitation"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,wind_speed_10m_max"
           "&latitude=%.3f&longitude=%.3f&timezone=auto&timeformat=unixtime&forecast_days=%d", fcLat, fcLon, FC_D_N);
  size_t len = 0;
  const int code = satDownload(url, len);
  if (code != HTTP_CODE_OK) { fcPendHttp = code != 0 ? code : -1; fcReady = true; return; }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(65536);
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len)) { fcPendHttp = -2; fcReady = true; return; }
  JsonObject cur = doc["current"].as<JsonObject>();
  if (cur.isNull() || cur["temperature_2m"].isNull() || cur["weather_code"].isNull()) { fcPendHttp = -2; fcReady = true; return; }
  fcPendCur[0] = cur["temperature_2m"] | NAN;
  fcPendCur[1] = cur["apparent_temperature"] | NAN;
  fcPendCur[2] = cur["relative_humidity_2m"] | NAN;
  fcPendCur[3] = cur["pressure_msl"] | NAN;
  fcPendCur[4] = cur["wind_speed_10m"] | NAN;
  fcPendCur[5] = cur["wind_direction_10m"] | NAN;
  fcPendCur[6] = cur["wind_gusts_10m"] | NAN;
  fcPendCur[7] = cur["is_day"] | 1;
  fcPendCode = (uint8_t)(cur["weather_code"] | 0);
  fcPendUtcOff = doc["utc_offset_seconds"] | 0;
  // Saatlik: içinde bulunduğumuz saatten başlayarak en çok FC_H_N
  fcPendHn = 0;
  JsonObject h = doc["hourly"].as<JsonObject>();
  JsonArray ht = h["time"].as<JsonArray>(), htm = h["temperature_2m"].as<JsonArray>(), hc = h["weather_code"].as<JsonArray>(), hp = h["precipitation_probability"].as<JsonArray>();
  JsonArray hg = h["wind_gusts_10m"].as<JsonArray>(), hr = h["precipitation"].as<JsonArray>();
  const uint32_t unix = (uint32_t)time(nullptr);
  if (!ht.isNull() && !htm.isNull() && !hc.isNull()) {
    for (size_t i = 0; i < ht.size() && fcPendHn < FC_H_N; i++) {
      const uint32_t t = ht[i] | 0u;
      if (t + 3600UL <= unix || htm[i].isNull() || hc[i].isNull()) continue;
      fcPendHt[fcPendHn] = t;
      fcPendHtemp[fcPendHn] = (int16_t)lroundf(htm[i].as<float>() * 10.0f);
      fcPendHcode[fcPendHn] = (uint8_t)(hc[i].as<int>());
      fcPendHpop[fcPendHn] = (uint8_t)(hp.isNull() || hp[i].isNull() ? 255 : hp[i].as<int>());
      fwPend(fcPendHn, hg.isNull() || hg[i].isNull() ? NAN : hg[i].as<float>(), hr.isNull() || hr[i].isNull() ? NAN : hr[i].as<float>());
      fcPendHn++;
    }
  }
  // Günlük
  fcPendDn = 0;
  JsonObject d = doc["daily"].as<JsonObject>();
  JsonArray dt = d["time"].as<JsonArray>(), dc = d["weather_code"].as<JsonArray>(), dx = d["temperature_2m_max"].as<JsonArray>(), dn = d["temperature_2m_min"].as<JsonArray>();
  JsonArray dp = d["precipitation_probability_max"].as<JsonArray>(), dw = d["wind_speed_10m_max"].as<JsonArray>();
  if (!dt.isNull() && !dc.isNull() && !dx.isNull() && !dn.isNull()) {
    for (size_t i = 0; i < dt.size() && fcPendDn < FC_D_N; i++) {
      if (dc[i].isNull() || dx[i].isNull() || dn[i].isNull()) continue;
      fcPendDt[fcPendDn] = dt[i] | 0u;
      fcPendDcode[fcPendDn] = (uint8_t)(dc[i].as<int>());
      fcPendDmax[fcPendDn] = (int16_t)lroundf(dx[i].as<float>() * 10.0f);
      fcPendDmin[fcPendDn] = (int16_t)lroundf(dn[i].as<float>() * 10.0f);
      fcPendDpop[fcPendDn] = (uint8_t)(dp.isNull() || dp[i].isNull() ? 255 : dp[i].as<int>());
      fcPendDwind[fcPendDn] = (uint16_t)(dw.isNull() || dw[i].isNull() ? 0 : lroundf(dw[i].as<float>()));
      fcPendDn++;
    }
  }
  Serial.printf("Hava: %.1f C, kod %d, %d saat, %d gun\n", fcPendCur[0], (int)fcPendCode, fcPendHn, fcPendDn);
  fcReady = true;
}

static void fcRequest() {
  if (fcBusy || rptBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || wifiSetupActive) return;
  fcLat = homeLat;
  fcLon = homeLon;
  fcTriedUnix = (uint32_t)time(nullptr);
  fcBusy = true;
  fcJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// ---------- Fırtına ----------
// Şimdi ya da önümüzdeki saat içinde fırtına var mı (tahmin taze olmalı). minutes: kaç dakika sonra (0: şimdi)
static bool fcStormNow(int* minutes) {
  const uint32_t unix = (uint32_t)time(nullptr);
  if (fcFetchedUnix == 0 || unix - fcFetchedUnix > FC_STALE_S) return false;
  if (fcIsStorm(fcCode) && unix - fcFetchedUnix < 3600UL) { if (minutes) *minutes = 0; return true; }
  for (int i = 0; i < fcHn; i++) {
    if (fcHt[i] + 3600UL <= unix) continue;               // geçmiş saat
    if (fcHt[i] > unix + 3600UL) break;                   // bir saatten sonrası
    if (!fcIsStorm(fcHcode[i])) continue;
    if (minutes) *minutes = fcHt[i] <= unix ? 0 : (int)((fcHt[i] - unix) / 60);
    return true;
  }
  return false;
}

static bool fcStormHail() {
  const uint32_t unix = (uint32_t)time(nullptr);
  if (fcCode == 96 || fcCode == 99) return true;
  for (int i = 0; i < fcHn; i++) if (fcHt[i] + 3600UL > unix && fcHt[i] <= unix + 3600UL && (fcHcode[i] == 96 || fcHcode[i] == 99)) return true;
  return false;
}

static void fcStormAlertNow(int minutes) {
  fcStormAlerts++;
  uiBadgeKey = -1;
  if (minutes <= 0) Serial.println("Yildirim uyarisi: firtina simdi (Open-Meteo)");
  else Serial.printf("Yildirim uyarisi: firtina %d dakika icinde (Open-Meteo)\n", minutes);
  fcStormSound();
}

static void fcStormSound() {
  if (fcAlert != FCA_SOUND) return;
  if (sndQuietNow()) { Serial.println("Yildirim uyarisi: sessiz saat, ses yok"); return; }
  screenWake();
  if (sndBegin()) { for (int k = 0; k < 3; k++) { audioBeep(523, 120); audioBeep(392, 220); } }
}

// STORM uyarısı açık mı (47_radar_yildirim.ino)
static bool fcStormOn() {
  return fcAlert != FCA_OFF;
}

// Köşe etiketi: tahminde fırtına ya da uydunun 50 km içinde gördüğü şimşek
static bool fcBadge(char* out, size_t cap) {
  if (fcAlert == FCA_OFF || !(fcStormNow(nullptr) || ylClose())) return false;
  snprintf(out, cap, tr("STORM"));
  return true;
}

static int fcBadgeKey() {
  return fcAlert != FCA_OFF && (fcStormNow(nullptr) || ylClose()) ? 3 * 100000000 : 0;
}

// ---------- Kısa yazılar (başka sayfalar için) ----------
static void fcTempStr(float c, char* out, size_t cap) {
  if (isnan(c)) { snprintf(out, cap, "-"); return; }
  const int v = (int)lroundf(c);
  snprintf(out, cap, "%d C", v == 0 ? 0 : v);             // (-0 yazılmasın)
}

// PROPAGATION kutusunun alt yazısı; fırtınada true
static bool fcTileHint(char* out, size_t cap) {
  if (!fcLoaded) fcLoad();
  if (fcStormNow(nullptr)) { snprintf(out, cap, tr("THUNDERSTORM NEAR")); return true; }
  if (fcFetchedUnix == 0) { snprintf(out, cap, tr("forecast, storm alert")); return false; }
  char t[12];
  fcTempStr(fcCur[0], t, sizeof(t));
  snprintf(out, cap, "%s, %s", t, tr(fcCodeName(fcCode)));
  return false;
}

// HOME durum satırına eklenen hava (yoksa boş); fırtınada true
static bool fcHomeText(char* out, size_t cap) {
  out[0] = 0;
  if (fcStormNow(nullptr)) { snprintf(out, cap, tr("THUNDERSTORM NEAR")); return true; }
  const uint32_t unix = (uint32_t)time(nullptr);
  if (fcFetchedUnix == 0 || unix - fcFetchedUnix > FC_STALE_S) return false;
  char t[12];
  fcTempStr(fcCur[0], t, sizeof(t));
  snprintf(out, cap, "%s %s", t, tr(fcCodeName(fcCode)));
  return false;
}

// STATION CLOCK: haritanın altındaki satır (veri yoksa eski açıklama)
static void fcClockLine() {
  char buf[96], t[12];
  lcd.fillRect(10, FC_CLOCK_Y, 460, FC_CLOCK_H, TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(1);
  int mins = 0;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (ylHomeLine(buf, sizeof(buf))) {                   // 5.81: uydunun gördüğü şimşek (47_radar_yildirim.ino)
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  } else if (fcStormNow(&mins)) {
    // 5.51.1: fırtına başladıktan sonra anten ya da kablo sökmek önerilmez (yıldırım kablodan gelebilir); önceden uyarı ayrı
    if (mins <= 0) snprintf(buf, sizeof(buf), tr("THUNDERSTORM FORECAST NOW - do not touch the antenna or its cables"));
    else snprintf(buf, sizeof(buf), tr("THUNDERSTORM FORECAST IN ABOUT %d MIN - do not touch antenna cables in a storm"), mins);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  } else if (fcFetchedUnix != 0 && unix - fcFetchedUnix <= FC_STALE_S) {
    fcTempStr(fcCur[0], t, sizeof(t));
    snprintf(buf, sizeof(buf), tr("WEATHER %s %s, wind %d %s %s, humidity %d%%  (tap for forecast)"), t, tr(fcCodeName(fcCode)),
             isnan(fcCur[4]) ? 0 : fcWind(fcCur[4]), fcWindUnit(), isnan(fcCur[5]) ? "" : compass16(fcCur[5]), isnan(fcCur[2]) ? 0 : (int)lroundf(fcCur[2]));
    lcd.setTextColor(green, TFT_BLACK);
  } else {
    snprintf(buf, sizeof(buf), tr("dark: night - yellow dot: sun overhead - cross: your location"));
    lcd.setTextColor(greenDim, TFT_BLACK);
  }
  lcd.drawString(buf, 240, FC_CLOCK_Y + FC_CLOCK_H / 2);
}

// STATION (saat) sayfasındaki WEATHER düğmesi (ana dosya bu sekmenin değişkenlerini göremez)
static void stationWeather(int backTo) {
  fdSetOpen(false);
  fcBackTo = backTo;
  showScreen(SCR_FORECAST);
}

static bool fcClockTap(int x, int y) {
  if (y < FC_CLOCK_Y - 23 || y >= 404 || x < 10 || x > 470) return false;   // satır ve haritanın alt kenarı (BACK 404'ten aşağıda)
  fcBackTo = SCR_HAM_CLOCK;
  fdSetOpen(false);
  showScreen(SCR_FORECAST);
  return true;
}

// ---------- Ana döngü ----------
static bool fcWanted() {
  return screen == SCR_FORECAST || screen == SCR_HOME || screen == SCR_HAM_CLOCK || fcAlert != FCA_OFF || fwOn();   // (PROPAGATION yalnızca eldekini gösterir)
}

static void fcService(uint32_t now) {
  (void)now;
  if (!fcLoaded) fcLoad();
  fdService();
  if (fcReady) {
    fcReady = false;
    fcBusy = false;
    fcHttp = fcPendHttp;
    if (fcPendHttp == 0) {
      memcpy(fcCur, fcPendCur, sizeof(fcCur));
      fcCode = fcPendCode;
      fcHn = fcPendHn;
      memcpy(fcHt, fcPendHt, sizeof(fcHt));
      memcpy(fcHtemp, fcPendHtemp, sizeof(fcHtemp));
      memcpy(fcHcode, fcPendHcode, sizeof(fcHcode));
      memcpy(fcHpop, fcPendHpop, sizeof(fcHpop));
      fcDn = fcPendDn;
      memcpy(fcDt, fcPendDt, sizeof(fcDt));
      memcpy(fcDmin, fcPendDmin, sizeof(fcDmin));
      memcpy(fcDmax, fcPendDmax, sizeof(fcDmax));
      memcpy(fcDcode, fcPendDcode, sizeof(fcDcode));
      memcpy(fcDpop, fcPendDpop, sizeof(fcDpop));
      memcpy(fcDwind, fcPendDwind, sizeof(fcDwind));
      fcUtcOff = fcPendUtcOff;
      fwAccept();
      fcFetchedUnix = (uint32_t)time(nullptr);
      uiBadgeKey = -1;
    }
    fcDirty = true;
  }
  // Fırtına: yeni dönemin ilk görülüşünde bir kez uyar; tahminde fırtına kalmayınca yeniden kur
  static uint32_t lastStormMs = 0;
  if (millis() - lastStormMs >= 5000UL || fcDirty) {
    lastStormMs = millis();
    int mins = 0;
    const bool storm = fcStormNow(&mins);
    if (storm && fcStormArmed && fcAlert != FCA_OFF) {     // (uyarı kapalıyken dönem harcanmaz)
      fcStormArmed = false;
      fcStormAlertNow(mins);
    } else if (!storm && fcFetchedUnix != 0 && !fcStormArmed) {
      fcStormArmed = true;
    }
    fwService();
  }
  if (fcWanted() && !fcBusy) {
    const uint32_t unix = (uint32_t)time(nullptr);
    uint32_t gap = fcHttp != 0 ? FC_RETRY_S : FC_PAGE_S;
    if (fcHttp == 0 && wifiMetered && screen != SCR_FORECAST) gap *= 3;     // veri tasarrufu
    const bool moved = fcFetchedUnix != 0 && (fabs(fcLat - homeLat) > 0.2 || fabs(fcLon - homeLon) > 0.2);
    if (unix > 1700000000UL && (fcTriedUnix == 0 || unix - fcTriedUnix >= gap || (moved && unix - fcTriedUnix >= 60))) fcRequest();
  }
  static uint32_t lastKickMs = 0;                        // görev başka işteyken iş bekliyorsa iki saniyede bir hatırlat
  if (fcJob && !rptReady && fetchTaskHandle != nullptr && millis() - lastKickMs >= 2000UL) { lastKickMs = millis(); xTaskNotifyGive(fetchTaskHandle); }
  if (fcDirty) {
    fcDirty = false;
    if (screen == SCR_FORECAST) drawForecastBody();
    else if (screen == SCR_HAM_CLOCK) fcClockLine();
    else if (screen == SCR_PROP_MENU) drawPropMenu();
  }
}

// ---------- Sayfa ----------
// Küçük hava simgesi (r: yarıçap ölçüsü)
static void fcIcon(int code, int cx, int cy, int r, bool day) {
  const uint16_t cloud = TFT_WHITE, dim = greenDim;
  auto drawCloud = [&](int x, int y, int s, uint16_t c) {
    lcd.fillCircle(x - s / 2, y + s / 6, s / 2, c);
    lcd.fillCircle(x + s / 3, y, (s * 2) / 3, c);
    lcd.fillCircle(x + s, y + s / 4, s / 2 - 1, c);
    lcd.fillRect(x - s / 2, y + s / 6, s + s / 2, s / 2 + 1, c);
  };
  auto drawSun = [&](int x, int y, int s) {
    if (!day) {                                           // gece: hilal
      lcd.fillCircle(x, y, s, TFT_YELLOW);
      lcd.fillCircle(x + s / 2, y - s / 3, s, TFT_BLACK);
      return;
    }
    lcd.fillCircle(x, y, s * 2 / 3, TFT_YELLOW);
    for (int k = 0; k < 8; k++) {
      const float a = k * (float)M_PI / 4.0f;
      lcd.drawLine(x + (int)(cosf(a) * s * 0.9f), y + (int)(sinf(a) * s * 0.9f), x + (int)(cosf(a) * s * 1.3f), y + (int)(sinf(a) * s * 1.3f), TFT_YELLOW);
    }
  };
  if (code == 0) { drawSun(cx, cy, r); return; }
  if (code == 1 || code == 2) { drawSun(cx - r / 3, cy - r / 3, r * 2 / 3); drawCloud(cx - r / 4, cy + r / 6, r * 2 / 3, cloud); return; }
  if (code == 45 || code == 48) {
    for (int k = -1; k <= 1; k++) lcd.drawFastHLine(cx - r, cy + k * r / 2, 2 * r, dim);
    for (int k = -1; k <= 1; k++) lcd.drawFastHLine(cx - r + r / 3, cy + k * r / 2 + r / 4, 2 * r - r / 3, dim);
    return;
  }
  const bool rain = (code >= 51 && code <= 67) || (code >= 80 && code <= 82);
  const bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
  const bool storm = fcIsStorm(code);
  drawCloud(cx - r / 4, cy - r / 4, r * 2 / 3, storm ? greenDim : cloud);
  if (rain) for (int k = -1; k <= 1; k++) lcd.drawLine(cx + k * r / 2, cy + r / 3, cx + k * r / 2 - r / 5, cy + r, TFT_CYAN);
  if (snow) for (int k = -1; k <= 1; k++) lcd.fillCircle(cx + k * r / 2, cy + r * 2 / 3, r > 12 ? 2 : 1, TFT_WHITE);
  if (storm) {
    const int x = cx, y = cy + r / 4;
    lcd.drawLine(x, y, x - r / 4, y + r / 2, TFT_YELLOW);
    lcd.drawLine(x - r / 4, y + r / 2, x + r / 6, y + r / 2, TFT_YELLOW);
    lcd.drawLine(x + r / 6, y + r / 2, x - r / 8, y + r, TFT_YELLOW);
  }
}

static void drawForecastBody() {
  char buf[96], t[12];
  lcd.fillRect(MARGIN + 1, 44, 468, SATB_Y - 46, TFT_BLACK);
  if (fdIsOpen()) { fdDrawBody(); return; }             // 5.81: MORE (76_hava_ayrinti.ino)
  const uint32_t unix = (uint32_t)time(nullptr);
  lcd.setTextDatum(top_left);
  if (fcFetchedUnix == 0) {
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(fcHttp != 0 ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
    if (WiFi.status() != WL_CONNECTED) snprintf(buf, sizeof(buf), tr("NO WIFI"));
    else if (fcHttp != 0) snprintf(buf, sizeof(buf), tr("DOWNLOAD FAILED (%d)"), fcHttp);
    else snprintf(buf, sizeof(buf), tr("LOADING FORECAST..."));
    lcd.drawString(buf, 240, 200);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("for %.24s (SETTINGS > LOCATION)"), homeName);
    lcd.drawString(buf, 240, 230);
    return;
  }
  // Fırtına şeridi
  int y0 = 50, mins = 0;
  char warn[96];
  const bool warned = fwText(warn, sizeof(warn)) > 0;
  const bool seen = ylClose(), strip = seen || fcStormNow(&mins);
  if (strip) {
    lcd.fillRoundRect(12, 48, 456, 26, 5, TFT_YELLOW);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_BLACK, TFT_YELLOW);
    if (seen) { char near[40]; ylText(near, sizeof(near)); snprintf(buf, sizeof(buf), tr("LIGHTNING %s"), near); }   // 5.81: görülen, tahminden önce gelir
    else if (mins <= 0) snprintf(buf, sizeof(buf), tr("%s NOW"), fcStormHail() ? tr("STORM + HAIL") : tr("THUNDERSTORM"));
    else snprintf(buf, sizeof(buf), tr("%s IN ~%d MIN"), fcStormHail() ? tr("STORM + HAIL") : tr("THUNDERSTORM"), mins);
    lcd.drawString(buf, 240, 61);
    y0 = 80;
  } else if (warned) {                                    // tahminden uyarı (fırtına varken NEXT HOURS başlığının yerinde)
    uiKutu(12, 48, 456, 26, 5, TFT_YELLOW);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_YELLOW);
    lcd.drawString(warn, 240, 61);
    y0 = 80;
  }
  // Şimdi
  fcIcon(fcCode, 62, y0 + 34, 26, fcCur[7] > 0.5f);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(4);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  fcTempStr(fcCur[0], t, sizeof(t));
  lcd.drawString(t, 112, y0 + 6);
  lcd.setTextSize(2);
  lcd.setTextColor(fcIsStorm(fcCode) ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
  lcd.drawString(tr(fcCodeName(fcCode)), 112, y0 + 44);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  fcTempStr(fcCur[1], t, sizeof(t));
  snprintf(buf, sizeof(buf), tr("feels like %s"), t);
  lcd.drawString(buf, 300, y0 + 6);
  snprintf(buf, sizeof(buf), tr("humidity %d%%"), isnan(fcCur[2]) ? 0 : (int)lroundf(fcCur[2]));
  lcd.drawString(buf, 300, y0 + 20);
  snprintf(buf, sizeof(buf), tr("pressure %d hPa"), isnan(fcCur[3]) ? 0 : (int)lroundf(fcCur[3]));
  lcd.drawString(buf, 300, y0 + 34);
  snprintf(buf, sizeof(buf), tr("wind %d %s %s"), isnan(fcCur[4]) ? 0 : fcWind(fcCur[4]), fcWindUnit(), isnan(fcCur[5]) ? "" : compass16(fcCur[5]));
  lcd.drawString(buf, 300, y0 + 48);
  if (!isnan(fcCur[6])) { snprintf(buf, sizeof(buf), tr("gusts %d %s"), fcWind(fcCur[6]), fcWindUnit()); lcd.drawString(buf, 300, y0 + 62); }
  uiButton(FD_MORE_X, y0 + 4, FD_MORE_W, FD_MORE_H, tr("MORE"), false);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  // Önümüzdeki saatler: 3 saat arayla 8 sütun
  int y = y0 + 86;
  lcd.drawFastHLine(12, y - 6, 456, greenDark);
  const bool warnHere = warned && strip;
  lcd.setTextColor(warnHere ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  lcd.drawString(warnHere ? warn : tr("NEXT HOURS (local time, rain chance)"), 14, y);
  y += 14;
  int col = 0;
  for (int i = 1; i < fcHn && col < 8; i += 3) {
    const int cx = 42 + col * 57;
    const time_t tt = (time_t)fcHt[i];
    struct tm lt;
    localtime_r(&tt, &lt);
    lcd.setTextDatum(top_center);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%02d:00", lt.tm_hour);
    lcd.drawString(buf, cx, y);
    const bool day = lt.tm_hour >= 7 && lt.tm_hour < 19;
    fcIcon(fcHcode[i], cx, y + 26, 11, day);
    lcd.setTextColor(fcIsStorm(fcHcode[i]) ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%d", (int)lroundf(fcHtemp[i] / 10.0f));
    lcd.drawString(buf, cx, y + 44);
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    if (fcHpop[i] != 255) { snprintf(buf, sizeof(buf), "%d%%", fcHpop[i]); lcd.drawString(buf, cx, y + 56); }
    col++;
  }
  // Günler
  y += 74;
  lcd.drawFastHLine(12, y - 6, 456, greenDark);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("DAYS"), 14, y);
  static const char* const WD[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  static const char* const WD_TR[7] = {"PAZ", "PZT", "SAL", "ÇAR", "PER", "CUM", "CMT"};   // not through tr(): SUN and SAT mean other things elsewhere
  y += 14;
  const int rowH = y0 > 50 ? 28 : 32;
  for (int i = 0; i < fcDn; i++) {
    const int ry = y + i * rowH;
    const time_t tt = (time_t)(fcDt[i] + 43200UL);      // günün ortası: saat dilimi farkında da doğru gün
    struct tm lt;
    localtime_r(&tt, &lt);
    lcd.setTextSize(2);
    lcd.setTextColor(greenBright, TFT_BLACK);
    if (i == 0) snprintf(buf, sizeof(buf), tr("TODAY")); else snprintf(buf, sizeof(buf), "%s %d", (uiLang == LANG_TR ? WD_TR : WD)[lt.tm_wday % 7], lt.tm_mday);
    lcd.drawString(buf, 14, ry + 4);
    fcIcon(fcDcode[i], 150, ry + 12, 11, true);
    lcd.setTextSize(1);
    lcd.setTextColor(fcIsStorm(fcDcode[i]) ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
    lcd.drawString(tr(fcCodeName(fcDcode[i])), 172, ry + 3);
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("wind up to %d %s"), fcWind((float)fcDwind[i]), fcWindUnit());
    lcd.drawString(buf, 172, ry + 15);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%d / %d", (int)lroundf(fcDmin[i] / 10.0f), (int)lroundf(fcDmax[i] / 10.0f));
    lcd.setTextDatum(top_right);
    lcd.drawString(buf, 400, ry + 4);
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    if (fcDpop[i] != 255) { snprintf(buf, sizeof(buf), "%d%%", fcDpop[i]); lcd.drawString(buf, 466, ry + 4); }
    lcd.setTextDatum(top_left);
  }
  // Kaynak
  lcd.setTextSize(1);
  lcd.setTextDatum(bottom_center);
  lcd.setTextColor(fcHttp != 0 ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  char age[12];
  axFmtAge(fcFetchedUnix, age, sizeof(age));
  if (fcHttp != 0) snprintf(buf, sizeof(buf), tr("Open-Meteo.com  %s ago, last try failed (%d)  -  %.16s"), age, fcHttp, homeName);
  else if (fwOn()) snprintf(buf, sizeof(buf), tr("Open-Meteo.com  %s ago  -  WARN is worked out here, not an official warning"), age);
  else snprintf(buf, sizeof(buf), tr("Weather data by Open-Meteo.com  %s ago  -  %.16s"), age, homeName);
  lcd.drawString(buf, 240, SATB_Y - 4);
  (void)unix;
}

static void drawForecast() {
  if (!fcLoaded) fcLoad();
  uiTitle(tr("WEATHER"));
  drawForecastBody();
  static const char* const AL[3] = {"STORM: OFF", "STORM: SOUND", "STORM: SILENT"};
  static const char* const WL[3] = {"WARN: OFF", "WARN: SOUND", "WARN: SILENT"};
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  uiButton(FC_ALERT_X, SATB_Y, FC_ALERT_W, SATB_H, tr(AL[fcAlert % 3]), fcAlert != FCA_OFF);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr(WL[fwMode()]), fwOn());
}

// Saniyede bir: dakikada bir yenile (yaş ve fırtınanın kalan süresi)
static void fcTick() {
  static uint32_t lastMs = 0;
  const uint32_t now = millis();
  if (now - lastMs < 60000UL) return;
  lastMs = now;
  if (screen == SCR_FORECAST) drawForecastBody();
  else if (screen == SCR_HAM_CLOCK) fcClockLine();
}

static void forecastTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) {
    if (fdIsOpen()) { fdSetOpen(false); showScreen(SCR_FORECAST); return; }
    const int to = fcBackTo >= 0 ? fcBackTo : SCR_HAM_CLOCK;      // 5.49: hava STATION sayfasında
    fcBackTo = -1;
    showScreen(to);
    return;
  }
  if (!fdIsOpen() && fcFetchedUnix != 0 && x >= FD_MORE_X - 8 && y >= 48 && y < 140) {     // (uyarı şeridi varken düğme 30 piksel aşağıdadır)
    fdSetOpen(true);
    showScreen(SCR_FORECAST);
    return;
  }
  if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) {
    fwNext();
    showScreen(SCR_FORECAST);
    return;
  }
  if (inRect(x, y, FC_ALERT_X, SATB_Y, FC_ALERT_W, SATB_H)) {
    fcAlert = (uint8_t)(fcAlert == FCA_OFF ? FCA_SOUND : fcAlert == FCA_SOUND ? FCA_SILENT : FCA_OFF);
    fcSave();
    uiBadgeKey = -1;
    showScreen(SCR_FORECAST);
    return;
  }
}
