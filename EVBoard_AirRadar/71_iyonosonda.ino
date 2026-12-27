// =====================================================================================================
// MODÜL: iyonosonda ve NVIS bant önerisi (HAM RADIO > PROPAGATION > IONOSONDE)          sürüm 5.34
// Ev konumuna yakın iyonosondaların ölçtüğü foF2 (F2 katmanının kritik frekansı) ve MUF(3000 km).
// Bunlardan: yakın mesafe (NVIS, 0-400 km) için en uygun bant ve HF bantlarının kaba durumu.
//
//   Kaynak  : GIRO (Lowell Global Ionospheric Radio Observatory) iyonosondaları; veriyi prop.kc2g.com
//             (KC2G) tek dosyada yayımlıyor: /api/stations.json (yaklaşık 100 kayıt, ~50 kB).
//             GIRO verisi CC BY-NC-SA 4.0 (eğitim ve ticari olmayan kullanım); sayfada kaynak yazar.
//   İZİN    : KC2G bu dosya için kullanım koşulu yayımlamıyor ve GIRO erişimi kendi sitesi için verilmiş.
//             Proje sahibinin kararı (2026-12-13): proje ticari değil, eğitim amaçlı; bu kullanım GIRO'nun
//             lisansına (eğitim ve ticari olmayan kullanım, kaynak gösterme) uyar, sayfa açıktır.
//             KC2G_API_ALLOWED 0 ile derlenirse HİÇ bağlanılmaz ve sayfa nedenini yazar (ticari bir
//             kullanım söz konusu olursa ya da servis itiraz ederse böyle kapatılır).
//   Sıklık  : yalnızca bu sayfa açıkken, 30 dakikada bir (veri tasarrufunda 90 dakika), hata olursa
//             10 dakika sonra, konum değişirse bir dakika sonra. UPDATE düğmesi en çok dakikada bir.
//   Hesap   : 3 saatten eski, güven puanı düşük (cs < 40) ya da foF2'si olmayan ölçüm kullanılmaz.
//             1500 km içindeki istasyonların uzaklığa göre ağırlıklı ortalaması (ağırlık 1 / (km + 100)^2);
//             1500 km içinde yoksa en yakın taze istasyon, ekranda "uzak" notuyla.
//   Bantlar : LUF tahmini (güneş yüksekliği, SFI, Kp'den kaba; ölçüm değildir) < f <= 0,85 foF2 NVIS;
//             foF2 < f <= MUF(3000) yalnızca uzak mesafe (atlama bölgesi); MUF üstü kapalı.
//
// Ana dosyayla bağlantısı: ionoJob bayrağı ve ionoRun (indirme görevi), ionoService (loop), ionoTick,
// drawIono / ionoTap (SCR_IONO), ionoTileHint (PROPAGATION kutusu). SFI / Kp (propSfi, propKp) ve
// X-ışını satırı (propXrayLine) ana dosyadan okunur; bu sayfa NOAA'ya ayrıca istek yapmaz.
// =====================================================================================================

#ifndef KC2G_API_ALLOWED
#define KC2G_API_ALLOWED 1
#endif
#define IONO_URL "https://prop.kc2g.com/api/stations.json"
const int      IONO_KEEP = 6;                             // listede gösterilen en yakın taze istasyon
const float    IONO_RADIUS_KM = 1500.0f;
const uint32_t IONO_STALE_S = 10800, IONO_PAGE_S = 1800, IONO_RETRY_S = 600;
const int      IONO_BANDS = 10;
static const char* const IONO_BAND[IONO_BANDS] = {"160", "80", "60", "40", "30", "20", "17", "15", "12", "10"};
static const float IONO_MHZ[IONO_BANDS] = {1.85f, 3.65f, 5.36f, 7.10f, 10.12f, 14.15f, 18.11f, 21.20f, 24.94f, 28.50f};
enum { IB_ABS = 0, IB_LOW_EDGE, IB_NVIS, IB_NVIS_EDGE, IB_DX, IB_DX_EDGE, IB_CLOSED };
const int IONO_LIST_Y = 268, IONO_LIST_DY = 15;

struct IonoStn {
  char     name[22], code[6];
  float    km, brg, fof2, mufd, hmf2;                     // mufd / hmf2 yoksa NAN
  uint32_t unix;
};
static IonoStn* ionoStn = nullptr;   // 5.52: PSRAM (memInit)
static IonoStn* ionoPendStn = nullptr;   // 5.52: PSRAM (memInit)
static int      ionoN = 0, ionoPendN = 0;                 // listedeki istasyon
static int      ionoUsed = 0, ionoPendUsed = 0;           // ortalamaya giren (1500 km içinde)
static int      ionoTotal = 0, ionoPendTotal = 0;         // dosyadaki kayıt
static float    ionoFof2 = NAN, ionoMuf = NAN, ionoHm = NAN, ionoPendFof2 = NAN, ionoPendMuf = NAN, ionoPendHm = NAN;
static int      ionoHttp = 0, ionoPendHttp = 0;
static volatile bool ionoReady = false;
static bool     ionoBusy = false;
static bool     ionoAllowed = KC2G_API_ALLOWED != 0;      // (benzetim sınamaları açıp kapatır)
static uint32_t ionoFetchedUnix = 0, ionoTriedUnix = 0;
static float    ionoLat = 0, ionoLon = 0;                 // istenen yer (görev bunu okur)

// ---------- İndirme (çekirdek 0, TileBufLock alınmış) ----------
static void ionoRun() {
  ionoPendHttp = 0;
  ionoPendN = ionoPendUsed = ionoPendTotal = 0;
  ionoPendFof2 = ionoPendMuf = ionoPendHm = NAN;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { ionoPendHttp = -1; ionoReady = true; return; }
  size_t len = 0;
  const int code = satDownload(IONO_URL, len);
  if (code != HTTP_CODE_OK) { ionoPendHttp = code != 0 ? code : -1; ionoReady = true; return; }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(196608);
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len) || !doc.is<JsonArrayConst>()) { ionoPendHttp = -2; ionoReady = true; return; }
  const uint32_t unix = (uint32_t)time(nullptr);
  double wF = 0, sF = 0, wM = 0, sM = 0, wH = 0, sH = 0;
  for (JsonVariantConst rec : doc.as<JsonArrayConst>()) {
    ionoPendTotal++;
    JsonVariantConst st = rec["station"];
    double la, lo, f, m = 0, h = 0, cs = 0;
    if (st.isNull() || !propNumber(st["latitude"], la) || !propNumber(st["longitude"], lo) || !propNumber(rec["fof2"], f)) continue;
    if (lo > 180.0) lo -= 360.0;                          // (dosyada boylam 0..360 doğu)
    if (la < -90.0 || la > 90.0 || lo < -180.0 || lo > 180.0 || f < 1.0 || f > 25.0) continue;
    const uint32_t t = isoUtcToUnix(rec["time"] | "");
    if (t == 0 || t > unix + 3600UL || (t < unix && unix - t > IONO_STALE_S)) continue;      // eski (ya da saati bozuk) ölçüm
    if (propNumber(rec["cs"], cs) && cs >= 0.0 && cs < 40.0) continue;                         // otomatik okumanın güven puanı düşük
    const bool hasM = propNumber(rec["mufd"], m) && m >= f && m < 60.0;
    const bool hasH = propNumber(rec["hmf2"], h) && h > 120.0 && h < 700.0;
    const float km = distanceKm(ionoLat, ionoLon, la, lo);
    if (km <= IONO_RADIUS_KM) {
      const double w = 1.0 / (((double)km + 100.0) * ((double)km + 100.0));
      wF += w; sF += w * f;
      if (hasM) { wM += w; sM += w * m; }
      if (hasH) { wH += w; sH += w * h; }
      ionoPendUsed++;
    }
    // En yakın IONO_KEEP istasyon, yakından uzağa
    int at;
    if (ionoPendN < IONO_KEEP) at = ionoPendN++;
    else if (km < ionoPendStn[IONO_KEEP - 1].km) at = IONO_KEEP - 1;
    else continue;
    while (at > 0 && ionoPendStn[at - 1].km > km) { ionoPendStn[at] = ionoPendStn[at - 1]; at--; }
    IonoStn& s = ionoPendStn[at];
    snprintf(s.name, sizeof(s.name), "%.21s", (const char*)(st["name"] | "?"));
    snprintf(s.code, sizeof(s.code), "%.5s", (const char*)(st["code"] | ""));
    for (char* c = s.name; *c; c++) if ((uint8_t)*c < 32 || (uint8_t)*c > 126) *c = '?';       // (ekran yazı tipi yalnızca ASCII)
    s.km = km;
    s.brg = bearingDeg(ionoLat, ionoLon, la, lo);
    s.fof2 = (float)f;
    s.mufd = hasM ? (float)m : NAN;
    s.hmf2 = hasH ? (float)h : NAN;
    s.unix = t;
  }
  if (ionoPendUsed > 0) {
    ionoPendFof2 = (float)(sF / wF);
    if (wM > 0) ionoPendMuf = (float)(sM / wM);
    if (wH > 0) ionoPendHm = (float)(sH / wH);
  } else if (ionoPendN > 0) {                             // 1500 km içinde yok: en yakın taze istasyon (ekranda not düşülür)
    ionoPendFof2 = ionoPendStn[0].fof2;
    ionoPendMuf = ionoPendStn[0].mufd;
    ionoPendHm = ionoPendStn[0].hmf2;
  }
  Serial.printf("Iyonosonda: %d kayit, %d taze, %d ortalamada, foF2 %.1f MUF %.1f\n", ionoPendTotal, ionoPendN, ionoPendUsed, ionoPendFof2, ionoPendMuf);
  ionoReady = true;
}

static void ionoRequest() {
  if (!ionoAllowed || ionoBusy || rptBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || wifiSetupActive) return;
  ionoLat = homeLat;
  ionoLon = homeLon;
  ionoTriedUnix = (uint32_t)time(nullptr);
  ionoBusy = true;
  ionoJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// ---------- Hesap ----------
// Kaba LUF tahmini (MHz). Gündüz D katmanı emilimi güneş yüksekliği ve güneş etkinliğiyle artar; gece gürültü sınırı.
// Ölçüm değildir: ekranda "est." diye yazar. SFI yoksa orta düzey varsayılır.
static float ionoLufEst() {
  double az, el;
  sunAzEl((double)time(nullptr), homeLat, homeLon, az, el);
  float luf = 2.0f;
  if (el > 0.0) {
    float r = isnan(propSfi) ? 50.0f : (propSfi - 67.0f) / 0.97f;      // SFI -> yaklaşık leke sayısı
    if (r < 0.0f) r = 0.0f;
    if (r > 250.0f) r = 250.0f;
    luf += 2.0f * powf((float)sin(el * SAT_DEG), 0.375f) * sqrtf(1.0f + 0.0037f * r);
  }
  const float kp = propKpCount > 0 ? propKp[propKpCount - 1] : NAN;
  if (!isnan(kp) && kp > 4.0f) luf += 0.3f * (kp - 4.0f);
  return luf;
}

// Bir frekansın durumu (fo: foF2, muf: MUF(3000), luf: LUF tahmini; hepsi MHz)
static int ionoBandState(float f, float fo, float muf, float luf) {
  if (isnan(muf) || muf < fo) muf = fo;
  if (f > muf) return IB_CLOSED;
  if (f < 0.85f * luf) return IB_ABS;
  if (f < luf) return IB_LOW_EDGE;
  if (f <= 0.85f * fo) return IB_NVIS;
  if (f <= fo) return IB_NVIS_EDGE;
  if (f <= 0.85f * muf) return IB_DX;
  return IB_DX_EDGE;
}

// En iyi NVIS bandı: LUF tahmininin üstünde ve foF2'nin %85'inin altındaki en yüksek bant.
// Dönüş: bant dizini (yoksa -1). also: bir alttaki uygun bant (yoksa -1). edge: yalnızca sınırda bir bant bulundu.
static int ionoNvisBest(float fo, float muf, float luf, int* also, bool* edge) {
  int best = -1, second = -1, mar = -1;
  for (int i = 0; i < IONO_BANDS; i++) {
    const int s = ionoBandState(IONO_MHZ[i], fo, muf, luf);
    if (s == IB_NVIS) { second = best; best = i; }
    else if (s == IB_NVIS_EDGE || (s == IB_LOW_EDGE && IONO_MHZ[i] <= fo)) mar = i;
  }
  if (also) *also = second;
  if (edge) *edge = best < 0 && mar >= 0;
  return best >= 0 ? best : mar;
}

static bool ionoHasData() {
  const uint32_t unix = (uint32_t)time(nullptr);
  return ionoFetchedUnix != 0 && ionoN > 0 && !isnan(ionoFof2) && unix - ionoFetchedUnix <= IONO_STALE_S;
}

// PROPAGATION kutusunun alt yazısı
static void ionoTileHint(char* out, size_t cap) {
  if (!ionoAllowed) { snprintf(out, cap, tr("not enabled yet")); return; }
  if (!ionoHasData()) { snprintf(out, cap, tr("foF2, MUF, NVIS band")); return; }
  bool edge = false;
  const int b = ionoNvisBest(ionoFof2, ionoMuf, ionoLufEst(), nullptr, &edge);
  if (b >= 0) snprintf(out, cap, "foF2 %.1f, NVIS %s m%s", ionoFof2, IONO_BAND[b], edge ? "?" : "");
  else snprintf(out, cap, "foF2 %.1f MHz", ionoFof2);
}

// ---------- Sayfa ----------
static void drawIonoBody() {
  char buf[112], a[12], d[16];
  lcd.fillRect(MARGIN + 1, 44, 468, MB_Y - 46, TFT_BLACK);
  lcd.setTextDatum(top_center);
  if (!ionoAllowed) {
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(tr("NOT ENABLED IN THIS BUILD"), 240, 120);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(tr("This page shows foF2 and MUF measured by ionosondes near you and the"), 240, 160);
    lcd.drawString(tr("best band for short range (NVIS). The measurements belong to GIRO"), 240, 174);
    lcd.drawString(tr("(CC BY-NC-SA 4.0) and are published in one file by prop.kc2g.com."), 240, 188);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("This build was made with the data source switched off"), 240, 212);
    lcd.drawString(tr("(KC2G_API_ALLOWED 0), so HamDeck does not connect to it."), 240, 226);
    return;
  }
  const uint32_t unix = (uint32_t)time(nullptr);
  if (ionoFetchedUnix == 0 || ionoN == 0) {
    lcd.setTextSize(2);
    lcd.setTextColor(ionoHttp != 0 || (ionoFetchedUnix != 0 && ionoN == 0) ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
    if (WiFi.status() != WL_CONNECTED) snprintf(buf, sizeof(buf), tr("NO WIFI"));
    else if (ionoBusy) snprintf(buf, sizeof(buf), tr("LOADING IONOSONDES..."));
    else if (ionoHttp != 0) snprintf(buf, sizeof(buf), tr("DOWNLOAD FAILED (%d)"), ionoHttp);
    else if (ionoFetchedUnix != 0) snprintf(buf, sizeof(buf), tr("NO FRESH MEASUREMENT"));
    else snprintf(buf, sizeof(buf), tr("WAITING"));
    lcd.drawString(buf, 240, 180);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    if (ionoFetchedUnix != 0 && ionoN == 0 && ionoHttp == 0) lcd.drawString(tr("no ionosonde has reported in the last three hours"), 240, 210);
    return;
  }
  const float luf = ionoLufEst();
  const bool far = ionoUsed == 0;
  // foF2 ve MUF kutuları
  uiKutu(20, 48, 215, 74, 0, greenDim);
  uiKutu(245, 48, 215, 74, 0, greenDim);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("foF2 - CRITICAL FREQUENCY, MHz"), 127, 53);
  lcd.drawString(tr("MUF FOR 3000 km PATHS, MHz"), 352, 53);
  lcd.setTextSize(5);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.1f", ionoFof2);
  lcd.drawString(buf, 127, 72);
  if (isnan(ionoMuf)) snprintf(buf, sizeof(buf), "--"); else snprintf(buf, sizeof(buf), "%.1f", ionoMuf);
  lcd.drawString(buf, 352, 72);
  // Açıklama satırı
  lcd.setTextSize(1);
  lcd.setTextColor(far ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
  fmtDistance(d, sizeof(d), ionoStn[0].km);
  if (far) snprintf(buf, sizeof(buf), tr("nearest fresh ionosonde is %s away (%.16s): rough guide only"), d, ionoStn[0].name);
  else if (ionoUsed == 1) snprintf(buf, sizeof(buf), tr("from one ionosonde within 1500 km: %.21s, %s"), ionoStn[0].name, d);
  else snprintf(buf, sizeof(buf), tr("weighted from %d ionosondes within 1500 km, nearest %.16s %s"), ionoUsed, ionoStn[0].name, d);
  lcd.drawString(buf, 240, 128);
  lcd.setTextColor(green, TFT_BLACK);
  if (isnan(ionoHm)) snprintf(buf, sizeof(buf), tr("LUF est. %.1f MHz (from sun height, SFI, Kp; not measured)"), luf);
  else snprintf(buf, sizeof(buf), tr("hmF2 %d km - LUF est. %.1f MHz (from sun height, SFI, Kp; not measured)"), (int)lroundf(ionoHm), luf);
  lcd.drawString(buf, 240, 142);
  // NVIS önerisi
  int also = -1;
  bool edge = false;
  const int best = ionoNvisBest(ionoFof2, ionoMuf, luf, &also, &edge);
  lcd.setTextSize(2);
  if (best < 0) { snprintf(buf, sizeof(buf), tr("NVIS: NO BAND OPEN NOW")); lcd.setTextColor(uiRgb(255, 110, 110), TFT_BLACK); }
  else if (edge) { snprintf(buf, sizeof(buf), tr("NVIS: %s m, MARGINAL"), IONO_BAND[best]); lcd.setTextColor(TFT_YELLOW, TFT_BLACK); }
  else if (also >= 0) { snprintf(buf, sizeof(buf), tr("NVIS: %s m (ALSO %s m)"), IONO_BAND[best], IONO_BAND[also]); lcd.setTextColor(greenBright, TFT_BLACK); }
  else { snprintf(buf, sizeof(buf), "NVIS: %s m", IONO_BAND[best]); lcd.setTextColor(greenBright, TFT_BLACK); }
  lcd.drawString(buf, 240, 160);
  // Bant kutuları
  for (int i = 0; i < IONO_BANDS; i++) {
    const int x = 20 + i * 44, y = 186;
    const int s = ionoBandState(IONO_MHZ[i], ionoFof2, ionoMuf, luf);
    uint16_t bg, fg;
    const char* w;
    switch (s) {
      case IB_NVIS:      bg = uiRgb(0, 96, 32);   fg = greenBright;           w = "NVIS";  break;
      case IB_NVIS_EDGE: bg = uiRgb(104, 84, 0);  fg = TFT_YELLOW;            w = "nvis?"; break;
      case IB_DX:        bg = uiRgb(0, 60, 96);   fg = TFT_CYAN;              w = "DX";    break;
      case IB_DX_EDGE:   bg = uiRgb(104, 84, 0);  fg = TFT_YELLOW;            w = "dx?";   break;
      case IB_LOW_EDGE:  bg = uiRgb(104, 84, 0);  fg = TFT_YELLOW;            w = "abs?";  break;
      case IB_ABS:       bg = uiRgb(116, 22, 22); fg = uiRgb(255, 110, 110);  w = "abs";   break;
      default:           bg = uiRgb(116, 22, 22); fg = uiRgb(255, 110, 110);  w = "--";    break;
    }
    lcd.fillRoundRect(x + 1, y, 42, 38, 4, bg);
    lcd.setTextDatum(top_center);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, bg);
    lcd.drawString(IONO_BAND[i], x + 22, y + 4);
    lcd.setTextSize(1);
    lcd.setTextColor(fg, bg);
    lcd.drawString(w, x + 22, y + 25);
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("NVIS: short range, 0-400 km     DX: long paths only (foF2 to MUF)"), 240, 229);
  lcd.drawString(tr("abs: below the LUF estimate (absorbed by day)     --: above the MUF"), 240, 241);
  // Yakındaki iyonosondalar
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("IONOSONDE              DISTANCE     foF2    MUF    hmF2     AGE"), 20, IONO_LIST_Y - 13);
  for (int r = 0; r < ionoN; r++) {
    const IonoStn& s = ionoStn[r];
    const int y = IONO_LIST_Y + r * IONO_LIST_DY;
    axFmtAge(s.unix, a, sizeof(a));
    fmtDistance(d, sizeof(d), s.km);
    lcd.setTextColor(s.km <= IONO_RADIUS_KM ? green : greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%8s %-3s  %5.1f  ", d, compass16(s.brg), s.fof2);
    if (isnan(s.mufd)) appendf(buf, sizeof(buf), "   --  "); else appendf(buf, sizeof(buf), "%5.1f  ", s.mufd);
    if (isnan(s.hmf2)) appendf(buf, sizeof(buf), "   --  "); else appendf(buf, sizeof(buf), "%4d km", (int)lroundf(s.hmf2));
    appendf(buf, sizeof(buf), " %6s", a);
    lcd.drawTablo(buf, 20 + 21 * 6, y);
    snprintf(buf, sizeof(buf), "%-21.21s", s.name);
    lcd.drawString(buf, 20, y);
  }
  // X-ışını uyarısı (varsa) ya da not
  char xr[112];
  const int xl = propXrayLine(xr, sizeof(xr));
  lcd.setTextDatum(top_center);
  if (xl >= 2) { lcd.setTextColor(xl >= 3 ? uiRgb(255, 110, 110) : (uint16_t)TFT_YELLOW, TFT_BLACK); lcd.drawString(xr, 240, 366); }
  else { lcd.setTextColor(greenDim, TFT_BLACK); lcd.drawString(tr("MUF is for 3000 km paths; shorter paths have a lower limit. Not a forecast."), 240, 366); }
  // Kaynak
  const uint32_t ageMin = unix > ionoFetchedUnix ? (unix - ionoFetchedUnix) / 60 : 0;
  uint16_t color = green;
  if (ionoBusy) snprintf(buf, sizeof(buf), tr("GIRO ionosondes via prop.kc2g.com: downloading..."));
  else if (ionoHttp != 0) { snprintf(buf, sizeof(buf), tr("GIRO (CC BY-NC-SA 4.0) via prop.kc2g.com - %lu min ago, last try failed (%d)"), (unsigned long)ageMin, ionoHttp); color = TFT_YELLOW; }
  else { snprintf(buf, sizeof(buf), tr("Ionosonde data: GIRO (CC BY-NC-SA 4.0) via prop.kc2g.com - %lu min ago"), (unsigned long)ageMin); if (ageMin > 90) color = TFT_YELLOW; }
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 381);
}

static void drawIono() {
  uiTitle(tr("IONOSONDE / NVIS"));
  drawIonoBody();
  if (ionoAllowed) uiButton(PRB_UPD_X, MB_Y, PRB_UPD_W, MB_H, tr("UPDATE"), ionoBusy);
  uiButton(PRB_BACK_X, MB_Y, PRB_BACK_W, MB_H, tr("BACK"), false);
}

// ---------- Ana döngü ----------
static void ionoService(uint32_t now) {
  (void)now;
  if (ionoReady) {
    ionoReady = false;
    ionoBusy = false;
    ionoHttp = ionoPendHttp;
    if (ionoPendHttp == 0) {
      memcpy(ionoStn, ionoPendStn, (sizeof(IonoStn) * (IONO_KEEP)));
      ionoN = ionoPendN;
      ionoUsed = ionoPendUsed;
      ionoTotal = ionoPendTotal;
      ionoFof2 = ionoPendFof2;
      ionoMuf = ionoPendMuf;
      ionoHm = ionoPendHm;
      ionoFetchedUnix = (uint32_t)time(nullptr);
    }
    if (screen == SCR_IONO) drawIono();
  }
  if (!ionoAllowed || screen != SCR_IONO) return;
  static uint32_t lastKickMs = 0;                        // görev başka işteyken iş bekliyorsa iki saniyede bir hatırlat
  if (ionoJob && !rptReady && fetchTaskHandle != nullptr && millis() - lastKickMs >= 2000UL) { lastKickMs = millis(); xTaskNotifyGive(fetchTaskHandle); }
  if (ionoBusy) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  uint32_t gap = ionoHttp != 0 ? IONO_RETRY_S : IONO_PAGE_S;
  if (ionoHttp == 0 && wifiMetered) gap *= 3;            // veri tasarrufu
  const bool moved = ionoFetchedUnix != 0 && (fabs(ionoLat - homeLat) > 0.5 || fabs(ionoLon - homeLon) > 0.5);
  if (unix > 1700000000UL && (ionoTriedUnix == 0 || unix - ionoTriedUnix >= gap || (moved && unix - ionoTriedUnix >= 60))) {
    ionoRequest();
    if (ionoBusy) drawIono();
  }
}

// Saniyede bir: dakikada bir yenile (yaşlar, güneş yüksekliğiyle LUF tahmini)
static void ionoTick() {
  static uint32_t lastMs = 0;
  const uint32_t now = millis();
  if (now - lastMs < 60000UL) return;
  lastMs = now;
  if (!ionoBusy) drawIonoBody();
}

static void ionoTap(int x, int y) {
  if (inRect(x, y, PRB_BACK_X, MB_Y, PRB_BACK_W, MB_H)) { showScreen(SCR_HAM_PROP); return; }   // 5.49: HF INDICES sayfasından açılır
  if (ionoAllowed && inRect(x, y, PRB_UPD_X, MB_Y, PRB_UPD_W, MB_H)) {
    const uint32_t unix = (uint32_t)time(nullptr);
    if (ionoTriedUnix == 0 || unix - ionoTriedUnix >= 60) { ionoRequest(); drawIono(); }             // elle: dakikada en çok bir
  }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_71_iyonosonda() {
  static_assert(std::is_trivially_copyable<IonoStn>::value, "IonoStn PSRAM'e sifirlanarak konur");
  ionoStn = (IonoStn*)memTab((sizeof(IonoStn) * (IONO_KEEP)));
  static_assert(std::is_trivially_copyable<IonoStn>::value, "IonoStn PSRAM'e sifirlanarak konur");
  ionoPendStn = (IonoStn*)memTab((sizeof(IonoStn) * (IONO_KEEP)));
}