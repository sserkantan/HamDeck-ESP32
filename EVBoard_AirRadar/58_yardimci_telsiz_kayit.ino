// SPDX-License-Identifier: GPL-3.0-or-later
// 58_yardimci_telsiz_kayit.ino - telsiz konuşmalarının kaydı ve günlüğü (SCR_RADIO_LOG, RADIO sayfasındaki LOG düğmesi; 5.66)
//
// Telsiz dinlenirken (HT_LISTEN) sessizlik kapısından geçen ses kaydedilir: kapı açılınca başlar, RLG_END kadar ses gelmeyince
// biter ve sondaki sessizlik atılır. RLG_MIN'den kısa olanlar (tık, mandal sesi) sayılmaz. Her konuşma günlüğe bir satırdır.
//
// Ses: PSRAM'de tek halka, 8 kHz mono, 8 bit mu-law (G.711). WAV'a yalnızca başlık eklenerek çevrilir, konuşma tanıma
// servisleri de bu biçimi doğrudan alır. 2 MB = 262 saniye. Konumlar mutlak örnek sayacıdır: yeni ses eskinin üstüne
// yazılınca o satırın sesi kendiliğinden geçersiz olur, satır günlükte kalır. Ses cihaz kapanınca silinir.
// Günlük: son RLG_ROWS satır, FFat /rlog.dat (CRC'li). Yazma dinlemeyi böldüğü için telsiz sayfalarından çıkarken yapılır;
// sayfa hep açıksa RLG_SAVE_MS'de bir, konuşma yokken.
//
// Görevler: rlFeed bağlantı okuma görevinde çalışır (yalnızca hesap ve PSRAM); biten konuşmayı rlEv kuyruğuna koyar, satırı
// ana döngü ekler. Dinleme durunca açık kalan kaydı ana döngü kapatır: o sırada okuma görevi rlFeed'i çağırmaz.
//
// Dışarıdan çağrılanlar: rlBegin / rlFeed / rlMuted (58_yardimci_ses.ino), rlService (ana döngü), rlSaveDue / rlSave (showScreen),
// rlWebJson / rlWebWav (80_web.ino), drawRadioLog / radioLogTap (SCR_RADIO_LOG), memInit_58_yardimci_telsiz_kayit (setup).

struct RlRow {                                           // dosyadaki biçim: değişirse RLG_VER artar
  uint32_t unix;                                         // başlangıç (UTC); 0: saat ayarlı değildi
  uint16_t ds;                                           // süre, saniyenin onda biri
  uint8_t  ch;                                           // kanal; 0: bilinmiyor
  uint8_t  rsv;
};
struct RlEv {
  uint32_t start, len, ms;                               // halkadaki yeri (örnek), boyu, başladığı an (millis)
};
const int      RLG_ROWS = 200, RLG_EVN = 8;
const int      RLG_KEEP = 10;                             // sesi saklanan son konuşma sayısı (kullanıcı kararı); yer biterse daha az
const uint32_t RLG_MAGIC = 0x474F4C52, RLG_RATE = 8000;    // "RLOG"
const uint16_t RLG_VER = 1;
const uint32_t RLG_CAP_BIG = 1UL << 21, RLG_CAP_SMALL = 1UL << 19;       // 262 s / 65 s (2'nin kuvveti)
const uint32_t RLG_KEEP_FREE = 1UL << 20;                 // halkadan sonra PSRAM'de en az 1 MB kalsın
const uint32_t RLG_END = RLG_RATE * 5 / 2;                 // 2,5 s ses gelmezse konuşma bitmiştir
const uint32_t RLG_TAIL = RLG_RATE / 10;                   // son sesten sonra saklanan 100 ms
const uint32_t RLG_MIN = RLG_RATE * 3 / 10 + RLG_TAIL;      // en az 0,3 s ses
const uint32_t RLG_MAX = RLG_RATE * 120;                   // tek kayıt en çok 2 dakika; süren konuşma yeni satırla devam eder
const uint32_t RLG_SAVE_MS = 600000;
const uint32_t RLG_QUEUE = 12000;                         // çalarken hoparlör kuyruğunda tutulan ses (0,75 s)

static uint8_t* rlBuf = nullptr;                         // PSRAM: ilk dinlemede ayrılır; kayıtlar sayfa kapanınca da dursun diye bırakılmaz
static uint32_t rlCap = 0;
static RlRow*    rlRow = nullptr;                        // PSRAM, en yeni başta
static uint32_t* rlAt = nullptr;                         // PSRAM: satırın sesi (halkadaki yeri ve boyu; boy 0: ses yok)
static uint32_t* rlLen = nullptr;
static RlEv*     rlEv = nullptr;                         // PSRAM: biten konuşmalar
static volatile uint32_t rlEvHead = 0, rlEvTail = 0;
static volatile uint32_t rlHead = 0, rlHigh = 0;         // yazılan yer / bugüne dek yazılan en ileri yer
static volatile uint32_t rlStart = 0, rlLoud = 0, rlStartMs = 0, rlFedMs = 0;
static volatile bool     rlRec = false, rlPlaying = false;
static int16_t  rlHist[11] = {0};                        // 16 > 8 kHz yarı-bant süzgeci
static bool     rlOdd = false;
static int      rlN = 0, rlPage = 0, rlPlayRow = -1;
static uint32_t rlPlayAt = 0, rlPlayN = 0, rlPlayPos = 0, rlPlayEndMs = 0, rlDirtyMs = 0, rlDrawMs = 0, rlShown = 0, rlNoteMs = 0;
static bool     rlLoaded = false, rlFsOk = false, rlDirty = false, rlForce = false;
static char     rlNote[48] = "";

const int RLG_ST_Y = 48, RLG_ST_H = 40, RLG_Y0 = 92, RLG_DY = 51, RLG_H = 47, RLG_PER = 6;
const int RLB_BACK_X = 16, RLB_NEW_X = 170, RLB_OLD_X = 324, RLB_W = 140;

static void memInit_58_yardimci_telsiz_kayit() {
  rlRow = (RlRow*)memTab(sizeof(RlRow) * RLG_ROWS);
  rlAt = (uint32_t*)memTab(sizeof(uint32_t) * RLG_ROWS);
  rlLen = (uint32_t*)memTab(sizeof(uint32_t) * RLG_ROWS);
  rlEv = (RlEv*)memTab(sizeof(RlEv) * RLG_EVN);
}

static uint8_t rlEncode(int v) {
  const int sign = v < 0 ? 0x80 : 0;
  if (v < 0) v = -v;
  if (v > 32635) v = 32635;
  v += 132;
  int e = 7;
  for (int m = 0x4000; e > 0 && !(v & m); m >>= 1) e--;
  return (uint8_t)~(sign | (e << 4) | ((v >> (e + 3)) & 15));
}

static int16_t rlDecode(uint8_t u) {
  u = (uint8_t)~u;
  const int v = ((((u & 15) << 3) + 132) << ((u >> 4) & 7)) - 132;
  return (int16_t)(u & 0x80 ? -v : v);
}

// ---------- kayıt ----------
// Açık kaydı bitirir (okuma görevi, ya da dinleme durmuşken ana döngü)
static void rlClose() {
  if (!rlRec) return;
  uint32_t len = rlLoud - rlStart + RLG_TAIL;
  if (len > rlHead - rlStart) len = rlHead - rlStart;
  if (len < RLG_MIN || rlEvHead - rlEvTail >= (uint32_t)RLG_EVN) len = 0;
  else {
    RlEv& e = rlEv[rlEvHead % RLG_EVN];
    e.start = rlStart;
    e.len = len;
    e.ms = rlStartMs;
    __sync_synchronize();
    rlEvHead = rlEvHead + 1;
  }
  rlHead = rlStart + len;                                // sondaki sessizliğin yeri yeniden kullanılır
  rlRec = false;
}

// Kapıdan geçmiş 16 kHz ses (kapı kapalıyken sıfır gelir). Kapı sesi 40 ms geciktirdiği için konuşmanın başı kesilmez.
static void rlFeed(const int16_t* s, int n) {
  rlFedMs = millis();
  if (!rlRec) {
    if (!htGateOpen) return;
    memset(rlHist, 0, sizeof(rlHist));
    rlOdd = false;
    rlStart = rlHead;
    rlLoud = rlHead;
    rlStartMs = rlFedMs;
    rlRec = true;
  }
  uint32_t h = rlHead;
  for (int i = 0; i < n; i++) {
    memmove(rlHist, rlHist + 1, 10 * sizeof(int16_t));
    rlHist[10] = s[i];
    rlOdd = !rlOdd;
    if (rlOdd) continue;
    int64_t a = (int64_t)rlHist[5] * 32768;              // (katsayılar src/audio_dsp.h FirUpsample2x ile aynı)
    a += (int64_t)FirUpsample2x::W0 * (rlHist[4] + rlHist[6]) + (int64_t)FirUpsample2x::W1 * (rlHist[2] + rlHist[8]) + (int64_t)FirUpsample2x::W2 * (rlHist[0] + rlHist[10]);
    int v = (int)((a + 32768) >> 16);
    if (v > 32767) v = 32767;
    if (v < -32768) v = -32768;
    if (rlBuf != nullptr) rlBuf[h & (rlCap - 1)] = rlEncode(v);
    h++;
    if ((int32_t)(h - rlHigh) > 0) rlHigh = h;
  }
  rlHead = h;
  if (htGateOpen && htGateLeft == HT_GATE_HOLD) rlLoud = h;      // kapı bekleme süresinde değil: ses gerçekten var
  if (h - rlLoud >= RLG_END || h - rlStart >= RLG_MAX) rlClose();
}

// Canlı ses hoparlöre verilmesin mi? (kayıt çalınıyor; dinleme ve kayıt arkada sürer)
static bool rlMuted() {
  return rlPlaying;
}

static bool rlHasAudio(int row) {
  if (row < 0 || row >= rlN || row >= RLG_KEEP || rlBuf == nullptr || rlLen[row] == 0) return false;
  return rlHigh - rlAt[row] <= rlCap;
}

static void rlLoad() {
  if (rlLoaded) return;
  rlLoaded = true;
  if (!meshFsReady()) return;
  size_t got = 0;
  const FsReadStatus st = fsReadWithCrc(FFat, "/rlog.dat", RLG_MAGIC, RLG_VER, rlRow, sizeof(RlRow) * RLG_ROWS, &got);
  if (st == FS_READ_OK) rlN = (int)(got / sizeof(RlRow));
  else if (st != FS_READ_NOT_FOUND) {                    // okunamayan dosyanın üstüne yazma: kenara al
    FsLockGuard g;
    if (!g.locked) return;
    if (FFat.exists("/rlog.bad")) FFat.remove("/rlog.bad");
    if (!FFat.rename("/rlog.dat", "/rlog.bad")) return;
    Serial.println("Telsiz gunlugu okunamadi: /rlog.bad");
  }
  rlFsOk = true;
}

// Biten konuşmaları günlüğe ekler (ana döngü)
static void rlDrain() {
  while (rlEvTail != rlEvHead) {
    __sync_synchronize();
    const RlEv e = rlEv[rlEvTail % RLG_EVN];
    rlEvTail = rlEvTail + 1;
    rlLoad();
    const int keep = rlN < RLG_ROWS ? rlN : RLG_ROWS - 1;
    memmove(rlRow + 1, rlRow, sizeof(RlRow) * keep);
    memmove(rlAt + 1, rlAt, sizeof(uint32_t) * keep);
    memmove(rlLen + 1, rlLen, sizeof(uint32_t) * keep);
    rlN = keep + 1;
    if (rlPlayRow >= 0) rlPlayRow++;
    const uint32_t t = (uint32_t)time(nullptr);
    rlRow[0].unix = t > 1700000000UL ? t - (millis() - e.ms) / 1000 : 0;
    rlRow[0].ds = (uint16_t)((e.len - RLG_TAIL + RLG_RATE / 20) / (RLG_RATE / 10));
    rlRow[0].ch = rdChAck;
    rlRow[0].rsv = 0;
    rlAt[0] = e.start;
    rlLen[0] = rlBuf != nullptr ? e.len : 0;
    if (!rlDirty) { rlDirty = true; rlDirtyMs = millis(); }
    rlShown = 0;
    Serial.printf("Telsiz konusmasi: kanal %u, %u.%u s\n", (unsigned)rlRow[0].ch, (unsigned)rlRow[0].ds / 10, (unsigned)rlRow[0].ds % 10);
  }
}

// Dinleme durduktan sonra (htDir HT_LISTEN değilken): açık kaydı hemen kapatır
static void rlFinish() {
  if (rlRec) {
    delay(10);                                           // okuma görevi elindeki parçayı bitirsin
    rlClose();
  }
  rlDrain();
}

// Dinleme başlarken (ana döngü)
static void rlBegin() {
  rlFinish();
  if (rlBuf != nullptr) return;
  const size_t room = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  uint32_t cap = room >= RLG_CAP_BIG + RLG_KEEP_FREE ? RLG_CAP_BIG : room >= RLG_CAP_SMALL + RLG_KEEP_FREE ? RLG_CAP_SMALL : 0;
  uint8_t* b = cap ? (uint8_t*)ps_malloc(cap) : nullptr;
  if (b == nullptr && cap == RLG_CAP_BIG) { cap = RLG_CAP_SMALL; b = (uint8_t*)ps_malloc(cap); }      // tek parça 2 MB yoksa
  rlCap = b != nullptr ? cap : 0;
  rlBuf = b;
  Serial.printf("Telsiz kaydi: %lu s yer (PSRAM bos %lu)\n", (unsigned long)(rlCap / RLG_RATE), (unsigned long)room);
}

// ---------- saklama ----------
static bool rlRadioPage(int id) {
  return rdPage(id) || id == SCR_HELPER_TEST;
}

// showScreen'den: telsiz sayfalarından çıkılıyor ya da rlService süresi dolduğu için istedi
static bool rlSaveDue(int id) {
  if (rdTxOn || (!rlDirty && !rlRec && rlEvHead == rlEvTail)) return false;
  return rlForce || !rlRadioPage(id);
}

static void rlSave() {
  if (!rlForce) {
    if (htDir == HT_LISTEN) htStop("stopped");
    rlFinish();
  }
  rlForce = false;
  if (!rlDirty) return;
  rlDirty = false;
  if (!rlFsOk || !meshFsReady()) return;
  const uint32_t t0 = millis();
  const bool ok = fsAtomicWriteWithCrc(FFat, "/rlog.dat", RLG_MAGIC, RLG_VER, rlRow, sizeof(RlRow) * rlN);
  if (!ok) { rlDirty = true; rlDirtyMs = millis(); }
  Serial.printf("Telsiz gunlugu: %d satir, %lu ms %s\n", rlN, (unsigned long)(millis() - t0), ok ? "saklandi" : "SAKLANAMADI");
}

// ---------- çalma ----------
static void rlFlushSpeaker() {
  taskENTER_CRITICAL(&audioRingMux);
  audioTail = audioHead;
  taskEXIT_CRITICAL(&audioRingMux);
}

static void rlPlayStop(const char* note) {
  if (!rlPlaying) return;
  rlFlushSpeaker();
  rlPlayRow = -1;
  rlPlaying = false;
  snprintf(rlNote, sizeof(rlNote), "%s", tr(note));
  rlNoteMs = millis();
  rlShown = 0;
}

static void rlPlay(int row) {
  rlPlayStop("");
  rlNote[0] = 0;
  if (!rlHasAudio(row)) { snprintf(rlNote, sizeof(rlNote), "%s", tr("no recording left for this one")); rlNoteMs = millis(); return; }
  if (!sndBegin()) { snprintf(rlNote, sizeof(rlNote), "%s", tr("SOUND IS OFF (SETTINGS > SOUND)")); rlNoteMs = millis(); return; }
  rlPlayRow = row;
  rlPlayAt = rlAt[row];
  rlPlayN = rlLen[row];
  rlPlayPos = 0;
  rlPlaying = true;                                      // canlı ses susar
  rlFlushSpeaker();
  audioFirReset();
}

static void rlPlayPump(uint32_t now) {
  if (!rlPlaying) return;
  if (screen != SCR_RADIO_LOG || rdTxOn) { rlPlayStop(""); return; }
  while (rlPlayPos < rlPlayN && AUDIO_RING - audioRingFree() < RLG_QUEUE) {
    uint8_t pcm[320];
    const uint32_t n = rlPlayN - rlPlayPos < 160 ? rlPlayN - rlPlayPos : 160, at = rlPlayAt + rlPlayPos;
    for (uint32_t i = 0; i < n; i++) {
      const uint16_t v = (uint16_t)rlDecode(rlBuf[(at + i) & (rlCap - 1)]);
      pcm[2 * i] = (uint8_t)v;
      pcm[2 * i + 1] = (uint8_t)(v >> 8);
    }
    if (rlHigh - at > rlCap) { rlPlayStop("overwritten by a newer one"); return; }      // okurken üstüne yazıldı
    audioPushPcm8k(pcm, (int)(2 * n));
    rlPlayPos += n;
    rlPlayEndMs = now;
  }
  if (rlPlayPos >= rlPlayN && (audioRingFree() >= AUDIO_RING || (int32_t)(now - rlPlayEndMs) > 2000)) rlPlayStop("");
}

// Ana döngüden
static void rlService(uint32_t now) {
  if (rlRec && htDir != HT_LISTEN && (int32_t)(now - rlFedMs) > 100) rlClose();
  rlDrain();
  rlPlayPump(now);
  if (rlDirty && rlRadioPage(screen) && !rlRec && !rlPlaying && !rdTxOn && (int32_t)(now - rlDirtyMs) > (int32_t)RLG_SAVE_MS) {
    rlForce = true;
    showScreen(screen);
  }
  if (screen != SCR_RADIO_LOG) return;
  if (rlShown != rlLook()) drawRadioLogRows();
  if (rlNote[0] && (int32_t)(now - rlNoteMs) > 5000) rlNote[0] = 0;
  if ((int32_t)(now - rlDrawMs) >= 500) drawRadioLogStatus();
}

// ---------- sayfa ----------
static int rlPages() {
  return rlN <= RLG_PER ? 1 : (rlN + RLG_PER - 1) / RLG_PER;
}

// Görünen satırların durumu: değişince satırlar yeniden çizilir (0 olamaz)
static uint32_t rlLook() {
  uint32_t v = 1;
  for (int i = 0; i < RLG_PER; i++) {
    const int r = rlPage * RLG_PER + i;
    v = v * 4 + (rlHasAudio(r) ? 1 : 0) + (rlPlaying && rlPlayRow == r ? 2 : 0);
  }
  return v;
}

static void rlSpan(char* out, size_t cap, uint32_t ds) {
  if (ds < 600) snprintf(out, cap, tr("%lu.%lu s"), (unsigned long)(ds / 10), (unsigned long)(ds % 10));
  else snprintf(out, cap, "%lu:%02lu", (unsigned long)(ds / 600), (unsigned long)(ds / 10 % 60));
}

static void drawRadioLogStatus() {
  char s[80], a[16];
  rlDrawMs = millis();
  uint16_t col = greenBright;
  if (rlPlaying) {
    const uint32_t q = (AUDIO_RING - audioRingFree()) / 2, at = rlPlayPos > q ? rlPlayPos - q : 0;
    snprintf(s, sizeof(s), tr("PLAYING  %lu / %lu s"), (unsigned long)(at / RLG_RATE), (unsigned long)((rlPlayN + RLG_RATE / 2) / RLG_RATE));
    col = TFT_YELLOW;
  } else if (rlRec) {
    rlSpan(a, sizeof(a), (rlHead - rlStart) / (RLG_RATE / 10));
    snprintf(s, sizeof(s), tr(rlBuf != nullptr ? "RECORDING  %s" : "RECEIVING  %s"), a);
    col = uiRgb(255, 80, 80);
  } else if (rlNote[0]) { snprintf(s, sizeof(s), "%s", rlNote); col = TFT_YELLOW; }
  else if (htDir == HT_LISTEN) snprintf(s, sizeof(s), "%s", tr("listening to the radio"));
  else { snprintf(s, sizeof(s), "%s", tr(hkState != HK_ONLINE ? "the C6 is not linked" : !rdListen ? "not listening (LISTEN is off)" : "ready")); col = TFT_YELLOW; }
  lcd.fillRect(16, RLG_ST_Y, 448, RLG_ST_H, TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  if (lcd.textWidth(s) > 448) lcd.setTextSize(1);
  lcd.setTextColor(col, TFT_BLACK);
  lcd.drawString(s, 240, RLG_ST_Y + RLG_ST_H / 2);
}

static void drawRadioLogRows() {
  char s[40];
  if (rlPage >= rlPages()) rlPage = rlPages() - 1;
  rlShown = rlLook();
  snprintf(s, sizeof(s), "%d/%d >", rlPage + 1, rlPages());
  uiButton(RLB_OLD_X, MB_Y, RLB_W, MB_H, s, false);
  lcd.fillRect(16, RLG_Y0, 448, RLG_PER * RLG_DY, TFT_BLACK);
  if (rlN == 0) {
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(tr("nothing heard yet"), 240, RLG_Y0 + 120);
    lcd.setTextSize(1);
    lcd.drawString(tr("what the radio receives is recorded while this or the RADIO page is open"), 240, RLG_Y0 + 150);
    return;
  }
  for (int i = 0; i < RLG_PER; i++) {
    const int r = rlPage * RLG_PER + i, y = RLG_Y0 + i * RLG_DY, my = y + RLG_H / 2;
    if (r >= rlN) break;
    const bool audio = rlHasAudio(r), on = rlPlaying && rlPlayRow == r;
    const uint16_t c = on ? (uint16_t)TFT_YELLOW : audio ? greenBright : greenDim;
    uiKutu(16, y, 448, RLG_H, 0, on ? (uint16_t)TFT_YELLOW : audio ? greenDim : greenDark);
    lcd.setTextSize(2);
    lcd.setTextColor(c, TFT_BLACK);
    lcd.setTextDatum(middle_left);
    const time_t t = (time_t)rlRow[r].unix;
    struct tm tmv;
    if (rlRow[r].unix != 0 && localtime_r(&t, &tmv)) snprintf(s, sizeof(s), "%02d.%02d %02d:%02d:%02d", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
    else snprintf(s, sizeof(s), "--.-- --:--:--");
    lcd.drawString(s, 26, my);
    if (rlRow[r].ch) snprintf(s, sizeof(s), tr("CH %u"), (unsigned)rlRow[r].ch);
    else snprintf(s, sizeof(s), "-");
    lcd.drawString(s, 224, my);
    lcd.setTextDatum(middle_right);
    rlSpan(s, sizeof(s), rlRow[r].ds);
    lcd.drawString(s, 412, my);
    if (on) lcd.fillRect(431, my - 9, 18, 18, c);
    else if (audio) lcd.fillTriangle(432, my - 11, 432, my + 11, 450, my, c);
  }
}

static void drawRadioLog() {
  uiTitle(tr("RADIO LOG"));
  drawRadioLogStatus();
  drawRadioLogRows();
  uiButton(RLB_BACK_X, MB_Y, RLB_W, MB_H, tr("BACK"), false);
  uiButton(RLB_NEW_X, MB_Y, RLB_W, MB_H, "<", false);
}

static void radioLogTap(int x, int y) {
  if (inRect(x, y, RLB_BACK_X, MB_Y, RLB_W, MB_H)) { rlPlayStop(""); rlNote[0] = 0; showScreen(SCR_RADIO); return; }
  const bool newer = inRect(x, y, RLB_NEW_X, MB_Y, RLB_W, MB_H), older = inRect(x, y, RLB_OLD_X, MB_Y, RLB_W, MB_H);
  if (newer || older) {
    if (newer && rlPage > 0) rlPage--;
    if (older && rlPage < rlPages() - 1) rlPage++;
    drawRadioLog();
    return;
  }
  if (x < 16 || x >= 464 || y < RLG_Y0 || y >= RLG_Y0 + RLG_PER * RLG_DY) return;
  const int r = rlPage * RLG_PER + (y - RLG_Y0) / RLG_DY;
  if (r >= rlN) return;
  if (rlPlaying && rlPlayRow == r) rlPlayStop("");       // çalan satıra dokunmak durdurur
  else rlPlay(r);
  drawRadioLogRows();
  drawRadioLogStatus();
}

// ---------- web paneli (80_web.ino) ----------
// {"ok":true,"rate":8000,"n":57,"rows":[{"t":unix,"ds":123,"ch":5,"name":"..","id":4711,"len":98400},..]}
// Günlüğün en yeni satırları (sığdığı kadar); id yalnızca sesi duran satırda vardır: halkadaki yeri
static size_t rlWebJson(char* out, size_t cap) {
  rlFinish();
  rlLoad();
  size_t n = (size_t)snprintf(out, cap, "{\"ok\":true,\"rate\":%lu,\"n\":%d,\"rows\":[", (unsigned long)RLG_RATE, rlN);
  for (int i = 0; i < rlN && n < cap - 160; i++) {
    const RlRow& r = rlRow[i];
    char nm[20];
    size_t k = 0;
    if (r.ch >= 1 && r.ch <= lk::RADIO_CHANNELS) for (const char* p = rdChans[r.ch - 1].name; *p && k < sizeof(nm) - 1; p++) if (*p != '"' && *p != '\\' && (unsigned char)*p >= 32) nm[k++] = *p;
    nm[k] = 0;
    n += (size_t)snprintf(out + n, cap - n, "%s{\"t\":%lu,\"ds\":%u,\"ch\":%u,\"name\":\"%s\"", i ? "," : "", (unsigned long)r.unix, (unsigned)r.ds, (unsigned)r.ch, nm);
    if (rlHasAudio(i)) n += (size_t)snprintf(out + n, cap - n, ",\"id\":%lu,\"len\":%lu", (unsigned long)rlAt[i], (unsigned long)rlLen[i]);
    n += (size_t)snprintf(out + n, cap - n, "}");
  }
  n += (size_t)snprintf(out + n, cap - n, "]}");
  return n;
}

// Bir konuşmayı WAV dosyası olarak yollar (8 kHz, mono, mu-law: ses halkadaki gibi, yalnızca başlık eklenir). false: öyle bir kayıt yok
static bool rlWebWav(WiFiClient& c, uint32_t id, bool headOnly) {
  int row = -1;
  for (int i = 0; i < rlN && i < RLG_KEEP; i++) if (rlHasAudio(i) && rlAt[i] == id) { row = i; break; }
  if (row < 0) return false;
  const uint32_t len = rlLen[row], pad = len & 1;
  uint8_t w[58] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 18, 0, 0, 0, 7, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 8, 0, 0, 0, 'f', 'a', 'c', 't', 4, 0, 0, 0, 0, 0, 0, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0};
  const uint32_t at[5] = {4, 24, 28, 46, 54}, val[5] = {50 + len + pad, RLG_RATE, RLG_RATE, len, len};
  for (int i = 0; i < 5; i++) for (int k = 0; k < 4; k++) w[at[i] + k] = (uint8_t)(val[i] >> (8 * k));
  char head[240];
  const int hn = snprintf(head, sizeof(head), "HTTP/1.1 200 OK\r\nContent-Type: audio/wav\r\nContent-Length: %lu\r\nConnection: close\r\nCache-Control: no-store\r\n"
                          "Content-Disposition: attachment; filename=\"hamdeck-radio.wav\"\r\n\r\n", (unsigned long)(sizeof(w) + len + pad));
  bool ok = webWriteAll(c, (const uint8_t*)head, (size_t)hn);
  if (headOnly) return true;
  ok = ok && webWriteAll(c, w, sizeof(w));
  for (uint32_t done = 0; ok && done < len; ) {            // halkanın sonunda ikiye bölünür
    const uint32_t from = (id + done) & (rlCap - 1);
    uint32_t k = rlCap - from;
    if (k > len - done) k = len - done;
    if (k > 8192) k = 8192;
    ok = webWriteAll(c, rlBuf + from, k);
    done += k;
  }
  const uint8_t zero = 0;
  if (ok && pad) webWriteAll(c, &zero, 1);
  return true;
}

// RADIO sayfasındaki LOG düğmesi: liste en yeniden açılır
static void rlOpen() {
  rlLoad();
  rlPage = 0;
  rlNote[0] = 0;
  showScreen(SCR_RADIO_LOG);
}
