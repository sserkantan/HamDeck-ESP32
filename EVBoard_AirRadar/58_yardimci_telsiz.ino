// SPDX-License-Identifier: GPL-3.0-or-later
// 58_yardimci_telsiz.ino - telsizle konuşma (HOME > RADIO; 5.65, ana menüde 5.66): kanal seçimi, bas-konuş, alım sesi
//
// Kanal ve PTT hatlarını C6 sürer (74HC595 + optokuplörler). Konuşma bu kartın mikrofonundan alınır, düzeyi burada
// ayarlanır ve 5 ms'lik parçalarla C6'ya akar; her parçada PTT bayrağı vardır (protokol bölüm 5.1 ve 5.3).
// Güvenlik kurallarını C6 uygular (c6_core.h): tek gönderim en çok 10 saniye, ses 500 ms ya da bu kart 2 saniye susarsa
// PTT bırakılır, kanal yalnızca PTT kapalıyken değişir. Bu dosya ayrıca: PTT yalnızca düğme BASILI TUTULURKEN istenir,
// C6 kanalı onaylamadan gönderme başlamaz. Web panelinden ya da başka bir yerden gönderme YOKTUR.
// Tek istisna (5.68, kullanıcı kararı): RADIO > KEYER'da hafıza tek dokunuşla gönderilir, en çok 30 saniye (PTT bayrağı 2, sınırı
// yine C6 uygular); ileti bitince, yeniden dokununca ya da sayfadan çıkınca PTT bırakılır. Ses 56_keyer.ino'dan gelir.
//
// Kanal listesi (SCR_RADIO_CHANS, 5.68): 16 kanalın adı ve frekansı kullanıcının notudur (NVS rdcn). C6 telsizin yalnızca kanal
// anahtarını çevirir; frekansı telsizin kendi programı belirler, buraya yazılan sayı telsizi ayarlamaz.
//
// Dışarıdan çağrılanlar: drawRadio / radioTap (SCR_RADIO), drawRadioChans / radioChansTap, radioKeyboardDone (KB_RADIO_*), rdPage,
// rdKeyStart / rdKeyOn / rdTxStop / rdChanText (56_keyer.ino), rdService (ana döngü), rdHandle (58_yardimci_kart.ino),
// rdMicFeed (ses görevi, micProcess), memInit_58_yardimci_telsiz (setup).

struct RdChan {                                          // NVS'teki biçim
  uint32_t hz;                                           // 0: yazılmadı
  char     name[16];
};
const int RD_X = 16, RD_W = 448, RD_ST_Y = 48, RD_ST_H = 36;
const int RD_CH_Y = 88, RD_LV_Y = 150, RD_GT_Y = 212, RD_ROW_H = 56, RD_STEP_W = 90;
const int RD_PTT_Y = 276, RD_PTT_H = 120;
const int RDB_BACK_X = 16, RDB_BACK_W = 80, RDB_LIS_X = 104, RDB_LIS_W = 98, RDB_TONE_X = 210, RDB_TONE_W = 74, RDB_KEY_X = 292, RDB_KEY_W = 90, RDB_LOG_X = 390, RDB_LOG_W = 74;
const int RDC_Y0 = 64, RDC_DY = 40, RDC_H = 36, RDC_PER = 8, RDC_ED_W = 76, RDC_NAME = 14;       // kanal listesi
const int RDC_BACK_X = 16, RDC_PREV_X = 170, RDC_NEXT_X = 324, RDC_BTN_W = 140;
const uint32_t RD_BAR_MV = 160;                          // eşik satırındaki çubuğun tamamı
const uint32_t RD_RING = 8192;                           // 512 ms (2'nin kuvveti)
const uint32_t RD_HOLD_MS = 120;                         // dokunmatik bu kadar süre parmak görmezse düğme bırakılmıştır
const uint32_t RD_KEY_MS = 800;                          // C6 bu sürede "gönderiyorum" demezse vazgeçilir
const int      RD_LEAD = 10;                             // başta 50 ms sessiz parça: verici otursun
const int      RD_LEVELS = 10;
const float    RD_TREBLE = 1.0f;                         // mikrofonda tiz payı: 1 kHz +1, 3 kHz +5 dB
const float    RD_BASS = 0.0935f;                       // bas süzgecinin katsayısı: 16 kHz'te 250 Hz
const float    RD_MIC = 4.0f / 3.0f;                    // konuşmanın tepesi tondan 2,5 dB yukarıda: ortalaması tondan çok düşük, 10'da tam ölçeğe yakın
const float    RD_COMP = 5.0f;                          // sıkıştırma: kısık ses en çok (1 + RD_COMP) kat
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
static bool     rdKey = false;                           // gönderilen: hafızalı keyer (rdTone'a bakılmaz)
static RdChan*  rdChans = nullptr;                       // PSRAM (NVS: rdcn)
static bool     rdChansDirty = false;
static int      rdChPage = 0, rdChEdit = 0;
static bool     rdC6Ptt = false, rdSeen = false;
static uint8_t  rdSeq = 0, rdChSeq = 0;
static uint32_t rdOnlineMs = 0, rdChMs = 0, rdOpenMs = 0, rdStartMs = 0, rdEndMs = 0, rdNextMs = 0, rdLisMs = 0, rdDrawMs = 0, rdLeftMs = 0, rdCounter = 0, rdSent = 0;
static char     rdNote[56] = "";
static lk::ToneGen rdGen;
static uint32_t rdGenN = 0;                              // deneme tonunun kaçıncı parçası

// Telsiz dinlenirken açık kalabilen sayfalar (mikrofon, uyku ve dinleme kuralları bunlara bakar)
static bool rdPage(int id) {
  return id == SCR_RADIO || id == SCR_RADIO_LOG || id == SCR_RADIO_KEYER || id == SCR_RADIO_CHANS;
}

static bool rdKeyOn() {
  return rdTxOn && rdKey;
}

static int rdSelected() {
  return rdCh;
}

static bool rdCan() {
  return hkState == HK_ONLINE && (hkFeatures & lk::FEAT_RADIO_TX) != 0 && !hkUpdBusy();
}

static int rdTarget() {
  return 2400 * rdLevel;                                 // giden sesin tepe değeri: 2400 .. 24000 (tam ölçek 32767)
}

// Ses görevinden (yalnızca gönderirken): doğru bileşeni çıkarır, tizleri açar, tepeyi hedefe getirir, sıkıştırır, halkaya yazar.
// Tiz: GPIO18'deki iki RC (1k / 47n) 3 kHz'i yaklaşık 8 dB kısar, ses boğuk çıkar; ilk fark onun bir bölümünü geri verir.
// Bas: 250 Hz'in altı yavaşça kesilir (RD_BASS); uğultu tepeyi doldurup konuşmayı geride bırakmasın.
// Sıkıştırma: (1 + k) u / (1 + k |u|) tepeyi değiştirmez, kısık heceleri en çok 16 dB yükseltir (k = 5); aynı tepe değerinde ses daha dolu duyulur.
static void rdMicFeed(const int16_t* s, int n) {
  static float dc = 0, bass = 0, env = 0, last = 0;
  if (rdDspReset) { rdDspReset = false; dc = n > 0 ? s[0] : 0; bass = 0; env = 0; last = 0; }
  if (rdRing == nullptr || rdTone) return;
  const float target = (float)rdTarget() * RD_MIC;
  int pk = 0;
  float raw = 0;
  for (int i = 0; i < n; i++) {
    dc += ((float)s[i] - dc) * (1.0f / 256.0f);
    const float mic = (float)s[i] - dc;
    if (fabsf(mic) > raw) raw = fabsf(mic);
    bass += (mic - bass) * RD_BASS;
    const float in = mic - bass, x = in + RD_TREBLE * (in - last), a = fabsf(x);
    last = in;
    if (a > env) env = a; else env -= env * (1.0f / 3200.0f);      // ~0,2 s'de iner: vurgulu heceden sonrakiler geride kalmasın
    float g = env > 1.0f ? target / env : 8.0f;
    if (g > 8.0f) g = 8.0f;                              // fısıltıda en çok 18 dB: oda gürültüsü öne çıkmasın
    const float u = x * g / target;                      // -1 .. 1
    const int v = (int)(target * (1.0f + RD_COMP) * u / (1.0f + RD_COMP * fabsf(u)));
    if (abs(v) > pk) pk = abs(v);
    if (rdHead - rdTail < RD_RING) { rdRing[rdHead & (RD_RING - 1)] = (int16_t)v; rdHead = rdHead + 1; }
  }
  if (pk > rdPeak) rdPeak = (uint16_t)pk;
  if (raw > rdMicMax) rdMicMax = (uint16_t)(raw > 65535.0f ? 65535.0f : raw);
  rdMicGot = rdMicGot + (uint32_t)n;
}

static void memInit_58_yardimci_telsiz() {
  rdRing = (int16_t*)memTab(sizeof(int16_t) * RD_RING);
  rdChans = (RdChan*)memTab(sizeof(RdChan) * lk::RADIO_CHANNELS);
}

static void rdLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  rdCh = prefs.getUChar("rdch", 1);
  rdLevel = prefs.getUChar("rdlv", 5);
  const uint8_t gate = prefs.getUChar("rdgt", HT_GATE_MV);
  if (prefs.getBytesLength("rdcn") != sizeof(RdChan) * lk::RADIO_CHANNELS || prefs.getBytes("rdcn", rdChans, sizeof(RdChan) * lk::RADIO_CHANNELS) != sizeof(RdChan) * lk::RADIO_CHANNELS) memset(rdChans, 0, sizeof(RdChan) * lk::RADIO_CHANNELS);
  prefs.end();
  for (int i = 0; i < lk::RADIO_CHANNELS; i++) rdChans[i].name[RDC_NAME] = 0;
  htGateMv = gate < HT_GATE_MV_MIN || gate > HT_GATE_MV_MAX ? HT_GATE_MV : gate;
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
  prefs.putUChar("rdgt", htGateMv);
  if (rdChansDirty) prefs.putBytes("rdcn", rdChans, sizeof(RdChan) * lk::RADIO_CHANNELS);
  rdChansDirty = false;
  prefs.end();
}

static void rdSendPart(const int16_t* s) {
  uint8_t p[180], pcm[lk::AUDIO_FRAME * 2];
  for (int i = 0; i < lk::AUDIO_FRAME; i++) { const uint16_t v = s ? (uint16_t)s[i] : 0; pcm[2 * i] = (uint8_t)v; pcm[2 * i + 1] = (uint8_t)(v >> 8); }
  lk::Writer w(p, sizeof(p));
  w.u32(lk::AUD_COUNTER, rdCounter);
  w.put(lk::AUD_PCM, pcm, sizeof(pcm));
  w.u8(lk::AUD_PTT, rdKey ? 2 : 1);
  if (hkDac && (hkFeatures & lk::FEAT_RADIO_DAC)) w.u8(lk::AUD_OUT, 1);      // C6: PCM5102 çıkışı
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
  if (rdKey) {
    rdKey = false;
    Serial.printf("Telsiz keyer bitti (%s): kanal %u, %lu ms, %lu parca\n", why[0] ? why : "tamam", (unsigned)rdCh, (unsigned long)(now - rdStartMs), (unsigned long)rdSent);
    kyRadioEnd(why);
    return;
  }
  const int pct = (int)((uint32_t)rdMicMax * 100 / 32768);
  if (!rdTone && rdMicGot == 0 && (int32_t)(now - rdStartMs) > 300) snprintf(rdNote, sizeof(rdNote), "%s", tr("no sound came from the microphone"));
  else if (why[0]) snprintf(rdNote, sizeof(rdNote), "%s", tr(why));
  else if (rdTone) snprintf(rdNote, sizeof(rdNote), "%s", tr("the test tone was sent"));
  else snprintf(rdNote, sizeof(rdNote), tr("microphone sent, loudest %d%%"), pct > 100 ? 100 : pct);
  Serial.printf("Telsiz gonderme bitti (%s): kanal %u, %s, %lu ms, %lu parca, mikrofon %lu ornek, tepe %u\n", why[0] ? why : "birakildi", (unsigned)rdCh, rdTone ? "ton" : "mikrofon", (unsigned long)(now - rdStartMs), (unsigned long)rdSent, (unsigned long)rdMicGot, (unsigned)rdMicMax);
  if (screen == SCR_RADIO) drawRadio();
}

// Gönderilemiyorsa nedeni (mic: kaynak mikrofon)
static const char* rdWhyNot(bool mic) {
  const char* no = nullptr;
  if (hkState != HK_ONLINE) no = "the C6 is not linked";
  else if (hkUpdBusy()) no = "busy: the C6 is being updated";
  else if (!rdCan()) no = "update the C6 first (C6 BOARD)";
  else if (rdChAck != rdCh) no = "waiting for the channel";
  else if (rdC6Ptt) no = "still closing the last one";
  else if (mic && !micInit()) no = "the microphone does not work";
  else if (mic && micStride == 0) no = "microphone is starting, try again";
  return no;
}

// PTT'ye basar; kaynak rdKey / rdTone / mikrofon
static void rdTxBegin(uint32_t now) {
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
  rdLeftMs = rdKey ? lk::RADIO_KEYER_TOT_MS : lk::RADIO_TOT_MS;
  rdStartMs = now;
  rdNextMs = now;
  rdGenN = 0;
  rdTxOn = true;
}

// Hafızalı keyer (56_keyer.ino). Dönüş: nullptr başladı, yoksa nedeni
static const char* rdKeyStart(uint32_t now) {
  if (rdTxOn) return "still closing the last one";
  const char* no = rdWhyNot(false);
  if (no == nullptr && (hkFeatures & lk::FEAT_RADIO_KEYER) == 0) no = "update the C6 first (C6 BOARD)";
  if (no != nullptr) return no;
  rdKey = true;
  rdTxBegin(now);
  rdNextMs = now - 100;                                  // C6'da 0,1 s önde: ekran çizimi sesi kesmesin
  for (int i = 0; i < RD_LEAD; i++) rdSendPart(nullptr);
  Serial.printf("Telsiz keyer basladi: kanal %u\n", (unsigned)rdCh);
  return nullptr;
}

static void rdTxStart(uint32_t now) {
  if (rdTxOn) return;
  const char* no = rdWhyNot(!rdTone);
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
  if (rdTone) rdGen.begin(RD_TONE_LO, rdTarget());
  rdTxBegin(now);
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
    rdTxStop(why == lk::TXW_TIMEOUT ? (rdKey ? "30 s limit reached" : "10 s limit reached") : why == lk::TXW_NO_AUDIO ? "stopped: audio was interrupted" : "stopped by the C6", now);
  }
  return true;
}

static void rdPump(uint32_t now) {
  if (rdKey) {
    for (int k = 0; k < 40 && (int32_t)(now - rdNextMs) >= 0; k++) {
      int16_t s[lk::AUDIO_FRAME];
      if (!kyRadioPart(s, lk::AUDIO_FRAME)) { rdTxStop("", now); return; }      // (C6 kuyruktaki sesi çalıp bırakır)
      rdSendPart(s);
      rdNextMs += lk::AUDIO_FRAME_MS;
    }
    return;
  }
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
    if (screen != (rdKey ? SCR_RADIO_KEYER : SCR_RADIO)) rdTxStop("page closed", now);
    else if (hkState != HK_ONLINE) rdTxStop("link lost", now);
    else if (!rdKey && (!onKey || (int32_t)(now - touchHeldMs) > (int32_t)RD_HOLD_MS)) rdTxStop("", now);
    else if (!rdSeen && (int32_t)(now - rdStartMs) > (int32_t)RD_KEY_MS) rdTxStop("the C6 did not transmit", now);
    else if ((int32_t)(now - rdStartMs) > (int32_t)(rdKey ? lk::RADIO_KEYER_TOT_MS : lk::RADIO_TOT_MS) + 500) rdTxStop(rdKey ? "30 s limit reached" : "10 s limit reached", now);      // (asıl sınır C6'da)
    else rdPump(now);
  }
  if (!rdPage(screen)) {                                 // (5.66: LOG sayfasında dinleme sürer; 5.68: keyer ve kanal listesinde de)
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
  if (screen == SCR_RADIO && (int32_t)(now - rdDrawMs) >= (rdTxOn ? 200 : 500)) drawRadioBody();
}

// ---------- sayfa ----------
// 145.5 -> "145.500", 446.00625 -> "446.00625"; yazılmadıysa boş
static void rdFreqText(uint32_t hz, char* out, size_t cap) {
  out[0] = 0;
  if (hz == 0) return;
  snprintf(out, cap, "%lu.%05lu", (unsigned long)(hz / 1000000), (unsigned long)(hz % 1000000 / 10));
  size_t n = strlen(out);
  for (int i = 0; i < 2 && out[n - 1] == '0'; i++) out[--n] = 0;
}

// "CHANNEL 3  AMASYA R2  145.750"
static void rdChanText(int ch, char* out, size_t cap) {
  char f[16];
  rdFreqText(rdChans[ch - 1].hz, f, sizeof(f));
  const int n = snprintf(out, cap, tr("CHANNEL %u"), (unsigned)ch);
  if (n > 0 && (size_t)n < cap) snprintf(out + n, cap - n, "%s%s%s%s", rdChans[ch - 1].name[0] ? "  " : "", rdChans[ch - 1].name, f[0] ? "  " : "", f);
}

static uint8_t rdGateStep(uint8_t mv, bool up) {
  const int d = up ? (mv < 30 ? 2 : mv < 60 ? 5 : 10) : (mv <= 30 ? 2 : mv <= 60 ? 5 : 10);
  return (uint8_t)constrain((int)mv + (up ? d : -d), (int)HT_GATE_MV_MIN, (int)HT_GATE_MV_MAX);
}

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
  uiKutu(mx, RD_CH_Y, mw, RD_ROW_H, 0, greenDim);      // dokununca kanal listesi
  const RdChan& c = rdChans[rdCh - 1];
  char f[16];
  rdFreqText(c.hz, f, sizeof(f));
  snprintf(buf, sizeof(buf), tr("CHANNEL %u"), (unsigned)rdCh);
  lcd.setTextColor(rdChAck == rdCh ? greenBright : (uint16_t)TFT_YELLOW, TFT_BLACK);
  if (c.name[0] || f[0]) {                               // üstte ad (yoksa kanal), altta kanal ve frekans
    lcd.setTextSize(2);
    lcd.drawString(c.name[0] ? c.name : buf, 240, RD_CH_Y + 18);
    if (c.name[0] && f[0]) snprintf(buf, sizeof(buf), tr("CH %u"), (unsigned)rdCh);
    if (c.name[0] && f[0]) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "  %s", f);
    lcd.drawString(c.name[0] ? buf : f, 240, RD_CH_Y + 40);
  } else {
    lcd.setTextSize(3);
    if (lcd.textWidth(buf) > mw - 8) lcd.setTextSize(2);
    lcd.drawString(buf, 240, RD_CH_Y + 22);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(tr("tap for the channel list"), 240, RD_CH_Y + 46);
  }
  lcd.fillRect(mx, RD_LV_Y, mw, RD_ROW_H, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("MIC LEVEL %u"), (unsigned)rdLevel);
  lcd.setTextSize(2);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(buf, 240, RD_LV_Y + 18);
  const int bw = mw - 20, on = rdTxOn ? (int)((uint32_t)rdPeak * bw / 32768) : 0;
  rdPeak = 0;
  lcd.drawRect(mx + 9, RD_LV_Y + 38, bw + 2, 12, greenDim);
  if (on > 0) lcd.fillRect(mx + 10, RD_LV_Y + 39, on, 10, greenBright);
  // hoparlör eşiği: gelen sesin düzeyi, eşik (dik çizgi) ve hoparlörün durumu
  const bool lis = htDir == HT_LISTEN;
  if (lis) htLevelTake();
  const uint32_t mv = lis ? htShowMv : 0;
  lcd.fillRect(mx, RD_GT_Y, mw, RD_ROW_H, TFT_BLACK);
  snprintf(buf, sizeof(buf), tr("THRESHOLD %u mV"), (unsigned)htGateMv);
  lcd.setTextSize(2);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(buf, 240, RD_GT_Y + 12);
  if (lis) {
    snprintf(buf, sizeof(buf), tr("now %lu mV, speaker %s"), (unsigned long)mv, !htPlay ? tr("off (SOUND is 0)") : htGateOpen ? tr("on") : tr("muted"));
    lcd.setTextSize(1);
    lcd.drawString(buf, 240, RD_GT_Y + 30);
  }
  const int lv = (int)((mv > RD_BAR_MV ? RD_BAR_MV : mv) * bw / RD_BAR_MV), at = (int)(htGateMv * bw / RD_BAR_MV);
  lcd.drawRect(mx + 9, RD_GT_Y + 40, bw + 2, 12, greenDim);
  if (lv > 0) lcd.fillRect(mx + 10, RD_GT_Y + 41, lv, 10, htGateOpen ? greenBright : greenDim);
  lcd.fillRect(mx + 9 + at, RD_GT_Y + 38, 3, 16, TFT_YELLOW);
}

static void drawRadio() {
  uiTitle(tr("RADIO"));
  drawRadioBody();
  uiButton(RD_X, RD_CH_Y, RD_STEP_W, RD_ROW_H, "<", false);
  uiButton(RD_X + RD_W - RD_STEP_W, RD_CH_Y, RD_STEP_W, RD_ROW_H, ">", false);
  uiButton(RD_X, RD_LV_Y, RD_STEP_W, RD_ROW_H, "-", false);
  uiButton(RD_X + RD_W - RD_STEP_W, RD_LV_Y, RD_STEP_W, RD_ROW_H, "+", false);
  uiButton(RD_X, RD_GT_Y, RD_STEP_W, RD_ROW_H, "-", false);
  uiButton(RD_X + RD_W - RD_STEP_W, RD_GT_Y, RD_STEP_W, RD_ROW_H, "+", false);
  uiButton(RD_X, RD_PTT_Y, RD_W, RD_PTT_H, rdTxOn ? tr("RELEASE TO STOP") : rdTone ? tr("HOLD TO SEND THE TONE") : tr("HOLD TO TALK"), rdTxOn);
  uiButton(RDB_BACK_X, MB_Y, RDB_BACK_W, MB_H, tr("BACK"), false);
  uiButton(RDB_LIS_X, MB_Y, RDB_LIS_W, MB_H, tr("LISTEN"), rdListen);
  uiButton(RDB_TONE_X, MB_Y, RDB_TONE_W, MB_H, tr("TONE"), rdTone);
  uiButton(RDB_KEY_X, MB_Y, RDB_KEY_W, MB_H, tr("KEYER"), false);
  uiButton(RDB_LOG_X, MB_Y, RDB_LOG_W, MB_H, tr("LOG"), false);
}

static void radioTap(int x, int y) {
  const uint32_t now = millis();
  if (inRect(x, y, RD_X, RD_PTT_Y, RD_W, RD_PTT_H)) { rdTxStart(now); return; }
  if (rdTxOn) return;                                    // gönderirken öteki düğmeler çalışmaz
  rdNote[0] = 0;
  const bool left = x < RD_X + RD_STEP_W, right = x >= RD_X + RD_W - RD_STEP_W;
  if (inRect(x, y, RDB_BACK_X, MB_Y, RDB_BACK_W, MB_H)) {
    if (htDir != HT_IDLE) htStop("stopped");
    showScreen(SCR_HOME);
    return;
  }
  if (inRect(x, y, RD_X, RD_CH_Y, RD_W, RD_ROW_H) && (left || right)) {
    rdCh = (uint8_t)(left ? (rdCh == 1 ? lk::RADIO_CHANNELS : rdCh - 1) : (rdCh == lk::RADIO_CHANNELS ? 1 : rdCh + 1));
    rdDirty = true;
    rdChMs = now - 300;                                  // hemen iste
    drawRadioBody();
    return;
  }
  if (inRect(x, y, RD_X, RD_CH_Y, RD_W, RD_ROW_H)) {     // ortası: kanal listesi
    rdChPage = (rdCh - 1) / RDC_PER;
    showScreen(SCR_RADIO_CHANS);
    return;
  }
  if (inRect(x, y, RD_X, RD_GT_Y, RD_W, RD_ROW_H) && (left || right)) {
    htGateMv = rdGateStep(htGateMv, right);
    rdDirty = true;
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
  if (inRect(x, y, RDB_LIS_X, MB_Y, RDB_LIS_W, MB_H)) {
    rdListen = !rdListen;
    if (!rdListen && htDir != HT_IDLE) htStop("stopped");
    rdLisMs = now - 3000;
    drawRadio();
    return;
  }
  if (inRect(x, y, RDB_TONE_X, MB_Y, RDB_TONE_W, MB_H)) { rdTone = !rdTone; drawRadio(); return; }
  if (inRect(x, y, RDB_KEY_X, MB_Y, RDB_KEY_W, MB_H)) { showScreen(SCR_RADIO_KEYER); return; }
  if (inRect(x, y, RDB_LOG_X, MB_Y, RDB_LOG_W, MB_H)) rlOpen();
}

// ---------- kanal listesi ----------
static void drawRadioChans() {
  char s[24];
  const int pages = (lk::RADIO_CHANNELS + RDC_PER - 1) / RDC_PER;
  uiTitle(tr("RADIO CHANNELS"));
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("tap a channel to select it - EDIT: name and frequency"), 240, 54);
  for (int i = 0; i < RDC_PER; i++) {
    const int ch = rdChPage * RDC_PER + i + 1, y = RDC_Y0 + i * RDC_DY, my = y + RDC_H / 2, w = RD_W - RDC_ED_W - 6;
    if (ch > lk::RADIO_CHANNELS) break;
    const RdChan& c = rdChans[ch - 1];
    const bool on = ch == rdCh;
    const uint16_t col = on ? (uint16_t)TFT_YELLOW : c.name[0] || c.hz ? greenBright : greenDim;
    uiKutu(RD_X, y, w, RDC_H, 0, on ? (uint16_t)TFT_YELLOW : greenDim);
    lcd.setTextSize(2);
    lcd.setTextColor(col, TFT_BLACK);
    lcd.setTextDatum(middle_right);
    snprintf(s, sizeof(s), "%d", ch);
    lcd.drawString(s, RD_X + 36, my);
    rdFreqText(c.hz, s, sizeof(s));
    lcd.drawString(s, RD_X + w - 10, my);
    lcd.setTextDatum(middle_left);
    lcd.drawString(c.name[0] ? c.name : c.hz ? "" : "-", RD_X + 54, my);
    uiButton(RD_X + RD_W - RDC_ED_W, y, RDC_ED_W, RDC_H, tr("EDIT"), false);
  }
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(tr("the frequency is your note: it does not tune the radio"), 240, 393);
  uiButton(RDC_BACK_X, MB_Y, RDC_BTN_W, MB_H, tr("BACK"), false);
  uiButton(RDC_PREV_X, MB_Y, RDC_BTN_W, MB_H, "<", false);
  snprintf(s, sizeof(s), "%d/%d >", rdChPage + 1, pages);
  uiButton(RDC_NEXT_X, MB_Y, RDC_BTN_W, MB_H, s, false);
}

static void radioChansTap(int x, int y) {
  const int pages = (lk::RADIO_CHANNELS + RDC_PER - 1) / RDC_PER;
  if (inRect(x, y, RDC_BACK_X, MB_Y, RDC_BTN_W, MB_H)) { showScreen(SCR_RADIO); return; }
  const bool prev = inRect(x, y, RDC_PREV_X, MB_Y, RDC_BTN_W, MB_H), next = inRect(x, y, RDC_NEXT_X, MB_Y, RDC_BTN_W, MB_H);
  if (prev || next) {
    const int p = rdChPage + (next ? 1 : -1);
    if (p >= 0 && p < pages) { rdChPage = p; drawRadioChans(); }
    return;
  }
  if (x < RD_X || x >= RD_X + RD_W || y < RDC_Y0 || y >= RDC_Y0 + RDC_PER * RDC_DY) return;
  const int ch = rdChPage * RDC_PER + (y - RDC_Y0) / RDC_DY + 1;
  if (ch > lk::RADIO_CHANNELS) return;
  if (x >= RD_X + RD_W - RDC_ED_W) {                     // EDIT: önce ad, sonra frekans
    char t[32];
    rdChEdit = ch - 1;
    snprintf(t, sizeof(t), tr("CHANNEL %u NAME"), (unsigned)ch);
    openKeyboard(KB_RADIO_NAME, t, "e.g. AMASYA R2; empty = no name", rdChans[rdChEdit].name, RDC_NAME, 1);
    return;
  }
  if (ch != rdCh) {
    rdCh = (uint8_t)ch;
    rdDirty = true;
    rdChMs = millis() - 300;                             // hemen iste
  }
  rdNote[0] = 0;
  showScreen(SCR_RADIO);
}

static void radioKeyboardDone(bool ok) {
  RdChan& c = rdChans[rdChEdit];
  if (kbPurpose == KB_RADIO_NAME && ok) {
    char t[32], f[16];
    if (strcmp(c.name, kbText) != 0) { snprintf(c.name, sizeof(c.name), "%.*s", RDC_NAME, kbText); rdChansDirty = true; }
    snprintf(t, sizeof(t), tr("CHANNEL %u FREQUENCY (MHz)"), (unsigned)(rdChEdit + 1));
    rdFreqText(c.hz, f, sizeof(f));
    openKeyboard(KB_RADIO_FREQ, t, "e.g. 145.500 or 439.2875; empty = none", f, 10, 2);
    return;
  }
  if (kbPurpose == KB_RADIO_FREQ && ok) {
    double mhz = 0;
    if (kbText[0] && !calcParse(kbText, 0.1, 3000.0, mhz)) { kbShowError("INVALID: 0.1 .. 3000 MHz"); return; }
    const uint32_t hz = (uint32_t)(mhz * 1e5 + 0.5) * 10;      // 10 Hz'e yuvarla
    if (hz != c.hz) { c.hz = hz; rdChansDirty = true; }
  }
  if (rdChansDirty) { rdDirty = true; rdSave(); }
  showScreen(SCR_RADIO_CHANS);
}
