// SPDX-License-Identifier: GPL-3.0-or-later
// 58_yardimci_ses.ino - S3 ile yardımcı kart arasında ses akışı: hat sınaması (SETTINGS > C6 BOARD > TEST; 5.57)
//
// Telsiz daha bağlı değilken ses yolunun KENDİSİNİ ölçer (protokol bölüm 5.1: 16 kHz, 16 bit, 5 ms'lik parçalar):
//   C6 > S3: C6 10 saniye 1000 Hz sınama tonu akıtır; S3 hoparlörden çalar ve gelen akışı ölçer.
//   S3 > C6: S3 10 saniye 1000 Hz ton akıtır; C6 ölçer ve dökümünü saniyede bir geri yollar. PTT bayrağı HEP 0'dır.
// Ölçülenler: parça sayısı, kayıp parça (sayaç atlaması), kesinti (60 ms'lik tamponu olan bir çalıcı sussaydı),
// iki parça arası en uzun boşluk, tamponun en dar anı, ton frekansı. Ölçüm kodu iki tarafta aynıdır (src/link_audio.h).
// Bu bir sınamadır: telsiz sesi, keyer çıkışı ve çözücüler bu yola telsiz modülüyle birlikte bağlanacak.

enum { HT_IDLE = 0, HT_C6_TO_S3, HT_S3_TO_C6 };
const uint32_t HT_SECONDS = 10, HT_TONE_HZ = 1000;
const int      HTB_BACK_X = 10, HTB_BACK_W = 100, HTB_RX_X = 118, HTB_RX_W = 172, HTB_TX_X = 298, HTB_TX_W = 172;
static volatile uint8_t htDir = HT_IDLE;                 // (5.59: okuma görevi de bakar)
static uint8_t  htSeq = 0, htReqSeq = 0;
static uint32_t htErr0Fifo = 0, htErr0Full = 0, htErr0Drop = 0;      // sınama başlarkenki seri hata sayaçları
static uint32_t htEndMs = 0, htNextMs = 0, htSent = 0, htDrawMs = 0, htStartMs = 0;
static bool     htPlay = false, htC6Done = false, htHaveRx = false, htHaveC6 = false;
static char     htNote[48] = "";
static lk::ToneGen    htTone;
static lk::AudioMeter htRx;                              // C6 > S3: S3'ün ölçtüğü
static uint32_t htC6Frames = 0, htC6Lost = 0, htC6Under = 0, htC6Gap = 0, htC6Level = 0, htC6Peak = 0, htC6Freq = 0;     // S3 > C6: C6'nın ölçtüğü

static bool htCan() {
  return hkState == HK_ONLINE && (hkFeatures & lk::FEAT_AUDIO_TEST) != 0 && !hkUpdBusy();
}

static void htAskC6(uint32_t mode) {
  uint8_t p[24];
  lk::Writer w(p, sizeof(p));
  w.u8(lk::AUT_MODE, (uint8_t)mode);
  w.u16(lk::AUT_FREQ, (uint16_t)HT_TONE_HZ);
  w.u8(lk::AUT_SECONDS, (uint8_t)HT_SECONDS);
  htReqSeq = ++hkSeq;
  hkSend(lk::T_REQUEST, lk::M_RADIO, lk::RADIO_AUDIO_TEST, htReqSeq, p, w.len);
}

static void htStop(const char* why) {
  why = tr(why);   // v5.60: language
  if (htDir == HT_C6_TO_S3) htAskC6(0);
  if (htDir != HT_IDLE) {
    if (htDir == HT_C6_TO_S3) {
      char line[260];
      int w = snprintf(line, sizeof(line), "Ses sinamasi C6>S3: ilk donanim tasmalari (baslangictan ms):");
      const int n = hkOvfLogN;
      for (int i = 0; i < n && i < HK_OVF_LOG && w < (int)sizeof(line) - 12; i++) w += snprintf(line + w, sizeof(line) - w, " %ld", (long)(int32_t)(hkOvfLog[i] - htStartMs));
      if (n == 0) snprintf(line + w, sizeof(line) - w, " yok");
      Serial.println(line);
      audDiagOn = false;
      audProbeRun(false);
      for (int src = 0; src < AUD_EV_SRC; src++) {
        static const char* const NAME[AUD_EV_SRC] = {"W I2S yazma", "R parca arasi", "T zamanlayici", "L ana dongu"};
        int q = snprintf(line, sizeof(line), "Ses sinamasi C6>S3 takilma %s (baslangic ms/sure ms):", NAME[src]);
        for (int i = 0; i < audEvN[src] && q < (int)sizeof(line) - 16; i++) q += snprintf(line + q, sizeof(line) - q, " %lu/%u", (unsigned long)audEv[src][i].at, (unsigned)audEv[src][i].dur);
        if (audEvN[src] == 0) q += snprintf(line + q, sizeof(line) - q, " yok");
        if (audEvMore[src] && q < (int)sizeof(line) - 16) snprintf(line + q, sizeof(line) - q, " (+%lu)", (unsigned long)audEvMore[src]);
        Serial.println(line);
      }
      w = snprintf(line, sizeof(line), "Ses sinamasi C6>S3 hoparlor: kuyruk %lu kez bosaldi, en dusuk kuyruk %ld ms, ses gorevi en uzun adim %lu ms, en uzun I2S yazma %lu ms; bosalma zamanlari (ms):",
                   (unsigned long)audDiagEmpty, audDiagLowMin == 0xFFFFFFFF ? -1L : (long)(audDiagLowMin / 16), (unsigned long)audDiagStepMaxMs, (unsigned long)audDiagWriteMaxMs);
      for (uint32_t i = 0; i < audDiagEmpty && i < (uint32_t)AUD_DIAG_N && w < (int)sizeof(line) - 12; i++) w += snprintf(line + w, sizeof(line) - w, " %lu", (unsigned long)audDiagEmptyAt[i]);
      if (audDiagEmpty == 0) snprintf(line + w, sizeof(line) - w, " yok");
      Serial.println(line);
    }
    if (htDir == HT_C6_TO_S3) Serial.printf("Ses sinamasi C6>S3 bitti (%s): %lu parca, kayip %lu, kesinti %lu, en uzun bosluk %lu ms, ton %lu Hz | seri: donanim tasmasi %lu, surucu tamponu dolu %lu, kuyruk %lu, bozuk cerceve %lu\n", why, (unsigned long)htRx.frames, (unsigned long)htRx.lost, (unsigned long)htRx.under, (unsigned long)htRx.gapMaxMs, (unsigned long)htRx.freq(),
                                             (unsigned long)(hkUartFifoOvf - htErr0Fifo), (unsigned long)(hkUartBufFull - htErr0Full), (unsigned long)(hkQDropped - htErr0Drop), (unsigned long)hkRx.errors());
    else Serial.printf("Ses sinamasi S3>C6 bitti (%s): %lu parca gonderildi\n", why, (unsigned long)htSent);
  }
  htDir = HT_IDLE;
  snprintf(htNote, sizeof(htNote), "%s", why);
  if (screen == SCR_HELPER_TEST) drawHelperTest();
}

static void htStart(uint8_t dir, uint32_t now) {
  if (htDir != HT_IDLE) { htStop("stopped"); return; }   // çalışırken aynı düğme durdurur
  if (!htCan()) { snprintf(htNote, sizeof(htNote), hkState != HK_ONLINE ? tr("the C6 is not linked") : hkUpdBusy() ? tr("busy: the C6 is being updated") : tr("this C6 firmware has no audio test")); if (screen == SCR_HELPER_TEST) drawHelperTest(); return; }
  htStartMs = now;
  htEndMs = now + HT_SECONDS * 1000;
  htNote[0] = 0;
  htErr0Fifo = hkUartFifoOvf; htErr0Full = hkUartBufFull; htErr0Drop = hkQDropped;
  hkOvfLogN = 0;
  if (dir == HT_C6_TO_S3) { audDiagStart(now); audProbeRun(true); }
  if (dir == HT_C6_TO_S3) htRx.reset();                  // (ölçer, yön yayımlanmadan önce sıfırlanır: okuma görevi yarım durumu görmesin)
  htDir = dir;
  if (dir == HT_C6_TO_S3) {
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
    if (htDir != HT_C6_TO_S3) return;                    // beklenmeyen akış: yok say (çalma, ölçme)
    if (!lk::tlvU32(f.payload, f.len, lk::AUD_COUNTER, &counter) || !lk::tlvFind(f.payload, f.len, lk::AUD_PCM, &pcm, &n) || n < 2 || (n & 1) || n > 2 * 128) return;
    { static uint32_t last = 0; if (htRx.active && now - last > 40) audEvAdd(1, last, now - last); last = now; }
    htRx.onFrame(counter, pcm, n, now);
    if (htPlay) {
      int16_t s[128];
      const int k = (int)(n / 2);
      for (int i = 0; i < k; i++) s[i] = (int16_t)((uint16_t)pcm[2 * i] | ((uint16_t)pcm[2 * i + 1] << 8));
      audioPush(s, k);
    }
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
  if (f.type == lk::T_REJECT && f.msg == lk::RADIO_AUDIO_TEST && f.seq == htReqSeq && htDir == HT_C6_TO_S3) htStop("the C6 refused the test");
}

// Ses akarken flaşa yazma ertelensin mi? (showScreen'deki kayıtlar bakar.) Flaş işlemi sürerken seri kesme gecikir
// ve 921600 baud'da 128 baytlık donanım tamponu 1,4 ms'de dolar; kayıt bir sonraki sayfa değişimine kalır.
static bool htFlashQuiet() {
  return htDir != HT_IDLE;
}

// Ana döngüden: S3 > C6 parçalarını zamanında yollar, süreyi izler, sayfayı yeniler
static void htService(uint32_t now) {
  if (htDir != HT_IDLE) {
    if (hkState != HK_ONLINE) htStop("link lost");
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
  else snprintf(buf, sizeof(buf), tr("%s  %lu s left"), htDir == HT_C6_TO_S3 ? "C6 > S3 running" : "S3 > C6 running", (unsigned long)(((int32_t)(htEndMs - now) + 999) / 1000));
  row(0, "STATE", buf, htDir != HT_IDLE ? (uint16_t)TFT_YELLOW : greenBright);
  row(1, "FORMAT", "16 kHz, 16 bit, 5 ms parts, 1000 Hz tone", green);
  // C6 > S3: bu kartın ölçtüğü
  if (!htHaveRx) { row(2, "C6 > S3", "not run yet", greenDim); row(3, "", "", greenDim); row(4, "", "", greenDim); }
  else {
    const bool bad = htRx.lost > 0 || htRx.under > 0;
    snprintf(buf, sizeof(buf), "%lu parts   lost %lu   dropouts %lu", (unsigned long)htRx.frames, (unsigned long)htRx.lost, (unsigned long)htRx.under);
    row(2, "C6 > S3", buf, bad ? (uint16_t)TFT_YELLOW : greenBright);
    snprintf(buf, sizeof(buf), "longest gap %lu ms   buffer low %ld ms", (unsigned long)htRx.gapMaxMs, htRx.levelMin == 0x7FFFFFFF ? 0L : (long)(htRx.levelMin / 16));
    row(3, "", buf, TFT_WHITE);
    snprintf(buf, sizeof(buf), "tone %lu Hz   peak %lu   speaker %s", (unsigned long)htRx.freq(), (unsigned long)htRx.peak, htPlay ? tr("on") : "off (SOUND is 0)");
    row(4, "", buf, TFT_WHITE);
  }
  // S3 > C6: C6'nın ölçtüğü
  if (!htHaveC6 && htDir != HT_S3_TO_C6 && htSent == 0) { row(5, "S3 > C6", "not run yet", greenDim); row(6, "", "", greenDim); row(7, "", "", greenDim); }
  else {
    const bool bad = htC6Lost > 0 || htC6Under > 0;
    snprintf(buf, sizeof(buf), "sent %lu   C6 got %lu   lost %lu   dropouts %lu", (unsigned long)htSent, (unsigned long)htC6Frames, (unsigned long)htC6Lost, (unsigned long)htC6Under);
    row(5, "S3 > C6", buf, !htHaveC6 ? greenDim : bad ? (uint16_t)TFT_YELLOW : greenBright);
    snprintf(buf, sizeof(buf), "longest gap %lu ms   buffer low %lu ms", (unsigned long)htC6Gap, (unsigned long)(htC6Level / 16));
    row(6, "", buf, TFT_WHITE);
    snprintf(buf, sizeof(buf), tr("tone %lu Hz   peak %lu   %s"), (unsigned long)htC6Freq, (unsigned long)htC6Peak, htC6Done ? tr("final") : htHaveC6 ? tr("so far") : tr("waiting for the C6"));
    row(7, "", buf, TFT_WHITE);
  }
  row(8, "READ IT", "lost / dropouts 0 and tone 1000 Hz = the link carries audio", green);
  snprintf(buf, sizeof(buf), "fifo overflow %lu   buffer full %lu   queue drops %lu   %s", (unsigned long)hkUartFifoOvf, (unsigned long)hkUartBufFull, (unsigned long)hkQDropped, hkRxTaskHandle != nullptr ? "reader task" : "read in loop");
  row(9, "S3 SERIAL", buf, (hkUartFifoOvf || hkUartBufFull || hkQDropped) ? (uint16_t)TFT_YELLOW : greenDim);
}

static void drawHelperTest() {
  uiTitle(tr("LINK AUDIO TEST"));
  drawHelperTestBody();
  uiButton(HTB_BACK_X, MB_Y, HTB_BACK_W, MB_H, tr("BACK"), false);
  uiButton(HTB_RX_X, MB_Y, HTB_RX_W, MB_H, htDir == HT_C6_TO_S3 ? tr("STOP") : "C6 > S3", htDir == HT_C6_TO_S3);
  uiButton(HTB_TX_X, MB_Y, HTB_TX_W, MB_H, htDir == HT_S3_TO_C6 ? tr("STOP") : "S3 > C6", htDir == HT_S3_TO_C6);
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
}
