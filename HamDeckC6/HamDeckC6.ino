// SPDX-License-Identifier: GPL-3.0-or-later
// =====================================================================================================
// HamDeck yardımcı kartı: ESP32-C6-DevKitC-1 için temel yazılım                          sürüm 0.8.1
//
// Ekran kartıyla (ESP32-S3) tanışır, saniyede bir nabız yollar, günlük satırı aktarır ve (0.2.0'dan beri)
// AYNI ÜÇ TELDEN GÜNCELLENİR: yeni yazılım S3'ten parça parça gelir, yedek bölüme yazılır, SHA-256 özeti
// tutarsa C6 onunla yeniden başlar.
// 0.3.0: GPS. Alıcının TX ucu C6 GPIO10'a bağlanır (alıcı 3,3 V ve GND'yi C6'dan alır). Hız kendiliğinden
// bulunur; sağlama toplamı tutan NMEA cümleleri S3'e aktarılır, konumu ve gökyüzü haritasını S3 çizer.
// 0.4.0: hat üzerinden ses sınaması. Telsiz daha yokken ses yolunun kendisini ölçer: istenince S3'e 16 kHz sınama
// tonu akıtır (S3 hoparlörden çalar), S3'ten gelen sesi de sayar (kayıp parça, kesinti, en uzun boşluk, frekans).
// 0.5.0: telsizin sesi. GPIO0 (ses girişi, ayırıcı trafo + 1,65 V orta gerilim) 16 kHz'te S3'e akıtılır; yalnızca alım.
// 0.6.0: telsize gönderme. Kanal ve PTT 74HC595 + optokuplörlerle sürülür, S3'ten gelen ses GPIO18'den telsizin mikrofon
// girişine verilir. Güvenlik kuralları (süre sınırı, bağlantı / ses kesilince bırakma) c6_core.h'dedir.
// 0.6.1: ses çıkışı (GPIO18) yalnızca gönderirken açıktır; elle mandala basılınca C6'dan telsize hiçbir ses gitmez.
// 0.8.0: giden ses istenirse harici PCM5102 çevirgecinden çıkar (HamDeck'te SETTINGS > C6 BOARD'dan seçilir).
// 0.8.1: PCM5102'nin düzeyi iki katına çıktı (0.8.0'da konuşma karşıda az duyuluyordu).
//
// Geri dönüş: güncellemeden sonra yeni yazılım 90 saniye içinde S3 ile tanışamazsa ya da üç kez üst üste
// tanışamadan yeniden başlarsa C6 kendiliğinden önceki yazılıma döner (önceki yazılım öbür bölümde durur).
// Protokol: src/link_proto.h. Mantık src/c6_core.h içindedir (simülatörde de aynı kod çalışır).
//
// Bağlantı (3 tel, 3,3 V düzeyi):
//   C6 GPIO22 (TX) -> S3 GPIO19 (RX)
//   C6 GPIO23 (RX) <- S3 GPIO20 (TX)
//   GND            -- GND
// GPS:           GPS TX -> C6 GPIO10      (GPS 3V3 ve GND: C6'nın 3V3 ve GND uçları)
// C6'da iki tam UART var: biri S3 bağlantısında (UART1), öteki (UART0) GPS'i dinler. Konsol yazıları da UART0'dan
// çıktığı için KONSOL GPS'İN HIZIYLA SÜRER (çoğu alıcıda 9600): seri monitörü o hıza alın. Açılıştaki ilk satır
// 115200 ile yazılır. (Tools > "USB CDC On Boot: Enabled" seçilirse konsol kartın "USB" ucuna taşınır ve bu
// kısıt kalkar.) C6'nın günlük satırları ayrıca S3'ün konsolunda "C6: ..." diye görünür.
// Telsiz (TYT-5000):  GPIO19 -> 74HC595 14 (SER), GPIO20 -> 11 (SRCLK), GPIO21 -> 12 (RCLK), GPIO11 -> 13 (OE; 3V3'e
//                10 kΩ ŞART: yazılım hazır olana ve kart yeniden başlarken PTT'yi kapalı tutar). 595 beslemesi 3V3.
//                Q0..Q3 kanal, Q4 PTT optokuplörü. GPIO18 -> 1k/47n x2 -> 10 uF -> trafo -> 10k/470 -> 1 uF -> MIC.
//                PCM5102 seçilirse GPIO18 yerine: GPIO6 -> BCK, GPIO7 -> LCK, GPIO2 -> DIN; SCK -> GND, VIN -> 5V.
//                L çıkışı -> 470 ohm -> 10 uF'ın artı ucu (R2 sökülür).
// Seri konsol: kartın "UART" yazan USB ucu. Durum LED'i (GPIO8): mavi = S3 aranıyor,
// yeşil = bağlı, mor = güncelleme alınıyor.
//
// Arduino IDE: Board "ESP32C6 Dev Module", Partition Scheme varsayılan (iki uygulama bölümü gerekir).
// Flash Size kartınkiyle aynı olmalı (DevKitC-1 N8: 8MB). Büyük seçilirse (16MB) C6 açılmaz, S3 "cevap yok" der.
// İlk yükleme C6'nın kendi USB'sinden yapılır (karttaki J5 atlaması takılı olmalı); sonrakiler S3 üzerinden.
// =====================================================================================================
#include <Arduino.h>
#include <Preferences.h>
#include <Update.h>
#include <driver/i2s_pdm.h>
#include <driver/i2s_std.h>
#include <esp_adc/adc_continuous.h>
#include <esp_task_wdt.h>
#include "src/c6_core.h"

#define FW_VERSION "0.8.1"

const uint32_t CONFIRM_MS = 90000;                       // güncellemeden sonra bu sürede S3 ile tanışılamazsa geri dön
const uint8_t  CONFIRM_BOOTS = 3;                        // ya da onaysız bu kadar açılıştan sonra

const int PIN_LINK_RX = 23;                              // S3 GPIO20'den gelir
const int PIN_LINK_TX = 22;                              // S3 GPIO19'a gider
const int PIN_LED = 8;                                   // kart üstündeki RGB LED
const int PIN_GPS_RX = 10;                               // GPS alıcısının TX ucu buraya
const int PIN_CONSOLE_TX = 16;                           // UART0'ın çıkışı: karttaki USB-UART köprüsü (konsol)

static C6Core   core;
static bool     wasLinked = false, pendingConfirm = false;
static uint32_t lastLedMs = 0, lastStatMs = 0;

// ---------- güncelleme: Arduino'nun Update kitaplığı (yedek uygulama bölümüne yazar) ----------
static bool fwBegin(uint32_t size, void*) {
  Update.abort();
  const bool ok = Update.begin(size, U_FLASH);
  Serial.printf("Guncelleme: %lu bayt bekleniyor, %s\n", (unsigned long)size, ok ? "bolum hazir" : "BOLUM HAZIRLANAMADI");
  return ok;
}
static bool fwWrite(const uint8_t* data, size_t n, void*) {
  return Update.write((uint8_t*)data, n) == n;
}
static bool fwEnd(void*) {
  if (!Update.end(false)) { Serial.printf("Guncelleme: bitirilemedi (hata %u)\n", (unsigned)Update.getError()); return false; }
  Preferences prefs;                                     // yeni yazılım kendini kanıtlayana dek "onay bekliyor"
  prefs.begin("hdc6", false);
  prefs.putUChar("pend", 1);
  prefs.putUChar("boots", 0);
  prefs.end();
  Serial.println("Guncelleme: yazildi ve ozet dogru; yeni yazilimla yeniden baslaniyor");
  return true;
}
static void fwAbort(void*) {
  Update.abort();
  Serial.println("Guncelleme: yarida birakildi; eski yazilim yerinde");
}

// GPS UART0'ı dinler. Hız değiştikçe port yeniden açılır; çıkış ucu konsolda kalır.
static void gpsPort(uint32_t baud, void*) {
  Serial0.flush();
  Serial0.end();
  Serial0.setRxBufferSize(1024);
  Serial0.setTxBufferSize(1024);                         // konsol GPS hızında (9600) yazar: satırlar döngüyü (sesi) bekletmesin
  Serial0.begin(baud, SERIAL_8N1, PIN_GPS_RX, PIN_CONSOLE_TX);
}

// ---------- telsizden gelen ses (0.5.0): GPIO0 = ADC1 kanal 0 ----------
// Devre: telsiz hoparlörü -> 600:600 trafo -> 1,65 V orta gerilim -> GPIO0. ADC 48 kHz'de
// sürekli çevirir, üç örneğin ortalaması 16 kHz'lik bir örnek olur. Orta gerilim yavaş bir süzgeçle izlenip çıkarılır.
const int      PIN_AUDIO_IN = 0;
const uint32_t MIC_ADC_HZ = 48000;
static adc_continuous_handle_t micAdc = nullptr;
static uint8_t  micRaw[960];                             // 240 çevrim = 5 ms
static uint32_t micRawLen = 0, micRawPos = 0;
static int32_t  micSum = 0, micCount = 0, micDc = 0;     // micDc: orta gerilim (üç çevrimin toplamı x 4096)
static bool     micDcReady = false;

static void micAdcStop(void*) {
  if (micAdc == nullptr) return;
  adc_continuous_stop(micAdc);
  adc_continuous_deinit(micAdc);
  micAdc = nullptr;
}

static bool micAdcStart(void*) {
  micAdcStop(nullptr);
  adc_continuous_handle_cfg_t hc = {};
  hc.max_store_buf_size = 16384;                         // 85 ms pay
  hc.conv_frame_size = sizeof(micRaw);
  if (adc_continuous_new_handle(&hc, &micAdc) != ESP_OK) { micAdc = nullptr; return false; }
  adc_digi_pattern_config_t pat = {};
  pat.atten = ADC_ATTEN_DB_12;
  pat.channel = ADC_CHANNEL_0;
  pat.unit = ADC_UNIT_1;
  pat.bit_width = ADC_BITWIDTH_12;
  adc_continuous_config_t cc = {};
  cc.pattern_num = 1;
  cc.adc_pattern = &pat;
  cc.sample_freq_hz = MIC_ADC_HZ;
  cc.conv_mode = ADC_CONV_SINGLE_UNIT_1;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
  cc.format = ADC_DIGI_OUTPUT_FORMAT_TYPE2;
#pragma GCC diagnostic pop
  if (adc_continuous_config(micAdc, &cc) != ESP_OK || adc_continuous_start(micAdc) != ESP_OK) {
    adc_continuous_deinit(micAdc);
    micAdc = nullptr;
    return false;
  }
  micRawLen = micRawPos = 0;
  micSum = micCount = 0;
  micDcReady = false;
  return true;
}

// Hazır örnekleri verir; beklemez
static int micAdcRead(int16_t* out, int maxSamples, void*) {
  int made = 0;
  while (micAdc != nullptr && made < maxSamples) {
    if (micRawPos + sizeof(adc_digi_output_data_t) > micRawLen) {
      micRawPos = micRawLen = 0;
      if (adc_continuous_read(micAdc, micRaw, sizeof(micRaw), &micRawLen, 0) != ESP_OK || micRawLen == 0) { micRawLen = 0; break; }
    }
    const adc_digi_output_data_t* d = (const adc_digi_output_data_t*)&micRaw[micRawPos];
    micRawPos += sizeof(adc_digi_output_data_t);
    if (d->type2.channel != ADC_CHANNEL_0) continue;
    micSum += d->type2.data;
    if (++micCount < 3) continue;
    const int32_t v = micSum << 12;                      // üç çevrimin toplamı (0..12285) x 4096
    micSum = micCount = 0;
    if (!micDcReady) { micDc = v; micDcReady = true; }
    micDc += (v - micDc) >> 9;                           // ~5 Hz: yalnızca orta gerilimi izler
    int32_t s = ((v - micDc) >> 12) * 16 / 3;            // tam ölçek +-1,65 V = +-32767
    if (s > 32767) s = 32767;
    if (s < -32768) s = -32768;
    out[made++] = (int16_t)s;
  }
  return made;
}

// ---------- telsize gönderme (0.6.0): kanal ve PTT (74HC595), mikrofon sesi (I2S'in PDM çıkışı) ----------
const int PIN_SR_DATA = 19, PIN_SR_CLK = 20, PIN_SR_LATCH = 21, PIN_SR_OE = 11, PIN_MIC_OUT = 18;
const int PIN_DAC_BCK = 6, PIN_DAC_LCK = 7, PIN_DAC_DIN = 2;      // PCM5102 (isteğe bağlı)
const uint32_t TX_WDT_MS = 2000;                         // gönderirken döngü takılırsa kart yeniden başlar, OE direnci PTT'yi bırakır
// İndeks 1..16: kanal anahtarının Gray maskesi (Q0..Q3); kullanıcının Arduino'da denediği tablo
static const uint8_t CH_TO_MASK[17] = {0, 0, 2, 10, 8, 12, 14, 6, 4, 5, 7, 15, 13, 9, 11, 3, 1};
static i2s_chan_handle_t txOutChan = nullptr;
static bool txWdtOn = false, txOutDac = false;

static void radioOut(uint8_t channel, bool pttOn) {
  digitalWrite(PIN_SR_LATCH, LOW);
  shiftOut(PIN_SR_DATA, PIN_SR_CLK, MSBFIRST, (uint8_t)(CH_TO_MASK[channel <= 16 ? channel : 0] | (pttOn ? 0x10 : 0)));
  digitalWrite(PIN_SR_LATCH, HIGH);
}

// Kaydedici sıfırlanır (1. kanal, PTT kapalı), OE ancak ondan sonra sürülür: o ana kadar 10 kΩ onu yüksekte tutar
static void radioBegin() {
  pinMode(PIN_SR_DATA, OUTPUT);
  pinMode(PIN_SR_CLK, OUTPUT);
  pinMode(PIN_SR_LATCH, OUTPUT);
  digitalWrite(PIN_SR_CLK, LOW);
  digitalWrite(PIN_MIC_OUT, LOW);
  pinMode(PIN_MIC_OUT, OUTPUT);
  radioOut(1, false);
  pinMode(PIN_SR_OE, OUTPUT);
  digitalWrite(PIN_SR_OE, LOW);
  esp_task_wdt_config_t wc = {};
  wc.timeout_ms = TX_WDT_MS;
  wc.idle_core_mask = 0;
  wc.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&wc) != ESP_OK) esp_task_wdt_init(&wc);
}

// Çıkış yalnızca gönderirken vardır ve her gönderimde yeniden kurulur: önceki gönderimin sesi DMA'da kalamaz, elle
// mandala basılınca da hattan ses gitmez. PTT'den önce açılır, sonra kapanır; başındaki geçiş 50 ms'lik sessizliğe denk gelir.
static void txOutEnd() {
  if (txOutChan == nullptr) return;
  i2s_channel_disable(txOutChan);
  i2s_del_channel(txOutChan);
  txOutChan = nullptr;
  const int pdm[] = {PIN_MIC_OUT}, dac[] = {PIN_DAC_BCK, PIN_DAC_LCK, PIN_DAC_DIN};
  for (int i = 0; i < (txOutDac ? 3 : 1); i++) {         // sürücü uçları bıraktı: boşta kalıp parazit toplamasın
    const int pin = txOutDac ? dac[i] : pdm[i];
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
}

// PCM5102: SCK GND'de, saati BCK'den üretir; 16 kHz'te bunun için BCK 64 kat (1,024 MHz) olmalı: iki kanal x 32 bit
static bool dacBegin() {
  i2s_std_config_t sc = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG((uint32_t)lk::AUDIO_RATE),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
    .gpio_cfg = {},
  };
  sc.gpio_cfg.mclk = GPIO_NUM_NC;
  sc.gpio_cfg.bclk = (gpio_num_t)PIN_DAC_BCK;
  sc.gpio_cfg.ws = (gpio_num_t)PIN_DAC_LCK;
  sc.gpio_cfg.dout = (gpio_num_t)PIN_DAC_DIN;
  sc.gpio_cfg.din = GPIO_NUM_NC;
  return i2s_channel_init_std_mode(txOutChan, &sc) == ESP_OK;
}

static bool txOutBegin(bool dac) {
  txOutEnd();
  txOutDac = dac;
  i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  cc.dma_desc_num = 4;
  cc.dma_frame_num = 160;                                // 4 x 10 ms
  cc.auto_clear = true;
  if (i2s_new_channel(&cc, &txOutChan, nullptr) != ESP_OK) { txOutChan = nullptr; return false; }
  if (dac) {
    if (dacBegin() && i2s_channel_enable(txOutChan) == ESP_OK) return true;
    i2s_del_channel(txOutChan);
    txOutChan = nullptr;
    return false;
  }
  i2s_pdm_tx_config_t pc = {
    .clk_cfg = I2S_PDM_TX_CLK_DAC_DEFAULT_CONFIG((uint32_t)lk::AUDIO_RATE),
    .slot_cfg = I2S_PDM_TX_SLOT_PCM_FMT_DAC_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
    .gpio_cfg = {},
  };
  pc.gpio_cfg.clk = GPIO_NUM_NC;
  pc.gpio_cfg.dout = (gpio_num_t)PIN_MIC_OUT;
  pc.gpio_cfg.dout2 = GPIO_NUM_NC;
  if (i2s_channel_init_pdm_tx_mode(txOutChan, &pc) != ESP_OK || i2s_channel_enable(txOutChan) != ESP_OK) {
    i2s_del_channel(txOutChan);
    txOutChan = nullptr;
    return false;
  }
  return true;
}

static int txOutWrite(const int16_t* s, int n, void*) {
  if (txOutChan == nullptr) return 0;
  size_t done = 0;
  if (txOutDac) {                                        // aynı ses iki kanala, 32 bitin üst yarısına
    static int32_t f[160 * 2];
    int sent = 0;
    while (sent < n) {
      const int m = n - sent > 160 ? 160 : n - sent;
      for (int i = 0; i < m; i++) f[2 * i] = f[2 * i + 1] = (int32_t)s[sent + i] * 65536;
      done = 0;
      i2s_channel_write(txOutChan, f, (size_t)m * 8, &done, 0);
      sent += (int)(done / 8);
      if (done < (size_t)m * 8) break;                   // çıkış dolu
    }
    return sent;
  }
  i2s_channel_write(txOutChan, s, (size_t)n * sizeof(int16_t), &done, 0);      // beklemez: sığdığı kadar
  return (int)(done / sizeof(int16_t));
}

static bool radioSetPins(uint8_t channel, bool pttOn, void*) {
  if (pttOn && !txOutBegin(core.txDac)) { radioOut(channel, false); return false; }
  if (pttOn && !txWdtOn) { enableLoopWDT(); txWdtOn = true; }
  radioOut(channel, pttOn);
  if (pttOn) return true;
  if (txWdtOn) { disableLoopWDT(); txWdtOn = false; }
  txOutEnd();
  return true;
}

static void confirmClear() {
  Preferences prefs;
  prefs.begin("hdc6", false);
  prefs.putUChar("pend", 0);
  prefs.putUChar("boots", 0);
  prefs.end();
  pendingConfirm = false;
}

// Yeni yazılım S3 ile tanışamadı: önceki yazılıma dön (öbür bölümde duruyor)
static void rollBackNow(const char* why) {
  Serial.printf("Geri donus: %s\n", why);
  confirmClear();
  if (Update.canRollBack() && Update.rollBack()) {
    Serial.println("Geri donus: onceki yazilim secildi, yeniden baslaniyor");
    delay(100);
    ESP.restart();
  }
  Serial.println("Geri donus: onceki yazilim bulunamadi; bu yazilimla devam");
}

static void linkWrite(const uint8_t* data, size_t n, void*) {
  Serial1.write(data, n);
}

static void showLed() {
  if (core.ptt) rgbLedWrite(PIN_LED, 40, 0, 0);          // kırmızı: telsiz gönderiyor
  else if (core.updating) rgbLedWrite(PIN_LED, 20, 0, 24);    // mor: güncelleme alınıyor
  else if (core.linked) rgbLedWrite(PIN_LED, 0, 24, 0);  // yeşil: bağlı
  else rgbLedWrite(PIN_LED, 0, 0, (millis() / 500) % 2 ? 24 : 0);      // yanıp sönen mavi: S3 aranıyor
}

void setup() {
  radioBegin();                                          // ilk iş: PTT kapalı
  Serial.begin(115200);
  delay(200);
  Serial.printf("\nHamDeck C6 yardimci kart %s, protokol %u, Arduino cekirdegi %s\n", FW_VERSION, (unsigned)lk::PROTO_VERSION, ESP_ARDUINO_VERSION_STR);
  Serial1.setRxBufferSize(4096);
  Serial1.setTxBufferSize(2048);                         // ses parçaları (saniyede 200) döngüyü bekletmesin
  Serial1.begin(lk::BAUD, SERIAL_8N1, PIN_LINK_RX, PIN_LINK_TX);
  core.fwVersion = FW_VERSION;
  core.boardName = "ESP32-C6-DevKitC-1";
  core.modules = 1u << lk::M_GPS;                        // GPS girişi var (alıcı takılı mı, DURUM olayı söyler)
  core.write = linkWrite;
  core.updBegin = fwBegin;
  core.updWrite = fwWrite;
  core.updEnd = fwEnd;
  core.updAbort = fwAbort;
  core.micStart = micAdcStart;
  core.micStop = micAdcStop;
  core.micRead = micAdcRead;
  if (txOutBegin(false)) {                               // sınama: açılabiliyor mu
    txOutEnd();
    core.radioSet = radioSetPins;
    core.txWrite = txOutWrite;
    core.dacOk = true;
    core.modules |= 1u << lk::M_RADIO;
  } else Serial.println("Telsiz: ses cikisi (GPIO18) acilamadi; gonderme kapali");
  core.begin(millis());
  showLed();
  Serial.println("GPS: IO10 dinleniyor; konsol bundan sonra GPS'in hiziyla surer (cogu alicida 9600)");
  core.gpsSetBaud = gpsPort;
  core.gpsOpen(millis());

  Preferences prefs;                                     // güncellemeden sonraki ilk açılışlar: onay bekleniyor mu?
  prefs.begin("hdc6", false);
  pendingConfirm = prefs.getUChar("pend", 0) != 0;
  uint8_t boots = 0;
  if (pendingConfirm) {
    boots = prefs.getUChar("boots", 0) + 1;
    prefs.putUChar("boots", boots);
  }
  prefs.end();
  if (pendingConfirm) {
    Serial.printf("Yeni yazilim onay bekliyor (acilis %u / %u): S3 ile tanisinca kalici olur\n", (unsigned)boots, (unsigned)CONFIRM_BOOTS);
    if (boots >= CONFIRM_BOOTS) rollBackNow("yeni yazilim ust uste acildi ama S3 ile tanisamadi");
  }
}

void loop() {
  const uint32_t now = millis();
  for (int k = 0; k < 2048 && Serial1.available() > 0; k++) core.onByte((uint8_t)Serial1.read(), now);
  for (int k = 0; k < 512 && Serial0.available() > 0; k++) core.gpsByte((uint8_t)Serial0.read(), now);
  core.freeHeap = ESP.getFreeHeap();
  core.tick(now);

  static uint8_t ledPtt = 0;
  if (core.ptt != ledPtt) { ledPtt = core.ptt; showLed(); }

  if (core.linked != wasLinked) {
    wasLinked = core.linked;
    Serial.printf("Baglanti: %s\n", core.linked ? "S3 ile tanisildi" : "S3 sustu");
    if (core.linked && pendingConfirm) {                 // yeni yazılım kendini kanıtladı
      confirmClear();
      Serial.println("Yeni yazilim onaylandi (S3 ile tanisildi)");
      core.log("C6 guncellendi: yazilim " FW_VERSION " onaylandi (cekirdek " ESP_ARDUINO_VERSION_STR ")");
    } else if (core.linked) core.log("C6 hazir (yazilim " FW_VERSION ", cekirdek " ESP_ARDUINO_VERSION_STR ")");
  }
  if (pendingConfirm && !core.linked && now > CONFIRM_MS) rollBackNow("yeni yazilim sure icinde S3 ile tanisamadi");
  if ((int32_t)(now - lastLedMs) >= 250) { lastLedMs = now; showLed(); }
  if (!core.micOn && !core.ptt && (int32_t)(now - lastStatMs) >= 10000) {   // ses alınırken döküm yazılmaz
    lastStatMs = now;
    Serial.printf("GPS: %lu baud, %s, cumle %lu, bozuk %lu, S3'e giden %lu\n", (unsigned long)core.gpsBaud(), core.gpsLocked ? "okunuyor" : "araniyor", (unsigned long)core.gpsGood, (unsigned long)core.gpsBad, (unsigned long)core.gpsSent);
    Serial.printf("Durum: %s, istek %lu, yineleme %lu, ret %lu, hatali cerceve %lu, bos bellek %lu\n", core.linked ? "bagli" : "araniyor",
                  (unsigned long)core.requests, (unsigned long)core.repeats, (unsigned long)core.rejects, (unsigned long)core.rx.errors(), (unsigned long)core.freeHeap);
  }
  if (core.restartAsked) {                               // yanıt hattan çıksın, sonra yeniden başla
    Serial1.flush();
    delay(50);
    ESP.restart();
  }
}
