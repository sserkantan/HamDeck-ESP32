// =====================================================================================================
// MODÜL: Es BULUTLARI (PROPAGATION > VHF DX > ES CLOUDS, SCR_HAM_ES)
// VHF DX'e zaten gelen PSK Reporter duyumlarından sporadik E bulutlarının yeri ve taşıyabildiği frekans.
// Yeni bağlantı ya da istek YOKTUR; yalnızca vhfSpots[] okunur.
//
//   Bulut   : tek atlamalı bir duyumun yansıma noktası yolun ortasıdır. Orta noktaları birbirine 150 km'den yakın
//             duyumlar bir bulut sayılır. Son 30 dakika; meteor saçılması (MSK144 / FSK441) alınmaz.
//   Uzaklık : 6 m'de 450 - 2300 km, 2 m'de 900 - 2300 km. Altı tropo / yer dalgası olabilir, üstü tek atlama değildir.
//   foEs    : sekant yasası, 105 km yükseklikte ince katman, küre Dünya: foEs >= f / sec(phi). ALT SINIRDIR: duyulan
//             en kısa atlama ne istiyorsa o kadarı kesin vardır, gerçeği daha yüksek olabilir. İyonosonda ölçümü değildir.
//   MUF     : aynı bulutun 2200 km'lik en uzun atlamada taşıyacağı frekans; "FROM YOU" ise evden o buluta giden yolda.
//   Güven   : tek duyum bulut sayılmaz (uçak, meteor, yanlış lokatör olabilir): listede "1 REPORT" diye sönük durur.
//             Yalnızca bir 2 m duyumu varsa hiç gösterilmez.
//   2 m     : 6 m'de 450 - 500 km'lik atlama varsa bulut 2 m'yi de taşıyabilir.
//
// Yöntem kaynakları: sekant yasası genel bilgidir. Tek 6 m atlamasından 2 m işareti ve 450 / 900 km sınırları
// Costantino Cerrotta IC8TEM'in E-LAYER ANALYZER programının belgelerindeki kurallardır. Programın lisansı
// (PolyForm Noncommercial) GPL ile bağdaşmaz: KOD ALINMADI, buraya satır kopyalanmaz.
// =====================================================================================================

const float    ES_R = 6371.0f, ES_H = 105.0f;           // Dünya yarıçapı, katman yüksekliği (km)
const uint16_t ES_MIN_KM[VHF_BANDS] = {450, 900}, ES_MAX_KM = 2300, ES_LONG_KM = 2200, ES_SHORT6_KM = 500;
const uint32_t ES_WINDOW_S = 30UL * 60UL, ES_RECENT_S = 10UL * 60UL;
const float    ES_JOIN_KM = 150.0f;
const int      ES_MAX = 10, ES_ROWS = 5;
enum { ES_NEW, ES_RISING, ES_STEADY, ES_FADING };
const int ESM_X = 20, ESM_Y = 48, ESM_W = 440, ESM_H = 184;             // harita
const float ESM_KM = 12.5f;                             // bir nokta kaç km (yatay +-2750, dikey +-1150)
const size_t ESM_BYTES = (size_t)((ESM_W + 7) / 8) * ESM_H;

struct EsCloud {
  float   lat, lon;                                     // yansıma noktalarının ortalaması
  float   foes, foesNow, foesOld;                       // en az foEs: bütün pencere; son 10 dakika; ondan önce
  float   km, brg;                                      // evden
  uint8_t n, n2;                                        // duyum sayısı; bunlardan 2 m olanlar
  uint8_t trend;
  bool    short6;                                       // 6 m'de 450 - 500 km'lik atlama var
};
static EsCloud* esCl = nullptr;                         // [ES_MAX], PSRAM (memInit)
static uint8_t* esMap = nullptr;                        // yalnızca sayfa açıkken: kıyı ve sınır maskeleri (2 x ESM_BYTES, PSRAM)
static int8_t   esN = 0;

// ---------- Hesap ----------
// Sekant yasasının çarpanı: hopKm uzunluğundaki atlamada MUF / foEs
static float esSec(float hopKm) {
  const double t = hopKm / 2.0 / ES_R, a = ES_R, b = ES_R + ES_H;
  const double up = b - a * cos(t);
  return (float)(sqrt(a * a + b * b - 2.0 * a * b * cos(t)) / up);
}

// Büyük daire yolunun ortası
static void esMid(double la1, double lo1, double la2, double lo2, double& la, double& lo) {
  const double k = DEG_TO_RAD, d = (lo2 - lo1) * k;
  const double bx = cos(la2 * k) * cos(d), by = cos(la2 * k) * sin(d), c = cos(la1 * k) + bx;
  la = atan2(sin(la1 * k) + sin(la2 * k), sqrt(c * c + by * by)) / k;
  lo = lo1 + atan2(by, c) / k;
  if (lo > 180.0) lo -= 360.0; else if (lo < -180.0) lo += 360.0;
}

static bool esSure(int i) {
  return esCl[i].n >= 2;
}

// Bulutun 2200 km'lik atlamadaki MUF'u ve evden o buluta giden atlamadaki MUF (erişilemiyorsa 0)
static int esMuf(int i) {
  return (int)(esCl[i].foes * esSec(ES_LONG_KM));
}
static int esMufHome(int i) {
  const float hop = esCl[i].km * 2.0f;
  return hop > ES_MAX_KM ? 0 : (int)(esCl[i].foes * esSec(hop));
}

// Duyumlardan bulutlar: esCl[0 .. esN - 1]; önce doğrulanmışlar, kendi içinde yüksek foEs üstte
static void esCompute() {
  esN = 0;
  if (vhfSpots == nullptr || esCl == nullptr) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  for (int i = 0; i < vhfCount; i++) {
    const VhfSpot& s = vhfSpots[i];
    if (s.ms || s.km < ES_MIN_KM[s.band] || s.km > ES_MAX_KM) continue;
    if (unix > s.unix && unix - s.unix > ES_WINDOW_S) continue;
    double la1, lo1, la2, lo2, la, lo;
    if (!gridToLatLon(s.txLoc, la1, lo1) || !gridToLatLon(s.rxLoc, la2, lo2)) continue;
    esMid(la1, lo1, la2, lo2, la, lo);
    int at = -1;
    float best = ES_JOIN_KM;
    for (int k = 0; k < esN; k++) {
      const float d = distanceKm(esCl[k].lat, esCl[k].lon, la, lo);
      if (d <= best) { best = d; at = k; }
    }
    if (at < 0) {
      if (esN >= ES_MAX) continue;
      at = esN++;
      memset(&esCl[at], 0, sizeof(EsCloud));
      esCl[at].lat = (float)la;
      esCl[at].lon = (float)lo;
    }
    EsCloud& c = esCl[at];
    float dl = (float)lo - c.lon;                       // (180 derece çizgisinde sarar)
    if (dl > 180.0f) dl -= 360.0f; else if (dl < -180.0f) dl += 360.0f;
    if (c.n < 255) c.n++;
    if (s.band == VHF_B2) c.n2++;
    c.lat += ((float)la - c.lat) / c.n;
    c.lon += dl / c.n;
    if (c.lon > 180.0f) c.lon -= 360.0f; else if (c.lon < -180.0f) c.lon += 360.0f;
    const float mhz = s.hz > 1000000UL ? s.hz / 1.0e6f : s.band == VHF_B6 ? 50.313f : 144.174f;
    const float fo = mhz / esSec(min(s.km, ES_LONG_KM));
    c.foes = max(c.foes, fo);
    if (unix <= s.unix || unix - s.unix <= ES_RECENT_S) c.foesNow = max(c.foesNow, fo);
    if (unix > s.first && unix - s.first > ES_RECENT_S) c.foesOld = max(c.foesOld, fo);
    if (s.band == VHF_B6 && s.km <= ES_SHORT6_KM) c.short6 = true;
  }
  int w = 0;
  for (int i = 0; i < esN; i++) {
    EsCloud c = esCl[i];
    if (c.n == 1 && c.n2 == 1) continue;                // tek 2 m duyumu: tropo, uçak ya da meteor olabilir
    c.km = distanceKm(homeLat, homeLon, c.lat, c.lon);
    c.brg = bearingDeg(homeLat, homeLon, c.lat, c.lon);
    c.trend = c.foesOld <= 0 ? ES_NEW : c.foesNow > c.foesOld * 1.05f ? ES_RISING : c.foesNow < c.foesOld * 0.95f ? ES_FADING : ES_STEADY;
    int at = w++;                                       // (w <= i: okunmamış kaydın üstüne yazmaz)
    while (at > 0 && ((c.n >= 2 && esCl[at - 1].n < 2) || ((c.n >= 2) == (esCl[at - 1].n >= 2) && c.foes > esCl[at - 1].foes))) { esCl[at] = esCl[at - 1]; at--; }
    esCl[at] = c;
  }
  esN = (int8_t)w;
}

// Bulut 2 m'yi taşıyor olabilir mi: 0 hayır, 1 kısa 6 m atlaması var, 2 aynı bulutta 2 m duyumu da var
static int esTwo(int i) {
  if (!esSure(i)) return 0;
  return esCl[i].n2 ? 2 : esCl[i].short6 ? 1 : 0;
}

// VHF DX sayfasındaki bant kutusunun son satırı; bulut yoksa false (mevsim yazısı kalır)
static bool esBoxLine(int band, char* out, size_t cap) {
  if (esN == 0 || !esSure(0)) return false;
  if (band == VHF_B6) {
    char g[8];
    maidenhead(esCl[0].lat, esCl[0].lon, g);
    snprintf(out, cap, tr("Es cloud over %.4s, MUF %d+ MHz"), g, esMuf(0));
    return true;
  }
  int two = 0;
  for (int i = 0; i < esN; i++) two = max(two, esTwo(i));
  if (two) snprintf(out, cap, "%s", two == 2 ? tr("2 m heard through an Es cloud") : tr("short 6 m hop: 2 m may open"));
  return two != 0;
}

// ---------- Harita ----------
// Kıyı ve sınır çizgileri (45_radar_harita verisi) bir kez iki maskeye çizilir: her yenilemede 88 kB veri gezilmesin.
// (rhProject'in merkezi ortaktır: radar kendi çiziminde yeniden kurar.)
static void esCentre() {
  const float la = (float)homeLat * (float)DEG_TO_RAD;
  rhSin0 = sinf(la);
  rhCos0 = cosf(la);
  rhLon0 = (float)homeLon * (float)DEG_TO_RAD;
}

static void esPlot(float lat, float lon, int& x, int& y) {
  float e, n;
  rhProject(lat, lon, e, n);
  x = ESM_W / 2 + (int)lroundf(e / ESM_KM);
  y = ESM_H / 2 - (int)lroundf(n / ESM_KM);
}

static void esMaskLine(uint8_t* m, int x0, int y0, int x1, int y1) {
  const int dx = x1 - x0, dy = y1 - y0, st = max(abs(dx), abs(dy));
  if (st > ESM_W) return;                               // (haritanın çok dışındaki bozulmuş parça)
  for (int i = 0; i <= st; i++) {
    const int x = st ? x0 + dx * i / st : x0, y = st ? y0 + dy * i / st : y0;
    if (x >= 0 && x < ESM_W && y >= 0 && y < ESM_H) m[y * ((ESM_W + 7) / 8) + x / 8] |= (uint8_t)(0x80 >> (x & 7));
  }
}

static void esMapBuild() {
  if (esMap == nullptr) esMap = (uint8_t*)ps_malloc(ESM_BYTES * 2);
  if (esMap == nullptr) return;
  memset(esMap, 0, ESM_BYTES * 2);
  static const float U = 360.0f / 65536.0f;
  const float dLat = ESM_H / 2 * ESM_KM / 111.2f + 4.0f;                 // (+4: büyük daire köşelerde kuzeye taşar)
  const float edge = min(85.0f, fabsf((float)homeLat) + dLat);
  const float dLon = min(180.0f, ESM_W / 2 * ESM_KM / 111.2f / cosf(edge * (float)DEG_TO_RAD));
  const int wy = (int)(dLat / U) + 130, wx = (int)min(32767.0f, dLon / U + 130.0f);
  const int cy = (int)lround(homeLat / U), cx = (int)lround(homeLon / U);
  const uint8_t* p = HARITA_CIZGI;
  const uint8_t* const end = p + sizeof(HARITA_CIZGI);
  while (p < end) {
    const int kind = p[0], n = p[1];                    // 0 kıyı / göl, 1 ülke sınırı, 2 il sınırı
    uint16_t ux = (uint16_t)(p[2] | (p[3] << 8));
    int y = (int16_t)(p[4] | (p[5] << 8));
    p += 6;
    if (kind > 1) { p += (n - 1) * 2; continue; }       // il sınırları bu ölçekte okunmaz
    bool have = false;
    int px = 0, py = 0;
    for (int i = 0; i < n; i++) {
      if (i > 0) { ux = (uint16_t)(ux + (int8_t)p[0]); y += (int8_t)p[1]; p += 2; }
      const int ddx = (int16_t)(uint16_t)(ux - (uint16_t)cx);
      if (abs(y - cy) > wy || abs(ddx) > wx) { have = false; continue; }
      int sx, sy;
      esPlot(y * U, (float)homeLon + ddx * U, sx, sy);
      if (have) esMaskLine(esMap + (kind ? ESM_BYTES : 0), px, py, sx, sy);
      px = sx; py = sy; have = true;
    }
  }
}

static uint16_t esColor(int i) {                        // MUF'a göre: 50 / 70 / 144 MHz
  if (!esSure(i)) return greenDim;
  if (esTwo(i)) return uiRgb(255, 90, 90);
  return esMuf(i) >= 70 ? uiRgb(255, 170, 60) : (uint16_t)TFT_YELLOW;
}

static void drawEsMap() {
  uiKutu(ESM_X, ESM_Y, ESM_W, ESM_H, 0, greenDim);
  lcd.setClipRect(ESM_X + 1, ESM_Y + 1, ESM_W - 2, ESM_H - 2);
  if (esMap != nullptr) {
    lcd.drawBitmap(ESM_X, ESM_Y, esMap + ESM_BYTES, ESM_W, ESM_H, greenDark);
    lcd.drawBitmap(ESM_X, ESM_Y, esMap, ESM_W, ESM_H, greenDim);
  }
  esCentre();
  const uint32_t unix = (uint32_t)time(nullptr);
  int x, y, x2, y2;
  for (int i = 0; i < vhfCount; i++) {                  // duyulan yollar
    const VhfSpot& s = vhfSpots[i];
    if (s.ms || s.km < ES_MIN_KM[s.band] || s.km > ES_MAX_KM || (unix > s.unix && unix - s.unix > ES_WINDOW_S)) continue;
    double la1, lo1, la2, lo2;
    if (!gridToLatLon(s.txLoc, la1, lo1) || !gridToLatLon(s.rxLoc, la2, lo2)) continue;
    esPlot((float)la1, (float)lo1, x, y);
    esPlot((float)la2, (float)lo2, x2, y2);
    lcd.drawLine(ESM_X + x, ESM_Y + y, ESM_X + x2, ESM_Y + y2, greenDim);
  }
  esPlot((float)homeLat, (float)homeLon, x, y);
  lcd.drawFastHLine(ESM_X + x - 5, ESM_Y + y, 11, TFT_WHITE);
  lcd.drawFastVLine(ESM_X + x, ESM_Y + y - 5, 11, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextDatum(middle_center);
  for (int i = min((int)esN, ES_ROWS) - 1; i >= 0; i--) {
    esPlot(esCl[i].lat, esCl[i].lon, x, y);
    const uint16_t c = esColor(i);
    const int r = (int)(ES_JOIN_KM / ESM_KM);
    if (esSure(i)) {
      lcd.fillCircle(ESM_X + x, ESM_Y + y, r - 2, c);
      lcd.setTextColor(TFT_BLACK, c);
    } else {
      lcd.drawCircle(ESM_X + x, ESM_Y + y, r - 2, c);
      lcd.setTextColor(green, TFT_BLACK);
    }
    char b[4];
    snprintf(b, sizeof(b), "%d", i + 1);
    lcd.drawString(b, ESM_X + x + 1, ESM_Y + y + 1);
  }
  lcd.clearClipRect();
}

// ---------- Ekran ----------
static void drawEsBody() {
  esCompute();
  char buf[128], g[8];
  lcd.fillRect(MARGIN + 1, 44, 468, 356, TFT_BLACK);
  drawEsMap();
  static const int16_t CX_[6] = {20, 78, 172, 226, 284, 460};
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("CLOUD"), CX_[0], 240);
  lcd.drawString(tr("DISTANCE, DIR."), CX_[1], 240);
  lcd.drawString("foEs", CX_[2], 240);
  lcd.drawString("MUF", CX_[3], 240);
  lcd.drawString(tr("FROM YOU, MHz"), CX_[4], 240);
  lcd.setTextDatum(top_right);
  lcd.drawString(tr("REPORTS"), CX_[5], 240);
  int two = 0, twoAt = 0;
  for (int i = 0; i < esN && i < ES_ROWS; i++) {
    const EsCloud& c = esCl[i];
    const int y = 256 + i * 17;
    const bool sure = esSure(i);
    if (esTwo(i) > two) { two = esTwo(i); twoAt = i; }
    lcd.setTextDatum(top_left);
    lcd.setTextColor(esColor(i), TFT_BLACK);
    maidenhead(c.lat, c.lon, g);
    snprintf(buf, sizeof(buf), "%d %.4s", i + 1, g);
    lcd.drawString(buf, CX_[0], y);
    lcd.setTextColor(sure ? greenBright : greenDim, TFT_BLACK);
    char d[24];
    fmtDistance(d, sizeof(d), c.km);
    snprintf(buf, sizeof(buf), "%s %03d", d, (int)lroundf(c.brg) % 360);
    lcd.drawString(buf, CX_[1], y);
    snprintf(buf, sizeof(buf), "%.1f+", c.foes);
    lcd.drawString(buf, CX_[2], y);
    snprintf(buf, sizeof(buf), "%d+", esMuf(i));
    lcd.drawString(buf, CX_[3], y);
    const int mh = esMufHome(i);
    if (mh == 0) snprintf(buf, sizeof(buf), "%s", tr("out of reach"));
    else { fmtDistance(d, sizeof(d), c.km * 2.0f); snprintf(buf, sizeof(buf), "%d+ > %s", mh, d); }
    lcd.drawString(buf, CX_[4], y);
    lcd.setTextDatum(top_right);
    static const char* const TREND[4] = {"NEW", "RISING", "STEADY", "FADING"};
    if (sure) snprintf(buf, sizeof(buf), "%d %s", c.n, tr(TREND[c.trend]));
    else snprintf(buf, sizeof(buf), "%s", tr("1 REPORT"));
    lcd.drawString(buf, CX_[5], y);
  }
  lcd.setTextDatum(top_center);
  if (esN == 0) {
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(vhfState == VHF_ONLINE ? tr("no Es cloud in the last 30 minutes") : tr("PSK Reporter: connecting..."), 240, 272);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("clouds appear when single-hop 6 m / 2 m signals are heard near you"), 240, 290);
  } else {
    lcd.setTextColor(two ? uiRgb(255, 90, 90) : greenDim, TFT_BLACK);
    if (two == 2) snprintf(buf, sizeof(buf), tr("cloud %d also carries 2 m (144 MHz)"), twoAt + 1);
    else if (two == 1) snprintf(buf, sizeof(buf), tr("cloud %d: short 6 m hop, 2 m (144 MHz) may open"), twoAt + 1);
    else snprintf(buf, sizeof(buf), "%s", tr("no sign of Es on 2 m"));
    lcd.drawString(buf, 240, 346);
  }
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("lowest values from the shortest hop heard, not measured; MUF for 2200 km"), 240, 362);
  lcd.drawString(tr("FROM YOU: highest frequency by this cloud > where it lands"), 240, 375);
  lcd.drawString(tr("data: PSK Reporter (N1DQ, M0LTE) - 2 m rule: IC8TEM"), 240, 388);
}

static void drawEsPage() {
  uiTitle(tr("ES CLOUDS"));
  esCentre();
  esMapBuild();                                         // (konum değişince sayfa yeniden açılır)
  drawEsBody();
  vhfDrawMs = millis();
  uiButton(SET_BACK_X, SATB_Y, 480 - 2 * SET_BACK_X, SATB_H, tr("BACK"), false);
}

static void esTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SATB_Y, 480 - 2 * SET_BACK_X, SATB_H)) showScreen(SCR_HAM_VHFDX);
}

// vhfService'ten: yeni duyum gelince (en çok 3 saniyede bir) ve yarım dakikada bir yeniler; sayfadan çıkınca harita bırakılır
static void esService(uint32_t now) {
  if (screen != SCR_HAM_ES) {
    if (esMap != nullptr) { free(esMap); esMap = nullptr; }
    return;
  }
  const int32_t since = (int32_t)(now - vhfDrawMs);
  if (since > 30000 || (vhfDirty && since > 3000)) {
    vhfDirty = false;
    vhfDrawMs = now;
    drawEsBody();
  }
}

static void memInit_70_vhfdx_es() {
  esCl = (EsCloud*)memTab(sizeof(EsCloud) * ES_MAX);
}
