// ============================================================================
//  Uçak radarında yağış (5.79): EUMETSAT'ın uydudan yağış tahmini
// ----------------------------------------------------------------------------
// Kaynak: EUMETView WMS, katman mtg_fd:h40b (H SAF H40B; MTG FCI kızılötesi + mikrodalga). Hava radarı ÖLÇÜMÜ DEĞİLDİR.
// Koşul: EUMETSAT Data Policy madde 5, 6, 20: "Core" ürün, CC BY 4.0; "Contains modified EUMETSAT data <yıl>" yazısı
// ekranda KALIR. Hesap, anahtar yok. Ayar: RADAR SETTINGS > RAIN (radarRain, NVS rrain), kapalı gelir.
// İstek: yalnızca radar ekranı açıkken; 10 dakikada bir (veri tasarrufunda 30) son görüntünün saati (6 kB), görüntü yeniyse
// kendisi (240 x 240 PNG, 10 - 20 kB). Menzil ya da konum değişince görüntü yeniden istenir (saat 10 dakika geçerli kalır).
// İndirme ve çözme fetchTask'ta (rnRun), sonucu ana döngü alır (rnService). Her şey PSRAM'de, RAIN ilk açılınca ayrılır.
const int      RN_CELL = 4, RN_N = 120;                 // ekranda 4 x 4 piksellik kareler
const int      RN_IMG = 240;                            // istenen görüntünün eni ve boyu
const uint32_t RN_EVERY_MS = 600000UL, RN_SAVER_MS = 1800000UL, RN_RETRY_MS = 120000UL, RN_GAP_MS = 5000UL;
const uint32_t RN_OLD_S = 5400;                         // bundan eski görüntü çizilmez

struct RnView { float lat, lon, range, kx, ky; };       // karelerin ait olduğu görünüm
struct RnState {
  uint8_t  grid[2][RN_N * RN_N];                        // 0: yok; 1: 4 mm/saatten az, 2: 4 - 10, 3: 10 - 20, 4: 20 ve üstü
  uint8_t  cur;                                         // çizilen dizi
  RnView   view[2];
  bool     have, tried, stale;
  uint32_t unix[2];                                     // görüntünün saati
  uint32_t okMs, tryMs, isoMs;
  int      http;                                        // son sonuç: 0 tamam
  char     iso[24];                                     // sunucudaki son görüntünün saati
  bool     same;                                        // yeni görüntü yok, eldeki geçerli
};
static RnState* rn = nullptr;
static volatile bool rnBusy = false, rnReady = false;

static uint8_t rnClass(uint8_t r, uint8_t g, uint8_t b) {
  // EUMETSAT'ın renk ölçeği (mm/saat: 0, 2, 4, 7, 10, 15, 20, 25, 30, 40, 50)
  static const uint8_t C[11][4] = {{204, 255, 204, 1}, {153, 229, 153, 1}, {102, 204, 102, 2}, {51, 178, 51, 2}, {51, 153, 204, 3}, {51, 102, 255, 3},
                                   {0, 0, 255, 4}, {102, 0, 204, 4}, {153, 51, 204, 4}, {204, 0, 153, 4}, {128, 0, 128, 4}};
  // Yağış kenarları yarı saydamdır ve siyah zeminde koyulaşır: renk, ölçekteki rengin a katı sayılır (yoksa hafif yağış şiddetli görünür)
  float bd = 1e9f, ba = 0;
  uint8_t cls = 0;
  for (int i = 0; i < 11; i++) {
    const float cr = C[i][0], cg = C[i][1], cb = C[i][2];
    const float a = min(1.0f, (r * cr + g * cg + b * cb) / (cr * cr + cg * cg + cb * cb));
    const float d = (r - a * cr) * (r - a * cr) + (g - a * cg) * (g - a * cg) + (b - a * cb) * (b - a * cb);
    if (d < bd) { bd = d; ba = a; cls = C[i][3]; }
  }
  return ba >= 0.4f ? cls : 0;
}

static bool rnCovered() {                               // uydunun gördüğü alan
  return fabs(homeLat) < 70.0 && fabs(homeLon) < 70.0;
}

// İndirme görevi: önce son görüntünün saati, sonra görüntü. Sonuç rn->grid[cur ^ 1]
static void rnRun() {
  const int k = rn->cur ^ 1;
  const RnView v = rn->view[k];
  rn->same = false;
  rn->http = -1;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { rnReady = true; return; }
  size_t len = 0;
  if (rn->isoMs == 0 || millis() - rn->isoMs > RN_EVERY_MS - 30000UL) {
    const int code = satDownload("https://view.eumetsat.int/geoserver/mtg_fd/h40b/ows?service=WMS&version=1.3.0&request=GetCapabilities", len);
    if (code != HTTP_CODE_OK) { rn->http = code != 0 ? code : -1; rnReady = true; return; }
    tileBuf[min(len, TILE_BUF_SIZE - 1)] = '\0';
    const char* p = strstr((const char*)tileBuf, "<Dimension name=\"time\" default=\"");
    char iso[24] = "";
    if (p != nullptr) snprintf(iso, sizeof(iso), "%.20s", p + 32);
    if (satParseEpoch(iso) <= 0 || iso[19] != 'Z') { rn->http = -2; rnReady = true; return; }
    snprintf(rn->iso, sizeof(rn->iso), "%s", iso);
    rn->isoMs = millis() | 1;
  }
  rn->unix[k] = (uint32_t)satParseEpoch(rn->iso);
  if (rn->have && rn->unix[k] == rn->unix[rn->cur] && memcmp(&rn->view[rn->cur], &v, sizeof(v)) == 0) {
    rn->same = true;
    rn->http = 0;
    rnReady = true;
    return;
  }
  const float dLat = v.range / 111.2f, dLon = dLat / cosf(min(85.0f, fabsf(v.lat) + dLat) * (float)DEG_TO_RAD);
  char url[330];
  snprintf(url, sizeof(url), "https://view.eumetsat.int/geoserver/wms?service=WMS&version=1.1.1&request=GetMap&layers=mtg_fd:h40b&styles=&srs=EPSG:4326"
           "&bbox=%.4f,%.4f,%.4f,%.4f&width=%d&height=%d&format=image/png;%%20mode=8bit&transparent=true&time=%s",
           v.lon - dLon, v.lat - dLat, v.lon + dLon, v.lat + dLat, RN_IMG, RN_IMG, rn->iso);
  const int code = satDownload(url, len);
  if (code != HTTP_CODE_OK) { rn->http = code != 0 ? code : -1; rnReady = true; return; }
  LGFX_Sprite img;
  img.setPsram(true);
  img.setColorDepth(16);
  if (!img.createSprite(RN_IMG, RN_IMG)) { rn->http = -4; rnReady = true; return; }
  img.fillSprite(TFT_BLACK);
  if (len < 8 || memcmp(tileBuf, "\x89PNG", 4) != 0 || !img.drawPng(tileBuf, len, 0, 0)) { rn->http = -2; rnReady = true; return; }   // (hata XML olarak da gelebilir)
  const float s0 = sinf(v.lat * (float)DEG_TO_RAD), c0 = cosf(v.lat * (float)DEG_TO_RAD);
  int wet = 0;
  for (int j = 0; j < RN_N; j++) {
    for (int i = 0; i < RN_N; i++) {
      const float x = (i * RN_CELL + RN_CELL / 2 - CX) / v.kx, y = (CY - j * RN_CELL - RN_CELL / 2) / v.ky;    // merkezden km
      const float d = sqrtf(x * x + y * y);
      uint8_t cls = 0;
      if (d < v.range) {                                // rhProject'in tersi
        const float c = d / 6371.0f, sc = sinf(c), cc = cosf(c), ux = d > 0.01f ? x / d : 0, uy = d > 0.01f ? y / d : 0;
        const float lat = asinf(cc * s0 + uy * sc * c0) * (float)RAD_TO_DEG;
        const float dl = atan2f(ux * sc, c0 * cc - uy * s0 * sc) * (float)RAD_TO_DEG;
        const int px = (int)((dl + dLon) / (2 * dLon) * RN_IMG), py = (int)((v.lat + dLat - lat) / (2 * dLat) * RN_IMG);
        if (px >= 0 && py >= 0 && px < RN_IMG && py < RN_IMG) {
          const uint16_t q = (uint16_t)img.readPixel(px, py);
          if (q != 0) cls = rnClass((uint8_t)((q >> 11) * 255 / 31), (uint8_t)(((q >> 5) & 63) * 255 / 63), (uint8_t)((q & 31) * 255 / 31));
        }
      }
      if (cls) wet++;
      rn->grid[k][j * RN_N + i] = cls;
    }
    if ((j & 15) == 15) delay(1);                       // çekirdek 0'ın boş görevi çalışsın
  }
  Serial.printf("Yagis (EUMETSAT H40B): %s, %u bayt, %d kare\n", rn->iso, (unsigned)len, wet);
  rn->http = 0;
  rnReady = true;
}

static bool rnFits() {                                  // eldeki kareler bu görünüme mi ait
  if (rn == nullptr || !rn->have) return false;
  const RnView& v = rn->view[rn->cur];
  return v.lat == (float)homeLat && v.lon == (float)homeLon && v.range == rangeKm && v.kx == R * X_CORR / rangeKm && v.ky == R * Y_CORR / rangeKm;
}

static void rnRedraw() {
  radarRainGen++;
  needFullPush = true;
}

static void rnService(uint32_t now) {
  if (rnReady) {
    rnReady = false;
    rnBusy = false;
    if (rn->http == 0) {
      rn->okMs = now;
      if (!rn->same) { rn->cur ^= 1; rn->have = true; }
    } else {
      Serial.printf("Yagis (EUMETSAT): alinamadi, hata %d\n", rn->http);
    }
    rn->stale = false;                                  // (aşağıda yeniden bakılır)
    rnRedraw();
  }
  if (!radarRain || screen != SCR_RADAR) return;
  if (rn == nullptr) {
    rn = (RnState*)ps_malloc(sizeof(RnState));
    if (rn == nullptr) return;
    memset(rn, 0, sizeof(RnState));
  }
  const uint32_t unix = (uint32_t)time(nullptr);
  const bool old = rn->have && unix > 1700000000UL && unix > rn->unix[rn->cur] + RN_OLD_S;
  if (old != rn->stale) { rn->stale = old; rnRedraw(); }
  if (rnBusy) {
    if (rainJob && !rptReady && !tileInUse && fetchTaskHandle != nullptr) xTaskNotifyGive(fetchTaskHandle);
    return;
  }
  if (WiFi.status() != WL_CONNECTED || fetchTaskHandle == nullptr || !rnCovered()) return;
  uint32_t wait = rn->http != 0 ? RN_RETRY_MS : wifiMetered ? RN_SAVER_MS : RN_EVERY_MS;
  if (rn->http == 0 && !rnFits()) wait = RN_GAP_MS;
  if (rn->tried && now - rn->tryMs < wait) return;
  rn->tried = true;
  rn->tryMs = now;
  RnView& v = rn->view[rn->cur ^ 1];
  v.lat = (float)homeLat; v.lon = (float)homeLon; v.range = rangeKm; v.kx = R * X_CORR / rangeKm; v.ky = R * Y_CORR / rangeKm;
  rnBusy = true;
  rainJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Arka plana (haritanın altına) noktalı kareler; şiddet nokta sıklığı ve renkle (paletde boş renk yok)
static void rnDraw(LGFX_Sprite& cv) {
  if (!radarRain) return;
  const bool show = rnFits() && !rn->stale;
  if (show) {
    for (int j = 0; j < RN_N; j++) {
      for (int i = 0; i < RN_N; i++) {
        const uint8_t c = rn->grid[rn->cur][j * RN_N + i];
        if (c == 0) continue;
        const int x = i * RN_CELL, y = j * RN_CELL, col = c <= 2 ? C_BLUE : c == 3 ? C_YELLOW : C_RED;
        cv.drawPixel(x, y, col);
        if (c == 1) continue;
        cv.drawPixel(x + 2, y + 2, col);
        if (c == 2) continue;
        cv.drawPixel(x + 2, y, col);
        cv.drawPixel(x, y + 2, col);
      }
    }
  }
  char t[48];
  time_t at = show ? (time_t)rn->unix[rn->cur] : 0;
  struct tm tmv;
  if (show && localtime_r(&at, &tmv)) snprintf(t, sizeof(t), "%s %02d:%02d", tr("RAIN"), tmv.tm_hour, tmv.tm_min);
  else snprintf(t, sizeof(t), "%s %s", tr("RAIN"), !rnCovered() ? "N/A" : rn != nullptr && (rn->http != 0 || rn->stale) ? "---" : "...");
  cv.setTextSize(1);
  cv.setTextDatum(top_left);
  cv.setTextColor(C_BLUE, C_BLACK);
  cv.drawString(t, 10, 465);
  if (!show || !gmtime_r(&at, &tmv)) return;
  snprintf(t, sizeof(t), "Contains modified EUMETSAT data %d", tmv.tm_year + 1900);      // (zorunlu kaynak yazısı; çevrilmez)
  cv.setTextDatum(top_center);
  cv.setTextColor(C_GREEN, C_BLACK);
  cv.drawString(t, 268, 9);
}
