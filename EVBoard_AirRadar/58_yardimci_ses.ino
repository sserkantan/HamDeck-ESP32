// SPDX-License-Identifier: GPL-3.0-or-later
// 58_yardimci_ses.ino - S3 ile yardımcı kart arasında ses akışı: hat sınaması (SETTINGS > C6 BOARD > TEST; 5.57)
//
// Telsiz daha bağlı değilken ses yolunun KENDİSİNİ ölçer (protokol bölüm 5.1: 16 kHz, 16 bit, 5 ms'lik parçalar):
//   C6 > S3: C6 10 saniye 1000 Hz sınama tonu akıtır; S3 hoparlörden çalar ve gelen akışı ölçer.
//   S3 > C6: S3 10 saniye 1000 Hz ton akıtır; C6 ölçer ve dökümünü saniyede bir geri yollar. PTT bayrağı HEP 0'dır.
// Ölçülenler: parça sayısı, kayıp parça (sayaç atlaması), kesinti (60 ms'lik tamponu olan bir çalıcı sussaydı),
// iki parça arası en uzun boşluk, tamponun en dar anı, ton frekansı. Ölçüm kodu iki tarafta aynıdır (src/link_audio.h).
// LISTEN (5.61): C6'nın ses girişindeki (GPIO0) telsiz sesi S3'ün hoparlöründen canlı çalınır; yalnızca alım, PTT yok.
// C6 her isteği HT_LEASE_S saniye sürdürür, S3 sayfa açıkken yineler: sayfadan çıkınca ya da S3 susunca akış durur.

enum { HT_IDLE = 0, HT_C6_TO_S3, HT_S3_TO_C6, HT_LISTEN };
const uint32_t HT_LEASE_S = 10, HT_RENEW_MS = 4000;
const uint32_t HT_SECONDS = 10, HT_TONE_HZ = 1000;
const int      HTB_BACK_X = 10, HTB_BACK_W = 84, HTB_RX_X = 100, HTB_RX_W = 118, HTB_TX_X = 224, HTB_TX_W = 118, HTB_LIS_X = 348, HTB_LIS_W = 122;
static volatile uint8_t htDir = HT_IDLE;                 // (5.59: okuma görevi de bakar)
static uint8_t  htSeq = 0, htReqSeq = 0;
static uint32_t htErr0Fifo = 0, htErr0Full = 0, htErr0Drop = 0;      // sınama başlarkenki seri hata sayaçları
static uint32_t htEndMs = 0, htNextMs = 0, htSent = 0, htDrawMs = 0, htStartMs = 0;
static bool     htPlay = false, htC6Done = false, htHaveRx = false, htHaveC6 = false;
static char     htNote[48] = "";
static lk::ToneGen    htTone;
static lk::AudioMeter htRx;                              // C6 > S3: S3'ün ölçtüğü
// LISTEN: seviye (okuma görevi yazar, sayfa okur) ve saat farkı düzeltmesi. C6'nın ADC saati ile hoparlörün saati birebir
// aynı değildir; kuyruk uzarsa parça başına bir örnek atılır, kısalırsa bir örnek yinelenir (80'de 1, kulak duymaz).
const uint32_t HT_Q_LOW = 1280, HT_Q_HIGH = 5600;        // hoparlör kuyruğu: 80 ms / 350 ms
static uint64_t htLvSum = 0;
static uint32_t htLvN = 0, htRenewMs = 0;
static volatile uint32_t htLvMax = 0, htLvPeak = 0, htSkips = 0, htDups = 0;
static uint32_t htShowMv = 0, htShowPeak = 0;
// Sessizlik kapısı (5.64): girişte sürekli duran zayıf ton (kartta 9-11 mV) konuşma yokken hoparlöre verilmez.
// Son 40 ms'nin etkin değeri eşiği (htGateMv; 5.68'den beri RADIO sayfasında ayarlanır) geçince açılır, eşiğin dörtte üçünün altında HT_GATE_HOLD kadar kalınca
// kapanır. Ses kapıdan 40 ms gecikmeli geçer: karar verildiğinde konuşmanın başı daha çalınmamıştır, kesilmez.
// Ölçümde her örnek eşiğin üç katında (20 mV'de 60 mV) sınırlanır (çalınan ses değil): girişteki ~2 saniyede bir, birkaç ms'lik tıklar kapıyı açmaz.
// Kapalıyken sıfır çalınır (kuyruk ve saat düzeltmesi aynı sürer). LEVEL satırı ve ölçümler kapıdan ÖNCEKİ sestir.
const uint8_t  HT_GATE_MV = 20, HT_GATE_MV_MIN = 2, HT_GATE_MV_MAX = 150;      // hazır değer ve sınırlar
const uint32_t HT_GATE_N = 640;                          // 40 ms: hem ölçüm penceresi hem gecikme
const uint32_t HT_GATE_HOLD = 8000;                      // 500 ms (sözcük araları)
const int32_t  HT_GATE_UP = 32768 / 80, HT_GATE_DOWN = 32768 / 480;       // örnek başına kazanç adımı: 5 ms'de açılır, 30 ms'de kapanır
static int16_t* htGateBuf = nullptr;                     // PSRAM; memInit_58_yardimci_ses ayırır
static uint64_t htGateSum = 0;                           // penceredeki karelerin toplamı (tam sayı: kayma birikmez)
static uint32_t htGatePos = 0, htGateLeft = 0;
static int32_t  htGateGain = 0;                          // 0 .. 32768
static volatile bool     htGateOpen = false;
static volatile uint8_t  htGateMv = HT_GATE_MV;          // ana döngü yazar (NVS: rdgt), okuma görevi okur
static uint8_t  htGateNow = 0;                           // htGateSum'ın hesaplandığı eşik
static volatile uint32_t htGateOpens = 0;
static uint32_t htC6Frames = 0, htC6Lost = 0, htC6Under = 0, htC6Gap = 0, htC6Level = 0, htC6Peak = 0, htC6Freq = 0;     // S3 > C6: C6'nın ölçtüğü

static uint64_t htGateLimit(uint32_t mv4) {
  const uint64_t rms = (uint64_t)mv4 * 8192 / 1650;      // çeyrek mV; tam ölçek +-1,65 V = +-32768
  return rms * rms * HT_GATE_N;
}

static void htGateReset() {
  memset(htGateBuf, 0, HT_GATE_N * sizeof(int16_t));
  htGateSum = 0;
  htGateNow = htGateMv;
  htGatePos = htGateLeft = 0;
  htGateGain = 0;
  htGateOpen = false;
  htGateOpens = 0;
}

// Parçayı yerinde işler (bağlantı okuma görevinde çalışır: yalnızca hesap)
static void htGateRun(int16_t* s, int n) {
  const uint8_t mv = htGateMv;
  const uint64_t openAt = htGateLimit(4UL * mv), closeAt = htGateLimit(3UL * mv);
  const int32_t clip = 3L * mv * 32768 / 1650;
  if (mv != htGateNow) {                                 // eşik değişti: penceredeki toplam yeni sınırla baştan
    htGateNow = mv;
    htGateSum = 0;
    for (uint32_t i = 0; i < HT_GATE_N; i++) { const int32_t c = constrain((int32_t)htGateBuf[i], -clip, clip); htGateSum += (uint64_t)(c * c); }
  }
  bool open = htGateOpen;
  for (int i = 0; i < n; i++) {
    const int32_t in = s[i], old = htGateBuf[htGatePos];
    htGateBuf[htGatePos] = (int16_t)in;
    if (++htGatePos >= HT_GATE_N) htGatePos = 0;
    const int32_t a = constrain(in, -clip, clip), b = constrain(old, -clip, clip);
    htGateSum += (uint64_t)(a * a);                      // en çok 8936 x 8936 (150 mV)
    htGateSum -= (uint64_t)(b * b);
    if (htGateSum >= openAt) {
      if (!open) { open = true; htGateOpens = htGateOpens + 1; }
      htGateLeft = HT_GATE_HOLD;
    } else if (open) {
      if (htGateSum >= closeAt) htGateLeft = HT_GATE_HOLD;
      else if (htGateLeft > 0) htGateLeft--;
      else open = false;
    }
    if (open) { htGateGain += HT_GATE_UP; if (htGateGain > 32768) htGateGain = 32768; }
    else { htGateGain -= HT_GATE_DOWN; if (htGateGain < 0) htGateGain = 0; }
    s[i] = (int16_t)(((int64_t)old * htGateGain) >> 15);
  }
  htGateOpen = open;
}

static void memInit_58_yardimci_ses() {
  htGateBuf = (int16_t*)memTab(sizeof(int16_t) * HT_GATE_N);
}

static bool htCan() {
  return hkState == HK_ONLINE && (hkFeatures & lk::FEAT_AUDIO_TEST) != 0 && !hkUpdBusy();
}

static void htAskC6(uint32_t mode) {
  uint8_t p[24];
  lk::Writer w(p, sizeof(p));
  w.u8(lk::AUT_MODE, (uint8_t)mode);
  w.u16(lk::AUT_FREQ, (uint16_t)HT_TONE_HZ);
  w.u8(lk::AUT_SECONDS, (uint8_t)(mode == 2 ? HT_LEASE_S : HT_SECONDS));
  htReqSeq = ++hkSeq;
  hkSend(lk::T_REQUEST, lk::M_RADIO, lk::RADIO_AUDIO_TEST, htReqSeq, p, w.len);
}

static void htStop(const char* why) {
  why = tr(why);   // v5.60: language
  if (htDir == HT_C6_TO_S3 || htDir == HT_LISTEN) htAskC6(0);
  if (htDir != HT_IDLE) {
    if (htDir == HT_C6_TO_S3 || htDir == HT_LISTEN) {
      char line[260];
      int w = snprintf(line, sizeof(line), "%s: ilk donanim tasmalari (baslangictan ms):", htDir == HT_LISTEN ? "Telsiz dinleme" : "Ses sinamasi C6>S3");
      const int n = hkOvfLogN;
      for (int i = 0; i < n && i < HK_OVF_LOG && w < (int)sizeof(line) - 12; i++) w += snprintf(line + w, sizeof(line) - w, " %ld", (long)(int32_t)(hkOvfLog[i] - htStartMs));
      if (n == 0) snprintf(line + w, sizeof(line) - w, " yok");
      Serial.println(line);
      audDiagOn = false;
      w = snprintf(line, sizeof(line), "%s hoparlor: kuyruk %lu kez bosaldi, en dusuk kuyruk %ld ms, ses gorevi en uzun adim %lu ms, en uzun I2S yazma %lu ms; bosalma zamanlari (ms):",
                   htDir == HT_LISTEN ? "Telsiz dinleme" : "Ses sinamasi C6>S3", (unsigned long)audDiagEmpty, audDiagLowMin == 0xFFFFFFFF ? -1L : (long)(audDiagLowMin / 16), (unsigned long)audDiagStepMaxMs, (unsigned long)audDiagWriteMaxMs);
      for (uint32_t i = 0; i < audDiagEmpty && i < (uint32_t)AUD_DIAG_N && w < (int)sizeof(line) - 12; i++) w += snprintf(line + w, sizeof(line) - w, " %lu", (unsigned long)audDiagEmptyAt[i]);
      if (audDiagEmpty == 0) snprintf(line + w, sizeof(line) - w, " yok");
      Serial.println(line);
    }
    if (htDir == HT_C6_TO_S3) Serial.printf("Ses sinamasi C6>S3 bitti (%s): %lu parca, kayip %lu, kesinti %lu, en uzun bosluk %lu ms, ton %lu Hz | seri: donanim tasmasi %lu, surucu tamponu dolu %lu, kuyruk %lu, bozuk cerceve %lu\n", why, (unsigned long)htRx.frames, (unsigned long)htRx.lost, (unsigned long)htRx.under, (unsigned long)htRx.gapMaxMs, (unsigned long)htRx.freq(),
                                             (unsigned long)(hkUartFifoOvf - htErr0Fifo), (unsigned long)(hkUartBufFull - htErr0Full), (unsigned long)(hkQDropped - htErr0Drop), (unsigned long)hkRx.errors());
    else if (htDir == HT_LISTEN) Serial.printf("Telsiz dinleme bitti (%s): %lu s, %lu parca, kayip %lu, kesinti %lu, en uzun bosluk %lu ms, tepe %lu | saat duzeltme: atilan %lu, yinelenen %lu | kapi %lu kez acildi\n", why, (unsigned long)((millis() - htStartMs) / 1000), (unsigned long)htRx.frames, (unsigned long)htRx.lost, (unsigned long)htRx.under,
                                             (unsigned long)htRx.gapMaxMs, (unsigned long)htRx.peak, (unsigned long)htSkips, (unsigned long)htDups, (unsigned long)htGateOpens);
    else Serial.printf("Ses sinamasi S3>C6 bitti (%s): %lu parca gonderildi\n", why, (unsigned long)htSent);
  }
  htDir = HT_IDLE;
  snprintf(htNote, sizeof(htNote), "%s", why);
  if (screen == SCR_HELPER_TEST) drawHelperTest();
}

static void htStart(uint8_t dir, uint32_t now) {
  if (htDir != HT_IDLE) { htStop("stopped"); return; }   // çalışırken aynı düğme durdurur
  if (!htCan()) { snprintf(htNote, sizeof(htNote), hkState != HK_ONLINE ? tr("the C6 is not linked") : hkUpdBusy() ? tr("busy: the C6 is being updated") : tr("this C6 firmware has no audio test")); if (screen == SCR_HELPER_TEST) drawHelperTest(); return; }
  if (dir == HT_LISTEN && (hkFeatures & lk::FEAT_AUDIO_IN) == 0) { snprintf(htNote, sizeof(htNote), "%s", tr("update the C6 first (C6 BOARD)")); if (screen == SCR_HELPER_TEST) drawHelperTest(); return; }
  htStartMs = now;
  htEndMs = now + HT_SECONDS * 1000;
  htNote[0] = 0;
  htErr0Fifo = hkUartFifoOvf; htErr0Full = hkUartBufFull; htErr0Drop = hkQDropped;
  hkOvfLogN = 0;
  const bool fromC6 = dir == HT_C6_TO_S3 || dir == HT_LISTEN;
  if (fromC6) audDiagStart(now);
  if (dir == HT_LISTEN) { rlBegin(); htLvSum = 0; htLvN = 0; htLvMax = htLvPeak = htSkips = htDups = 0; htShowMv = htShowPeak = 0; htRenewMs = now; htGateReset(); }
  if (fromC6) htRx.reset();                  // (ölçer, yön yayımlanmadan önce sıfırlanır: okuma görevi yarım durumu görmesin)
  htDir = dir;
  if (dir == HT_LISTEN) {
    htHaveRx = true;
    htPlay = sndBegin();
    htAskC6(2);
    Serial.printf("Telsiz dinleme basladi: C6 GPIO0, hoparlor %s\n", htPlay ? "acik" : "kapali");
  } else if (dir == HT_C6_TO_S3) {
    htHaveRx = true;
    htPlay = sndBegin();                                 // ses kapalıysa (SOUND 0) yine ölçülür, yalnızca çalınmaz
    htAskC6(1);
    Serial.printf("Ses sinamasi C6>S3 basladi: %lu Hz, %lu s, hoparlor %s\n", (unsigned long)HT_TONE_HZ, (unsigned long)HT_SECONDS, htPlay ? "acik" : "kapali");
  } else {
    htTone.begin(HT_TONE_HZ, 6000);
    htNextMs = now;
    htSent = 0;
    htC6Done = false;
    htHaveC6 = false;
    htC6Frames = htC6Lost = htC6Under = htC6Gap = htC6Level = htC6Peak = htC6Freq = 0;
    Serial.printf("Ses sinamasi S3>C6 basladi: %lu Hz, %lu s\n", (unsigned long)HT_TONE_HZ, (unsigned long)HT_SECONDS);
  }
  if (screen == SCR_HELPER_TEST) drawHelperTest();
}

// C6'dan gelen telsiz modülü çerçeveleri (58_yardimci_kart.ino çağırır)
static void htHandle(const lk::Frame& f, uint32_t now) {
  if (f.type == lk::T_STREAM && f.msg == lk::RADIO_AUDIO_RX) {
    uint32_t counter = 0;
    const uint8_t* pcm = nullptr;
    size_t n = 0;
    if (htDir != HT_C6_TO_S3 && htDir != HT_LISTEN) return;                    // beklenmeyen akış: yok say (çalma, ölçme)
    if (!lk::tlvU32(f.payload, f.len, lk::AUD_COUNTER, &counter) || !lk::tlvFind(f.payload, f.len, lk::AUD_PCM, &pcm, &n) || n < 2 || (n & 1) || n > 2 * 128) return;
    htRx.onFrame(counter, pcm, n, now);
    int16_t s[129];
    int k = (int)(n / 2);
    for (int i = 0; i < k; i++) s[i] = (int16_t)((uint16_t)pcm[2 * i] | ((uint16_t)pcm[2 * i + 1] << 8));
    if (htDir == HT_LISTEN) {
      uint32_t pk = htLvPeak;
      for (int i = 0; i < k; i++) {
        const int32_t v = s[i];
        htLvSum += (uint64_t)((int64_t)v * v);
        const uint32_t a = (uint32_t)(v < 0 ? -v : v);
        if (a > pk) pk = a;
      }
      htLvPeak = pk;
      htLvN += k;
      if (htLvN >= 1600) {                               // 100 ms'lik etkin değerlerin en büyüğü
        const uint32_t rms = (uint32_t)sqrtf((float)htLvSum / htLvN);
        if (rms > htLvMax) htLvMax = rms;
        htLvSum = 0;
        htLvN = 0;
      }
      htGateRun(s, k);
      rlFeed(s, k);                                      // 5.66: kayıt (58_yardimci_telsiz_kayit.ino)
      if (htPlay && !rlMuted()) {
        const uint32_t q = audioHead - audioTail;
        if (q > HT_Q_HIGH) { k--; htSkips = htSkips + 1; }
        else if (q < HT_Q_LOW) { s[k] = s[k - 1]; k++; htDups = htDups + 1; }
      }
    }
    if (htPlay && !(htDir == HT_LISTEN && rlMuted())) audioPush(s, k);
    return;
  }
  if (f.type == lk::T_EVENT && f.msg == lk::RADIO_AUDIO_STATS) {
    uint32_t v = 0;
    if (lk::tlvU32(f.payload, f.len, lk::AUS_FRAMES, &v)) htC6Frames = v;
    if (lk::tlvU32(f.payload, f.len, lk::AUS_LOST, &v)) htC6Lost = v;
    if (lk::tlvU32(f.payload, f.len, lk::AUS_UNDER, &v)) htC6Under = v;
    if (lk::tlvU32(f.payload, f.len, lk::AUS_GAP_MS, &v)) htC6Gap = v;
    if (lk::tlvU32(f.payload, f.len, lk::AUS_LEVEL_MIN, &v)) htC6Level = v;
    if (lk::tlvU32(f.payload, f.len, lk::AUS_PEAK, &v)) htC6Peak = v;
    if (lk::tlvU32(f.payload, f.len, lk::AUS_FREQ, &v)) htC6Freq = v;
    htHaveC6 = true;
    if (lk::tlvU32(f.payload, f.len, lk::AUS_DONE, &v) && v) {
      htC6Done = true;
      Serial.printf("Ses sinamasi S3>C6: C6 %lu parca aldi (giden %lu), kayip %lu, kesinti %lu, en uzun bosluk %lu ms, ton %lu Hz\n", (unsigned long)htC6Frames, (unsigned long)htSent, (unsigned long)htC6Lost, (unsigned long)htC6Under, (unsigned long)htC6Gap, (unsigned long)htC6Freq);
    }
    return;
  }
  if (f.type == lk::T_RESPONSE && f.msg == lk::RADIO_AUDIO_TEST && f.seq == htReqSeq && htDir == HT_LISTEN) {
    uint32_t st = 0;
    if (lk::tlvU32(f.payload, f.len, lk::AUT_STATUS, &st) && st != 0) htStop("the C6 could not open the audio input");
    return;
  }
  if (f.type == lk::T_REJECT && f.msg == lk::RADIO_AUDIO_TEST && f.seq == htReqSeq && (htDir == HT_C6_TO_S3 || htDir == HT_LISTEN)) htStop("the C6 refused the test");
}

// Ses akarken flaşa yazma ertelensin mi? (showScreen'deki kayıtlar bakar.) Flaş işlemi sürerken seri kesme gecikir
// ve 921600 baud'da 128 baytlık donanım tamponu 1,4 ms'de dolar; kayıt bir sonraki sayfa değişimine kalır.
static bool htFlashQuiet() {
  return htDir != HT_IDLE || rdTxOn;
}

// Ana döngüden: S3 > C6 parçalarını zamanında yollar, süreyi izler, sayfayı yeniler
static void htService(uint32_t now) {
  if (htDir != HT_IDLE) {
    if (hkState != HK_ONLINE) htStop("link lost");
    else if (htDir == HT_LISTEN) {
      if (screen != SCR_HELPER_TEST && !rdPage(screen)) htStop("stopped");
      else if ((int32_t)(now - htRenewMs) >= (int32_t)HT_RENEW_MS) { htRenewMs = now; htAskC6(2); }
    }
    else if ((int32_t)(now - htEndMs) >= 0) htStop("done");
  }
  if (htDir == HT_S3_TO_C6) {
    for (int burst = 0; burst < 40 && (int32_t)(now - htNextMs) >= 0; burst++) {       // 5 ms'de bir parça; döngü geciktiyse aradakileri art arda yolla
      uint8_t p[180];
      lk::Writer w(p, sizeof(p));
      w.u32(lk::AUD_COUNTER, htTone.counter);
      uint8_t pcm[lk::AUDIO_FRAME * 2];
      htTone.frame(pcm);
      w.put(lk::AUD_PCM, pcm, sizeof(pcm));
      w.u8(lk::AUD_PTT, 0);                              // sınamada verici asla istenmez
      hkSend(lk::T_STREAM, lk::M_RADIO, lk::RADIO_AUDIO_TX, htSeq++, p, w.len);
      htSent++;
      htNextMs += lk::AUDIO_FRAME_MS;
    }
    if ((int32_t)(now - htNextMs) > 400) htNextMs = now;                               // çok geride: yetişmeye çalışma
  }
  if (screen == SCR_HELPER_TEST && (int32_t)(now - htDrawMs) >= 500) drawHelperTestBody();
}

// Son çağrıdan beri ölçülen en yüksek düzey (htShowMv, htShowPeak); LISTEN sırasında, sayfa yenilenirken
static void htLevelTake() {
  const uint32_t rms = htLvMax, pk = htLvPeak;
  htLvMax = htLvPeak = 0;
  if (rms || pk) { htShowMv = rms * 1650 / 32768; htShowPeak = pk; }
}

static void drawHelperTestBody() {
  htDrawMs = millis();
  char buf[64];
  auto row = [&](int idx, const char* key, const char* val, uint16_t color) {
    key = tr(key); val = tr(val);   // v5.60: language
    const int y = 52 + idx * 30;
    lcd.fillRect(8, y, 464, 28, TFT_BLACK);
    lcd.drawFastHLine(16, y + 28, 448, greenDark);
    lcd.setTextSize(1);
    lcd.setTextDatum(middle_left);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(key, 16, y + 14);
    lcd.setTextDatum(middle_right);
    lcd.setTextColor(color, TFT_BLACK);
    lcd.drawString(val, 464, y + 14);
  };
  const uint32_t now = millis();
  if (htDir == HT_IDLE) snprintf(buf, sizeof(buf), "%s", htNote[0] ? htNote : htCan() ? tr("ready") : hkState != HK_ONLINE ? tr("the C6 is not linked") : tr("this C6 firmware has no audio test"));
  else if (htDir == HT_LISTEN) snprintf(buf, sizeof(buf), "%s", tr("listening to the radio"));
  else snprintf(buf, sizeof(buf), tr("%s  %lu s left"), htDir == HT_C6_TO_S3 ? tr("C6 > S3 running") : tr("S3 > C6 running"), (unsigned long)(((int32_t)(htEndMs - now) + 999) / 1000));
  row(0, "STATE", buf, htDir != HT_IDLE ? (uint16_t)TFT_YELLOW : greenBright);
  row(1, "FORMAT", htDir == HT_LISTEN ? tr("16 kHz, 16 bit, live from C6 IO0") : tr("16 kHz, 16 bit, 5 ms parts, 1000 Hz tone"), green);
  // C6 > S3: bu kartın ölçtüğü
  if (!htHaveRx) { row(2, "C6 > S3", "not run yet", greenDim); row(3, "", "", greenDim); row(4, "", "", greenDim); }
  else {
    const bool bad = htRx.lost > 0 || htRx.under > 0;
    snprintf(buf, sizeof(buf), tr("%lu parts   lost %lu   dropouts %lu"), (unsigned long)htRx.frames, (unsigned long)htRx.lost, (unsigned long)htRx.under);
    row(2, "C6 > S3", buf, bad ? (uint16_t)TFT_YELLOW : greenBright);
    snprintf(buf, sizeof(buf), tr("longest gap %lu ms   buffer low %ld ms"), (unsigned long)htRx.gapMaxMs, htRx.levelMin == 0x7FFFFFFF ? 0L : (long)(htRx.levelMin / 16));
    row(3, "", buf, TFT_WHITE);
    if (htDir == HT_LISTEN) {
      htLevelTake();
      snprintf(buf, sizeof(buf), "%lu mV   %s   %s %s", (unsigned long)htShowMv, htShowPeak >= 30000 ? tr("TOO LOUD") : htShowMv < 25 ? tr("quiet") : tr("good level"), tr("speaker"), !htPlay ? tr("off (SOUND is 0)") : htGateOpen ? tr("on") : tr("muted"));
    } else snprintf(buf, sizeof(buf), tr("tone %lu Hz   peak %lu   speaker %s"), (unsigned long)htRx.freq(), (unsigned long)htRx.peak, htPlay ? tr("on") : tr("off (SOUND is 0)"));
    row(4, htDir == HT_LISTEN ? tr("LEVEL") : "", buf, htDir == HT_LISTEN && htShowPeak >= 30000 ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE);
  }
  // S3 > C6: C6'nın ölçtüğü
  if (!htHaveC6 && htDir != HT_S3_TO_C6 && htSent == 0) { row(5, "S3 > C6", "not run yet", greenDim); row(6, "", "", greenDim); row(7, "", "", greenDim); }
  else {
    const bool bad = htC6Lost > 0 || htC6Under > 0;
    snprintf(buf, sizeof(buf), tr("sent %lu   C6 got %lu   lost %lu   dropouts %lu"), (unsigned long)htSent, (unsigned long)htC6Frames, (unsigned long)htC6Lost, (unsigned long)htC6Under);
    row(5, "S3 > C6", buf, !htHaveC6 ? greenDim : bad ? (uint16_t)TFT_YELLOW : greenBright);
    snprintf(buf, sizeof(buf), tr("longest gap %lu ms   buffer low %lu ms"), (unsigned long)htC6Gap, (unsigned long)(htC6Level / 16));
    row(6, "", buf, TFT_WHITE);
    snprintf(buf, sizeof(buf), tr("tone %lu Hz   peak %lu   %s"), (unsigned long)htC6Freq, (unsigned long)htC6Peak, htC6Done ? tr("final") : htHaveC6 ? tr("so far") : tr("waiting for the C6"));
    row(7, "", buf, TFT_WHITE);
  }
  row(8, "READ IT", "lost / dropouts 0 and tone 1000 Hz = the link carries audio", green);
  snprintf(buf, sizeof(buf), tr("fifo overflow %lu   buffer full %lu   queue drops %lu   %s"), (unsigned long)hkUartFifoOvf, (unsigned long)hkUartBufFull, (unsigned long)hkQDropped, hkRxTaskHandle != nullptr ? tr("reader task") : tr("read in loop"));
  row(9, "S3 SERIAL", buf, (hkUartFifoOvf || hkUartBufFull || hkQDropped) ? (uint16_t)TFT_YELLOW : greenDim);
}

static void drawHelperTest() {
  uiTitle(tr("LINK AUDIO TEST"));
  drawHelperTestBody();
  uiButton(HTB_BACK_X, MB_Y, HTB_BACK_W, MB_H, tr("BACK"), false);
  uiButton(HTB_RX_X, MB_Y, HTB_RX_W, MB_H, htDir == HT_C6_TO_S3 ? tr("STOP") : "C6 > S3", htDir == HT_C6_TO_S3);
  uiButton(HTB_TX_X, MB_Y, HTB_TX_W, MB_H, htDir == HT_S3_TO_C6 ? tr("STOP") : "S3 > C6", htDir == HT_S3_TO_C6);
  uiButton(HTB_LIS_X, MB_Y, HTB_LIS_W, MB_H, htDir == HT_LISTEN ? tr("STOP") : tr("LISTEN"), htDir == HT_LISTEN);
}

static void helperTestTap(int x, int y) {
  const uint32_t now = millis();
  if (inRect(x, y, HTB_BACK_X, MB_Y, HTB_BACK_W, MB_H)) {
    if (htDir != HT_IDLE) htStop("stopped");
    showScreen(SCR_HELPER);
    return;
  }
  if (inRect(x, y, HTB_RX_X, MB_Y, HTB_RX_W, MB_H)) { htStart(HT_C6_TO_S3, now); return; }
  if (inRect(x, y, HTB_TX_X, MB_Y, HTB_TX_W, MB_H)) { htStart(HT_S3_TO_C6, now); return; }
  if (inRect(x, y, HTB_LIS_X, MB_Y, HTB_LIS_W, MB_H)) { htStart(HT_LISTEN, now); return; }
}
