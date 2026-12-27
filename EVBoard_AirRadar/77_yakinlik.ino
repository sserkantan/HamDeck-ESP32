// =====================================================================================================
// MODÜL: APRS yaklaşma alarmı (APRS MENU > NETWORK > PROXIMITY)                        sürüm 5.33
// Herhangi bir istasyon ev konumuna ayarlanan uzaklıktan (RADIUS) daha yakına GİRİNCE uyarı: ses, köşede
// ad ve uzaklık, haritanın durum satırında yön ve hız. Listede olmayan istasyonlar için; arkadaş
// uyarısından (74_arkadas.ino) bağımsızdır.
//
//   Giriş   : istasyonun bir önceki bilinen yeri yarıçapın dışındaydı ve şimdiki yeri içinde. İlk kez
//             içeride görülen istasyon yalnızca hareket ediyorsa (5 km/h ve üstü) uyarır: yarıçapın
//             içindeki sabit istasyonlar (aktarıcı, geçit, ev istasyonu) açılışta uyarı yağdırmaz.
//   Süzgeç  : kendi çağrı işareti (her SSID), nesneler ve öğeler sayılmaz. MOVING ONLY açıkken yalnızca
//             hız bildiren ve 5 km/h ve üstünde gidenler.
//   Tekrar  : aynı istasyon REPEAT AFTER süresi dolmadan yeniden uyarmaz (sınırda gidip gelen konumlar).
//   Uyarı   : SOUND (ses + ekranı uyandırır), SILENT (yalnızca ekranda), OFF (varsayılan). Ses düzeyi ve
//             sessiz saatler SETTINGS > SOUND'daki gibidir.
//   Saklama : NVS "pxr" (yarıçap sırası), "pxg" (tekrar sırası), "pxm" (yalnızca hareketli), "pxa" (uyarı).
//             İzlenen istasyonlar ve son uyarılar yalnızca bellekte.
//
// Ana dosyayla bağlantısı: pxLine (aprsHandleLine ve 57_aprs_rf.ino; aprsP dolu), pxService (loop),
// pxTick (saniyede bir), drawProx / proxTap (SCR_APRS_PROX), pxBadge / pxBadgeKey (köşe etiketi),
// pxMapNote (APRS haritasının durum satırı), pxTileHint (NETWORK kutusu).
// =====================================================================================================

const int PX_RAD_N = 6, PX_GAP_N = 4;
static const float    PX_RAD_KM[PX_RAD_N] = {1, 2, 5, 10, 20, 50};
static const uint16_t PX_GAP_MIN[PX_GAP_N] = {10, 30, 60, 120};
const float PX_MOVING_KMH = 5.0f;
const int PX_TRACK = 48, PX_LOG = 5;
const uint32_t PX_NOTE_S = 600;
enum { PXA_OFF = 0, PXA_SOUND, PXA_SILENT };
enum { PXR_RADIUS = 0, PXR_REPEAT, PXR_MOVING, PXR_ALERT, PXR_ROWS };
const int PX_LIST_Y = 298, PX_LIST_DY = 20;

struct PxTrack { char call[10]; float km; uint32_t seen, alerted; };
struct PxLogRec { char call[10]; float km, brg, kmh; uint32_t unix; };
static PxTrack* pxTr = nullptr;   // 5.52: PSRAM (memInit)
static int      pxTrN = 0;
static PxLogRec pxLog[PX_LOG];                            // en yenisi başta
static int      pxLogN = 0;
static uint8_t  pxRadIdx = 2, pxGapIdx = 1, pxAlert = PXA_OFF;
static bool     pxMovingOnly = false, pxLoaded = false, pxDirty = false;
static bool     pxNoteOn = false;                         // köşedeki ve haritadaki yazı (pxLog[0] için)
static uint32_t pxNoteUnix = 0, pxAlerts = 0, pxDrawMs = 0;

static void pxLoad() {
  pxLoaded = true;
  Preferences pf;
  pf.begin("airradar", true);
  pxRadIdx = pf.getUChar("pxr", 2);
  pxGapIdx = pf.getUChar("pxg", 1);
  pxMovingOnly = pf.getUChar("pxm", 0) != 0;
  pxAlert = pf.getUChar("pxa", PXA_OFF);
  pf.end();
  if (pxRadIdx >= PX_RAD_N) pxRadIdx = 2;
  if (pxGapIdx >= PX_GAP_N) pxGapIdx = 1;
  if (pxAlert > PXA_SILENT) pxAlert = PXA_OFF;
}

static void pxSave() {
  Preferences pf;
  pf.begin("airradar", false);
  pf.putUChar("pxr", pxRadIdx);
  pf.putUChar("pxg", pxGapIdx);
  pf.putUChar("pxm", pxMovingOnly ? 1 : 0);
  pf.putUChar("pxa", pxAlert);
  pf.end();
}

// Çağrı işaretinin SSID'siz kısmı aynı mı (TA6SST, TA6SST-9)
static bool pxSameBase(const char* a, const char* b) {
  size_t i = 0;
  while (a[i] && a[i] != '-' && b[i] && b[i] != '-') {
    if (toupper((unsigned char)a[i]) != toupper((unsigned char)b[i])) return false;
    i++;
  }
  return (a[i] == 0 || a[i] == '-') && (b[i] == 0 || b[i] == '-');
}

static int pxFind(const char* call) {
  for (int i = 0; i < pxTrN; i++) if (strcasecmp(pxTr[i].call, call) == 0) return i;
  return -1;
}

static int pxSlot(const char* call) {                    // yoksa ekle; dolu ise en uzun süredir duyulmayanın yerine
  int i = pxFind(call);
  if (i >= 0) return i;
  if (pxTrN < PX_TRACK) i = pxTrN++;
  else { i = 0; for (int k = 1; k < PX_TRACK; k++) if (pxTr[k].seen < pxTr[i].seen) i = k; }
  memset(&pxTr[i], 0, sizeof(PxTrack));
  snprintf(pxTr[i].call, sizeof(pxTr[i].call), "%s", call);
  pxTr[i].km = -1.0f;                                     // önceki yer bilinmiyor
  return i;
}

static void pxDistBrg(int k, char* out, size_t cap) {    // (pxLog[k] için; tür imzada olmaz)
  char d[16];
  fmtDistance(d, sizeof(d), pxLog[k].km);
  if (pxLog[k].km < 0.05f) snprintf(out, cap, "%s", d);
  else snprintf(out, cap, "%s %s", d, compass16(pxLog[k].brg));
}

static void pxAlertNow() {
  pxAlerts++;
  pxNoteOn = true;
  pxNoteUnix = pxLog[0].unix;
  pxDirty = true;
  uiBadgeKey = -1;
  aprsDirty = true;
  char w[32];
  pxDistBrg(0, w, sizeof(w));
  Serial.printf("Yaklasma uyarisi: %s %s (yaricap %.0f km)\n", pxLog[0].call, w, PX_RAD_KM[pxRadIdx]);
  if (pxAlert != PXA_SOUND) return;
  if (sndQuietNow()) { Serial.println("Yaklasma uyarisi: sessiz saat, ses yok"); return; }
  screenWake();
  if (sndBegin()) { audioBeep(988, 90); audioBeep(740, 90); audioBeep(988, 90); audioBeep(740, 160); }
}

// Çözülmüş her APRS satırından sonra (aprsP dolu): aprsHandleLine ve RF DECODER
static void pxLine() {
  if (!pxLoaded) pxLoad();
  if (pxAlert == PXA_OFF || !aprsP.hasPos || aprsP.isObject || aprsP.killed || !aprsP.name[0]) return;
  if (cfgCall[0] && pxSameBase(aprsP.name, cfgCall)) return;     // bu cihazın kendi istasyonları
  const float km = distanceKm(homeLat, homeLon, aprsP.lat, aprsP.lon);
  const float rad = PX_RAD_KM[pxRadIdx];
  const bool moving = aprsP.speedKmh >= PX_MOVING_KMH;
  const uint32_t unix = (uint32_t)time(nullptr);
  const int k = pxSlot(aprsP.name);
  PxTrack& t = pxTr[k];
  const float prevKm = t.km;
  t.km = km;
  t.seen = unix ? unix : 1;
  if (km > rad) return;
  if (pxMovingOnly && !moving) return;
  const bool entered = prevKm > rad || (prevKm < 0 && moving);    // dışarıdan girdi ya da ilk görüşte hareket halinde
  if (!entered) return;
  if (t.alerted && unix - t.alerted < (uint32_t)PX_GAP_MIN[pxGapIdx] * 60UL) return;
  t.alerted = t.seen;
  if (pxLogN < PX_LOG) pxLogN++;
  for (int i = pxLogN - 1; i > 0; i--) pxLog[i] = pxLog[i - 1];
  memset(&pxLog[0], 0, sizeof(PxLogRec));
  snprintf(pxLog[0].call, sizeof(pxLog[0].call), "%s", aprsP.name);
  pxLog[0].km = km;
  pxLog[0].brg = bearingDeg(homeLat, homeLon, aprsP.lat, aprsP.lon);
  pxLog[0].kmh = aprsP.speedKmh;
  pxLog[0].unix = t.seen;
  pxAlertNow();
}

// Köşe etiketi
static bool pxBadge(char* out, size_t cap) {
  if (!pxNoteOn || pxLogN == 0) return false;
  snprintf(out, cap, tr("NEAR %s"), pxLog[0].call);
  return true;
}

static int pxBadgeKey() {
  return pxNoteOn ? 5 * 100000000 + (int)(pxAlerts % 1000) : 0;
}

// APRS haritasının durum satırı
static bool pxMapNote(char* out, size_t cap) {
  if (!pxNoteOn || pxLogN == 0) return false;
  char w[32];
  pxDistBrg(0, w, sizeof(w));
  if (pxLog[0].kmh >= PX_MOVING_KMH) snprintf(out, cap, tr(" NEAR %s: %s, %d km/h "), pxLog[0].call, w, (int)lroundf(pxLog[0].kmh));
  else snprintf(out, cap, " NEAR %s: %s ", pxLog[0].call, w);
  return true;
}

// NETWORK kutusunun alt yazısı; etkin uyarı varken true
static bool pxTileHint(char* out, size_t cap) {
  if (!pxLoaded) pxLoad();
  if (pxAlert == PXA_OFF) snprintf(out, cap, tr("alert off"));
  else if (pxNoteOn && pxLogN) snprintf(out, cap, tr("%s near"), pxLog[0].call);
  else snprintf(out, cap, tr("within %.0f km, %s"), PX_RAD_KM[pxRadIdx], pxAlert == PXA_SOUND ? "sound" : "silent");
  return pxNoteOn;
}

// Ana döngüden: yazı, sayfa açılınca ya da 10 dakika sonra kalkar
static void pxService(uint32_t now) {
  (void)now;
  if (!pxNoteOn) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  const bool seen = screen == SCR_APRS_PROX || (screen == SCR_STATION && pxLogN && strcasecmp(selStation.name, pxLog[0].call) == 0);
  if (!seen && unix - pxNoteUnix < PX_NOTE_S) return;
  pxNoteOn = false;
  uiBadgeKey = -1;
  aprsDirty = true;
}

// ---------- Sayfa ----------
static void drawProxRows() {
  char v[40];
  snprintf(v, sizeof(v), "%.0f km", PX_RAD_KM[pxRadIdx]);
  drawValueRow(PXR_RADIUS, tr("RADIUS"), v);
  snprintf(v, sizeof(v), tr("%u min"), (unsigned)PX_GAP_MIN[pxGapIdx]);
  drawValueRow(PXR_REPEAT, tr("REPEAT AFTER"), v);
  drawValueRow(PXR_MOVING, tr("MOVING ONLY"), pxMovingOnly ? tr("ON (5 km/h +)") : tr("OFF"));
  static const char* const AL[3] = {"OFF", "SOUND", "SILENT"};
  drawValueRow(PXR_ALERT, tr("ALERT"), tr(AL[pxAlert % 3]));
}

static void drawProxList() {
  char buf[96], a[12], w[32];
  lcd.fillRect(MARGIN + 1, SET_Y0 + PXR_ROWS * SET_DY - 2, 468, SATB_Y - (SET_Y0 + PXR_ROWS * SET_DY) - 2, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("A sound when a station comes within the radius of your location."), 240, SET_Y0 + PXR_ROWS * SET_DY + 2);
  lcd.drawString(tr("Fixed stations already inside are not counted. Your own call sign never is."), 240, SET_Y0 + PXR_ROWS * SET_DY + 14);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(pxAlert == PXA_OFF ? tr("RECENT (alert off: nothing is watched)") : tr("RECENT"), 20, PX_LIST_Y - 13);
  if (pxLogN == 0) {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(appMode != MODE_APRS && !bgAprs ? tr("Outside APRS mode only with APRS SETTINGS > STAY CONNECTED on.") : tr("No station has come near yet."), 20, PX_LIST_Y + 4);
  }
  for (int r = 0; r < pxLogN; r++) {
    const int y = PX_LIST_Y + r * PX_LIST_DY;
    axFmtAge(pxLog[r].unix, a, sizeof(a));
    pxDistBrg(r, w, sizeof(w));
    lcd.setTextSize(2);
    lcd.setTextColor(r == 0 && pxNoteOn ? (uint16_t)TFT_CYAN : (uint16_t)TFT_WHITE, TFT_BLACK);
    lcd.drawString(pxLog[r].call, 20, y + 2);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s", w);
    if (pxLog[r].kmh >= PX_MOVING_KMH) appendf(buf, sizeof(buf), ", %d km/h", (int)lroundf(pxLog[r].kmh));
    appendf(buf, sizeof(buf), tr("   %s ago"), a);
    lcd.drawString(buf, 150, y + 6);
    lcd.drawFastHLine(20, y + PX_LIST_DY - 2, 440, greenDark);
  }
  pxDirty = false;
  pxDrawMs = millis();
}

static void drawProx() {
  if (!pxLoaded) pxLoad();
  uiTitle(tr("PROXIMITY ALERT"));
  drawProxRows();
  drawProxList();
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, tr("BACK"), false);
}

// Saniyede bir: yeni uyarı olduysa ya da yarım dakikada bir (yaşlar ilerlesin)
static void pxTick() {
  const uint32_t now = millis();
  if ((pxDirty && now - pxDrawMs >= 1000UL) || now - pxDrawMs >= 30000UL) drawProxList();
}

static void proxTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) { showScreen(SCR_APRS_FRIENDS); return; }   // 5.49: ALERTS (FRIENDS) sayfasından açılır
  for (int r = 0; r < PXR_ROWS; r++) {
    if (!inRect(x, y, SET_X, SET_Y0 + r * SET_DY, SET_W, SET_H)) continue;
    if (r == PXR_RADIUS) pxRadIdx = (uint8_t)((pxRadIdx + 1) % PX_RAD_N);
    else if (r == PXR_REPEAT) pxGapIdx = (uint8_t)((pxGapIdx + 1) % PX_GAP_N);
    else if (r == PXR_MOVING) pxMovingOnly = !pxMovingOnly;
    else pxAlert = (uint8_t)(pxAlert == PXA_OFF ? PXA_SOUND : pxAlert == PXA_SOUND ? PXA_SILENT : PXA_OFF);
    if (r == PXR_RADIUS) for (int i = 0; i < pxTrN; i++) pxTr[i].km = -1.0f;   // yeni sınır: önceki yerler artık "dışarıda" sayılmaz
    pxSave();
    uiBadgeKey = -1;
    drawProxRows();
    drawProxList();
    return;
  }
  if (y < PX_LIST_Y || y >= PX_LIST_Y + pxLogN * PX_LIST_DY || stations == nullptr) return;
  const int r = (y - PX_LIST_Y) / PX_LIST_DY;
  const int si = aprsFindStation(pxLog[r].call);
  if (si < 0) return;
  selStation = stations[si];
  stationFromList = false;
  showScreen(SCR_STATION);
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_77_yakinlik() {
  static_assert(std::is_trivially_copyable<PxTrack>::value, "PxTrack PSRAM'e sifirlanarak konur");
  pxTr = (PxTrack*)memTab((sizeof(PxTrack) * (PX_TRACK)));
}