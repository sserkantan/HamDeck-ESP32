// =====================================================================================================
// MODÜL: SSTV (HAM RADIO > TOOLS > SSTV)                       alıcı 5.18, galeri ve gönderme 5.19, 5.20
// Alıcı (mikrofondan), galeri (FFat /sstv), gönderme (hoparlör ya da kablo) ve sekmeli ekranlar. Dördüncü sekme EVENTS: 64_sstv_etkinlik.ino
// Ana dosyadan ayrıldı (5.21); kod değişmedi. Ana dosyada kalanlar: SstvItem / SstvPart / SstvMode
// türleri, ses görevinin ve web panelinin kullandığı ortak değişkenler (dosyanın başında).
// =====================================================================================================

// ---------- SSTV alıcı (HAM TOOLS > SSTV) ----------
// Görüntünün başındaki VIS kodu modu söyler (1900 Hz öncü, 1200 Hz başlangıç biti, 7 veri biti + eşlik,
// 30 ms'lik bitler: 1100 Hz = 1, 1300 Hz = 0). Desteklenen modlar: Martin M1/M2, Scottie S1/S2/DX,
// Robot 36/72, PD 90/120/180. Her satırda eşzaman darbesi (1200 Hz) aranır ve satır başı / içi ölçeklenir;
// ayrıca elle mod seçimi, FORCE başlatma ve SL-/SL+ eğiklik ayarı yapılabilir. AUTO SLANT (5.76) açıksa resim
// bitince bütün satırların eşzamanından tek bir zaman eğrisi çıkarılır ve resim yeniden çizilir. Görüntüler FFat'ta
// /sstv/<id>.565 + /sstv/i.dat olarak saklanır; web panelinden BMP olarak indirilebilir.
static const char* const SSTV_SHORT[SSTV_MODES] = {"M1", "M2", "S1", "S2", "SDX", "R36", "R72", "P90", "P120", "P180"};
enum { SST_HUNT = 0, SST_VIS, SST_IMAGE, SST_DONE, SST_FIX };
const float  SSTV_FS = 16000.0f;
const int    SRX_LX = 6, SRX_RX = 408, SRX_RW = 66;
const int    SRX_MODE_Y = 92, SRX_MODE_H = 64, SRX_FORCE_Y = 170, SRX_FORCE_H = 64;
const int    SRX_SLP_Y = 92, SRX_SLM_Y = 186, SRX_SL_H = 56, SRX_AS_Y = 250, SRX_AS_H = 64;
static uint16_t* sstvImg = nullptr;                     // PSRAM, 320 x 256 RGB565
static uint8_t*  sstvRowBuf = nullptr;                  // satır ara belleği: 4 kanal, ardından Robot'un son R-Y ve B-Y satırı (6 x 320)
static int      sstvState = SST_HUNT, sstvMode = -1, sstvLine = 0, sstvRows = 0, sstvDrawn = 0, sstvLastVis = -1;
static int      sstvRxModeSel = -1;                     // -1: AUTO (VIS), 0..9: elle seçili mod
static int      sstvSlantSteps = 0;                     // elle eğiklik ayarı: adım başına %0,2 (-15..+15 = +-3,0%)
static uint32_t sstvPos = 0, sstvBlockStart = 0, sstvVisStart = 0;
static double   sstvLineStart = 0, sstvPeriod = 0;      // örnek
static uint8_t  sstvBlk[40];                            // son 40 bölümün (10 ms) ortalama frekansı / 10 (0: ses yok)
static int      sstvBlkN = 0;
static uint32_t sstvBlkSum = 0, sstvBlkCnt = 0;
static int      sstvSyncHit = 0, sstvSyncMiss = 0, sstvQuiet = 0, sstvMissRun = 0;
static bool     sstvSaved = false, sstvDirty = false;
static uint32_t sstvMeterMs = 0, sstvDoneMs = 0;
static char     sstvNote[48] = "";
// AUTO SLANT: resmin frekans kaydı (PSRAM, örnek başına 1 bayt) resim başlarken ayrılır, bitince bırakılır
static bool     sstvAuto = true;                        // NVS "ssas"
static uint8_t* sstvRec = nullptr;                      // PSRAM; arkasında satır başına iki float (eşzaman yeri)
static float*   sstvSyncAt = nullptr;                   // canlı ölçüm, sstvRecBase'e göre örnek; bulunamadıysa -1
static float*   sstvFixY = nullptr;                     // kayıttan yeniden ölçüm
static uint32_t sstvRecBase = 0, sstvRecN = 0, sstvRecCap = 0;
static uint8_t  sstvRecShift = 0;                       // kayıtta 2^shift örnek bir bayttır
static bool     sstvRecRead = false;                    // sstvAt halkadan değil kayıttan okur
static float    sstvFixC[4], sstvFixLo = 0, sstvFixHi = 0;   // eğri: x = (satır - n/2) / (n/2), Lo..Hi dışında doğru
static int      sstvFixN = 0, sstvFixPpm = 0;
static int8_t   sstvFixRes = 0;                         // düğmedeki sonuç: 0 yok, 1 düzeltildi, -1 düzeltilemedi
static bool     sstvFixFull = false;                    // resim tam mı (yarıda kaldıysa yeniden aramaya dönülür)

static inline uint16_t sstvAt(uint32_t i) {
  if (sstvRecRead) {
    const uint32_t k = (i - sstvRecBase) >> sstvRecShift;
    const uint8_t v = k < sstvRecN ? sstvRec[k] : 0;
    return v ? (uint16_t)(1035 + 5 * v) : 0;
  }
  return sstvFreq[i & (SSTV_RING - 1)];
}
static inline uint32_t sstvMs(float ms) { return (uint32_t)lroundf(ms * SSTV_FS / 1000.0f); }

// Satır içi zaman ölçeği: sstvPeriod / nomPeriod, [0.97, 1.03] aralığına güvenli sınırlandırılır
static float sstvTimeScale(const SstvMode& m) {
  const double nom = m.lineMs * SSTV_FS / 1000.0;
  if (nom <= 0.0 || sstvPeriod <= 0.0) return 1.0f;
  float sc = (float)(sstvPeriod / nom);
  if (sc < 0.97f) sc = 0.97f;
  if (sc > 1.03f) sc = 1.03f;
  return sc;
}

// [a, b) aralığındaki sesli örneklerin ortalama frekansı (yoksa 0)
static float sstvAvg(double a, double b) {
  uint32_t i0 = (uint32_t)a, i1 = (uint32_t)b, sum = 0, cnt = 0;
  if (i1 <= i0) i1 = i0 + 1;
  for (uint32_t i = i0; i < i1; i++) { const uint16_t f = sstvAt(i); if (f) { sum += f; cnt++; } }
  return cnt ? (float)sum / cnt : 0.0f;
}

// Bir kanalı (tarama) 320 değere çevirir: 1500 Hz = 0, 2300 Hz = 255
// Bir pikselin frekansı: penceredeki örneklerin ortadaki yarısının ortalaması (gürültüdeki sıçramalar atılır)
static float sstvPixel(double a, double b) {
  uint16_t v[24];
  int n = 0;
  uint32_t i0 = (uint32_t)a, i1 = (uint32_t)b;
  if (i1 <= i0) i1 = i0 + 1;
  if (i1 - i0 < 3) { i0 = i0 > 0 ? i0 - 1 : 0; i1++; }  // (çok kısa piksel: komşulardan birer örnek)
  for (uint32_t i = i0; i < i1 && n < 24; i++) { const uint16_t f = sstvAt(i); if (f) v[n++] = f; }
  if (n == 0) return 0;
  for (int k = 1; k < n; k++) { const uint16_t x = v[k]; int j = k - 1; while (j >= 0 && v[j] > x) { v[j + 1] = v[j]; j--; } v[j + 1] = x; }
  const int lo = n / 4, hi = n - n / 4;
  uint32_t sum = 0;
  for (int k = lo; k < hi; k++) sum += v[k];
  return (float)sum / (hi - lo);
}

static void sstvScan(double t, float ms, uint8_t* out, float scale) {
  if (scale < 0.97f) scale = 0.97f;
  if (scale > 1.03f) scale = 1.03f;
  const double d = ms * (SSTV_FS / 1000.0) * (double)scale / SSTV_W;
  for (int x = 0; x < SSTV_W; x++) {
    const float f = sstvPixel(t + x * d, t + (x + 1) * d);
    const float v = f == 0 ? 0 : (f - 1500.0f) * (255.0f / 800.0f);
    out[x] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
  }
}

static inline uint16_t sstvRgb(int r, int g, int b) {
  r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; b = b < 0 ? 0 : b > 255 ? 255 : b;
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static void sstvYuvRow(int row, const uint8_t* y, const uint8_t* cr, const uint8_t* cb) {
  if (row < 0 || row >= SSTV_H) return;
  for (int x = 0; x < SSTV_W; x++) {
    const float Y = y[x], R = cr[x] - 128.0f, B = cb[x] - 128.0f;
    sstvImg[row * SSTV_W + x] = sstvRgb((int)(Y + 1.402f * R), (int)(Y - 0.344f * B - 0.714f * R), (int)(Y + 1.772f * B));
  }
  if (row + 1 > sstvRows) sstvRows = row + 1;
}

static void sstvRgbRow(int row, const uint8_t* r, const uint8_t* g, const uint8_t* b) {
  if (row < 0 || row >= SSTV_H) return;
  for (int x = 0; x < SSTV_W; x++) sstvImg[row * SSTV_W + x] = sstvRgb(r[x], g[x], b[x]);
  if (row + 1 > sstvRows) sstvRows = row + 1;
}

// Eşzaman darbesinin başını beklenen yerin çevresinde arar; bulamazsa -1
static double sstvFindSync(double expect, float syncMs) {
  const int L = (int)sstvMs(syncMs), win = (int)(sstvPeriod * 0.02) + (int)sstvMs(3);
  int best = -1, bestScore = 0;
  for (int o = -win; o <= win; o += 2) {
    const uint32_t j = (uint32_t)(expect + o);
    int in = 0, before = 0;
    for (int k = 0; k < L; k += 2) { const uint16_t f = sstvAt(j + k); if (f && f < 1350) in++; }
    for (int k = 2; k <= L / 2; k += 2) { const uint16_t f = sstvAt(j - k); if (f && f < 1350) before++; }
    const int score = in - before;
    if (score > bestScore) { bestScore = score; best = o; }
  }
  if (best < -win || bestScore < (L / 2) * 6 / 10) return -1;
  return expect + best;
}

// Satırı çizer: t satır başı (örnek), scale satır içi zaman ölçeği. Örnekler sstvAt'tan gelir (halka ya da kayıt)
static void sstvRenderLine(int line, double t, float scale) {
  const SstvMode& m = SSTV_MODE[sstvMode];
  const double ms = (SSTV_FS / 1000.0) * (double)scale;
  uint8_t* c0 = sstvRowBuf;
  uint8_t* c1 = sstvRowBuf + SSTV_W;
  uint8_t* c2 = sstvRowBuf + 2 * SSTV_W;
  uint8_t* c3 = sstvRowBuf + 3 * SSTV_W;
  uint8_t* const lastCr = sstvRowBuf + 4 * SSTV_W;
  uint8_t* const lastCb = sstvRowBuf + 5 * SSTV_W;
  switch (m.fam) {
    case SSTV_MARTIN: {                                 // eşzaman, ara, G, ara, B, ara, R, ara
      const double g = t + (m.syncMs + m.porchMs) * ms;
      sstvScan(g, m.scanMs, c1, scale);
      sstvScan(g + (m.scanMs + m.sepMs) * ms, m.scanMs, c2, scale);
      sstvScan(g + 2 * (m.scanMs + m.sepMs) * ms, m.scanMs, c0, scale);
      sstvRgbRow(line, c0, c1, c2);
      break;
    }
    case SSTV_SCOTTIE: {                                // ara, G, ara, B, eşzaman, ara, R
      sstvScan(t + m.sepMs * ms, m.scanMs, c1, scale);
      sstvScan(t + (2 * m.sepMs + m.scanMs) * ms, m.scanMs, c2, scale);
      sstvScan(t + (2 * m.sepMs + 2 * m.scanMs + m.syncMs + m.porchMs) * ms, m.scanMs, c0, scale);
      sstvRgbRow(line, c0, c1, c2);
      break;
    }
    case SSTV_ROBOT36: {                                // eşzaman, ara, Y, ayraç (1500: R-Y, 2300: B-Y), ara, renk
      const double y0 = t + (m.syncMs + m.porchMs) * ms, sep = y0 + m.scanMs * ms;
      sstvScan(y0, m.scanMs, c0, scale);
      const float sf = sstvAvg(sep + 0.5 * ms, sep + 4.0 * ms);
      const bool isCb = sf > 1900.0f || (sf == 0 && (line & 1));
      sstvScan(sep + (m.sepMs + 1.5) * ms, 44.0f, isCb ? lastCb : lastCr, scale);
      sstvYuvRow(line, c0, lastCr, lastCb);
      break;
    }
    case SSTV_ROBOT72: {                                // eşzaman, ara, Y, ayraç, ara, R-Y, ayraç, ara, B-Y
      const double y0 = t + (m.syncMs + m.porchMs) * ms;
      sstvScan(y0, m.scanMs, c0, scale);
      const double cr = y0 + (m.scanMs + 6.0) * ms;
      sstvScan(cr, 69.0f, c1, scale);
      sstvScan(cr + 75.0 * ms, 69.0f, c2, scale);
      sstvYuvRow(line, c0, c1, c2);
      break;
    }
    default: {                                          // PD: eşzaman, ara, Y1, R-Y, B-Y, Y2 (iki satır)
      const double y0 = t + (m.syncMs + m.porchMs) * ms, sc = m.scanMs * ms;
      sstvScan(y0, m.scanMs, c0, scale);
      sstvScan(y0 + sc, m.scanMs, c1, scale);
      sstvScan(y0 + 2 * sc, m.scanMs, c2, scale);
      sstvScan(y0 + 3 * sc, m.scanMs, c3, scale);
      if (m.outH == 2 * m.lines) {                      // PD 90: 320 x 256, iki satır
        sstvYuvRow(2 * line, c0, c1, c2);
        sstvYuvRow(2 * line + 1, c3, c1, c2);
      } else {                                          // PD 120/180: 640 x 496 -> 320 x 248 (iki satırın ortalaması)
        for (int x = 0; x < SSTV_W; x++) c0[x] = (uint8_t)((c0[x] + c3[x] + 1) / 2);
        sstvYuvRow(line, c0, c1, c2);
      }
      break;
    }
  }
  sstvDirty = true;
}

// Bir satırın (PD'de satır çiftinin) canlı çözülmesi: eşzamanı izle, satırı çiz (Scottie syncOff ölçeklenir)
static void sstvDecodeLine() {
  const SstvMode& m = SSTV_MODE[sstvMode];
  const double nom = m.lineMs * SSTV_FS / 1000.0;
  const float scalePre = sstvTimeScale(m);
  double syncOff = 0;
  if (m.fam == SSTV_SCOTTIE) syncOff = (3.0 + 2.0 * m.scanMs) * (SSTV_FS / 1000.0) * (double)scalePre;
  const double exp = sstvLineStart + syncOff;
  const double got = sstvFindSync(exp, m.syncMs);
  if (got >= 0) {                                       // satır başını yaklaştır, satır süresini yavaşça uydur
    const double err = got - exp;
    sstvLineStart += err * 0.7;
    sstvPeriod += err * 0.04;
    if (sstvPeriod > nom * 1.03) sstvPeriod = nom * 1.03;
    if (sstvPeriod < nom * 0.97) sstvPeriod = nom * 0.97;
    sstvSyncHit++;
    sstvMissRun = 0;
    if (sstvRec) sstvSyncAt[sstvLine] = (float)(exp + err - (double)sstvRecBase);
  } else {
    sstvSyncMiss++;
    sstvMissRun++;
    if (sstvRec) sstvSyncAt[sstvLine] = -1;
  }
  sstvRenderLine(sstvLine, sstvLineStart, sstvTimeScale(m));
  sstvLineStart += sstvPeriod;
  sstvLine++;
}

static void sstvRxSave();
static void sstvImageClose();
static void drawSstvRows();
static void drawSstvRxControls();
static void drawSstvStatus();

// ---------- AUTO SLANT (5.76) ----------
// Canlı çözücü her satırı kendi eşzamanına göre yerleştirir: gürültüde satırlar birbirine göre titrer. Burada resim bitince
// bütün eşzamanlardan tek bir düzgün eğri geçirilir. Eğrinin doğru kısmı iki tarafın saat farkı, kıvrımı ise uydunun değişen
// uzaklığıdır (Doppler). Aykırı ölçümler atılır; eğri güvenilir değilse canlı çözülen resim olduğu gibi kalır.
static void sstvRecFree() {
  sstvRecRead = false;
  if (sstvRec) free(sstvRec);
  sstvRec = nullptr;
  sstvSyncAt = nullptr;
}

// Resim başlarken (sstvMode, sstvLineStart, sstvPeriod dolu)
static void sstvRecBegin() {
  sstvRecFree();
  sstvFixRes = 0;
  if (!sstvAuto) return;
  const SstvMode& m = SSTV_MODE[sstvMode];
  const uint32_t len = (uint32_t)(m.lines * m.lineMs * (SSTV_FS / 1000.0f) * 1.03f) + 8000;
  // Bellek yettiği kadar ince: 16 kHz, 8 kHz, 4 kHz. Geriye en az 1 MB PSRAM kalmalı
  for (sstvRecShift = 0; sstvRecShift < 3; sstvRecShift++) {
    sstvRecCap = ((len >> sstvRecShift) + 4) & ~3UL;
    const size_t need = sstvRecCap + 2 * sizeof(float) * m.lines;
    if (sstvRecCap > 2300000UL || heap_caps_get_free_size(MALLOC_CAP_SPIRAM) < need + 1024 * 1024) continue;
    sstvRec = (uint8_t*)ps_malloc(need);
    if (sstvRec) break;
  }
  if (sstvRec == nullptr) {
    Serial.printf("SSTV: otomatik egim icin PSRAM yetmedi (bos %u kB)\n", (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
    return;
  }
  sstvSyncAt = (float*)(sstvRec + sstvRecCap);
  sstvFixY = sstvSyncAt + m.lines;
  sstvRecN = 0;
  sstvRecBase = (uint32_t)sstvLineStart - 2000;          // arama payı; bu örnekler halkada durur
}

// Halkadaki yeni örnekleri kayda ekler: 1040..2310 Hz -> 1..255, 0 ses yok
static void sstvRecPut(uint32_t upto) {
  if (sstvRec == nullptr) return;
  const uint32_t step = 1UL << sstvRecShift;
  uint32_t i = sstvRecBase + (sstvRecN << sstvRecShift);
  while ((int32_t)(upto - i) >= (int32_t)step && sstvRecN < sstvRecCap) {
    uint32_t sum = 0, cnt = 0;
    for (uint32_t k = 0; k < step; k++) { const uint16_t f = sstvFreq[(i + k) & (SSTV_RING - 1)]; if (f) { sum += f; cnt++; } }
    int v = 0;
    if (cnt) { v = ((int)(sum / cnt) - 1033) / 5; v = v < 1 ? 1 : v > 255 ? 255 : v; }
    sstvRec[sstvRecN++] = (uint8_t)v;
    i += step;
  }
}

static float sstvFixAt(float line) {
  const float h = sstvFixN * 0.5f, x = (line - h) / h, c = x < sstvFixLo ? sstvFixLo : x > sstvFixHi ? sstvFixHi : x;
  const float* a = sstvFixC;
  return a[0] + c * (a[1] + c * (a[2] + c * a[3])) + (x - c) * (a[1] + c * (2 * a[2] + c * 3 * a[3]));
}

// Beklenen yerin (kayda göre) +-4 ms çevresinde eşzaman darbesini kayıttan ölçer; yoksa -1
static float sstvFixMeasure(float expect, float syncMs) {
  const int step = 1 << sstvRecShift, L = (int)sstvMs(syncMs) / step, G = L / 2, W = (int)sstvMs(4.0f) / step;
  const int n = 2 * W + 1 + L + 2 * G;
  int16_t* const g = (int16_t*)sstvRowBuf;               // 960 öğe; en uzunu PD 90: 449
  if (n > 3 * SSTV_W || expect < (W + G + 1) * step) return -1;
  const int i0 = (int)(expect / step) - W - G;
  for (int k = 0; k < n; k++) {
    const uint16_t f = sstvAt(sstvRecBase + (uint32_t)((i0 + k) * step));
    const int d = f ? 1350 - (int)f : 0;
    g[k] = (int16_t)(d > 25 ? 25 : d < -25 ? -25 : d);   // dar sınır: gürültüde ölçüm resmin parlaklığına göre kaymaz
  }
  int in = 0, out = 0, best = -1000000, bo = -1, pre = 0, post = 0, last = 0;
  for (int k = 0; k < G; k++) out += g[k] + g[G + L + k];
  for (int k = 0; k < L; k++) in += g[G + k];
  for (int o = 0; o <= 2 * W; o++) {
    const int s = in - out;
    if (s > best) { best = s; bo = o; pre = last; post = s; }
    else if (o == bo + 1) post = s;
    last = s;
    if (o == 2 * W) break;
    in += g[o + G + L] - g[o + G];
    out += g[o + G] - g[o] + g[o + 2 * G + L] - g[o + G + L];
  }
  if (bo <= 0 || bo >= 2 * W || best < 18 * L) return -1;
  const int den = 2 * best - pre - post;
  const float frac = den > 0 ? 0.5f * (post - pre) / den : 0.0f;
  return (i0 + G + bo + frac) * step;
}

static int sstvFixCmp(const void* a, const void* b) {
  const float d = *(const float*)a - *(const float*)b;
  return d < 0 ? -1 : d > 0 ? 1 : 0;
}

// tol'dan yakın ölçümlere en küçük karelerle deg dereceli eğri; kullanılan satır sayısı, *rss: kalanların kareleri toplamı
static int sstvFixFit(int deg, float tol, float* rss) {
  double M[4][5] = {};
  const float h = sstvFixN * 0.5f;
  int used = 0;
  float lo = 1, hi = -1;
  for (int l = 0; l < sstvFixN; l++) {
    const float y = sstvFixY[l];
    if (y < 0 || fabsf(y - sstvFixAt(l)) > tol) continue;
    const double x = (l - h) / h, p[4] = {1, x, x * x, x * x * x};
    for (int r = 0; r <= deg; r++) { for (int c = 0; c <= deg; c++) M[r][c] += p[r] * p[c]; M[r][4] += p[r] * y; }
    if (x < lo) lo = x;
    if (x > hi) hi = x;
    used++;
  }
  if (used < 12) return 0;
  for (int c = 0; c <= deg; c++) {
    int b = c;
    for (int r = c + 1; r <= deg; r++) if (fabs(M[r][c]) > fabs(M[b][c])) b = r;
    if (fabs(M[b][c]) < 1e-9) return 0;
    for (int k = 0; k < 5; k++) { const double t = M[c][k]; M[c][k] = M[b][k]; M[b][k] = t; }
    for (int r = 0; r <= deg; r++) {
      if (r == c) continue;
      const double q = M[r][c] / M[c][c];
      for (int k = 0; k < 5; k++) M[r][k] -= q * M[c][k];
    }
  }
  float next[4] = {};
  for (int c = 0; c <= deg; c++) next[c] = (float)(M[c][4] / M[c][c]);
  *rss = 0;
  for (int l = 0; l < sstvFixN; l++) {                   // kalanlar, aynı satırlarla
    const float y = sstvFixY[l];
    if (y < 0 || fabsf(y - sstvFixAt(l)) > tol) continue;
    const float x = (l - h) / h, e = y - (next[0] + x * (next[1] + x * (next[2] + x * next[3])));
    *rss += e * e;
  }
  memcpy(sstvFixC, next, sizeof(next));
  sstvFixLo = lo;
  sstvFixHi = hi;
  return used;
}

// Resim bitti: eğriyi çıkarır; olmazsa false
static bool sstvFixPlan() {
  const SstvMode& m = SSTV_MODE[sstvMode];
  const float nom = m.lineMs * (SSTV_FS / 1000.0f);
  const int n = sstvLine, half = n / 2;
  if (n < 24) return false;
  float* const v = (float*)sstvRowBuf;                   // 480 öğe
  sstvFixN = n;
  // Kaba doğru: yarım resim arayla satır çiftlerinin eğimlerinin ortancası, sonra başlangıçların ortancası
  int k = 0;
  for (int l = 0; l + half < n; l++) if (sstvSyncAt[l] >= 0 && sstvSyncAt[l + half] >= 0) v[k++] = (sstvSyncAt[l + half] - sstvSyncAt[l]) / half;
  if (k < 8) return false;
  qsort(v, k, sizeof(float), sstvFixCmp);
  const float slope = v[k / 2];
  k = 0;
  for (int l = 0; l < n; l++) if (sstvSyncAt[l] >= 0) v[k++] = sstvSyncAt[l] - slope * l;
  qsort(v, k, sizeof(float), sstvFixCmp);
  const float h = n * 0.5f;
  sstvFixC[0] = v[k / 2] + slope * h;
  sstvFixC[1] = slope * h;
  sstvFixC[2] = sstvFixC[3] = 0;
  sstvFixLo = -1;
  sstvFixHi = 1;
  // Kayıttan yeniden ve daha ince ölçüm
  sstvRecRead = true;
  for (int l = 0; l < n; l++) sstvFixY[l] = sstvFixMeasure(sstvFixAt(l), m.syncMs);
  sstvRecRead = false;
  const float one = sstvMs(1.0f);
  float rss = 0;
  int used = 0;
  for (int it = 0; it < 4; it++) used = sstvFixFit(1, it < 2 ? 2 * one : one, &rss);
  if (used == 0) return false;
  // Kıvrım: yalnızca ölçümler bunu açıkça gösteriyorsa (Bayes bilgi ölçütü)
  if (used >= 48 && used * 10 >= n * 6) {
    float keep[6] = {sstvFixC[0], sstvFixC[1], sstvFixC[2], sstvFixC[3], sstvFixLo, sstvFixHi};
    float bic = used * logf(rss / used + 0.01f) + 2 * logf((float)used);
    for (int deg = 2; deg <= 3; deg++) {
      float r2 = 0;
      int u2 = 0;
      for (int it = 0; it < 3; it++) u2 = sstvFixFit(deg, one, &r2);
      const float b2 = u2 ? u2 * logf(r2 / u2 + 0.01f) + (deg + 1) * logf((float)u2) : 1e9f;
      if (u2 * 100 >= used * 97 && b2 < bic - 6) { bic = b2; used = u2; rss = r2; memcpy(keep, sstvFixC, sizeof(sstvFixC)); keep[4] = sstvFixLo; keep[5] = sstvFixHi; }
      else { memcpy(sstvFixC, keep, sizeof(sstvFixC)); sstvFixLo = keep[4]; sstvFixHi = keep[5]; }
    }
  }
  const float per = (sstvFixAt(n - 1) - sstvFixAt(0)) / (n - 1);
  sstvFixPpm = (int)lroundf((per / nom - 1.0f) * 1e6f);
  Serial.printf("SSTV: otomatik egim %+d ppm, %d / %d satir, sapma %.1f ornek, kivrim %.1f ornek\n", sstvFixPpm, used, n, sqrtf(rss / used), fabsf(sstvFixC[2]) + fabsf(sstvFixC[3]));
  if (used * 100 < n * 45 || per < nom * 0.97f || per > nom * 1.03f) return false;
  // Ses arada kesildiyse (örnek kaybı) resim iki ayrı doğrudur, tek eğri bir bölümünü kaydırır: canlı izleme bir bölümde
  // eğriden hep aynı yana ayrılmışsa düzeltme yapılmaz
  for (int s = 0; s < 8; s++) {
    k = 0;
    for (int l = n * s / 8; l < n * (s + 1) / 8; l++) if (sstvSyncAt[l] >= 0) v[k++] = sstvSyncAt[l] - sstvFixAt(l);
    if (k * 16 < n) continue;                            // bölümün yarısından azı ölçülmüş
    qsort(v, k, sizeof(float), sstvFixCmp);
    if (fabsf(v[k / 2]) > 0.5f * one) { Serial.printf("SSTV: ses kesintisi olabilir (bolum %d, %.1f ornek), egim duzeltilmedi\n", s + 1, v[k / 2]); return false; }
  }
  return true;
}

// Düzeltilen resmi satır satır yeniden çizer; sstvFixN'e varınca bitirir
static void sstvFixStep(int lines) {
  const SstvMode& m = SSTV_MODE[sstvMode];
  const float nom = m.lineMs * (SSTV_FS / 1000.0f);
  sstvRecRead = true;
  for (; lines > 0 && sstvLine < sstvFixN; lines--) {
    const float at = sstvFixAt(sstvLine), sc = (sstvFixAt(sstvLine + 0.5f) - sstvFixAt(sstvLine - 0.5f)) / nom;
    double t = (double)sstvRecBase + at;
    if (m.fam == SSTV_SCOTTIE) t -= (3.0 + 2.0 * m.scanMs) * (SSTV_FS / 1000.0) * sc;
    sstvRenderLine(sstvLine++, t, sc);
  }
  sstvRecRead = false;
  if (sstvLine >= sstvFixN) sstvImageClose();
}

static void sstvImageClose() {
  sstvRecFree();
  sstvState = sstvFixFull ? SST_DONE : SST_HUNT;
  sstvDoneMs = millis();
  drawSstvRows();
  sstvRxSave();
  drawSstvRxControls();
  drawSstvStatus();
}

// Resim bitti ya da yarıda kaldı
static void sstvImageEnd(bool full) {
  sstvFixFull = full;
  if (sstvRec) {
    if (sstvFixPlan()) {
      sstvFixRes = 1;
      sstvState = SST_FIX;
      sstvLine = 0;
      sstvDrawn = 0;
      memset(sstvRowBuf + 4 * SSTV_W, 128, 2 * SSTV_W);
      drawSstvRxControls();
      drawSstvStatus();
      return;
    }
    sstvFixRes = -1;
  }
  sstvImageClose();
}

// Sayfadan çıkılıyor ya da yeni resim başlıyor: düzeltme sürüyorsa kalanı hemen bitirilir (resim kaydedilir)
static void sstvFixFinish() {
  if (sstvState == SST_FIX) sstvFixStep(SSTV_H);
  sstvRecFree();
}

static void sstvStartImage(int mode, uint32_t t0, bool forced) {
  if (mode < 0 || mode >= SSTV_MODES || sstvImg == nullptr) return;
  sstvFixFinish();
  const SstvMode& m = SSTV_MODE[mode];
  sstvMode = mode;
  sstvLine = 0;
  sstvRows = 0;
  sstvDrawn = 0;
  sstvSyncHit = sstvSyncMiss = 0;
  sstvQuiet = sstvMissRun = 0;
  sstvSaved = false;
  sstvPeriod = (m.lineMs * SSTV_FS / 1000.0) * (1.0 + sstvSlantSteps * 0.002);
  sstvLineStart = (double)t0 + (!forced && m.fam == SSTV_SCOTTIE ? (double)sstvMs(9.0f) : 0.0);
  memset(sstvRowBuf + 4 * SSTV_W, 128, 2 * SSTV_W);
  sstvRecBegin();
  memset(sstvImg, 0, sizeof(uint16_t) * SSTV_W * SSTV_H);
  sstvState = SST_IMAGE;
  snprintf(sstvNote, sizeof(sstvNote), forced ? tr("%s (forced)") : "%s", m.name);
  if (screen == SCR_HAM_SSTV) lcd.fillRect(SSTV_X, SSTV_Y, SSTV_W, SSTV_H, TFT_BLACK);
  Serial.printf("SSTV: %s basladi (%s, slant %+.1f%%)\n", m.name, forced ? "zorla" : "VIS", sstvSlantSteps * 0.2f);
}

// VIS: başlangıç bitinin başı s0; 10 bit x 30 ms
static void sstvReadVis(uint32_t s0) {
  const float ms = SSTV_FS / 1000.0f;
  const float start = sstvAvg(s0 + 5 * ms, s0 + 25 * ms), stop = sstvAvg(s0 + 275 * ms, s0 + 295 * ms);
  int code = 0, ones = 0;
  bool ok = start > 1120 && start < 1280 && stop > 1120 && stop < 1280;
  for (int b = 0; b < 8 && ok; b++) {
    const float f = sstvAvg(s0 + (30 * (b + 1) + 7) * ms, s0 + (30 * (b + 1) + 23) * ms);
    if (f < 1040 || f > 1360) { ok = false; break; }
    const int bit = f < 1200 ? 1 : 0;
    if (b < 7) code |= bit << b;
    ones += bit;
  }
  if (!ok) { sstvState = SST_HUNT; return; }
  if (ones & 1) {
    if (sstvRxModeSel >= 0) { sstvStartImage(sstvRxModeSel, s0 + sstvMs(300)); drawSstvStatus(); return; }
    snprintf(sstvNote, sizeof(sstvNote), tr("VIS parity error"));
    sstvState = SST_HUNT;
    drawSstvStatus();
    return;
  }
  sstvLastVis = code;
  if (sstvRxModeSel >= 0) { sstvStartImage(sstvRxModeSel, s0 + sstvMs(300)); drawSstvStatus(); return; }
  for (int i = 0; i < SSTV_MODES; i++) if (SSTV_MODE[i].vis == code) { sstvStartImage(i, s0 + sstvMs(300)); drawSstvStatus(); return; }
  snprintf(sstvNote, sizeof(sstvNote), tr("VIS %d: mode not supported"), code);
  Serial.printf("SSTV: VIS %d desteklenmiyor\n", code);
  sstvState = SST_HUNT;
  drawSstvStatus();
}

// VIS arama: 10 ms'lik bölümler; en az 200 ms 1900 Hz öncüden sonra 30 ms 1200 Hz gelince başlangıç biti
static void sstvHunt(uint32_t upto) {
  const uint32_t B = 160;
  while (sstvPos < upto) {
    const uint16_t f = sstvAt(sstvPos++);
    if (f) { sstvBlkSum += f; sstvBlkCnt++; }
    if (sstvPos - sstvBlockStart < B) continue;
    const uint8_t v = sstvBlkCnt > B * 7 / 10 ? (uint8_t)(sstvBlkSum / sstvBlkCnt / 10) : 0;
    memmove(sstvBlk, sstvBlk + 1, sizeof(sstvBlk) - 1);
    sstvBlk[sizeof(sstvBlk) - 1] = v;
    if (sstvBlkN < (int)sizeof(sstvBlk)) sstvBlkN++;
    sstvBlockStart = sstvPos;
    sstvBlkSum = sstvBlkCnt = 0;
    if (sstvBlkN < 30) continue;
    const int n = sizeof(sstvBlk);
    bool startBit = true;
    for (int k = n - 2; k < n; k++) if (sstvBlk[k] < 112 || sstvBlk[k] > 128) startBit = false;
    if (!startBit) continue;
    int lead = 0;
    for (int k = n - 26; k < n - 3; k++) if (sstvBlk[k] >= 184 && sstvBlk[k] <= 196) lead++;
    if (lead < 17) continue;
    // Kesin başlangıç: öncüden 1200 Hz'e geçiş (16 örneklik ortalama 1550'nin altına iner)
    const uint32_t approx = sstvBlockStart - 3 * B;
    uint32_t s0 = 0;
    for (uint32_t i = approx - 240; i < approx + 240; i += 2) {
      if (sstvAvg(i, i + 16) > 1700 && sstvAvg(i + 16, i + 32) < 1500) { s0 = i + 16; break; }
    }
    if (s0 == 0) continue;
    sstvVisStart = s0;
    sstvState = SST_VIS;
    memset(sstvBlk, 0, sizeof(sstvBlk));
    sstvBlkN = 0;
    return;
  }
}

static void drawSstvTabs(int active);

// Ana döngüden: halkadaki yeni örnekleri işler, biten satırları çizer
static void sstvService(uint32_t now) {
  if (screen != SCR_HAM_SSTV) { sstvOn = false; sstvFixFinish(); return; }
  if (sstvFreq == nullptr || sstvImg == nullptr || !micReady) return;
  const uint32_t head = sstvHead;
  const uint32_t ref = sstvState == SST_IMAGE ? (uint32_t)sstvLineStart : sstvState == SST_VIS ? sstvVisStart : sstvPos;
  if (head - ref > (uint32_t)(SSTV_RING - 32000) && (int32_t)(head - ref) > 0) {   // geride kaldı: baştan
    sstvPos = head;
    sstvBlockStart = head;
    if (sstvState == SST_IMAGE || sstvState == SST_VIS) { snprintf(sstvNote, sizeof(sstvNote), tr("too slow: picture lost")); sstvRecFree(); sstvState = SST_HUNT; drawSstvStatus(); }
  }
  if (sstvState == SST_HUNT || sstvState == SST_DONE) {
    const uint32_t lim = head - sstvPos > 16000 ? sstvPos + 16000 : head;
    sstvHunt(lim);
  }
  if (sstvState == SST_VIS && head > sstvVisStart + sstvMs(310)) sstvReadVis(sstvVisStart);
  if (sstvState == SST_IMAGE) sstvRecPut(head);
  if (sstvState == SST_FIX) sstvFixStep(4);
  int budget = 3;
  while (sstvState == SST_IMAGE && budget-- > 0) {
    const SstvMode& m = SSTV_MODE[sstvMode];
    if (sstvLine >= m.lines) {                          // bitti
      snprintf(sstvNote, sizeof(sstvNote), tr("%s done"), m.name);
      Serial.printf("SSTV: %s bitti, esz. %d / %d satir\n", m.name, sstvSyncHit, sstvSyncHit + sstvSyncMiss);
      sstvPos = (uint32_t)sstvLineStart;
      sstvBlockStart = sstvPos;
      drawSstvRows();
      sstvImageEnd(true);
      break;
    }
    if ((double)head < sstvLineStart + sstvPeriod * 1.05 + sstvMs(30)) break;
    const float q = sstvAvg(sstvLineStart, sstvLineStart + sstvPeriod);
    sstvQuiet = q == 0 ? sstvQuiet + 1 : 0;
    if (sstvQuiet * m.lineMs > 5000.0f || sstvMissRun * m.lineMs > 6000.0f) {   // 5 s ses yok ya da 6 s eşzaman yok: yarıda kaldı
      snprintf(sstvNote, sizeof(sstvNote), tr("%s: signal lost at line %d"), m.name, sstvLine);
      sstvPos = (uint32_t)sstvLineStart;
      sstvBlockStart = sstvPos;
      drawSstvRows();
      sstvImageEnd(false);
      break;
    }
    sstvDecodeLine();
  }
  if (sstvDirty) { sstvDirty = false; drawSstvRows(); }
  if (now - sstvMeterMs >= 200) { sstvMeterMs = now; drawSstvStatus(); }
}


static uint16_t* mt2_line = nullptr;   // 5.52: aşağıdaki işlevin line[SSTV_W] tamponu, PSRAM'de
static void drawSstvRows() {
  if (screen != SCR_HAM_SSTV || sstvImg == nullptr) return;
  uint16_t* const line = mt2_line;                         // ekran belleği baytları ters sırada ister (swap565)
  while (sstvDrawn < sstvRows) {
    const uint16_t* src = &sstvImg[sstvDrawn * SSTV_W];
    for (int x = 0; x < SSTV_W; x++) line[x] = (uint16_t)((src[x] >> 8) | (src[x] << 8));
    lcd.pushImage(SSTV_X, SSTV_Y + sstvDrawn, SSTV_W, 1, line);
    sstvDrawn++;
  }
}

static void drawSstvRxControls() {
  if (screen != SCR_HAM_SSTV) return;
  char buf[16];
  // Sol şerit: MODE (AUTO + 10 mod) ve FORCE başlatma düğmesi
  if (!uiDolgulu()) lcd.fillRect(SRX_LX, SRX_MODE_Y, SRX_RW, SRX_MODE_H, sstvRxModeSel >= 0 ? greenDark : (uint16_t)TFT_BLACK);
  uiKutu(SRX_LX, SRX_MODE_Y, SRX_RW, SRX_MODE_H, 0, greenBright);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, sstvRxModeSel >= 0 ? greenDark : (uint16_t)TFT_BLACK);
  lcd.drawString(tr("MODE"), SRX_LX + SRX_RW / 2, SRX_MODE_Y + 18);
  lcd.setTextSize(2);
  lcd.setTextColor(sstvRxModeSel >= 0 ? (uint16_t)TFT_YELLOW : greenBright, sstvRxModeSel >= 0 ? greenDark : (uint16_t)TFT_BLACK);
  lcd.drawString(sstvRxModeSel >= 0 ? SSTV_SHORT[sstvRxModeSel] : tr("AUTO"), SRX_LX + SRX_RW / 2, SRX_MODE_Y + 44);

  const bool forcedNow = sstvState == SST_IMAGE;
  if (!uiDolgulu()) lcd.fillRect(SRX_LX, SRX_FORCE_Y, SRX_RW, SRX_FORCE_H, forcedNow ? greenDark : (uint16_t)TFT_BLACK);
  uiKutu(SRX_LX, SRX_FORCE_Y, SRX_RW, SRX_FORCE_H, 0, greenBright);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, forcedNow ? greenDark : (uint16_t)TFT_BLACK);
  lcd.drawString(tr("FORCE"), SRX_LX + SRX_RW / 2, SRX_FORCE_Y + 22);
  lcd.setTextSize(1);
  lcd.setTextColor(green, forcedNow ? greenDark : (uint16_t)TFT_BLACK);
  lcd.drawString(tr("START"), SRX_LX + SRX_RW / 2, SRX_FORCE_Y + 46);

  // Sağ şerit: SL+ / eğiklik göstergesi / SL- (+-0.2% adımlarla)
  uiButton(SRX_RX, SRX_SLP_Y, SRX_RW, SRX_SL_H, tr("SL+"), false);
  lcd.fillRect(SRX_RX, SRX_SLP_Y + SRX_SL_H + 2, SRX_RW, 32, TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("SLANT"), SRX_RX + SRX_RW / 2, SRX_SLP_Y + SRX_SL_H + 10);
  snprintf(buf, sizeof(buf), "%+.1f%%", sstvSlantSteps * 0.2f);
  lcd.setTextColor(sstvSlantSteps != 0 ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
  lcd.drawString(buf, SRX_RX + SRX_RW / 2, SRX_SLP_Y + SRX_SL_H + 24);
  uiButton(SRX_RX, SRX_SLM_Y, SRX_RW, SRX_SL_H, tr("SL-"), false);
  // AUTO SLANT: açık / kapalı ve son resmin sonucu (saat farkı, milyonda bir)
  const uint16_t bg = sstvAuto ? greenDark : (uint16_t)TFT_BLACK;
  if (!uiDolgulu()) lcd.fillRect(SRX_RX, SRX_AS_Y, SRX_RW, SRX_AS_H, bg);
  uiKutu(SRX_RX, SRX_AS_Y, SRX_RW, SRX_AS_H, 0, greenBright);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, bg);
  lcd.drawString(tr("AUTO SLANT"), SRX_RX + SRX_RW / 2, SRX_AS_Y + 12);
  if (sstvState == SST_FIX)  snprintf(buf, sizeof(buf), "...");
  else if (sstvFixRes > 0)   snprintf(buf, sizeof(buf), "%+d ppm", sstvFixPpm);
  else if (sstvFixRes < 0)   snprintf(buf, sizeof(buf), "%s", tr("NO FIX"));
  else                       buf[0] = 0;
  lcd.setTextColor(sstvFixRes < 0 && sstvState != SST_FIX ? (uint16_t)TFT_YELLOW : green, bg);
  if (sstvAuto) lcd.drawString(buf, SRX_RX + SRX_RW / 2, SRX_AS_Y + 53);
  lcd.setTextSize(strlen(tr(sstvAuto ? "ON" : "OFF")) > 5 ? 1 : 2);
  lcd.setTextColor(greenBright, bg);
  lcd.drawString(sstvAuto ? tr("ON") : tr("OFF"), SRX_RX + SRX_RW / 2, SRX_AS_Y + 33);
}

static void drawSstvStatus() {
  if (screen != SCR_HAM_SSTV) return;
  char buf[64];
  lcd.fillRect(15, 346, 450, 50, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  if (!micReady)                    { lcd.setTextColor(uiRgb(255, 90, 90), TFT_BLACK); snprintf(buf, sizeof(buf), "%s", micStatus); }
  else if (sstvState == SST_IMAGE)  { lcd.setTextColor(TFT_YELLOW, TFT_BLACK); snprintf(buf, sizeof(buf), tr("%s  line %d / %d"), SSTV_MODE[sstvMode].name, sstvLine, SSTV_MODE[sstvMode].lines); }
  else if (sstvState == SST_FIX)    { lcd.setTextColor(TFT_YELLOW, TFT_BLACK); snprintf(buf, sizeof(buf), tr("STRAIGHTENING THE PICTURE")); }
  else if (sstvState == SST_VIS)    { lcd.setTextColor(TFT_YELLOW, TFT_BLACK); snprintf(buf, sizeof(buf), tr("VIS CODE...")); }
  else if (sstvNote[0])             { lcd.setTextColor(greenBright, TFT_BLACK); snprintf(buf, sizeof(buf), tr("%s - listening"), sstvNote); }
  else if (sstvRxModeSel >= 0)      { lcd.setTextColor(greenBright, TFT_BLACK); snprintf(buf, sizeof(buf), tr("MODE: %s (VIS or FORCE)"), SSTV_MODE[sstvRxModeSel].name); }
  else                              { lcd.setTextColor(greenBright, TFT_BLACK); snprintf(buf, sizeof(buf), tr("LISTENING FOR A PICTURE")); }
  lcd.drawString(buf, 240, 350);
  // Frekans göstergesi: 1100 ... 2300 Hz; işaretler 1200 (eşzaman), 1500 (siyah), 1900 (öncü), 2300 (beyaz)
  const int x0 = 60, w = 360, y = 378;
  lcd.drawRect(x0 - 1, y - 1, w + 2, 12, greenDim);
  const int marks[4] = {1200, 1500, 1900, 2300};
  for (int k = 0; k < 4; k++) lcd.drawFastVLine(x0 + (marks[k] - 1100) * w / 1200, y - 3, 16, greenDark);
  const uint16_t hz = sstvNowHz;
  if (hz) {
    const int px = x0 + ((int)hz - 1100) * w / 1200;
    lcd.fillRect(px < x0 ? x0 : px > x0 + w - 4 ? x0 + w - 4 : px - 2, y, 4, 10, TFT_YELLOW);
  }
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.setTextDatum(middle_right);
  lcd.drawString(hz ? "1100" : tr("no tone"), x0 - 4, y + 5);
  lcd.setTextDatum(middle_left);
  lcd.drawString("2300", x0 + w + 4, y + 5);
}

static void drawHamSstv() {
  static bool loaded = false;
  if (!loaded) {
    Preferences prefs;
    loaded = true;
    prefs.begin("airradar", true);
    micGainIdx = prefs.getUChar("mgain", 2) % MIC_GAINS;
    sstvAuto = prefs.getUChar("ssas", 1) != 0;
    prefs.end();
  }
  uiTitle(tr("SSTV"));
  drawSstvTabs(0);
  if (sstvFreq == nullptr) sstvFreq = (uint16_t*)ps_malloc(sizeof(uint16_t) * SSTV_RING);
  if (sstvImg == nullptr) { sstvImg = (uint16_t*)ps_malloc(sizeof(uint16_t) * SSTV_W * SSTV_H); if (sstvImg) memset(sstvImg, 0, sizeof(uint16_t) * SSTV_W * SSTV_H); }
  if (sstvRowBuf == nullptr) sstvRowBuf = (uint8_t*)ps_malloc(6 * SSTV_W);
  if (sstvFreq && sstvImg && sstvRowBuf && micInit() && !sstvOn) {
    sstvPos = sstvBlockStart = sstvHead;
    sstvBlkN = 0;
    sstvBlkSum = sstvBlkCnt = 0;
    if (sstvState != SST_DONE) sstvState = SST_HUNT;
    sstvOn = true;
    micStart();
  }
  lcd.drawRect(SSTV_X - 1, SSTV_Y - 1, SSTV_W + 2, SSTV_H + 2, greenDim);
  sstvDrawn = 0;
  drawSstvRows();
  drawSstvRxControls();
  drawSstvStatus();
  char b[16];
  snprintf(b, sizeof(b), tr("GAIN %u dB"), (unsigned)MIC_GAIN_DB[micGainIdx]);
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, b, false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, tr("RESTART"), false);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
}

static int sstvTabAt(int x, int y);
static void sstvGoTab(int t);
static void sstvTap(int x, int y) {
  const int t = sstvTabAt(x, y);
  if (t >= 0) { sstvGoTab(t); return; }
  if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) { sstvOn = false; micStop(); showScreen(SCR_HAM_TOOLS); return; }
  if (inRect(x, y, SRX_LX, SRX_MODE_Y, SRX_RW, SRX_MODE_H)) {
    sstvRxModeSel++;
    if (sstvRxModeSel >= SSTV_MODES) sstvRxModeSel = -1;
    drawSstvRxControls();
    drawSstvStatus();
    return;
  }
  if (inRect(x, y, SRX_LX, SRX_FORCE_Y, SRX_RW, SRX_FORCE_H)) {
    if (sstvFreq && sstvImg && sstvRowBuf && micReady) {
      const int target = sstvRxModeSel >= 0 ? sstvRxModeSel : (sstvMode >= 0 ? sstvMode : 5);
      sstvStartImage(target, sstvHead, true);
      drawSstvRxControls();
      drawSstvStatus();
    }
    return;
  }
  if (inRect(x, y, SRX_RX, SRX_SLP_Y, SRX_RW, SRX_SL_H)) {
    if (sstvSlantSteps < 15) {
      sstvSlantSteps++;
      if (sstvState == SST_IMAGE && sstvMode >= 0) {
        const double nom = SSTV_MODE[sstvMode].lineMs * SSTV_FS / 1000.0;
        sstvPeriod += nom * 0.002;
        if (sstvPeriod > nom * 1.03) sstvPeriod = nom * 1.03;
      }
      drawSstvRxControls();
    }
    return;
  }
  if (inRect(x, y, SRX_RX, SRX_SLM_Y, SRX_RW, SRX_SL_H)) {
    if (sstvSlantSteps > -15) {
      sstvSlantSteps--;
      if (sstvState == SST_IMAGE && sstvMode >= 0) {
        const double nom = SSTV_MODE[sstvMode].lineMs * SSTV_FS / 1000.0;
        sstvPeriod -= nom * 0.002;
        if (sstvPeriod < nom * 0.97) sstvPeriod = nom * 0.97;
      }
      drawSstvRxControls();
    }
    return;
  }
  if (inRect(x, y, SRX_RX, SRX_SLP_Y + SRX_SL_H + 2, SRX_RW, 32)) {
    if (sstvSlantSteps != 0) {
      sstvSlantSteps = 0;
      if (sstvState == SST_IMAGE && sstvMode >= 0) sstvPeriod = SSTV_MODE[sstvMode].lineMs * SSTV_FS / 1000.0;
      drawSstvRxControls();
    }
    return;
  }
  if (inRect(x, y, SRX_RX, SRX_AS_Y, SRX_RW, SRX_AS_H)) {       // gelen resmin ortasında açılırsa sonraki resimde başlar
    sstvAuto = !sstvAuto;
    if (!sstvAuto && sstvState != SST_FIX) sstvRecFree();
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putUChar("ssas", sstvAuto ? 1 : 0);
    prefs.end();
    drawSstvRxControls();
    return;
  }
  if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {         // yarıdakini bırak, yeni görüntü bekle
    sstvFixFinish();
    if (sstvState == SST_IMAGE) Serial.printf("SSTV: %s yarida birakildi (satir %d)\n", SSTV_MODE[sstvMode].name, sstvLine);
    sstvState = SST_HUNT;
    sstvNote[0] = 0;
    sstvPos = sstvBlockStart = sstvHead;
    sstvBlkN = 0;
    if (sstvImg) memset(sstvImg, 0, sizeof(uint16_t) * SSTV_W * SSTV_H);
    sstvRows = 0;
    showScreen(SCR_HAM_SSTV);
    return;
  }
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) {
    micGainIdx = (uint8_t)((micGainIdx + 1) % MIC_GAINS);
    micSetGain();
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putUChar("mgain", micGainIdx);
    prefs.end();
    showScreen(SCR_HAM_SSTV);
  }
}


// ---------- SSTV galeri: alınan ve gönderilecek resimler (FFat, /sstv) ----------
// /sstv/i.dat dizin, /sstv/<id>.565 resim (320 x satır, RGB565), /sstv/<id>.th küçük resim (80 x 64).
// En çok 12 alınan (RX) ve 12 gönderilecek (yüklenen ya da kaydedilen) resim; dolunca o türün en eskisi silinir.
const uint32_t SSTV_GAL_MAGIC = 0x31475353UL;          // "SSG1" (eski biçim)
const uint32_t SSTV_GAL_CRC_MAGIC = 0x32475353UL;      // "SSG2" (CRC32'li biçim)
struct SstvGalHead { uint32_t magic; uint16_t count, itemSize; uint32_t nextId; };
static uint32_t sstvNextId = 1;
static bool     sstvGalLoaded = false;

static void sstvPath(char* out, size_t n, uint32_t id, const char* ext) { snprintf(out, n, "/sstv/%lu.%s", (unsigned long)id, ext); }

static void sstvGalLoad() {
  if (sstvGalLoaded) return;
  sstvItemN = 0;
  if (!meshFsReady()) return;
  FsLockGuard guard;
  if (!guard.locked) return;
  sstvGalLoaded = true;
  File f = FFat.open("/sstv/i.dat", "r");
  if (!f) return;
  SstvGalHead h;
  if (f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && h.itemSize == sizeof(SstvItem) && h.count <= SSTV_ITEMS) {
    if (h.magic == SSTV_GAL_CRC_MAGIC) {
      const size_t bodyBytes = sizeof(SstvItem) * h.count;
      uint32_t storedCrc = 0;
      if (f.read((uint8_t*)sstvItems, bodyBytes) == bodyBytes && f.read((uint8_t*)&storedCrc, sizeof(storedCrc)) == sizeof(storedCrc)) {
        uint32_t crc = hamCrc32Init();
        crc = hamCrc32Step(crc, &h, sizeof(h));
        crc = hamCrc32Step(crc, sstvItems, bodyBytes);
        if (hamCrc32Final(crc) == storedCrc) {
          sstvItemN = h.count;
          sstvNextId = h.nextId;
        }
      }
    } else if (h.magic == SSTV_GAL_MAGIC) {
      if (f.read((uint8_t*)sstvItems, sizeof(SstvItem) * h.count) == sizeof(SstvItem) * h.count) {
        sstvItemN = h.count;
        sstvNextId = h.nextId;
      }
    }
  }
  f.close();
  for (int i = 0; i < sstvItemN; i++) {
    sstvItems[i].note[sizeof(sstvItems[i].note) - 1] = 0;
    if (sstvItems[i].rows < 1 || sstvItems[i].rows > SSTV_H) sstvItems[i].rows = SSTV_H;
  }
}

static bool sstvGalSave() {
  if (!meshFsReady()) return false;
  FsLockGuard guard;
  if (!guard.locked) return false;
  FFat.mkdir("/sstv");
  SstvGalHead h = {SSTV_GAL_CRC_MAGIC, (uint16_t)sstvItemN, (uint16_t)sizeof(SstvItem), sstvNextId};
  const size_t bodyBytes = sizeof(SstvItem) * (size_t)sstvItemN;
  uint32_t crc = hamCrc32Init();
  crc = hamCrc32Step(crc, &h, sizeof(h));
  crc = hamCrc32Step(crc, sstvItems, bodyBytes);
  const uint32_t finalCrc = hamCrc32Final(crc);
  return fsAtomicWriteChunked(FFat, "/sstv/i.dat", [&](auto& f) -> bool {
    if (!storage_atomic_detail::writeAllExact(f, &h, sizeof(h))) return false;
    if (!storage_atomic_detail::writeAllExact(f, sstvItems, bodyBytes)) return false;
    return storage_atomic_detail::writeAllExact(f, &finalCrc, sizeof(finalCrc));
  });
}

static int sstvGalFind(uint32_t id) {
  for (int i = 0; i < sstvItemN; i++) if (sstvItems[i].id == id) return i;
  return -1;
}

static void sstvGalRemoveAt(int i) {
  {
    FsLockGuard guard;
    if (guard.locked) {
      char p[32];
      sstvPath(p, sizeof(p), sstvItems[i].id, "565"); FFat.remove(p);
      sstvPath(p, sizeof(p), sstvItems[i].id, "th");  FFat.remove(p);
    }
  }
  memmove(&sstvItems[i], &sstvItems[i + 1], sizeof(SstvItem) * (size_t)(sstvItemN - i - 1));
  sstvItemN--;
}

// Resmi (320 x rows, RGB565) galeriye ekler; yeni kaydın kimliği ya da 0.
// Önce yeni .565 ve .th dosyalarını yazar; yalnızca ikisi de başarıyla yazılırsa en eskiyi silip dizini kaydeder.
static uint32_t sstvGalAdd(uint8_t kind, int8_t mode, int rows, const char* note, const uint16_t* img) {
  sstvGalLoad();
  if (!meshFsReady() || img == nullptr || rows < 1) return 0;
  if (rows > SSTV_H) rows = SSTV_H;
  FsLockGuard guard;
  if (!guard.locked) return 0;
  FFat.mkdir("/sstv");
  const uint32_t id = sstvNextId;
  char p565[32], pth[32];
  sstvPath(p565, sizeof(p565), id, "565");
  const size_t bytes = sizeof(uint16_t) * SSTV_W * (size_t)rows;
  if (!fsAtomicWrite(FFat, p565, img, bytes)) {
    Serial.println("SSTV: galeriye yazilamadi (yer yok?)");
    return 0;
  }
  uint16_t* th = (uint16_t*)ps_malloc(sizeof(uint16_t) * SSTV_TW * SSTV_TH);
  if (!th) {
    FFat.remove(p565);
    Serial.println("SSTV: kucuk resim bellegi yok");
    return 0;
  }
  for (int y = 0; y < SSTV_TH; y++) {
    const int sy = y * rows / SSTV_TH;
    for (int x = 0; x < SSTV_TW; x++) th[y * SSTV_TW + x] = img[sy * SSTV_W + x * SSTV_W / SSTV_TW];
  }
  sstvPath(pth, sizeof(pth), id, "th");
  const bool thOk = fsAtomicWrite(FFat, pth, th, sizeof(uint16_t) * SSTV_TW * SSTV_TH);
  free(th);
  if (!thOk) {
    FFat.remove(p565);
    Serial.println("SSTV: kucuk resim yazilamadi (yer yok?)");
    return 0;
  }
  // 5.51.1: eski resmin dosyaları, yeni dizin başarıyla yazılmadan silinmez. Önce dizinin yeni hali bellekte kurulur ve
  // saklanır; saklanamazsa bellek eski haline döner, yeni dosyalar silinir, eski resim yerinde kalır.
  SstvItem* keep = (SstvItem*)ps_malloc(sizeof(SstvItem) * SSTV_ITEMS);
  if (!keep) {
    FFat.remove(p565); FFat.remove(pth);
    Serial.println("SSTV: dizin bellegi yok");
    return 0;
  }
  const int keepN = sstvItemN;
  const uint32_t keepNext = sstvNextId;
  memcpy(keep, sstvItems, sizeof(SstvItem) * (size_t)keepN);
  uint32_t drop[2] = {0, 0};                             // dizinden çıkan (dosyaları sonra silinecek) kimlikler
  int same = 0, oldest = -1;
  for (int i = 0; i < sstvItemN; i++) if (sstvItems[i].kind == kind) { same++; if (oldest < 0) oldest = i; }
  if (same >= SSTV_KEEP && oldest >= 0) { drop[0] = sstvItems[oldest].id; memmove(&sstvItems[oldest], &sstvItems[oldest + 1], sizeof(SstvItem) * (size_t)(sstvItemN - oldest - 1)); sstvItemN--; }
  if (sstvItemN >= SSTV_ITEMS) { drop[1] = sstvItems[0].id; memmove(&sstvItems[0], &sstvItems[1], sizeof(SstvItem) * (size_t)(sstvItemN - 1)); sstvItemN--; }
  sstvNextId = id + 1;
  SstvItem& it = sstvItems[sstvItemN++];
  memset(&it, 0, sizeof(it));
  it.id = id;
  it.unix = (uint32_t)time(nullptr);
  it.kind = kind;
  it.mode = mode;
  it.rows = (uint16_t)rows;
  snprintf(it.note, sizeof(it.note), "%s", note ? note : "");
  if (!sstvGalSave()) {                                  // dizin yazılamadı: hiçbir eski resim silinmedi
    memcpy(sstvItems, keep, sizeof(SstvItem) * (size_t)keepN);
    sstvItemN = keepN;
    sstvNextId = keepNext;
    free(keep);
    FFat.remove(p565); FFat.remove(pth);
    Serial.println("SSTV: galeri dizini yazilamadi, yeni resim saklanmadi (eski resimler yerinde)");
    return 0;
  }
  free(keep);
  for (int d = 0; d < 2; d++) {
    if (drop[d] == 0) continue;
    char p[32];
    sstvPath(p, sizeof(p), drop[d], "565"); FFat.remove(p);
    sstvPath(p, sizeof(p), drop[d], "th");  FFat.remove(p);
  }
  Serial.printf("SSTV galeri: %s #%lu (%d satir, %d resim)\n", kind == SSTV_K_RX ? "alinan" : "gonderilecek", (unsigned long)id, rows, sstvItemN);
  return id;
}

static bool sstvGalRead(uint32_t id, uint16_t* dst, int* outRows) {
  const int i = sstvGalFind(id);
  if (i < 0 || dst == nullptr || !meshFsReady()) return false;
  if (sstvItems[i].rows < 1 || sstvItems[i].rows > SSTV_H) return false;
  memset(dst, 0, sizeof(uint16_t) * SSTV_W * SSTV_H);
  FsLockGuard guard;
  if (!guard.locked) return false;
  char p[32];
  sstvPath(p, sizeof(p), id, "565");
  File f = FFat.open(p, "r");
  if (!f) return false;
  const size_t want = sizeof(uint16_t) * SSTV_W * (size_t)sstvItems[i].rows;
  const bool ok = f.read((uint8_t*)dst, want) == want;
  f.close();
  if (ok && outRows) *outRows = (int)sstvItems[i].rows;
  return ok;
}

static void sstvGalDelete(uint32_t id) {
  const int i = sstvGalFind(id);
  if (i < 0) return;
  FsLockGuard guard;
  if (!guard.locked) return;
  sstvGalRemoveAt(i);
  sstvGalSave();
}

// ---------- SSTV gönderme ----------
// Resim kartın ses çıkışından çalınır: VOX'u açmak için 0,8 s ton, VIS, sonra satırlar, isteğe bağlı CW ID.
// Çıkış: SPEAKER (hoparlör) ya da CABLE (düşük düzey, izolatör/zayıflatıcı gereklidir).
static const uint16_t SSTV_CABLE_AMP[5] = {250, 500, 1000, 2000, 4000};
static uint16_t* sstvTxImg = nullptr;                    // PSRAM: gönderilecek resim (yazı eklenmiş)
static int      sstvTxSrcRows = SSTV_H;                  // sstvTxImg içindeki gerçek satır sayısı (240 / 248 / 256)
static volatile int  sstvTxLineNow = 0;
static uint32_t sstvTxStartMs = 0;
static volatile int  sstvTxStage = 0;                    // 0: öncü/VIS, 1: resim, 2: kuyruk, 3: CW ID, 4: bitti
static int      sstvTxMode = 0, sstvTxPre = 0, sstvTxPreN = 0, sstvTxPartI = 0, sstvTxPartN = 0, sstvTxPx = 0, sstvTxLineI = 0;
static int      sstvTxCwPos = 0, sstvTxCwSym = 0;
static bool     sstvTxCwGap = false;
static float    sstvTxPreHz[24], sstvTxPreMs[24];
static SstvPart sstvTxParts[12];
static uint8_t* sstvTxCh = nullptr;                      // PSRAM: 4 kanal x 640
static double   sstvTxRemain = 0, sstvTxSegTotal = 0, sstvTxPhase = 0;
static float    sstvTxHz = 0, sstvTxAmp = 6000;

static void sstvTxPreAdd(float hz, float ms) { if (sstvTxPreN < 24) { sstvTxPreHz[sstvTxPreN] = hz; sstvTxPreMs[sstvTxPreN] = ms; sstvTxPreN++; } }
static void sstvTxPart(int i, uint16_t hz, uint8_t ch, uint16_t npx, float ms) { sstvTxParts[i].hz = hz; sstvTxParts[i].ch = ch; sstvTxParts[i].npx = npx; sstvTxParts[i].ms = ms; }

static void sstvTxYuv(int row, int x, uint8_t& Y, uint8_t& Cr, uint8_t& Cb) {
  const int maxR = sstvTxSrcRows > 0 && sstvTxSrcRows <= SSTV_H ? sstvTxSrcRows : SSTV_H;
  const int rr = row < 0 ? 0 : row >= maxR ? maxR - 1 : row;
  const int xx = x < 0 ? 0 : x >= SSTV_W ? SSTV_W - 1 : x;
  uint8_t r8, g8, b8;
  rgb565ToRgb888(sstvTxImg[rr * SSTV_W + xx], r8, g8, b8);
  const float r = (float)r8, g = (float)g8, b = (float)b8;
  const float y = 0.299f * r + 0.587f * g + 0.114f * b;
  const float cr = 128.0f + 0.713f * (r - y), cb = 128.0f + 0.564f * (b - y);
  Y  = (uint8_t)(y  < 0.0f ? 0 : y  > 255.0f ? 255 : lroundf(y));
  Cr = (uint8_t)(cr < 0.0f ? 0 : cr > 255.0f ? 255 : lroundf(cr));
  Cb = (uint8_t)(cb < 0.0f ? 0 : cb > 255.0f ? 255 : lroundf(cb));
}

// Satırın parçalarını ve kanal değerlerini hazırlar (tüm 10 SSTV modu + gerçek srcRows ölçeklemesi)
static void sstvTxBuildLine() {
  const SstvMode& m = SSTV_MODE[sstvTxMode];
  const int L = sstvTxLineI;
  const int srcH = sstvTxSrcRows > 0 && sstvTxSrcRows <= SSTV_H ? sstvTxSrcRows : SSTV_H;
  uint8_t* c0 = sstvTxCh; uint8_t* c1 = sstvTxCh + 640; uint8_t* c2 = sstvTxCh + 1280; uint8_t* c3 = sstvTxCh + 1920;
  uint8_t Y, Cr, Cb;
  switch (m.fam) {
    case SSTV_MARTIN:
    case SSTV_SCOTTIE: {
      const int row = L * srcH / m.lines;
      const int rr = row >= srcH ? srcH - 1 : row;
      for (int x = 0; x < SSTV_W; x++) {
        rgb565ToRgb888(sstvTxImg[rr * SSTV_W + x], c0[x], c1[x], c2[x]);
      }
      if (m.fam == SSTV_MARTIN) {
        sstvTxPart(0, 1200, 255, 0, m.syncMs); sstvTxPart(1, 1500, 255, 0, m.porchMs); sstvTxPart(2, 0, 1, 320, m.scanMs); sstvTxPart(3, 1500, 255, 0, m.sepMs);
        sstvTxPart(4, 0, 2, 320, m.scanMs); sstvTxPart(5, 1500, 255, 0, m.sepMs); sstvTxPart(6, 0, 0, 320, m.scanMs); sstvTxPart(7, 1500, 255, 0, m.sepMs);
        sstvTxPartN = 8;
      } else {
        sstvTxPart(0, 1500, 255, 0, m.sepMs); sstvTxPart(1, 0, 1, 320, m.scanMs); sstvTxPart(2, 1500, 255, 0, m.sepMs); sstvTxPart(3, 0, 2, 320, m.scanMs);
        sstvTxPart(4, 1200, 255, 0, m.syncMs); sstvTxPart(5, 1500, 255, 0, m.porchMs); sstvTxPart(6, 0, 0, 320, m.scanMs);
        sstvTxPartN = 7;
      }
      break;
    }
    case SSTV_ROBOT36:
    case SSTV_ROBOT72: {
      const int row = L * srcH / m.lines;
      for (int x = 0; x < SSTV_W; x++) { sstvTxYuv(row, x, Y, Cr, Cb); c0[x] = Y; }
      for (int x = 0; x < 160; x++) {
        uint8_t y1, r1, b1, y2, r2, b2;
        sstvTxYuv(row, 2 * x, y1, r1, b1); sstvTxYuv(row, 2 * x + 1, y2, r2, b2);
        c1[x] = (uint8_t)((r1 + r2) / 2); c2[x] = (uint8_t)((b1 + b2) / 2);
      }
      sstvTxPart(0, 1200, 255, 0, 9.0f); sstvTxPart(1, 1500, 255, 0, 3.0f); sstvTxPart(2, 0, 0, 320, m.scanMs);
      if (m.fam == SSTV_ROBOT36) {
        const bool cb = L & 1;
        sstvTxPart(3, cb ? 2300 : 1500, 255, 0, 4.5f); sstvTxPart(4, 1900, 255, 0, 1.5f); sstvTxPart(5, 0, cb ? 2 : 1, 160, 44.0f);
        sstvTxPartN = 6;
      } else {
        sstvTxPart(3, 1500, 255, 0, 4.5f); sstvTxPart(4, 1900, 255, 0, 1.5f); sstvTxPart(5, 0, 1, 160, 69.0f);
        sstvTxPart(6, 2300, 255, 0, 4.5f); sstvTxPart(7, 1900, 255, 0, 1.5f); sstvTxPart(8, 0, 2, 160, 69.0f);
        sstvTxPartN = 9;
      }
      break;
    }
    default: {                                          // PD 90/120/180: iki satır; 320 ya da 640 piksel
      const bool wide = m.outH != 2 * m.lines;
      const int W = wide ? 640 : 320, out = 2 * m.lines;
      const int r0 = (2 * L) * srcH / out, r1 = (2 * L + 1) * srcH / out;
      for (int x = 0; x < W; x++) {
        const int sx = wide ? x / 2 : x;
        uint8_t ya, ra, ba, yb, rb, bb;
        sstvTxYuv(r0, sx, ya, ra, ba); sstvTxYuv(r1, sx, yb, rb, bb);
        c0[x] = ya; c3[x] = yb; c1[x] = (uint8_t)((ra + rb) / 2); c2[x] = (uint8_t)((ba + bb) / 2);
      }
      sstvTxPart(0, 1200, 255, 0, m.syncMs); sstvTxPart(1, 1500, 255, 0, m.porchMs);
      sstvTxPart(2, 0, 0, (uint16_t)W, m.scanMs); sstvTxPart(3, 0, 1, (uint16_t)W, m.scanMs); sstvTxPart(4, 0, 2, (uint16_t)W, m.scanMs); sstvTxPart(5, 0, 3, (uint16_t)W, m.scanMs);
      sstvTxPartN = 6;
      break;
    }
  }
  sstvTxPartI = 0;
  sstvTxPx = 0;
}

// Sıradaki ton parçası; bitti ise false (stage 3: ~18 WPM, 800 Hz CW çağrı işareti kuyruğu)
static bool sstvTxNextSeg(float& hz, float& ms) {
  for (;;) {
    if (sstvTxStage == 0) {
      if (sstvTxPre < sstvTxPreN) { hz = sstvTxPreHz[sstvTxPre]; ms = sstvTxPreMs[sstvTxPre]; sstvTxPre++; return true; }
      sstvTxStage = 1;
      sstvTxLineI = 0;
      sstvTxBuildLine();
    }
    if (sstvTxStage == 1) {
      if (sstvTxPartI < sstvTxPartN) {
        const SstvPart& p = sstvTxParts[sstvTxPartI];
        if (p.ch == 255) { hz = p.hz; ms = p.ms; sstvTxPartI++; return true; }
        const uint8_t v = sstvTxCh[p.ch * 640 + sstvTxPx];
        hz = 1500.0f + v * (800.0f / 255.0f);
        ms = p.ms / p.npx;
        if (++sstvTxPx >= p.npx) { sstvTxPx = 0; sstvTxPartI++; }
        return true;
      }
      sstvTxLineI++;
      sstvTxLineNow = sstvTxLineI;
      if (sstvTxLineI >= SSTV_MODE[sstvTxMode].lines) { sstvTxStage = 2; hz = 1500; ms = 30; return true; }   // kısa kuyruk
      sstvTxBuildLine();
      continue;
    }
    if (sstvTxStage == 2) {
      if (sstvTxCwId && cfgCall[0]) {
        sstvTxStage = 3;
        sstvTxCwPos = 0;
        sstvTxCwSym = 0;
        sstvTxCwGap = false;
        hz = 0;
        ms = 350.0f;                                    // resim sonu ile CW ID arası sessizlik
        return true;
      }
      sstvTxStage = 4;
      return false;
    }
    if (sstvTxStage == 3) {
      const float ditMs = 1200.0f / 18.0f;              // ~18 WPM
      const char ch = cfgCall[sstvTxCwPos];
      if (ch == 0) { sstvTxStage = 4; return false; }
      const char* code = morseCode(ch);
      if (code == nullptr) {
        sstvTxCwPos++; sstvTxCwSym = 0; sstvTxCwGap = false;
        hz = 0; ms = ditMs * 4.0f;
        return true;
      }
      if (sstvTxCwGap) {
        sstvTxCwGap = false;
        hz = 0;
        if (code[sstvTxCwSym] != 0) { ms = ditMs; return true; }
        sstvTxCwPos++; sstvTxCwSym = 0;
        ms = ditMs * 3.0f;
        return true;
      }
      if (code[sstvTxCwSym] == 0) { sstvTxCwPos++; sstvTxCwSym = 0; continue; }
      hz = 800.0f;
      ms = ditMs * (code[sstvTxCwSym] == '-' ? 3.0f : 1.0f);
      sstvTxCwSym++;
      sstvTxCwGap = true;
      return true;
    }
    return false;
  }
}

// Ses görevinden: n örnek üretir; bitince 0 döner (16 kHz, faz sürekli)
static int sstvTxFill(int16_t* out, int n) {
  int k = 0;
  while (k < n) {
    if (sstvTxRemain < 1.0) {
      float hz, ms;
      if (!sstvTxNextSeg(hz, ms)) break;
      sstvTxHz = hz;
      if (hz <= 0.0f) sstvTxPhase = 0.0;
      const double add = ms * (SSTV_FS / 1000.0);
      sstvTxSegTotal = add;
      sstvTxRemain += add;
      continue;
    }
    if (sstvTxHz > 0.0f) {
      float env = 1.0f;
      if (sstvTxStage == 3 && sstvTxSegTotal > 0.0) {   // CW ID yumuşak kenar (4 ms)
        const double done = sstvTxSegTotal - sstvTxRemain;
        if (done < 64.0) env = (float)(done / 64.0);
        else if (sstvTxRemain < 64.0) env = (float)(sstvTxRemain / 64.0);
        if (env < 0.0f) env = 0.0f;
      }
      out[k++] = (int16_t)(sinf((float)sstvTxPhase) * sstvTxAmp * env);
      sstvTxPhase += 2.0 * M_PI * sstvTxHz / SSTV_FS;
      if (sstvTxPhase > 2.0 * M_PI) sstvTxPhase -= 2.0 * M_PI;
    } else {
      out[k++] = 0;
    }
    sstvTxRemain -= 1.0;
  }
  return k;
}

static float sstvTxCwSeconds() {
  if (!sstvTxCwId || !cfgCall[0]) return 0.0f;
  int units = 0;
  for (const char* p = cfgCall; *p; p++) {
    const char* code = morseCode(*p);
    if (!code) { units += 4; continue; }
    for (int i = 0; code[i]; i++) units += (code[i] == '-' ? 3 : 1) + (code[i + 1] ? 1 : 3);
  }
  return 0.35f + units * (1.2f / 18.0f);
}

static float sstvTxSeconds(int mode) {
  return 0.8f + 0.91f + SSTV_MODE[mode].lines * SSTV_MODE[mode].lineMs / 1000.0f + (SSTV_MODE[mode].fam == SSTV_SCOTTIE ? 0.009f : 0.0f) + sstvTxCwSeconds();
}

// Başlangıç: VOX tonları, VIS (ve Scottie'nin ilk eşzamanı)
static void sstvTxBegin(int mode) {
  sstvTxMode = mode;
  sstvTxPreN = sstvTxPre = 0;
  for (int k = 0; k < 4; k++) { sstvTxPreAdd(1900, 100); sstvTxPreAdd(1500, 100); }      // VOX açılsın
  sstvTxPreAdd(1900, 300); sstvTxPreAdd(1200, 10); sstvTxPreAdd(1900, 300); sstvTxPreAdd(1200, 30);
  const int code = SSTV_MODE[mode].vis;
  int ones = 0;
  for (int b = 0; b < 7; b++) { const int bit = (code >> b) & 1; ones += bit; sstvTxPreAdd(bit ? 1100 : 1300, 30); }
  sstvTxPreAdd((ones & 1) ? 1100 : 1300, 30);
  sstvTxPreAdd(1200, 30);
  if (SSTV_MODE[mode].fam == SSTV_SCOTTIE) sstvTxPreAdd(1200, 9);
  sstvTxStage = 0;
  sstvTxRemain = 0;
  sstvTxSegTotal = 0;
  sstvTxPhase = 0;
  sstvTxLineNow = 0;
  sstvTxCwPos = sstvTxCwSym = 0;
  sstvTxCwGap = false;
  sstvTxEnded = false;
}

// ---- Resme yazı: 1 bitlik bir sprite'a yazılır, sonra kenarlı olarak resme işlenir ----
static void sstvText(uint16_t* img, int cx, int y, int size, uint16_t color, const char* text, bool outline, int maxH) {
  if (maxH > SSTV_H) maxH = SSTV_H;
  LGFX_Sprite m;
  m.setColorDepth(1);
  m.setPsram(true);
  const int w = (int)strlen(text) * 6 * size + 4, h = 8 * size + 4;
  if (!m.createSprite(w, h)) return;
  m.fillSprite(0);
  m.setTextSize(size);
  m.setTextColor(1);
  m.setTextDatum(top_left);
  m.drawString(text, 2, 2);
  const int x0 = cx - w / 2;
  for (int pass = outline ? 0 : 1; pass < 2; pass++) {
    for (int yy = 0; yy < h; yy++) for (int xx = 0; xx < w; xx++) {
      if (!m.readPixelValue(xx, yy)) continue;
      for (int dy = pass ? 0 : -2; dy <= (pass ? 0 : 2); dy++) for (int dx = pass ? 0 : -2; dx <= (pass ? 0 : 2); dx++) {
        const int px = x0 + xx + dx, py = y + yy + dy;
        if (px >= 0 && px < SSTV_W && py >= 0 && py < maxH) img[py * SSTV_W + px] = pass ? color : 0;
      }
    }
  }
  m.deleteSprite();
}

static void sstvMakeCq(uint16_t* img) {                 // CQ kartı: koyu mavi zemin, CQ, çağrı işareti, lokatör, tarih
  for (int y = 0; y < SSTV_H; y++) for (int x = 0; x < SSTV_W; x++) img[y * SSTV_W + x] = sstvRgb(10, 20 + y / 4, 70 + y / 3);
  for (int x = 0; x < SSTV_W; x++) { img[100 * SSTV_W + x] = sstvRgb(255, 200, 0); img[101 * SSTV_W + x] = sstvRgb(255, 200, 0); }
  char loc[8], buf[48];
  maidenhead(homeLat, homeLon, loc);
  sstvText(img, SSTV_W / 2, 12, 9, sstvRgb(255, 210, 0), "CQ", true);
  sstvText(img, SSTV_W / 2, 112, 6, sstvRgb(255, 255, 255), cfgCall[0] ? cfgCall : "N0CALL", true);
  snprintf(buf, sizeof(buf), "%.6s  SSTV", loc);
  sstvText(img, SSTV_W / 2, 176, 3, sstvRgb(120, 255, 160), buf, true);
  const time_t t = time(nullptr);
  struct tm tmv;
  gmtime_r(&t, &tmv);
  if (t > 1700000000) { snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d UTC", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min); sstvText(img, SSTV_W / 2, 220, 2, sstvRgb(200, 220, 255), buf, true); }
}

static void sstvMakeBars(uint16_t* img) {               // renk çubukları ve gri geçiş
  static const uint8_t bars[8][3] = {{255,255,255},{255,255,0},{0,255,255},{0,255,0},{255,0,255},{255,0,0},{0,0,255},{0,0,0}};
  for (int y = 0; y < SSTV_H; y++) for (int x = 0; x < SSTV_W; x++) {
    if (y < 128) img[y * SSTV_W + x] = sstvRgb(bars[x / 40][0], bars[x / 40][1], bars[x / 40][2]);
    else { const int v = x * 255 / 319; img[y * SSTV_W + x] = sstvRgb(v, v, v); }
  }
}

static void sstvIdStamp(uint16_t* img, int rows) {  // kimlik: gerçek satır yüksekliği (240/256) içinde alt şerit
  if (rows < 32 || rows > SSTV_H) rows = SSTV_H;
  char loc[8], buf[24];
  maidenhead(homeLat, homeLon, loc);
  snprintf(buf, sizeof(buf), "%s %.6s", cfgCall[0] ? cfgCall : "N0CALL", loc);
  sstvText(img, SSTV_W / 2, rows - 30, 3, sstvRgb(255, 255, 255), buf, true, rows);
}

// Gönderilecek resmi hazırlar (seçime göre), gerçek satır sayısını izler ve kimlik yazısını ekler
static bool sstvTxPrepare(bool stamp) {
  if (sstvTxImg == nullptr) sstvTxImg = (uint16_t*)ps_malloc(sizeof(uint16_t) * SSTV_W * SSTV_H);
  if (sstvTxCh == nullptr) sstvTxCh = (uint8_t*)ps_malloc(4 * 640);
  if (sstvTxImg == nullptr || sstvTxCh == nullptr) return false;
  sstvTxSrcRows = SSTV_H;
  if (sstvTxSel > 0) {
    sstvGalLoad();
    if (!sstvGalRead((uint32_t)sstvTxSel, sstvTxImg, &sstvTxSrcRows)) { sstvTxSel = -1; sstvTxSrcRows = SSTV_H; sstvMakeCq(sstvTxImg); }
  } else if (sstvTxSel == -2) sstvMakeBars(sstvTxImg);
  else sstvMakeCq(sstvTxImg);
  if (sstvTxSrcRows < 1 || sstvTxSrcRows > SSTV_H) sstvTxSrcRows = SSTV_H;
  if (stamp && sstvTxId && sstvTxSel != -1) sstvIdStamp(sstvTxImg, sstvTxSrcRows);     // (CQ kartında çağrı işareti zaten var)
  return true;
}

static void sstvTxSaveSettings() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("sstm", sstvTxModeIdx);
  prefs.putUChar("ssto", sstvTxOut);
  prefs.putUChar("sstl", sstvTxLevel);
  prefs.putUChar("ssid", sstvTxId);
  prefs.putUChar("sscw", sstvTxCwId);
  prefs.end();
}

static void sstvTxLoadSettings() {
  static bool done = false;
  if (done) return;
  done = true;
  Preferences prefs;
  prefs.begin("airradar", true);
  sstvTxModeIdx = prefs.getUChar("sstm", 0) % SSTV_TX_MODES;
  sstvTxOut = prefs.getUChar("ssto", 0) % 2;
  sstvTxLevel = prefs.getUChar("sstl", 3);
  if (sstvTxLevel < 1 || sstvTxLevel > 5) sstvTxLevel = 3;
  sstvTxId = prefs.getUChar("ssid", 1) ? 1 : 0;
  sstvTxCwId = prefs.getUChar("sscw", 0) ? 1 : 0;
  prefs.end();
}

// Ses düzeyi: hoparlörde kodek düzeyi seviyeye göre, kabloda kodek en kısıkta ve örnek genliği küçük
static void sstvTxApplyGain() {
  if (!audioReady) return;
  audioSetPa(true);
  if (sstvTxOut == 0) { es8311Write(0x32, DMR_VOL[sstvTxLevel - 1]); sstvTxAmp = 12000; }
  else                { es8311Write(0x32, DMR_VOL[0]); sstvTxAmp = SSTV_CABLE_AMP[sstvTxLevel - 1]; }
}

static bool sstvTxAudioStart() {
  if (!audioStart(false)) return false;
  sstvTxApplyGain();
  return true;
}

static void sstvTxStop(bool done) {
  sstvTxOn = false;
  sstvTxCountMs = 0;
  __sync_synchronize();
  const uint32_t waitStart = millis();
  while (sstvTxBusy && (uint32_t)(millis() - waitStart) < 60) vTaskDelay(pdMS_TO_TICKS(1));
  if (audioReady) es8311Write(0x32, DMR_VOL[dmrVolIdx]);
  const int mode = SSTV_TX_MODE[sstvTxModeIdx];
  if (done) {
    Serial.printf("SSTV gonderildi: %s, %.0f s\n", SSTV_MODE[mode].name, (millis() - sstvTxStartMs) / 1000.0f);
    if (sstvTxSel > 0) {
      const int i = sstvGalFind((uint32_t)sstvTxSel);
      if (i >= 0) { sstvItems[i].sent = sstvItems[i].sent < 255 ? sstvItems[i].sent + 1 : 255; sstvItems[i].lastSent = (uint32_t)time(nullptr); sstvItems[i].mode = (int8_t)mode; sstvGalSave(); }
    }
  } else {
    Serial.printf("SSTV gonderme durduruldu (satir %d)\n", sstvTxLineNow);
  }
  sstvTxFromWeb = false;
}

// ---------- SSTV ekranları: RECEIVE / GALLERY / SEND sekmeleri ----------
const int SSTV_TAB_Y = 44, SSTV_TAB_H = 36, SSTV_TAB_W = 104;
static const int SSTV_TAB_X[4] = {20, 132, 244, 356};
const int SG_COLS = 4, SG_ROWS = 3, SG_X0 = 15, SG_DX = 112, SG_Y0 = 88, SG_DY = 100;
static int      sstvGalPage = 0, sstvViewIdx = -1;
static uint32_t sstvDelMs = 0;

static void drawSstvTabs(int active) {
  static const char* const T[4] = {"RECEIVE", "GALLERY", "SEND", "EVENTS"};
  if (sstvTxOn || sstvTxCountMs) {                       // gönderirken sekmeler yerine durum
    char buf[64];
    lcd.fillRect(15, SSTV_TAB_Y, 450, SSTV_TAB_H, TFT_BLACK);
    const int mode = SSTV_TX_MODE[sstvTxModeIdx];
    if (sstvTxCountMs) snprintf(buf, sizeof(buf), tr("VOX / PTT: SENDING IN %d"), (int)((sstvTxCountMs - millis() + 999) / 1000));
    else if (sstvTxStage == 3) snprintf(buf, sizeof(buf), tr("SENDING CW ID (%s)..."), cfgCall);
    else {
      const int pct = sstvTxLineNow * 100 / SSTV_MODE[mode].lines;
      const int left = (int)(sstvTxSeconds(mode) - (millis() - sstvTxStartMs) / 1000.0f);
      snprintf(buf, sizeof(buf), tr("SENDING %s %d%%  %d:%02d"), SSTV_MODE[mode].name, pct, left < 0 ? 0 : left / 60, left < 0 ? 0 : left % 60);
    }
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(uiRgb(255, 90, 90), TFT_BLACK);
    lcd.drawString(buf, 240, SSTV_TAB_Y + SSTV_TAB_H / 2);
    return;
  }
  for (int i = 0; i < 4; i++) uiButton(SSTV_TAB_X[i], SSTV_TAB_Y, SSTV_TAB_W, SSTV_TAB_H, tr(T[i]), i == active);
}

static int sstvTabAt(int x, int y) {
  if (sstvTxOn || sstvTxCountMs) return -1;
  for (int i = 0; i < 4; i++) if (inRect(x, y, SSTV_TAB_X[i], SSTV_TAB_Y, SSTV_TAB_W, SSTV_TAB_H)) return i;
  return -1;
}

static void sstvGoTab(int t) { showScreen(t == 0 ? SCR_HAM_SSTV : t == 1 ? SCR_SSTV_GAL : t == 2 ? SCR_SSTV_SEND : SCR_SSTV_EVT); }

static void sstvFmtTime(char* out, size_t n, uint32_t unix) {
  if (unix < 1700000000UL) { snprintf(out, n, "--"); return; }
  const time_t t = (time_t)unix;
  struct tm tmv;
  gmtime_r(&t, &tmv);
  snprintf(out, n, "%02d-%02d %02d:%02d", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_hour, tmv.tm_min);
}

// Galeride görünen sıra: en yeni önce
static int sstvGalOrder(int k) { return sstvItemN - 1 - k; }

static void drawSstvGal() {
  char buf[64];
  uiTitle(tr("SSTV"));
  drawSstvTabs(1);
  sstvGalLoad();
  const int per = SG_COLS * SG_ROWS, pages = sstvItemN > 0 ? (sstvItemN + per - 1) / per : 1;
  if (sstvGalPage >= pages) sstvGalPage = pages - 1;
  const size_t thBytes = sizeof(uint16_t) * SSTV_TW * SSTV_TH;
  uint16_t* th = (uint16_t*)ps_malloc(thBytes);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  if (sstvItemN == 0) uiCenterText(tr("no pictures yet"), 200, greenDim);
  for (int k = 0; k < per; k++) {
    const int n = sstvGalPage * per + k;
    if (n >= sstvItemN) break;
    const SstvItem& it = sstvItems[sstvGalOrder(n)];
    const int cx = SG_X0 + (k % SG_COLS) * SG_DX, cy = SG_Y0 + (k / SG_COLS) * SG_DY;
    char p[32];
    sstvPath(p, sizeof(p), it.id, "th");
    bool ok = false;
    if (th) {
      FsLockGuard guard;
      if (guard.locked && fsReady) {
        File f = FFat.open(p, "r");
        if (f) { ok = f.read((uint8_t*)th, thBytes) == thBytes; f.close(); }
      }
    }
    if (ok && th) {
      for (int i = 0; i < SSTV_TW * SSTV_TH; i++) th[i] = (uint16_t)((th[i] >> 8) | (th[i] << 8));
      lcd.pushImage(cx + 15, cy, SSTV_TW, SSTV_TH, th);
    }
    lcd.drawRect(cx + 14, cy - 1, SSTV_TW + 2, SSTV_TH + 2, it.kind == SSTV_K_RX ? greenDim : (uint16_t)TFT_YELLOW);
    sstvFmtTime(p, sizeof(p), it.unix);
    lcd.setTextColor(it.kind == SSTV_K_RX ? green : (uint16_t)TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s %s", it.kind == SSTV_K_RX ? "RX" : "TX", p);
    lcd.drawString(buf, cx + 55, cy + SSTV_TH + 4);
    lcd.setTextColor(greenDim, TFT_BLACK);
    if (it.sent) snprintf(buf, sizeof(buf), tr("%.10s sent %d"), it.note, (int)it.sent); else snprintf(buf, sizeof(buf), "%.16s", it.note);
    lcd.drawString(buf, cx + 55, cy + SSTV_TH + 16);
  }
  if (th) free(th);
  lcd.setTextColor(greenDim, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("page %d/%d - green: received, yellow: to send"), sstvGalPage + 1, pages);
  lcd.drawString(buf, 240, 390);
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, tr("BACK"), false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
}

static void sstvGalTap(int x, int y) {
  const int t = sstvTabAt(x, y);
  if (t >= 0) { sstvGoTab(t); return; }
  const int per = SG_COLS * SG_ROWS;
  if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) { showScreen(SCR_HAM_TOOLS); return; }
  if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) { if (sstvGalPage > 0) { sstvGalPage--; showScreen(SCR_SSTV_GAL); } return; }
  if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) { if ((sstvGalPage + 1) * per < sstvItemN) { sstvGalPage++; showScreen(SCR_SSTV_GAL); } return; }
  for (int k = 0; k < per; k++) {
    const int cx = SG_X0 + (k % SG_COLS) * SG_DX, cy = SG_Y0 + (k / SG_COLS) * SG_DY;
    if (inRect(x, y, cx, cy - 2, SG_DX, SG_DY - 4)) {
      const int n = sstvGalPage * per + k;
      if (n < sstvItemN) { sstvViewIdx = sstvGalOrder(n); sstvDelMs = 0; showScreen(SCR_SSTV_VIEW); }
      return;
    }
  }
}

static uint16_t* mt3_line = nullptr;   // 5.52: aşağıdaki işlevin line[SSTV_W] tamponu, PSRAM'de
static void drawSstvView() {
  char buf[80], tm[20];
  if (sstvViewIdx < 0 || sstvViewIdx >= sstvItemN) { showScreen(SCR_SSTV_GAL); return; }
  const SstvItem& it = sstvItems[sstvViewIdx];
  snprintf(buf, sizeof(buf), tr("%s PICTURE #%lu"), it.kind == SSTV_K_RX ? tr("RECEIVED") : tr("TO SEND"), (unsigned long)it.id);
  uiTitle(buf);
  if (sstvTxImg == nullptr) sstvTxImg = (uint16_t*)ps_malloc(sizeof(uint16_t) * SSTV_W * SSTV_H);     // (gönderme belleği ara bellek olarak)
  uint16_t* const line = mt3_line;   // 5.52: PSRAM (memInit)
  if (sstvTxImg && !sstvTxOn && !sstvTxBusy && sstvGalRead(it.id, sstvTxImg)) {
    for (int y = 0; y < SSTV_H; y++) {
      for (int x = 0; x < SSTV_W; x++) { const uint16_t v = sstvTxImg[y * SSTV_W + x]; line[x] = (uint16_t)((v >> 8) | (v << 8)); }
      lcd.pushImage(SSTV_X, 50 + y, SSTV_W, 1, line);
    }
  } else uiCenterText(tr("cannot read the picture"), 170, greenDim);
  lcd.drawRect(SSTV_X - 1, 49, SSTV_W + 2, SSTV_H + 2, greenDim);
  sstvFmtTime(tm, sizeof(tm), it.unix);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%s  %s UTC", it.mode >= 0 && it.mode < SSTV_MODES ? SSTV_MODE[it.mode].name : "-", tm);
  lcd.drawString(buf, 240, 314);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  if (it.sent) { sstvFmtTime(tm, sizeof(tm), it.lastSent); snprintf(buf, sizeof(buf), tr("%s - sent %d times, last %s UTC"), it.note, (int)it.sent, tm); }
  else snprintf(buf, sizeof(buf), tr("%s - %d lines - not sent yet"), it.note, (int)it.rows);
  lcd.drawString(buf, 240, 338);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(sstvDelMs && millis() - sstvDelMs < 5000 ? tr("tap DELETE again to erase this picture") : tr("SEND: open it on the SEND page"), 240, 356);
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("SEND"), false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, sstvDelMs && millis() - sstvDelMs < 5000 ? tr("DELETE?") : tr("DELETE"), false);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
}

static void sstvViewTap(int x, int y) {
  if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) { showScreen(SCR_SSTV_GAL); return; }
  if (sstvViewIdx < 0 || sstvViewIdx >= sstvItemN) return;
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) { sstvTxSel = (int32_t)sstvItems[sstvViewIdx].id; sstvTxFromWeb = false; showScreen(SCR_SSTV_SEND); return; }
  if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {
    if (sstvDelMs && millis() - sstvDelMs < 5000) {
      const uint32_t id = sstvItems[sstvViewIdx].id;
      lcd.fillScreen(TFT_BLACK);                        // (silme sırasında ekran titrer)
      sstvGalDelete(id);
      if (sstvTxSel == (int32_t)id) sstvTxSel = -1;
      sstvDelMs = 0;
      showScreen(SCR_SSTV_GAL);
    } else {
      sstvDelMs = millis() ? millis() : 1;
      drawSstvView();
    }
  }
}

// SEND sekmesi: önizleme, mod / çıkış / düzey / kimlik / CW ID, resim seçimi ve START
const int SS_ROW_Y = 348, SS_ROW_H = 44, SS_BTN_N = 5;
static const int SS_X[SS_BTN_N] = {10, 125, 222, 303, 386};
static const int SS_W[SS_BTN_N] = {110, 92, 76, 78, 84};

static void sstvCompactBtn(int x, int y, int w, int h, const char* label, bool active) {
  uiButton(x, y, w, h, tr(label), active);
}

static uint16_t* mt4_line = nullptr;   // 5.52: aşağıdaki işlevin line[SSTV_W] tamponu, PSRAM'de
static void drawSstvSendPreview() {
  if (!sstvTxPrepare(true)) return;
  uint16_t* const line = mt4_line;   // 5.52: PSRAM (memInit)
  for (int y = 0; y < SSTV_H; y++) {
    for (int x = 0; x < SSTV_W; x++) { const uint16_t v = sstvTxImg[y * SSTV_W + x]; line[x] = (uint16_t)((v >> 8) | (v << 8)); }
    lcd.pushImage(SSTV_X, SSTV_Y + y, SSTV_W, 1, line);
  }
  lcd.drawRect(SSTV_X - 1, SSTV_Y - 1, SSTV_W + 2, SSTV_H + 2, sstvTxFromWeb ? (uint16_t)TFT_YELLOW : greenDim);
  if (sstvTxFromWeb && !sstvTxOn) {
    lcd.fillRect(SSTV_X, SSTV_Y, SSTV_W, 14, TFT_BLACK);
    lcd.setTextSize(1);
    lcd.setTextDatum(top_center);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(tr("REQUEST FROM THE WEB PANEL - tap START to send"), 240, SSTV_Y + 3);
  }
}

static void drawSstvSendButtons() {
  char b[20];
  const int mode = SSTV_TX_MODE[sstvTxModeIdx];
  const bool busy = sstvTxOn || sstvTxCountMs;
  sstvCompactBtn(SS_X[0], SS_ROW_Y, SS_W[0], SS_ROW_H, SSTV_MODE[mode].name, false);
  sstvCompactBtn(SS_X[1], SS_ROW_Y, SS_W[1], SS_ROW_H, sstvTxOut ? "CABLE" : "SPEAKER", sstvTxOut != 0);
  snprintf(b, sizeof(b), "LVL %d", (int)sstvTxLevel);
  sstvCompactBtn(SS_X[2], SS_ROW_Y, SS_W[2], SS_ROW_H, b, false);
  sstvCompactBtn(SS_X[3], SS_ROW_Y, SS_W[3], SS_ROW_H, sstvTxId ? "ID ON" : "ID OFF", sstvTxId != 0);
  sstvCompactBtn(SS_X[4], SS_ROW_Y, SS_W[4], SS_ROW_H, sstvTxCwId ? "CW ID ON" : "CW ID OFF", sstvTxCwId != 0);
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, sstvTxSel == -1 ? tr("CQ CARD") : sstvTxSel == -2 ? tr("TEST BARS") : tr("PICTURE"), false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, busy ? tr("STOP") : tr("START"), busy);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  lcd.fillRect(10, SS_ROW_Y + SS_ROW_H + 1, 460, 11, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  char t[80];
  const float sec = sstvTxSeconds(mode);
  if (sstvTxOut != 0) {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(t, sizeof(t), tr("CABLE: use isolator/attenuator (%s %d:%02d)"), SSTV_MODE[mode].name, (int)sec / 60, (int)sec % 60);
  } else {
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(t, sizeof(t), tr("%s takes %d:%02d - the radio sends on VOX (or hold PTT)"), SSTV_MODE[mode].name, (int)sec / 60, (int)sec % 60);
  }
  lcd.drawString(t, 240, SS_ROW_Y + SS_ROW_H + 2);
}

static void drawSstvSend() {
  uiTitle(tr("SSTV"));
  sstvTxLoadSettings();
  drawSstvTabs(2);
  drawSstvSendPreview();
  drawSstvSendButtons();
}

static void sstvSendTap(int x, int y) {
  const bool busy = sstvTxOn || sstvTxCountMs;
  if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {
    if (busy) { sstvTxStop(false); showScreen(SCR_SSTV_SEND); return; }
    if (!cfgCall[0]) { uiCenterText(tr("set your CALLSIGN in SETTINGS first"), SSTV_Y + 120, uiRgb(255, 90, 90)); return; }
    if (!sstvTxPrepare(true) || !sstvTxAudioStart()) { uiCenterText(audioStatus[0] ? audioStatus : tr("NO SOUND OUTPUT"), SSTV_Y + 120, uiRgb(255, 90, 90)); return; }
    const uint32_t cnt = millis() + 3000;
    sstvTxCountMs = cnt ? cnt : 1;                       // 3 saniye: telsize ve VOX'a hazırlık
    sstvOn = false;                                      // (kendi sesimizi çözmeyelim)
    micStop();
    drawSstvTabs(2);
    drawSstvSendButtons();
    return;
  }
  if (busy) return;                                      // gönderirken öteki düğmeler kapalı
  const int t = sstvTabAt(x, y);
  if (t >= 0) { sstvGoTab(t); return; }
  if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) { showScreen(SCR_HAM_TOOLS); return; }
  bool redraw = false, settings = false;
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) {          // CQ kartı -> test çubukları -> (seçilen galeri resmi)
    static int32_t lastPicked = 0;
    if (sstvTxSel > 0) lastPicked = sstvTxSel;
    sstvTxSel = sstvTxSel == -1 ? -2 : (sstvTxSel == -2 && lastPicked > 0 && sstvGalFind((uint32_t)lastPicked) >= 0) ? lastPicked : -1;
    sstvTxFromWeb = false;
    redraw = true;
  }
  for (int i = 0; i < SS_BTN_N; i++) {
    if (!inRect(x, y, SS_X[i], SS_ROW_Y, SS_W[i], SS_ROW_H)) continue;
    if (i == 0) sstvTxModeIdx = (uint8_t)((sstvTxModeIdx + 1) % SSTV_TX_MODES);
    if (i == 1) sstvTxOut = sstvTxOut ? 0 : 1;
    if (i == 2) sstvTxLevel = (uint8_t)(sstvTxLevel % 5 + 1);
    if (i == 3) { sstvTxId = sstvTxId ? 0 : 1; redraw = true; }
    if (i == 4) sstvTxCwId = sstvTxCwId ? 0 : 1;
    settings = true;
  }
  if (settings) { lcd.fillScreen(TFT_BLACK); sstvTxSaveSettings(); showScreen(SCR_SSTV_SEND); return; }
  if (redraw) { drawSstvSendPreview(); drawSstvSendButtons(); }
}

// Ana döngüden (SSTV sayfaları açıkken): geri sayım, ilerleme, bitiş
static void sstvTxService(uint32_t now) {
  const bool page = screen == SCR_HAM_SSTV || screen == SCR_SSTV_GAL || screen == SCR_SSTV_VIEW || screen == SCR_SSTV_SEND || screen == SCR_SSTV_EVT;
  if (!page && (sstvTxOn || sstvTxCountMs)) sstvTxStop(false);              // sayfadan çıkınca gönderme biter
  if (sstvTxCountMs && (int32_t)(now - sstvTxCountMs) >= 0) {
    sstvTxApplyGain();                                   // K1: gönderim başlamadan hedef TX kazancını yeniden uygula
    sstvTxBegin(SSTV_TX_MODE[sstvTxModeIdx]);
    sstvTxStartMs = now;
    sstvTxOn = true;                                     // önce sstvTxOn = true, sonra sstvTxCountMs = 0 (boşluksuz koruma)
    __sync_synchronize();
    sstvTxCountMs = 0;
    Serial.printf("SSTV gonderme basladi: %s, %s, duzey %d, cwid %d\n", SSTV_MODE[SSTV_TX_MODE[sstvTxModeIdx]].name, sstvTxOut ? "kablo" : "hoparlor", (int)sstvTxLevel, (int)sstvTxCwId);
  }
  if (sstvTxEnded) {
    sstvTxEnded = false;
    sstvTxStop(true);
    if (screen == SCR_SSTV_SEND) showScreen(SCR_SSTV_SEND);
  }
  static uint32_t lastMs = 0;
  if ((sstvTxOn || sstvTxCountMs) && screen == SCR_SSTV_SEND && now - lastMs >= 500) { lastMs = now; drawSstvTabs(2); }
}

// Biten (ya da yarıda kalan, en az 8 satır) görüntü galeriye "alınan" olarak eklenir
static void sstvRxSave() {
  if (sstvImg == nullptr || sstvRows < 8 || sstvMode < 0) return;
  const bool onSstv = (screen == SCR_HAM_SSTV);
  if (onSstv) lcd.fillScreen(TFT_BLACK);                  // büyük FFat yazımında RGB LCD kaymasını önle
  sstvSaved = sstvGalAdd(0, (int8_t)sstvMode, sstvRows, SSTV_MODE[sstvMode].name, sstvImg) != 0;
  if (onSstv) showScreen(SCR_HAM_SSTV);
}

// Web: galeri resmini BMP (24 bit, alttan üste) olarak yollar; th: 80 x 64 küçük resim
static uint16_t* mt5_src = nullptr;   // 5.52: aşağıdaki işlevin src[SSTV_W] tamponu, PSRAM'de
static uint8_t* mt6_row = nullptr;   // 5.52: aşağıdaki işlevin row[SSTV_W * 3] tamponu, PSRAM'de
static bool sstvWebBmp(WiFiClient& c, uint32_t id, bool thumb, bool headOnly) {
  const int gi = sstvGalFind(id);
  if (gi < 0 || !meshFsReady()) return false;
  const int rawH = sstvItems[gi].rows;
  if (!thumb && (rawH < 1 || rawH > SSTV_H)) return false;
  FsLockGuard guard;
  if (!guard.locked) return false;
  char p[32];
  sstvPath(p, sizeof(p), id, thumb ? "th" : "565");
  File f = FFat.open(p, "r");
  if (!f) return false;
  const int w = thumb ? SSTV_TW : SSTV_W, h = thumb ? SSTV_TH : rawH, rowBytes = w * 3;
  if ((size_t)f.size() < (size_t)w * (size_t)h * 2u) {  // 5.51.1: eksik dosya tam boyutlu resim gibi gönderilmez
    Serial.printf("SSTV: #%lu dosyasi eksik (%u bayt), gonderilmedi\n", (unsigned long)id, (unsigned)f.size());
    f.close();
    return false;
  }
  const uint32_t size = 54 + (uint32_t)rowBytes * (uint32_t)h;
  uint8_t hd[54] = {'B', 'M'};
  auto put32 = [&](int o, uint32_t v) { hd[o] = v; hd[o + 1] = v >> 8; hd[o + 2] = v >> 16; hd[o + 3] = v >> 24; };
  put32(2, size); put32(10, 54); put32(14, 40); put32(18, (uint32_t)w); put32(22, (uint32_t)h);
  hd[26] = 1; hd[28] = 24; put32(34, (uint32_t)rowBytes * (uint32_t)h);
  char head[240];
  int hn = snprintf(head, sizeof(head), "HTTP/1.1 200 OK\r\nContent-Type: image/bmp\r\nContent-Length: %u\r\nConnection: close\r\nCache-Control: no-store\r\n"
                    "Content-Disposition: %s; filename=\"sstv-%lu.bmp\"\r\n\r\n", (unsigned)size, thumb ? "inline" : "attachment", (unsigned long)id);
  const size_t hnLen = (hn < 0) ? 0 : ((size_t)hn >= sizeof(head) ? sizeof(head) - 1 : (size_t)hn);
  bool ok = webWriteAll(c, (const uint8_t*)head, hnLen);
  if (ok && !headOnly) {
    ok = webWriteAll(c, hd, 54);
    uint16_t* const src = mt5_src;   // 5.52: PSRAM (memInit)
    uint8_t* const row = mt6_row;   // 5.52: PSRAM (memInit)
    for (int r = h - 1; r >= 0 && ok; r--) {
      f.seek((uint32_t)r * (uint32_t)w * 2u);
      if (f.read((uint8_t*)src, (size_t)w * 2) != (size_t)w * 2) {             // 5.51.1: okunamayan satır siyaha boyanmaz;
        Serial.printf("SSTV: #%lu satir %d okunamadi, aktarim kesildi\n", (unsigned long)id, r);     // bağlantı kesilir, indirme yarım kalır
        ok = false;
        c.stop();
        break;
      }
      for (int x = 0; x < w; x++) {
        uint8_t rr, gg, bb;
        rgb565ToRgb888(src[x], rr, gg, bb);
        row[x * 3 + 0] = bb;
        row[x * 3 + 1] = gg;
        row[x * 3 + 2] = rr;
      }
      ok = webWriteAll(c, row, (size_t)rowBytes);
    }
  }
  f.close();
  return true;
}

static void tools2KeyboardDone(bool ok) {
  if (kbPurpose == KB_PREFIX) {
    if (ok) {
      char core[16];
      pfxCore(kbText, core, sizeof(core));
      if (!core[0]) { kbShowError("ENTER CALLSIGN OR PREFIX"); return; }
      for (const char* s = core; *s; s++) if (!isalnum((unsigned char)*s)) { kbShowError("LETTERS AND DIGITS ONLY"); return; }
      snprintf(pfxInput, sizeof(pfxInput), "%.15s", kbText);
      for (char* s = pfxInput; *s; s++) *s = (char)toupper((unsigned char)*s);
    }
    showScreen(SCR_HAM_PREFIX);
    return;
  }
  if (ok && kbText[0]) {                                  // kendi metni: hemen çalınır, açık gösterilir
    snprintf(morseText, sizeof(morseText), "%.60s", kbText);
    for (char* s = morseText; *s; s++) *s = (char)toupper((unsigned char)*s);
    morseShown = true;
    morseStart();
  }
  showScreen(SCR_HAM_MORSE);
}

static void tools2Tap(int x, int y) {
  if (screen == SCR_HAM_PREFIX) {
    if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) showScreen(SCR_DX_MENU);        // 5.49: PREFIX, DX & LOG menüsünde
    else if (inRect(x, y, SET_X, SET_Y0, SET_W, SET_H)) openKeyboard(KB_PREFIX, "CALLSIGN OR PREFIX", "e.g. TA1ABC/POTA, VP2E/W1A", "", 15, 1);
    return;
  }
  if (screen == SCR_HAM_CWRX) { cwTap(x, y); return; }
  if (inRect(x, y, MB_BACK_X, MB_Y, MB_BACK_W, MB_H)) { morsePlaying = false; showScreen(SCR_HAM_TOOLS); return; }
  if (inRect(x, y, MB_NEW_X, MB_Y, MB_NEW_W, MB_H))   { morseNewText(); morseStart(); drawHamMorseText(); drawHamMorseButtons(); return; }
  if (inRect(x, y, MB_REP_X, MB_Y, MB_REP_W, MB_H))   { if (morseText[0]) { morseStart(); drawHamMorseButtons(); } return; }
  if (inRect(x, y, MB_SHOW_X, MB_Y, MB_SHOW_W, MB_H)) { if (morseText[0]) { morseShown = !morseShown; drawHamMorseText(); drawHamMorseButtons(); } return; }
  for (int row = 0; row < MSE_ROWS; row++) {
    const int ry = MSE_Y0 + row * MSE_DY;
    if (!inRect(x, y, SET_X, ry, SET_W, MSE_H)) continue;
    if (row == MSE_IO) {
      morsePlaying = false;
      if (x < 240) openKeyboard(KB_MORSE_TEXT, "TEXT TO PLAY", "letters, digits, / ? . , =", "", 60, 1);
      else         showScreen(SCR_HAM_CWRX);
      return;
    }
    if (row == MSE_SPEED) {
      morseSpeedIdx = (uint8_t)((morseSpeedIdx + 1) % MORSE_SPEEDS);
      if (morseFarnIdx > 0 && MORSE_FARN_WPM[morseFarnIdx] >= MORSE_WPM[morseSpeedIdx]) morseFarnIdx = 0;
      drawHamMorseRow(MSE_FARN);
    } else if (row == MSE_FARN) {
      const int charWpm = (int)MORSE_WPM[morseSpeedIdx];
      uint8_t next = (uint8_t)((morseFarnIdx + 1) % MORSE_FARN_N);
      while (next != 0 && MORSE_FARN_WPM[next] >= charWpm) next = (uint8_t)((next + 1) % MORSE_FARN_N);
      morseFarnIdx = next;
    } else if (row == MSE_TONE) {
      morseToneIdx = (uint8_t)((morseToneIdx + 1) % MORSE_TONES);
    } else if (row == MSE_CONTENT) {
      morseContent = (uint8_t)((morseContent + 1) % MORSE_CONTENTS);
      drawHamMorseRow(MSE_KOCH);
    } else if (row == MSE_KOCH) {
      if (inRect(x, y, 300, ry, 48, MSE_H)) {
        morseKochLvl = morseKochLvl > 1 ? (uint8_t)(morseKochLvl - 1) : (uint8_t)HAM_KOCH_COUNT;
      } else {
        morseKochLvl = morseKochLvl < (uint8_t)HAM_KOCH_COUNT ? (uint8_t)(morseKochLvl + 1) : 1;
      }
      if (morseContent != 5) { morseContent = 5; drawHamMorseRow(MSE_CONTENT); }
    }
    morsePlaying = false;                                 // (ayar değişince çalan metin durur)
    morseSave();
    drawHamMorseRow(row);
    drawHamMorseButtons();
    return;
  }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_60_sstv() {
  mt2_line = (uint16_t*)memTab((sizeof(uint16_t) * (SSTV_W)));
  mt3_line = (uint16_t*)memTab((sizeof(uint16_t) * (SSTV_W)));
  mt4_line = (uint16_t*)memTab((sizeof(uint16_t) * (SSTV_W)));
  mt5_src = (uint16_t*)memTab((sizeof(uint16_t) * (SSTV_W)));
  mt6_row = (uint8_t*)memTab((sizeof(uint8_t) * (SSTV_W * 3)));
}