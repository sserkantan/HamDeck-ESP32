// 67_balon_takip.ino - tek bir balonu canlı izleme: yere inen sondayı bulmak için (v5.40)
//
// BALLOONS sayfasında bir balon satırına dokununca açılır (SCR_SONDE_TRACK). TRACK açılınca cihaz YALNIZCA o balonun
// verisini SondeHub'ın canlı akışından alır. Bu, SondeHub'ın kendi önerdiği yoldur (API sayfası: düzenli sorgu yapmayın,
// canlı veri için WebSocket üzerinden MQTT akışını kullanın):
//   1) GET https://api.v2.sondehub.org/sondes/websocket  -> akışın (imzalı) wss:// adresi; her bağlantı denemesinde bir kez
//   2) o adrese şifreli WebSocket ("mqtt" alt protokolü), üstünde MQTT 3.1.1
//   3) tek konuya abonelik: "sondes/<seri no>" (amatör balon: "amateur/<çağrı adı>")
// Hiçbir şey gönderilmez (yalnızca CONNECT, SUBSCRIBE, PINGREQ). Bağlantı koparsa en erken ST_RETRY_MS sonra yeniden
// denenir; art arda ST_MAX_FAILS hata olursa izleme kendiliğinden kapanır. DMR modunda (şifreli ses akışı belleği
// kullanırken) bağlantı bekletilir. İzleme en çok ST_MAX_TRACK_S sürer.
//
// Gelen her ölçüm 66_planor_balon.ino'daki sondes[] satırına da yazılır: liste ve radar canlı değeri gösterir.
// İniş tahmini KABADIR: alçalma hızı, hava yoğunluğuyla (standart atmosfer, ölçek yüksekliği 7,2 km) yere kadar
// yavaşlatılır. Yer yüksekliği olarak ev konumunun yüksekliği alınır (bilinmiyorsa deniz düzeyi). SondeHub'ın tahmin
// servisi kullanılmaz.
//   * İzlenmeyen balon: rüzgâr (son yatay hız ve yön) sabit sayılır. Ekranda "rough" diye yazar.
//   * İzlenen balon (v5.41): balonun KENDİ ölçtüğü rüzgâr kullanılır. Gelen her ölçümün yatay hızı ve yönü, 500 m'lik
//     yükseklik katmanlarına (0-40 km) yazılır; alçalırken her katmandan o katmanın rüzgârıyla geçilir. Katman
//     ölçülmemişse (izleme geç açıldı) en yakın ölçülmüş katmanın rüzgârı alınır; ekranda yolun yüzde kaçının
//     ölçülmüş olduğu yazar. Alçalma hızı deniz düzeyine indirgenip yumuşatılır (tek ölçümün gürültüsü tahmini sallamasın).
// Uçuş geçmişi (v5.41): izlenen balonun konumları en az 10 sn arayla PSRAM'de tutulur (ST_HIST_MAX kayıt; dolunca
// yarıya seyreltilir ve aralık iki katına çıkar). Radarda iz (yükseliş mavi, alçalış sarı), patlama noktası ve
// tahmini iniş yeri; sayfada GRAPH görünümünde yükseklik-zaman eğrisi bu geçmişten çizilir. Geçmiş yalnızca izleme
// sürerken birikir; cihaz kapanınca silinir. SondeHub'dan geçmiş İSTENMEZ (yeni bir istek türü eklenmedi).
// SondeHub'ın kendi tahmini (v5.42): GET /predictions?vehicles=<seri> (amatör: /amateur/predictions) o balonun tahmini
// yolunu verir (gerçek rüzgâr modeliyle; yükseliyorsa patlama ve iniş, alçalıyorsa iniş). YALNIZCA KULLANICI İSTEYİNCE
// sorulur: TRACK açılınca bir kez ve sayfada tahmin alanına dokununca; aynı balon için en çok SP_MIN_GAP_S'de bir.
// Kendiliğinden ya da düzenli sorulmaz (SondeHub düzenli sorgu istemiyor). Cevap her zaman gzip'lidir (64_gzip.ino açar).
// Tahmin yolundan her katmanın MODEL rüzgârı da çıkarılır: bizim ölçmediğimiz katmanlarda (izleme geç açıldıysa) kendi
// tahminimiz onu kullanır. Sıra: katmanın kendi ölçümü > model rüzgârı > en yakın ölçülmüş katman > şimdiki rüzgâr.
// SondeHub'dan uçuş geçmişi istenmez: tek balon için saniyede bir ölçüm döner (megabaytlar), bu cihaza uygun değil.
// Ölçümler ve hava profili (v5.43): akıştaki sıcaklık, nem, basınç, pil ve uydu sayısı sayfada gösterilir. 6000 m'nin
// altındaki sıcaklık ve nem ölçümleri 50 m'lik katmanlarda biriktirilir (yükselirken de alçalırken de); bunlardan
// kırılma indisi N = 77,6 P/T + 3,73e5 e/T^2 ve M = N + 0,157 h (h metre) hesaplanır. M'nin yükseklikle AZALDIĞI katman
// kanaldır (duct: dN/dh < -157 N/km); -79 N/km'den dik gradyan "güçlü kırılma" diye bildirilir. Basınç ölçülmediyse
// standart atmosferden alınır. Sonuç GRAPH > AIR PROFILE görünümünde ve 6 saat boyunca HAM RADIO > OPENINGS
// sayfasında not olarak durur. Bu, balonun geçtiği yerdeki tek bir sondajdır; hangi bandın taşınacağı HESAPLANMAZ.
// Durum satırı (v5.43): izleme sürerken HOME ekranının altında ve radarın alt kenarında tek satır (stStatusText).
// APRS (v5.43): izlenen balon APRS-IS'ten de duyuluyorsa konumları aynı yoldan (stApply) kayda girer.
// Uyarılar (ses, sessiz saatlere uyar): yükselirken izlenen balon patlayınca bir kez; alçalırken tahmini iniş
// ST_ALERT_KM içindeyse bir kez; alçalırken sinyal ST_LOST_MS boyunca kesilince (yere inmiş sayılır) bir kez.

#define ST_WS_URL "https://api.v2.sondehub.org/sondes/websocket"
const size_t   ST_BUF = 6144;                           // bir MQTT paketinin gövdesi (ölçümler 1-2 KB)
const uint32_t ST_RETRY_MS = 60000UL, ST_PING_MS = 60000UL, ST_SILENT_MS = 180000UL, ST_LOST_MS = 120000UL, ST_PARSE_GAP_MS = 400UL;
const uint32_t ST_MAX_TRACK_S = 6UL * 3600UL;
const int      ST_MAX_FAILS = 5, ST_ALERT_KM = 100;
enum { ST_OFF = 0, ST_CONNECTING, ST_ONLINE };
enum { STP_UNKNOWN = 0, STP_ASCENT, STP_DESCENT, STP_LANDED };

static WiFiClientSecure stClient;
static volatile int  stState = ST_OFF;
static volatile bool stConnDone = false;                // bağlantı denemesi bitti (sonucu stState ve stHttp'de)
static bool     stOn = false;                           // izleme açık mı
static char     stSerial[12] = "", stType[12] = "";
static bool     stAmateur = false;
static char     stPage[12] = "";                        // sayfada gösterilen balonun seri numarası (liste yenilenince sırası değişebilir)
static SondeRec stLive;                                 // izlenen balonun son ölçümü (liste yenilenince kaybolmasın)
static bool     stHaveLive = false;
static uint8_t  stQr = 0;                               // sayfada QR kod görünümü: 0 kapalı, 1 son duyulan yer, 2 kaba iniş tahmini
static int      stHttp = 0, stFails = 0;                // son bağlantı denemesinin sonucu; art arda hata
static uint32_t stNextTryMs = 0, stLastRxMs = 0, stPingMs = 0, stOnlineMs = 0, stParseMs = 0, stStartUnix = 0, stDrawMs = 0;
static bool     stSubscribed = false, stDirty = false;
static uint32_t stFrames = 0;
static float    stMaxAltM = NAN;
static int      stPhase = STP_UNKNOWN;
static bool     stAlertedDesc = false, stAlertedLost = false;
static bool     stSigLost = false;                       // 5.51.1: alçalırken sinyal kesildi ama yere inmiş sayılmak için erken (ya da akış kopuk)
static uint32_t stLastFrameMs = 0;                      // son ölçümün geldiği an (millis)
// WebSocket çerçeve çözücü ve MQTT paket çözücü durumu
static uint8_t  stWsStage = 0, stWsOp = 0, stWsLenBytes = 0, stWsMaskLeft = 0;
static uint32_t stWsLeft = 0;
static bool     stWsMasked = false;
static uint8_t  stWsMask[4], stWsMaskPos = 0;
static uint8_t  stMqStage = 0, stMqHdr = 0, stMqLenShift = 0;
static uint32_t stMqLeft = 0, stMqLen = 0;
static char*    stBuf = nullptr;                        // PSRAM
static size_t   stBufLen = 0;
static bool     stMqSkip = false;
// Uçuş geçmişi ve rüzgâr profili (v5.41)
const int      ST_HIST_MAX = 720;                       // konum geçmişi (PSRAM, 17 KB); dolunca yarıya seyreltilir
const uint32_t ST_HIST_GAP_S = 10;                      // iki kayıt arasındaki en az süre (seyreltildikçe iki katına çıkar)
const int      ST_LAYERS = 80;                          // rüzgâr katmanları: 0-40 km
const float    ST_LAYER_M = 500.0f;
struct StPt { uint32_t unix; float lat, lon, xe, yn; int32_t altM; };            // xe, yn: evden doğuya / kuzeye km (radar için)
static StPt*    stHist = nullptr;
static int      stHistN = 0;
static uint32_t stHistGapS = ST_HIST_GAP_S;
static char     stHistSerial[12] = "";                  // geçmiş ve rüzgâr profili hangi balonun
static double   stHistHomeLat = 0, stHistHomeLon = 0;   // xe, yn hangi ev konumuna göre hesaplandı
static float* stWe = nullptr;       // katmanın rüzgârı (m/sn; doğuya, kuzeye): ölçümlerin ortalaması
static float* stWn = nullptr;   // 5.52: PSRAM (memInit)
static uint16_t* stWc = nullptr;                        // katmandaki ölçüm sayısı (0: ölçülmedi)
static float    stSinkSl = NAN;                         // deniz düzeyine indirgenmiş alçalma hızı (m/sn), yumuşatılmış
static bool     stBurst = false;                        // yükselirken izlendi ve patladığı görüldü
static float    stTopLat = NAN, stTopLon = NAN, stTopXe = 0, stTopYn = 0;        // en yüksek noktanın yeri
static uint32_t stTopUnix = 0, stTurnUnix = 0;          // en yüksek noktanın zamanı; alçalmanın başı (0: alçalmıyor)
static bool     stEstOk = false;                        // radar ve grafik için saklanan iniş tahmini
static float    stEstLat = 0, stEstLon = 0, stEstXe = 0, stEstYn = 0;
static uint32_t stEstEta = 0, stEstUnix = 0;
static int      stEstCover = 0;
static uint8_t  stGraph = 0;                            // sayfada grafik görünümü: 0 kapalı, 1 uçuş profili, 2 hava profili
// Hava profili ve kanallaşma (v5.43)
const int      SA_BINS = 120;                           // 0-6000 m, 50 m'lik katmanlar
const float    SA_BIN_M = 50.0f;
const uint32_t SD_VALID_S = 6UL * 3600UL;               // sonuç bu kadar süre OPENINGS sayfasında durur
struct StAir { float t[SA_BINS], rh[SA_BINS], p[SA_BINS]; uint8_t n[SA_BINS], np[SA_BINS]; };
static StAir*   stAir = nullptr;                        // katman ortalamaları (PSRAM)
enum { SD_NONE = 0, SD_NO_DUCT, SD_STRONG, SD_DUCT };   // veri yetersiz / kanal yok / güçlü kırılma / kanal
static uint8_t  sdState = SD_NONE;
static float    sdBaseM = 0, sdTopM = 0, sdDM = 0;      // kanal: M'nin azaldığı katmanın altı, üstü (m), M farkı
static float    sdGrad = 0, sdGradM = 0;                // en dik kırılma gradyanı (N/km) ve yüksekliği (m)
static float    sdLoM = 0, sdHiM = 0;                   // profilin kapsadığı yükseklik aralığı (m)
static int      sdLayers = 0;                           // ölçüm bulunan katman sayısı
static bool     sdPresEst = false;                      // basınç ölçülmedi, standart atmosferden alındı
static uint32_t sdUnix = 0, sdCalcMs = 0;               // profilin son ölçümünün zamanı
static float    sdLat = 0, sdLon = 0;                   // o ölçümün yeri
static char     sdSerial[12] = "";
static bool     sdDirty = false;
// SondeHub'ın kendi tahmini (v5.42)
#define SP_URL_FMT     "https://api.v2.sondehub.org/predictions?vehicles=%s"
#define SP_AMA_URL_FMT "https://api.v2.sondehub.org/amateur/predictions?vehicles=%s"
const uint32_t SP_MIN_GAP_S = 300, SP_ERR_GAP_S = 60;   // aynı balon için iki istek arası (hatadan sonra daha kısa)
const uint32_t SP_ANY_GAP_S = 30;                       // hangi balon için olursa olsun iki istek arası
const int      SP_PATH_MAX = 64, SP_POINTS_MAX = 1500;  // çizim için seyreltilmiş yol; cevaptan okunan en çok nokta
const size_t   SP_TEXT_MAX = 768UL * 1024UL;            // açılmış cevabın üst sınırı
struct SpResult {
  bool     ok, descending;
  uint32_t madeUnix, landUnix, burstUnix;               // tahminin yapıldığı an, tahmini iniş ve patlama anı
  float    lat, lon, xe, yn, burstAltM;                 // tahmini iniş yeri (xe, yn: radar için)
  int      n;
  StPt     path[SP_PATH_MAX];                           // seyreltilmiş tahmini yol
  float    we[ST_LAYERS], wn[ST_LAYERS];                // yoldan çıkarılan model rüzgârı (m/sn; doğuya, kuzeye)
  uint8_t  wc[ST_LAYERS];                               // 0: o katman yolda yok
};
static SpResult* sp = nullptr;                          // ekrandaki tahmin (PSRAM)
static SpResult* spPend = nullptr;                      // arka plan görevinin doldurduğu
static char     spSerial[12] = "";                      // tahmin hangi balon için istendi / kimin
static bool     spAmateur = false;
static volatile bool spBusy = false, spReady = false;
static volatile int  spPendHttp = 0;
static int      spHttp = 0;                             // son isteğin sonucu: 0 tamam, 1 tahmin yok, öbürleri hata
static uint32_t spAskedUnix = 0, spAskMs = 0;
static bool     stWindModel = false;                    // stWindAt son çağrıda model rüzgârı verdi
static int      stLastModelPct = 0;                     // stPredict son çağrıda yolun yüzde kaçında model rüzgârı kullandı

// Geçerli bir SondeHub tahmini var ve bu balonun mu
static bool spFor(const char* serial) {
  return sp != nullptr && sp->ok && serial[0] != 0 && !strcmp(spSerial, serial);
}

// ---------- geçmiş, rüzgâr profili ----------
// Konumun evden doğuya / kuzeye uzaklığı (km): radardaki hedeflerle aynı izdüşüm (uzaklık ve kerteriz)
static void stProject(float lat, float lon, float& xe, float& yn) {
  const float d = distanceKm(homeLat, homeLon, lat, lon);
  const float b = bearingDeg(homeLat, homeLon, lat, lon) * DEG_TO_RAD;
  xe = d * sinf(b);
  yn = d * cosf(b);
}

// Ev konumu değiştiyse saklanan izdüşümler yeniden hesaplanır
static void stReproject() {
  for (int i = 0; i < stHistN; i++) stProject(stHist[i].lat, stHist[i].lon, stHist[i].xe, stHist[i].yn);
  if (!isnan(stTopLat)) stProject(stTopLat, stTopLon, stTopXe, stTopYn);
  if (stEstOk) stProject(stEstLat, stEstLon, stEstXe, stEstYn);
  spProjectAll();
  stHistHomeLat = homeLat;
  stHistHomeLon = homeLon;
}

// Geçmişe bir konum ekler. force: süre dolmamış olsa da (en yüksek nokta, alçalmanın başı). true: eklendi
static bool stHistPush(uint32_t unix, float lat, float lon, int altM, bool force) {
  if (stHist == nullptr || altM == NO_VALUE || unix == 0) return false;
  if (stHistN > 0) {
    const uint32_t lastUnix = stHist[stHistN - 1].unix;
    if (unix <= lastUnix) return false;
    if (!force && unix - lastUnix < stHistGapS) return false;
  }
  if (stHistN >= ST_HIST_MAX) {                         // dolu: iki kayıttan biri kalır (ilk ve son korunur)
    int n = 0;
    for (int i = 0; i < stHistN; i++) {
      if ((i & 1) == 0 || i == stHistN - 1) stHist[n++] = stHist[i];
    }
    stHistN = n;
    stHistGapS *= 2;
  }
  StPt& p = stHist[stHistN++];
  p.unix = unix;
  p.lat = lat;
  p.lon = lon;
  p.altM = altM;
  stProject(lat, lon, p.xe, p.yn);
  return true;
}

static int stLayerOf(float altM) {
  const int k = (int)floorf(altM / ST_LAYER_M);
  return k < 0 ? 0 : k >= ST_LAYERS ? ST_LAYERS - 1 : k;
}

// Bir ölçümün rüzgârını (balon rüzgârla sürüklenir: yatay hızı ve yönü rüzgârdır) katmanına yazar
static void stWindAdd(int altM, float velH, float heading) {
  if (altM == NO_VALUE || isnan(velH) || isnan(heading) || velH < 0.0f || velH > 150.0f) return;
  const int k = stLayerOf((float)altM);
  const float e = velH * sinf(heading * DEG_TO_RAD), n = velH * cosf(heading * DEG_TO_RAD);
  if (stWc[k] < 60000) stWc[k]++;
  if (stWc[k] == 1) {
    stWe[k] = e;
    stWn[k] = n;
  } else {                                              // kayan ortalama (en çok son 20 ölçüm ağırlıklı)
    const float a = 1.0f / (float)(stWc[k] < 20 ? stWc[k] : 20);
    stWe[k] += (e - stWe[k]) * a;
    stWn[k] += (n - stWn[k]) * a;
  }
}

// h yüksekliğindeki rüzgâr: katmanın kendi ölçümü (own); yoksa SondeHub tahminindeki model rüzgârı (stWindModel);
// o da yoksa en yakın ölçülmüş katman. false: hiçbiri yok
static bool stWindAt(float h, float& e, float& n, bool& own) {
  const int k = stLayerOf(h);
  stWindModel = false;
  own = stWc[k] > 0;
  if (own) {
    e = stWe[k];
    n = stWn[k];
    return true;
  }
  if (spFor(stHistSerial) && sp->wc[k] != 0) {
    e = sp->we[k];
    n = sp->wn[k];
    stWindModel = true;
    return true;
  }
  for (int d = 1; d < ST_LAYERS; d++) {
    const int up = k + d, dn = k - d;
    if (up < ST_LAYERS && stWc[up] > 0) { e = stWe[up]; n = stWn[up]; return true; }
    if (dn >= 0 && stWc[dn] > 0)        { e = stWe[dn]; n = stWn[dn]; return true; }
  }
  return false;
}

// ---------- tahmin ----------
// Alçalan balonun iniş yeri. false: alçalmıyor ya da veri yok. etaS: yere kalan süre (sn), driftKm: son yerden uzaklık.
// profile: izlenen balon - katman rüzgârları ve yumuşatılmış alçalma hızı kullanılır; coverPct yere kadar olan yolun
// yüzde kaçında rüzgârın o katmanda ölçülmüş olduğunu, stLastModelPct yüzde kaçında SondeHub tahminindeki model
// rüzgârının kullanıldığını verir. profile değilse rüzgâr sabit sayılır (ikisi de 0).
static bool stPredict(bool profile, float lat, float lon, int altM, float velV, float velH, float heading, float& outLat, float& outLon, uint32_t& etaS, float& driftKm, int& coverPct) {
  coverPct = 0;
  if (isnan(velV) || velV > -0.5f || altM == NO_VALUE) return false;
  const float ground = isnan(homeAltM) ? 0.0f : homeAltM;
  float h = (float)altM, t = 0, de = 0, dn = 0, covered = 0, modelled = 0, total = 0;
  stLastModelPct = 0;
  float sl = -velV * sqrtf(expf(-h / 7200.0f));         // deniz düzeyindeki eşdeğeri
  if (profile && !isnan(stSinkSl)) sl = stSinkSl;
  const bool wind = !isnan(velH) && !isnan(heading);
  const float ce = wind ? velH * sinf(heading * DEG_TO_RAD) : 0.0f, cn = wind ? velH * cosf(heading * DEG_TO_RAD) : 0.0f;
  int guard = 0;
  while (h > ground && guard++ < 600) {
    const float step = h - ground < 100.0f ? h - ground : 100.0f;
    const float hm = h - step * 0.5f;
    const float v = sl / sqrtf(expf(-hm / 7200.0f));    // aşağıda hava yoğun: daha yavaş
    const float dt = step / (v < 0.5f ? 0.5f : v);
    float we = ce, wn = cn;
    bool own = false;
    bool model = false;
    if (profile) {
      if (stWindAt(hm, we, wn, own)) model = stWindModel;
      else { we = ce; wn = cn; }
    }
    de += we * dt;
    dn += wn * dt;
    total += step;
    if (own) covered += step;
    else if (model) modelled += step;
    t += dt;
    h -= step;
  }
  etaS = (uint32_t)t;
  driftKm = sqrtf(de * de + dn * dn) / 1000.0f;
  outLat = lat + dn / 1000.0f / 111.32f;
  outLon = lon + de / 1000.0f / (111.32f * fmaxf(0.05f, cosf(lat * DEG_TO_RAD)));
  if (total > 0.0f) {
    coverPct = (int)lroundf(100.0f * covered / total);
    stLastModelPct = (int)lroundf(100.0f * modelled / total);
  }
  return true;
}

// Rüzgârı sabit sayan kaba tahmin (izlenmeyen balon)
static bool stLanding(float lat, float lon, int altM, float velV, float velH, float heading, float& outLat, float& outLon, uint32_t& etaS, float& driftKm) {
  int cover;
  return stPredict(false, lat, lon, altM, velV, velH, heading, outLat, outLon, etaS, driftKm, cover);
}

// Listedeki bir balon için tahmin: geçmişi tutulan (izlenen) balonsa rüzgâr profiliyle
static bool stEstimateFor(int idx, float& la, float& lo, uint32_t& eta, float& drift, int& cover) {
  cover = 0;
  if (idx < 0 || idx >= sondeN) return false;
  const bool prof = stHistSerial[0] != 0 && !strcmp(sondes[idx].serial, stHistSerial);
  return stPredict(prof, sondes[idx].lat, sondes[idx].lon, sondes[idx].altM, sondes[idx].velV, sondes[idx].velH, sondes[idx].heading, la, lo, eta, drift, cover);
}

// İzlenen balonun saklanan tahminini yeniler (radar ve grafik bunu kullanır)
static void stEstRefresh(int k) {
  float la, lo, drift;
  uint32_t eta;
  int cover;
  if (stPhase == STP_DESCENT && stEstimateFor(k, la, lo, eta, drift, cover)) {
    stEstOk = true;
    stEstLat = la;
    stEstLon = lo;
    stEstEta = eta;
    stEstCover = cover;
    stEstUnix = sondes[k].unix;
    stProject(la, lo, stEstXe, stEstYn);
  } else if (stPhase != STP_LANDED) stEstOk = false;    // (yere indiyse son tahmin kalır)
  needFullPush = true;
}

static int stIndexOf(const char* serial) {
  if (!serial[0]) return -1;
  for (int i = 0; i < sondeN; i++) {
    if (!strcmp(sondes[i].serial, serial)) return i;
  }
  return -1;
}

static int stFind() {
  return stIndexOf(stSerial);
}

// Bu ad izlenen balonun mu (66_planor_balon.ino buradaki değişkenleri göremez: işlevle sorar)
static bool stIsTracked(const char* serial) {
  return stOn && serial[0] != 0 && !strcmp(serial, stSerial);
}

// Liste yenilendikten sonra (66_planor_balon.ino, xtService): izlenen balon listede yoksa ya da listedeki yeri daha
// eskiyse canlı ölçüm geri yazılır
static void stAfterUpdate() {
  if (!stOn || !stHaveLive) return;
  int k = stFind();
  if (k < 0) k = sondeN < SONDE_MAX ? sondeN++ : SONDE_MAX - 1;
  else if (sondes[k].unix >= stLive.unix) return;
  sondes[k] = stLive;
}

static void stSound(int tone) {
  if (sndVol > 0 && !sndQuietNow() && sndBegin()) sndTone(tone);
}

// Bir ölçüm (akıştan ya da sınamadan). JSON nesnesi ya da nesne dizisi olabilir; en yenisi işlenir.
static bool stFrame(const char* json, size_t n, uint32_t now) {
  JsonDocument doc(&psramAllocator);
  if (deserializeJson(doc, json, n)) return false;
  JsonObjectConst fr = doc.as<JsonObjectConst>();
  if (doc.is<JsonArrayConst>()) {
    const char* bestT = "";
    for (JsonObjectConst c : doc.as<JsonArrayConst>()) {
      const char* dt = c["datetime"] | "";
      if (fr.isNull() || strcmp(dt, bestT) > 0) { fr = c; bestT = dt; }
    }
  }
  if (fr.isNull() || !fr["lat"].is<float>() || !fr["lon"].is<float>()) return false;
  char who[12];
  potaText(stAmateur ? (fr["payload_callsign"] | "") : (fr["serial"] | ""), who, sizeof(who));
  if (who[0] && strcmp(who, stSerial) != 0) return false;                       // başka bir balon: bizim konumuz değil
  const uint32_t unix = sondeIso(fr["datetime"] | "");
  int k = stFind();
  if (k >= 0 && unix != 0 && unix < sondes[k].unix) return false;               // eski ölçüm (başka alıcıdan gecikmeli)
  if (k < 0) {                                          // listede yok: sona ekle, doluysa son satırın yerine
    k = sondeN < SONDE_MAX ? sondeN++ : SONDE_MAX - 1;
    memset(&sondes[k], 0, sizeof(SondeRec));
    snprintf(sondes[k].serial, sizeof(sondes[k].serial), "%s", stSerial);
    snprintf(sondes[k].type, sizeof(sondes[k].type), "%s", stType);
    sondes[k].amateur = stAmateur;
    sondes[k].altM = NO_VALUE;
    sondes[k].freqMHz = sondes[k].tempC = sondes[k].humPct = sondes[k].presHpa = sondes[k].battV = NAN;
    sondes[k].sats = -1;
  }
  SondeRec& s = sondes[k];
  s.lat = fr["lat"].as<float>();
  s.lon = fr["lon"].as<float>();
  if (fr["alt"].is<float>()) s.altM = (int)lroundf(fr["alt"].as<float>());
  s.velV = sondeNum(fr["vel_v"]);
  s.velH = sondeNum(fr["vel_h"]);
  s.heading = sondeNum(fr["heading"]);
  if (fr["frequency"].is<float>()) s.freqMHz = fr["frequency"].as<float>();
  s.tempC = sondeNum(fr["temp"]);                       // sondanın ölçümleri (yoksa NAN)
  s.humPct = sondeNum(fr["humidity"]);
  s.presHpa = sondeNum(fr["pressure"]);
  if (fr["batt"].is<float>()) s.battV = fr["batt"].as<float>();
  if (fr["sats"].is<int>()) s.sats = (int8_t)constrain(fr["sats"].as<int>(), 0, 99);
  s.src = SONDE_SRC_HUB;
  s.unix = unix ? unix : (uint32_t)time(nullptr);
  stFrames++;
  stApply(k, now);
  return true;
}

// İzlenen balonun yeni bir konumu sondes[k]'ye yazıldı (SondeHub akışından ya da APRS'ten): kayıt, rüzgâr, hava
// profili, evre, tahmin ve uyarılar
static void stApply(int k, uint32_t now) {
  SondeRec& s = sondes[k];
  stLive = s;
  stHaveLive = true;
  stLastFrameMs = now ? now : 1;
  stSigLost = false;                                     // (yeni konum geldi)
  if (s.altM != NO_VALUE && (isnan(stMaxAltM) || s.altM > stMaxAltM)) {         // en yüksek nokta (patlama yeri adayı)
    stMaxAltM = (float)s.altM;
    stTopLat = s.lat;
    stTopLon = s.lon;
    stTopUnix = s.unix;
  }
  const int was = stPhase;
  if (!isnan(s.velV) && s.velV < -1.0f && s.altM != NO_VALUE && !isnan(stMaxAltM) && s.altM < stMaxAltM - 300.0f) stPhase = STP_DESCENT;
  else if (!isnan(s.velV) && s.velV < -3.0f) stPhase = STP_DESCENT;              // (izlemeye alçalırken başlandı)
  else if (!isnan(s.velV) && s.velV > 1.0f && stPhase != STP_DESCENT) stPhase = STP_ASCENT;
  bool turned = false, burstNow = false;
  if (stPhase == STP_DESCENT && was != STP_DESCENT) {
    stAlertedLost = false;
    if (was != STP_LANDED) {                            // (yere indi sayılmışken sinyal geri geldiyse dönüş anı değişmez)
      turned = true;
      stSinkSl = NAN;
      if (was == STP_ASCENT && stTopUnix != 0 && !isnan(stTopLat)) {             // yükselirken izleniyordu: patladı
        stBurst = burstNow = true;
        stTurnUnix = stTopUnix;
        stProject(stTopLat, stTopLon, stTopXe, stTopYn);
        stHistPush(stTopUnix, stTopLat, stTopLon, (int)stMaxAltM, true);
        Serial.printf("Balon uyarisi: %s patladi, en yuksek %d m\n", stSerial, (int)stMaxAltM);
      } else stTurnUnix = s.unix;
    }
  }
  stWindAdd(s.altM, s.velH, s.heading);
  if (saAdd(s.altM, s.tempC, s.humPct, s.presHpa)) {    // hava profili (6000 m'nin altı)
    sdUnix = s.unix;
    sdLat = s.lat;
    sdLon = s.lon;
    snprintf(sdSerial, sizeof(sdSerial), "%s", stSerial);
    sdDirty = true;
  }
  if (stPhase == STP_DESCENT && !isnan(s.velV) && s.velV < -0.5f && s.altM != NO_VALUE) {
    const float sl = -s.velV * sqrtf(expf(-(float)s.altM / 7200.0f));           // deniz düzeyindeki eşdeğeri
    stSinkSl = isnan(stSinkSl) ? sl : stSinkSl + (sl - stSinkSl) * 0.25f;
  }
  const bool added = stHistPush(s.unix, s.lat, s.lon, s.altM, turned);
  if (added || turned || (stPhase == STP_DESCENT && !stEstOk)) stEstRefresh(k);
  bool alerted = false;
  if (stPhase == STP_DESCENT && !stAlertedDesc && stEstOk) {                    // alçalıyor: iniş yakınsa bir kez haber ver
    const float d = distanceKm(homeLat, homeLon, stEstLat, stEstLon);
    if (d <= (float)ST_ALERT_KM) {
      stAlertedDesc = alerted = true;
      Serial.printf("Balon uyarisi: %s alcaliyor, tahmini inis %.0f km %s, %lu dk\n", stSerial, d, compass16(bearingDeg(homeLat, homeLon, stEstLat, stEstLon)), (unsigned long)(stEstEta / 60));
      stSound(2);
    }
  }
  if (burstNow && !alerted) stSound(1);                 // patladı (iniş uyarısı aynı anda çalmıyorsa)
  stDirty = true;
  xtDirty = true;
}

// ---------- SondeHub'ın kendi tahmini ----------
struct SpRaw { uint32_t unix; double lat, lon; float alt; };

// Ekrandaki tahminin radar izdüşümleri (ev konumuna göre)
static void spProjectAll() {
  if (sp == nullptr || !sp->ok) return;
  for (int i = 0; i < sp->n; i++) stProject(sp->path[i].lat, sp->path[i].lon, sp->path[i].xe, sp->path[i].yn);
  stProject(sp->lat, sp->lon, sp->xe, sp->yn);
}

// Tahmin cevabını (JSON dizisi) spPend'e işler. 0: tamam, 1: bu balon için tahmin yok, -7: bellek, -8: çözülemedi
static int spParse(const char* text, size_t n, const char* serial) {
  memset(spPend, 0, sizeof(SpResult));
  spPend->burstAltM = NAN;
  JsonDocument doc(&psramAllocator);
  if (deserializeJson(doc, text, n) || !doc.is<JsonArrayConst>()) return -8;
  JsonObjectConst pr;
  for (JsonObjectConst c : doc.as<JsonArrayConst>()) {
    if (!strcmp(c["vehicle"] | "", serial)) {
      pr = c;
      break;
    }
  }
  if (pr.isNull()) return 1;
  JsonDocument pathDoc(&psramAllocator);                // "data" alanı yolun JSON metnidir (bir kez daha çözülür)
  JsonArrayConst pts;
  if (pr["data"].is<JsonArrayConst>()) pts = pr["data"].as<JsonArrayConst>();
  else {
    const char* data = pr["data"] | "";
    if (!data[0] || deserializeJson(pathDoc, data)) return 1;
    pts = pathDoc.as<JsonArrayConst>();
  }
  const int total = (int)pts.size();
  if (total < 2) return 1;
  const int cap = total < SP_POINTS_MAX ? total : SP_POINTS_MAX;
  const int skip = (total + cap - 1) / cap;             // çok uzun yol: seyrelterek oku (sonuncu hep alınır)
  SpRaw* raw = (SpRaw*)ps_malloc(sizeof(SpRaw) * (size_t)(cap + 2));
  if (raw == nullptr) return -7;
  int m = 0, imax = 0, idx = 0;
  for (JsonObjectConst q : pts) {
    const bool lastOne = idx == total - 1;
    const bool take = (idx % skip) == 0 || lastOne;
    idx++;
    if (!take || m >= cap + 1) continue;
    if (!q["lat"].is<double>() || !q["lon"].is<double>() || !q["alt"].is<float>() || !q["time"].is<double>()) continue;
    raw[m].unix = (uint32_t)q["time"].as<double>();
    raw[m].lat = q["lat"].as<double>();
    raw[m].lon = q["lon"].as<double>();
    raw[m].alt = q["alt"].as<float>();
    if (raw[m].alt > raw[imax].alt) imax = m;
    m++;
  }
  if (m < 2) {
    free(raw);
    return 1;
  }
  spPend->descending = (pr["descending"] | 0) != 0 || imax == 0;
  if (!spPend->descending && imax < m - 1) {
    spPend->burstAltM = raw[imax].alt;
    spPend->burstUnix = raw[imax].unix;
  }
  spPend->lat = (float)raw[m - 1].lat;
  spPend->lon = (float)raw[m - 1].lon;
  spPend->landUnix = raw[m - 1].unix;
  spPend->madeUnix = sondeIso(pr["time"] | "");
  if (spPend->madeUnix == 0) spPend->madeUnix = raw[0].unix;
  // yoldan katman katman model rüzgârı: önce alçalış parçası, sonra (boş kalan katmanlara) yükseliş parçası
  for (int pass = 0; pass < 2; pass++) {
    for (int i = 0; i + 1 < m; i++) {
      if ((i >= imax) != (pass == 0) || raw[i + 1].unix <= raw[i].unix) continue;
      const float dt = (float)(raw[i + 1].unix - raw[i].unix);
      const float wn = (float)((raw[i + 1].lat - raw[i].lat) * 111320.0) / dt;
      const float we = (float)((raw[i + 1].lon - raw[i].lon) * 111320.0 * cos(raw[i].lat * DEG_TO_RAD)) / dt;
      if (fabsf(we) > 150.0f || fabsf(wn) > 150.0f) continue;
      const float lo = raw[i].alt < raw[i + 1].alt ? raw[i].alt : raw[i + 1].alt, hi = raw[i].alt < raw[i + 1].alt ? raw[i + 1].alt : raw[i].alt;
      for (int k = stLayerOf(lo); k <= stLayerOf(hi); k++) {
        if (pass == 1 && spPend->wc[k] != 0) continue;
        spPend->we[k] = we;
        spPend->wn[k] = wn;
        spPend->wc[k] = 1;
      }
    }
  }
  // çizim için seyreltilmiş yol: ilk, son ve en yüksek nokta hep kalır
  const int stride = (m + SP_PATH_MAX - 3) / (SP_PATH_MAX - 2);
  int c = 0;
  for (int i = 0; i < m && c < SP_PATH_MAX; i++) {
    if (i % stride != 0 && i != imax && i != m - 1) continue;
    spPend->path[c].unix = raw[i].unix;
    spPend->path[c].lat = (float)raw[i].lat;
    spPend->path[c].lon = (float)raw[i].lon;
    spPend->path[c].altM = (int32_t)lroundf(raw[i].alt);
    c++;
  }
  spPend->n = c;
  spPend->ok = true;
  free(raw);
  return 0;
}

// Arka plan görevinde (ortak tampon kilidi altında): tek istek. Cevap gzip'liyse açılır.
static void spRun() {
  int res = -1;
  if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr && spPend != nullptr) {
    char url[112];
    snprintf(url, sizeof(url), spAmateur ? SP_AMA_URL_FMT : SP_URL_FMT, spSerial);
    size_t len = 0;
    const int code = satDownload(url, len);
    if (code == 204) res = 1;
    else if (code != HTTP_CODE_OK) res = code != 0 ? code : -1;
    else {
      const size_t isz = gzipSize(tileBuf, len);
      if (isz > SP_TEXT_MAX) res = -7;
      else if (isz > 0) {                               // sıkıştırılmış (SondeHub hep böyle gönderir)
        uint8_t* text = (uint8_t*)ps_malloc(isz + 1);
        size_t n = 0;
        if (text == nullptr) res = -7;
        else {
          const int e = gzipInflate(tileBuf, len, text, isz, n);
          if (e != 0) res = -10 + e;                    // -11 başlık, -12 veri, -13 CRC / boyut
          else {
            text[n] = 0;
            res = spParse((const char*)text, n, spSerial);
          }
          free(text);
        }
      } else {                                          // düz metin
        if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
        tileBuf[len] = 0;
        res = spParse((const char*)tileBuf, len, spSerial);
      }
    }
  }
  spPendHttp = res;
  Serial.printf("SondeHub tahmini: %s -> %d\n", spSerial, res);
  spReady = true;
}

// SondeHub'dan tahmin ister. YALNIZCA kullanıcı eylemiyle çağrılır (TRACK açılınca, sayfada tahmin alanına dokununca).
// 0: istendi, 1: meşgul, 2: bu balon için çok erken, 3: şimdi yapılamıyor
static int spRequest(const char* serial, bool amateur) {
  const uint32_t unix = (uint32_t)time(nullptr);
  if (!serial[0]) return 3;
  if (spBusy) return 1;
  if (!strcmp(serial, spSerial) && spAskedUnix != 0 && unix >= spAskedUnix && unix - spAskedUnix < SP_MIN_GAP_S) return 2;
  if (spAskedUnix != 0 && unix >= spAskedUnix && unix - spAskedUnix < SP_ANY_GAP_S) return 2;
  if (fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || appMode == MODE_DMR) return 3;
  if (sp == nullptr) {
    sp = (SpResult*)ps_malloc(sizeof(SpResult));
    if (sp != nullptr) memset(sp, 0, sizeof(SpResult));
  }
  if (spPend == nullptr) {
    spPend = (SpResult*)ps_malloc(sizeof(SpResult));
    if (spPend != nullptr) memset(spPend, 0, sizeof(SpResult));
  }
  if (sp == nullptr || spPend == nullptr) return 3;
  if (strcmp(serial, spSerial) != 0) {                  // başka balon: eldeki tahmin onun değildir
    sp->ok = false;
    spHttp = 0;
  }
  snprintf(spSerial, sizeof(spSerial), "%s", serial);
  spAmateur = amateur;
  spAskedUnix = unix;
  spAskMs = millis();
  spBusy = true;
  sondePredJob = true;
  xTaskNotifyGive(fetchTaskHandle);
  stDirty = true;
  return 0;
}

// Ana döngüden (stService): cevabı ekrana alır
static void spService(uint32_t now) {
  if (spReady) {
    spReady = false;
    spBusy = false;
    spHttp = spPendHttp;
    if (spHttp == 0 && sp != nullptr && spPend != nullptr) {
      memcpy(sp, spPend, sizeof(SpResult));
      spProjectAll();
      const int k = stFind();
      if (stOn && k >= 0 && !strcmp(spSerial, stSerial)) stEstRefresh(k);        // (model rüzgârları geldi)
      needFullPush = true;
    } else if (spHttp != 0 && spHttp != 1) {            // hata: bir dakika sonra yeniden denenebilir
      spAskedUnix = (uint32_t)time(nullptr) - SP_MIN_GAP_S + SP_ERR_GAP_S;
    }
    stDirty = true;
  }
  if (spBusy && (int32_t)(now - spAskMs) > 90000) {     // (görev hiç çalışamadı) 5.52.1: işaretli; spAskMs aynı turda now'dan sonra yazılabilir
    spBusy = false;
    sondePredJob = false;
    spHttp = -1;
    stDirty = true;
  }
}

// ---------- hava profili ve kanallaşma ----------
// Doymuş su buharı basıncı (hPa), Magnus formülü
static float saEs(float tC) {
  return 6.112f * expf(17.62f * tC / (243.12f + tC));
}

// Standart atmosferde h (m) yüksekliğindeki basınç (hPa): sonda basınç göndermiyorsa
static float saStdPressure(float h) {
  return 1013.25f * powf(1.0f - 2.25577e-5f * h, 5.25588f);
}

// Kırılma indisi N (ITU-R P.453): P ve e hPa, T kelvin
static float saRefractivity(float tC, float rhPct, float pHpa) {
  const float T = tC + 273.15f, e = rhPct * 0.01f * saEs(tC);
  return 77.6f * pHpa / T + 3.73e5f * e / (T * T);
}

// Bir ölçümü 50 m'lik katmanına ekler (6000 m'nin altı; sıcaklık ve nem birlikte gerekli)
static bool saAdd(int altM, float tC, float rhPct, float pHpa) {
  if (stAir == nullptr || altM == NO_VALUE || altM < 0 || isnan(tC) || isnan(rhPct)) return false;
  if (tC < -90.0f || tC > 60.0f || rhPct < 0.0f || rhPct > 100.5f) return false;
  const int k = (int)((float)altM / SA_BIN_M);
  if (k < 0 || k >= SA_BINS) return false;
  StAir& a = *stAir;
  if (a.n[k] < 200) a.n[k]++;
  const float w = 1.0f / (float)(a.n[k] < 20 ? a.n[k] : 20);
  if (a.n[k] == 1) {
    a.t[k] = tC;
    a.rh[k] = rhPct;
  } else {
    a.t[k] += (tC - a.t[k]) * w;
    a.rh[k] += (rhPct - a.rh[k]) * w;
  }
  if (!isnan(pHpa) && pHpa > 50.0f && pHpa < 1100.0f) {
    if (a.np[k] < 200) a.np[k]++;
    if (a.np[k] == 1) a.p[k] = pHpa;
    else a.p[k] += (pHpa - a.p[k]) / (float)(a.np[k] < 20 ? a.np[k] : 20);
  }
  return true;
}

// k katmanının M değeri (N + 0,157 h). false: o katmanda ölçüm yok. pressureEst: basınç standart atmosferden alındı
static bool saM(int k, float& m, float& nOut, bool& pressureEst) {
  if (stAir == nullptr || k < 0 || k >= SA_BINS || stAir->n[k] == 0) return false;
  const float h = ((float)k + 0.5f) * SA_BIN_M;
  pressureEst = stAir->np[k] == 0;
  nOut = saRefractivity(stAir->t[k], stAir->rh[k], pressureEst ? saStdPressure(h) : stAir->p[k]);
  m = nOut + 0.157f * h;
  return true;
}

// Profili değerlendirir: kanal (M'nin yükseklikle azaldığı en güçlü katman) ya da en dik gradyan
static void saAnalyse() {
  sdState = SD_NONE;
  sdLayers = 0;
  sdPresEst = false;
  if (stAir == nullptr) return;
  int lo = -1, hi = -1;
  for (int k = 0; k < SA_BINS; k++) {
    if (stAir->n[k] == 0) continue;
    if (lo < 0) lo = k;
    hi = k;
    sdLayers++;
  }
  if (sdLayers < 8 || (float)(hi - lo) * SA_BIN_M < 400.0f) return;             // yetersiz: en az 8 katman ve 400 m
  sdLoM = (float)lo * SA_BIN_M;
  sdHiM = (float)(hi + 1) * SA_BIN_M;
  float bestDM = 0, bestBase = 0, bestTop = 0, runTopM = 0, runBaseH = 0, prevM = 0, prevN = 0, prevH = 0, steep = 0, steepH = 0;
  bool have = false, inRun = false;
  int pairs = 0;                                         // 5.51.1: karşılaştırılan komşu katman çifti sayısı
  for (int k = lo; k <= hi; k++) {
    float m, n;
    bool est;
    if (!saM(k, m, n, est)) continue;
    if (est) sdPresEst = true;
    const float h = ((float)k + 0.5f) * SA_BIN_M;
    if (have && h - prevH <= 150.0f) {                  // (150 m'den büyük boşluğun iki yanı karşılaştırılmaz)
      pairs++;
      const float grad = (n - prevN) / ((h - prevH) * 0.001f);                  // N/km
      if (grad < steep) { steep = grad; steepH = (h + prevH) * 0.5f; }
      if (m < prevM) {                                  // M azalıyor: kanal katmanının içi
        if (!inRun) { inRun = true; runTopM = prevM; runBaseH = prevH; }
        if (runTopM - m > bestDM) { bestDM = runTopM - m; bestBase = runBaseH; bestTop = h; }
      } else inRun = false;
    } else inRun = false;
    prevM = m;
    prevN = n;
    prevH = h;
    have = true;
  }
  sdGrad = steep;
  sdGradM = steepH;
  if (pairs < 6) return;                                 // 5.51.1: karşılaştırılabilir katman yok ya da çok az: "kanal yok" denmez, veri yetersiz
  if (bestDM >= 2.0f) {                                 // 2 M biriminden zayıfı ölçüm gürültüsü sayılır
    sdState = SD_DUCT;
    sdBaseM = bestBase;
    sdTopM = bestTop;
    sdDM = bestDM;
  } else sdState = steep < -79.0f ? SD_STRONG : SD_NO_DUCT;
}

// OPENINGS sayfası için tek satırlık not (68_acilimlar.ino). false: son 6 saatte değerlendirilmiş bir profil yok
static bool sdNote(char* out, size_t n, uint16_t& color) {
  out[0] = 0;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (sdState == SD_NONE || sdUnix == 0 || unix < sdUnix || unix - sdUnix > SD_VALID_S) return false;
  char d[16], a[16], b[16];
  fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, sdLat, sdLon));
  const char* dir = compass16(bearingDeg(homeLat, homeLon, sdLat, sdLon));
  const int hh = (int)((sdUnix / 3600UL) % 24UL), mm = (int)((sdUnix / 60UL) % 60UL);
  color = green;
  if (sdState == SD_DUCT) {
    fmtAltitude(a, sizeof(a), (int)lroundf(sdBaseM / 0.3048f));
    fmtAltitude(b, sizeof(b), (int)lroundf(sdTopM / 0.3048f));
    snprintf(out, n, tr("sonde %s %02d:%02d UTC, %s %s: DUCT %s-%s (dM %.0f)"), sdSerial, hh, mm, d, dir, a, b, sdDM);
    color = TFT_YELLOW;
  } else if (sdState == SD_STRONG) {
    fmtAltitude(a, sizeof(a), (int)lroundf(sdGradM / 0.3048f));
    snprintf(out, n, tr("sonde %s %02d:%02d UTC, %s %s: steep gradient near %s, no duct"), sdSerial, hh, mm, d, dir, a);
  } else {
    fmtAltitude(a, sizeof(a), (int)lroundf(sdLoM / 0.3048f));
    fmtAltitude(b, sizeof(b), (int)lroundf(sdHiM / 0.3048f));
    snprintf(out, n, tr("sonde %s %02d:%02d UTC, %s %s: no duct between %s and %s"), sdSerial, hh, mm, d, dir, a, b);
  }
  return true;
}

// ---------- durum satırı: HOME ekranında ve radarda ----------
// İzleme sürerken tek satırlık özet (en çok 46 harf). false: izleme kapalı
static bool stStatusText(char* out, size_t n) {
  out[0] = 0;
  if (!stOn || !stSerial[0]) return false;
  const int k = stFind();
  if (k < 0 || !stHaveLive) {
    snprintf(out, n, tr("%s: waiting for a position"), stSerial);
    return true;
  }
  const SondeRec& s = sondes[k];
  char a[16], d[16], buf[96];
  const uint32_t unix = (uint32_t)time(nullptr);
  if (s.altM != NO_VALUE) fmtAltitude(a, sizeof(a), (int)lroundf(s.altM / 0.3048f));
  else snprintf(a, sizeof(a), "--");
  if (stPhase == STP_LANDED) {
    const float la = stEstOk ? stEstLat : s.lat, lo = stEstOk ? stEstLon : s.lon;
    fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, la, lo));
    snprintf(buf, sizeof(buf), tr("%s DOWN? %s %s, heard %lumin ago"), stSerial, d, compass16(bearingDeg(homeLat, homeLon, la, lo)), (unsigned long)((unix > s.unix ? unix - s.unix : 0) / 60));
  } else if (stPhase == STP_DESCENT && stSigLost) {      // 5.51.1: sinyal kesildi, yere indiği bilinmiyor
    snprintf(buf, sizeof(buf), tr("%s SIGNAL LOST at %s, %lumin ago"), stSerial, a, (unsigned long)((unix > s.unix ? unix - s.unix : 0) / 60));
  } else if (stPhase == STP_DESCENT && stEstOk) {
    const uint32_t gone = unix > stEstUnix ? unix - stEstUnix : 0;
    const uint32_t left = stEstEta > gone ? stEstEta - gone : 0;
    fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, stEstLat, stEstLon));
    snprintf(buf, sizeof(buf), tr("%s DOWN %s, lands %s %s %lumin"), stSerial, a, d, compass16(bearingDeg(homeLat, homeLon, stEstLat, stEstLon)), (unsigned long)((left + 30) / 60));
  } else if (stPhase == STP_DESCENT) {
    snprintf(buf, sizeof(buf), tr("%s DOWN %s"), stSerial, a);
  } else if (spFor(stSerial)) {                         // yükseliyor: SondeHub'ın tahmini varsa iniş yeri ve saati
    fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, sp->lat, sp->lon));
    snprintf(buf, sizeof(buf), tr("%s UP %s, lands %s %s %02d:%02d"), stSerial, a, d, compass16(bearingDeg(homeLat, homeLon, sp->lat, sp->lon)), (int)((sp->landUnix / 3600UL) % 24UL), (int)((sp->landUnix / 60UL) % 60UL));
  } else {
    snprintf(buf, sizeof(buf), "%s %s %s", stSerial, stPhase == STP_ASCENT ? tr("UP") : tr("AT"), a);
  }
  trCut(buf, 46);
  snprintf(out, n, "%s", buf);
  return true;
}

static uint32_t stStatusHash() {
  char t[64];
  if (!stStatusText(t, sizeof(t))) return 0;
  uint32_t h = 2166136261u;
  for (const char* p = t; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
  return h | 1u;
}

// Radar tuvalinin alt kenarına (pusula ile tarama göstergesinin arası): durum satırı
static void stDrawRadarStatus() {
  char t[64];
  if (!stStatusText(t, sizeof(t))) return;
  radarCanvas.setTextDatum(top_center);
  radarCanvas.setTextSize(1);
  radarCanvas.setTextColor(C_YELLOW, C_BLACK);
  radarCanvas.drawString(t, 240, 466);
  radarCanvas.setTextDatum(top_left);
}

// ---------- WebSocket + MQTT ----------
static void stWsSend(const uint8_t* p, size_t n, uint8_t opcode) {                // istemci çerçevesi: maskeli
  uint8_t h[8], m[4];
  size_t hn = 0;
  h[hn++] = (uint8_t)(0x80 | opcode);
  if (n < 126) h[hn++] = (uint8_t)(0x80 | n);
  else { h[hn++] = 0x80 | 126; h[hn++] = (uint8_t)(n >> 8); h[hn++] = (uint8_t)n; }
  uint32_t r = micros() ^ 0x9E3779B9u ^ (uint32_t)n;
  for (int i = 0; i < 4; i++) { r = r * 1664525u + 1013904223u; m[i] = (uint8_t)(r >> 24); h[hn++] = m[i]; }
  uint8_t out[160];
  if (n > sizeof(out)) return;
  for (size_t i = 0; i < n; i++) out[i] = p[i] ^ m[i & 3];
  stClient.write(h, hn);
  stClient.write(out, n);
}

static void stMqttConnect() {
  uint8_t p[64];
  size_t n = 0;
  char id[24], macs[24];
  snprintf(macs, sizeof(macs), "%s", WiFi.macAddress().c_str());
  int tn = 0;
  char tail[8] = "";
  for (int i = (int)strlen(macs) - 1; i >= 0 && tn < 6; i--) if (isxdigit((unsigned char)macs[i])) tail[tn++] = (char)tolower((unsigned char)macs[i]);
  tail[tn] = 0;
  snprintf(id, sizeof(id), "hamdeck-%s-%04x", tail, (unsigned)(micros() & 0xFFFF));
  const size_t idl = strlen(id);
  p[n++] = 0x10;
  p[n++] = (uint8_t)(10 + 2 + idl);
  p[n++] = 0; p[n++] = 4; p[n++] = 'M'; p[n++] = 'Q'; p[n++] = 'T'; p[n++] = 'T';
  p[n++] = 4;                                           // MQTT 3.1.1
  p[n++] = 0x02;                                        // temiz oturum
  p[n++] = 0; p[n++] = 120;                             // canlılık süresi 120 sn
  p[n++] = 0; p[n++] = (uint8_t)idl;
  memcpy(p + n, id, idl);
  n += idl;
  stWsSend(p, n, 0x2);
}

static void stMqttSubscribe() {
  uint8_t p[48];
  char topic[32];
  snprintf(topic, sizeof(topic), "%s/%s", stAmateur ? "amateur" : "sondes", stSerial);
  const size_t tl = strlen(topic);
  size_t n = 0;
  p[n++] = 0x82;
  p[n++] = (uint8_t)(2 + 2 + tl + 1);
  p[n++] = 0; p[n++] = 1;                               // paket numarası
  p[n++] = 0; p[n++] = (uint8_t)tl;
  memcpy(p + n, topic, tl);
  n += tl;
  p[n++] = 0;                                           // QoS 0
  stWsSend(p, n, 0x2);
}

// Tamamlanan MQTT paketi (gövdesi stBuf'ta, stBufLen bayt; stMqSkip ise gövde sığmadı)
static void stMqttPacket(uint32_t now) {
  const int type = stMqHdr >> 4;
  if (type == 2) {                                      // CONNACK
    if (stBufLen >= 2 && stBuf[1] == 0) stMqttSubscribe();
    else {                                              // sunucu bağlantıyı kabul etmedi
      stHttp = -20 - (stBufLen >= 2 ? stBuf[1] : 0);
      stClient.stop();
      stState = ST_OFF;
      stNextTryMs = now + ST_RETRY_MS;
      if (++stFails >= ST_MAX_FAILS) stOn = false;
    }
  } else if (type == 9) {                               // SUBACK
    stSubscribed = stBufLen >= 3 && (uint8_t)stBuf[2] != 0x80;
    if (stSubscribed) stFails = 0;                      // (hata sayacı ancak abonelik kurulunca sıfırlanır)
    stDirty = true;
  } else if (type == 3 && !stMqSkip && stBufLen > 2) {  // PUBLISH: konu uzunluğu, konu, [paket no], gövde
    const size_t tl = ((uint8_t)stBuf[0] << 8) | (uint8_t)stBuf[1];
    size_t off = 2 + tl + ((stMqHdr & 0x06) ? 2 : 0);
    if (off < stBufLen && now - stParseMs >= ST_PARSE_GAP_MS) {
      stParseMs = now;
      stFrame(stBuf + off, stBufLen - off, now);
    }
  }
}

// MQTT bayt akışı (WebSocket çerçevelerinin gövdesi art arda)
static void stMqttByte(uint8_t b, uint32_t now) {
  if (stMqStage == 0) {
    stMqHdr = b;
    stMqLen = 0;
    stMqLenShift = 0;
    stMqStage = 1;
  } else if (stMqStage == 1) {                          // kalan uzunluk (değişken, en çok 4 bayt)
    stMqLen |= (uint32_t)(b & 0x7F) << stMqLenShift;
    stMqLenShift += 7;
    if (!(b & 0x80) || stMqLenShift > 21) {
      stMqLeft = stMqLen;
      stBufLen = 0;
      stMqSkip = stMqLen >= ST_BUF;
      if (stMqLeft == 0) { stMqttPacket(now); stMqStage = 0; }
      else stMqStage = 2;
    }
  } else {
    if (!stMqSkip && stBufLen < ST_BUF - 1) stBuf[stBufLen++] = (char)b;
    if (--stMqLeft == 0) {
      stBuf[stBufLen] = 0;
      stMqttPacket(now);
      stMqStage = 0;
    }
  }
}

// Sunucudan gelen WebSocket baytı
static void stWsByte(uint8_t b, uint32_t now) {
  switch (stWsStage) {
    case 0: stWsOp = b & 0x0F; stWsStage = 1; break;
    case 1:
      stWsMasked = (b & 0x80) != 0;
      stWsLeft = b & 0x7F;
      stWsLenBytes = stWsLeft == 126 ? 2 : stWsLeft == 127 ? 8 : 0;
      if (stWsLenBytes) stWsLeft = 0;
      stWsMaskLeft = stWsMasked ? 4 : 0;
      stWsMaskPos = 0;
      stWsStage = stWsLenBytes ? 2 : stWsMaskLeft ? 3 : stWsLeft ? 4 : 0;
      break;
    case 2:
      stWsLeft = (stWsLeft << 8) | b;
      if (--stWsLenBytes == 0) stWsStage = stWsMaskLeft ? 3 : stWsLeft ? 4 : 0;
      break;
    case 3:
      stWsMask[4 - stWsMaskLeft] = b;
      if (--stWsMaskLeft == 0) stWsStage = stWsLeft ? 4 : 0;
      break;
    default: {
      const uint8_t v = stWsMasked ? (uint8_t)(b ^ stWsMask[stWsMaskPos++ & 3]) : b;
      if (stWsOp == 0x2 || stWsOp == 0x0) stMqttByte(v, now);                    // ikili veri ve devamı
      if (--stWsLeft == 0) {
        if (stWsOp == 0x9) stWsSend(nullptr, 0, 0xA);                            // ping -> pong
        if (stWsOp == 0x8) { stClient.stop(); stState = ST_OFF; }                // sunucu kapattı
        stWsStage = 0;
      }
      break;
    }
  }
}

// Arka plan görevinde: akış adresini al, bağlan, WebSocket'e geç, MQTT CONNECT gönder
static void stConnect() {
  stClient.stop();
  stHttp = 0;
  bool ok = false;
  size_t len = 0;
  const int code = satDownload(ST_WS_URL, len);
  if (code != HTTP_CODE_OK || len < 12) stHttp = code != 0 && code != HTTP_CODE_OK ? code : -1;
  else {
    if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
    tileBuf[len] = 0;
    char* u = (char*)tileBuf;
    while (*u == '"' || *u == ' ' || *u == '\n' || *u == '\r') u++;
    size_t ul = strlen(u);
    while (ul > 0 && (u[ul - 1] == '"' || u[ul - 1] == ' ' || u[ul - 1] == '\n' || u[ul - 1] == '\r')) u[--ul] = 0;
    char host[80] = "";
    const char* path = nullptr;
    if (!strncmp(u, "wss://", 6)) {
      const char* h = u + 6;
      const char* sl = strchr(h, '/');
      const size_t hl = sl ? (size_t)(sl - h) : strlen(h);
      if (hl > 0 && hl < sizeof(host)) { memcpy(host, h, hl); host[hl] = 0; path = sl ? sl : "/"; }
    }
    char* colon = strchr(host, ':');                    // (adres kapı numarası taşıyorsa)
    int port = 443;
    if (colon) { port = atoi(colon + 1); *colon = 0; }
    if (!host[0] || path == nullptr) stHttp = -4;       // beklenmeyen cevap
    else {
      stClient.setInsecure();
      if (WiFi.status() == WL_CONNECTED && stClient.connect(host, (uint16_t)port)) {
        static const char* const B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        char key[25];
        uint32_t r = micros() ^ 0x5bd1e995u;
        for (int i = 0; i < 21; i++) { r = r * 1664525u + 1013904223u; key[i] = B64[(r >> 24) & 63]; }
        key[21] = "AQgw"[(r >> 8) & 3];
        key[22] = key[23] = '=';
        key[24] = 0;
        char tailReq[320];
        snprintf(tailReq, sizeof(tailReq), " HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: %s\r\n"
                 "Sec-WebSocket-Version: 13\r\nSec-WebSocket-Protocol: mqtt\r\nUser-Agent: %s\r\n\r\n", host, key, USER_AGENT);
        stClient.print("GET ");
        stClient.print(path);                           // (imzalı adres uzundur: parça parça gönderilir)
        stClient.print(tailReq);
        char head[20] = "";
        size_t hn = 0;
        int ends = 0;
        const uint32_t t0 = millis();
        while (ends < 4 && millis() - t0 < 8000) {
          const int c = stClient.read();
          if (c < 0) {
            if (!stClient.connected()) break;
            delay(10);
            continue;
          }
          if (hn < sizeof(head) - 1) { head[hn++] = (char)c; head[hn] = 0; }
          ends = (c == ((ends & 1) ? '\n' : '\r')) ? ends + 1 : (c == '\r' ? 1 : 0);
        }
        ok = ends == 4 && !strncmp(head, "HTTP/1.1 101", 12);
        if (!ok) stHttp = -5;                           // WebSocket'e geçiş kabul edilmedi
      } else stHttp = -6;                               // bağlanılamadı
    }
  }
  if (ok) {
    stWsStage = 0;
    stMqStage = 0;
    stSubscribed = false;
    stMqttConnect();
  } else stClient.stop();
  Serial.printf("SondeHub akisi: %s (%d)\n", ok ? "baglandi" : "baglanamadi", stHttp);
  stState = ok ? ST_ONLINE : ST_OFF;
  stConnDone = true;
}

static bool stWanted() {
  return stOn && !wifiSetupActive && appMode != MODE_DMR;
}

static void stStop(bool keepOn) {
  if (stState == ST_ONLINE) stClient.stop();
  if (stState != ST_CONNECTING) stState = ST_OFF;
  if (!keepOn) stOn = false;
  stSubscribed = false;
  stDirty = true;
  needFullPush = true;                                  // (radardaki iz kalksın)
}

// İzlemeyi başlatır (sayfadaki TRACK düğmesi)
static void stStart() {
  const int sel = stIndexOf(stPage);
  if (sel < 0) return;
  if (stBuf == nullptr) stBuf = (char*)ps_malloc(ST_BUF);
  if (stBuf == nullptr) return;
  snprintf(stSerial, sizeof(stSerial), "%s", sondes[sel].serial);
  snprintf(stType, sizeof(stType), "%s", sondes[sel].type);
  stAmateur = sondes[sel].amateur;
  stHaveLive = false;
  stOn = true;
  stFails = 0;
  stHttp = 0;
  stFrames = 0;
  stPhase = STP_UNKNOWN;
  stMaxAltM = sondes[sel].altM != NO_VALUE ? (float)sondes[sel].altM : NAN;
  stAlertedDesc = stAlertedLost = false;
  stSigLost = false;
  stLastFrameMs = 0;
  stStartUnix = (uint32_t)time(nullptr);
  stNextTryMs = millis();
  stDirty = true;
  // uçuş geçmişi ve rüzgâr profili baştan başlar; listedeki son yer ilk kayıttır
  if (stHist == nullptr) stHist = (StPt*)ps_malloc(sizeof(StPt) * ST_HIST_MAX);
  stHistN = 0;
  stHistGapS = ST_HIST_GAP_S;
  snprintf(stHistSerial, sizeof(stHistSerial), "%s", stSerial);
  stHistHomeLat = homeLat;
  stHistHomeLon = homeLon;
  memset(stWc, 0, (sizeof(uint16_t) * (ST_LAYERS)));
  memset(stWe, 0, (sizeof(float) * (ST_LAYERS)));
  memset(stWn, 0, (sizeof(float) * (ST_LAYERS)));
  if (stAir == nullptr) stAir = (StAir*)ps_malloc(sizeof(StAir));
  if (stAir != nullptr) memset(stAir, 0, sizeof(StAir));       // hava profili baştan (eski sonuç sdUnix'e kadar geçerli kalır)
  sdDirty = false;
  stSinkSl = NAN;
  stBurst = false;
  stTopLat = stTopLon = NAN;
  stTopUnix = stTurnUnix = 0;
  stEstOk = false;
  if (sondes[sel].altM != NO_VALUE && sondes[sel].unix != 0) {
    stTopLat = sondes[sel].lat;
    stTopLon = sondes[sel].lon;
    stTopUnix = sondes[sel].unix;
    stHistPush(sondes[sel].unix, sondes[sel].lat, sondes[sel].lon, sondes[sel].altM, true);
    stWindAdd(sondes[sel].altM, sondes[sel].velH, sondes[sel].heading);
    if (saAdd(sondes[sel].altM, sondes[sel].tempC, sondes[sel].humPct, sondes[sel].presHpa)) {
      sdUnix = sondes[sel].unix;
      sdLat = sondes[sel].lat;
      sdLon = sondes[sel].lon;
      snprintf(sdSerial, sizeof(sdSerial), "%s", stSerial);
      sdDirty = true;
    }
  }
  needFullPush = true;
  spRequest(stSerial, stAmateur);                       // SondeHub'ın tahmini: TRACK'e basınca bir kez (son 5 dakikada sorulmadıysa)
}

// Ana döngüden (xtService)
static void stService(uint32_t now) {
  spService(now);
  if (sdDirty && now - sdCalcMs >= 5000UL) {            // hava profili değişti: yeniden değerlendir
    sdDirty = false;
    sdCalcMs = now;
    saAnalyse();
    stDirty = true;
  }
  if (stConnDone) {                                     // bağlantı denemesinin sonucu (görev bitirdi)
    stConnDone = false;
    stDirty = true;
    if (stState == ST_ONLINE) { stLastRxMs = now; stPingMs = now; stOnlineMs = now; }
    else if (stOn && ++stFails >= ST_MAX_FAILS) {
      stOn = false;
      Serial.printf("Balon izleme: %d hata, kapatildi\n", stFails);
    }
  }
  if (stOn && stStartUnix != 0 && (uint32_t)time(nullptr) - stStartUnix > ST_MAX_TRACK_S) stStop(false);
  if (!stWanted()) {
    if (stState == ST_ONLINE) { stClient.stop(); stState = ST_OFF; stSubscribed = false; stDirty = true; }
  } else if (stState == ST_ONLINE) {
    if (!stClient.connected() || now - stLastRxMs > ST_SILENT_MS) {
      stClient.stop();
      stState = ST_OFF;
      stSubscribed = false;
      stNextTryMs = now + ST_RETRY_MS;
    } else {
      int budget = 4000;
      while (budget-- > 0 && stState == ST_ONLINE && stClient.available() > 0) {
        const int c = stClient.read();
        if (c < 0) break;
        stLastRxMs = now;
        stWsByte((uint8_t)c, now);
      }
      if (stState == ST_ONLINE && now - stPingMs >= ST_PING_MS) {
        stPingMs = now;
        const uint8_t ping[2] = {0xC0, 0x00};
        stWsSend(ping, 2, 0x2);
      }
    }
  } else if (stState == ST_OFF && fetchTaskHandle != nullptr && WiFi.status() == WL_CONNECTED && (int32_t)(now - stNextTryMs) >= 0) {
    stNextTryMs = now + ST_RETRY_MS;
    stState = ST_CONNECTING;
    sondeWsJob = true;
    xTaskNotifyGive(fetchTaskHandle);
  }
  // Alçalırken sinyal kesildi. 5.51.1: "yere indi" demek için iki koşul aranır: akış ayakta olmalı (bağlantı kopukken
  // sessizlik balonun değil bizim sorunumuzdur) ve son konumdan bu yana, o yükseklikten o hızla yere inecek kadar süre
  // geçmiş olmalı. Koşullar tutmuyorsa durum "SIGNAL LOST" olur; ses çalmaz, "DOWN?" denmez.
  if (stOn && stPhase == STP_DESCENT && stLastFrameMs != 0 && now - stLastFrameMs > ST_LOST_MS && !stAlertedLost) {
    const int k = stFind();
    const bool streamUp = stState == ST_ONLINE && now - stLastRxMs < ST_SILENT_MS;
    uint32_t fallMs = 0;                                 // son konumdan yere kalan süre (deniz düzeyine göre: en geç)
    if (k >= 0 && sondes[k].altM != NO_VALUE && sondes[k].altM > 0) {
      const float v = (!isnan(sondes[k].velV) && sondes[k].velV < -1.0f) ? -sondes[k].velV : 5.0f;      // (hız bilinmiyorsa 5 m/s)
      fallMs = (uint32_t)((float)sondes[k].altM / v * 1000.0f);
    }
    if (streamUp && now - stLastFrameMs >= fallMs) {
      stAlertedLost = true;
      stSigLost = false;
      stPhase = STP_LANDED;
      if (k >= 0) Serial.printf("Balon uyarisi: %s sinyali kesildi, son yer %.4f %.4f, %d m\n", stSerial, sondes[k].lat, sondes[k].lon, sondes[k].altM);
      stSound(2);
      stDirty = true;
      needFullPush = true;                              // (radardaki "LANDING" yazısı "DOWN?" olur)
    } else if (!stSigLost) {
      stSigLost = true;
      if (k >= 0) Serial.printf("Balon: %s duyulmuyor (%s), son yukseklik %d m: henuz 'indi' denmiyor\n", stSerial, streamUp ? "akis ayakta" : "akis kopuk", sondes[k].altM);
      stDirty = true;
    }
  }
  const uint32_t minGap = stGraph ? 5000UL : 1000UL;    // (grafik daha seyrek yenilenir)
  if (screen == SCR_SONDE_TRACK && ((stDirty && now - stDrawMs >= minGap) || now - stDrawMs >= 10000UL)) drawSondeTrackBody();
}

// ---------- radar ----------
// Radar tuvaline (drawRadarFrame'den, hedeflerden sonra): izlenen balonun izi (yükseliş mavi, alçalış sarı), patlama
// noktası, kesik çizgiyle tahmini iniş yeri; SondeHub'ın tahmini varsa beyaz noktalarla yolu ve iniş yerinde beyaz
// kare ("SH"). Yalnızca TRACK açıkken çizilir.
static void stDrawRadar() {
  if (!stOn || stHist == nullptr || stHistN == 0) return;
  if (stHistHomeLat != homeLat || stHistHomeLon != homeLon) stReproject();
  const float kx = R * X_CORR / rangeKm, ky = R * Y_CORR / rangeKm, r2 = rangeKm * rangeKm;
  const bool burst = stBurst && stTopXe * stTopXe + stTopYn * stTopYn <= r2;
  const bool est = stEstOk && stEstXe * stEstXe + stEstYn * stEstYn <= r2;
  const int bx = CX + (int)lroundf(stTopXe * kx), by = CY - (int)lroundf(stTopYn * ky);
  const int ex = CX + (int)lroundf(stEstXe * kx), ey = CY - (int)lroundf(stEstYn * ky);
  // önce yazılar (siyah zeminli), sonra çizgiler: yazı izi örtmesin
  radarCanvas.setTextSize(1);
  if (burst) {
    radarCanvas.setTextColor(C_WHITE, C_BLACK);
    radarCanvas.setTextDatum(bottom_center);            // (çarpının üstünde: balonun etiketi sağında durur)
    radarCanvas.drawString(tr("BURST"), bx, by - 6);
  }
  if (est) {
    radarCanvas.setTextColor(C_YELLOW, C_BLACK);
    radarCanvas.setTextDatum(top_center);               // (nişanın altında)
    radarCanvas.drawString(stPhase == STP_LANDED ? tr("DOWN?") : tr("LANDING"), ex, ey + 13);
  }
  const bool shp = spFor(stSerial);                     // SondeHub'ın tahmini: beyaz noktalı yol, iniş yerinde beyaz kare ve "SH"
  const bool shIn = shp && sp->xe * sp->xe + sp->yn * sp->yn <= r2;
  const int sx = shp ? CX + (int)lroundf(sp->xe * kx) : 0, sy = shp ? CY - (int)lroundf(sp->yn * ky) : 0;
  if (shIn) {
    radarCanvas.setTextColor(C_WHITE, C_BLACK);
    radarCanvas.setTextDatum(bottom_center);
    radarCanvas.drawString(tr("SH"), sx, sy - 8);
  }
  radarCanvas.setTextDatum(top_left);
  if (shp) {
    const int lx = CX + (int)lroundf(stHist[stHistN - 1].xe * kx), ly = CY - (int)lroundf(stHist[stHistN - 1].yn * ky);   // balonun şimdiki yeri
    for (int i = 0; i < sp->n; i++) {
      const StPt& p = sp->path[i];
      if (p.xe * p.xe + p.yn * p.yn > r2) continue;
      const int x = CX + (int)lroundf(p.xe * kx), y = CY - (int)lroundf(p.yn * ky);
      if (x >= lx - 14 && x <= lx + 74 && y >= ly - 16 && y <= ly + 12) continue;   // (balonun etiketini örtmesin)
      radarCanvas.fillRect(x - 1, y - 1, 2, 2, C_WHITE);
    }
    if (shIn) {
      radarCanvas.drawRect(sx - 5, sy - 5, 11, 11, C_WHITE);
      radarCanvas.drawRect(sx - 4, sy - 4, 9, 9, C_WHITE);
    }
  }
  int px = 0, py = 0;
  bool pin = false;
  for (int i = 0; i < stHistN; i++) {
    const StPt& p = stHist[i];
    const bool in = p.xe * p.xe + p.yn * p.yn <= r2;
    const int x = CX + (int)lroundf(p.xe * kx), y = CY - (int)lroundf(p.yn * ky);
    if (in && pin) radarCanvas.drawLine(px, py, x, y, stTurnUnix != 0 && p.unix > stTurnUnix ? C_YELLOW : C_BLUE);
    px = x;
    py = y;
    pin = in;
  }
  if (burst) {                                          // patlama noktası: beyaz çarpı
    radarCanvas.drawLine(bx - 4, by - 4, bx + 4, by + 4, C_WHITE);
    radarCanvas.drawLine(bx - 4, by + 4, bx + 4, by - 4, C_WHITE);
  }
  if (est) {                                            // tahmini iniş: son yerden kesik çizgi ve nişan
    const StPt& last = stHist[stHistN - 1];
    const float dx = stEstXe - last.xe, dy = stEstYn - last.yn;
    const int n = (int)(hypotf(dx * kx, dy * ky) / 5.0f);
    for (int k = 0; k + 1 <= n; k += 2) {
      const float a = (float)k / (float)n, b = (float)(k + 1) / (float)n;
      const float ax = last.xe + dx * a, ay = last.yn + dy * a, cx = last.xe + dx * b, cy = last.yn + dy * b;
      if (ax * ax + ay * ay > r2 || cx * cx + cy * cy > r2) continue;
      radarCanvas.drawLine(CX + (int)lroundf(ax * kx), CY - (int)lroundf(ay * ky), CX + (int)lroundf(cx * kx), CY - (int)lroundf(cy * ky), C_YELLOW);
    }
    radarCanvas.drawCircle(ex, ey, 6, C_YELLOW);
    radarCanvas.drawLine(ex - 10, ey, ex - 3, ey, C_YELLOW);
    radarCanvas.drawLine(ex + 3, ey, ex + 10, ey, C_YELLOW);
    radarCanvas.drawLine(ex, ey - 10, ex, ey - 3, C_YELLOW);
    radarCanvas.drawLine(ex, ey + 3, ex, ey + 10, C_YELLOW);
  }
}

// ---------- sayfa ----------
static void stOpen(int idx) {
  if (idx < 0 || idx >= sondeN) return;
  snprintf(stPage, sizeof(stPage), "%s", sondes[idx].serial);
  stQr = 0;
  stGraph = false;
  showScreen(SCR_SONDE_TRACK);
}

// HOME'un alt satırından açılış (ana dosya bu sekmenin değişkenlerini göremez)
static int stTrackedIndex() {
  return stFind();
}

static void stOpenTracked() {
  const int i = stFind();
  if (i >= 0) stOpen(i);
}

static void stRow(int row, const char* label, const char* value, uint16_t color) {
  label = tr(label);   // v5.60: language
  const int y = 96 + row * 25;
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(label, 20, y);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(value, 150, y);
}

// QR kod görünümü: telefonla okutulunca haritayı o noktada açar (son duyulan yer ya da kaba iniş tahmini)
static void drawSondeQr() {
  char buf[96], url[64];
  const int sel = stIndexOf(stPage);
  lcd.fillRect(15, 60, 450, 336, TFT_BLACK);
  if (sel < 0) { uiCenterText(tr("no longer in the list"), 180, green); return; }
  const SondeRec& s = sondes[sel];
  float la = s.lat, lo = s.lon, drift;
  uint32_t eta;
  float ela, elo;
  int cover;
  const bool est = stEstimateFor(sel, ela, elo, eta, drift, cover);
  const bool shp = spFor(s.serial);
  if (stQr == 2 && !est) stQr = 3;                      // (tahminimiz yoksa atla)
  if (stQr == 3 && !shp) stQr = 1;
  if (stQr == 2) { la = ela; lo = elo; }
  else if (stQr == 3) { la = sp->lat; lo = sp->lon; }
  else stQr = 1;
  snprintf(url, sizeof(url), "https://maps.google.com/?q=%.5f,%.5f", la, lo);
  lcd.setTextDatum(top_center);
  if (!qrMake(url)) { uiCenterText(tr("address too long for the code"), 180, green); return; }
  qrDraw(129, 64, 6);
  lcd.setTextSize(2);
  lcd.setTextColor(stQr == 2 ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE, TFT_BLACK);
  lcd.drawString(stQr == 3 ? tr("SONDEHUB'S PREDICTION") : stQr == 2 ? tr("LANDING ESTIMATE") : tr("LAST HEARD POSITION"), 240, 296);
  snprintf(buf, sizeof(buf), "%.5f / %.5f", la, lo);
  lcd.drawString(buf, 240, 318);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("scan with your phone's camera: the map opens at this point"), 240, 346);
  lcd.drawString(est && shp ? tr("tap the code: last position / estimate here / SondeHub's prediction") : est ? tr("tap the code to switch between the last position and the estimate") :
                 shp ? tr("tap the code to switch between the last position and SondeHub's prediction") : tr("(no landing estimate: the balloon is not coming down)"), 240, 360);
  lcd.drawString(url, 240, 378);
}

// Sayfanın dört düğmesi
const int STB_BACK_X = 16, STB_BACK_W = 100, STB_TRACK_X = 122, STB_TRACK_W = 124, STB_GRAPH_X = 252, STB_GRAPH_W = 100, STB_QR_X = 358, STB_QR_W = 106;
const int STG_X = 62, STG_Y = 96, STG_W = 386, STG_H = 188;                      // grafik alanı

// Grafik görünümü (GRAPH): yükseklik-zaman eğrisi (yükseliş mavi, alçalış sarı), patlama noktası, kesik çizgiyle
// tahmini alçalma; altında en yüksek nokta, hızlar, en güçlü rüzgâr ve rüzgâr profilinin kapsamı
static void drawSondeGraph() {
  char buf[96], a[16], b[16];
  lcd.fillRect(15, 60, 450, 336, TFT_BLACK);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(tr("FLIGHT PROFILE"), 20, 64);
  lcd.setTextDatum(top_right);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("tap the graph: AIR PROFILE"), 460, 68);
  lcd.setTextDatum(top_left);
  if (stHist == nullptr || stHistN == 0 || stPage[0] == 0 || strcmp(stPage, stHistSerial) != 0) {
    uiCenterText(tr("no flight record for this balloon"), 170, green);
    lcd.setTextDatum(top_center);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("the record is kept while TRACK follows this balloon"), 240, 200);
    return;
  }
  const StPt& first = stHist[0];
  const StPt& last = stHist[stHistN - 1];
  const bool falling = stEstOk && stPhase == STP_DESCENT;
  const bool shp = spFor(stHistSerial) && sp->landUnix > first.unix;
  uint32_t t0 = first.unix, t1 = last.unix;
  if (falling && stEstUnix + stEstEta > t1) t1 = stEstUnix + stEstEta;           // tahmini iniş anına kadar
  if (shp && sp->landUnix > t1 && sp->landUnix - t0 < 8UL * 3600UL) t1 = sp->landUnix;   // SondeHub'ın tahmini inişine kadar
  if (t1 < t0 + 600) t1 = t0 + 600;
  const float span = (float)(t1 - t0);
  float maxM = isnan(stMaxAltM) ? 0.0f : stMaxAltM;
  for (int i = 0; i < stHistN; i++) if ((float)stHist[i].altM > maxM) maxM = (float)stHist[i].altM;
  float plotM = maxM;                                   // (eksen, SondeHub'ın beklediği patlama yüksekliğini de alsın)
  if (shp) for (int i = 0; i < sp->n; i++) if ((float)sp->path[i].altM > plotM) plotM = (float)sp->path[i].altM;
  const float unitM = unitAlt ? 1000.0f : 304.8f;       // eksen birimi: km ya da bin fit
  const int stepU = unitAlt ? 5 : 20;
  int topU = ((int)ceilf(plotM / unitM / (float)stepU)) * stepU;
  if (topU < stepU) topU = stepU;
  const float topM = (float)topU * unitM;
  const uint16_t cUp = uiRgb(0, 180, 255);
  // ızgara ve eksenler
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.setTextDatum(middle_right);
  for (int v = 0; v <= topU; v += stepU) {
    const int y = STG_Y + STG_H - (int)lroundf((float)v / (float)topU * STG_H);
    if (v > 0) for (int x = STG_X; x <= STG_X + STG_W; x += 4) lcd.drawPixel(x, y, greenDim);
    snprintf(buf, sizeof(buf), "%d", v);
    lcd.drawString(buf, STG_X - 5, y);
  }
  lcd.setTextDatum(top_right);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(unitAlt ? tr("km") : tr("kft"), STG_X - 5, STG_Y - 16);
  static const int TICK_MIN[6] = {5, 10, 15, 30, 60, 120};
  uint32_t tick = 240UL * 60UL;
  for (int i = 0; i < 6; i++) if (span / (float)(TICK_MIN[i] * 60) <= 6.0f) { tick = (uint32_t)TICK_MIN[i] * 60UL; break; }
  lcd.setTextDatum(top_center);
  lcd.setTextColor(green, TFT_BLACK);
  for (uint32_t t = (t0 / tick + 1) * tick; t < t1; t += tick) {
    const int x = STG_X + (int)lroundf((float)(t - t0) / span * STG_W);
    for (int y = STG_Y; y <= STG_Y + STG_H; y += 4) lcd.drawPixel(x, y, greenDim);
    if (x < STG_X + 16 || x > STG_X + STG_W - 16) continue;
    snprintf(buf, sizeof(buf), "%02d:%02d", (int)((t / 3600UL) % 24UL), (int)((t / 60UL) % 60UL));
    lcd.drawString(buf, x, STG_Y + STG_H + 5);
  }
  lcd.drawFastVLine(STG_X, STG_Y, STG_H + 1, green);
  lcd.drawFastHLine(STG_X, STG_Y + STG_H, STG_W + 1, green);
  if (!isnan(homeAltM) && homeAltM > 0.0f && homeAltM < topM) {                  // yer (ev konumunun yüksekliği)
    lcd.drawFastHLine(STG_X, STG_Y + STG_H - (int)lroundf(homeAltM / topM * STG_H), STG_W + 1, greenDim);
  }
  if (shp) {                                            // SondeHub'ın tahmini yol: beyaz noktalar
    for (int i = 0; i < sp->n; i++) {
      const StPt& p = sp->path[i];
      if (p.unix < t0 || p.unix > t1) continue;
      const int x = STG_X + (int)lroundf((float)(p.unix - t0) / span * STG_W);
      const int y = STG_Y + STG_H - (int)lroundf((float)p.altM / topM * STG_H);
      lcd.fillRect(x - 1, y - 1, 2, 2, TFT_WHITE);
    }
  }
  // eğri
  int px = 0, py = 0;
  for (int i = 0; i < stHistN; i++) {
    const StPt& p = stHist[i];
    const int x = STG_X + (int)lroundf((float)(p.unix - t0) / span * STG_W);
    const int y = STG_Y + STG_H - (int)lroundf((float)p.altM / topM * STG_H);
    if (i > 0) {
      const uint16_t c = stTurnUnix != 0 && p.unix > stTurnUnix ? (uint16_t)TFT_YELLOW : cUp;
      lcd.drawLine(px, py, x, y, c);
      lcd.drawLine(px, py - 1, x, y - 1, c);
    } else lcd.fillRect(x - 1, y - 2, 3, 3, cUp);
    px = x;
    py = y;
  }
  // tahmini alçalma: son noktadan yere, kesik çizgi
  if (falling) {
    const float ground = isnan(homeAltM) ? 0.0f : homeAltM;
    float h = (float)last.altM, t = (float)(last.unix - t0);
    float sl = stSinkSl;
    if (isnan(sl)) sl = 5.0f;
    int qx = px, qy = py, n = 0;
    while (h > ground && n < 600) {
      const float step = h - ground < 100.0f ? h - ground : 100.0f;
      const float v = sl / sqrtf(expf(-(h - step * 0.5f) / 7200.0f));
      t += step / (v < 0.5f ? 0.5f : v);
      h -= step;
      n++;
      if (n % 4 != 0 && h > ground) continue;           // 400 m'lik parçalar
      const int x = STG_X + (int)lroundf(t / span * STG_W), y = STG_Y + STG_H - (int)lroundf(h / topM * STG_H);
      if (((n - 1) / 4) % 2 == 0 && x <= STG_X + STG_W) lcd.drawLine(qx, qy, x, y, TFT_YELLOW);
      qx = x;
      qy = y;
    }
  }
  if (stBurst && stTopUnix >= t0) {                     // patlama noktası
    const int x = STG_X + (int)lroundf((float)(stTopUnix - t0) / span * STG_W);
    const int y = STG_Y + STG_H - (int)lroundf(stMaxAltM / topM * STG_H);
    lcd.drawLine(x - 4, y - 4, x + 4, y + 4, TFT_WHITE);
    lcd.drawLine(x - 4, y + 4, x + 4, y - 4, TFT_WHITE);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setTextDatum(x > STG_X + STG_W - 60 ? middle_right : middle_left);
    lcd.drawString(tr("BURST"), x > STG_X + STG_W - 60 ? x - 8 : x + 8, y + 12);
  }
  // özet satırları
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  fmtAltitude(a, sizeof(a), (int)lroundf(maxM / 0.3048f));
  if (stBurst) snprintf(buf, sizeof(buf), tr("BURST %s at %02d:%02d UTC"), a, (int)((stTopUnix / 3600UL) % 24UL), (int)((stTopUnix / 60UL) % 60UL));
  else         snprintf(buf, sizeof(buf), tr("HIGHEST SEEN %s"), a);
  lcd.drawString(buf, 240, 306);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  const float climb = stTopUnix > first.unix && !isnan(stMaxAltM) ? (stMaxAltM - (float)first.altM) / (float)(stTopUnix - first.unix) : NAN;
  if (stPhase == STP_DESCENT || stPhase == STP_LANDED) {
    const int k = stIndexOf(stPage);
    const float now = k >= 0 ? sondes[k].velV : NAN;
    if (!isnan(stSinkSl) && !isnan(now) && !isnan(climb) && stBurst) snprintf(buf, sizeof(buf), tr("up %.1f m/s on average; down %.1f m/s now, %.1f m/s near the ground"), climb, -now, stSinkSl);
    else if (!isnan(stSinkSl) && !isnan(now))                        snprintf(buf, sizeof(buf), tr("down %.1f m/s now, about %.1f m/s near the ground"), -now, stSinkSl);
    else                                                             snprintf(buf, sizeof(buf), tr("coming down"));
  } else if (!isnan(climb) && climb > 0.0f) snprintf(buf, sizeof(buf), tr("climbing %.1f m/s on average since %02d:%02d UTC"), climb, (int)((first.unix / 3600UL) % 24UL), (int)((first.unix / 60UL) % 60UL));
  else snprintf(buf, sizeof(buf), tr("followed since %02d:%02d UTC"), (int)((first.unix / 3600UL) % 24UL), (int)((first.unix / 60UL) % 60UL));
  lcd.drawString(buf, 240, 327);
  int best = -1, lo = -1, hi = -1, layers = 0;          // rüzgâr profili: en güçlü katman, ölçülen aralık
  float bestV = -1.0f;
  for (int i = 0; i < ST_LAYERS; i++) {
    if (stWc[i] == 0) continue;
    layers++;
    if (lo < 0) lo = i;
    hi = i;
    const float v = hypotf(stWe[i], stWn[i]);
    if (v > bestV) { bestV = v; best = i; }
  }
  if (best >= 0) {
    float dir = atan2f(stWe[best], stWn[best]) / DEG_TO_RAD;
    if (dir < 0.0f) dir += 360.0f;
    fmtAltitude(a, sizeof(a), (int)lroundf(((float)best + 0.5f) * ST_LAYER_M / 0.3048f));
    snprintf(buf, sizeof(buf), tr("strongest wind it met: %.0f km/h towards %s at %s"), bestV * 3.6f, compass16(dir), a);
    lcd.drawString(buf, 240, 339);
    fmtAltitude(a, sizeof(a), (int)lroundf((float)lo * ST_LAYER_M / 0.3048f));
    fmtAltitude(b, sizeof(b), (int)lroundf((float)(hi + 1) * ST_LAYER_M / 0.3048f));
    if (falling) snprintf(buf, sizeof(buf), tr("winds recorded from %s to %s: known for %d%% of the way down"), a, b, stEstCover);
    else         snprintf(buf, sizeof(buf), tr("winds recorded from %s to %s (%d layers of 500 m)"), a, b, layers);
    lcd.drawString(buf, 240, 351);
  } else lcd.drawString(tr("no wind recorded yet"), 240, 339);
  if (shp) {                                            // SondeHub'ın tahmini (beyaz noktalar)
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    if (!isnan(sp->burstAltM) && sp->burstUnix != 0) {
      fmtAltitude(a, sizeof(a), (int)lroundf(sp->burstAltM / 0.3048f));
      snprintf(buf, sizeof(buf), tr("SondeHub (white dots): burst near %s %02d:%02d, landing %02d:%02d UTC"), a, (int)((sp->burstUnix / 3600UL) % 24UL), (int)((sp->burstUnix / 60UL) % 60UL),
               (int)((sp->landUnix / 3600UL) % 24UL), (int)((sp->landUnix / 60UL) % 60UL));
    } else snprintf(buf, sizeof(buf), tr("SondeHub (white dots): landing %02d:%02d UTC"), (int)((sp->landUnix / 3600UL) % 24UL), (int)((sp->landUnix / 60UL) % 60UL));
    lcd.drawString(buf, 240, 363);
  }
  lcd.setTextColor(greenDim, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("blue up, yellow down, dashed estimate, x burst; %d points %lu s apart"), stHistN, (unsigned long)stHistGapS);
  lcd.drawString(buf, 240, 378);
}

// Hava profili görünümü (GRAPH açıkken grafiğe dokununca): solda sıcaklık ve çiy noktası, sağda M; altında kanal
// değerlendirmesi (saAnalyse) ve son ölçümler
static void drawSondeAir() {
  char buf[96], a[16], b[16];
  lcd.fillRect(15, 60, 450, 336, TFT_BLACK);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(tr("AIR PROFILE"), 20, 64);
  lcd.setTextDatum(top_right);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("tap the graph: FLIGHT PROFILE"), 460, 68);
  int lo = -1, hi = -1, layers = 0;
  const bool mine = stAir != nullptr && stPage[0] != 0 && !strcmp(stPage, stHistSerial);
  if (mine) {
    for (int k = 0; k < SA_BINS; k++) {
      if (stAir->n[k] == 0) continue;
      if (lo < 0) lo = k;
      hi = k;
      layers++;
    }
  }
  if (layers < 2) {
    uiCenterText(tr("no air readings below 6000 m yet"), 170, green);
    lcd.setTextDatum(top_center);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("temperature and humidity are recorded while TRACK follows this balloon,"), 240, 200);
    lcd.drawString(tr("below 6000 m, on its way up or down; not every sonde sends them"), 240, 214);
    return;
  }
  // eksenler: yükseklik (ortak), solda sıcaklık / çiy noktası, sağda M
  const float spanM = (float)(hi + 1 - lo) * SA_BIN_M;  // eksen adımı birime göre yuvarlak: 500 / 1000 m ya da 2000 / 5000 ft
  const float hStep = unitAlt ? (spanM > 3000.0f ? 1000.0f : 500.0f) : (spanM > 3000.0f ? 1524.0f : 609.6f);
  const float hLo = floorf((float)lo * SA_BIN_M / hStep) * hStep;
  float hHi = ceilf((float)(hi + 1) * SA_BIN_M / hStep) * hStep;
  if (hHi < hLo + 2.0f * hStep) hHi = hLo + 2.0f * hStep;
  float tMin = 1e9f, tMax = -1e9f, mMin = 1e9f, mMax = -1e9f;
  for (int k = lo; k <= hi; k++) {
    float m, n;
    bool est;
    if (!saM(k, m, n, est)) continue;
    const float e = stAir->rh[k] * 0.01f * saEs(stAir->t[k]);
    const float lg = logf(fmaxf(e, 0.001f) / 6.112f), td = 243.12f * lg / (17.62f - lg);
    if (stAir->t[k] > tMax) tMax = stAir->t[k];
    if (td < tMin) tMin = td;
    if (stAir->t[k] < tMin) tMin = stAir->t[k];
    if (m < mMin) mMin = m;
    if (m > mMax) mMax = m;
  }
  tMin = floorf(tMin / 10.0f) * 10.0f;
  tMax = ceilf(tMax / 10.0f) * 10.0f;
  if (tMax < tMin + 10.0f) tMax = tMin + 10.0f;
  mMin = floorf(mMin / 20.0f) * 20.0f;
  mMax = ceilf(mMax / 20.0f) * 20.0f;
  if (mMax < mMin + 20.0f) mMax = mMin + 20.0f;
  const int LX = 62, LW = 172, RX = 274, RW = 174, PY = 96, PH = 168;
  const uint16_t cDew = uiRgb(0, 180, 255), cDuct = uiRgb(255, 80, 80);
  lcd.setTextSize(1);
  for (float h = hLo; h <= hHi + 1.0f; h += hStep) {
    const int y = PY + PH - (int)lroundf((h - hLo) / (hHi - hLo) * PH);
    for (int x = LX; x <= LX + LW; x += 4) lcd.drawPixel(x, y, greenDim);
    for (int x = RX; x <= RX + RW; x += 4) lcd.drawPixel(x, y, greenDim);
    fmtAltitude(a, sizeof(a), (int)lroundf(h / 0.3048f));
    lcd.setTextDatum(middle_right);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(a, LX - 5, y);
  }
  lcd.drawRect(LX, PY, LW + 1, PH + 1, green);
  lcd.drawRect(RX, PY, RW + 1, PH + 1, green);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.0fC", tMin);
  lcd.drawString(buf, LX, PY + PH + 5);
  snprintf(buf, sizeof(buf), "%.0f", mMin);
  lcd.drawString(buf, RX, PY + PH + 5);
  lcd.setTextDatum(top_right);
  snprintf(buf, sizeof(buf), "%.0fC", tMax);
  lcd.drawString(buf, LX + LW, PY + PH + 5);
  snprintf(buf, sizeof(buf), "%.0f M", mMax);
  lcd.drawString(buf, RX + RW, PY + PH + 5);
  // eğriler
  int pk = -1, pty = 0, ptx = 0, pdx = 0, pmx = 0;
  for (int k = lo; k <= hi; k++) {
    float m, n;
    bool est;
    if (!saM(k, m, n, est)) continue;
    const float h = ((float)k + 0.5f) * SA_BIN_M;
    const float e = stAir->rh[k] * 0.01f * saEs(stAir->t[k]);
    const float lg = logf(fmaxf(e, 0.001f) / 6.112f), td = 243.12f * lg / (17.62f - lg);
    const int y = PY + PH - (int)lroundf((h - hLo) / (hHi - hLo) * PH);
    const int tx = LX + (int)lroundf((stAir->t[k] - tMin) / (tMax - tMin) * LW), dx = LX + (int)lroundf((td - tMin) / (tMax - tMin) * LW);
    const int mx = RX + (int)lroundf((m - mMin) / (mMax - mMin) * RW);
    if (pk >= 0 && k - pk <= 3) {
      lcd.drawLine(pdx, pty, dx, y, cDew);
      lcd.drawLine(ptx, pty, tx, y, TFT_YELLOW);
      const bool duct = sdState == SD_DUCT && h <= sdTopM + 1.0f && ((float)pk + 0.5f) * SA_BIN_M >= sdBaseM - 1.0f;
      lcd.drawLine(pmx, pty, mx, y, duct ? cDuct : (uint16_t)TFT_WHITE);
      if (duct) lcd.drawLine(pmx + 1, pty, mx + 1, y, cDuct);
    } else {
      lcd.drawPixel(tx, y, TFT_YELLOW);
      lcd.drawPixel(dx, y, cDew);
      lcd.drawPixel(mx, y, TFT_WHITE);
    }
    pk = k;
    pty = y;
    ptx = tx;
    pdx = dx;
    pmx = mx;
  }
  // değerlendirme
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  if (sdState == SD_DUCT) {
    fmtAltitude(a, sizeof(a), (int)lroundf(sdBaseM / 0.3048f));
    fmtAltitude(b, sizeof(b), (int)lroundf(sdTopM / 0.3048f));
    snprintf(buf, sizeof(buf), tr("DUCT %s-%s (dM %.0f)"), a, b, sdDM);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  } else if (sdState == SD_STRONG) {
    fmtAltitude(a, sizeof(a), (int)lroundf(sdGradM / 0.3048f));
    snprintf(buf, sizeof(buf), tr("STEEP GRADIENT near %s"), a);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  } else if (sdState == SD_NO_DUCT) {
    snprintf(buf, sizeof(buf), tr("NO DUCT in this profile"));
    lcd.setTextColor(greenBright, TFT_BLACK);
  } else {
    snprintf(buf, sizeof(buf), tr("TOO FEW LAYERS YET (%d)"), layers);
    lcd.setTextColor(green, TFT_BLACK);
  }
  lcd.drawString(buf, 240, 290);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  if (sdState != SD_NONE) {
    fmtAltitude(a, sizeof(a), (int)lroundf(sdGradM / 0.3048f));
    snprintf(buf, sizeof(buf), tr("steepest gradient %.0f N/km near %s (standard -40, duct below -157)"), sdGrad, a);
    lcd.drawString(buf, 240, 312);
  }
  fmtAltitude(a, sizeof(a), (int)lroundf((float)lo * SA_BIN_M / 0.3048f));
  fmtAltitude(b, sizeof(b), (int)lroundf((float)(hi + 1) * SA_BIN_M / 0.3048f));
  snprintf(buf, sizeof(buf), tr("profile %s to %s, %d layers of 50 m%s"), a, b, layers, sdPresEst ? tr(", pressure from standard air") : "");
  lcd.drawString(buf, 240, 324);
  if (sdUnix != 0 && !strcmp(sdSerial, stHistSerial)) {
    char d[16];
    fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, sdLat, sdLon));
    snprintf(buf, sizeof(buf), tr("measured by %s until %02d:%02d UTC, %s %s of you"), sdSerial, (int)((sdUnix / 3600UL) % 24UL), (int)((sdUnix / 60UL) % 60UL), d, compass16(bearingDeg(homeLat, homeLon, sdLat, sdLon)));
    lcd.drawString(buf, 240, 336);
  }
  const int sel = stIndexOf(stPage);
  if (sel >= 0 && (!isnan(sondes[sel].battV) || sondes[sel].sats >= 0)) {
    buf[0] = 0;
    if (!isnan(sondes[sel].battV)) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), tr("battery %.1f V"), sondes[sel].battV);
    if (sondes[sel].sats >= 0)     snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), tr("%s%d GPS satellites"), buf[0] ? ", " : "", (int)sondes[sel].sats);
    lcd.drawString(buf, 240, 348);
  }
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("a single sounding at the balloon's place; affected bands are not worked out"), 240, 364);
  lcd.drawString(tr("left: temperature (yellow), dew point (blue); right: M (white), duct (red)"), 240, 378);
}

static void drawSondeTrackBody() {
  char buf[96], a[16], d[16], g[8];
  stDrawMs = millis();
  stDirty = false;
  if (stQr) { drawSondeQr(); return; }
  if (stGraph == 2) { drawSondeAir(); return; }
  if (stGraph) { drawSondeGraph(); return; }
  lcd.fillRect(15, 60, 450, 336, TFT_BLACK);
  const int sel = stIndexOf(stPage);
  if (sel < 0) {
    uiCenterText(tr("no longer in the list"), 180, green);
    return;
  }
  const SondeRec& s = sondes[sel];
  const bool mine = stOn && !strcmp(s.serial, stSerial);                         // bu satır izlenen balon mu
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t age = unix > s.unix ? unix - s.unix : 0;
  const int phase = mine ? stPhase : (!isnan(s.velV) && s.velV < -1.0f ? STP_DESCENT : !isnan(s.velV) && s.velV > 1.0f ? STP_ASCENT : STP_UNKNOWN);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  if (phase == STP_LANDED || age > 300)   { snprintf(buf, sizeof(buf), tr("LAST HEARD %lu min ago"), (unsigned long)(age / 60)); lcd.setTextColor(TFT_WHITE, TFT_BLACK); }
  else if (phase == STP_DESCENT)          { snprintf(buf, sizeof(buf), tr("DESCENDING")); lcd.setTextColor(TFT_YELLOW, TFT_BLACK); }
  else if (phase == STP_ASCENT)           { snprintf(buf, sizeof(buf), tr("ASCENDING")); lcd.setTextColor(greenBright, TFT_BLACK); }
  else                                    { snprintf(buf, sizeof(buf), tr("IN FLIGHT")); lcd.setTextColor(greenBright, TFT_BLACK); }
  lcd.drawString(buf, 20, 64);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (!isnan(s.freqMHz)) snprintf(buf, sizeof(buf), "%s %s  %.3f MHz", s.amateur ? tr("amateur balloon") : tr("radiosonde"), s.type, s.freqMHz);
  else                   snprintf(buf, sizeof(buf), "%s %s", s.amateur ? tr("amateur balloon") : tr("radiosonde"), s.type);
  lcd.setTextDatum(top_right);
  lcd.drawString(buf, 460, 68);
  if (s.altM != NO_VALUE) {
    fmtAltitude(a, sizeof(a), (int)lroundf(s.altM / 0.3048f));
    if (mine && !isnan(stMaxAltM) && stMaxAltM > s.altM + 300) { char m[16]; fmtAltitude(m, sizeof(m), (int)lroundf(stMaxAltM / 0.3048f)); snprintf(buf, sizeof(buf), tr("%s (max %s)"), a, m); }
    else snprintf(buf, sizeof(buf), "%s", a);
  } else snprintf(buf, sizeof(buf), "--");
  stRow(0, "HEIGHT", buf, TFT_WHITE);
  if (!isnan(s.velV)) snprintf(buf, sizeof(buf), "%+.1f m/s", s.velV); else snprintf(buf, sizeof(buf), "--");
  stRow(1, "CLIMB", buf, !isnan(s.velV) && s.velV < -1.0f ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE);
  if (!isnan(s.velH) && !isnan(s.heading)) snprintf(buf, sizeof(buf), tr("%.0f km/h to %03.0f %s"), s.velH * 3.6f, s.heading, compass16(s.heading));
  else snprintf(buf, sizeof(buf), "--");
  stRow(2, "DRIFT", buf, TFT_WHITE);
  fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, s.lat, s.lon));
  const float brg = bearingDeg(homeLat, homeLon, s.lat, s.lon);
  snprintf(buf, sizeof(buf), "%s %s (%03.0f)", d, compass16(brg), brg);
  stRow(3, "FROM YOU", buf, TFT_WHITE);
  maidenhead(s.lat, s.lon, g);
  snprintf(buf, sizeof(buf), "%.4f/%.4f %s", s.lat, s.lon, g);
  stRow(4, "POSITION", buf, TFT_WHITE);
  buf[0] = 0;                                           // sondanın ölçümleri: sıcaklık, nem, basınç, pil
  if (!isnan(s.tempC))   snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "%.1fC ", s.tempC);
  if (!isnan(s.humPct))  snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "%.0f%% ", s.humPct);
  if (!isnan(s.presHpa)) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), s.presHpa < 100.0f ? "%.1fhPa " : "%.0fhPa ", s.presHpa);
  if (!isnan(s.battV))   snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "%.1fV", s.battV);
  if (!buf[0]) snprintf(buf, sizeof(buf), "--");
  stRow(5, "AIR", buf, TFT_WHITE);
  const time_t tt = (time_t)s.unix;
  struct tm tmv;
  gmtime_r(&tt, &tmv);
  if (age < 120) snprintf(buf, sizeof(buf), tr("%lu s ago (%02d:%02d:%02d UTC)"), (unsigned long)age, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
  else           snprintf(buf, sizeof(buf), tr("%lu min ago (%02d:%02d UTC)"), (unsigned long)(age / 60), tmv.tm_hour, tmv.tm_min);
  stRow(6, "HEARD", buf, age > 300 ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE);
  // iniş tahmini: izlenen balonda kendi ölçtüğü (ve SondeHub tahminindeki model) rüzgârlarla, diğerlerinde rüzgâr sabit
  // sayılarak (kaba); altında, istendiyse, SondeHub'ın kendi tahmini
  float la, lo, drift;
  uint32_t eta;
  int cover;
  const bool spMine = spFor(s.serial);
  const bool spAsked = !strcmp(spSerial, s.serial) && spAskedUnix != 0;
  lcd.setTextDatum(top_center);
  if (stEstimateFor(sel, la, lo, eta, drift, cover)) {
    const int model = stLastModelPct;
    const bool down = phase == STP_LANDED || age > 300;
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    if (model > 0)      snprintf(buf, sizeof(buf), down ? tr("WHERE IT PROBABLY CAME DOWN (winds: own %d%%, model %d%% of the way down)") :
                                                          tr("LANDING ESTIMATE (winds: own %d%%, model %d%% of the way down)"), cover, model);
    else if (cover > 0) snprintf(buf, sizeof(buf), down ? tr("WHERE IT PROBABLY CAME DOWN (its own winds known for %d%% of the way down)") :
                                                          tr("LANDING ESTIMATE (its own winds known for %d%% of the way down)"), cover);
    else                snprintf(buf, sizeof(buf), "%s", down ? tr("WHERE IT PROBABLY CAME DOWN (rough: steady wind and standard air assumed)") :
                                                                tr("ROUGH LANDING ESTIMATE (steady wind and standard air assumed)"));
    lcd.drawString(buf, 240, 280);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    const float hd = distanceKm(homeLat, homeLon, la, lo);
    fmtDistance(d, sizeof(d), hd);
    snprintf(buf, sizeof(buf), "%.4f / %.4f", la, lo);
    lcd.drawString(buf, 240, 294);
    if (down) snprintf(buf, sizeof(buf), tr("%s %s of you, %.1f km on"), d, compass16(bearingDeg(homeLat, homeLon, la, lo)), drift);
    else snprintf(buf, sizeof(buf), tr("%s %s of you, in %lu min"), d, compass16(bearingDeg(homeLat, homeLon, la, lo)), (unsigned long)((eta + 30) / 60));
    lcd.drawString(buf, 240, 316);
    lcd.setTextSize(1);
    if (spMine) {                                       // SondeHub'ın tahmini (ne kadar eski olduğuyla)
      lcd.setTextColor(TFT_WHITE, TFT_BLACK);
      fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, sp->lat, sp->lon));
      snprintf(buf, sizeof(buf), tr("SondeHub: %.4f / %.4f, %s %s of you, %02d:%02d UTC (%lu min old)"), sp->lat, sp->lon, d, compass16(bearingDeg(homeLat, homeLon, sp->lat, sp->lon)),
               (int)((sp->landUnix / 3600UL) % 24UL), (int)((sp->landUnix / 60UL) % 60UL), (unsigned long)((unix > sp->madeUnix ? unix - sp->madeUnix : 0) / 60));
    } else {
      lcd.setTextColor(greenDim, TFT_BLACK);
      const char* toward = cover > 0 || model > 0 ? (drift > 0.05f ? compass16(bearingDeg(s.lat, s.lon, la, lo)) : "?") : (isnan(s.heading) ? "?" : compass16(s.heading));
      snprintf(buf, sizeof(buf), tr("%.1f km %s of its last position; the higher it still is, the less sure"), drift, toward);
    }
    lcd.drawString(buf, 240, 338);
  } else if (spMine) {                                  // kendi tahminimiz yok (yükseliyor): SondeHub'ınki
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), tr("SONDEHUB'S PREDICTION (made %lu min ago, with its wind model)"), (unsigned long)((unix > sp->madeUnix ? unix - sp->madeUnix : 0) / 60));
    lcd.drawString(buf, 240, 280);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.4f / %.4f", sp->lat, sp->lon);
    lcd.drawString(buf, 240, 294);
    fmtDistance(d, sizeof(d), distanceKm(homeLat, homeLon, sp->lat, sp->lon));
    snprintf(buf, sizeof(buf), tr("%s %s of you, %02d:%02d UTC"), d, compass16(bearingDeg(homeLat, homeLon, sp->lat, sp->lon)), (int)((sp->landUnix / 3600UL) % 24UL), (int)((sp->landUnix / 60UL) % 60UL));
    lcd.drawString(buf, 240, 316);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    if (!isnan(sp->burstAltM) && sp->burstUnix != 0) {
      fmtAltitude(a, sizeof(a), (int)lroundf(sp->burstAltM / 0.3048f));
      snprintf(buf, sizeof(buf), tr("burst expected near %s at %02d:%02d UTC"), a, (int)((sp->burstUnix / 3600UL) % 24UL), (int)((sp->burstUnix / 60UL) % 60UL));
      lcd.drawString(buf, 240, 338);
    }
  } else {
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(tr("a landing estimate appears once the balloon is coming down"), 240, 300);
  }
  // SondeHub tahmini için ipucu satırı (alana dokununca tek istek; aynı balon için en çok 5 dakikada bir)
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  {
    uint16_t hc = greenDim;
    const uint32_t since = spAsked && unix >= spAskedUnix ? unix - spAskedUnix : SP_MIN_GAP_S;
    if (spBusy && spAsked)                         snprintf(buf, sizeof(buf), tr("asking SondeHub for its prediction..."));
    else if (spAsked && spHttp != 0 && spHttp != 1) { snprintf(buf, sizeof(buf), tr("SondeHub's prediction: error %d - tap here to try again in a minute"), spHttp); hc = TFT_YELLOW; }
    else if (spAsked && spHttp == 1 && !spMine)    snprintf(buf, sizeof(buf), tr("SondeHub has no prediction for this balloon"));
    else if (spAsked && since < SP_MIN_GAP_S)      snprintf(buf, sizeof(buf), tr("SondeHub was asked %lu min ago; tap here to ask again in %lu min"), (unsigned long)(since / 60), (unsigned long)((SP_MIN_GAP_S - since + 59) / 60));
    else if (spMine)                               snprintf(buf, sizeof(buf), tr("tap here to ask SondeHub for a newer prediction"));
    else                                           snprintf(buf, sizeof(buf), tr("tap here to ask SondeHub for its own prediction (one request)"));
    lcd.setTextColor(hc, TFT_BLACK);
    lcd.drawString(buf, 240, 352);
  }
  // akış durumu
  uint16_t color = green;
  if (!mine && stOn)                     snprintf(buf, sizeof(buf), tr("TRACK is following %s - press TRACK to follow this one instead"), stSerial);
  else if (!stOn && stFails >= ST_MAX_FAILS) { snprintf(buf, sizeof(buf), tr("live stream failed %d times (error %d): TRACK switched off"), stFails, stHttp); color = TFT_YELLOW; }
  else if (!stOn)                        snprintf(buf, sizeof(buf), tr("TRACK is off: this is the position from the last UPDATE"));
  else if (appMode == MODE_DMR)          { snprintf(buf, sizeof(buf), tr("live stream paused in DMR mode")); color = TFT_YELLOW; }
  else if (stState == ST_ONLINE && stSubscribed) snprintf(buf, sizeof(buf), tr("live from SondeHub: %lu position%s received"), (unsigned long)stFrames, trPl(stFrames));
  else if (stState == ST_ONLINE)         snprintf(buf, sizeof(buf), tr("live stream: connected, subscribing..."));
  else if (stHttp != 0)                  { snprintf(buf, sizeof(buf), tr("live stream: error %d, trying again in a minute"), stHttp); color = TFT_YELLOW; }
  else                                   snprintf(buf, sizeof(buf), tr("live stream: connecting to SondeHub..."));
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 366);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("sound: at burst, landing estimate within 100 km, and when its signal stops"), 240, 380);
}

static void drawSondeTrack() {
  const int sel = stIndexOf(stPage);
  const bool have = sel >= 0;
  uiTitle(have ? sondes[sel].serial : tr("BALLOON"));
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("Source: SondeHub, sondehub.org (CC BY-SA 2.0) - live only while TRACK is on"), 240, 48);
  drawSondeTrackBody();
  const bool mine = have && stOn && !strcmp(stPage, stSerial);
  uiButton(STB_BACK_X, SATB_Y, STB_BACK_W, SATB_H, tr("BACK"), false);
  uiButton(STB_TRACK_X, SATB_Y, STB_TRACK_W, SATB_H, mine ? tr("TRACK ON") : tr("TRACK OFF"), mine);
  uiButton(STB_GRAPH_X, SATB_Y, STB_GRAPH_W, SATB_H, tr("GRAPH"), stGraph);
  uiButton(STB_QR_X, SATB_Y, STB_QR_W, SATB_H, tr("MAP QR"), stQr != 0);
}

static void sondeTrackTap(int x, int y) {
  if (inRect(x, y, STB_BACK_X, SATB_Y, STB_BACK_W, SATB_H)) {
    if (stQr || stGraph) {                              // QR ya da grafik görünümünden sayfaya
      stQr = 0;
      stGraph = false;
      drawSondeTrack();
    } else showScreen(SCR_AIR_XTRA);
    return;
  }
  if (inRect(x, y, STB_QR_X, SATB_Y, STB_QR_W, SATB_H)) {                         // MAP QR: aç / kapat
    stQr = stQr ? 0 : 1;
    stGraph = false;
    drawSondeTrack();
    return;
  }
  if (inRect(x, y, STB_GRAPH_X, SATB_Y, STB_GRAPH_W, SATB_H)) {                   // GRAPH: aç / kapat
    stGraph = stGraph ? 0 : 1;
    stQr = 0;
    drawSondeTrack();
    return;
  }
  if (stGraph && inRect(x, y, 15, 60, 450, 336)) {      // grafiğe dokunmak: uçuş profili <-> hava profili
    stGraph = stGraph == 1 ? 2 : 1;
    drawSondeTrackBody();
    return;
  }
  if (stQr && inRect(x, y, 129, 64, 222, 222)) {        // koda dokunmak: son yer -> tahminimiz -> SondeHub'ın tahmini
    stQr = stQr >= 3 ? 1 : (uint8_t)(stQr + 1);         // (olmayan görünümü drawSondeQr atlar)
    drawSondeTrackBody();
    return;
  }
  if (!stQr && !stGraph && inRect(x, y, 15, 276, 450, 86)) {                    // tahmin alanı: SondeHub'a tek istek
    const int sel = stIndexOf(stPage);
    if (sel >= 0) spRequest(sondes[sel].serial, sondes[sel].amateur);
    drawSondeTrackBody();
    return;
  }
  if (inRect(x, y, STB_TRACK_X, SATB_Y, STB_TRACK_W, SATB_H)) {
    if (stIndexOf(stPage) < 0) return;
    const bool mine = stOn && !strcmp(stPage, stSerial);
    if (mine) stStop(false);
    else { stStop(false); stStart(); }
    drawSondeTrack();
  }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_67_balon_takip() {
  stWe = (float*)memTab((sizeof(float) * (ST_LAYERS)));
  stWn = (float*)memTab((sizeof(float) * (ST_LAYERS)));
  stWc = (uint16_t*)memTab((sizeof(uint16_t) * (ST_LAYERS)));
}