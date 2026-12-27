// =====================================================================================================
// MODÜL: APRS RF çözücü (APRS MENU > RF DECODER)                                       sürüm 5.22
// Telsizin hoparlöründen (ya da kabloyla) gelen 1200 baud AFSK (Bell 202: 1200 Hz işaret, 2200 Hz boşluk)
// sesini mikrofondan dinler, AX.25 çerçevelerini çözer ve internet olmadan APRS paketlerini gösterir.
// Yalnızca dinler: hiçbir şey göndermez, duyduklarını APRS-IS'e de aktarmaz (geçit değildir).
//
// Zincir (ses görevinde, çekirdek 0): DC giderme -> bir bit boyunda (14 örnek) kayan pencerede 1200 ve
// 2200 Hz enerjileri -> dört ayrı karşılaştırıcı (boşluk tonu hoparlör/mikrofon yolunda ve FM
// de-emphasis yüzünden zayıf gelir; her karşılaştırıcı boşluğu farklı oranda yükseltir) -> her biri için
// sayısal PLL ile bit saati -> NRZI -> HDLC (bayrak 0x7E, bit doldurma) -> CRC-16 (X.25).
// CRC'si tutan çerçeve kuyruğa girer; aynı çerçeve birkaç karşılaştırıcıdan gelirse bir kez sayılır.
// Ana döngü (çekirdek 1) kuyruğu boşaltır, AX.25'i "KAYNAK>HEDEF,YOL:bilgi" metnine çevirir, listeye
// ekler ve APRS çözücüsüne verir (istasyon haritada ve listede görünür). Mesajlara yanıt verilmez.
// Çok karşılaştırıcılı yaklaşım Dire Wolf'tan (WB2OSZ) bilinen bir fikirdir; kod buraya özgüdür.
//
// Ana dosyayla bağlantısı: afskOn bayrağı ve micProcess içindeki afskProcess çağrısı, SCR_APRS_RF,
// drawAprsRf / aprsRfTap / aprsRfService çağrıları, APRS menüsündeki MI_AFSK satırı.
// =====================================================================================================

const int   AFSK_W = 14;                                // pencere: 16000 / 1200 = 13,3 örnek/bit
const int   AFSK_SLICERS = 4;
static const float AFSK_GAIN[AFSK_SLICERS] = {0.5f, 1.0f, 2.5f, 6.0f};   // boşluk enerjisine çarpan
const int   AFSK_FRAME_MAX = 330;                       // AX.25 UI: 7x10 adres + 2 + 256 bilgi + 2 CRC
const int   AFSK_MIN_FRAME = 17;                        // 2 adres + denetim + PID + CRC
const int32_t AFSK_PLL_STEP = 322122547;                // 2^32 x 1200 / 16000

struct AfskSlicer {
  int32_t  pll;
  bool     prevDemod, prevBit;
  uint8_t  pat, acc;
  int      olen;                                        // -1: çerçeve dışında
  int      len;
  uint8_t  buf[AFSK_FRAME_MAX];
};
struct AfskFrame { uint16_t len; uint8_t d[AFSK_FRAME_MAX]; };
struct AfskRow   { uint32_t unix; int16_t km; char head[44]; char info[80]; };

static AfskSlicer*  afskSl = nullptr;                   // [AFSK_SLICERS], PSRAM
static AfskFrame*   afskQ = nullptr;                    // [4] kuyruk: ses görevi yazar, ana döngü okur
static volatile uint8_t afskQHead = 0, afskQTail = 0;
static volatile uint32_t afskGood = 0, afskBad = 0;
static volatile int afskLevel = 0;
static volatile bool afskDspReset = true;
static float        afskRing[AFSK_W];
static int          afskRingPos = 0;
static float        afskTab[4][AFSK_W];                 // cos/sin 1200, cos/sin 2200
static bool         afskTabReady = false;
static uint16_t     afskLastCrc = 0;
static uint32_t     afskLastCrcSample = 0, afskSampleNo = 0;
const int AFSK_ROWS = 6;
static AfskRow      afskRows[AFSK_ROWS];
static int          afskRowN = 0;
static uint32_t     afskMeterMs = 0, afskShownGood = 0xFFFFFFFF;

static uint16_t afskCrc(const uint8_t* d, int n) {      // CRC-16/X.25 (son XOR'suz)
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < n; i++) {
    crc ^= d[i];
    for (int k = 0; k < 8; k++) crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0x8408) : (uint16_t)(crc >> 1);
  }
  return crc;
}

static void afskResetState() {
  if (!afskTabReady) {
    for (int k = 0; k < AFSK_W; k++) {
      afskTab[0][k] = cosf(2.0f * (float)M_PI * 1200.0f * k / 16000.0f);
      afskTab[1][k] = sinf(2.0f * (float)M_PI * 1200.0f * k / 16000.0f);
      afskTab[2][k] = cosf(2.0f * (float)M_PI * 2200.0f * k / 16000.0f);
      afskTab[3][k] = sinf(2.0f * (float)M_PI * 2200.0f * k / 16000.0f);
    }
    afskTabReady = true;
  }
  memset(afskRing, 0, sizeof(afskRing));
  afskRingPos = 0;
  if (afskSl != nullptr) for (int s = 0; s < AFSK_SLICERS; s++) { memset(&afskSl[s], 0, sizeof(AfskSlicer)); afskSl[s].olen = -1; }
}

// Bir karşılaştırıcının çözdüğü bit: HDLC çerçeveleme
static void afskBit(int si, bool bit) {
  AfskSlicer& h = afskSl[si];
  h.pat = (uint8_t)((h.pat >> 1) | (bit ? 0x80 : 0));
  if (h.pat == 0x7E) {                                  // bayrak: çerçeve biter ve yenisi başlar
    if (h.olen == 7 && h.len >= AFSK_MIN_FRAME) {
      if (afskCrc(h.buf, h.len) == 0xF0B8) {            // (CRC dahil hesaplanınca sabit kalan)
        const uint16_t fcs = (uint16_t)(h.buf[h.len - 2] | (h.buf[h.len - 1] << 8));
        const bool dup = fcs == afskLastCrc && afskSampleNo - afskLastCrcSample < 24000;   // 1,5 s içinde aynı çerçeve
        if (!dup) {
          afskLastCrc = fcs;
          afskLastCrcSample = afskSampleNo;
          const uint8_t next = (uint8_t)((afskQHead + 1) & 3);
          if (next != afskQTail) {
            afskQ[afskQHead].len = (uint16_t)(h.len - 2);
            memcpy(afskQ[afskQHead].d, h.buf, h.len - 2);
            afskQHead = next;
          }
          afskGood = afskGood + 1;
        }
      } else if (si == 1) afskBad = afskBad + 1;
    }
    h.olen = 0;
    h.len = 0;
    h.acc = 0;
    return;
  }
  if (h.pat == 0xFE) { h.olen = -1; h.len = 0; return; }             // yedi tane 1: iptal
  if ((h.pat & 0xFC) == 0x7C) return;                   // beş 1'den sonraki 0: doldurma biti, atılır
  if (h.olen < 0) return;
  h.acc = (uint8_t)((h.acc >> 1) | (bit ? 0x80 : 0));
  if (++h.olen == 8) {
    h.olen = 0;
    if (h.len < AFSK_FRAME_MAX) h.buf[h.len++] = h.acc; else { h.olen = -1; h.len = 0; }
  }
}

// Ses görevinden: 16 kHz mikrofon örnekleri
static void afskProcess(const int16_t* s, int n) {
  static float dc = 0;
  static int peak = 0, blk = 0;
  if (afskSl == nullptr || afskQ == nullptr) return;
  if (afskDspReset) { afskDspReset = false; afskResetState(); dc = 0; peak = 0; blk = 0; }
  for (int i = 0; i < n; i++) {
    dc += ((float)s[i] - dc) * (1.0f / 512.0f);
    const float x = (float)s[i] - dc;
    const int a = (int)fabsf(x);
    if (a > peak) peak = a;
    if (++blk >= 800) { afskLevel = peak; peak = 0; blk = 0; }       // 50 ms'de bir düzey
    afskRing[afskRingPos] = x;
    afskRingPos = (afskRingPos + 1) % AFSK_W;
    float mi = 0, mq = 0, si = 0, sq = 0;
    int p = afskRingPos;                                // en eski örnek
    for (int k = 0; k < AFSK_W; k++) {
      const float v = afskRing[p];
      mi += v * afskTab[0][k]; mq += v * afskTab[1][k];
      si += v * afskTab[2][k]; sq += v * afskTab[3][k];
      if (++p == AFSK_W) p = 0;
    }
    const float mark = mi * mi + mq * mq, space = si * si + sq * sq;
    afskSampleNo++;
    for (int k = 0; k < AFSK_SLICERS; k++) {
      AfskSlicer& h = afskSl[k];
      const bool demod = mark > space * AFSK_GAIN[k];
      const int32_t prev = h.pll;
      h.pll = (int32_t)((uint32_t)h.pll + (uint32_t)AFSK_PLL_STEP);
      if (h.pll < 0 && prev > 0) {                      // bit ortası: örnekle
        afskBit(k, demod == h.prevBit);                 // NRZI: değişmediyse 1, değiştiyse 0
        h.prevBit = demod;
      }
      if (demod != h.prevDemod) { h.pll = (int32_t)((float)h.pll * 0.72f); h.prevDemod = demod; }   // geçişte saati yaklaştır
    }
  }
}

// AX.25 adres alanı (7 bayt) -> "CALL-SSID"; döner: son adres mi
static bool afskAddr(const uint8_t* a, char* out, size_t cap, bool& hbit) {
  size_t n = 0;
  for (int i = 0; i < 6; i++) {
    const char c = (char)(a[i] >> 1);
    if (c == ' ') continue;
    if (!isalnum((unsigned char)c)) { out[0] = 0; return true; }
    if (n < cap - 1) out[n++] = c;
  }
  out[n] = 0;
  const int ssid = (a[6] >> 1) & 0x0F;
  if (ssid && n + 3 < cap) snprintf(out + n, cap - n, "-%d", ssid);
  hbit = (a[6] & 0x80) != 0;
  return (a[6] & 1) != 0;
}

// Çerçeve (CRC'siz) -> TNC2 metni. Yalnızca UI çerçeveleri (denetim 0x03, PID 0xF0).
static bool afskToTnc2(const uint8_t* d, int len, char* out, size_t cap) {
  if (len < 16) return false;
  char dst[10], src[10], digi[10];
  bool h = false;
  afskAddr(d, dst, sizeof(dst), h);
  bool last = afskAddr(d + 7, src, sizeof(src), h);
  if (!dst[0] || !src[0]) return false;
  size_t n = snprintf(out, cap, "%s>%s", src, dst);
  int off = 14;
  for (int k = 0; k < 8 && !last; k++) {
    if (off + 7 > len) return false;
    last = afskAddr(d + off, digi, sizeof(digi), h);
    if (!digi[0]) return false;
    n += snprintf(out + n, cap - n, ",%s%s", digi, h ? "*" : "");
    off += 7;
    if (n >= cap) return false;
  }
  if (!last || off + 2 > len || d[off] != 0x03 || d[off + 1] != 0xF0) return false;
  off += 2;
  if (n + 2 >= cap) return false;
  out[n++] = ':';
  for (; off < len && n < cap - 1; off++) {
    const uint8_t c = d[off];
    if (c == '\r' || c == '\n' || c == 0) break;
    out[n++] = (char)c;
  }
  out[n] = 0;
  return true;
}

static void drawAprsRfList();
static void drawAprsRfStatus();

// Ana döngüden: çözülen çerçeveleri alır
static char* mt1_line = nullptr;   // 5.52: aşağıdaki işlevin line[420] tamponu, PSRAM'de
static void aprsRfService(uint32_t now) {
  if (screen != SCR_APRS_RF) { if (afskOn) { afskOn = false; } return; }
  bool changed = false;
  while (afskQ != nullptr && afskQTail != afskQHead) {
    char* const line = mt1_line;   // 5.52: PSRAM (memInit)
    const AfskFrame& f = afskQ[afskQTail];
    const bool ok = afskToTnc2(f.d, f.len, line, (sizeof(char) * (420)));
    afskQTail = (uint8_t)((afskQTail + 1) & 3);
    if (!ok) continue;
    Serial.printf("APRS RF: %s\n", line);
    memmove(&afskRows[1], &afskRows[0], sizeof(AfskRow) * (AFSK_ROWS - 1));
    if (afskRowN < AFSK_ROWS) afskRowN++;
    AfskRow& r = afskRows[0];
    r.unix = (uint32_t)time(nullptr);
    r.km = -1;
    const char* colon = strchr(line, ':');
    snprintf(r.head, sizeof(r.head), "%.*s", (int)(colon ? colon - line : 0), line);
    snprintf(r.info, sizeof(r.info), "%s", colon ? colon + 1 : "");
    for (char* c = r.info; *c; c++) if ((uint8_t)*c < 32 || (uint8_t)*c > 126) *c = '.';   // (Mic-E baytları ekranda nokta)
    if (aprsParseLine(line)) {
      if (aprsP.hasPos) { const float km = distanceKm(homeLat, homeLon, aprsP.lat, aprsP.lon); r.km = (int16_t)(km > 30000 ? 30000 : lroundf(km)); }
      if (!aprsP.isMessage && stations != nullptr && aprsUpdateStations(now)) aprsDirty = true;      // haritada ve listede görünsün
      friendLine(line, true, true);                      // arkadaş uyarısı: bu cihazın duyduğu (74_arkadas.ino)
      pxLine();                                          // yaklaşma alarmı (77_yakinlik.ino)
    }
    changed = true;
  }
  if (changed) drawAprsRfList();
  if (now - afskMeterMs >= 100) { afskMeterMs = now; drawAprsRfStatus(); }
}

static void drawAprsRfStatus() {
  char buf[96];
  const int lvl = afskLevel;
  const int w = lvl >= 8000 ? 440 : lvl * 440 / 8000;
  lcd.fillRect(20, 70, 440, 8, TFT_BLACK);
  lcd.fillRect(20, 70, w, 8, lvl > 20000 ? (uint16_t)TFT_YELLOW : lvl > 300 ? greenBright : greenDim);
  lcd.drawRect(19, 69, 442, 10, greenDim);
  if (afskShownGood == afskGood + (afskBad << 16)) return;
  afskShownGood = afskGood + (afskBad << 16);
  lcd.fillRect(20, 84, 440, 10, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("packets decoded: %lu    damaged (checksum failed): %lu"), (unsigned long)afskGood, (unsigned long)afskBad);
  lcd.drawString(buf, 240, 85);
}

static void drawAprsRfList() {
  char buf[96], age[12];
  lcd.fillRect(MARGIN + 1, 100, 468, 298, TFT_BLACK);
  lcd.setTextSize(1);
  if (afskRowN == 0) {
    lcd.setTextDatum(top_center);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(micReady ? tr("hold the radio's speaker near the microphone, tuned to 144.800 MHz") : micStatus, 240, 150);
    lcd.drawString(tr("1200 baud AFSK APRS packets appear here - no internet needed"), 240, 168);
    lcd.drawString(tr("receive only: nothing is transmitted or sent to APRS-IS"), 240, 186);
    lcd.drawString(tr("if the bar turns yellow the sound is too loud: lower the volume or GAIN"), 240, 216);
    return;
  }
  const uint32_t unix = (uint32_t)time(nullptr);
  for (int i = 0; i < afskRowN; i++) {
    const AfskRow& r = afskRows[i];
    const int y = 104 + i * 49;
    const uint32_t s = unix > r.unix ? unix - r.unix : 0;
    if (s < 90) snprintf(age, sizeof(age), "%lus", (unsigned long)s); else if (s < 5400) snprintf(age, sizeof(age), "%lum", (unsigned long)(s / 60)); else snprintf(age, sizeof(age), "%luh", (unsigned long)(s / 3600));
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(i == 0 ? greenBright : green, TFT_BLACK);
    const char* gt = strchr(r.head, '>');
    snprintf(buf, sizeof(buf), "%.*s", (int)(gt ? gt - r.head : 9), r.head);
    lcd.drawString(buf, 20, y);
    lcd.setTextSize(1);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    if (r.km >= 0) snprintf(buf, sizeof(buf), tr("%d km   %s ago"), (int)r.km, age); else snprintf(buf, sizeof(buf), tr("%s ago"), age);
    lcd.drawString(buf, 460, y + 4);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.40s", gt ? gt : "");
    lcd.drawString(buf, 150, y + 4);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.72s", r.info);
    lcd.drawString(buf, 20, y + 20);
    lcd.drawFastHLine(20, y + 36, 440, greenDim);
  }
}

static void drawAprsRf() {
  static bool loaded = false;
  char buf[24];
  if (!loaded) {
    Preferences prefs;
    loaded = true;
    prefs.begin("airradar", true);
    micGainIdx = prefs.getUChar("mgain", 2) % MIC_GAINS;
    prefs.end();
  }
  if (afskSl == nullptr) afskSl = (AfskSlicer*)ps_malloc(sizeof(AfskSlicer) * AFSK_SLICERS);
  if (afskQ == nullptr) afskQ = (AfskFrame*)ps_malloc(sizeof(AfskFrame) * 4);
  uiTitle(tr("APRS RF DECODER"));
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(tr("1200 baud AFSK from the microphone (144.800 MHz FM)"), 240, 50);
  if (!afskOn) { afskDspReset = true; afskOn = afskSl != nullptr && afskQ != nullptr; }
  if (micInit() && !micOn) micStart();
  afskShownGood = 0xFFFFFFFF;
  drawAprsRfStatus();
  drawAprsRfList();
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, tr("BACK"), false);
  snprintf(buf, sizeof(buf), tr("GAIN %u dB"), (unsigned)MIC_GAIN_DB[micGainIdx]);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, buf, false);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, tr("CLEAR"), false);
}

static void aprsRfTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) { micStop(); afskOn = false; showScreen(SCR_MENU); return; }
  if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) { afskRowN = 0; afskGood = 0; afskBad = 0; afskShownGood = 0xFFFFFFFF; drawAprsRfStatus(); drawAprsRfList(); return; }
  if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {
    micGainIdx = (uint8_t)((micGainIdx + 1) % MIC_GAINS);
    micSetGain();
    lcd.fillScreen(TFT_BLACK);                          // (ayar flaşa yazılırken ekran titrer)
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putUChar("mgain", micGainIdx);
    prefs.end();
    drawAprsRf();
  }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_57_aprs_rf() {
  mt1_line = (char*)memTab((sizeof(char) * (420)));
}