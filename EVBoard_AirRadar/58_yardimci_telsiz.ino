// SPDX-License-Identifier: GPL-3.0-or-later
// 58_yardimci_telsiz.ino - telsizle konuşma (SETTINGS > C6 BOARD > RADIO; 5.65): kanal seçimi, bas-konuş, alım sesi
//
// Kanal ve PTT hatlarını C6 sürer (74HC595 + optokuplörler). Konuşma bu kartın mikrofonundan alınır, düzeyi burada
// ayarlanır ve 5 ms'lik parçalarla C6'ya akar; her parçada PTT bayrağı vardır (protokol bölüm 5.1 ve 5.3).
// Güvenlik kurallarını C6 uygular (c6_core.h): tek gönderim en çok 10 saniye, ses 500 ms ya da bu kart 2 saniye susarsa
// PTT bırakılır, kanal yalnızca PTT kapalıyken değişir. Bu dosya ayrıca: PTT yalnızca düğme BASILI TUTULURKEN istenir,
// C6 kanalı onaylamadan gönderme başlamaz. Web panelinden ya da başka bir yerden gönderme YOKTUR.
//
// Dışarıdan çağrılanlar: drawRadio / radioTap (SCR_RADIO), rdService (ana döngü), rdHandle (58_yardimci_kart.ino),
// rdMicFeed (ses görevi, micProcess), memInit_58_yardimci_telsiz (setup).

const int RD_X = 16, RD_W = 448, RD_ST_Y = 52, RD_ST_H = 40;
const int RD_CH_Y = 100, RD_LV_Y = 166, RD_ROW_H = 58, RD_STEP_W = 90;
const int RD_PTT_Y = 234, RD_PTT_H = 160;
const int RDB_BACK_X = 16, RDB_LIS_X = 170, RDB_TONE_X = 324, RDB_W = 140;
const uint32_t RD_RING = 8192;                           // 512 ms (2'nin kuvveti)
const uint32_t RD_HOLD_MS = 120;                         // dokunmatik bu kadar süre parmak görmezse düğme bırakılmıştır
const uint32_t RD_KEY_MS = 800;                          // C6 bu sürede "gönderiyorum" demezse vazgeçilir
const int      RD_LEAD = 10;                             // başta 50 ms sessiz parça: verici otursun
const int      RD_LEVELS = 10;
// Deneme tonu iki ses arasında gidip gelir ("dilidilidili"): karşıda sabit bir uğultu, ötme ya da telsizin kendi bip'iyle karışmaz
const uint32_t RD_TONE_LO = 800, RD_TONE_HI = 1300;     // Hz
const uint32_t RD_TONE_PARTS = 18;                      // her ses 90 ms (5 ms'lik parça sayısı)

static int16_t* rdRing = nullptr;                        // PSRAM: mikrofondan giden ses (yazan ses görevi, okuyan ana döngü)
static volatile uint32_t rdHead = 0, rdTail = 0;
static volatile uint16_t rdPeak = 0;                     // giden sesin tepe değeri (sayfadaki çubuk)
static volatile uint16_t rdMicMax = 0;                   // bu gönderimde mikrofondan gelen ham sesin tepesi (kazançtan önce)
static volatile uint32_t rdMicGot = 0;                   // ve gelen örnek sayısı
static volatile bool     rdDspReset = false;
static volatile uint8_t  rdLevel = 5;                    // 1..10 (NVS: rdlv)
static uint8_t  rdCh = 1, rdChAck = 0;                   // seçilen kanal (NVS: rdch) / C6'nın onayladığı (0: onay yok)
static bool     rdLoaded = false, rdDirty = false, rdOpen = false, rdListen = true, rdTone = false, rdMicCal = false;
static bool     rdC6Ptt = false, rdSeen = false;
static uint8_t  rdSeq = 0, rdChSeq = 0;
static uint32_t rdOnlineMs = 0, rdChMs = 0, rdOpenMs = 0, rdStartMs = 0, rdEndMs = 0, rdNextMs = 0, rdLisMs = 0, rdDrawMs = 0, rdLeftMs = 0, rdCounter = 0, rdSent = 0;
static char     rdNote[56] = "";
static lk::ToneGen rdGen;
static uint32_t rdGenN = 0;                              // deneme tonunun kaçıncı parçası

static bool rdCan() {
  return hkState == HK_ONLINE && (hkFeatures & lk::FEAT_RADIO_TX) != 0 && !hkUpdBusy();
}

static int rdTarget() {
  return 2400 * rdLevel;                                 // giden sesin tepe değeri: 2400 .. 24000 (tam ölçek 32767)
}

// Ses görevinden (yalnızca gönderirken): doğru bileşeni çıkarır, tepeyi hedefe getirir, halkaya yazar
static void rdMicFeed(const int16_t* s, int n) {
  static float dc = 0, env = 0;
  if (rdDspReset) { rdDspReset = false; dc = n > 0 ? s[0] : 0; env = 0; }
  if (rdRing == nullptr || rdTone) return;
  const float target = (float)rdTarget();
  int pk = 0;
  float raw = 0;
  for (int i = 0; i < n; i++) {
    dc += ((float)s[i] - dc) * (1.0f / 256.0f);
    const float x = (float)s[i] - dc, a = fabsf(x);
    if (a > raw) raw = a;
    if (a > env) env = a; else env -= env * (1.0f / 6400.0f);      // ~0,4 s'de iner: heceler arasında kazanç oynamaz
    float g = env > 1.0f ? target / env : 8.0f;
    if (g > 8.0f) g = 8.0f;                              // fısıltıda en çok 18 dB: oda gürültüsü öne çıkmasın
    const int v = (int)(x * g);
    if (abs(v) > pk) pk = abs(v);
    if (rdHead - rdTail < RD_RING) { rdRing[rdHead & (RD_RING - 1)] = (int16_t)v; rdHead = rdHead + 1; }
  }
  if (pk > rdPeak) rdPeak = (uint16_t)pk;
  if (raw > rdMicMax) rdMicMax = (uint16_t)(raw > 65535.0f ? 65535.0f : raw);
  rdMicGot = rdMicGot + (uint32_t)n;
}

static void memInit_58_yardimci_telsiz() {
  rdRing = (int16_t*)memTab(sizeof(int16_t) * RD_RING);
}

static void rdLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  rdCh = prefs.getUChar("rdch", 1);
  rdLevel = prefs.getUChar("rdlv", 5);
  prefs.end();
  if (rdCh < 1 || rdCh > lk::RADIO_CHANNELS) rdCh = 1;
  if (rdLevel < 1 || rdLevel > RD_LEVELS) rdLevel = 5;
  rdLoaded = true;
}

static void rdSave() {
  if (!rdDirty) return;
  rdDirty = false;
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("rdch", rdCh);
  prefs.putUChar("rdlv", rdLevel);
  prefs.end();
}

static void rdSendPart(const int16_t* s) {
  uint8_t p[180], pcm[lk::AUDIO_FRAME * 2];
  for (int i = 0; i < lk::AUDIO_FRAME; i++) { const uint16_t v = s ? (uint16_t)s[i] : 0; pcm[2 * i] = (uint8_t)v; pcm[2 * i + 1] = (uint8_t)(v >> 8); }
  lk::Writer w(p, sizeof(p));
  w.u32(lk::AUD_COUNTER, rdCounter);
  w.put(lk::AUD_PCM, pcm, sizeof(pcm));
  w.u8(lk::AUD_PTT, 1);
  hkSend(lk::T_STREAM, lk::M_RADIO, lk::RADIO_AUDIO_TX, rdSeq++, p, w.len);
  rdCounter += lk::AUDIO_FRAME;
  rdSent++;
}

// PTT'yi bırakır. Bayrak 0 üç kez gider (akış onaysız); hepsi kaybolsa C6 ses kesildiği için 500 ms sonra bırakır.
static void rdTxStop(const char* why, uint32_t now) {
  if (!rdTxOn) return;
  rdTxOn = false;
  micStop();
  uint8_t p[8];
  lk::Writer w(p, sizeof(p));
  w.u8(lk::AUD_PTT, 0);
  for (int i = 0; i < 3; i++) hkSend(lk::T_STREAM, lk::M_RADIO, lk::RADIO_AUDIO_TX, rdSeq++, p, w.len);
  rdEndMs = now;
  const int pct = (int)((uint32_t)rdMicMax * 100 / 32768);
  if (!rdTone && rdMicGot == 0 && (int32_t)(now - rdStartMs) > 300) snprintf(rdNote, sizeof(rdNote), "%s", tr("no sound came from the microphone"));
  else if (why[0]) snprintf(rdNote, sizeof(rdNote), "%s", tr(why));
  else if (rdTone) snprintf(rdNote, sizeof(rdNote), "%s", tr("the test tone was sent"));
  else snprintf(rdNote, sizeof(rdNote), tr("microphone sent, loudest %d%%"), pct > 100 ? 100 : pct);
  Serial.printf("Telsiz gonderme bitti (%s): kanal %u, %s, %lu ms, %lu parca, mikrofon %lu ornek, tepe %u\n", why[0] ? why : "birakildi", (unsigned)rdCh, rdTone ? "ton" : "mikrofon", (unsigned long)(now - rdStartMs), (unsigned long)rdSent, (unsigned long)rdMicGot, (unsigned)rdMicMax);
  if (screen == SCR_RADIO) drawRadio();
}

static void rdTxStart(uint32_t now) {
  const char* no = nullptr;
  if (rdTxOn) return;
  if (hkState != HK_ONLINE) no = "the C6 is not linked";
  else if (hkUpdBusy()) no = "busy: the C6 is being updated";
  else if (!rdCan()) no = "update the C6 first (C6 BOARD)";
  else if (rdChAck != rdCh) no = "waiting for the channel";
  else if (rdC6Ptt) no = "still closing the last one";
  else if (!rdTone && !micInit()) no = "the microphone does not work";
  else if (!rdTone && micStride == 0) no = "microphone is starting, try again";
  if (no != nullptr) {
    if (!rdTone && micReady && micStride == 0 && !rdMicCal) {      // örnek hızı ölçülememiş: hoparlörü susturup yeniden ölç
      if (htDir != HT_IDLE) htStop("stopped");
      rdMicCal = true;
      rdOpenMs = now;
      micStart();
    }
    snprintf(rdNote, sizeof(rdNote), "%s", tr(no));
    drawRadio();
    return;
  }
  if (htDir != HT_IDLE) htStop("stopped");               // yarı çift yönlü
  rdNote[0] = 0;
  rdHead = 0;
  rdTail = 0;
  rdPeak = 0;
  rdMicMax = 0;
  rdMicGot = 0;
  rdDspReset = true;
  rdCounter = rdSent = 0;
  rdSeen = false;
  rdLeftMs = lk::RADIO_TOT_MS;
  rdStartMs = now;
  rdNextMs = now;
  rdGenN = 0;
  if (rdTone) rdGen.begin(RD_TONE_LO, rdTarget());
  rdTxOn = true;
  if (!rdTone) micStart();
  for (int i = 0; i < RD_LEAD; i++) rdSendPart(nullptr);
  Serial.printf("Telsiz gonderme basladi: kanal %u, %s, duzey %u\n", (unsigned)rdCh, rdTone ? "ton" : "mikrofon", (unsigned)rdLevel);
  drawRadio();
}

// C6'nın telsiz mesajları. false: bize ait değil (ses sınaması bakar)
static bool rdHandle(const lk::Frame& f, uint32_t now) {
  uint32_t v = 0;
  if (f.type == lk::T_RESPONSE && f.msg == lk::RADIO_CHANNEL) {
    uint32_t st = 255;
    lk::tlvU32(f.payload, f.len, lk::RCH_STATUS, &st);
    if (f.seq == rdChSeq && st == 0 && lk::tlvU32(f.payload, f.len, lk::RCH_NOW, &v)) {
      rdChAck = (uint8_t)v;
      if (screen == SCR_RADIO) drawRadioBody();
    }
    return true;
  }
  if (f.type == lk::T_REJECT && f.msg == lk::RADIO_CHANNEL) return true;
  if (f.type != lk::T_EVENT || f.msg != lk::RADIO_STATE) return false;
  uint32_t ptt = 0, why = 0, ch = 0;
  lk::tlvU32(f.payload, f.len, lk::RST_PTT, &ptt);
  lk::tlvU32(f.payload, f.len, lk::RST_WHY, &why);
  lk::tlvU32(f.payload, f.len, lk::RST_CHANNEL, &ch);
  if (lk::tlvU32(f.payload, f.len, lk::RST_LEFT_MS, &v)) rdLeftMs = v;
  rdC6Ptt = ptt != 0;
  if (!rdTxOn) return true;
  if (ptt) {
    rdSeen = true;
    if (ch != rdCh) rdTxStop("the C6 is on another channel", now);
  } else if (rdSeen) {                                   // C6 kendisi kesti (rdSeen değilse önceki gönderimin yinelenen olayıdır)
    rdTxStop(why == lk::TXW_TIMEOUT ? "10 s limit reached" : why == lk::TXW_NO_AUDIO ? "stopped: audio was interrupted" : "stopped by the C6", now);
  }
  return true;
}

static void rdPump(uint32_t now) {
  if (rdTone) {
    for (int k = 0; k < 40 && (int32_t)(now - rdNextMs) >= 0; k++) {
      uint8_t pcm[lk::AUDIO_FRAME * 2];
      int16_t s[lk::AUDIO_FRAME];
      const uint32_t hz = (rdGenN++ / RD_TONE_PARTS) & 1 ? RD_TONE_HI : RD_TONE_LO;
      rdGen.step = (uint32_t)(((uint64_t)hz << 32) / (uint32_t)lk::AUDIO_RATE);      // faz sürer: geçişte tık olmaz
      rdGen.frame(pcm);
      for (int i = 0; i < lk::AUDIO_FRAME; i++) s[i] = (int16_t)((uint16_t)pcm[2 * i] | ((uint16_t)pcm[2 * i + 1] << 8));
      rdSendPart(s);
      rdNextMs += lk::AUDIO_FRAME_MS;
    }
    rdPeak = (uint16_t)rdTarget();
    return;
  }
  for (int k = 0; k < 40 && rdHead - rdTail >= (uint32_t)lk::AUDIO_FRAME; k++) {
    int16_t s[lk::AUDIO_FRAME];
    for (int i = 0; i < lk::AUDIO_FRAME; i++) s[i] = rdRing[(rdTail + i) & (RD_RING - 1)];
    rdTail = rdTail + lk::AUDIO_FRAME;
    rdSendPart(s);
  }
}

// Ana döngüden
static void rdService(uint32_t now) {
  if (!rdLoaded) rdLoad();
  if (hkState != HK_ONLINE) { rdChAck = 0; rdC6Ptt = false; }
  else if (rdOnlineMs != hkOnlineMs) { rdOnlineMs = hkOnlineMs; rdChAck = 0; rdC6Ptt = false; rdChMs = now - 1000; }     // yeni tanışma: C6 1. kanalda olabilir
  if (rdCan() && !rdTxOn && !rdC6Ptt && rdChAck != rdCh && (int32_t)(now - rdChMs) >= 300) {
    rdChMs = now;
    uint8_t p[4];
    lk::Writer w(p, sizeof(p));
    w.u8(lk::RCH_CHANNEL, rdCh);
    rdChSeq = ++hkSeq;
    hkSend(lk::T_REQUEST, lk::M_RADIO, lk::RADIO_CHANNEL, rdChSeq, p, w.len);
  }
  if (rdTxOn) {
    const bool onKey = touchHeldX >= RD_X - 20 && touchHeldX < RD_X + RD_W + 20 && touchHeldY >= RD_PTT_Y - 20 && touchHeldY < RD_PTT_Y + RD_PTT_H + 20;
    if (screen != SCR_RADIO) rdTxStop("page closed", now);
    else if (hkState != HK_ONLINE) rdTxStop("link lost", now);
    else if (!onKey || (int32_t)(now - touchHeldMs) > (int32_t)RD_HOLD_MS) rdTxStop("", now);
    else if (!rdSeen && (int32_t)(now - rdStartMs) > (int32_t)RD_KEY_MS) rdTxStop("the C6 did not transmit", now);
    else if ((int32_t)(now - rdStartMs) > (int32_t)lk::RADIO_TOT_MS + 500) rdTxStop("10 s limit reached", now);      // (asıl sınır C6'da)
    else rdPump(now);
  }
  if (screen != SCR_RADIO) {
    if (rdOpen) { rdOpen = false; rdMicCal = false; rdTone = false; rdSave(); }      // deneme tonu sayfayla birlikte kapanır
    return;
  }
  if (!rdOpen) {
    rdOpen = true;
    rdOpenMs = now;
    rdLisMs = now - 3000;
    rdMicCal = micStride == 0 && micInit();              // örnek hızı ilk kullanımda ~1-2 saniyede ölçülür; hoparlör susarken
    if (rdMicCal && !micOn) micStart();
  }
  if (rdMicCal && (micStride != 0 || (int32_t)(now - rdOpenMs) > 4000)) { rdMicCal = false; if (!rdTxOn) micStop(); }
  if (rdListen && !rdMicCal && !rdTxOn && !rdC6Ptt && htDir == HT_IDLE && htCan() && (hkFeatures & lk::FEAT_AUDIO_IN) && (int32_t)(now - rdEndMs) >= 300 && (int32_t)(now - rdLisMs) >= 3000) {
    rdLisMs = now;
    htStart(HT_LISTEN, now);
  }
  if ((int32_t)(now - rdDrawMs) >= (rdTxOn ? 200 : 500)) drawRadioBody();
}

// ---------- sayfa ----------
static void drawRadioBody() {
  char buf[64];
  rdDrawMs = millis();
  uint16_t col = greenBright;
  if (rdTxOn) { snprintf(buf, sizeof(buf), tr(rdTone ? "SENDING THE TONE  %lu s" : "TRANSMITTING  %lu s"), (unsigned long)((rdLeftMs + 999) / 1000)); col = uiRgb(255, 80, 80); }
  else if (rdNote[0]) { snprintf(buf, sizeof(buf), "%s", rdNote); col = TFT_YELLOW; }
  else if (hkState != HK_ONLINE) { snprintf(buf, sizeof(buf), "%s", tr("the C6 is not linked")); col = TFT_YELLOW; }
  else if (!rdCan()) { snprintf(buf, sizeof(buf), "%s", tr(hkUpdBusy() ? "busy: the C6 is being updated" : "update the C6 first (C6 BOARD)")); col = TFT_YELLOW; }
  else if (hkFwDiffers()) { snprintf(buf, sizeof(buf), "%s", tr("C6 update waiting (C6 BOARD)")); col = TFT_YELLOW; }      // çalışır ama eski yazılımla
  else snprintf(buf, sizeof(buf), "%s", tr(rdMicCal ? "starting the microphone" : htDir == HT_LISTEN ? "listening to the radio" : "ready"));
  lcd.fillRect(RD_X, RD_ST_Y, RD_W, RD_ST_H, TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  if (lcd.textWidth(buf) > RD_W) lcd.setTextSize(1);
  lcd.setTextColor(col, TFT_BLACK);
  lcd.drawString(buf, 240, RD_ST_Y + RD_ST_H / 2);
  const int mx = RD_X + RD_STEP_W + 4, mw = RD_W - 2 * RD_STEP_W - 8;
  lcd.fillRect(mx, RD_CH_Y, mw, RD_ROW_H, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("CHANNEL %u"), (unsigned)rdCh);
  lcd.setTextSize(3);
  if (lcd.textWidth(buf) > mw) lcd.setTextSize(2);
  lcd.setTextColor(rdChAck == rdCh ? greenBright : (uint16_t)TFT_YELLOW, TFT_BLACK);
  lcd.drawString(buf, 240, RD_CH_Y + RD_ROW_H / 2);
  lcd.fillRect(mx, RD_LV_Y, mw, RD_ROW_H, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("MIC LEVEL %u"), (unsigned)rdLevel);
  lcd.setTextSize(2);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(buf, 240, RD_LV_Y + 20);
  const int bw = mw - 20, on = rdTxOn ? (int)((uint32_t)rdPeak * bw / 32768) : 0;
  rdPeak = 0;
  lcd.drawRect(mx + 9, RD_LV_Y + 40, bw + 2, 12, greenDim);
  if (on > 0) lcd.fillRect(mx + 10, RD_LV_Y + 41, on, 10, greenBright);
}

static void drawRadio() {
  uiTitle(tr("RADIO"));
  drawRadioBody();
  uiButton(RD_X, RD_CH_Y, RD_STEP_W, RD_ROW_H, "<", false);
  uiButton(RD_X + RD_W - RD_STEP_W, RD_CH_Y, RD_STEP_W, RD_ROW_H, ">", false);
  uiButton(RD_X, RD_LV_Y, RD_STEP_W, RD_ROW_H, "-", false);
  uiButton(RD_X + RD_W - RD_STEP_W, RD_LV_Y, RD_STEP_W, RD_ROW_H, "+", false);
  uiButton(RD_X, RD_PTT_Y, RD_W, RD_PTT_H, rdTxOn ? tr("RELEASE TO STOP") : rdTone ? tr("HOLD TO SEND THE TONE") : tr("HOLD TO TALK"), rdTxOn);
  uiButton(RDB_BACK_X, MB_Y, RDB_W, MB_H, tr("BACK"), false);
  uiButton(RDB_LIS_X, MB_Y, RDB_W, MB_H, tr("LISTEN"), rdListen);
  uiButton(RDB_TONE_X, MB_Y, RDB_W, MB_H, tr("TEST TONE"), rdTone);
}

static void radioTap(int x, int y) {
  const uint32_t now = millis();
  if (inRect(x, y, RD_X, RD_PTT_Y, RD_W, RD_PTT_H)) { rdTxStart(now); return; }
  if (rdTxOn) return;                                    // gönderirken öteki düğmeler çalışmaz
  rdNote[0] = 0;
  const bool left = x < RD_X + RD_STEP_W, right = x >= RD_X + RD_W - RD_STEP_W;
  if (inRect(x, y, RDB_BACK_X, MB_Y, RDB_W, MB_H)) {
    if (htDir != HT_IDLE) htStop("stopped");
    showScreen(SCR_HELPER);
    return;
  }
  if (inRect(x, y, RD_X, RD_CH_Y, RD_W, RD_ROW_H) && (left || right)) {
    rdCh = (uint8_t)(left ? (rdCh == 1 ? lk::RADIO_CHANNELS : rdCh - 1) : (rdCh == lk::RADIO_CHANNELS ? 1 : rdCh + 1));
    rdDirty = true;
    rdChMs = now - 300;                                  // hemen iste
    drawRadioBody();
    return;
  }
  if (inRect(x, y, RD_X, RD_LV_Y, RD_W, RD_ROW_H) && (left || right)) {
    if (left && rdLevel > 1) rdLevel = rdLevel - 1;
    if (right && rdLevel < RD_LEVELS) rdLevel = rdLevel + 1;
    rdDirty = true;
    drawRadioBody();
    return;
  }
  if (inRect(x, y, RDB_LIS_X, MB_Y, RDB_W, MB_H)) {
    rdListen = !rdListen;
    if (!rdListen && htDir != HT_IDLE) htStop("stopped");
    rdLisMs = now - 3000;
    drawRadio();
    return;
  }
  if (inRect(x, y, RDB_TONE_X, MB_Y, RDB_W, MB_H)) { rdTone = !rdTone; drawRadio(); }
}
