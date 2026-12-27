// =====================================================================================================
// 76_hava_uyari.ino - tahminden hesaplanan hava uyarısı: kuvvetli rüzgâr, yoğun yağış, don (WEATHER sayfası; 5.77)
//
//   Kaynak : 76_hava.ino'nun aldığı Open-Meteo tahmini; aynı isteğe iki saatlik alan eklendi (hamle, yağış), yeni istek yok.
//   Ölçüt  : önümüzdeki 24 saat (aşağıdaki FW_* sınırları). BUNLAR BU PROJENİN KENDİ SINIRLARIDIR, resmî uyarı değildir;
//            Meteoroloji'nin uyarıları izin istediği için kullanılmaz. Ekranda "not official" yazar.
//   Ayar   : WARN: OFF (varsayılan), SOUND, SILENT (NVS "fcwa"). Her tür için bir kez; tür tahminden kalkınca ve en az
//            12 saat geçince yeniden kurulur. Don yalnızca şu an sıfırın üstündeyse yazılır; soğuk sürdükçe yinelenmez.
//   Dışarıya: fwPend / fwAccept (76: indirme), fwService (76: fcService), fwText (WEATHER sayfası), fwHomeLine (HOME alt satırı).
// =====================================================================================================

enum { FW_WIND = 0, FW_RAIN, FW_FROST, FW_KINDS };
const uint32_t FW_AHEAD_S = 86400, FW_AGAIN_S = 43200;
const int FW_GUST_KMH = 60;                               // hamle, km/h
const int FW_RAIN_HOUR = 100, FW_RAIN_DAY = 300;          // yağış, 0,1 mm: bir saatte ya da 24 saatte
const int FW_FROST_T = 0;                                 // 0,1 °C

struct FwState {                                          // PSRAM
  uint8_t  mode;                                          // FCA_OFF / FCA_SOUND / FCA_SILENT
  uint8_t  pGust[FC_H_N], gust[FC_H_N];                   // km/h
  uint16_t pRain[FC_H_N], rain[FC_H_N];                   // 0,1 mm
  bool     told[FW_KINDS];
  uint32_t toldUnix[FW_KINDS];
  uint32_t alerts;
};
static FwState* fw = nullptr;

static void memInit_76_hava_uyari() {
  fw = (FwState*)memTab(sizeof(FwState));
}

static void fwLoad() {
  Preferences pf;
  pf.begin("airradar", true);
  fw->mode = pf.getUChar("fcwa", FCA_OFF) % 3;
  pf.end();
}

static bool fwOn() {
  return fw->mode != FCA_OFF;
}

static int fwMode() {
  return fw->mode % 3;
}

// İndirme görevi: i. saatin hamlesi (km/h) ve yağışı (mm); yoksa NAN
static void fwPend(int i, float gust, float mm) {
  fw->pGust[i] = isnan(gust) || gust < 0 ? 0 : gust > 255 ? 255 : (uint8_t)lroundf(gust);
  fw->pRain[i] = isnan(mm) || mm < 0 ? 0 : mm > 900 ? 9000 : (uint16_t)lroundf(mm * 10.0f);
}

static void fwAccept() {
  memcpy(fw->gust, fw->pGust, sizeof(fw->gust));
  memcpy(fw->rain, fw->pRain, sizeof(fw->rain));
}

// Tür tahminde var mı. value: hamle km/h, yağış 0,1 mm, sıcaklık 0,1 °C; from: başladığı saat; snow: yağış kar mı
static bool fwFind(int kind, int* value, uint32_t* from, bool* snow) {
  const uint32_t unix = (uint32_t)time(nullptr);
  if (fcFetchedUnix == 0 || unix - fcFetchedUnix > FC_STALE_S) return false;
  int best = kind == FW_FROST ? 999 : 0, sum = 0, code = 0;
  uint32_t first = 0, wet = 0;
  for (int i = 0; i < fcHn; i++) {
    if (fcHt[i] + 3600UL <= unix) continue;
    if (fcHt[i] >= unix + FW_AHEAD_S) break;
    if (kind == FW_WIND) {
      if (fw->gust[i] > best) best = fw->gust[i];
      if (first == 0 && fw->gust[i] >= FW_GUST_KMH) first = fcHt[i];
    } else if (kind == FW_RAIN) {
      sum += fw->rain[i];
      if (fw->rain[i] > best) { best = fw->rain[i]; code = fcHcode[i]; }
      if (wet == 0 && fw->rain[i] >= 5) wet = fcHt[i];
      if (first == 0 && fw->rain[i] >= FW_RAIN_HOUR) first = fcHt[i];
    } else {
      if (fcHtemp[i] < best) best = fcHtemp[i];
      if (first == 0 && fcHtemp[i] <= FW_FROST_T) first = fcHt[i];
    }
  }
  if (kind == FW_RAIN) {
    if (first == 0 && sum >= FW_RAIN_DAY) first = wet;
    best = sum;
  }
  if (value) *value = best;
  if (from) *from = first;
  if (snow) *snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
  return first != 0;
}

// Ekranda gösterilecek mi: açık, tahminde var; don için ayrıca şu an sıfırın üstünde
static bool fwShown(int kind) {
  if (!fwOn() || !fwFind(kind, nullptr, nullptr, nullptr)) return false;
  return kind != FW_FROST || (!isnan(fcCur[0]) && fcCur[0] * 10.0f > FW_FROST_T);
}

// "WIND 75 km/h 14:00 - RAIN 34 mm 18:00 - FROST -3 C 05:00". Dönen: tür sayısı
static int fwText(char* out, size_t cap) {
  int n = 0;
  size_t k = 0;
  out[0] = 0;
  for (int kind = 0; kind < FW_KINDS; kind++) {
    if (!fwShown(kind)) continue;
    int v = 0;
    uint32_t from = 0;
    bool snow = false;
    fwFind(kind, &v, &from, &snow);
    const uint32_t unix = (uint32_t)time(nullptr);
    const time_t tt = (time_t)from;
    struct tm lt;
    localtime_r(&tt, &lt);
    char one[40], when[12];
    if (from <= unix) snprintf(when, sizeof(when), "%s", tr("now"));
    else              snprintf(when, sizeof(when), "%02d:00", lt.tm_hour);
    if (kind == FW_WIND)      snprintf(one, sizeof(one), tr("WIND %d %s %s"), fcWind((float)v), fcWindUnit(), when);
    else if (kind == FW_RAIN) snprintf(one, sizeof(one), snow ? tr("SNOW %d mm %s") : tr("RAIN %d mm %s"), (v + 5) / 10, when);
    else                      snprintf(one, sizeof(one), tr("FROST %d C %s"), (int)lroundf(v / 10.0f), when);
    const int w = snprintf(out + k, cap - k, "%s%s", n ? " - " : "", one);
    if (w < 0 || k + w >= cap) { out[k] = 0; break; }
    k += w;
    n++;
  }
  return n;
}

// HOME'un alt satırı
static bool fwHomeLine(char* out, size_t cap) {
  char t[96];
  if (fwText(t, sizeof(t)) == 0) return false;
  snprintf(out, cap, "%s%s", t, tr(" (forecast)"));
  return true;
}

// fcService'ten, beş saniyede bir ve yeni tahminde
static void fwService() {
  if (!fwOn() || fcFetchedUnix == 0) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix - fcFetchedUnix > FC_STALE_S) return;          // (eski tahmin ne uyarır ne yeniden kurar)
  bool ring = false;
  for (int kind = 0; kind < FW_KINDS; kind++) {
    const bool there = fwFind(kind, nullptr, nullptr, nullptr);
    if (there && !fw->told[kind]) {
      fw->told[kind] = true;
      if (!fwShown(kind) || (fw->toldUnix[kind] != 0 && unix - fw->toldUnix[kind] < FW_AGAIN_S)) continue;
      fw->toldUnix[kind] = unix;
      ring = true;
    } else if (!there) fw->told[kind] = false;
  }
  if (!ring) return;
  fw->alerts++;
  char t[96];
  fwText(t, sizeof(t));
  Serial.printf("Hava uyarisi (tahminden): %s%s\n", t, sndQuietNow() ? ", sessiz saat" : "");
  if (fw->mode != FCA_SOUND || sndQuietNow()) return;
  screenWake();
  if (sndVol > 0 && sndBegin()) for (int k = 0; k < 2; k++) { audioBeep(523, 150); audioBeep(440, 150); }
}

static void fwNext() {
  fw->mode = (uint8_t)(fw->mode == FCA_OFF ? FCA_SOUND : fw->mode == FCA_SOUND ? FCA_SILENT : FCA_OFF);
  if (fw->mode == FCA_SOUND) for (int k = 0; k < FW_KINDS; k++) { fw->told[k] = false; fw->toldUnix[k] = 0; }
  Preferences pf;
  pf.begin("airradar", false);
  pf.putUChar("fcwa", fw->mode);
  pf.end();
}
