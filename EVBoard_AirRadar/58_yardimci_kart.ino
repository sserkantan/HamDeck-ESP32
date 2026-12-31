// =====================================================================================================
// MODÜL: Yardımcı kart (ESP32-C6) bağlantısı, S3 tarafı                                   sürüm 5.53
// Tasarım ve mesajlar: ortak kod src/link_proto.h (C6 yazılımıyla birebir aynı
// dosya). C6 yazılımı depoda HamDeckC6/ klasöründedir.
//
// 5.53: bağlantıyı kurar ve izler: tanışma (C6'nın yazılım ve protokol sürümü, takılı modüller), saniyede bir
// nabız, C6'nın günlük satırlarının seri porta aktarılması. Modül yok; GPS, telsiz ve ölçüm sonraki sürümlerde.
// 5.55: GPS C6'DA. Alıcı C6'nın IO10 ucuna bağlanır; C6 hızı bulur ve sağlama toplamı tutan NMEA cümlelerini
// akıtır (modül 2, mesaj 0x20), 50_gps.ino'daki çözücü onları S3'e doğrudan bağlı alıcıdan gelmiş gibi işler.
// 5.54: C6'NIN BU HATTAN GÜNCELLENMESİ (protokol bölüm 8.1). C6 yazılımı bu yazılımın içine gömülüdür
// (src/c6_fw.h; scripts/c6_embed.py üretir). C6'daki sürüm gömülü olandan farklıysa sayfada UPDATE C6 düğmesi
// parlar; kullanıcı onaylayınca yazılım 1024 baytlık parçalarla gider, C6 SHA-256 özetini doğrular ve yeni
// yazılımla yeniden başlar. Her istek yanıtını bekler; yanıt gelmezse AYNI SIRA ile yinelenir (C6 işi iki kez
// yapmaz). KENDİLİĞİNDEN BAŞLAMAZ: ekrandan onay ister (Web OTA ile aynı kural).
//
// Uçlar (kartın Espressif belgesindeki uç dağılımına göre boşta kalan tek çift; USB veri uçlarıdır):
//   S3 GPIO19 (RX) <- C6 GPIO22 (TX)        S3 GPIO20 (TX) -> C6 GPIO23 (RX)        GND -- GND
// GPIO19 aynı zamanda GPS girişidir: BAĞLANTI AÇIKKEN S3'TEKİ GPS GİRİŞİ KAPANIR (GPS C6'ya taşınacak).
// Ayar varsayılan olarak KAPALIDIR; kapalıyken hiçbir uç ve hiçbir davranış değişmez.
//
// Dışarıdan çağrılanlar: hkEnabled (50_gps.ino), hkService (ana döngü), drawHelper / helperTap (SCR_HELPER),
// hkTileHint (78_kutu_menuler.ino), memInit_58_yardimci_kart (setup).
// =====================================================================================================

const int      PIN_LINK_RX = 19, PIN_LINK_TX = 20;
const uint32_t HK_HELLO_MS = 2000, HK_PULSE_MS = 1000, HK_LOST_MS = 3500;
const int      HKB_BACK_X = 8, HKB_BACK_W = 68, HKB_UPD_X = 80, HKB_UPD_W = 128, HKB_TEST_X = 212, HKB_TEST_W = 150, HKB_ONOFF_X = 366, HKB_ONOFF_W = 106, HKB_OUT_X = 16, HKB_OUT_Y = 346, HKB_OUT_W = 448, HKB_OUT_H = 50;    // (5.57: TEST; 5.66: RADIO ana menüde)
enum { HK_OFF = 0, HK_SEARCH, HK_ONLINE, HK_MISMATCH };
// güncelleme durumu
enum { HU_IDLE = 0, HU_BEGIN, HU_DATA, HU_END, HU_REBOOT, HU_DONE, HU_FAIL };
const uint32_t HU_DATA_MS = 500, HU_BEGIN_MS = 4000, HU_END_MS = 6000, HU_REBOOT_MS = 30000, HU_ASK_MS = 6000;
const int      HU_TRIES = 6;

// Gömülü C6 yazılımı (src/c6_fw.h). Göstericiler değişken: testler buraya kendi sahte dosyalarını koyar.
static const uint8_t* hkFwData = C6FW_DATA;
static uint32_t       hkFwSize = C6FW_SIZE;
static const char*    hkFwVer = C6FW_VERSION;
static const uint8_t* hkFwSha = C6FW_SHA256;
static uint8_t  hkUpd = HU_IDLE, hkUpdSeq = 0;
static int      hkUpdTries = 0, hkUpdPct = -1;
static uint32_t hkUpdOff = 0, hkUpdChunk = 0, hkUpdSentMs = 0, hkUpdStartMs = 0, hkUpdAskMs = 0, hkUpdRepeats = 0, hkFeatures = 0;
static char     hkUpdMsg[56] = "";
static uint32_t hkGpsBaud = 0, hkGpsGood = 0, hkGpsBad = 0, hkGpsMs = 0, hkGpsLines = 0;     // C6'daki GPS girişinin durumu (DURUM olayı)
static bool     hkGpsLocked = false;
static uint8_t* hkUpdBuf = nullptr;                      // PSRAM: VERİ isteğinin yükü (konum + parça)

static bool     hkOn = false, hkLoaded = false, hkOpenNow = false;
static uint8_t  hkState = HK_OFF, hkSeq = 0, hkHelloSeq = 0, hkPeerProto = 0, hkPtt = 0;
static uint8_t* hkWire = nullptr;                        // PSRAM (memInit): gelen kodlanmış baytlar
const int HK_RX_CHUNK = 512;
static uint8_t* hkRxChunk = nullptr;                 // hkRxPump'ın toplu okuma tamponu (PSRAM)
static uint8_t* hkRaw = nullptr;                         // PSRAM: çözülmüş çerçeve
static uint8_t* hkTxRaw = nullptr;                       // PSRAM: giden ham çerçeve
static uint8_t* hkTxWire = nullptr;                      // PSRAM: giden kodlanmış çerçeve
const size_t    HK_TX_RAW = lk::MAX_RAW, HK_TX_WIRE = lk::MAX_WIRE;      // (5.54: güncelleme parçaları 1 KB)
static lk::Deframer hkRx;
static char     hkFw[24] = "", hkBoard[28] = "", hkLog[64] = "";
static uint16_t hkModules = 0, hkErrFlags = 0;
static volatile uint32_t hkLastRxMs = 0;                 // (5.59: okuma görevi de yazar)
static uint32_t hkHelloMs = 0, hkPulseMs = 0, hkOnlineMs = 0, hkDrawMs = 0;

// ---------- 5.59: bağlantı ana döngüden AYRI bir görevde okunur ----------
// Neden: kartta ölçüldü (5.57 / 5.58): ana döngü 180 ms'ye kadar meşgul kalabiliyor (sayfa çizimi, dosya kaydı);
// o sürede seri tampon okunmuyor, ses parçaları geç geliyor (kesinti) ya da tampon taşıp kayboluyor.
// Okuma görevi (çekirdek 1, öncelik 3) milisaniyede bir tamponu boşaltır ve çerçeveleri ayırır:
//   - ses akışı parçaları (telsiz modülü, TÜR 4) doğrudan görevde işlenir: ölçülür ve hoparlör kuyruğuna konur;
//   - öteki her çerçeve tek üreticili / tek tüketicili bir kuyruğa konur, ana döngü (hkService) işler.
// Böylece ekrana ve ayarlara dokunan kodun tamamı ana döngüde kalır. Simülatörde görev yoktur
// (HAMDECK_NO_RX_TASK): okuma hkService içinden yapılır, kuyruk yolu aynıdır.
const uint8_t HK_RX_FIFO_FULL = 16;
const int HK_OVF_LOG = 24;
static uint32_t hkOvfLog[HK_OVF_LOG];
static volatile int hkOvfLogN = 0;
const int HKQ_N = 16, HKQ_PAY = (int)lk::MAX_PAYLOAD;   // (her protokol çerçevesi sığar; 16 x 1,1 kB PSRAM'de)
struct HkSlot { uint8_t type, module, msg, seq; uint16_t len; uint8_t payload[HKQ_PAY]; };
static HkSlot*  hkQ = nullptr;                           // PSRAM (memInit)
static volatile uint32_t hkQHead = 0, hkQTail = 0, hkQDropped = 0, hkUartFifoOvf = 0, hkUartBufFull = 0, hkUartOther = 0;
static volatile bool hkRxRun = false, hkRxIdle = true, hkRxOpenReq = false;
static volatile int  hkRxCore = -1;                     // seri kesmenin kurulduğu çekirdek (-1: ana döngü açtı)
static TaskHandle_t hkRxTaskHandle = nullptr;
static uint32_t hkUptimeS = 0, hkFreeHeap = 0, hkTxFrames = 0, hkPongs = 0, hkLost = 0, hkEvents = 0;

static bool hkDac = false;                               // telsize giden ses C6'da PCM5102'den mi çıksın (NVS: c6dac; kapalı: GPIO18)

static bool hkEnabled() {
  return hkOn;
}

static void hkLoad() {
  Preferences prefs;
  prefs.begin("airradar", true);
  hkOn = prefs.getUChar("c6on", 0) != 0;
  hkDac = prefs.getUChar("c6dac", 0) != 0;
  prefs.end();
  hkLoaded = true;
}

static void hkSend(uint8_t type, uint8_t module, uint8_t msg, uint8_t seq, const uint8_t* payload, size_t plen) {
  if (!hkOpenNow || hkTxRaw == nullptr || hkTxWire == nullptr) return;
  const size_t n = lk::frameBuild(type, module, msg, seq, payload, plen, hkTxRaw, HK_TX_RAW, hkTxWire, HK_TX_WIRE);
  if (n == 0) return;
  Serial2.write(hkTxWire, n);
  hkTxFrames++;
}

// Seri tampondaki her şeyi okur, çerçevelere ayırır. Görevden (kartta) ya da hkService'ten (simülatörde) çağrılır.
static void hkRxPump(uint32_t now) {
  // 5.59.6: baytlar TOPLU okunur. Tek tek okumada her bayt için seri sürücünün kilidi ve halka tamponu çağrısı
  // gidiyordu; saniyede 35 000 bayt ses akarken okuma görevi çekirdeğini dolduruyor, altındaki ses görevi I2S'e
  // zamanında yazamıyor ve hoparlörde 50-240 ms'lik sessizlikler oluyordu (kartta ölçüldü, 5.59.5: W ve R takılıyor,
  // 22 öncelikli zamanlayıcı ve ana döngü takılmıyor).
  uint8_t* const chunk = hkRxChunk;                      // 5.60.1: PSRAM'de (memInit_58_yardimci_kart); eskiden iç RAM'de 512 bayt
  if (chunk == nullptr) return;
  for (int total = 0; total < 8192;) {
    const int have = Serial2.available();
    if (have <= 0) break;
    const size_t got = Serial2.read(chunk, (size_t)have < (size_t)HK_RX_CHUNK ? (size_t)have : (size_t)HK_RX_CHUNK);
    if (got == 0) break;
    total += (int)got;
    if (total > (int)got) now = millis();                // sonraki öbekler: damga taze olsun
    for (size_t ci = 0; ci < got; ci++) {
      if (!hkRx.feed(chunk[ci])) continue;
      const lk::Frame& f = hkRx.frame;
      hkLastRxMs = now ? now : 1;
      if (f.module == lk::M_RADIO && f.type == lk::T_STREAM) { htHandle(f, now); continue; }      // ses: burada, gecikmeden
      const uint32_t head = hkQHead;
      if (f.len > (size_t)HKQ_PAY || head - hkQTail >= (uint32_t)HKQ_N || hkQ == nullptr) { hkQDropped = hkQDropped + 1; continue; }
      HkSlot& s = hkQ[head % HKQ_N];
      s.type = f.type; s.module = f.module; s.msg = f.msg; s.seq = f.seq;
      s.len = (uint16_t)f.len;
      if (f.len) memcpy(s.payload, f.payload, f.len);
      hkQHead = head + 1;                                  // (yazma bitince yayımla: tüketici yarım kaydı görmez)
    }
  }
}

static void hkRxTask(void*) {
  for (;;) {
    if (hkRxOpenReq) {
      hkPortBegin();
      hkRxCore = (int)xPortGetCoreID();
      hkRxOpenReq = false;
    }
    if (hkRxRun) {
      hkRxIdle = false;
      hkRxPump(millis());
    } else hkRxIdle = true;
    vTaskDelay(1);
  }
}

static void hkUartError(hardwareSerial_error_t e) {
  if (e == UART_FIFO_OVF_ERROR && hkOvfLogN < HK_OVF_LOG) { hkOvfLog[hkOvfLogN] = millis(); hkOvfLogN = hkOvfLogN + 1; }   // taşmaların zamanı: düzenliyse nedeni ele verir (5.59.2'de ekran çizimi böyle bulundu)
  if (e == UART_FIFO_OVF_ERROR) hkUartFifoOvf = hkUartFifoOvf + 1;            // donanım tamponu (128 bayt) taştı: kesme gecikti
  else if (e == UART_BUFFER_FULL_ERROR) hkUartBufFull = hkUartBufFull + 1;    // sürücü tamponu doldu: okuyan gecikti
  else if (e != UART_NO_ERROR) hkUartOther = hkUartOther + 1;
}

// Seri portu açar. Kesme, bu işlevi ÇAĞIRAN çekirdeğe kurulur (hkOpen'daki açıklamaya bakın).
static void hkPortBegin() {
  Serial2.onReceiveError(hkUartError);
  Serial2.setRxBufferSize(4096);
  // 5.59.1: çekirdek, 57600 baud üstünde alım kesmesini donanım tamponu 128 bayttan 120'sine dolunca ister; geriye
  // 8 bayt = 921600 baud'da 87 mikrosaniye kalır. Eşik 16: gecikmeye 112 bayt = 1,2 ms pay kalır. end() eşiği
  // sıfırladığı için her açılışta, begin'den ÖNCE verilir.
  Serial2.setRxFIFOFull(HK_RX_FIFO_FULL);
  Serial2.begin(lk::BAUD, SERIAL_8N1, PIN_LINK_RX, PIN_LINK_TX);
}

static void hkOpen() {
  if (hkOpenNow) return;
  gpsEnd();                                              // GPIO19 artık bağlantının (50_gps.ino)
  hkRx.begin(hkWire, hkRaw);
  hkQHead = hkQTail = 0;
  hkOpenNow = true;
  hkState = HK_SEARCH;
  hkHelloMs = 0;
  hkFw[0] = hkBoard[0] = hkLog[0] = 0;
  // 5.59.3: seri kesme ÇEKİRDEK 0'da. Kartta ölçüldü (5.59.2): donanım taşmaları, ekran her çizildiğinde ~100 ms'lik
  // kümeler halinde geliyor. Neden (LovyanGFX kaynağı, Panel_FrameBufferBase.inl): her çizimden sonra PSRAM'deki
  // çerçeve belleği için esp_cache_msync çağrılır; bu, çizen çekirdekte kesmeleri milisaniyelerce kapatır. Çizim
  // hep ana döngüde = çekirdek 1. Seri sürücüyü çekirdek 0'daki okuma görevi kurarsa kesmesi de orada çalışır ve
  // ekran çizimi onu geciktiremez.
  hkRxCore = -1;
#ifndef HAMDECK_NO_RX_TASK
  if (hkRxTaskHandle == nullptr && xTaskCreatePinnedToCore(hkRxTask, "hklink", 4096, nullptr, 3, &hkRxTaskHandle, 0) != pdPASS) {
    hkRxTaskHandle = nullptr;
    Serial.println("Yardimci kart: okuma gorevi baslatilamadi; okuma ana dongude kalacak");
  }
  if (hkRxTaskHandle != nullptr) {
    hkRxOpenReq = true;
    for (int i = 0; i < 500 && hkRxOpenReq; i++) delay(1);
    if (hkRxOpenReq) { hkRxOpenReq = false; Serial.println("Yardimci kart: okuma gorevi portu acamadi; port ana dongude aciliyor"); }
  }
#endif
  if (hkRxCore < 0) hkPortBegin();                       // görev yok (simülatör) ya da yanıt vermedi
  hkRxRun = true;
  Serial.printf("Yardimci kart: baglanti acildi (IO%d RX, IO%d TX, %lu baud, alim esigi %d bayt, seri kesme cekirdek %d, yazilim " FW_VERSION "); S3'teki GPS girisi kapali\n", PIN_LINK_RX, PIN_LINK_TX, (unsigned long)lk::BAUD, (int)HK_RX_FIFO_FULL, hkRxCore < 0 ? 1 : (int)hkRxCore);
}

static void hkClose() {
  if (!hkOpenNow) return;
  hkRxRun = false;                                       // okuma görevi portu bıraksın, sonra kapat
  for (int i = 0; i < 100 && hkRxTaskHandle != nullptr && !hkRxIdle; i++) delay(1);
  Serial2.end();
  hkOpenNow = false;
  hkState = HK_OFF;
  if (hkUpd >= HU_BEGIN && hkUpd <= HU_REBOOT) hkUpdFail("link turned off");
  Serial.println("Yardimci kart: baglanti kapatildi");
  if (gpsOn) gpsOpen();                                  // GPS alıcısı açıksa girişini geri ver
}

static void hkSetOn(bool on) {
  hkOn = on;
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("c6on", on ? 1 : 0);
  prefs.end();
  if (on) hkOpen(); else hkClose();
}

static void hkSetDac(bool on) {
  hkDac = on;
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("c6dac", on ? 1 : 0);
  prefs.end();
}

// ---------- C6'nın güncellenmesi ----------
static bool hkFwPresent() {
  return hkFwData != nullptr && hkFwSize >= 1024 && hkFwVer != nullptr && hkFwVer[0] != 0;
}

// Gömülü sürüm C6'dakinden farklı mı? (S3 yazılımı ölçüdür: "eski / yeni" diye bakılmaz, "aynı değil" yeter)
static bool hkFwDiffers() {
  return hkFwPresent() && hkState == HK_ONLINE && strcmp(hkFw, hkFwVer) != 0;
}

static bool hkUpdBusy() {
  return hkUpd >= HU_BEGIN && hkUpd <= HU_REBOOT;
}

static void hkUpdFail(const char* why) {
  why = tr(why);   // v5.60: language
  hkUpd = HU_FAIL;
  snprintf(hkUpdMsg, sizeof(hkUpdMsg), "%s", why);
  Serial.printf("Yardimci kart: C6 guncellemesi BASARISIZ (%s), %lu / %lu bayt gitmisti; C6'da eski yazilim yerinde\n", why, (unsigned long)hkUpdOff, (unsigned long)hkFwSize);
  if (screen == SCR_HELPER) drawHelper();
}

static const char* hkUpdWhy(uint32_t st) {
  switch (st) {
    case lk::U_BAD_SIZE:   return tr("C6 refused the size");
    case lk::U_NO_SPACE:   return tr("C6 has no room for it");
    case lk::U_STATE:      return tr("C6 was not expecting data");
    case lk::U_WRITE:      return tr("C6 could not write to its flash");
    case lk::U_INCOMPLETE: return tr("C6 did not get all of it");
    case lk::U_SHA:        return tr("checksum wrong at the C6");
    case lk::U_FINISH:     return tr("C6 could not switch to it");
    case lk::U_TIMEOUT:    return tr("C6 gave up waiting");
    default:               return tr("C6 reported an error");
  }
}

// Geçerli adımın isteğini yollar. fresh: yeni istek (yeni SIRA); değilse aynı SIRA ile yineleme.
static void hkUpdSend(uint32_t now, bool fresh) {
  if (fresh) { hkUpdSeq = ++hkSeq; hkUpdTries = 0; } else hkUpdRepeats++;
  hkUpdSentMs = now ? now : 1;
  hkPulseMs = now;                                       // güncelleme sürerken ayrı nabız isteği gitmez
  if (hkUpd == HU_BEGIN) {
    uint8_t p[80];
    lk::Writer w(p, sizeof(p));
    w.u32(lk::UPD_SIZE, hkFwSize);
    w.put(lk::UPD_SHA, hkFwSha, 32);
    w.str(lk::UPD_VERSION, hkFwVer);
    hkSend(lk::T_REQUEST, lk::M_SYSTEM, lk::SYS_UPDATE_BEGIN, hkUpdSeq, p, w.len);
  } else if (hkUpd == HU_DATA && hkUpdBuf != nullptr) {
    uint32_t n = hkFwSize - hkUpdOff;
    if (n > hkUpdChunk) n = hkUpdChunk;
    hkUpdBuf[0] = (uint8_t)hkUpdOff; hkUpdBuf[1] = (uint8_t)(hkUpdOff >> 8); hkUpdBuf[2] = (uint8_t)(hkUpdOff >> 16); hkUpdBuf[3] = (uint8_t)(hkUpdOff >> 24);
    memcpy_P(hkUpdBuf + 4, hkFwData + hkUpdOff, n);
    hkSend(lk::T_REQUEST, lk::M_SYSTEM, lk::SYS_UPDATE_DATA, hkUpdSeq, hkUpdBuf, 4 + n);
  } else if (hkUpd == HU_END) {
    hkSend(lk::T_REQUEST, lk::M_SYSTEM, lk::SYS_UPDATE_END, hkUpdSeq, nullptr, 0);
  }
}

static void hkUpdStart(uint32_t now) {
  if (hkUpdBusy()) return;
  if (!hkFwPresent() || hkState != HK_ONLINE || hkUpdBuf == nullptr) return;
  if (!(hkFeatures & lk::FEAT_UPDATE)) { hkUpdFail("this C6 firmware cannot update over the link"); return; }
  hkUpd = HU_BEGIN;
  hkUpdOff = 0;
  hkUpdChunk = lk::UPD_CHUNK_MAX;
  hkUpdStartMs = now;
  hkUpdPct = -1;
  hkUpdRepeats = 0;
  hkUpdMsg[0] = 0;
  Serial.printf("Yardimci kart: C6 guncellemesi basladi: %s -> %s, %lu bayt\n", hkFw, hkFwVer, (unsigned long)hkFwSize);
  hkUpdSend(now, true);
}

// C6 yeniden başlayıp tanıştı: hangi sürümle geldi?
static void hkUpdAfterHello(uint32_t now) {
  if (hkUpd != HU_REBOOT && hkUpd != HU_END) return;    // (HU_END: BİTİR'in yanıtı kayboldu ama C6 yeniden başlayıp tanıştı)
  if (!strcmp(hkFw, hkFwVer)) {
    hkUpd = HU_DONE;
    snprintf(hkUpdMsg, sizeof(hkUpdMsg), tr("C6 now runs %s"), hkFw);
    Serial.printf("Yardimci kart: C6 guncellendi, yeni yazilim %s (%lu ms, %lu yineleme)\n", hkFw, (unsigned long)(now - hkUpdStartMs), (unsigned long)hkUpdRepeats);
    if (screen == SCR_HELPER) drawHelper();
  } else {
    char why[56];
    snprintf(why, sizeof(why), tr("C6 came back with %s"), hkFw);
    hkUpdFail(why);
  }
}

// Güncelleme isteklerine gelen yanıt / ret. true: çerçeve güncellemeye aitti.
static bool hkUpdHandle(const lk::Frame& f, uint32_t now) {
  if (!hkUpdBusy() || hkUpd == HU_REBOOT || f.seq != hkUpdSeq) return false;
  const uint8_t want = hkUpd == HU_BEGIN ? lk::SYS_UPDATE_BEGIN : hkUpd == HU_DATA ? lk::SYS_UPDATE_DATA : lk::SYS_UPDATE_END;
  if (f.msg != want) return false;
  if (f.type == lk::T_REJECT) { hkUpdFail("this C6 firmware cannot update over the link"); return true; }
  if (f.type != lk::T_RESPONSE) return false;
  uint32_t st = 255, v = 0;
  lk::tlvU32(f.payload, f.len, lk::UPD_STATUS, &st);
  if (hkUpd == HU_END && st == lk::U_STATE) {            // BİTİR yinelendi, C6 çoktan yeniden başlamış: sürümüne bakılacak
    hkUpd = HU_REBOOT; hkUpdSentMs = now; hkState = HK_SEARCH; hkHelloMs = now ? now : 1;
    return true;
  }
  if (st != lk::U_OK) { hkUpdFail(hkUpdWhy(st)); return true; }
  if (hkUpd == HU_BEGIN) {
    if (lk::tlvU32(f.payload, f.len, lk::UPD_CHUNK, &v) && v >= 64 && v < hkUpdChunk) hkUpdChunk = v;
    hkUpd = HU_DATA;
    hkUpdOff = 0;
    hkUpdSend(now, true);
  } else if (hkUpd == HU_DATA) {
    if (!lk::tlvU32(f.payload, f.len, lk::UPD_NEXT, &v) || v > hkFwSize) { hkUpdFail("C6 answered with a wrong position"); return true; }
    hkUpdOff = v;                                        // C6'nın beklediği konum: ileri de olabilir, geri de
    const int pct = (int)((uint64_t)hkUpdOff * 100 / hkFwSize);
    if (pct / 25 != hkUpdPct / 25 || hkUpdPct < 0) Serial.printf("Yardimci kart: C6 guncellemesi %%%d (%lu / %lu bayt)\n", pct, (unsigned long)hkUpdOff, (unsigned long)hkFwSize);
    hkUpdPct = pct;
    if (hkUpdOff >= hkFwSize) hkUpd = HU_END;
    hkUpdSend(now, true);
  } else {                                               // BİTİR kabul edildi: C6 yeni yazılımla açılacak
    hkUpd = HU_REBOOT;
    hkUpdSentMs = now;
    hkState = HK_SEARCH;                                 // yeniden tanış: sürüm oradan okunur
    hkHelloMs = now ? now : 1;
    Serial.println("Yardimci kart: C6 yazilimi yazdi ve ozeti dogruladi; yeniden baslamasi bekleniyor");
    if (screen == SCR_HELPER) drawHelper();
  }
  return true;
}

// Ana döngüden: yanıt gelmediyse aynı isteği yinele, süre dolduysa bırak
static void hkUpdService(uint32_t now) {
  if (!hkUpdBusy()) return;
  if (hkUpd == HU_REBOOT) {
    if ((int32_t)(now - hkUpdSentMs) > (int32_t)HU_REBOOT_MS) hkUpdFail("C6 did not come back");
    return;
  }
  if (hkState != HK_ONLINE) {
    if (hkUpd == HU_END) { hkUpd = HU_REBOOT; hkUpdSentMs = now; return; }     // BİTİR gitti, C6 yeniden başlıyor olabilir: sürümünü bekle
    hkUpdFail("link lost");
    return;
  }
  const uint32_t tmo = hkUpd == HU_BEGIN ? HU_BEGIN_MS : hkUpd == HU_END ? HU_END_MS : HU_DATA_MS;
  if ((int32_t)(now - hkUpdSentMs) < (int32_t)tmo) return;
  if (++hkUpdTries > HU_TRIES) {
    if (hkUpd == HU_END) { hkUpd = HU_REBOOT; hkUpdSentMs = now; hkState = HK_SEARCH; hkHelloMs = now ? now : 1; return; }     // yanıt kayboldu ama C6 yeniden başlamış olabilir
    hkUpdFail("no answer from the C6");
    return;
  }
  hkUpdSend(now, false);
}

// ---------- GPS (5.55): alıcı C6'da; cümleler buraya akar, 50_gps.ino çözer ----------
static uint32_t hkGpsBaudNow() {
  return (hkState == HK_ONLINE && hkGpsMs != 0 && (int32_t)(millis() - hkGpsMs) < 6000) ? hkGpsBaud : 0;
}

static bool hkGpsLockedNow() {
  return hkGpsBaudNow() != 0 && hkGpsLocked;
}

static void hkGpsHandle(const lk::Frame& f, uint32_t now) {
  if (f.type == lk::T_STREAM && f.msg == lk::GPS_NMEA) {
    char line[100];
    hkGpsLines++;
    if (lk::tlvStr(f.payload, f.len, lk::GPSN_TEXT, line, sizeof(line))) gpsFeedC6(line, now);
    return;
  }
  if (f.type == lk::T_EVENT && f.msg == lk::GPS_STATUS) {
    uint32_t v = 0;
    if (lk::tlvU32(f.payload, f.len, lk::GPSS_BAUD, &v)) hkGpsBaud = v;
    if (lk::tlvU32(f.payload, f.len, lk::GPSS_LOCKED, &v)) hkGpsLocked = v != 0;
    if (lk::tlvU32(f.payload, f.len, lk::GPSS_GOOD, &v)) hkGpsGood = v;
    if (lk::tlvU32(f.payload, f.len, lk::GPSS_BAD, &v)) hkGpsBad = v;
    hkGpsMs = now ? now : 1;
  }
}

static void hkHandle(const lk::Frame& f, uint32_t now) {
  hkLastRxMs = now ? now : 1;
  if (f.module == lk::M_GPS) { hkGpsHandle(f, now); return; }
  if (f.module == lk::M_RADIO) { if (!rdHandle(f, now)) htHandle(f, now); return; }      // ses akışı ve sınaması (58_yardimci_ses.ino)
  if (f.module != lk::M_SYSTEM) return;                  // (öteki modüller sonraki sürümlerde)
  if (hkUpdHandle(f, now)) return;
  if (f.type == lk::T_RESPONSE && f.msg == lk::SYS_HELLO && f.seq == hkHelloSeq) {
    uint32_t proto = 0, mods = 0, feat = 0;
    lk::tlvU32(f.payload, f.len, lk::HELLO_PROTO, &proto);
    lk::tlvU32(f.payload, f.len, lk::HELLO_FEATURES, &feat);
    hkFeatures = feat;
    lk::tlvU32(f.payload, f.len, lk::HELLO_MODULES, &mods);
    if (!lk::tlvStr(f.payload, f.len, lk::HELLO_FW, hkFw, sizeof(hkFw))) snprintf(hkFw, sizeof(hkFw), "?");
    if (!lk::tlvStr(f.payload, f.len, lk::HELLO_BOARD, hkBoard, sizeof(hkBoard))) snprintf(hkBoard, sizeof(hkBoard), "?");
    hkPeerProto = (uint8_t)proto;
    hkModules = (uint16_t)mods;
    if (proto != lk::PROTO_VERSION) { hkState = HK_MISMATCH; return; }
    if (hkState != HK_ONLINE) {
      hkState = HK_ONLINE;
      hkOnlineMs = now;
      hkPulseMs = now;
      Serial.printf("Yardimci kart: bagli, %s, yazilim %s, protokol %u, moduller 0x%04X\n", hkBoard, hkFw, (unsigned)proto, (unsigned)hkModules);
      if (hkUpd == HU_REBOOT || hkUpd == HU_END) hkUpdAfterHello(now);
      else if (hkFwDiffers()) Serial.printf("Yardimci kart: C6'da %s var, bu yazilimin icinde %s: SETTINGS > C6 BOARD > UPDATE C6\n", hkFw, hkFwVer);
      if (screen == SCR_HELPER) drawHelper();
    }
    return;
  }
  if (f.type == lk::T_REJECT && f.msg == lk::SYS_HELLO && f.seq == hkHelloSeq) {
    uint32_t reason = 0, proto = 0;
    lk::tlvU32(f.payload, f.len, lk::REJ_REASON, &reason);
    lk::tlvU32(f.payload, f.len, lk::REJ_PROTO, &proto);
    if (reason == lk::R_VERSION && hkState != HK_MISMATCH) {
      hkState = HK_MISMATCH;
      hkPeerProto = (uint8_t)proto;
      Serial.printf("Yardimci kart: protokol uyusmuyor (bizde %u, C6'da %u): C6 yazilimi guncellenmeli\n", (unsigned)lk::PROTO_VERSION, (unsigned)proto);
      if (screen == SCR_HELPER) drawHelper();
    }
    return;
  }
  if (f.type == lk::T_RESPONSE && f.msg == lk::SYS_PULSE) { hkPongs++; return; }
  if (f.type == lk::T_EVENT && f.msg == lk::SYS_PULSE) {
    uint32_t up = 0, v = 0;
    hkEvents++;
    if (lk::tlvU32(f.payload, f.len, lk::PULSE_UPTIME_S, &up)) {
      if (hkState == HK_ONLINE && up + 2 < hkUptimeS) {  // C6 yeniden başlamış: yeniden tanış (sürümü değişmiş olabilir)
        hkState = HK_SEARCH;
        hkHelloMs = 0;
        Serial.println("Yardimci kart: C6 yeniden basladi, yeniden tanisiliyor");
      }
      hkUptimeS = up;
    }
    if (lk::tlvU32(f.payload, f.len, lk::PULSE_FREE_HEAP, &v)) hkFreeHeap = v;
    if (lk::tlvU32(f.payload, f.len, lk::PULSE_PTT, &v)) hkPtt = (uint8_t)v;
    if (lk::tlvU32(f.payload, f.len, lk::PULSE_ERRORS, &v)) hkErrFlags = (uint16_t)v;
    return;
  }
  if (f.type == lk::T_EVENT && f.msg == lk::SYS_LOG) {
    if (lk::tlvStr(f.payload, f.len, lk::LOG_TEXT, hkLog, sizeof(hkLog))) Serial.printf("C6: %s\n", hkLog);
    return;
  }
}

// Ana döngüden. Damgalar "now"dan yazılır, farklar işaretli hesaplanır (5.52.1 kuralı).
static void hkService(uint32_t now) {
  if (!hkLoaded) {
    hkLoad();
    if (hkOn) hkOpen();
  }
  if (!hkOpenNow) return;
  if (hkRxTaskHandle == nullptr) hkRxPump(now);          // görev yoksa (simülatör ya da başlatılamadıysa) okuma burada
  for (int k = 0; k < HKQ_N && hkQTail != hkQHead; k++) {  // görevin ayırdığı çerçeveler: ekrana dokunan her şey bu döngüde
    const HkSlot& s = hkQ[hkQTail % HKQ_N];
    lk::Frame f;
    f.type = s.type; f.module = s.module; f.msg = s.msg; f.seq = s.seq;
    f.payload = s.payload;
    f.len = s.len;
    hkHandle(f, now);
    hkQTail = hkQTail + 1;
  }
  if (hkState == HK_ONLINE && (int32_t)(now - hkLastRxMs) > (int32_t)HK_LOST_MS) {
    hkState = HK_SEARCH;
    hkHelloMs = 0;
    hkLost++;
    Serial.println("Yardimci kart: baglanti koptu (C6'dan ses yok)");
    if (screen == SCR_HELPER) drawHelper();
  }
  if (hkState != HK_ONLINE && (hkHelloMs == 0 || (int32_t)(now - hkHelloMs) >= (int32_t)HK_HELLO_MS)) {     // tanışma: yanıt gelene dek 2 saniyede bir
    hkHelloMs = now ? now : 1;
    uint8_t p[4];
    lk::Writer w(p, sizeof(p));
    w.u8(lk::HELLO_PROTO, lk::PROTO_VERSION);
    hkHelloSeq = ++hkSeq;
    hkSend(lk::T_REQUEST, lk::M_SYSTEM, lk::SYS_HELLO, hkHelloSeq, p, w.len);
  }
  hkUpdService(now);
  if (hkUpdAskMs != 0 && (int32_t)(now - hkUpdAskMs) > (int32_t)HU_ASK_MS) {     // onay sorusu yanıtsız kaldı
    hkUpdAskMs = 0;
    if (screen == SCR_HELPER) drawHelper();
  }
  if (hkState == HK_ONLINE && (int32_t)(now - hkPulseMs) >= (int32_t)HK_PULSE_MS) {        // "buradayım"
    hkPulseMs = now;
    hkSend(lk::T_REQUEST, lk::M_SYSTEM, lk::SYS_PULSE, ++hkSeq, nullptr, 0);
  }
  if (screen == SCR_HELPER && (int32_t)(now - hkDrawMs) >= (hkUpdBusy() ? 250 : 1000)) drawHelperBody();
}

// SETTINGS kutusunun alt yazısı. true: bağlı (kutu parlak)
static bool hkTileHint(char* out, size_t n) {
  if (!hkLoaded) hkLoad();
  if (!hkOn)                        snprintf(out, n, tr("off"));
  else if (hkUpdBusy())             snprintf(out, n, tr("updating the C6..."));
  else if (hkFwDiffers())           snprintf(out, n, tr("fw %s, update ready"), hkFw);
  else if (hkState == HK_ONLINE)    snprintf(out, n, tr("online, fw %s"), hkFw);
  else if (hkState == HK_MISMATCH)  snprintf(out, n, tr("protocol mismatch"));
  else                              snprintf(out, n, tr("searching..."));
  return hkOn && hkState == HK_ONLINE;
}

// ---------- sayfa (SETTINGS > C6 BOARD) ----------
static void drawHelperBody() {
  char buf[64];
  hkDrawMs = millis();
  auto row = [&](int idx, const char* k, const char* val, uint16_t vc) {
    k = tr(k); val = tr(val);   // v5.60: language
    const int y = 52 + idx * 28;
    lcd.fillRect(16, y, 448, 25, TFT_BLACK);
    lcd.drawFastHLine(16, y + 25, 448, greenDark);
    lcd.setTextSize(1);
    lcd.setTextDatum(middle_left);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(k, 20, y + 12);
    lcd.setTextDatum(middle_right);
    lcd.setTextColor(vc, TFT_BLACK);
    lcd.drawString(val, 460, y + 12);
  };
  const bool on = hkState == HK_ONLINE;
  if (!hkOn)                       row(0, "LINK", "OFF", greenDim);
  else if (on)                     { snprintf(buf, sizeof(buf), tr("ONLINE for %lu s"), (unsigned long)((millis() - hkOnlineMs) / 1000)); row(0, tr("LINK"), buf, greenBright); }
  else if (hkState == HK_MISMATCH) { snprintf(buf, sizeof(buf), tr("PROTOCOL MISMATCH (here %u, C6 %u)"), (unsigned)lk::PROTO_VERSION, (unsigned)hkPeerProto); row(0, tr("LINK"), buf, uiRgb(255, 80, 80)); }
  else                             row(0, "LINK", "SEARCHING - no answer from the C6", TFT_YELLOW);
  row(1, "BOARD", on && hkBoard[0] ? hkBoard : "-", TFT_WHITE);
  if (on) snprintf(buf, sizeof(buf), tr("%s  (protocol %u)"), hkFw, (unsigned)hkPeerProto); else snprintf(buf, sizeof(buf), "-");
  row(2, "C6 FIRMWARE", buf, TFT_WHITE);
  if (on && hkModules == 0) snprintf(buf, sizeof(buf), tr("none yet"));
  else if (on) snprintf(buf, sizeof(buf), "%s%s%s%s", (hkModules & (1 << lk::M_RADIO)) ? "RADIO " : "", (hkModules & (1 << lk::M_GPS)) ? "GPS " : "", (hkModules & (1 << lk::M_MEASURE)) ? "MEASURE " : "", (hkModules & (1 << lk::M_SENSORS)) ? "SENSORS" : "");
  else snprintf(buf, sizeof(buf), "-");
  row(3, "MODULES", buf, TFT_WHITE);
  if (on) snprintf(buf, sizeof(buf), tr("up %lu s  free heap %luK"), (unsigned long)hkUptimeS, (unsigned long)(hkFreeHeap / 1024)); else snprintf(buf, sizeof(buf), "-");
  row(4, "C6 STATUS", buf, TFT_WHITE);
  snprintf(buf, sizeof(buf), tr("rx %lu  tx %lu  bad %lu  lost %lu"), (unsigned long)hkRx.good, (unsigned long)hkTxFrames, (unsigned long)hkRx.errors(), (unsigned long)hkLost);
  row(5, "FRAMES", buf, hkRx.errors() ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE);
  row(6, "LAST C6 LOG", hkLog[0] ? hkLog : "-", TFT_CYAN);
  row(7, "WIRES", "S3 IO19 <- C6 IO22   S3 IO20 -> C6 IO23   GND", greenBright);
  if (on && (hkModules & (1 << lk::M_GPS))) {
    if (hkGpsLockedNow()) snprintf(buf, sizeof(buf), tr("C6 IO10, %lu baud, %lu sentences"), (unsigned long)hkGpsBaud, (unsigned long)hkGpsGood);
    else if (hkGpsBaudNow()) snprintf(buf, sizeof(buf), tr("C6 IO10: no sentences yet (trying %lu baud)"), (unsigned long)hkGpsBaud);
    else snprintf(buf, sizeof(buf), tr("receiver goes to C6 IO10"));
    row(8, "GPS", buf, hkGpsLockedNow() ? greenBright : green);
  } else row(8, "NOTE", hkOn ? "GPS input on the S3 is off while the link is on" : "turning the link on takes IO19 from the GPS input", green);
  // güncelleme satırı
  if (hkUpd == HU_BEGIN)        row(9, "C6 UPDATE", "asking the C6...", TFT_YELLOW);
  else if (hkUpd == HU_DATA || hkUpd == HU_END) { snprintf(buf, sizeof(buf), tr("sending %d%%   %lu / %lu KB"), hkUpdPct < 0 ? 0 : hkUpdPct, (unsigned long)(hkUpdOff / 1024), (unsigned long)((hkFwSize + 1023) / 1024)); row(9, tr("C6 UPDATE"), buf, TFT_YELLOW); }
  else if (hkUpd == HU_REBOOT)  row(9, "C6 UPDATE", "written and verified; the C6 is restarting...", TFT_YELLOW);
  else if (hkUpd == HU_DONE)    { snprintf(buf, sizeof(buf), tr("DONE: %s"), hkUpdMsg); row(9, tr("C6 UPDATE"), buf, greenBright); }
  else if (hkUpd == HU_FAIL)    { snprintf(buf, sizeof(buf), tr("FAILED: %s"), hkUpdMsg); row(9, tr("C6 UPDATE"), buf, uiRgb(255, 80, 80)); }
  else if (!hkFwPresent())      row(9, "C6 UPDATE", "no C6 firmware inside this build", greenDim);
  else if (!on)                 { snprintf(buf, sizeof(buf), tr("%s is inside this build (%lu KB)"), hkFwVer, (unsigned long)((hkFwSize + 1023) / 1024)); row(9, tr("C6 UPDATE"), buf, greenDim); }
  else if (!(hkFeatures & lk::FEAT_UPDATE)) { snprintf(buf, sizeof(buf), tr("C6 has %s: load %s once over its USB"), hkFw, hkFwVer); row(9, tr("C6 UPDATE"), buf, TFT_YELLOW); }
  else if (hkFwDiffers())       { snprintf(buf, sizeof(buf), tr("C6 has %s, this build carries %s"), hkFw, hkFwVer); row(9, tr("C6 UPDATE"), buf, TFT_YELLOW); }
  else                          { snprintf(buf, sizeof(buf), tr("up to date (%s)"), hkFwVer); row(9, tr("C6 UPDATE"), buf, TFT_WHITE); }
  if (hkUpdBusy() && hkUpd != HU_BEGIN) {                // ilerleme çubuğu
    const int w = hkUpd == HU_DATA ? (int)((uint64_t)hkUpdOff * 448 / (hkFwSize ? hkFwSize : 1)) : 448;
    lcd.fillRect(16, 52 + 10 * 28 + 4, w, 6, TFT_YELLOW);
    lcd.fillRect(16 + w, 52 + 10 * 28 + 4, 448 - w, 6, greenDark);
  } else lcd.fillRect(16, 52 + 10 * 28 + 4, 448, 6, TFT_BLACK);
}

// UPDATE düğmesinin yazısı. *hot: parlak çizilsin mi
static const char* hkUpdLabel(bool* hot) {
  *hot = false;
  if (hkUpdBusy()) return tr("CANCEL");
  if (hkUpdAskMs != 0) { *hot = true; return tr("CONFIRM?"); }
  if (!hkFwPresent()) return tr("NO C6 FW");
  if (hkState == HK_ONLINE && !(hkFeatures & lk::FEAT_UPDATE)) return tr("NEEDS USB");
  if (hkFwDiffers() && (hkFeatures & lk::FEAT_UPDATE)) { *hot = true; return tr("UPDATE C6"); }
  return tr("REINSTALL");
}

// Telsize giden sesin C6'daki çıkışı; dokununca değişir. PCM5102 seçili ama C6'nın yazılımı eskiyse ses GPIO18'den gider.
static void drawHelperOut() {
  const bool eski = hkDac && hkState == HK_ONLINE && (hkFeatures & lk::FEAT_RADIO_DAC) == 0;
  uiButton(HKB_OUT_X, HKB_OUT_Y, HKB_OUT_W, HKB_OUT_H, eski ? tr("RADIO MIC OUTPUT: PCM5102 - UPDATE THE C6") : hkDac ? tr("RADIO MIC OUTPUT: PCM5102") : tr("RADIO MIC OUTPUT: GPIO18"), hkDac);
}

static void drawHelper() {
  if (!hkLoaded) hkLoad();
  uiTitle(tr("C6 BOARD"));
  drawHelperBody();
  drawHelperOut();
  bool hot = false;
  const char* lab = hkUpdLabel(&hot);
  uiButton(HKB_BACK_X, MB_Y, HKB_BACK_W, MB_H, tr("BACK"), false);
  uiButton(HKB_UPD_X, MB_Y, HKB_UPD_W, MB_H, lab, hot);
  uiButton(HKB_TEST_X, MB_Y, HKB_TEST_W, MB_H, tr("TEST"), false);
  uiButton(HKB_ONOFF_X, MB_Y, HKB_ONOFF_W, MB_H, hkOn ? tr("LINK ON") : tr("LINK OFF"), hkOn);
}

static void helperTap(int x, int y) {
  if (inRect(x, y, HKB_BACK_X, MB_Y, HKB_BACK_W, MB_H)) { showScreen(SCR_COMMON); return; }
  if (inRect(x, y, HKB_OUT_X, HKB_OUT_Y, HKB_OUT_W, HKB_OUT_H)) {
    if (hkUpdBusy()) return;                             // güncelleme sürerken flaşa yazma
    hkSetDac(!hkDac);
    drawHelper();
    return;
  }
  if (inRect(x, y, HKB_TEST_X, MB_Y, HKB_TEST_W, MB_H)) { showScreen(SCR_HELPER_TEST); return; }
  if (inRect(x, y, HKB_UPD_X, MB_Y, HKB_UPD_W, MB_H)) {
    const uint32_t now = millis();
    if (hkUpdBusy()) {                                   // CANCEL: C6 yarım olanı 15 saniye sonra kendisi atar
      if (hkUpd != HU_REBOOT) hkUpdFail("cancelled");
      return;
    }
    if (!hkFwPresent() || hkState != HK_ONLINE || !(hkFeatures & lk::FEAT_UPDATE)) return;     // gönderilecek dosya yok, C6 yok ya da C6 bu yolu bilmiyor
    if (hkUpdAskMs == 0) { hkUpdAskMs = now ? now : 1; drawHelper(); return; }     // ilk dokunuş sorar
    hkUpdAskMs = 0;                                      // ikinci dokunuş başlatır
    hkUpd = HU_IDLE;
    hkUpdStart(now);
    drawHelper();
    return;
  }
  if (inRect(x, y, HKB_ONOFF_X, MB_Y, HKB_ONOFF_W, MB_H)) {
    hkSetOn(!hkOn);
    drawHelper();
  }
}

// ---- bu dosyanın tabloları PSRAM'de (5.52 kuralı); setup()'ın başında çağrılır
static void memInit_58_yardimci_kart() {
  hkWire = (uint8_t*)memTab(lk::MAX_WIRE);
  hkRxChunk = (uint8_t*)memTab(HK_RX_CHUNK);
  hkRaw = (uint8_t*)memTab(lk::MAX_RAW);
  hkTxRaw = (uint8_t*)memTab(HK_TX_RAW);
  hkTxWire = (uint8_t*)memTab(HK_TX_WIRE);
  hkUpdBuf = (uint8_t*)memTab(4 + lk::UPD_CHUNK_MAX);
  hkQ = (HkSlot*)memTab(sizeof(HkSlot) * HKQ_N);
}
