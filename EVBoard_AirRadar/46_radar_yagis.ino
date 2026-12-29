// ============================================================================
//  Uçak radarında yağış (5.79; 5.81.1'den beri hava modelinden): içinde bulunulan saatin yağış TAHMİNİ
// ----------------------------------------------------------------------------
// Kaynak: Deutscher Wetterdienst (DWD) WMS, katman Icon-eu_reg00625_fd_sl_TOTPREC01H (ICON-EU, yaklaşık 7 km, saatlik toplam). Hava radarı
// ÖLÇÜMÜ DEĞİLDİR. 5.79 - 5.81.0'da EUMETSAT'ın uydu tahmini (H40B) vardı: 2026-12-29 07.24 UTC'deki MGM radarına göre yağışın %29'unu
// yakalıyor, gösterdiğinin %54'ü yağışsız yere düşüyordu; bu model aynı ölçüyle %85 ve %37.
// Koşul: DWD açık verisi CC BY 4.0; "Deutscher Wetterdienst, modified" yazısı ekranda KALIR. Hesap, anahtar yok.
// Ayar: RADAR SETTINGS > RAIN (radarRain, NVS rrain), kapalı gelir.
// İstek: yalnızca radar ekranı açıkken, saat başı değişince ya da menzil / konum değişince tek görüntü (240 x 240 PNG, 2 - 5 kB).
// İndirme ve çözme fetchTask'ta (rnRun), sonucu ana döngü alır (rnService). Her şey PSRAM'de, RAIN ilk açılınca ayrılır.
const int      RN_CELL = 4, RN_N = 120;                 // ekranda 4 x 4 piksellik kareler
const int      RN_IMG = 240;                            // istenen görüntünün eni ve boyu
const uint32_t RN_RETRY_MS = 120000UL, RN_GAP_MS = 5000UL;
const uint32_t RN_OLD_S = 1800;                         // saati bittikten bu kadar sonra (yenisi alınamadıysa) çizilmez

struct RnView { float lat, lon, range, kx, ky; };       // karelerin ait olduğu görünüm
struct RnState {
  uint8_t  grid[2][RN_N * RN_N];                        // 0: yok; bir saatte 1: 0,1 - 2 mm, 2: 2 - 5, 3: 5 - 10, 4: 10 ve üstü
  uint8_t  cur;                                         // çizilen dizi
  RnView   view[2];
  bool     have, tried, stale;
  uint32_t unix[2];                                     // toplamın bittiği saat başı (yağış ondan önceki bir saatindir)
  uint32_t tryMs;
  int      http;                                        // son sonuç: 0 tamam
};
static RnState* rn = nullptr;
static volatile bool rnBusy = false, rnReady = false;

static uint8_t rnClass(uint8_t r, uint8_t g, uint8_t b) {
  // DWD'nin renk ölçeği (mm/saat: 0,1 gri, 2 açık sarı, 5 sarı, 10 ve üstü yeşilden kırmızıya)
  static const uint8_t C[14][4] = {{192, 192, 192, 1}, {254, 254, 192, 2}, {254, 254, 91, 3}, {207, 242, 0, 4}, {160, 214, 37, 4}, {54, 201, 105, 4}, {0, 215, 215, 4},
                                   {0, 166, 221, 4}, {0, 0, 254, 4}, {151, 48, 194, 4}, {217, 38, 199, 4}, {254, 0, 0, 4}, {160, 0, 0, 4}, {96, 96, 96, 4}};
  int bd = 1 << 30;
  uint8_t cls = 0;
  for (int i = 0; i < 14; i++) {
    const int dr = r - C[i][0], dg = g - C[i][1], db = b - C[i][2], d = dr * dr + dg * dg + db * db;
    if (d < bd) { bd = d; cls = C[i][3]; }
  }
  return cls;
}

// Modelin alanı (29,5 - 70,5 K, 23,5 B - 62,5 D); kenarında menzil dairesinin bir bölümü boş kalır
static bool rnCovered() {
  return homeLat > 30.0 && homeLat < 70.0 && homeLon > -23.0 && homeLon < 62.0;
}

// İçinde bulunulan saatin bittiği saat başı
static uint32_t rnHour() {
  return ((uint32_t)time(nullptr) / 3600UL + 1) * 3600UL;
}

// İndirme görevi. Sonuç rn->grid[cur ^ 1]
static void rnRun() {
  const int k = rn->cur ^ 1;
  const RnView v = rn->view[k];
  rn->http = -1;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { rnReady = true; return; }
  size_t len = 0;
  const time_t tt = (time_t)rn->unix[k];
  struct tm g;
  gmtime_r(&tt, &g);
  const float dLat = v.range / 111.2f, dLon = dLat / cosf(min(85.0f, fabsf(v.lat) + dLat) * (float)DEG_TO_RAD);
  char url[340];
  snprintf(url, sizeof(url), "https://maps.dwd.de/geoserver/dwd/wms?service=WMS&version=1.1.1&request=GetMap&layers=Icon-eu_reg00625_fd_sl_TOTPREC01H&styles=&srs=EPSG:4326"
           "&bbox=%.4f,%.4f,%.4f,%.4f&width=%d&height=%d&format=image/png&transparent=true&time=%04d-%02d-%02dT%02d:00:00Z",
           v.lon - dLon, v.lat - dLat, v.lon + dLon, v.lat + dLat, RN_IMG, RN_IMG, g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour);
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
  Serial.printf("Yagis (DWD ICON-EU): %02d:00 UTC'ye kadar, %u bayt, %d kare\n", g.tm_hour, (unsigned)len, wet);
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
      rn->cur ^= 1;
      rn->have = true;
    } else {
      Serial.printf("Yagis (DWD): alinamadi, hata %d\n", rn->http);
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
  if (unix < 1700000000UL) return;                      // saat henüz bilinmiyor
  if (rn->http == 0 && rnFits() && rn->unix[rn->cur] == rnHour()) return;
  if (rn->tried && now - rn->tryMs < (rn->http != 0 ? RN_RETRY_MS : RN_GAP_MS)) return;
  rn->tried = true;
  rn->tryMs = now;
  RnView& v = rn->view[rn->cur ^ 1];
  v.lat = (float)homeLat; v.lon = (float)homeLon; v.range = rangeKm; v.kx = R * X_CORR / rangeKm; v.ky = R * Y_CORR / rangeKm;
  rn->unix[rn->cur ^ 1] = rnHour();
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
  const time_t at = show ? (time_t)rn->unix[rn->cur] : 0, from = at - 3600;
  struct tm t0, t1;
  if (show && localtime_r(&from, &t0) && localtime_r(&at, &t1)) snprintf(t, sizeof(t), "%s %02d-%02d", tr("RAIN"), t0.tm_hour, t1.tm_hour);
  else snprintf(t, sizeof(t), "%s %s", tr("RAIN"), !rnCovered() ? "N/A" : rn != nullptr && (rn->http != 0 || rn->stale) ? "---" : "...");
  cv.setTextSize(1);
  cv.setTextDatum(top_left);
  cv.setTextColor(C_BLUE, C_BLACK);
  cv.drawString(t, 10, 465);
  if (!show) return;
  cv.setTextColor(C_GREEN, C_BLACK);                    // (zorunlu kaynak yazısı; çevrilmez. LIGHTNING'inki üsttedir)
  cv.drawString("Deutscher Wetterdienst, modified", 186, 465);
}
