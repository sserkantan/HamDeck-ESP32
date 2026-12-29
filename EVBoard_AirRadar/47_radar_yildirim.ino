// ============================================================================
//  Uydudan canlı yıldırım (5.81): uçak radarında katman, WEATHER'daki STORM uyarısı için "yakında şimşek görüldü"
// ----------------------------------------------------------------------------
// Kaynak: EUMETView WMS, katman mtg_fd:li_afa (Meteosat-12 / MTG Lightning Imager, Accumulated Flash Area; 5 dakikalık görüntüler).
// Koşul: EUMETSAT Data Policy madde 4, 5, 6: LI "Derived Product" = "Core", CC BY 4.0; "Contains modified EUMETSAT data <yıl>"
// yazısı ekranda KALIR. Hesap, anahtar yok.
// Görüntü yaklaşık 10 - 15 dakika geriden gelir ve buluttaki ışığı gösterir (yere düşen nokta değil): "erken uyarı" denmez, anten ya da
// kablo sökmek önerilmez.
// Alan: ev konumunun çevresinde yarı kenarı YL_HALF_KM olan kare (menzil değişince yeniden istenmez). Son altı görüntü (30 dakika) saklanır.
// İstek: katman açıkken radar ekranında ya da WEATHER > MORE sayfasında 5 dakikada bir, STORM uyarısı için arka planda 10 dakikada bir
// (veri tasarrufunda 15; eksik görüntüler o zaman tamamlanmaz) son görüntünün saati (7 kB) ve yeni görüntü (240 x 240 PNG, birkaç kB).
// Kapalıyken istek de bellek de yok. DMR modunda istenmez. Ayar: RADAR SETTINGS > LIGHTNING (radarLtng, NVS rltn), kapalı gelir.
const int      YL_IMG = 240, YL_FILL = 6, YL_SLOTS = YL_FILL + 1;   // altı görüntü ve yazılmakta olan için bir boş yer
const float    YL_HALF_KM = 500.0f, YL_NEAR_KM = 50.0f;     // uyarı uzaklığı: bu projenin seçimi, resmî ölçüt değil
const uint32_t YL_STEP_S = 300, YL_KEEP_S = 2700;           // bundan eski görüntü ne çizilir ne sayılır (gecikme + 30 dakika)
const uint32_t YL_NEW_S = 900;                              // son görüntüden en çok bu kadar eski olan "yeni" çizilir
const uint32_t YL_EVERY_MS = 300000UL, YL_BACK_MS = 600000UL, YL_SAVER_MS = 900000UL, YL_RETRY_MS = 120000UL, YL_FILL_MS = 1500UL;
const int      YL_BYTES = YL_IMG * YL_IMG / 8;

struct YlState {
  uint8_t  bits[YL_SLOTS][YL_BYTES];                    // piksel başına bir bit: o 5 dakikada şimşek görüldü
  uint32_t unix[YL_SLOTS];                              // görüntünün saati (0: boş)
  float    km[YL_SLOTS], brg[YL_SLOTS];                 // o görüntüde eve en yakın şimşek (km < 0: yok)
  float    lat, lon;                                    // alanın merkezi
  uint32_t latest;                                      // sunucudaki son görüntü
  uint32_t capMs, tryMs;
  bool     capped, tried;
  int      http;                                        // son sonuç: 0 tamam
  // İndirme görevine verilen iş
  bool     askCap;
  int      slot;
  uint32_t want;                                        // istenen görüntünün saati (askCap ise görev yazar)
  bool     got;                                         // slot dolduruldu
};
static YlState* yl = nullptr;
static volatile bool ylBusy = false, ylReady = false;
static bool     ylArmed = true;                         // bu şimşek dönemi için uyarı henüz verilmedi
static uint32_t ylAlerts = 0;

static bool ylCovered() {
  return fabs(homeLat) < 65.0 && fabs(homeLon) < 65.0;
}

static float ylDLon(float lat, float dLat) {
  return dLat / cosf(min(85.0f, fabsf(lat) + dLat) * (float)DEG_TO_RAD);
}

// Görüntü pikselinin merkezden doğu ve kuzey yönünde uzaklığı (km); rhProject ile aynı izdüşüm, kendi merkeziyle
static void ylPixelKm(float lat0, int px, int py, float& x, float& y) {
  const float dLat = YL_HALF_KM / 111.2f, dLon = ylDLon(lat0, dLat);
  const float la = (lat0 + dLat - (py + 0.5f) * 2 * dLat / YL_IMG) * (float)DEG_TO_RAD, dl = ((px + 0.5f) * 2 * dLon / YL_IMG - dLon) * (float)DEG_TO_RAD;
  const float s0 = sinf(lat0 * (float)DEG_TO_RAD), c0 = cosf(lat0 * (float)DEG_TO_RAD), sl = sinf(la), cl = cosf(la), cd = cosf(dl);
  const float e = cl * sinf(dl), n = c0 * sl - s0 * cl * cd, z = s0 * sl + c0 * cl * cd, h = sqrtf(e * e + n * n);
  const float k = h > 1e-7f ? 6371.0f * atan2f(h, z) / h : 6371.0f;
  x = e * k;
  y = n * k;
}

// ---------- İndirme (çekirdek 0, TileBufLock alınmış) ----------
static void ylRun() {
  yl->got = false;
  yl->http = -1;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { ylReady = true; return; }
  size_t len = 0;
  if (yl->askCap) {
    const int code = satDownload("https://view.eumetsat.int/geoserver/mtg_fd/li_afa/ows?service=WMS&version=1.3.0&request=GetCapabilities", len);
    if (code != HTTP_CODE_OK) { yl->http = code != 0 ? code : -1; ylReady = true; return; }
    tileBuf[min(len, TILE_BUF_SIZE - 1)] = '\0';
    const char* p = strstr((const char*)tileBuf, "<Dimension name=\"time\" default=\"");
    char iso[24] = "";
    if (p != nullptr) snprintf(iso, sizeof(iso), "%.20s", p + 32);
    const double at = satParseEpoch(iso);
    if (at <= 0 || iso[19] != 'Z') { yl->http = -2; ylReady = true; return; }
    yl->latest = (uint32_t)at;
    yl->want = yl->latest;
    for (int i = 0; i < YL_SLOTS; i++) if (yl->unix[i] == yl->want) { yl->http = 0; ylReady = true; return; }   // yeni görüntü yok
  }
  const time_t tt = (time_t)yl->want;
  struct tm g;
  gmtime_r(&tt, &g);
  const float dLat = YL_HALF_KM / 111.2f, dLon = ylDLon(yl->lat, dLat);
  char url[340];
  snprintf(url, sizeof(url), "https://view.eumetsat.int/geoserver/wms?service=WMS&version=1.1.1&request=GetMap&layers=mtg_fd:li_afa&styles=&srs=EPSG:4326"
           "&bbox=%.4f,%.4f,%.4f,%.4f&width=%d&height=%d&format=image/png;%%20mode=8bit&transparent=true&time=%04d-%02d-%02dT%02d:%02d:%02dZ",
           yl->lon - dLon, yl->lat - dLat, yl->lon + dLon, yl->lat + dLat, YL_IMG, YL_IMG, g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec);
  const int code = satDownload(url, len);
  if (code != HTTP_CODE_OK) { yl->http = code != 0 ? code : -1; ylReady = true; return; }
  LGFX_Sprite img;
  img.setPsram(true);
  img.setColorDepth(16);
  if (!img.createSprite(YL_IMG, YL_IMG)) { yl->http = -4; ylReady = true; return; }
  img.fillSprite(TFT_BLACK);
  if (len < 8 || memcmp(tileBuf, "\x89PNG", 4) != 0 || !img.drawPng(tileBuf, len, 0, 0)) { yl->http = -2; ylReady = true; return; }
  uint8_t* b = yl->bits[yl->slot];
  memset(b, 0, YL_BYTES);
  float best = -1, bx = 0, by = 0;
  int lit = 0;
  for (int j = 0; j < YL_IMG; j++) {
    for (int i = 0; i < YL_IMG; i++) {
      const uint16_t q = (uint16_t)img.readPixel(i, j);
      if ((q >> 11) < 16) continue;                     // renk ölçeği açık sarıdan koyu kırmızıya gider: kırmızısı hep yüksektir, soluk kenar sayılmaz
      b[(j * YL_IMG + i) >> 3] |= (uint8_t)(1 << (i & 7));
      lit++;
      float x, y;
      ylPixelKm(yl->lat, i, j, x, y);
      const float d = sqrtf(x * x + y * y);
      if (best < 0 || d < best) { best = d; bx = x; by = y; }
    }
    if ((j & 15) == 15) delay(1);                       // çekirdek 0'ın boş görevi çalışsın
  }
  yl->km[yl->slot] = best;
  yl->brg[yl->slot] = best < 0 ? 0 : fmodf(atan2f(bx, by) * (float)RAD_TO_DEG + 360.0f, 360.0f);
  Serial.printf("Yildirim (EUMETSAT LI): %02d:%02d UTC, %u bayt, %d nokta, en yakin %d km\n", g.tm_hour, g.tm_min, (unsigned)len, lit, (int)best);
  yl->got = true;
  yl->http = 0;
  ylReady = true;
}

// ---------- Sonuç ----------
static bool ylFresh(int i) {
  const uint32_t unix = (uint32_t)time(nullptr);
  return yl->unix[i] != 0 && unix <= yl->unix[i] + YL_KEEP_S && yl->lat == (float)homeLat && yl->lon == (float)homeLon;
}

// son 30 dakikadan en az bir görüntü var mı
static bool ylHave() {
  if (yl == nullptr) return false;
  for (int i = 0; i < YL_SLOTS; i++) if (ylFresh(i)) return true;
  return false;
}

// Görülen şimşek: 50 km içindekilerin en yenisi, yoksa en yakını. mins: kaç dakika önce
static bool ylNearest(float* km, float* brg, int* mins) {
  if (yl == nullptr) return false;
  int best = -1;
  for (int i = 0; i < YL_SLOTS; i++) {
    if (!ylFresh(i) || yl->km[i] < 0) continue;
    if (best < 0) { best = i; continue; }
    const bool a = yl->km[i] <= YL_NEAR_KM, b = yl->km[best] <= YL_NEAR_KM;
    if (a != b ? a : a ? yl->unix[i] > yl->unix[best] : yl->km[i] < yl->km[best]) best = i;
  }
  if (best < 0) return false;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (km) *km = yl->km[best];
  if (brg) *brg = yl->brg[best];
  if (mins) *mins = unix > yl->unix[best] ? (int)((unix - yl->unix[best]) / 60) : 0;
  return true;
}

// 50 km içinde görüldü mü
static bool ylClose() {
  float km = 0;
  return ylNearest(&km, nullptr, nullptr) && km <= YL_NEAR_KM;
}

// görüntü yokken yazılacak
static const char* ylStateText() {
  return !ylCovered() ? "N/A" : appMode == MODE_DMR ? "-" : yl != nullptr && yl->http != 0 ? tr("no data") : "...";
}

// "23km NW, 14 min ago"
static bool ylText(char* out, size_t cap) {
  float km = 0, brg = 0;
  int mins = 0;
  out[0] = 0;
  if (!ylNearest(&km, &brg, &mins)) return false;
  char d[12];
  fmtDistance(d, sizeof(d), km);
  snprintf(out, cap, tr("%s %s, %d min ago"), d, compass16(brg), mins);
  return true;
}

// HOME'un alt satırı ve STATION CLOCK
static bool ylHomeLine(char* out, size_t cap) {
  char t[40];
  if (!ylClose() || !ylText(t, sizeof(t))) return false;
  snprintf(out, cap, tr("LIGHTNING SEEN %s - do not touch the antenna or its cables"), t);
  return true;
}

// ---------- Ana döngü ----------
static void ylRedraw() {
  radarRainGen++;
  needFullPush = true;
}

static bool ylWanted() {
  if (appMode == MODE_DMR) return false;
  return (radarLtng && screen == SCR_RADAR) || fdShown() || fcStormOn();
}

static void ylAlertService() {
  if (!ylClose()) { ylArmed = true; return; }
  if (!ylArmed || !fcStormOn()) return;                 // (uyarı kapalıyken dönem harcanmaz)
  ylArmed = false;
  ylAlerts++;
  char t[40];
  ylText(t, sizeof(t));
  Serial.printf("Yildirim uyarisi (uydu): %s\n", t);
  fcStormSound();
}

static void ylService(uint32_t now) {
  if (ylReady) {
    ylReady = false;
    ylBusy = false;
    if (yl->http == 0) {
      if (yl->got) yl->unix[yl->slot] = yl->want;
      if (yl->askCap) { yl->capMs = now; yl->capped = true; }
    } else {
      Serial.printf("Yildirim (EUMETSAT): alinamadi, hata %d\n", yl->http);
    }
    ylRedraw();
    uiBadgeKey = -1;
    ylPagesChanged();
  }
  static uint32_t lastMs = 0;
  if (yl != nullptr && now - lastMs >= 5000UL) {        // görüntü eskidikçe de bakılır
    lastMs = now;
    static bool had = false;
    const bool have = ylHave();
    if (have != had) { had = have; ylRedraw(); }
    ylAlertService();
  }
  if (ylBusy) {
    if (ltngJob && !rptReady && !tileInUse && fetchTaskHandle != nullptr) xTaskNotifyGive(fetchTaskHandle);
    return;
  }
  if (!ylWanted() || !ylCovered() || WiFi.status() != WL_CONNECTED || fetchTaskHandle == nullptr) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL) return;
  if (yl == nullptr) {
    yl = (YlState*)ps_malloc(sizeof(YlState));
    if (yl == nullptr) return;
    memset(yl, 0, sizeof(YlState));
  }
  if (yl->lat != (float)homeLat || yl->lon != (float)homeLon) {     // yer değişti: eski görüntüler başka alanın
    yl->lat = (float)homeLat; yl->lon = (float)homeLon;
    memset(yl->unix, 0, sizeof(yl->unix));
    yl->capped = false;
  }
  if (yl->tried && now - yl->tryMs < (yl->http != 0 ? YL_RETRY_MS : YL_FILL_MS)) return;
  const bool open = (radarLtng && screen == SCR_RADAR) || fdShown();
  const uint32_t every = wifiMetered ? YL_SAVER_MS : open ? YL_EVERY_MS : YL_BACK_MS;
  yl->askCap = !yl->capped || now - yl->capMs >= every;
  if (!yl->askCap) {                                    // aradaki görüntüler (ilk açılışta son 30 dakika)
    if (wifiMetered) return;
    yl->want = 0;
    for (int k = 1; k < YL_FILL && yl->want == 0; k++) {
      const uint32_t t = yl->latest - k * YL_STEP_S;
      bool there = t + YL_KEEP_S < unix;                // (artık gösterilmeyecek kadar eski)
      for (int i = 0; i < YL_SLOTS; i++) if (yl->unix[i] == t) there = true;
      if (!there) yl->want = t;
    }
    if (yl->want == 0) return;
  }
  yl->slot = 0;
  for (int i = 1; i < YL_SLOTS; i++) if (yl->unix[i] < yl->unix[yl->slot]) yl->slot = i;    // en eskisinin yerine
  yl->unix[yl->slot] = 0;
  yl->tried = true;
  yl->tryMs = now;
  ylBusy = true;
  ltngJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// ---------- Radar katmanı ----------
static void ylBolt(LGFX_Sprite& cv, int x, int y, int col) {
  cv.drawLine(x + 2, y - 5, x - 2, y, col);
  cv.drawLine(x - 2, y, x + 2, y, col);
  cv.drawLine(x + 2, y, x - 2, y + 5, col);
}

// Küçük şimşek işaretleri; 12 x 12 piksellik her karede en çok bir tane. Sarı: son 15 dakika, yeşil: daha eski
static void ylDraw(LGFX_Sprite& cv) {
  if (!radarLtng) return;
  const bool show = ylHave();
  uint32_t last = 0;
  if (show) {
    const int CELL = 12, N = 480 / CELL;
    uint8_t used[(N * N + 7) / 8];
    memset(used, 0, sizeof(used));
    const float kx = R * X_CORR / rangeKm, ky = R * Y_CORR / rangeKm;
    for (int i = 0; i < YL_SLOTS; i++) if (ylFresh(i) && yl->unix[i] > last) last = yl->unix[i];
    for (int pass = 0; pass < 2; pass++) {
      for (int s = 0; s < YL_SLOTS; s++) {
        if (!ylFresh(s) || (yl->unix[s] + YL_NEW_S > last) != (pass == 0)) continue;
        for (int k = 0; k < YL_BYTES; k++) {
          if (yl->bits[s][k] == 0) continue;
          for (int bit = 0; bit < 8; bit++) {
            if (!(yl->bits[s][k] & (1 << bit))) continue;
            const int p = k * 8 + bit;
            float x, y;
            ylPixelKm(yl->lat, p % YL_IMG, p / YL_IMG, x, y);
            if (x * x + y * y > rangeKm * rangeKm) continue;
            const int sx = CX + (int)lroundf(x * kx), sy = CY - (int)lroundf(y * ky);
            if (sx < 6 || sy < 6 || sx > 473 || sy > 473) continue;
            const int c = sy / CELL * N + sx / CELL;
            if (used[c >> 3] & (1 << (c & 7))) continue;
            used[c >> 3] |= (uint8_t)(1 << (c & 7));
            ylBolt(cv, sx, sy, pass == 0 ? C_YELLOW : C_GREEN);
          }
        }
      }
    }
  }
  char t[48];
  const time_t at = (time_t)last;
  struct tm tmv;
  if (last != 0 && localtime_r(&at, &tmv)) snprintf(t, sizeof(t), "%s %02d:%02d", tr("LIGHTNING"), tmv.tm_hour, tmv.tm_min);
  else snprintf(t, sizeof(t), "%s %s", tr("LIGHTNING"), !ylCovered() ? "N/A" : yl != nullptr && yl->http != 0 ? "---" : "...");
  cv.setTextSize(1);
  cv.setTextDatum(top_left);
  cv.setTextColor(C_YELLOW, C_BLACK);
  cv.drawString(t, 84, 465);                            // (RAIN yazısının sağında)
  if (last == 0 || !gmtime_r(&at, &tmv)) return;
  snprintf(t, sizeof(t), "Contains modified EUMETSAT data %d", tmv.tm_year + 1900);      // (zorunlu kaynak yazısı; çevrilmez)
  cv.setTextDatum(top_center);
  cv.setTextColor(C_GREEN, C_BLACK);
  cv.drawString(t, 268, 9);
}
