// SPDX-License-Identifier: GPL-3.0-or-later
// =====================================================================================================
// HamDeck yardımcı kartı: ESP32-C6-DevKitC-1 için temel yazılım                          sürüm 0.4.0
//
// Ekran kartıyla (ESP32-S3) tanışır, saniyede bir nabız yollar, günlük satırı aktarır ve (0.2.0'dan beri)
// AYNI ÜÇ TELDEN GÜNCELLENİR: yeni yazılım S3'ten parça parça gelir, yedek bölüme yazılır, SHA-256 özeti
// tutarsa C6 onunla yeniden başlar.
// 0.3.0: GPS. Alıcının TX ucu C6 GPIO10'a bağlanır (alıcı 3,3 V ve GND'yi C6'dan alır). Hız kendiliğinden
// bulunur; sağlama toplamı tutan NMEA cümleleri S3'e aktarılır, konumu ve gökyüzü haritasını S3 çizer.
// 0.4.0: hat üzerinden ses sınaması. Telsiz daha yokken ses yolunun kendisini ölçer: istenince S3'e 16 kHz sınama
// tonu akıtır (S3 hoparlörden çalar), S3'ten gelen sesi de sayar (kayıp parça, kesinti, en uzun boşluk, frekans).
// Telsiz modülü ve ölçüm sonraki sürümlerde eklenecek.
//
// Geri dönüş: güncellemeden sonra yeni yazılım 90 saniye içinde S3 ile tanışamazsa ya da üç kez üst üste
// tanışamadan yeniden başlarsa C6 kendiliğinden önceki yazılıma döner (önceki yazılım öbür bölümde durur).
// Protokol: docs/BAGLANTI_PROTOKOLU.md. Mantık src/c6_core.h içindedir (simülatörde de aynı kod çalışır).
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
// Seri konsol: kartın "UART" yazan USB ucu. Durum LED'i (GPIO8): mavi = S3 aranıyor,
// yeşil = bağlı, mor = güncelleme alınıyor.
//
// Arduino IDE: Board "ESP32C6 Dev Module", Partition Scheme varsayılan (iki uygulama bölümü gerekir).
// İlk yükleme C6'nın kendi USB'sinden yapılır (karttaki J5 atlaması takılı olmalı); sonrakiler S3 üzerinden.
// =====================================================================================================
#include <Arduino.h>
#include <Preferences.h>
#include <Update.h>
#include "src/c6_core.h"

#define FW_VERSION "0.4.0"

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
  Serial0.begin(baud, SERIAL_8N1, PIN_GPS_RX, PIN_CONSOLE_TX);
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
  if (core.updating) rgbLedWrite(PIN_LED, 20, 0, 24);    // mor: güncelleme alınıyor
  else if (core.linked) rgbLedWrite(PIN_LED, 0, 24, 0);  // yeşil: bağlı
  else rgbLedWrite(PIN_LED, 0, 0, (millis() / 500) % 2 ? 24 : 0);      // yanıp sönen mavi: S3 aranıyor
}

void setup() {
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
  if ((int32_t)(now - lastStatMs) >= 10000) {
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
