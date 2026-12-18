// SPDX-License-Identifier: GPL-3.0-or-later
// ============================================================================
//  Gerçek Zamanlı Hava Trafik Radarı  —  ESP32-S3-LCD-EV-Board uyarlaması
//
//  Orijinal proje : "Real-Time Air Traffic Radar using ESP32 + ADS-B Data"
//                   mircemk, CrowPanel 7.0" için (GPL3+)
//  Bu sürüm       : Espressif ESP32-S3-LCD-EV-Board (480x480, SUB2) ve
//                   ESP32-S3-LCD-EV-Board-2 (800x480, SUB3), kart v1.4 / v1.5
//
//  Harita         : OpenStreetMap karoları (c) OpenStreetMap contributors; bir kez
//                   indirilir ve cihazın FATFS bölümünde saklanır.
//  Veri kaynağı   : adsb.fi açık veri API'si (https://adsb.fi), yedek: adsb.lol
//                   Anahtar gerekmez; kişisel / ticari olmayan kullanım içindir,
//                   saniyede en fazla 1 istek. Kaynağın adı ekranda gösterilir.
//                   (Orijinal projedeki airplanes.live, 2026'da herkese açık
//                   erişimi kapattı ve her isteğe HTTP 403 dönüyor.)
//
//  Gerekli kütüphaneler (Library Manager): LovyanGFX, ArduinoJson
//
//  Arduino IDE > Tools ayarları:
//    Board            : ESP32S3 Dev Module
//    Flash Size       : 16MB (128Mb)
//    PSRAM            : OPI PSRAM            <-- ZORUNLU
//    Partition Scheme : 16M Flash (3MB APP/9.9MB FATFS)   <-- harita karoları bu
//                       FATFS bölümünde saklanır; başka şema seçilirse her
//                       açılışta yeniden indirilir
//    USB CDC On Boot  : Disabled  (kartın "UART" yazan USB portunu kullanın)
//
//  Kullanım (480x480 ekran):
//    * İlk açılışta WiFi kurulum ekranı gelir: ağı seçin, şifreyi ekran
//      klavyesiyle yazın. Ayar cihazda saklanır, yeni yazılım yükleyince silinmez.
//    * Radarda bir uçağa dokunun -> o uçağın ayrıntıları (tip, tescil, irtifa,
//      hız, güzergâh ...). Uçak radarda beyaz halkayla işaretli kalır (TRACK).
//    * Radarda boş bir yere dokunun -> uçak listesi (yakından uzağa; < > ile
//      sayfa değişir). Bir satıra dokunmak da ayrıntıyı açar.
//    * Listede MENU -> SETTINGS (konum, menzil, ekran yönü, birimler), WiFi
//      ayarı, dokunmatik testi.
//    * MENU > APRS MAP: harita ekranı (OpenStreetMap). Üst çubukta - / + yakınlık,
//      ortadaki ZOOM yazısına dokunmak harita parlaklığını değiştirir.
//      Çağrı işaretinizi HOME > SETTINGS > CALLSIGN ile girince cihaz APRS-IS'e
//      bağlanır (giriş kodu çağrı işaretinden hesaplanır) ve haritadaki alanda
//      duyulan istasyonları gösterir. İstasyona dokunmak ayrıntısını açar.
//    * APRS modunda MENU > APRS SETTINGS > BEACON: kendi konumunuzu ağa bildirme.
//      Varsayılan KAPALIDIR. Açılınca LOCATION ayarındaki nokta (varsayılan
//      olarak 1-2 km belirsizlikle), simge, yorum ve isteğe bağlı durum yazısı
//      seçilen aralıkla gönderilir. Yalnızca kendi çağrı işaretinizle kullanın.
//    * Haritanın sağ altında iki düğme var: LIST istasyon listesini açar (en
//      yakın ya da en son duyulan sırasıyla; satıra dokununca ayrıntı), zarf
//      mesajları açar ve yeni mesaj gelince sarıya döner.
//    * Mesajlaşma: APRS modunda MENU > MESSAGES. NEW ile çağrı işareti yazıp
//      mesaj gönderilir; istasyon sayfasındaki MESSAGE düğmesi doğrudan o
//      istasyona yazar. Gelen mesaj haritanın altında sarı şeritle haber verilir.
//      Mesajlar NVS'te kalıcı olarak saklanır.
//    * Açılışta HOME ekranı gelir: dört mod (uçak radarı, APRS haritası, DMR izleme,
//      uydular) ve SETTINGS. Modlar arası geçiş hep HOME üzerinden yapılır.
//    * HOME > SETTINGS bütün modların ortak ayarlarıdır: WiFi, konum, çağrı işareti,
//      birimler, ekran yönü, dokunmatik testi ve fabrika ayarlarına dönüş.
//    * Her modun kendi MENU'sünde HOME'a dönüş ve yalnızca o modun ayarları vardır.
//    * Uydular: Uluslararası Uzay İstasyonu'nun (ISS) konumunuzdan görülen
//      sıradaki geçişleri (doğuş / batış saati, en yüksek açı, yönler) ve
//      geçiş sırasında anlık yönü. Yörünge verisi CelesTrak'tan günde iki
//      kez alınır ve cihazda saklanır; hesap cihazda yapılır.
//    * DMR izleme: BrandMeister ağında, seçtiğiniz konuşma gruplarında o an kimin
//      konuştuğunu ve son konuşanları gösterir. Gruplar DMR modundayken
//      MENU > SETTINGS'ten seçilir: 286 ile başlayanlar (Türkiye) ve beş grup numarası.
//      LISTEN düğmesi sesli dinlemeyi dener: cihaz BrandMeister'a sizin DMR
//      numaranız ve hotspot şifrenizle (GROUPS > ACCOUNT) girer ve GROUP
//      satırlarındaki grupları (ve 286) ister. Ses DMR kodeğiyle (AMBE+2) gelir ve
//      cihazda yazılımla çözülür (src/ambe). VOL- / VOL+ ses düzeyini ayarlar.
//    * MENU > SETTINGS hangi moddaysanız onun ayarlarını gösterir: radar modunda
//      menzil, birimler, etiketler; APRS modunda çağrı işareti, harita parlaklığı,
//      etiketler, istasyonların tutulma süresi.
//    * BOOT tuşu her ekrandan radara döndürür (radar <-> liste arasında da geçirir).
//      BOOT 1,5 sn basılı tutulursa dokunmatik test ekranı açılır.
//  800x480 ekranda dokunmatik arayüz yoktur; WiFi aşağıdaki sabitlerden okunur.
//
//  Teşhis: Seri monitöre (115200) 10 saniyede bir kare hızı (fps) yazılır.
// ============================================================================

#define LGFX_USE_V1
#include <type_traits>     // 5.52: memInit_* içindeki static_assert için
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include <WiFi.h>
// Ekran sürücüsü yalnızca ESP32-S3'te var; yanlış kart seçiliyse açıkça söyle
#if defined(ARDUINO) && !defined(CONFIG_IDF_TARGET_ESP32S3)
#error "Yanlis kart secili: Tools > Board > esp32 > ESP32S3 Dev Module secin."
#endif

#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WiFiUdp.h>
#include <ArduinoJson.h>
#if !defined(ARDUINOJSON_VERSION_MAJOR) || ARDUINOJSON_VERSION_MAJOR < 7
#error "ArduinoJson v7+ required"
#endif
#include <Wire.h>
#include <Preferences.h>
#include <FS.h>
#include <FFat.h>
#include <Update.h>
#include <esp_partition.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <esp_system.h>
#include <driver/i2s_std.h>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <stdarg.h>
#if defined(__has_include)
#  if __has_include(<mbedtls/platform.h>)
#    include <mbedtls/platform.h>             // TLS belleğini PSRAM'e yönlendirmek için
#    define HAS_MBEDTLS_PLATFORM 1
#  endif
#else
#  include <mbedtls/platform.h>
#  define HAS_MBEDTLS_PLATFORM 1
#endif
#include "src/ambe/dmr_ambe.h"            // DMR ses çözücüsü (OpenDMR / mbelib-neo, GPL-2.0-or-later)
#include "src/storage_atomic.h"           // FFat recursive mutex & atomic CRC file I/O
#include "esp_rom_sys.h"            // esp_rom_printf (bellek alınamadı satırı her bağlamdan yazılabilsin)
#include "src/link_proto.h"               // 5.53: yardımcı kart (ESP32-C6) bağlantı protokolü; HamDeckC6/src/ ile birebir aynı dosya
#include "src/link_audio.h"       // hat üzerinden ses: sınama tonu ve akış ölçümü (C6 ile ortak)
#include "src/c6_fw.h"          // gömülü C6 yazılımı (scripts/c6_embed.py üretir; 58_yardimci_kart.ino kullanır)
#include "src/ham_extras.h"               // NMEA checksum, CRC32 & ham helpers
#include "src/audio_dsp.h"                // 11-tap half-band FIR upsampler & DMR call replay buffer
#include "src/mesh_crypto.h"              // Meshtastic AES-128/256-CTR PSK crypto


#define FW_VERSION "5.59.6"

// ============================================================================
// [1] KULLANICI AYARLARI
// ============================================================================
// WiFi bilgisi artık ekrandan girilir ve cihazda saklanır; bu ikisini BOŞ
// bırakabilirsiniz. Doldurursanız yalnızca cihazda kayıtlı ayar yokken kullanılır.
const char* WIFI_SSID = "";
const char* WIFI_PASS = "";

// Konum ve menzil artık ekrandan (HOME > SETTINGS) değiştirilir ve cihazda
// saklanır. Aşağıdakiler yalnızca cihazda kayıtlı ayar yokken kullanılan
// başlangıç değerleridir.
const double HOME_LAT  = 41.0082;
const double HOME_LON  = 28.9784;
const char*  HOME_NAME = "ISTANBUL";      // Sadece ASCII harf (yerleşik font)

const float  RADAR_RANGE_KM = 100.0f;     // Başlangıç menzili (en yakın basamak seçilir)
const float  SWEEP_PERIOD_S = 6.0f;       // Tarama çizgisinin bir tur süresi
const float  FETCH_INTERVAL_S = 10.0f;    // İki veri isteği arasındaki en kısa süre.
                                          // Gönüllü servisleri yormamak için düşürmeyin.
const char*  TZ_DEFAULT = "<+03>-3";      // Varsayılan saat dilimi: Türkiye (UTC+3)
static char  tzInfo[40] = "<+03>-3";      // NVS "tz": POSIX TZ / DST kuralı

struct TzPreset { const char* label; const char* posix; };
static const TzPreset TZ_PRESETS[] = {
  {"UTC+3 (TR)",  "<+03>-3"},
  {"UTC (GMT)",   "UTC0"},
  {"CET/CEST",    "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"GMT/BST",     "GMT0BST,M3.5.0/1,M10.5.0"},
  {"EST/EDT",     "EST5EDT,M3.2.0,M11.1.0"},
  {"CST/CDT",     "CST6CDT,M3.2.0,M11.1.0"},
  {"MST/MDT",     "MST7MDT,M3.2.0,M11.1.0"},
  {"PST/PDT",     "PST8PDT,M3.2.0,M11.1.0"},
  {"JST (UTC+9)", "JST-9"},
  {"AEST/AEDT",   "AEST-10AEDT,M10.1.0,M4.1.0/3"},
};
const int TZ_PRESET_COUNT = (int)(sizeof(TZ_PRESETS) / sizeof(TZ_PRESETS[0]));

// APRS-IS sunucusu (çağrı işareti ekrandan girilir: HOME > SETTINGS > CALLSIGN)
const char*    APRS_SERVER = "rotate.aprs2.net";
const uint16_t APRS_PORT   = 14580;
static char    aprsServer[48] = "rotate.aprs2.net";
static uint16_t aprsPort      = 14580;

// Servislere gönderilen kimlik. Bazıları kimliksiz istekleri reddediyor;
// isterseniz parantezin içine kendi adınızı / e-postanızı ekleyin.
const char*  USER_AGENT = "HamDeck-ESP32/" FW_VERSION " (+https://github.com/sserkantan/HamDeck-ESP32)";

// Kart otomatik algılanır. Algılama yanlış çalışırsa buradan elle seçin.
#ifndef FORCE_BOARD_REV
#define FORCE_BOARD_REV 0   // 0 = otomatik | 14 = v1.4 (N16R8) | 15 = v1.5 (N16R16V)
#endif
#ifndef FORCE_SUBBOARD
#define FORCE_SUBBOARD  0   // 0 = otomatik |  2 = SUB2 480x480 |  3 = SUB3 800x480
#endif

// ============================================================================
// [2] DONANIM: ESP32-S3-LCD-EV-Board
//     Pinler ve zamanlamalar Espressif'in resmi BSP'sinden (esp-bsp) alınmıştır.
// ============================================================================
#define PIN_LCD_VSYNC 3
#define PIN_LCD_HSYNC 46
#define PIN_LCD_DE    17
#define PIN_LCD_PCLK  9
#define PIN_BOOT_BTN  0
#define PIN_STATUS_LED 4                // kart üzerindeki adreslenebilir RGB LED (WS2812)

#define I2C_ADDR_TCA9554 0x20   // IO genişletici (LCD'nin SPI ayar hatları burada)
#define I2C_ADDR_FT5X06  0x38   // SUB2 (480x480) dokunmatik
#define I2C_ADDR_GT1151  0x14   // SUB3 (800x480) dokunmatik

#define EXP_LCD_CS  0x02        // TCA9554 IO1
#define EXP_LCD_SCK 0x04        // TCA9554 IO2
#define EXP_LCD_SDA 0x08        // TCA9554 IO3

int boardRev = 0;               // 14 veya 15
int subBoard = 0;               // 2 (480x480) veya 3 (800x480)

class LGFX_EVBoard : public lgfx::LGFX_Device {
  lgfx::Bus_RGB   _bus;
  lgfx::Panel_RGB _panel;

public:
  // lcd.init() çağrılmadan ÖNCE çağrılmalı
  void configure(int rev, int sub) {
    const bool wide = (sub == 3);
    {
      auto cfg = _panel.config();
      cfg.memory_width  = cfg.panel_width  = wide ? 800 : 480;
      cfg.memory_height = cfg.panel_height = 480;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      _panel.config(cfg);
    }
    {
      auto cfg = _bus.config();
      cfg.panel = &_panel;

      // RGB565: d0-d4 = Mavi, d5-d10 = Yeşil, d11-d15 = Kırmızı
      cfg.pin_d0  = 10;
      cfg.pin_d1  = 11;
      cfg.pin_d2  = 12;
      cfg.pin_d3  = 13;
      cfg.pin_d4  = 14;
      cfg.pin_d5  = 21;
      // v1.5'te (N16R16V modül) GPIO47/48 1.8V olduğundan I2C'ye verilmiş,
      // LCD'nin bu iki veri hattı GPIO8/18'e taşınmıştır.
      cfg.pin_d6  = (rev == 15) ? 8  : 47;
      cfg.pin_d7  = (rev == 15) ? 18 : 48;
      cfg.pin_d8  = 45;
      cfg.pin_d9  = 38;
      cfg.pin_d10 = 39;
      cfg.pin_d11 = 40;
      cfg.pin_d12 = 41;
      cfg.pin_d13 = 42;
      cfg.pin_d14 = 2;
      cfg.pin_d15 = 1;

      cfg.pin_henable = PIN_LCD_DE;
      cfg.pin_vsync   = PIN_LCD_VSYNC;
      cfg.pin_hsync   = PIN_LCD_HSYNC;
      cfg.pin_pclk    = PIN_LCD_PCLK;

      bool pclkNeg;
      if (wide) {                       // SUB3: ST7262, 800x480
        // 14 MHz (~28 MB/s PSRAM reads): safer bandwidth than 18 MHz without horizontal shift
        cfg.freq_write        = 14000000;
        cfg.hsync_pulse_width = 40;
        cfg.hsync_back_porch  = 40;
        cfg.hsync_front_porch = 48;
        cfg.vsync_pulse_width = 23;
        cfg.vsync_back_porch  = 32;
        cfg.vsync_front_porch = 13;
        pclkNeg = true;
      } else {                          // SUB2: GC9503, 480x480
        // 12 MHz: yaklaşık 45 Hz tazeleme. 16 MHz'te (60 Hz) ekran, PSRAM ve flaş yolu yoğunken (DMR sesi
        // çözülürken, TLS bağlantısı kurulurken) satır kaydırıp titriyordu: panel her saniye PSRAM'den
        // 32 MB okuyor, 12 MHz'te 24 MB.
        cfg.freq_write        = 12000000;
        cfg.hsync_pulse_width = 10;
        cfg.hsync_back_porch  = 10;
        cfg.hsync_front_porch = 20;
        cfg.vsync_pulse_width = 10;
        cfg.vsync_back_porch  = 10;
        cfg.vsync_front_porch = 10;
        pclkNeg = false;
      }
      // ESP-IDF varsayılanı ile aynı: HSYNC/VSYNC boşta yüksek, DE boşta düşük
      cfg.hsync_polarity  = 1;
      cfg.vsync_polarity  = 1;
      cfg.de_idle_high    = 0;
      // LovyanGFX'te piksel saat kenarını "pclk_idle_high" belirliyor
      // (ESP-IDF'teki pclk_active_neg karşılığı). İkisini de aynı veriyoruz.
      cfg.pclk_active_neg = pclkNeg;
      cfg.pclk_idle_high  = pclkNeg;

      _bus.config(cfg);
    }
    _panel.setBus(&_bus);
    setPanel(&_panel);
  }
};

LGFX_EVBoard lcd;
LGFX_Sprite  radarCanvas(&lcd);

// ---------- Uydu: yörünge hesabı (SGP4) ve geçiş bulma ----------
// Uyduların yeri, yayımlanan yörünge öğelerinden (CelesTrak GP / OMM verisi)
// SGP4 yöntemiyle hesaplanır. Buradaki uyarlama Vallado ve arkadaşlarının
// "Revisiting Spacetrack Report #3" çalışmasındaki standart algoritmanın yakın
// yörünge bölümüdür (dolanma süresi 225 dakikadan kısa uydular: ISS ve alçak
// yörüngedeki amatör uydular). Hesap çift duyarlıklı (double) yapılır.
struct SatOrbit {
  // Öğeler (CelesTrak'tan geldiği birimlerle)
  double epochUnix;         // öğelerin geçerli olduğu an (Unix zamanı, saniye)
  double inclinationDeg, raanDeg, eccentricity, argPerigeeDeg, meanAnomalyDeg;
  double meanMotionRevDay, bstar;
  // SGP4'ün başlangıçta hesapladığı sabitler
  bool   ok, simple;
  double inclo, nodeo, ecco, argpo, mo, no;
  double aycof, con41, cc1, cc4, cc5, d2, d3, d4, delmo, eta, argpdot, omgcof, sinmao;
  double t2cof, t3cof, t4cof, t5cof, x1mth2, x7thm1, mdot, nodedot, xlcof, xmcof, nodecf;
};

// (Yapılar ilk fonksiyondan önce durmalı: Arduino fonksiyon bildirimlerini oraya ekler.)
// Gözlemciden uydunun görünüşü
struct SatLook {
  double azDeg, elDeg;      // yön (kuzeyden saat yönünde) ve ufuktan yükseklik
  double rangeKm;           // uzaklık
  double rangeRateKmS;      // yaklaşma (-) / uzaklaşma (+) hızı: Doppler için
  double subLatDeg, subLonDeg, altKm;     // uydunun altındaki nokta ve yüksekliği
  double eciX, eciY, eciZ;  // TEME/ECI konum vektörü (km): güneşlenme / gölge hesabı için
  bool   sunlit;            // true: uydu güneş ışığında, false: Yer'in gölgesinde
};

// Bir geçiş: ufkun üstüne çıkış, en yüksek nokta, batış
struct SatPass {
  uint32_t aos, tca, los;   // doğuş, en yüksek an, batış (Unix zamanı)
  float    maxElDeg;
  float    azAosDeg, azTcaDeg, azLosDeg;
  bool     inProgress;      // arama başladığında uydu zaten ufkun üstündeydi
  bool     sunlit;          // en yüksek noktada (TCA) uydu güneş ışığında mı
  uint8_t  sat;             // hangi uydu (SAT_LIST'teki sırası); geçiş listesinde doldurulur
};

// İzlenebilen uydular. Frekanslar AMSAT'ın FM uydu özetinden (15 Kasım 2026 tarihli)
// ve doğrusal uydular için hamsattracker.com'dan alındı; uydu frekansları ve çalışma
// düzenleri zamanla değişir. Doğrusal (SSB/CW) uydularda geçiş bandının ortası yazılıdır.
struct SatInfo {
  uint32_t    catnr;        // NORAD katalog numarası (CelesTrak'ta bununla aranır)
  const char* name;         // en çok 7 harf
  uint32_t    downKHz, upKHz;       // dinleme / gönderme frekansı
  uint16_t    toneDHz;      // CTCSS tonu x10 (0: yok)
  const char* mode;
  const char* note;
};
const int SAT_FIXED_COUNT = 8;
const int SAT_CUSTOM_MAX  = 2;
const int SAT_COUNT       = SAT_FIXED_COUNT + SAT_CUSTOM_MAX;
static const SatInfo SAT_DEFAULTS[SAT_FIXED_COUNT] = {
  {25544, "ISS",    437800, 145990, 670,  "FM repeater",        "voice repeater; not switched on at all times"},
  {27607, "SO-50",  436795, 145850, 670,  "FM repeater",        "send a 74.4 Hz tone for 2 seconds first to switch it on"},
  {43017, "AO-91",  145960, 435250, 670,  "FM repeater",        "works only while the satellite is in sunlight"},
  {43678, "PO-101", 145900, 437500, 1413, "FM repeater",        "switched on by schedule; reported to be failing"},
  {61781, "AO-123", 435400, 145850, 670,  "FM repeater",        ""},
  {40908, "CAS-3H", 437200, 144350, 0,    "FM repeater",        "no fixed schedule"},
  {44909, "RS-44",  435625, 145950, 0,    "SSB/CW transponder", "inverting; centre of the passband shown (+-15 kHz)"},
  {24278, "FO-29",  435850, 145950, 0,    "SSB/CW transponder", "inverting; centre of the passband shown (+-50 kHz)"},
};
struct SatCustomCfg {
  uint32_t catnr;
  char     name[8];
  uint32_t downKHz;
  uint32_t upKHz;
  uint16_t toneDHz;         // CTCSS tonu x10 (0: yok); web panelinden (5.27)
};
static SatCustomCfg satCustom[SAT_CUSTOM_MAX] = {{0, "", 0, 0, 0}, {0, "", 0, 0, 0}};
static char satCustomLabel[SAT_CUSTOM_MAX][8] = {"CUST 1", "CUST 2"};
static SatInfo SAT_LIST[SAT_COUNT] = {
  {25544, "ISS",    437800, 145990, 670,  "FM repeater",        "voice repeater; not switched on at all times"},
  {27607, "SO-50",  436795, 145850, 670,  "FM repeater",        "send a 74.4 Hz tone for 2 seconds first to switch it on"},
  {43017, "AO-91",  145960, 435250, 670,  "FM repeater",        "works only while the satellite is in sunlight"},
  {43678, "PO-101", 145900, 437500, 1413, "FM repeater",        "switched on by schedule; reported to be failing"},
  {61781, "AO-123", 435400, 145850, 670,  "FM repeater",        ""},
  {40908, "CAS-3H", 437200, 144350, 0,    "FM repeater",        "no fixed schedule"},
  {44909, "RS-44",  435625, 145950, 0,    "SSB/CW transponder", "inverting; centre of the passband shown (+-15 kHz)"},
  {24278, "FO-29",  435850, 145950, 0,    "SSB/CW transponder", "inverting; centre of the passband shown (+-50 kHz)"},
  {0,     "CUST 1", 0,      0,      0,    "custom NORAD",       "set NORAD CATNR in Satellite Settings or Web Panel"},
  {0,     "CUST 2", 0,      0,      0,    "custom NORAD",       "set NORAD CATNR in Satellite Settings or Web Panel"},
};

// İşlev imzalarında geçen veri yapıları (Arduino ön-bildirimleri ilk işlevden önce eklenir)
struct AircraftPoint;

// MESH modunun protobuf okuyucusu (işlev imzasında geçtiği için burada)
struct PbField { uint32_t num; uint8_t wire; uint64_t val; const uint8_t* data; size_t len; };

// HAM RADIO sayfalarının veri yapıları (işlev imzalarında geçtikleri için burada)
struct NcdxfBeacon { const char* call; const char* place; float lat, lon; };
enum { BK_SAT = 0, BK_WEAK, BK_BEACON, BK_ALL, BK_DIGI, BK_RPT_IN, BK_SPACE, BK_SIMPLEX, BK_RPT_OUT, BK_CW, BK_PHONE, BK_CLOSED };
struct BandSeg  { uint32_t lo, hi; uint8_t kind; const char* name; const char* modes; const char* bw; };   // lo, hi: Hz
struct BandSpot { uint32_t hz; const char* text; };
// Bant planı sayfasındaki bir bant. tr: 0 IARU R1 bandı, 1 Türkiye VHF, 2 Türkiye UHF (kanal adları ve kayma bunlarda)
struct SstvItem { uint32_t id, unix, lastSent; uint16_t rows; uint8_t kind, sent; int8_t mode; char note[23]; };   // SSTV galeri kaydı
struct SstvPart { uint16_t hz; uint8_t ch; uint16_t npx; float ms; };                                               // SSTV gönderimde satır parçası
struct SstvMode { const char* name; uint8_t vis, fam; uint16_t lines, outH; float syncMs, porchMs, sepMs, scanMs, lineMs; };   // SSTV
struct GpsSat   { uint16_t az; uint8_t prn, el, snr, sys; };   // GSV'den bir uydu (sys: 0 GP, 1 GL, 2 GA, 3 GB/BD, 4 öteki)
struct DxSpot   { uint64_t hz; char call[13]; char spotter[13]; char comment[34]; char hhmm[5]; uint8_t rbn, seen; };   // DX CLUSTER
static volatile bool dxcJob = false, losJob = false;
// Kutu menülerin simgeleri (78_kutu_menuler.ino çizer; 73_aprs_ag.ino da kullanır)
enum { TI_WIFI = 0, TI_PIN, TI_CALL, TI_UNITS, TI_TZ, TI_SCREEN, TI_THEME, TI_SOUND, TI_INFO,
       TI_HOME, TI_GEAR, TI_MAIL, TI_WAVE, TI_LIST, TI_CLOUD, TI_SUN, TI_OPEN, TI_VHF, TI_AURORA, TI_ALL, TI_MOON, TI_LINK };
static volatile bool altJob = false;                    // konum yüksekliği (48_konum.ino)
static volatile bool vhfJob = false, vhfWxJob = false;   // VHF DX modülü (70_vhfdx.ino)
static volatile bool fcJob = false;                     // hava durumu (76_hava.ino)
static volatile bool ognJob = false, ognDdbJob = false, sondeJob = false;   // planörler ve balonlar (66_planor_balon.ino)
static volatile bool sondeWsJob = false;                // balon izleme: SondeHub canlı akışına bağlan (67_balon_takip.ino)
static volatile bool sondePredJob = false;              // SondeHub'ın iniş tahmini: yalnızca kullanıcı isteyince, tek istek (67_balon_takip.ino)
static volatile bool sstvTxOn = false, sstvTxEnded = false, sstvTxBusy = false;   // SSTV gönderme (ses görevi örnekleri üretir)
static volatile uint32_t sstvTxCountMs = 0;              // SSTV gönderme geri sayımının bitişi (0: yok)
// SSTV modülünün (60_sstv.ino) ana dosyadan da kullanılan tanımları: mod tablosu, galeri dizini, gönderme ayarları
enum { SSTV_MARTIN = 0, SSTV_SCOTTIE, SSTV_ROBOT36, SSTV_ROBOT72, SSTV_PD };
const int SSTV_MODES = 10, SSTV_W = 320, SSTV_H = 256, SSTV_X = 80, SSTV_Y = 86;
static const SstvMode SSTV_MODE[SSTV_MODES] = {
  {"MARTIN M1",  44, SSTV_MARTIN,  256, 256, 4.862f, 0.572f, 0.572f, 146.432f,  446.446f},
  {"MARTIN M2",  40, SSTV_MARTIN,  256, 256, 4.862f, 0.572f, 0.572f,  73.216f,  226.798f},
  {"SCOTTIE S1", 60, SSTV_SCOTTIE, 256, 256, 9.0f,   1.5f,   1.5f,   138.240f,  428.220f},
  {"SCOTTIE S2", 56, SSTV_SCOTTIE, 256, 256, 9.0f,   1.5f,   1.5f,    88.064f,  277.692f},
  {"SCOTTIE DX", 76, SSTV_SCOTTIE, 256, 256, 9.0f,   1.5f,   1.5f,   345.600f, 1050.300f},
  {"ROBOT 36",    8, SSTV_ROBOT36, 240, 240, 9.0f,   3.0f,   4.5f,    88.000f,  150.000f},
  {"ROBOT 72",   12, SSTV_ROBOT72, 240, 240, 9.0f,   3.0f,   4.5f,   138.000f,  300.000f},
  {"PD 90",      99, SSTV_PD,      128, 256, 20.0f,  2.08f,  0.0f,   170.240f,  703.040f},
  {"PD 120",     95, SSTV_PD,      248, 248, 20.0f,  2.08f,  0.0f,   121.600f,  508.480f},
  {"PD 180",     96, SSTV_PD,      248, 248, 20.0f,  2.08f,  0.0f,   183.040f,  754.240f},
};
enum { SSTV_K_RX = 0, SSTV_K_USER };
const int      SSTV_ITEMS = 24, SSTV_KEEP = 12, SSTV_TW = 80, SSTV_TH = 64;
static SstvItem* sstvItems = nullptr;   // 5.52: PSRAM (memInit)
static int      sstvItemN = 0;
static const uint8_t SSTV_TX_MODE[] = {5, 6, 0, 1, 2, 3, 4, 7, 8, 9};    // Robot 36/72, Martin M1/M2, Scottie S1/S2/DX, PD 90/120/180
const int SSTV_TX_MODES = sizeof(SSTV_TX_MODE);
static uint8_t  sstvTxModeIdx = 0, sstvTxOut = 0, sstvTxLevel = 3, sstvTxId = 1, sstvTxCwId = 0;   // NVS "sstm", "ssto", "sstl", "ssid", "sscw"
static int32_t  sstvTxSel = -1;                          // -1 CQ kartı, -2 test resmi, >0 galeri kimliği
static bool     sstvTxFromWeb = false;
static uint32_t sstvGalAdd(uint8_t kind, int8_t mode, int rows, const char* note, const uint16_t* img);
// Alt düğme sırası: Mors sayfalarının (55_mors_dtmf.ino) ve başka sayfaların ortak kullandığı konumlar
// Yayılım göstergeleri (INDICES) sayfasının iki düğmesi: UPDATE, BACK
const int PRI_UPD_X = 20, PRI_UPD_W = 130, PRI_ION_X = 158, PRI_ION_W = 124, PRI_BACK_X = 290, PRI_BACK_W = 170;   // HF INDICES: UPDATE, IONOSONDE, BACK
const int PRB_UPD_X = 20, PRB_UPD_W = 210, PRB_BACK_X = 250, PRB_BACK_W = 210;      // (alt sayfalar PROPAGATION kutularından açılır: 78_kutu_menuler.ino)
const int MB_Y = 404, MB_H = 60, MB_NEW_X = 12, MB_NEW_W = 100, MB_REP_X = 120, MB_REP_W = 124, MB_SHOW_X = 252, MB_SHOW_W = 108, MB_BACK_X = 368, MB_BACK_W = 100;
// Uydu ekranlarının (40_uydu_ekran.ino) başka sayfalarca da kullanılan düğme konumları ve sayfa değişkenleri
const int SATB_Y = 404, SATB_H = 60;                            // alt düğmeler
const int SATB_PREV_X = 20, SATB_NEXT_X = 370, SATB_PN_W = 90;  // uydu sayfası / seçim sayfası: < BACK >
const int SATP_BACK_X = 20, SATP_ALARM_X = 250, SATP_BTN_W = 210;       // iki düğmeli alt satır (röle haritası)
const int SP3_BACK_X = 20, SP3_DOP_X = 170, SP3_ALARM_X = 320, SP3_W = 140;      // geçiş sayfası: BACK, DOPPLER, ALARM
static int      satListPage = 0, satInfoPage = 0, satPickPage = 0;
// GPS modülünün (50_gps.ino) durumu: SYS INFO, web paneli ve konum kodu da okur
const int PIN_GPS_RX = 19;
enum { GSET_RX = 0, GSET_STATUS, GSET_POS, GSET_GRID, GSET_MOVE, GSET_TIME, GSET_USE, GSET_ROWS };
const int GSKY_BTN_X = 20, GSKY_BTN_W = 120;            // GPS sayfasında SKY düğmesi (BACK'in solu)
static bool     gpsOn = false, gpsStarted = false;       // NVS: gps
static char     gpsLine[100];
static int      gpsLen = 0;
static uint32_t gpsBytes = 0, gpsSentences = 0, gpsBad = 0, gpsLastByteMs = 0, gpsFixMs = 0, gpsDrawMs = 0;
static bool     gpsValid = false;                        // son RMC "A" (geçerli) idi
static double   gpsLat = 0, gpsLon = 0;
static float    gpsAltM = NAN, gpsKmh = NAN, gpsCourse = NAN, gpsHdop = NAN;
static int      gpsSats = -1;
static char     gpsUtc[24] = "", gpsNote[28] = "";
const int GPS_BAUDS = 6;
static const uint32_t GPS_BAUD[GPS_BAUDS] = {9600, 38400, 115200, 4800, 19200, 57600};
static uint8_t  gpsBaudIdx = 0;                          // NVS: gpsbd (son çalışan hız)
static bool     gpsLocked = false;                       // bu hızda geçerli cümle geldi
static uint32_t gpsScanMs = 0, gpsScanBytes = 0, gpsGoodMs = 0;
static bool     gpsAuto = false;                         // NVS "gpsauto": konum ayarını GPS'ten kendiliğinden güncelle
static uint32_t gpsAutoMs = 0;
// Web paneli modülünün (80_web.ino) ana dosyadaki dokunma işleyicisinin de kullandığı tanımları
static uint32_t otaArmedUntil = 0, otaLastDrawMs = 0;   // fiziksel OTA onay penceresi (120 s)
const int       WEB_BACK_X = 20, WEB_BACK_W = 200, WEB_OTA_X = 240, WEB_OTA_W = 220;
static int sstvTxFill(int16_t* out, int n);    // DX CLUSTER bağlantısı, görüş hattı indirmesi (görevde)
static int dxcPage = 0;
struct BandDef  { const char* tab; const char* title; uint32_t lo, hi; const BandSeg* segs; uint8_t nSegs; const BandSpot* spots; uint8_t nSpots; uint8_t tr; };

const double SAT_PI = 3.14159265358979323846, SAT_TWOPI = 2.0 * SAT_PI, SAT_DEG = SAT_PI / 180.0;
// WGS-72 sabitleri (SGP4 öğeleri bunlarla üretilir)
const double SAT_RE = 6378.135, SAT_MU = 398600.8, SAT_J2 = 0.001082616, SAT_J3 = -0.00000253881, SAT_J4 = -0.00000165597;
const double SAT_XKE = 0.07436691613317342;       // 60 / sqrt(RE^3 / MU)

// ---------- Renk teması (SCREEN & LED > THEME & CYCLE; ekranı 75_tema_dongu.ino'da) ----------
// Arayüzdeki bütün renkler tek süzgeçten geçer: GREEN temasında olduğu gibi kalır, AMBER ve RED'de
// parlaklığı korunup tek renk tonuna çevrilir (gece, karanlıkta göz kamaştırmasın diye).
// Sarı / beyaz (uyarı, vurgu) ve kırmızı (alarm) temada da ana renkten ayırt edilir.
// Resim içerikleri (SSTV görüntüleri) süzgeçten geçmez.
// (Bu blok türlerden sonra durmalı: Arduino bütün prototipleri ilk işlevin önüne koyar.)
enum { THEME_GREEN = 0, THEME_AMBER, THEME_RED, THEME_AUTO, THEME_COUNT };
static uint8_t uiTheme = THEME_GREEN;                   // o an uygulanan tema (GREEN / AMBER / RED)

static void uiTintRgb(uint8_t& r, uint8_t& g, uint8_t& b) {
  if (uiTheme == THEME_GREEN) return;
  const uint8_t y = r > g ? (r > b ? r : b) : (g > b ? g : b);
  const bool warm = r > 128 && g > 128;                 // sarı / beyaz
  const bool white = warm && b > 128;
  const bool alarm = r > 200 && g < 150 && b < 150;     // kırmızı uyarılar
  if (uiTheme == THEME_RED) {
    r = y;
    g = (uint8_t)(alarm ? y * 55 / 100 : warm ? y * 35 / 100 : y * 6 / 100);
    b = (uint8_t)(alarm ? y * 55 / 100 : white ? y * 30 / 100 : 0);
  } else {                                              // AMBER
    if (alarm) { r = y; g = (uint8_t)(y * 22 / 100); b = (uint8_t)(y * 12 / 100); return; }
    r = y;
    g = (uint8_t)(warm ? y * 86 / 100 : y * 62 / 100);
    b = (uint8_t)(white ? y * 50 / 100 : 0);
  }
}
static uint16_t uiRgb(uint8_t r, uint8_t g, uint8_t b) {
  uiTintRgb(r, g, b);
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
static uint16_t uiTint565(uint16_t c) {
  if (uiTheme == THEME_GREEN) return c;
  uint8_t r = (uint8_t)(((c >> 11) & 31) * 255 / 31), g = (uint8_t)(((c >> 5) & 63) * 255 / 63), b = (uint8_t)((c & 31) * 255 / 31);
  return uiRgb(r, g, b);
}
// Sabit renk adları da süzgeçten geçer (LovyanGFX'teki sabitlerin yerine)
#define TFT_WHITE  uiTint565(0xFFFF)
#define TFT_YELLOW uiTint565(0xFFE0)
#define TFT_CYAN   uiTint565(0x07FF)

// Varsayılan bağımsız değişkenli işlevler: Arduino IDE tanımdan prototip üretir; varsayılan değer yalnızca burada durur.
static void aprsCleanText(char* dst, size_t dstSize, const char* src, bool keepTrail = false);
static void frameButton(int x, int y, int w, int h, const char* label, uint16_t col = 0);
static bool dmrReplayTake(uint32_t ms = 10);
static void sstvScan(double t, float ms, uint8_t* out, float scale = 1.0f);
static void sstvStartImage(int mode, uint32_t t0, bool forced = false);
static bool sstvGalRead(uint32_t id, uint16_t* dst, int* outRows = nullptr);
static void sstvText(uint16_t* img, int cx, int y, int size, uint16_t color, const char* text, bool outline, int maxH = 256);
static void sstvIdStamp(uint16_t* img, int rows = 256);
static bool sstvWebBmp(WiFiClient& c, uint32_t id, bool thumb, bool headOnly = false);
static bool meshPublishEx(uint32_t to, int port, const uint8_t* payload, size_t payLen, uint32_t requestId, bool toMap, uint32_t* outPktId = nullptr);
static void webSend(WiFiClient& c, int code, const char* ctype, const char* body, size_t len, const char* extra, bool headOnly = false);
static void webError(WiFiClient& c, int code, const char* message, bool headOnly = false);

static void satSyncTable() {
  for (int i = 0; i < SAT_FIXED_COUNT; i++) SAT_LIST[i] = SAT_DEFAULTS[i];
  for (int c = 0; c < SAT_CUSTOM_MAX; c++) {
    const int k = SAT_FIXED_COUNT + c;
    SAT_LIST[k].catnr   = satCustom[c].catnr;
    if (satCustom[c].name[0]) snprintf(satCustomLabel[c], sizeof(satCustomLabel[c]), "%.7s", satCustom[c].name);
    else if (satCustom[c].catnr) snprintf(satCustomLabel[c], sizeof(satCustomLabel[c]), "N%lu", (unsigned long)satCustom[c].catnr);
    else snprintf(satCustomLabel[c], sizeof(satCustomLabel[c]), "CUST %d", c + 1);
    SAT_LIST[k].name    = satCustomLabel[c];
    SAT_LIST[k].downKHz = satCustom[c].downKHz;
    SAT_LIST[k].upKHz   = satCustom[c].upKHz;
    SAT_LIST[k].toneDHz = satCustom[c].toneDHz;
    SAT_LIST[k].mode    = satCustom[c].catnr ? "custom NORAD" : "(not set)";
    SAT_LIST[k].note    = satCustom[c].catnr ? "custom NORAD CATNR (CelesTrak)" : "set NORAD CATNR in Satellite Settings or Web Panel";
  }
}

// Öğelerden SGP4 sabitlerini hazırlar. Desteklenmeyen (derin uzay) ya da bozuk öğelerde false.
static bool satInit(SatOrbit& s) {
  s.ok = false;
  s.inclo = s.inclinationDeg * SAT_DEG;
  s.nodeo = s.raanDeg * SAT_DEG;
  s.argpo = s.argPerigeeDeg * SAT_DEG;
  s.mo    = s.meanAnomalyDeg * SAT_DEG;
  s.ecco  = s.eccentricity;
  const double noKozai = s.meanMotionRevDay * SAT_TWOPI / 1440.0;      // radyan / dakika
  if (noKozai <= 0.0 || s.ecco < 0.0 || s.ecco >= 1.0) return false;

  const double x2o3 = 2.0 / 3.0, j3oj2 = SAT_J3 / SAT_J2;
  const double eccsq = s.ecco * s.ecco, omeosq = 1.0 - eccsq, rteosq = sqrt(omeosq);
  const double cosio = cos(s.inclo), cosio2 = cosio * cosio, sinio = sin(s.inclo);
  const double ak = pow(SAT_XKE / noKozai, x2o3);
  const double d1 = 0.75 * SAT_J2 * (3.0 * cosio2 - 1.0) / (rteosq * omeosq);
  double del = d1 / (ak * ak);
  const double adel = ak * (1.0 - del * del - del * (1.0 / 3.0 + 134.0 * del * del / 81.0));
  del = d1 / (adel * adel);
  s.no = noKozai / (1.0 + del);
  if (SAT_TWOPI / s.no >= 225.0) return false;          // derin uzay yörüngesi: desteklenmiyor

  const double ao = pow(SAT_XKE / s.no, x2o3);
  const double po = ao * omeosq, con42 = 1.0 - 5.0 * cosio2;
  s.con41 = -con42 - cosio2 - cosio2;
  const double posq = po * po, rp = ao * (1.0 - s.ecco);
  if (rp < 1.0) return false;                           // yerberi yüzeyin altında

  s.simple = rp < (220.0 / SAT_RE + 1.0);
  double sfour = 78.0 / SAT_RE + 1.0;
  double qzms24 = pow((120.0 - 78.0) / SAT_RE, 4.0);
  const double perige = (rp - 1.0) * SAT_RE;
  if (perige < 156.0) {
    sfour = perige - 78.0;
    if (perige < 98.0) sfour = 20.0;
    qzms24 = pow((120.0 - sfour) / SAT_RE, 4.0);
    sfour = sfour / SAT_RE + 1.0;
  }
  const double pinvsq = 1.0 / posq, tsi = 1.0 / (ao - sfour);
  s.eta = ao * s.ecco * tsi;
  const double etasq = s.eta * s.eta, eeta = s.ecco * s.eta, psisq = fabs(1.0 - etasq);
  const double coef = qzms24 * pow(tsi, 4.0), coef1 = coef / pow(psisq, 3.5);
  const double cc2 = coef1 * s.no * (ao * (1.0 + 1.5 * etasq + eeta * (4.0 + etasq)) +
                     0.375 * SAT_J2 * tsi / psisq * s.con41 * (8.0 + 3.0 * etasq * (8.0 + etasq)));
  s.cc1 = s.bstar * cc2;
  double cc3 = 0.0;
  if (s.ecco > 1.0e-4) cc3 = -2.0 * coef * tsi * j3oj2 * s.no * sinio / s.ecco;
  s.x1mth2 = 1.0 - cosio2;
  s.cc4 = 2.0 * s.no * coef1 * ao * omeosq *
          (s.eta * (2.0 + 0.5 * etasq) + s.ecco * (0.5 + 2.0 * etasq) -
           SAT_J2 * tsi / (ao * psisq) *
           (-3.0 * s.con41 * (1.0 - 2.0 * eeta + etasq * (1.5 - 0.5 * eeta)) +
            0.75 * s.x1mth2 * (2.0 * etasq - eeta * (1.0 + etasq)) * cos(2.0 * s.argpo)));
  s.cc5 = 2.0 * coef1 * ao * omeosq * (1.0 + 2.75 * (etasq + eeta) + eeta * etasq);
  const double cosio4 = cosio2 * cosio2;
  const double temp1 = 1.5 * SAT_J2 * pinvsq * s.no, temp2 = 0.5 * temp1 * SAT_J2 * pinvsq;
  const double temp3 = -0.46875 * SAT_J4 * pinvsq * pinvsq * s.no;
  s.mdot = s.no + 0.5 * temp1 * rteosq * s.con41 + 0.0625 * temp2 * rteosq * (13.0 - 78.0 * cosio2 + 137.0 * cosio4);
  s.argpdot = -0.5 * temp1 * con42 + 0.0625 * temp2 * (7.0 - 114.0 * cosio2 + 395.0 * cosio4) +
              temp3 * (3.0 - 36.0 * cosio2 + 49.0 * cosio4);
  const double xhdot1 = -temp1 * cosio;
  s.nodedot = xhdot1 + (0.5 * temp2 * (4.0 - 19.0 * cosio2) + 2.0 * temp3 * (3.0 - 7.0 * cosio2)) * cosio;
  s.omgcof = s.bstar * cc3 * cos(s.argpo);
  s.xmcof = 0.0;
  if (s.ecco > 1.0e-4) s.xmcof = -x2o3 * coef * s.bstar / eeta;
  s.nodecf = 3.5 * omeosq * xhdot1 * s.cc1;
  s.t2cof = 1.5 * s.cc1;
  if (fabs(cosio + 1.0) > 1.5e-12) s.xlcof = -0.25 * j3oj2 * sinio * (3.0 + 5.0 * cosio) / (1.0 + cosio);
  else                             s.xlcof = -0.25 * j3oj2 * sinio * (3.0 + 5.0 * cosio) / 1.5e-12;
  s.aycof = -0.5 * j3oj2 * sinio;
  const double delmotemp = 1.0 + s.eta * cos(s.mo);
  s.delmo = delmotemp * delmotemp * delmotemp;
  s.sinmao = sin(s.mo);
  s.x7thm1 = 7.0 * cosio2 - 1.0;
  s.d2 = s.d3 = s.d4 = s.t3cof = s.t4cof = s.t5cof = 0.0;
  if (!s.simple) {
    const double cc1sq = s.cc1 * s.cc1;
    s.d2 = 4.0 * ao * tsi * cc1sq;
    const double temp = s.d2 * tsi * s.cc1 / 3.0;
    s.d3 = (17.0 * ao + sfour) * temp;
    s.d4 = 0.5 * temp * ao * tsi * (221.0 * ao + 31.0 * sfour) * s.cc1;
    s.t3cof = s.d2 + 2.0 * cc1sq;
    s.t4cof = 0.25 * (3.0 * s.d3 + s.cc1 * (12.0 * s.d2 + 10.0 * cc1sq));
    s.t5cof = 0.2 * (3.0 * s.d4 + 12.0 * s.cc1 * s.d3 + 6.0 * s.d2 * s.d2 + 15.0 * cc1sq * (2.0 * s.d2 + cc1sq));
  }
  s.ok = true;
  return true;
}

// Verilen andaki konum (km) ve hız (km/sn), TEME eksenlerinde. Hata olursa false.
static bool satPropagate(const SatOrbit& s, double unixTime, double r[3], double v[3]) {
  if (!s.ok) return false;
  const double x2o3 = 2.0 / 3.0;
  const double t = (unixTime - s.epochUnix) / 60.0;     // öğelerin anından bu yana dakika
  const double xmdf = s.mo + s.mdot * t, argpdf = s.argpo + s.argpdot * t, nodedf = s.nodeo + s.nodedot * t;
  double argpm = argpdf, mm = xmdf;
  const double t2 = t * t;
  double nodem = nodedf + s.nodecf * t2;
  double tempa = 1.0 - s.cc1 * t, tempe = s.bstar * s.cc4 * t, templ = s.t2cof * t2;
  if (!s.simple) {
    const double delomg = s.omgcof * t, delmtemp = 1.0 + s.eta * cos(xmdf);
    const double delm = s.xmcof * (delmtemp * delmtemp * delmtemp - s.delmo);
    const double temp = delomg + delm;
    mm = xmdf + temp;
    argpm = argpdf - temp;
    const double t3 = t2 * t, t4 = t3 * t;
    tempa = tempa - s.d2 * t2 - s.d3 * t3 - s.d4 * t4;
    tempe = tempe + s.bstar * s.cc5 * (sin(mm) - s.sinmao);
    templ = templ + s.t3cof * t3 + t4 * (s.t4cof + t * s.t5cof);
  }
  double nm = s.no, em = s.ecco;
  if (tempa <= 0.0 || !isfinite(tempa)) return false;
  const double am = pow(SAT_XKE / nm, x2o3) * tempa * tempa;
  if (am < 0.95 || !isfinite(am)) return false;
  nm = SAT_XKE / pow(am, 1.5);
  em = em - tempe;
  if (em >= 1.0 || em < -0.001) return false;
  if (em < 1.0e-6) em = 1.0e-6;
  mm = mm + s.no * templ;
  double xlm = mm + argpm + nodem;
  nodem = fmod(nodem, SAT_TWOPI);
  argpm = fmod(argpm, SAT_TWOPI);
  xlm = fmod(xlm, SAT_TWOPI);
  mm = fmod(xlm - argpm - nodem, SAT_TWOPI);
  const double sinip = sin(s.inclo), cosip = cos(s.inclo);

  // Uzun dönemli terimler ve Kepler denklemi
  const double axnl = em * cos(argpm);
  double temp = 1.0 / (am * (1.0 - em * em));
  const double aynl = em * sin(argpm) + temp * s.aycof;
  const double xl = mm + argpm + nodem + temp * s.xlcof * axnl;
  const double u = fmod(xl - nodem, SAT_TWOPI);
  double eo1 = u, tem5 = 9999.9, sineo1 = 0.0, coseo1 = 0.0;
  for (int k = 0; k < 10 && fabs(tem5) >= 1.0e-12; k++) {
    sineo1 = sin(eo1);
    coseo1 = cos(eo1);
    tem5 = 1.0 - coseo1 * axnl - sineo1 * aynl;
    tem5 = (u - aynl * coseo1 + axnl * sineo1 - eo1) / tem5;
    if (fabs(tem5) >= 0.95) tem5 = tem5 > 0.0 ? 0.95 : -0.95;
    eo1 += tem5;
  }
  const double ecose = axnl * coseo1 + aynl * sineo1, esine = axnl * sineo1 - aynl * coseo1;
  const double el2 = axnl * axnl + aynl * aynl, pl = am * (1.0 - el2);
  if (!isfinite(pl) || pl <= 0.0) return false;

  // Kısa dönemli terimler
  const double rl = am * (1.0 - ecose), rdotl = sqrt(am) * esine / rl, rvdotl = sqrt(pl) / rl;
  const double betal = sqrt(1.0 - el2);
  temp = esine / (1.0 + betal);
  const double sinu = am / rl * (sineo1 - aynl - axnl * temp), cosu = am / rl * (coseo1 - axnl + aynl * temp);
  double su = atan2(sinu, cosu);
  const double sin2u = (cosu + cosu) * sinu, cos2u = 1.0 - 2.0 * sinu * sinu;
  temp = 1.0 / pl;
  const double temp1 = 0.5 * SAT_J2 * temp, temp2 = temp1 * temp;
  const double mrt = rl * (1.0 - 1.5 * temp2 * betal * s.con41) + 0.5 * temp1 * s.x1mth2 * cos2u;
  su = su - 0.25 * temp2 * s.x7thm1 * sin2u;
  const double xnode = nodem + 1.5 * temp2 * cosip * sin2u;
  const double xinc = s.inclo + 1.5 * temp2 * cosip * sinip * cos2u;
  const double mvt = rdotl - nm * temp1 * s.x1mth2 * sin2u / SAT_XKE;
  const double rvdot = rvdotl + nm * temp1 * (s.x1mth2 * cos2u + 1.5 * s.con41) / SAT_XKE;
  if (!isfinite(mrt) || mrt < 1.0) return false;        // uydu düşmüş

  const double sinsu = sin(su), cossu = cos(su), snod = sin(xnode), cnod = cos(xnode), sini = sin(xinc), cosi = cos(xinc);
  const double xmx = -snod * cosi, xmy = cnod * cosi;
  const double ux = xmx * sinsu + cnod * cossu, uy = xmy * sinsu + snod * cossu, uz = sini * sinsu;
  const double vx = xmx * cossu - cnod * sinsu, vy = xmy * cossu - snod * sinsu, vz = sini * cossu;
  const double vk = SAT_RE * SAT_XKE / 60.0;
  r[0] = mrt * ux * SAT_RE; r[1] = mrt * uy * SAT_RE; r[2] = mrt * uz * SAT_RE;
  v[0] = (mvt * ux + rvdot * vx) * vk; v[1] = (mvt * uy + rvdot * vy) * vk; v[2] = (mvt * uz + rvdot * vz) * vk;
  return true;
}

// Greenwich ortalama yıldız zamanı (radyan), Unix zamanından
static double satGmst(double unixTime) {
  const double tut1 = (unixTime / 86400.0 + 2440587.5 - 2451545.0) / 36525.0;
  double sec = -6.2e-6 * tut1 * tut1 * tut1 + 0.093104 * tut1 * tut1 + (876600.0 * 3600.0 + 8640184.812866) * tut1 + 67310.54841;
  double g = fmod(sec * SAT_DEG / 240.0, SAT_TWOPI);
  if (g < 0.0) g += SAT_TWOPI;
  return g;
}


static bool satLookAt(const SatOrbit& s, double unixTime, double obsLatDeg, double obsLonDeg, double obsAltM, SatLook& out) {
  double r[3], v[3];
  if (!satPropagate(s, unixTime, r, v)) return false;
  out.eciX = r[0]; out.eciY = r[1]; out.eciZ = r[2];
  out.sunlit = satIsSunlit(r[0], r[1], r[2], (time_t)unixTime);
  // TEME -> Yer'e bağlı eksenler (Greenwich yıldız zamanı kadar dönme)
  const double g = satGmst(unixTime), cg = cos(g), sg = sin(g);
  const double W = 7.292115e-5;                         // Yer'in dönme hızı (radyan/sn)
  const double x = cg * r[0] + sg * r[1], y = -sg * r[0] + cg * r[1], z = r[2];
  const double vx = cg * v[0] + sg * v[1] + W * y, vy = -sg * v[0] + cg * v[1] - W * x, vz = v[2];
  // Gözlemcinin yeri (WGS-84 elipsoidi)
  const double A = 6378.137, E2 = 6.69437999014e-3;
  const double lat = obsLatDeg * SAT_DEG, lon = obsLonDeg * SAT_DEG, sl = sin(lat), cl = cos(lat);
  const double N = A / sqrt(1.0 - E2 * sl * sl), h = obsAltM / 1000.0;
  const double ox = (N + h) * cl * cos(lon), oy = (N + h) * cl * sin(lon), oz = (N * (1.0 - E2) + h) * sl;
  const double dx = x - ox, dy = y - oy, dz = z - oz;
  // Yerel doğu / kuzey / yukarı bileşenleri
  const double e = -sin(lon) * dx + cos(lon) * dy;
  const double n = -sl * cos(lon) * dx - sl * sin(lon) * dy + cl * dz;
  const double up = cl * cos(lon) * dx + cl * sin(lon) * dy + sl * dz;
  out.rangeKm = sqrt(dx * dx + dy * dy + dz * dz);
  out.elDeg = asin(up / out.rangeKm) / SAT_DEG;
  out.azDeg = atan2(e, n) / SAT_DEG;
  if (out.azDeg < 0.0) out.azDeg += 360.0;
  out.rangeRateKmS = (dx * vx + dy * vy + dz * vz) / out.rangeKm;      // gözlemci bu eksenlerde durağan
  // Uydunun altındaki nokta
  const double p = sqrt(x * x + y * y);
  double la = atan2(z, p * (1.0 - E2)), Nn = A;
  for (int i = 0; i < 5; i++) {
    const double s1 = sin(la);
    Nn = A / sqrt(1.0 - E2 * s1 * s1);
    la = atan2(z + E2 * Nn * s1, p);
  }
  out.subLatDeg = la / SAT_DEG;
  out.subLonDeg = atan2(y, x) / SAT_DEG;
  const double cosLa = cos(la), sinLa = sin(la);
  out.altKm = (fabs(cosLa) > 0.1) ? (p / cosLa - Nn) : (fabs(z) / fmax(1e-6, fabs(sinLa)) - Nn * (1.0 - E2));
  return true;
}


// Geçiş araması binlerce kez yörünge hesabı yapar; ESP32'de bu saniyeler sürer. Arama arka plan
// görevinde çalışırken belirli aralıklarla bu kanca çağrılır ki görev işlemciyi bırakabilsin
// (bırakmazsa bekçi zamanlayıcı 5 saniyede cihazı yeniden başlatır).
static void (*satYieldHook)() = nullptr;
static uint32_t satEvalCount = 0;

static double satElevation(const SatOrbit& s, double t, double lat, double lon, double altM) {
  if (satYieldHook != nullptr && (++satEvalCount & 15) == 0) satYieldHook();
  SatLook k;
  return satLookAt(s, t, lat, lon, altM, k) ? k.elDeg : -90.0;
}

// from anından başlayarak "hours" saat içindeki geçişleri bulur (en çok maxPasses).
// En yüksek noktası minElDeg'in altında kalan geçişler listeye alınmaz.
static int satFindPasses(const SatOrbit& s, double lat, double lon, double altM, uint32_t from, int hours, float minElDeg, SatPass* passes, int maxPasses) {
  const double end = (double)from + hours * 3600.0;
  const double periodS = SAT_TWOPI / s.no * 60.0;       // dolanma süresi (sn)
  int count = 0;
  double t = from, elPrev = satElevation(s, t, lat, lon, altM);
  bool up = elPrev > 0.0, started = up;
  double aos = t;
  while (t < end + 1800.0 && count < maxPasses) {       // süren bir geçiş pencereyi biraz aşabilir
    // Uydu ufkun çok altındayken büyük adımlarla ilerlenir (hesap süresi için);
    // ufka yaklaştıkça adım küçülür ki kısa geçişler kaçmasın.
    // Adımlar alçak yörüngeli (400 km) bir uydunun o yükseklikten ufka en erken ne kadar sürede
    // çıkabileceğine göre seçildi: -50 dereceden -30'a en az ~9 dk, -30'dan ufka ~11 dk, -12'den ~4 dk.
    const double step = up ? 30.0 : elPrev < -50.0 ? 420.0 : elPrev < -30.0 ? 300.0 : elPrev < -12.0 ? 120.0 : 40.0;
    const double tn = t + step, el = satElevation(s, tn, lat, lon, altM);
    if (!up && el > 0.0) {                              // doğuş: 1 saniyeye kadar daralt
      double a = t, b = tn;
      while (b - a > 0.5) { const double m = 0.5 * (a + b); if (satElevation(s, m, lat, lon, altM) > 0.0) b = m; else a = m; }
      aos = b;
      up = true;
      started = false;
    } else if (up && el <= 0.0) {                       // batış
      double a = t, b = tn;
      while (b - a > 0.5) { const double m = 0.5 * (a + b); if (satElevation(s, m, lat, lon, altM) > 0.0) a = m; else b = m; }
      const double los = a;
      // En yüksek an: yükseklik tek tepeli olduğundan üçe bölerek arama
      double lo = aos, hi = los;
      while (hi - lo > 1.0) {
        const double m1 = lo + (hi - lo) / 3.0, m2 = hi - (hi - lo) / 3.0;
        if (satElevation(s, m1, lat, lon, altM) < satElevation(s, m2, lat, lon, altM)) lo = m1; else hi = m2;
      }
      const double tca = 0.5 * (lo + hi);
      SatLook ka, kt, kl;
      if (satLookAt(s, aos, lat, lon, altM, ka) && satLookAt(s, tca, lat, lon, altM, kt) && satLookAt(s, los, lat, lon, altM, kl) &&
          kt.elDeg >= minElDeg && aos < end) {
        SatPass& p = passes[count++];
        p.aos = (uint32_t)(aos + 0.5); p.tca = (uint32_t)(tca + 0.5); p.los = (uint32_t)(los + 0.5);
        p.maxElDeg = (float)kt.elDeg;
        p.azAosDeg = (float)ka.azDeg; p.azTcaDeg = (float)kt.azDeg; p.azLosDeg = (float)kl.azDeg;
        p.inProgress = started;
        p.sunlit = kt.sunlit;
      }
      up = false;
      // Aynı uydu bir sonraki turundan önce yeniden doğamaz: yarım tur ileri atla
      t = los + 0.5 * periodS;
      elPrev = satElevation(s, t, lat, lon, altM);
      if (elPrev > 0.0) { t = los; elPrev = -0.01; }    // (olağan dışı yörünge: atlama yapma)
      if (t >= end) break;
      continue;
    }
    t = tn;
    elPrev = el;
    if (!up && t >= end) break;
  }
  (void)elPrev;
  return count;
}

// "2026-08-29T15:50:02.012064" biçimindeki UTC zamanını Unix zamanına çevirir (hata: 0)
static double satParseEpoch(const char* iso) {
  if (strlen(iso) < 19 || iso[4] != '-' || iso[7] != '-' || iso[10] != 'T' || iso[13] != ':' || iso[16] != ':') return 0.0;
  const int Y = atoi(iso), M = atoi(iso + 5), D = atoi(iso + 8), h = atoi(iso + 11), m = atoi(iso + 14);
  const double sec = strtod(iso + 17, nullptr);
  if (Y < 2000 || M < 1 || M > 12 || D < 1 || D > 31) return 0.0;
  // Takvimden gün sayısına (Howard Hinnant'ın "days from civil" yöntemi)
  const int y = M <= 2 ? Y - 1 : Y;
  const int era = y / 400, yoe = y - era * 400;
  const int doy = (153 * (M + (M > 2 ? -3 : 9)) + 2) / 5 + D - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  const long days = (long)era * 146097L + doe - 719468L;
  return days * 86400.0 + h * 3600.0 + m * 60.0 + sec;
}

// ---------- I2C yardımcıları ----------
static bool i2cProbe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

static bool i2cStart(int sda, int scl) {
  Wire.end();
  Wire.begin(sda, scl, 400000);
  delay(20);
  return i2cProbe(I2C_ADDR_TCA9554);
}

// Kart sürümünü (I2C pinleri) ve takılı ekran kartını (dokunmatik adresi) bul
static void detectBoard() {
  delay(300);                                   // dokunmatik entegresi açılsın

  if (FORCE_BOARD_REV == 14)      { i2cStart(8, 18);  boardRev = 14; }
  else if (FORCE_BOARD_REV == 15) { i2cStart(47, 48); boardRev = 15; }
  else if (i2cStart(47, 48))      { boardRev = 15; }
  else if (i2cStart(8, 18))       { boardRev = 14; }
  else {
    // IO genişletici yanıt vermedi: PSRAM boyutundan tahmin et (R16 = v1.5)
    boardRev = (ESP.getPsramSize() > 8u * 1024u * 1024u) ? 15 : 14;
    if (boardRev == 15) i2cStart(47, 48); else i2cStart(8, 18);
    Serial.println("UYARI: IO genisletici (0x20) bulunamadi, kart surumu tahmin edildi.");
  }

  if (FORCE_SUBBOARD != 0) {
    subBoard = FORCE_SUBBOARD;
  } else {
    for (int i = 0; i < 5 && subBoard == 0; i++) {
      if (i2cProbe(I2C_ADDR_FT5X06))      subBoard = 2;
      else if (i2cProbe(I2C_ADDR_GT1151)) subBoard = 3;
      else delay(100);
    }
    if (subBoard == 0) {
      subBoard = 2;
      Serial.println("UYARI: Dokunmatik bulunamadi, 480x480 (SUB2) varsayildi.");
    }
  }

  Serial.printf("Kart: v1.%d | Ekran: %s | PSRAM: %u MB\n",
                boardRev - 10, subBoard == 3 ? "SUB3 800x480" : "SUB2 480x480",
                (unsigned)(ESP.getPsramSize() / (1024 * 1024)));
}

// ---------- TCA9554 üzerinden 3 telli SPI (yalnızca SUB2 / GC9503) ----------
// 480x480 panelin sürücüsü (GC9503) RGB sinyali almadan önce SPI ile
// ayarlanmak zorunda; SPI hatları ESP32'ye değil IO genişleticiye bağlı.
static uint8_t expOut = 0xFF;

static void expWriteReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(I2C_ADDR_TCA9554);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

static uint8_t expReadReg(uint8_t reg) {
  Wire.beginTransmission(I2C_ADDR_TCA9554);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom((int)I2C_ADDR_TCA9554, 1);
  return Wire.available() ? (uint8_t)Wire.read() : 0xFF;
}

// 9 bit: önce D/C biti (0 = komut, 1 = veri), sonra 8 bit, MSB önce, SPI mod 0
static void lcdSpiWrite9(bool isData, uint8_t value) {
  const uint16_t word = (isData ? 0x100 : 0x000) | value;

  expOut &= ~EXP_LCD_CS;
  expWriteReg(0x01, expOut);
  for (int bit = 8; bit >= 0; bit--) {
    expOut &= ~EXP_LCD_SCK;                               // saat düşük + veri
    if (word & (1 << bit)) expOut |= EXP_LCD_SDA;
    else                   expOut &= ~EXP_LCD_SDA;
    expWriteReg(0x01, expOut);
    expOut |= EXP_LCD_SCK;                                // yükselen kenar
    expWriteReg(0x01, expOut);
  }
  expOut &= ~(EXP_LCD_SCK | EXP_LCD_SDA);
  expWriteReg(0x01, expOut);
  expOut |= EXP_LCD_CS;
  expWriteReg(0x01, expOut);
}

static void lcdCmd(uint8_t cmd, const uint8_t* data, size_t len) {
  lcdSpiWrite9(false, cmd);
  for (size_t i = 0; i < len; i++) lcdSpiWrite9(true, data[i]);
}

// Espressif esp_lcd_gc9503 sürücüsündeki varsayılan başlatma dizisi
// Biçim: komut, veri uzunluğu, veriler...
static const uint8_t GC9503_INIT[] = {
  0xF0, 5, 0x55, 0xAA, 0x52, 0x08, 0x00,
  0xF6, 2, 0x5A, 0x87,
  0xC1, 1, 0x3F,
  0xC2, 1, 0x0E,
  0xC6, 1, 0xF8,
  0xC9, 1, 0x10,
  0xCD, 1, 0x25,
  0xF8, 1, 0x8A,
  0xAC, 1, 0x45,
  0xA0, 1, 0xDD,
  0xA7, 1, 0x47,
  0xFA, 4, 0x00, 0x00, 0x00, 0x04,
  0x86, 4, 0x99, 0xA3, 0xA3, 0x51,
  0xA3, 1, 0xEE,
  0xFD, 3, 0x3C, 0x3C, 0x00,
  0x71, 1, 0x48,
  0x72, 1, 0x48,
  0x73, 2, 0x00, 0x44,
  0x97, 1, 0xEE,
  0x83, 1, 0x93,
  0x9A, 1, 0x72,
  0x9B, 1, 0x5A,
  0x82, 2, 0x2C, 0x2C,
  0x6D, 32, 0x00, 0x1F, 0x19, 0x1A, 0x10, 0x0E, 0x0C, 0x0A, 0x02, 0x07, 0x1E,
            0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E,
            0x08, 0x01, 0x09, 0x0B, 0x0D, 0x0F, 0x1A, 0x19, 0x1F, 0x00,
  0x64, 16, 0x38, 0x05, 0x01, 0xDB, 0x03, 0x03, 0x38, 0x04, 0x01, 0xDC, 0x03,
            0x03, 0x7A, 0x7A, 0x7A, 0x7A,
  0x65, 16, 0x38, 0x03, 0x01, 0xDD, 0x03, 0x03, 0x38, 0x02, 0x01, 0xDE, 0x03,
            0x03, 0x7A, 0x7A, 0x7A, 0x7A,
  0x66, 16, 0x38, 0x01, 0x01, 0xDF, 0x03, 0x03, 0x38, 0x00, 0x01, 0xE0, 0x03,
            0x03, 0x7A, 0x7A, 0x7A, 0x7A,
  0x67, 16, 0x30, 0x01, 0x01, 0xE1, 0x03, 0x03, 0x30, 0x02, 0x01, 0xE2, 0x03,
            0x03, 0x7A, 0x7A, 0x7A, 0x7A,
  0x68, 13, 0x00, 0x08, 0x15, 0x08, 0x15, 0x7A, 0x7A, 0x08, 0x15, 0x08, 0x15,
            0x7A, 0x7A,
  0x60, 8, 0x38, 0x08, 0x7A, 0x7A, 0x38, 0x09, 0x7A, 0x7A,
  0x63, 8, 0x31, 0xE4, 0x7A, 0x7A, 0x31, 0xE5, 0x7A, 0x7A,
  0x69, 7, 0x04, 0x22, 0x14, 0x22, 0x14, 0x22, 0x08,
  0x6B, 1, 0x07,
  0x7A, 2, 0x08, 0x13,
  0x7B, 2, 0x08, 0x13,
};

// Gama tablosu: 0xD1..0xD6 komutlarının altısına da aynı 52 bayt gönderilir
static const uint8_t GC9503_GAMMA[52] = {
  0x00, 0x00, 0x00, 0x04, 0x00, 0x12, 0x00, 0x18, 0x00, 0x21, 0x00, 0x2A, 0x00,
  0x35, 0x00, 0x47, 0x00, 0x56, 0x00, 0x90, 0x00, 0xE5, 0x01, 0x68, 0x01, 0xD5,
  0x01, 0xD7, 0x02, 0x36, 0x02, 0xA6, 0x02, 0xEE, 0x03, 0x48, 0x03, 0xA0, 0x03,
  0xBA, 0x03, 0xC5, 0x03, 0xD0, 0x03, 0xE0, 0x03, 0xEA, 0x03, 0xFA, 0x03, 0xFF,
};

// Yaklaşık 2-3 saniye sürer (her SPI biti iki I2C yazması demek)
static void initGC9503() {
  // Yeni SUB2 kartlarında panel başlatılmadan önce VSYNC yüksek olmalı
  pinMode(PIN_LCD_VSYNC, OUTPUT);
  digitalWrite(PIN_LCD_VSYNC, HIGH);

  // Genişleticinin yalnızca IO1..IO3 pinlerini çıkış yap, diğerlerine dokunma
  expOut = expReadReg(0x01);
  expOut = (expOut | EXP_LCD_CS) & ~(EXP_LCD_SCK | EXP_LCD_SDA);
  expWriteReg(0x01, expOut);
  expWriteReg(0x03, expReadReg(0x03) & ~(EXP_LCD_CS | EXP_LCD_SCK | EXP_LCD_SDA));

  lcdCmd(0x01, nullptr, 0);                       // yazılımsal reset
  delay(120);

  const uint8_t madctl = 0x10;                    // RGB sırası
  const uint8_t colmod = 0x60;                    // BSP ile aynı (RGB666 modu)
  lcdCmd(0xB1, &madctl, 1);
  lcdCmd(0x3A, &colmod, 1);

  for (size_t i = 0; i < sizeof(GC9503_INIT);) {
    const uint8_t cmd = GC9503_INIT[i++];
    const uint8_t len = GC9503_INIT[i++];
    lcdCmd(cmd, &GC9503_INIT[i], len);
    i += len;
  }
  for (uint8_t cmd = 0xD1; cmd <= 0xD6; cmd++) {
    lcdCmd(cmd, GC9503_GAMMA, sizeof(GC9503_GAMMA));
  }

  lcdCmd(0x11, nullptr, 0);                       // uykudan çık
  delay(120);
  lcdCmd(0x29, nullptr, 0);                       // ekranı aç
  delay(20);
}

// ---------- Dokunmatik (FT5x06, yalnızca SUB2) ----------
static void touchWriteReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(I2C_ADDR_FT5X06);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// Espressif'in FT5x06 sürücüsünün açılışta yazdığı eşik ve süre değerleri
static void touchInit() {
  touchWriteReg(0x80, 70);    // geçerli dokunma eşiği
  touchWriteReg(0x81, 60);    // tepe algılama eşiği
  touchWriteReg(0x82, 16);    // odak eşiği
  touchWriteReg(0x83, 60);    // yüzeyde su varken eşik
  touchWriteReg(0x84, 10);    // sıcaklık telafisi eşiği
  touchWriteReg(0x85, 20);    // fark eşiği
  touchWriteReg(0x87, 2);     // "izleme" durumuna geçiş süresi (sn)
  touchWriteReg(0x88, 12);    // etkin durumda tarama aralığı (ms)
  touchWriteReg(0x89, 40);    // izleme durumunda tarama aralığı (ms)
}

// ---------- Dokunmatik (GT1151, SUB3 800x480) ----------
static bool gt1151WriteReg16(uint16_t reg, uint8_t val) {
  Wire.beginTransmission(I2C_ADDR_GT1151);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)(reg & 0xFF));
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool gt1151ReadReg16(uint16_t reg, uint8_t* dst, size_t n) {
  Wire.beginTransmission(I2C_ADDR_GT1151);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)(reg & 0xFF));
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)I2C_ADDR_GT1151, (int)n) != (int)n) return false;
  for (size_t i = 0; i < n; i++) dst[i] = (uint8_t)Wire.read();
  return true;
}

static void touchInitGt1151() {
  gt1151WriteReg16(0x814E, 0x00); // clear any pending touch status latch
}

static bool touchReadGt1151(int& x, int& y) {
  uint8_t status = 0;
  if (!gt1151ReadReg16(0x814E, &status, 1)) return false;
  if ((status & 0x80) == 0) return false;
  const uint8_t n = status & 0x0F;
  bool ok = false;
  if (n >= 1 && n <= 5) {
    uint8_t b[4];
    if (gt1151ReadReg16(0x8150, b, 4)) {
      x = (int)((uint16_t)b[0] | ((uint16_t)b[1] << 8));
      y = (int)((uint16_t)b[2] | ((uint16_t)b[3] << 8));
      ok = (x >= 0 && x < 800 && y >= 0 && y < 480);
    }
  }
  gt1151WriteReg16(0x814E, 0x00); // clear status so GT1151 latches next touch
  return ok;
}

// Ekrana dokunuluyorsa true döner ve ilk parmağın piksel konumunu verir.
// SUB2: FT5x06 (0x02 sayım, 0x03-0x06 X/Y). SUB3: GT1151 (0x814E/0x8150).
static bool touchRead(int& x, int& y) {
  if (subBoard == 3) return touchReadGt1151(x, y);
  Wire.beginTransmission(I2C_ADDR_FT5X06);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)I2C_ADDR_FT5X06, 5) != 5) return false;
  uint8_t b[5];
  for (int i = 0; i < 5; i++) b[i] = (uint8_t)Wire.read();
  const uint8_t n = b[0] & 0x0F;
  if (n < 1 || n > 5) return false;
  x = ((b[1] & 0x0F) << 8) | b[2];
  y = ((b[3] & 0x0F) << 8) | b[4];
  return x < 480 && y < 480;
}

// ============================================================================
// [3] VERİ MODELİ ve COĞRAFİ HESAPLAR
// ============================================================================
const int NO_VALUE = -99999;      // sayısal alan veride yok
const int ALT_UNKNOWN = NO_VALUE; // bilinmeyen irtifa (negatif barometrik irtifayla çakışmaz)

struct AircraftPoint {
  // Radar ve liste için
  float distanceKm;
  float bearingDeg;
  int   altitudeFt;       // ALT_UNKNOWN: bilinmiyor
  bool  onGround;
  float speedKt;
  float trackDeg;         // < 0: bilinmiyor
  char  flight[10];       // gösterilen ad: çağrı adı, yoksa tescil, o da yoksa ICAO kodu
  char  typeCode[6];      // B738, A21N ...

  // Ayrıntı sayfası için (veride yoksa boş ya da NO_VALUE)
  char  hex[8];           // ICAO 24 bit adresi veya 7 karakter ~xxxxxx TIS-B kimliği
  char  callsign[9];      // çağrı adı (THY3KC)
  char  reg[10];          // tescil (TC-LSZ)
  char  desc[36];         // tip açıklaması (AIRBUS A-321neo)
  char  owner[26];        // sahibi / işletmecisi (her uçakta gelmez)
  char  squawk[5];        // transponder kodu
  char  category[3];      // A1..A7, B1.. : uçak sınıfı
  char  emergency[10];    // "none" dışında bir şeyse acil durum bildirimi
  int   vertRateFpm;      // dikey hız, ft/dk (+ tırmanış)
  int   selAltFt;         // otopilota girilen hedef irtifa
  int   iasKt;            // gösterge hava hızı
  float mach;             // < 0: yok
  int   windDir, windKt;  // uçağın ölçtüğü rüzgâr
  int   oatC;             // dış hava sıcaklığı
  float lat, lon;
  float posAgeS;          // konum, veri alındığında kaç saniyelikti (999: bilinmiyor)
  float seenS;            // son mesajdan bu yana geçen süre (sn); < 0: yok
  float rssi;             // sinyal gücü (dB); 0: yok
  int   year;             // üretim yılı; 0: yok
  bool  military;

  // Zamanlama (veri uygulanırken doldurulur)
  uint32_t dataMs;        // bu kayıttaki konumun geçerli olduğu an (millis)
  uint32_t lastRealMs;    // uçaktan en son gerçek veri alınan an
  bool     coasting;      // veride artık yok; konumu hız ve rotadan tahmin ediliyor
  uint8_t  src;           // 0: ADS-B; AC_SRC_OGN: planör vb. (Open Glider Network); AC_SRC_SONDE: balon (SondeHub) (66_planor_balon.ino)
};
enum { AC_SRC_ADSB = 0, AC_SRC_OGN = 1, AC_SRC_SONDE = 2 };

const int MAX_PLANES = 120;     // Kalabalık bölgede en yakın 120 uçak tutulur

// Dahili RAM dar (tuval, WiFi ve TLS orada); büyük diziler PSRAM'de durur ve
// setup'ta allocPlaneBuffers() ile ayrılır.
AircraftPoint* planes = nullptr;
int  planeCount = 0;
bool apiOk  = false;

// Acil durum kodu (7500 kaçırılma, 7600 telsiz arızası, 7700 genel) ya da "emergency" alanı dolu uçak
static bool squawkEmergency(const char* squawk, const char* emergency) {
  return (emergency[0] && strcmp(emergency, "none") != 0) ||
         strcmp(squawk, "7500") == 0 || strcmp(squawk, "7600") == 0 || strcmp(squawk, "7700") == 0;
}
static bool     acEmgActive = false;                    // radarda acil durum uçağı alarmı (APRS alarmıyla aynı ayar)
static uint32_t acEmgStartMs = 0;
static char     acEmgHex[8] = "", acEmgText[16] = "";   // ör. "7700 THY123"
bool wifiOk = false;
static bool wifiSetupActive = false;     // kurulum ekranlarındayken veri çekilmez
static bool wifiMetered = false;         // bağlı ağ "DATA SAVER" işaretli: karo indirme ve DMR durur, radar seyrek yenilenir
bool haveResult = false;          // ilk cevap (iyi ya da kötü) geldi mi?
const int ERR_JSON = -1000;
int  apiError = 0;                // son hata: HTTP kodu, < 0 bağlantı hatası, ERR_JSON
const char* sourceName = "";      // verinin geldiği servis (ekranda gösterilir)
volatile bool fetchInProgress = false;

// ---------- Çalışma ayarları: menüden değişir, cihazda saklanır ----------
double homeLat = HOME_LAT;                // radarın merkezi
double homeLon = HOME_LON;
char   homeName[17] = "";
char   adsbLocalUrl[96] = "";             // isteğe bağlı yerel LAN dump1090/readsb URL'si

// Radar hızlı filtresi
enum { RFILT_ALL = 0, RFILT_MIL, RFILT_EMG, RFILT_LOW, RFILT_HIGH, RFILT_COUNT };
static const char* const RFILT_LABEL[RFILT_COUNT] = {"ALL", "MIL", "EMG", "LOW<10k", "HI>10k"};
static uint8_t radarFilter = RFILT_ALL;
static bool planeMatchesFilter(const AircraftPoint& p) {
  switch (radarFilter) {
    case RFILT_MIL:  return p.military;
    case RFILT_EMG:  return squawkEmergency(p.squawk, p.emergency);
    case RFILT_LOW:  return p.altitudeFt != ALT_UNKNOWN && p.altitudeFt < 10000;
    case RFILT_HIGH: return !p.onGround && p.altitudeFt != ALT_UNKNOWN && p.altitudeFt >= 10000;
    default:         return true;
  }
}

// Menzil basamakları: mesafe birimi km iken birincisi, NM iken ikincisi geçerli
const int RANGE_STEPS = 7;
const int RANGE_KM[RANGE_STEPS] = {25, 50, 100, 150, 200, 300, 400};
const int RANGE_NM[RANGE_STEPS] = {15, 25, 50, 75, 100, 150, 200};
int     rangeIdx = 2;
uint8_t unitDist = 0;                     // 0: km,  1: deniz mili (NM)
uint8_t unitAlt  = 0;                     // 0: ft,  1: m
uint8_t unitSpd  = 0;                     // 0: kt,  1: km/h
float   rangeKm  = 100.0f;                // radar yarıçapı (km); updateRangeKm() hesaplar

static int  rangeInUnit()   { return unitDist ? RANGE_NM[rangeIdx] : RANGE_KM[rangeIdx]; }
static void updateRangeKm() { rangeKm = unitDist ? RANGE_NM[rangeIdx] * 1.852f : (float)RANGE_KM[rangeIdx]; }

// Dosyanın başındaki sabitlerden başlangıç değerlerini kurar
static void initDefaultSettings() {
  snprintf(homeName, sizeof(homeName), "%s", HOME_NAME);
  rangeIdx = 0;
  for (int i = 1; i < RANGE_STEPS; i++) {               // RADAR_RANGE_KM'ye en yakın basamak
    if (fabsf(RANGE_KM[i] - RADAR_RANGE_KM) < fabsf(RANGE_KM[rangeIdx] - RADAR_RANGE_KM)) rangeIdx = i;
  }
  updateRangeKm();
}

// Değerleri seçili birimle yazıya çevirir
static void fmtDistance(char* buf, size_t n, float km) {
  snprintf(buf, n, "%d%s", (int)(unitDist ? km / 1.852f : km), unitDist ? "nm" : "km");
}
static void fmtAltitude(char* buf, size_t n, int altitudeFt) {
  if (unitAlt) snprintf(buf, n, "%dm", (int)lroundf(altitudeFt * 0.3048f));
  else         snprintf(buf, n, "%dft", altitudeFt);
}
static void fmtSpeed(char* buf, size_t n, float kt) {
  if (unitSpd) snprintf(buf, n, "%dkmh", (int)lroundf(kt * 1.852f));
  else         snprintf(buf, n, "%dkt", (int)kt);
}

// ---------- Radar görünümü ayarları (menüden değişir) ----------
// Etiketler: tarama çizgisi geçtikten sonra uçağın ve yazısının ne kadar kaldığı
enum { LABELS_SHORT = 0, LABELS_LONG, LABELS_ALWAYS };
uint8_t labelMode    = LABELS_LONG;
bool    showTrails   = true;              // uçakların arkasında iz noktaları
bool    smoothMotion = true;              // güncellemeler arasında konumu hız ve rotadan tahmin et

// ---------- İzler: önceki güncellemelerde bildirilen konumlar ----------
// Merkeze göre km cinsinden saklanır (x: doğu, y: kuzey); böylece menzil ya da
// ekran yönü değişse de geçerli kalır.
const int TRAIL_POINTS = 8;
struct Trail {
  uint8_t n;
  float   x[TRAIL_POINTS];
  float   y[TRAIL_POINTS];
};
Trail* trails     = nullptr;              // planes[] ile aynı sırada (PSRAM)
Trail* trailsNext = nullptr;              // veri uygulanırken kullanılan geçici dizi

char     trackHex[8] = "";                // radarda vurgulanan (izlenen) uçağın ICAO kodu
int      trackIdx = -1;                   // onun planes[] içindeki yeri; yoksa -1

// Verilerden düşen uçak bu süre boyunca tahmini konumuyla gösterilmeye devam eder.
// Gönüllü ağların kapsaması her yerde kesintisiz değildir; uçak alıcıların
// görüş alanından çıkınca veriden de kaybolur.
const uint32_t COAST_MS = 90000;

static void findTrackedPlane() {
  trackIdx = -1;
  if (!trackHex[0]) return;
  for (int i = 0; i < planeCount; i++) {
    if (strcmp(planes[i].hex, trackHex) == 0) { trackIdx = i; break; }
  }
}

// UTF-8 yazıyı yerleşik fontun gösterebildiği ASCII'ye indirger (Malmö -> Malmo)
static void asciiFold(char* dst, size_t dstSize, const char* src) {
  static const char* const T_C3 = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  static const char* const T_C4 = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlL";
  static const char* const T_C5 = "lLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
  size_t n = 0;
  const unsigned char* u = (const unsigned char*)src;
  while (*u && n + 1 < dstSize) {
    if (*u < 0x80) {
      dst[n++] = (char)*u++;
    } else if ((*u == 0xC3 || *u == 0xC4 || *u == 0xC5) && (u[1] & 0xC0) == 0x80) {
      const char* table = (*u == 0xC3) ? T_C3 : (*u == 0xC4) ? T_C4 : T_C5;
      dst[n++] = table[u[1] & 0x3F];
      u += 2;
    } else {
      dst[n++] = '?';                                   // tanınmayan harf
      u++;
      while ((*u & 0xC0) == 0x80) u++;                  // devam baytlarını atla
    }
  }
  dst[n] = '\0';
}

// ---------- APRS: istasyon tablosu ve paket çözücü ----------
// APRS-IS'ten gelen her satır "KAYNAK>HEDEF,YOL:bilgi" biçimindedir. Konum;
// düz yazı (4903.50N/07201.75W), sıkıştırılmış (base-91) ya da Mic-E (enlem
// hedef adresine gizlenmiş) biçiminde gelebilir. Nesne (;) ve öğe ()) paketleri
// başka bir şeyin konumunu bildirir; } ile başlayanlar başka ağdan aktarılmış
// paketi sarar.
struct AprsStation {
  char     name[10];        // çağrı işareti ya da nesne adı
  char     from[10];        // nesneyse onu bildiren istasyon
  float    lat, lon;
  char     symTable, symCode;
  int16_t  course;          // derece; -1: yok
  float    speedKmh;        // < 0: yok
  int      altM;            // NO_VALUE: yok
  char     comment[48];
  char     status[48];
  uint32_t heardMs;         // en son duyulduğu an (millis)
  uint16_t packets;
  bool     isObject;
  bool     emergency;       // son konum paketi Mic-E "Emergency" durumunu taşıyordu
  bool     hasWx;           // hava istasyonu ölçümleri
  float    tempC, windKmh, gustKmh, pressureHpa, rainMm, rain24Mm, rainMidMm;
  int16_t  humidity, windDir;
  float    mx, my;          // haritadaki yeri: Web Mercator, 0..1
};

const int MAX_STATIONS = 200;
AprsStation* stations = nullptr;          // PSRAM'de; allocPlaneBuffers() ayırır
int stationCount = 0;

// Çözücünün son satırdan çıkardıkları
struct AprsParsed {
  char  name[10], from[10];
  bool  hasPos, isObject, killed, isStatus, hasWx;
  float lat, lon;
  char  symTable, symCode;
  int   course;
  float speedKmh;
  int   altM;
  char  text[72];           // yorum, durum yazısı ya da mesaj metni
  float tempC, windKmh, gustKmh, pressureHpa, rainMm, rain24Mm, rainMidMm;
  int   humidity, windDir;
  bool  isMessage, isAck, isRej;      // mesaj; alındı (ack) ya da ret (rej) cevabı
  char  msgTo[10];          // mesajın alıcısı
  char  msgId[12];          // mesaj numarası (yoksa boş); "MS}01" gibi yanıt-alındı da olabilir
  int   micMsg;             // Mic-E durum kodu 0..7 (0: Emergency, 1: Priority ... 7: Off Duty); yoksa -1
};
AprsParsed aprsP;

// APRS-IS giriş kodu: çağrı işaretinden (SSID hariç) hesaplanan, herkesçe bilinen
// bir sağlama toplamı. Bu kodla girilince sunucu bağlantıyı "verified" sayar;
// kullanıcı etkinleştirirse konum bildirimi (beacon) ve mesaj gönderimine izin verir.
static int aprsPasscode(const char* call) {
  uint16_t hash = 0x73e2;
  for (int i = 0; call[i] != '\0' && call[i] != '-'; i++) {
    const uint16_t c = (uint16_t)toupper((unsigned char)call[i]);
    hash ^= (i % 2 == 0) ? (uint16_t)(c << 8) : c;
  }
  return hash & 0x7fff;
}

// ---- Gönderilen paketler ----
// Hedef alanı yazılımı tanıtır; APZ ile başlayanlar deneysel yazılımlara ayrılmıştır.
#define APRS_TOCALL "APZEVB"

// Yazıyı pakete konabilecek hale getirir: yalnızca yazdırılabilir ASCII; | ve ~
// APRS'te özel anlam taşıdığı için atılır. keepTrail=true ise sondaki boşluk korunur (ör. WTSAPP "@alias ").
static void aprsCleanText(char* dst, size_t dstSize, const char* src, bool keepTrail) {
  size_t n = 0;
  for (; *src && n + 1 < dstSize; src++) {
    const unsigned char c = (unsigned char)*src;
    if (c >= 32 && c < 127 && c != '|' && c != '~') dst[n++] = (char)c;
  }
  if (!keepTrail) while (n > 0 && dst[n - 1] == ' ') n--;
  dst[n] = '\0';
}

// Enlemi "DDMM.mmN", boylamı "DDDMM.mmE" biçiminde yazar. ambiguity: gizlenecek
// basamak sayısı (0: tam, 1: 0,1 dakika, 2: 1 dakika = yaklaşık 1-2 km). Gizlenen
// basamakların yerine boşluk konur ve değer yuvarlanmaz, aşağı kesilir; böylece
// gerçek konum bildirilen kutunun içinde kalır.
static void aprsFormatCoord(char* out, size_t outSize, double value, bool isLat, int ambiguity) {
  const char hemi = isLat ? (value < 0 ? 'S' : 'N') : (value < 0 ? 'W' : 'E');
  const double a = fabs(value);
  long t = (long)(ambiguity > 0 ? floor(a * 6000.0) : floor(a * 6000.0 + 0.5));   // yüzde bir dakika
  const long maxT = (isLat ? 90L : 180L) * 6000L;
  if (t > maxT) t = maxT;
  char digits[20];
  if (isLat) snprintf(digits, sizeof(digits), "%02d%02d.%02d", (int)(t / 6000), (int)((t % 6000) / 100), (int)(t % 100));
  else       snprintf(digits, sizeof(digits), "%03d%02d.%02d", (int)(t / 6000), (int)((t % 6000) / 100), (int)(t % 100));
  const size_t n = strlen(digits);
  for (int k = 0; k < ambiguity && k < 2; k++) digits[n - 1 - k] = ' ';
  snprintf(out, outSize, "%s%c", digits, hemi);
}

// Sabit istasyon konum paketi, ör. "TA1ABC>APZEVB,TCPIP*:!4101.  N/02858.  E-yorum"
static void aprsBuildPosition(char* out, size_t outSize, const char* call, double lat, double lon, char symTable, char symCode, const char* comment, int ambiguity) {
  char la[24], lo[24], text[44];
  aprsFormatCoord(la, sizeof(la), lat, true, ambiguity);
  aprsFormatCoord(lo, sizeof(lo), lon, false, ambiguity);
  aprsCleanText(text, sizeof(text), comment);
  // "=" mesaj alabilen istasyon demektir
  snprintf(out, outSize, "%.9s>" APRS_TOCALL ",TCPIP*:=%s%c%s%c%s\r\n", call, la, symTable, lo, symCode, text);
}

// Mesaj paketi, ör. "TA1ABC>APZEVB,TCPIP*::TA2XYZ   :merhaba{12". Alıcı 9 karaktere
// boşlukla tamamlanır; numara verilirse karşı taraf alındı (ack) yollar.
static void aprsBuildMessage(char* out, size_t outSize, const char* call, const char* to, const char* text, const char* id) {
  char clean[70];
  size_t n = 0;
  for (; *text && n + 1 < sizeof(clean) - 2; text++) {  // { | ~ mesaj metninde kullanılamaz
    const unsigned char c = (unsigned char)*text;
    if (c >= 32 && c < 127 && c != '{' && c != '|' && c != '~') clean[n++] = (char)c;
  }
  clean[n] = '\0';
  if (id && id[0]) snprintf(out, outSize, "%.9s>" APRS_TOCALL ",TCPIP*::%-9.9s:%.67s{%.5s\r\n", call, to, clean, id);
  else             snprintf(out, outSize, "%.9s>" APRS_TOCALL ",TCPIP*::%-9.9s:%.67s\r\n", call, to, clean);
}

// Gelen mesaja alındı cevabı, ör. "TA1ABC>APZEVB,TCPIP*::TA2XYZ   :ack12"
static void aprsBuildAck(char* out, size_t outSize, const char* call, const char* to, const char* id) {
  snprintf(out, outSize, "%.9s>" APRS_TOCALL ",TCPIP*::%-9.9s:ack%.11s\r\n", call, to, id);
}

// Durum yazısı paketi, ör. "TA1ABC>APZEVB,TCPIP*:>QRV 145.500"
static void aprsBuildStatus(char* out, size_t outSize, const char* call, const char* status) {
  char text[64];
  aprsCleanText(text, sizeof(text), status);
  snprintf(out, outSize, "%.9s>" APRS_TOCALL ",TCPIP*:>%s\r\n", call, text);
}

// Mesaj numarası geçerli mi: 1-5 harf ya da rakam. Yanıt-alındı biçiminde
// arkasından "}" ve karşı tarafın onayladığı numara gelebilir ("MS}01").
// Alındı / ret paketindeki numara: bazı yazılımlar (ör. ANSRVR üzerinden gelen iletilere verilen cevaplar)
// harf-rakam dışı baytlar kullanır. Boşluksuz 1-5 karakter, isteğe bağlı "}" + en çok 5 karakter kabul edilir.
static bool aprsControlMsgId(const char* s) {
  size_t n = 0;
  while (s[n] && s[n] != ' ' && s[n] != '}' && s[n] != '{') n++;
  if (n < 1 || n > 5) return false;
  if (s[n] == '\0') return true;
  if (s[n] != '}') return false;
  size_t k = 0;
  while (s[n + 1 + k] && s[n + 1 + k] != ' ' && s[n + 1 + k] != '{' && s[n + 1 + k] != '}') k++;
  return k <= 5 && s[n + 1 + k] == '\0';
}

static bool aprsValidMsgId(const char* s) {
  size_t n = 0;
  while (isalnum((unsigned char)s[n])) n++;
  if (n < 1 || n > 5) return false;
  if (s[n] == '\0') return true;
  if (s[n] != '}') return false;
  size_t k = 0;
  while (isalnum((unsigned char)s[n + 1 + k])) k++;
  return k <= 5 && s[n + 1 + k] == '\0';
}

static bool aprsDigits(const char* s, int n) {
  for (int i = 0; i < n; i++) {
    if (s[i] < '0' || s[i] > '9') return false;
  }
  return true;
}

static int aprsInt(const char* s, int n) {
  int v = 0;
  for (int i = 0; i < n; i++) v = v * 10 + (s[i] - '0');
  return v;
}

// Yazıyı kırpar, yazdırılamayan karakterleri atar ve aprsP.text'e koyar
static void aprsSetText(const char* s) {
  char folded[160];
  asciiFold(folded, sizeof(folded), s);                 // aksanlı harfler yalın karşılıklarına
  s = folded;
  while (*s == ' ') s++;
  size_t n = 0;
  for (; *s && *s != '\r' && *s != '\n' && n + 1 < sizeof(aprsP.text); s++) {
    const unsigned char c = (unsigned char)*s;
    if (c >= 32 && c < 127) aprsP.text[n++] = (char)c;
  }
  while (n > 0 && aprsP.text[n - 1] == ' ') n--;
  aprsP.text[n] = '\0';
}

// Hava durumu alanları: gGGG tTTT rRRR pPPP PPPP hHH bBBBBB (ve cCCC sSSS; b/t/r/p/P/h sonrası sSSS kar yağışıdır)
// Değerler İngiliz birimleriyle gelir; metrik birimlere çevrilir.
static const char* aprsParseWeather(const char* s) {
  bool seenPostWind = false;
  for (;;) {
    const char k = *s;
    int len = 3;
    if (k == 'h') len = 2;
    else if (k == 'b') len = 5;
    else if (k != 'c' && k != 's' && k != 'g' && k != 't' && k != 'r' && k != 'p' && k != 'P') break;
    // Değer rakam olabilir, bilinmiyorsa nokta ya da boşlukla doldurulur; sıcaklık eksi olabilir
    bool known = true, valid = true;
    for (int i = 1; i <= len; i++) {
      const char c = s[i];
      if (c == '.' || c == ' ') known = false;
      else if (!((c >= '0' && c <= '9') || (c == '-' && i == 1 && k == 't'))) { valid = false; break; }
    }
    if (!valid) break;
    if (k == 'g' || k == 't' || k == 'r' || k == 'p' || k == 'P' || k == 'h' || k == 'b') seenPostWind = true;
    if (known) {
      const int v = (s[1] == '-') ? -aprsInt(s + 2, len - 1) : aprsInt(s + 1, len);
      aprsP.hasWx = true;
      if (k == 'c')      aprsP.windDir = v;
      else if (k == 's') { if (!seenPostWind && aprsP.windKmh < -900.0f) aprsP.windKmh = v * 1.609344f; }
      else if (k == 'g') aprsP.gustKmh = v * 1.609344f;
      else if (k == 't') aprsP.tempC = (v - 32) / 1.8f;
      else if (k == 'r') aprsP.rainMm = v * 0.254f;
      else if (k == 'p') aprsP.rain24Mm = v * 0.254f;
      else if (k == 'P') aprsP.rainMidMm = v * 0.254f;
      else if (k == 'h') aprsP.humidity = (v == 0) ? 100 : v;
      else if (k == 'b') { if (v >= 0 && v <= 65535) aprsP.pressureHpa = v / 10.0f; }
    }
    s += len + 1;
  }
  return s;
}

// Konumdan sonraki bölüm: yön/hız, irtifa (/A=), hava durumu ve yorum
static void aprsParseExtension(const char* s) {
  int a = -1, b = -1;                                   // "CCC/SSS": yön / hız
  bool pair = false;
  if (strlen(s) >= 7 && s[3] == '/') {
    pair = true;
    for (int i = 0; i < 7; i++) {                       // bilinmeyen değer nokta ya da boşlukla gelir
      if (i != 3 && !((s[i] >= '0' && s[i] <= '9') || s[i] == '.' || s[i] == ' ')) pair = false;
    }
    if (pair) {
      if (aprsDigits(s, 3))     a = aprsInt(s, 3);
      if (aprsDigits(s + 4, 3)) b = aprsInt(s + 4, 3);
      s += 7;
    }
  }
  if (!pair && (strncmp(s, "PHG", 3) == 0 || strncmp(s, "RNG", 3) == 0) && strlen(s) >= 7) {
    s += 7;                                             // anten gücü / menzil bilgisi: gösterilmiyor
  }
  if (aprsP.symCode == '_') {
    if (a >= 0) aprsP.windDir = a;                      // hava istasyonu: CCC/SSS rüzgâr yön/hızıdır (mph)
    if (b >= 0) aprsP.windKmh = b * 1.609344f;
    if (a >= 0 || b >= 0) aprsP.hasWx = true;
    s = aprsParseWeather(s);
  } else if (a >= 0 && b >= 0) {                        // hareketli istasyon: yön / hız (knot)
    aprsP.course = a % 360;
    aprsP.speedKmh = b * 1.852f;
  }

  // İrtifa yorumun herhangi bir yerinde "/A=001234" (fit) olarak geçebilir
  char tmp[96];
  snprintf(tmp, sizeof(tmp), "%.95s", s);
  char* alt = strstr(tmp, "/A=");
  if (alt && (aprsDigits(alt + 3, 6) || (alt[3] == '-' && aprsDigits(alt + 4, 5)))) {
    const int feet = (alt[3] == '-') ? -aprsInt(alt + 4, 5) : aprsInt(alt + 3, 6);
    aprsP.altM = (int)lroundf(feet * 0.3048f);
    memmove(alt, alt + 9, strlen(alt + 9) + 1);
  }
  aprsSetText(tmp);
}

// Simge tablosu karakteri geçerli mi: / birincil, \\ ikincil, harf ya da rakam bindirme
static bool aprsValidTable(char c) {
  return c == '/' || c == '\\' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'j') || (c >= '0' && c <= '9');
}

// Düz ya da sıkıştırılmış konum. Başarılıysa true.
static bool aprsParsePosition(const char* p) {
  const size_t len = strlen(p);

  // Düz: DDMM.mmN + tablo + DDDMM.mmE + simge
  if (len >= 19 && p[4] == '.' && p[14] == '.' && (p[7] == 'N' || p[7] == 'S') && (p[17] == 'E' || p[17] == 'W')) {
    char b[20];
    memcpy(b, p, 19);
    b[19] = '\0';
    // Konum belirsizliği: sondaki basamaklar boşlukla gelir; aralığın ortası alınır
    bool first = true;
    for (int i = 2; i < 7; i++) {
      if (b[i] == ' ') { b[i] = first ? (i == 2 ? '3' : '5') : '0'; first = false; }
    }
    first = true;
    for (int i = 12; i < 17; i++) {
      if (b[i] == ' ') { b[i] = first ? (i == 12 ? '3' : '5') : '0'; first = false; }
    }
    if (!aprsDigits(b, 4) || !aprsDigits(b + 5, 2) || !aprsDigits(b + 9, 5) || !aprsDigits(b + 15, 2)) return false;
    if (!aprsValidTable(b[8])) return false;
    const float lat = aprsInt(b, 2) + (aprsInt(b + 2, 2) + aprsInt(b + 5, 2) / 100.0f) / 60.0f;
    const float lon = aprsInt(b + 9, 3) + (aprsInt(b + 12, 2) + aprsInt(b + 15, 2) / 100.0f) / 60.0f;
    if (lat > 90.0f || lon > 180.0f) return false;
    aprsP.lat = (b[7] == 'S') ? -lat : lat;
    aprsP.lon = (b[17] == 'W') ? -lon : lon;
    aprsP.symTable = b[8];
    aprsP.symCode  = b[18];
    aprsP.hasPos = true;
    aprsParseExtension(p + 19);
    return true;
  }

  // Sıkıştırılmış: tablo + 4 enlem + 4 boylam + simge + 2 (yön/hız ya da irtifa) + tür
  // (Sıkıştırılmış biçimde rakam bindirmeler a-j harfleriyle gönderilir; rakamla başlamaz.)
  if (len < 13 || !aprsValidTable(p[0]) || (p[0] >= '0' && p[0] <= '9')) return false;
  for (int i = 1; i <= 8; i++) {
    if (p[i] < '!' || p[i] > '{') return false;
  }
  if (p[9] < '!' || p[9] > '~') return false;
  const double latVal = ((p[1] - 33) * 91.0 + (p[2] - 33)) * 8281.0 + (p[3] - 33) * 91.0 + (p[4] - 33);
  const double lonVal = ((p[5] - 33) * 91.0 + (p[6] - 33)) * 8281.0 + (p[7] - 33) * 91.0 + (p[8] - 33);
  const double lat = 90.0 - latVal / 380926.0, lon = -180.0 + lonVal / 190463.0;
  if (lat < -90.0 || lat > 90.0 || lon < -180.0 || lon > 180.0) return false;
  aprsP.lat = (float)lat;
  aprsP.lon = (float)lon;
  aprsP.symTable = p[0];
  aprsP.symCode  = p[9];
  aprsP.hasPos = true;
  if (p[10] != ' ') {
    const int c = p[10] - 33, sp = p[11] - 33, t = p[12] - 33;
    if (((t >> 3) & 3) == 2) {                          // GGA kaynaklı: iki bayt irtifadır (fit)
      aprsP.altM = (int)lround(pow(1.002, (double)(c * 91 + sp)) * 0.3048);
    } else if (c >= 0 && c <= 89) {
      aprsP.course = (c * 4) % 360;
      aprsP.speedKmh = (float)((pow(1.08, (double)sp) - 1.0) * 1.852);
    }
  }
  aprsParseExtension(p + 13);
  return true;
}

// Mic-E: enlem hedef adresinde (6 karakter), boylam / hız / yön bilgi alanında
static bool aprsParseMicE(const char* dest, const char* info) {
  if (strlen(dest) < 6 || strlen(info) < 9) return false;
  int digit[6];
  for (int i = 0; i < 6; i++) {
    const char c = dest[i];
    if (c >= '0' && c <= '9')                digit[i] = c - '0';
    else if (i < 3 && c >= 'A' && c <= 'J')  digit[i] = c - 'A';       // A-K yalnızca dest[0..2]'de geçerlidir (APRS 1.01 Ch. 10)
    else if (i < 3 && c == 'K')              digit[i] = 0;
    else if (c >= 'P' && c <= 'Y')           digit[i] = c - 'P';
    else if (c == 'L' || c == 'Z')           digit[i] = 0;             // belirsizlik: 0 say
    else return false;
  }
  if (digit[2] * 10 + digit[3] >= 60) return false;
  // Durum kodu: hedef adresin ilk üç karakteri birer bit taşır (rakam ya da L: 0, A-K ya da P-Z: 1).
  // 000 = Emergency (standart ve özel kodlarda aynı).
  int mic = 0;
  for (int i = 0; i < 3; i++) mic = (mic << 1) | ((dest[i] >= 'A' && dest[i] <= 'K') || (dest[i] >= 'P' && dest[i] <= 'Z') ? 1 : 0);
  aprsP.micMsg = mic;
  const bool north = dest[3] >= 'P';
  const bool lonOffset = dest[4] >= 'P';
  const bool west = dest[5] >= 'P';
  float lat = digit[0] * 10 + digit[1] + (digit[2] * 10 + digit[3] + (digit[4] * 10 + digit[5]) / 100.0f) / 60.0f;

  for (int i = 1; i <= 6; i++) {
    if ((unsigned char)info[i] < 28) return false;
  }
  int d = (unsigned char)info[1] - 28;
  if (lonOffset) d += 100;
  if (d >= 180 && d <= 189)      d -= 80;
  else if (d >= 190 && d <= 199) d -= 190;
  int m = (unsigned char)info[2] - 28;
  if (m >= 60) m -= 60;
  const int h = (unsigned char)info[3] - 28;
  if (m < 0 || m >= 60 || h < 0 || h > 99) return false;
  float lon = d + (m + h / 100.0f) / 60.0f;
  if (lat > 90.0f || lon > 180.0f) return false;

  const int sp = (unsigned char)info[4] - 28, dc = (unsigned char)info[5] - 28, se = (unsigned char)info[6] - 28;
  int speedKt = sp * 10 + dc / 10;
  if (speedKt >= 800) speedKt -= 800;
  int course = (dc % 10) * 100 + se;
  if (course >= 400) course -= 400;

  aprsP.lat = north ? lat : -lat;
  aprsP.lon = west ? -lon : lon;
  aprsP.speedKmh = speedKt * 1.852f;
  aprsP.course = (course == 0) ? -1 : (course % 360);   // APRS 1.01: 0 = bilinmiyor, 1..360 = yön (360 = Kuzey = 0°)
  aprsP.symCode  = info[7];
  aprsP.symTable = info[8];
  aprsP.hasPos = true;

  // Kalan bölüm: telsiz türü baytı, yorumun ilk ~12 karakterinde isteğe bağlı irtifa ("xxx}", base-91, '!'..'{', -10000 m)
  const char* s = info + 9;
  if (*s == '>' || *s == ']' || *s == '`' || *s == '\'') s++;
  char cmt[96];
  snprintf(cmt, sizeof(cmt), "%.95s", s);
  const size_t clen = strlen(cmt);
  for (size_t pos = 0; pos <= 12 && pos + 3 < clen; pos++) {
    if (cmt[pos + 3] == '}' &&
        cmt[pos] >= '!' && cmt[pos] <= '{' &&
        cmt[pos + 1] >= '!' && cmt[pos + 1] <= '{' &&
        cmt[pos + 2] >= '!' && cmt[pos + 2] <= '{') {
      aprsP.altM = ((cmt[pos] - 33) * 91 + (cmt[pos + 1] - 33)) * 91 + (cmt[pos + 2] - 33) - 10000;
      memmove(cmt + pos, cmt + pos + 4, clen - (pos + 4) + 1);
      break;
    }
  }
  aprsSetText(cmt);
  return true;
}

// Bir APRS-IS satırını çözer. Konum ya da durum yazısı çıktıysa true döner ve
// sonuç aprsP içindedir.
static bool aprsParseLine(const char* line) {
  memset(&aprsP, 0, sizeof(aprsP));
  aprsP.micMsg = -1;
  aprsP.course = -1;
  aprsP.speedKmh = -1;
  aprsP.altM = NO_VALUE;
  aprsP.windDir = -1;
  aprsP.humidity = -1;
  aprsP.tempC = aprsP.windKmh = aprsP.gustKmh = aprsP.pressureHpa = -999.0f;
  aprsP.rainMm = aprsP.rain24Mm = aprsP.rainMidMm = -999.0f;

  char src[10], dest[10];
  const char* payload = nullptr;
  for (int depth = 0; depth < 3; depth++) {
    const char* gt = strchr(line, '>');
    const char* colon = strchr(line, ':');
    if (!gt || !colon || gt > colon || gt == line || gt - line > 9) return false;
    snprintf(src, sizeof(src), "%.*s", (int)(gt - line), line);
    size_t dn = 0;
    for (const char* c = gt + 1; c < colon && *c != ',' && dn < sizeof(dest) - 1; c++) dest[dn++] = *c;
    dest[dn] = '\0';
    payload = colon + 1;
    if (payload[0] != '}') break;
    line = payload + 1;                                 // başka ağdan aktarılmış: içteki paketi çöz
    payload = nullptr;
  }
  if (!payload) return false;
  snprintf(aprsP.name, sizeof(aprsP.name), "%s", src);

  const char type = payload[0];
  const size_t plen = strlen(payload);
  if (type == '!' || type == '=') return aprsParsePosition(payload + 1);
  if ((type == '/' || type == '@') && plen > 8) return aprsParsePosition(payload + 8);
  if (type == '`' || type == '\'') return aprsParseMicE(dest, payload);
  if (type == '_' && plen >= 9 && aprsDigits(payload + 1, 8)) {   // konumsuz hava durumu paketi: _MMDDhhmm + WX alanları
    const char* rem = aprsParseWeather(payload + 9);
    if (!aprsP.hasWx) return false;
    aprsSetText(rem);
    return true;
  }

  if (type == ';' && plen > 18 && (payload[10] == '*' || payload[10] == '_')) {   // nesne: 9 karakter ad, * canlı / _ silindi, zaman
    snprintf(aprsP.from, sizeof(aprsP.from), "%s", src);
    size_t n = 9;
    while (n > 0 && payload[n] == ' ') n--;
    snprintf(aprsP.name, sizeof(aprsP.name), "%.*s", (int)n, payload + 1);
    aprsP.isObject = true;
    aprsP.killed = (payload[10] == '_');
    return aprsP.name[0] && aprsParsePosition(payload + 18);
  }
  if (type == ')') {                                    // öğe: 3-9 karakter ad, ! canlı / _ silindi
    size_t n = 1;
    while (n < plen && n <= 9 && payload[n] != '!' && payload[n] != '_') n++;
    if (n < 4 || n >= plen || (payload[n] != '!' && payload[n] != '_')) return false;
    snprintf(aprsP.from, sizeof(aprsP.from), "%s", src);
    snprintf(aprsP.name, sizeof(aprsP.name), "%.*s", (int)(n - 1), payload + 1);
    aprsP.isObject = true;
    aprsP.killed = (payload[n] == '_');
    return aprsParsePosition(payload + n + 1);
  }
  if (type == ':' && plen >= 11 && payload[10] == ':') {   // mesaj: 9 karakterlik alıcı, sonra metin
    size_t n = 9;
    while (n > 0 && payload[n] == ' ') n--;
    snprintf(aprsP.msgTo, sizeof(aprsP.msgTo), "%.*s", (int)n, payload + 1);
    if (!aprsP.msgTo[0]) return false;
    aprsP.isMessage = true;
    const char* text = payload + 11;
    const size_t tlen = strlen(text);
    // Alındı / ret cevabı: "ack123" ya da "rej123" (numara en çok 5 karakter, boşluksuz)
    if (tlen > 3 && tlen <= 14 && (strncmp(text, "ack", 3) == 0 || strncmp(text, "rej", 3) == 0) && aprsControlMsgId(text + 3)) {
      aprsP.isAck = (text[0] == 'a');
      aprsP.isRej = (text[0] == 'r');
      snprintf(aprsP.msgId, sizeof(aprsP.msgId), "%.11s", text + 3);
      return true;
    }
    // Metnin sonunda "{numara" varsa karşı taraf alındı bekliyor demektir
    char body[100];
    snprintf(body, sizeof(body), "%.99s", text);
    char* brace = strrchr(body, '{');
    if (brace && aprsValidMsgId(brace + 1)) {
      snprintf(aprsP.msgId, sizeof(aprsP.msgId), "%.11s", brace + 1);
      *brace = '\0';
    }
    aprsSetText(body);
    return true;
  }
  if (type == '>') {                                    // durum yazısı (başında zaman olabilir)
    const char* s = payload + 1;
    if (plen > 8 && aprsDigits(s, 6) && s[6] == 'z') s += 7;
    aprsSetText(s);
    aprsP.isStatus = true;
    return aprsP.text[0] != '\0';
  }
  return false;
}

// ---------- APRS: hava istasyonlarının geçmişi (grafik için) ----------
// En çok 8 hava istasyonu için 10 dakikada bir ölçüm, 24 saat. Yalnızca APRS bağlıyken ve saat kuruluyken birikir.
// v5.17: zaman Unix dakikasıdır ve geçmiş FFat'ta /wx.dat dosyasında saklanır (kapanınca silinmez). Dosya ekran
// uykudayken ya da en geç iki saatte bir yazılır (flaş yazımı ekranı titretir); 24 saatten eski noktalar atılır.
const int WX_STN = 8, WX_PTS = 144, WX_STEP_MIN = 10;
struct WxPoint { uint32_t min; int16_t t10; uint16_t p10; uint8_t hum, wind, gust, pad; };      // t10: 0,1 C (yoksa -32768); p10: 0,1 hPa (yoksa 0); 255: yok
struct WxHist  { char name[10]; uint16_t count; uint32_t lastMin; WxPoint pt[WX_PTS]; };
static WxHist* wxHist = nullptr;                        // PSRAM
const uint32_t WX_FILE_MAGIC = 0x31485857UL;           // "WXH1"
struct WxFileHead { uint32_t magic; uint16_t stations, points, histSize, pad; };
static bool     wxLoaded = false, wxDirty = false;
static uint32_t wxSavedMs = 0;

static uint32_t wxNowMin() {                            // Unix dakikası; saat kurulmadıysa 0
  const time_t t = time(nullptr);
  return t > 1700000000 ? (uint32_t)(t / 60) : 0;
}

static bool wxAlloc() {
  if (wxHist != nullptr) return true;
  wxHist = (WxHist*)ps_malloc(sizeof(WxHist) * WX_STN);
  if (wxHist == nullptr) return false;
  memset(wxHist, 0, sizeof(WxHist) * WX_STN);
  return true;
}

// 24 saatten eski noktaları atar; boşalan istasyonu siler
static void wxPrune(uint32_t nowMin) {
  if (wxHist == nullptr || nowMin == 0) return;
  for (int h = 0; h < WX_STN; h++) {
    WxHist& w = wxHist[h];
    if (!w.name[0]) continue;
    int k = 0;
    while (k < w.count && (w.pt[k].min > nowMin + 5 || nowMin - w.pt[k].min > 24UL * 60UL)) k++;
    if (k > 0) { memmove(&w.pt[0], &w.pt[k], sizeof(WxPoint) * (size_t)(w.count - k)); w.count = (uint16_t)(w.count - k); wxDirty = true; }
    if (w.count == 0) { memset(&w, 0, sizeof(WxHist)); wxDirty = true; }
  }
}

const uint32_t WX_CRC_MAGIC = 0x32485857UL;             // "WXH2" (CRC32 framed)
static bool meshFsReady();
static void wxLoad() {
  if (wxLoaded) return;
  if (!wxAlloc() || !meshFsReady()) return;
  wxLoaded = true;
  bool ok = false;
  {
    FsLockGuard guard;
    if (!guard.locked) { wxLoaded = false; return; }
    size_t got = 0;
    const FsReadStatus st = fsReadWithCrc(FFat, "/wx.dat", WX_CRC_MAGIC, (uint16_t)sizeof(WxHist),
                                          wxHist, sizeof(WxHist) * WX_STN, &got, false);
    if (st == FS_READ_OK && got == sizeof(WxHist) * WX_STN) {
      ok = true;
    } else if (st == FS_READ_CORRUPT) {
      // Legacy WXH1 fallback
      File f = FFat.open("/wx.dat", "r");
      if (f) {
        WxFileHead h;
        ok = f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && h.magic == WX_FILE_MAGIC &&
             h.stations == WX_STN && h.points == WX_PTS && h.histSize == sizeof(WxHist) &&
             f.read((uint8_t*)wxHist, sizeof(WxHist) * WX_STN) == sizeof(WxHist) * WX_STN;
        f.close();
      }
    }
  }
  if (!ok) { memset(wxHist, 0, sizeof(WxHist) * WX_STN); return; }
  int n = 0;
  for (int i = 0; i < WX_STN; i++) {
    WxHist& w = wxHist[i];
    w.name[sizeof(w.name) - 1] = 0;
    if (w.count > WX_PTS) w.count = WX_PTS;
    if (w.name[0]) n++;
  }
  wxPrune(wxNowMin());
  Serial.printf("Hava gecmisi: %d istasyon yuklendi\n", n);
}

static void wxSave() {
  wxDirty = false;
  wxSavedMs = millis();
  if (wxHist == nullptr || !meshFsReady()) return;
  const bool ok = fsAtomicWriteWithCrc(FFat, "/wx.dat", WX_CRC_MAGIC, (uint16_t)sizeof(WxHist),
                                       wxHist, sizeof(WxHist) * WX_STN);
  Serial.printf("Hava gecmisi %s\n", ok ? "saklandi" : "SAKLANAMADI");
}

static int wxFind(const char* name) {
  if (wxHist == nullptr) return -1;
  for (int i = 0; i < WX_STN; i++) if (wxHist[i].name[0] && strcmp(wxHist[i].name, name) == 0) return i;
  return -1;
}

// stations[idx] için yeni ölçümü kaydeder: son noktadan 10 dakika geçmediyse o nokta güncellenir
static void wxRecord(int idx, uint32_t nowMs) {
  (void)nowMs;
  const uint32_t nowMin = wxNowMin();
  if (nowMin == 0) return;                              // saat yok: zaman bilinmeden kaydedilmez
  wxLoad();
  if (!wxAlloc()) return;
  const AprsStation& st = stations[idx];
  int h = wxFind(st.name);
  if (h < 0) {                                          // boş yer, yoksa en uzun süredir güncellenmeyen
    h = 0;
    for (int i = 0; i < WX_STN; i++) {
      if (!wxHist[i].name[0]) { h = i; break; }
      if (wxHist[i].lastMin < wxHist[h].lastMin) h = i;
    }
    memset(&wxHist[h], 0, sizeof(WxHist));
    snprintf(wxHist[h].name, sizeof(wxHist[h].name), "%s", st.name);
  }
  WxHist& w = wxHist[h];
  if (w.count > 0 && w.pt[w.count - 1].min > nowMin) w.count = 0;     // saat geri gitti: bu istasyonun geçmişi geçersiz
  if (w.count == 0 || nowMin - w.pt[w.count - 1].min >= (uint32_t)WX_STEP_MIN) {
    if (w.count >= WX_PTS) { memmove(&w.pt[0], &w.pt[1], sizeof(WxPoint) * (WX_PTS - 1)); w.count = WX_PTS - 1; }
    w.pt[w.count].min = nowMin;
    w.count++;
  }
  WxPoint& q = w.pt[w.count - 1];
  q.t10  = st.tempC > -900 ? (int16_t)lroundf(st.tempC * 10.0f) : (int16_t)-32768;
  const long p10 = lroundf(st.pressureHpa * 10.0f);
  q.p10  = (st.pressureHpa > 300.0f && p10 > 0 && p10 <= 65535L) ? (uint16_t)p10 : (uint16_t)0;
  q.hum  = st.humidity >= 0 ? (uint8_t)st.humidity : (uint8_t)255;
  q.wind = st.windKmh > -900 ? (uint8_t)(st.windKmh > 254 ? 254 : lroundf(st.windKmh)) : (uint8_t)255;
  q.gust = st.gustKmh > -900 ? (uint8_t)(st.gustKmh > 254 ? 254 : lroundf(st.gustKmh)) : (uint8_t)255;
  w.lastMin = nowMin;
  wxDirty = true;
}

static double clampMercLat(double lat) {
  if (lat >  85.05112878) return  85.05112878;
  if (lat < -85.05112878) return -85.05112878;
  return lat;
}

static int aprsFindStation(const char* name) {
  for (int i = 0; i < stationCount; i++) {
    if (strcmp(stations[i].name, name) == 0) return i;
  }
  return -1;
}

// Son çözülen paketi (aprsP) istasyon tablosuna işler. Tablo değiştiyse true.
static bool aprsUpdateStations(uint32_t nowMs) {
  const AprsParsed& p = aprsP;
  int i = aprsFindStation(p.name);

  if (p.isStatus) {                                     // durum yazısı: yalnızca bilinen istasyona eklenir
    if (i < 0) return false;
    snprintf(stations[i].status, sizeof(stations[i].status), "%.47s", p.text);
    stations[i].heardMs = nowMs;
    stations[i].packets++;
    return true;
  }
  if (!p.hasPos && p.hasWx) {                           // konumsuz hava durumu paketi (_): bilinen istasyonu güncelle
    if (i < 0) return false;
    AprsStation& st = stations[i];
    st.hasWx = true;
    if (p.tempC > -900)       st.tempC = p.tempC;
    if (p.windKmh > -900)     st.windKmh = p.windKmh;
    if (p.gustKmh > -900)     st.gustKmh = p.gustKmh;
    if (p.pressureHpa > -900) st.pressureHpa = p.pressureHpa;
    if (p.rainMm > -900)      st.rainMm = p.rainMm;
    if (p.rain24Mm > -900)    st.rain24Mm = p.rain24Mm;
    if (p.rainMidMm > -900)   st.rainMidMm = p.rainMidMm;
    if (p.humidity >= 0)      st.humidity = (int16_t)p.humidity;
    if (p.windDir >= 0)       st.windDir = (int16_t)p.windDir;
    st.heardMs = nowMs;
    st.packets++;
    wxRecord(i, nowMs);
    return true;
  }
  if (!p.hasPos) return false;
  if (p.lat == 0.0f && p.lon == 0.0f) return false;     // GPS'i kilitlenmemiş izleyiciler 0,0 yollar
  if (p.killed) {                                       // nesne silindi
    if (i < 0) return false;
    stations[i] = stations[--stationCount];
    return true;
  }
  if (i < 0) {
    if (stationCount < MAX_STATIONS) {
      i = stationCount++;
    } else {                                            // tablo dolu: en uzun süredir duyulmayanın yerine
      i = 0;
      for (int k = 1; k < stationCount; k++) {
        if ((uint32_t)(nowMs - stations[k].heardMs) > (uint32_t)(nowMs - stations[i].heardMs)) i = k;
      }
    }
    memset(&stations[i], 0, sizeof(AprsStation));
    snprintf(stations[i].name, sizeof(stations[i].name), "%.9s", p.name);
    stations[i].tempC = stations[i].windKmh = stations[i].gustKmh = stations[i].pressureHpa = -999.0f;
    stations[i].rainMm = stations[i].rain24Mm = stations[i].rainMidMm = -999.0f;
    stations[i].humidity = stations[i].windDir = -1;
  }
  AprsStation& st = stations[i];
  snprintf(st.from, sizeof(st.from), "%.9s", p.from);
  st.lat = p.lat;
  st.lon = p.lon;
  // Harita için Web Mercator karşılığı (0..1); ±85.0511° ile sınırlanır (kutup tekilliğini önler)
  const double sn = sin(clampMercLat((double)p.lat) * M_PI / 180.0);
  st.mx = (float)(((double)p.lon + 180.0) / 360.0);
  st.my = (float)(0.5 - log((1.0 + sn) / (1.0 - sn)) / (4.0 * M_PI));
  st.symTable = p.symTable;
  st.symCode  = p.symCode;
  st.course   = (int16_t)p.course;
  st.speedKmh = p.speedKmh;
  st.altM     = p.altM;
  st.isObject = p.isObject;
  abFeed(st.name, st.lat, st.lon, st.altM, (int)st.course, st.speedKmh, st.symTable, st.symCode);   // balonsa GLIDERS listesine de (66_planor_balon.ino)
  snprintf(st.comment, sizeof(st.comment), "%.47s", p.text);
  if (p.hasWx) {                                        // gelmeyen ölçüm eskisini silmez
    st.hasWx = true;
    if (p.tempC > -900)       st.tempC = p.tempC;
    if (p.windKmh > -900)     st.windKmh = p.windKmh;
    if (p.gustKmh > -900)     st.gustKmh = p.gustKmh;
    if (p.pressureHpa > -900) st.pressureHpa = p.pressureHpa;
    if (p.rainMm > -900)      st.rainMm = p.rainMm;
    if (p.rain24Mm > -900)    st.rain24Mm = p.rain24Mm;
    if (p.rainMidMm > -900)   st.rainMidMm = p.rainMidMm;
    if (p.humidity >= 0)      st.humidity = (int16_t)p.humidity;
    if (p.windDir >= 0)       st.windDir = (int16_t)p.windDir;
    wxRecord(i, nowMs);
  }
  st.emergency = (p.micMsg == 0);
  st.heardMs = nowMs;
  st.packets++;
  if (st.emergency) aprsEmergencyCheck(i, nowMs);
  return true;
}

// Uzun süredir duyulmayan istasyonları tablodan atar. Atılan olduysa true.
static bool aprsExpireStations(uint32_t nowMs, uint32_t maxAgeMs) {
  bool removed = false;
  for (int i = stationCount - 1; i >= 0; i--) {
    if ((uint32_t)(nowMs - stations[i].heardMs) > maxAgeMs) {
      stations[i] = stations[--stationCount];
      removed = true;
    }
  }
  return removed;
}

static double deg2radD(double deg) { return deg * M_PI / 180.0; }
static double rad2degD(double rad) { return rad * 180.0 / M_PI; }

// İki nokta arası büyük daire mesafesi (haversine)
static float distanceKm(double lat1, double lon1, double lat2, double lon2) {
  const double Rearth = 6371.0;
  const double dLat = deg2radD(lat2 - lat1);
  const double dLon = deg2radD(lon2 - lon1);
  const double a = sin(dLat / 2) * sin(dLat / 2) +
                   cos(deg2radD(lat1)) * cos(deg2radD(lat2)) *
                   sin(dLon / 2) * sin(dLon / 2);
  return (float)(Rearth * 2 * atan2(sqrt(a), sqrt(1 - a)));
}

// Merkezden uçağa kerteriz: 0 = kuzey, saat yönünde artar
static float bearingDeg(double lat1, double lon1, double lat2, double lon2) {
  const double y = sin(deg2radD(lon2 - lon1)) * cos(deg2radD(lat2));
  const double x = cos(deg2radD(lat1)) * sin(deg2radD(lat2)) -
                   sin(deg2radD(lat1)) * cos(deg2radD(lat2)) * cos(deg2radD(lon2 - lon1));
  double brng = rad2degD(atan2(y, x));
  if (brng < 0) brng += 360.0;
  return (float)brng;
}

// İrtifa renk kodu: mavi = yüksek, yeşil = orta, sarı = alçak, kırmızı = bilinmiyor
static void altitudeRGB(int altitudeFt, uint8_t& r, uint8_t& g, uint8_t& b) {
  if (altitudeFt == ALT_UNKNOWN) { r = 255; g = 40;  b = 40;  }
  else if (altitudeFt >= 30000)  { r = 0;   g = 180; b = 255; }
  else if (altitudeFt >= 10000)  { r = 0;   g = 255; b = 35;  }
  else                           { r = 255; g = 220; b = 0;   }
}

// ============================================================================
// [4] AĞ: uçak verisini çekme (arka plan görevi, çekirdek 0)
// ============================================================================
// Veri kaynakları sırayla denenir ve çalışan kaynakta kalınır. Hepsi aynı
// (readsb / ADSBexchange v2 / dump1090) biçiminde cevap verir.
// urlFormat sırası: enlem, boylam, yarıçap (deniz mili, en çok 250)
struct DataSource {
  const char* name;
  const char* urlFormat;
};
static const DataSource SOURCES[] = {
  {"ADSB.FI",  "https://opendata.adsb.fi/api/v3/lat/%.4f/lon/%.4f/dist/%d"},
  {"ADSB.LOL", "https://api.adsb.lol/v2/lat/%.4f/lon/%.4f/dist/%d"},
};
static const int NUM_SOURCES = sizeof(SOURCES) / sizeof(SOURCES[0]);
static const int SRC_LOCAL   = NUM_SOURCES;             // bit 2: yerel LAN dump1090 / readsb
static const int TOTAL_SOURCES = NUM_SOURCES + 1;

// Her ağın alıcıları başka yerlerde olduğu için her turda kaynaklar sorulur ve
// sonuçlar birleştirilir. Hangi ağların veri verdiği bit maskesiyle tutulur.
static const char* const SOURCE_MASK_NAME[8] = {
  "", "ADSB.FI", "ADSB.LOL", "ADSB.FI+LOL",
  "LOCAL", "LOCAL+FI", "LOCAL+LOL", "LOCAL+ALL"
};
static uint32_t sourceRetryMs[TOTAL_SOURCES] = {0};     // hata veren ağın yeniden deneneceği an
const uint32_t SOURCE_BACKOFF_MS = 5UL * 60UL * 1000UL;
const uint32_t LOCAL_BACKOFF_MS  = 30UL * 1000UL;       // yerel LAN alıcısı daha hızlı yeniden denenir

const float FAIL_RETRY_S = 30.0f;         // hata sonrası yeniden deneme aralığı

// İki ara dizi PSRAM'de durur (setup'ta ayrılır); yalnızca veri geldiğinde
// kullanılırlar. Her karede okunan planes[] ise dahili RAM'dedir.
static AircraftPoint* fetchBuf      = nullptr;
static AircraftPoint* pendingPlanes = nullptr;
const size_t TILE_BUF_SIZE = 256 * 1024;
static uint8_t* tileBuf = nullptr;        // harita karosu: okunan / indirilen PNG (PSRAM)
static int  pendingCount  = 0;
static bool pendingOk     = false;
static int  pendingError  = 0;
static int  pendingMask   = 0;            // veriyi veren ağlar (bit maskesi)
static uint32_t pendingTimeMs = 0;        // cevabın alındığı an
static volatile bool pendingReady = false;

// Konum, menzil ve yerel kaynak URL'si istek süresince değişmesin diye kopyalanır.
// cfgEpoch her ayar değişikliğinde artar; eski ayarla gelen cevap atılır.
static double fetchLat = 0, fetchLon = 0;
static float  fetchRangeKm = 100.0f;
static char   fetchLocalUrl[96] = "";
static volatile uint32_t cfgEpoch = 0;
static bool   fetchWanted = false;        // loop() ilk fırsatta yeni istek başlatsın
static bool   dataDirty   = false;        // ayarlar değişti, çıkışta veri yenilenecek

static SemaphoreHandle_t dataMutex       = nullptr;
static SemaphoreHandle_t tileBufMutex    = nullptr;
static volatile bool     tileInUse       = false;
static TaskHandle_t      fetchTaskHandle = nullptr;

struct TileBufLock {
  bool locked = false;
  explicit TileBufLock(uint32_t timeoutMs = 15000) {
    if (tileBufMutex != nullptr) locked = (xSemaphoreTake(tileBufMutex, pdMS_TO_TICKS(timeoutMs)) == pdTRUE);
  }
  ~TileBufLock() { if (locked && tileBufMutex != nullptr) xSemaphoreGive(tileBufMutex); }
  TileBufLock(const TileBufLock&) = delete;
  TileBufLock& operator=(const TileBufLock&) = delete;
};

// Kaynağı kırpar (baş/son boşluk) ve hedefe sığdırarak kopyalar
#if ARDUINOJSON_VERSION_MAJOR >= 7
// JSON ayrıştırıcısı belleğini PSRAM'den alır: kalabalık bölgede yüzlerce
// uçağın verisi dahili RAM'i doldurmasın.
struct PsramAllocator : ArduinoJson::Allocator {
  void* allocate(size_t size) override { return heap_caps_malloc(size, MALLOC_CAP_SPIRAM); }
  void  deallocate(void* ptr) override { heap_caps_free(ptr); }
  void* reallocate(void* ptr, size_t newSize) override { return heap_caps_realloc(ptr, newSize, MALLOC_CAP_SPIRAM); }
};
static PsramAllocator psramAllocator;
#endif

static bool allocPlaneBuffers() {
  const size_t planeBytes = MAX_PLANES * sizeof(AircraftPoint);
  const size_t trailBytes = MAX_PLANES * sizeof(Trail);
  planes        = (AircraftPoint*)ps_malloc(planeBytes);
  fetchBuf      = (AircraftPoint*)ps_malloc(planeBytes);
  pendingPlanes = (AircraftPoint*)ps_malloc(planeBytes);
  trails        = (Trail*)ps_malloc(trailBytes);
  trailsNext    = (Trail*)ps_malloc(trailBytes);
  tileBuf       = (uint8_t*)ps_malloc(TILE_BUF_SIZE);
  stations      = (AprsStation*)ps_malloc(MAX_STATIONS * sizeof(AprsStation));
  if (!planes || !fetchBuf || !pendingPlanes || !trails || !trailsNext || !tileBuf || !stations) return false;
  memset(planes, 0, planeBytes);
  memset(trails, 0, trailBytes);
  return true;
}

static void copyTrimmed(char* dst, size_t dstSize, const char* src) {
  while (*src == ' ') src++;
  size_t n = strlen(src);
  while (n > 0 && src[n - 1] == ' ') n--;
  if (n > dstSize - 1) n = dstSize - 1;
  memcpy(dst, src, n);
  dst[n] = '\0';
}

// Tek bir kaynaktan veri çekip fetchBuf[0..outCount) içindeki listeye ekler;
// aynı uçak listede varsa konumu daha taze olan kalır. Başarılıysa 0, değilse
// hata kodu döner (HTTP durum kodu, HTTPClient'ın eksi değerli bağlantı
// hataları ya da ERR_JSON).
static int fetchFromSource(int idx, int& outCount) {
  const bool isLocal = (idx == SRC_LOCAL);
  const char* srcName = isLocal ? "LOCAL" : SOURCES[idx].name;
  char url[128];
  if (isLocal) {
    if (!fetchLocalUrl[0]) return -1;
    snprintf(url, sizeof(url), "%s", fetchLocalUrl);
  } else {
    const int radiusNm = min(250, (int)ceilf(fetchRangeKm / 1.852f));
    snprintf(url, sizeof(url), SOURCES[idx].urlFormat, fetchLat, fetchLon, radiusNm);
  }
  const bool useTls = strncmp(url, "https://", 8) == 0;

  WiFiClient       plainClient;
  WiFiClientSecure tlsClient;
  if (useTls) tlsClient.setInsecure();  // sertifika doğrulanmıyor (hobi projesi)

  HTTPClient http;
  http.useHTTP10(true);                 // akıştan doğrudan JSON ayrıştırma: chunked başlıkları olmadan
  http.setTimeout(isLocal ? 4000 : 12000);
  const bool begun = useTls ? http.begin(tlsClient, url) : http.begin(plainClient, url);
  if (!begun) return -1;
  http.setUserAgent(USER_AGENT);

  const int code = http.GET();
  if (code != HTTP_CODE_OK) {
    char errBody[124] = "";
    if (code > 0) {
      WiFiClient* st = http.getStreamPtr();
      if (st != nullptr) {
        size_t n = st->readBytes(errBody, sizeof(errBody) - 1);
        errBody[n] = '\0';
      }
    }
    http.end();
    Serial.printf("%s HTTP hatasi: %d %.120s\n", srcName, code, errBody);
    return code != 0 ? code : -1;
  }

  // Yalnızca kullanılan alanları ayrıştır: bellek kullanımı ciddi biçimde düşer (akıştan PSRAM'e)
  static const char* const KEYS[] = {
      "lat", "lon", "alt_baro", "alt_geom", "gs", "track", "calc_track", "true_heading",
      "flight", "r", "hex", "t", "category", "desc", "ownOp", "year", "squawk", "emergency",
      "baro_rate", "geom_rate", "nav_altitude_mcp", "ias", "mach", "wd", "ws", "oat",
      "seen", "seen_pos", "rssi", "dbFlags"};
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument filter;
  JsonDocument doc(&psramAllocator);
#else
  StaticJsonDocument<2048> filter;
  DynamicJsonDocument doc(262144);
#endif
  for (const char* key : KEYS) {
    filter["ac"][0][key] = true;
    filter["aircraft"][0][key] = true;  // dump1090 / readsb / bazı uç noktalar bu adı kullanıyor
  }

  const DeserializationError err =
      deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    Serial.printf("%s JSON hatasi: %s\n", srcName, err.c_str());
    return ERR_JSON;
  }

  JsonArray list = doc["ac"].as<JsonArray>();
  if (list.isNull()) list = doc["aircraft"].as<JsonArray>();
  if (list.isNull()) {
    // Cevap geldi ama içinde uçak listesi yok (hata mesajı, HTML sayfası vb.)
    Serial.printf("%s: beklenmeyen cevap (ac/aircraft dizisi yok)\n", srcName);
    return ERR_JSON;
  }

  // Boş kalan alanları diğer ağın kaydından tamamlar
  auto fillMissing = [](AircraftPoint& dst, const AircraftPoint& src) {
    if (!dst.callsign[0] && src.callsign[0]) {
      memcpy(dst.callsign, src.callsign, sizeof(dst.callsign));
      snprintf(dst.flight, sizeof(dst.flight), "%s", src.callsign);
    }
    if (!dst.reg[0])    memcpy(dst.reg, src.reg, sizeof(dst.reg));
    if (!dst.desc[0])   { memcpy(dst.desc, src.desc, sizeof(dst.desc)); if (src.desc[0]) memcpy(dst.typeCode, src.typeCode, sizeof(dst.typeCode)); }
    if (!dst.typeCode[0] && src.typeCode[0]) memcpy(dst.typeCode, src.typeCode, sizeof(dst.typeCode));
    if (!dst.owner[0])  { memcpy(dst.owner, src.owner, sizeof(dst.owner)); if (!dst.year) dst.year = src.year; }
    if (!dst.squawk[0]) memcpy(dst.squawk, src.squawk, sizeof(dst.squawk));
    if ((!dst.emergency[0] || strcmp(dst.emergency, "none") == 0) && src.emergency[0] && strcmp(src.emergency, "none") != 0)
      memcpy(dst.emergency, src.emergency, sizeof(dst.emergency));
    if (!dst.military && src.military)                       dst.military = true;
    if (dst.altitudeFt == ALT_UNKNOWN && src.altitudeFt != ALT_UNKNOWN) {
      dst.altitudeFt = src.altitudeFt;
      dst.onGround   = src.onGround;
    }
    if (dst.trackDeg < 0 && src.trackDeg >= 0)               dst.trackDeg    = src.trackDeg;
    if (dst.vertRateFpm == NO_VALUE && src.vertRateFpm != NO_VALUE) dst.vertRateFpm = src.vertRateFpm;
    if (dst.selAltFt == NO_VALUE && src.selAltFt != NO_VALUE)       dst.selAltFt    = src.selAltFt;
    if (dst.iasKt == NO_VALUE && src.iasKt != NO_VALUE)             dst.iasKt       = src.iasKt;
    if (dst.mach < 0 && src.mach >= 0)                              dst.mach        = src.mach;
    if (dst.windDir == NO_VALUE && src.windDir != NO_VALUE)         dst.windDir     = src.windDir;
    if (dst.windKt == NO_VALUE && src.windKt != NO_VALUE)           dst.windKt      = src.windKt;
    if (dst.oatC == NO_VALUE && src.oatC != NO_VALUE)               dst.oatC        = src.oatC;
  };

  int n = outCount;
  for (JsonObject ac : list) {
    if (!ac["lat"].is<float>() || !ac["lon"].is<float>()) continue;

    // Uçak olmayan vericiler (kule, yer araçları, engeller) gösterilmez
    const char* typeCode = ac["t"] | "";
    const char* category = ac["category"] | "";
    if (strcmp(typeCode, "TWR") == 0 || category[0] == 'C') continue;

    const double lat = ac["lat"];
    const double lon = ac["lon"];
    const float  d   = distanceKm(fetchLat, fetchLon, lat, lon);
    if (d > fetchRangeKm) continue;

    AircraftPoint p = {};
    p.distanceKm = d;
    p.bearingDeg = bearingDeg(fetchLat, fetchLon, lat, lon);

    // alt_baro sayı ya da "ground" metni olabilir
    if (ac["alt_baro"].is<float>())            p.altitudeFt = ac["alt_baro"].as<int>();
    else if (ac["alt_baro"].is<const char*>()) { p.altitudeFt = 0; p.onGround = true; }
    else if (ac["alt_geom"].is<float>())       p.altitudeFt = ac["alt_geom"].as<int>();
    else                                       p.altitudeFt = ALT_UNKNOWN;

    p.speedKt  = ac["gs"] | 0.0f;
    // Rota yoksa servisin hesapladığı rota, o da yoksa burnun baktığı yön
    p.trackDeg = ac["track"] | (ac["calc_track"] | (ac["true_heading"] | -1.0f));

    copyTrimmed(p.hex, sizeof(p.hex), ac["hex"] | "");
    for (char* c = p.hex; *c; c++) *c = (char)toupper((unsigned char)*c);
    copyTrimmed(p.callsign,  sizeof(p.callsign),  ac["flight"] | "");
    copyTrimmed(p.reg,       sizeof(p.reg),       ac["r"] | "");
    copyTrimmed(p.desc,      sizeof(p.desc),      ac["desc"] | "");
    copyTrimmed(p.owner,     sizeof(p.owner),     ac["ownOp"] | "");
    copyTrimmed(p.squawk,    sizeof(p.squawk),    ac["squawk"] | "");
    copyTrimmed(p.category,  sizeof(p.category),  category);
    copyTrimmed(p.emergency, sizeof(p.emergency), ac["emergency"] | "");
    p.vertRateFpm = ac["baro_rate"] | (ac["geom_rate"] | NO_VALUE);
    p.selAltFt    = ac["nav_altitude_mcp"] | NO_VALUE;
    p.iasKt       = ac["ias"] | NO_VALUE;
    p.mach        = ac["mach"] | -1.0f;
    p.windDir     = ac["wd"] | NO_VALUE;
    p.windKt      = ac["ws"] | NO_VALUE;
    p.oatC        = ac["oat"] | NO_VALUE;
    p.lat         = (float)lat;
    p.lon         = (float)lon;
    p.posAgeS     = ac["seen_pos"].is<float>() ? ac["seen_pos"].as<float>() : 999.0f;
    p.seenS       = ac["seen"] | -1.0f;
    p.rssi        = ac["rssi"] | 0.0f;
    p.year        = atoi(ac["year"] | "0");
    p.military    = ((ac["dbFlags"] | 0) & 1) != 0;

    copyTrimmed(p.flight, sizeof(p.flight), ac["flight"] | "");
    if (!p.flight[0]) copyTrimmed(p.flight, sizeof(p.flight), ac["r"] | "");
    if (!p.flight[0]) copyTrimmed(p.flight, sizeof(p.flight), ac["hex"] | "");
    copyTrimmed(p.typeCode, sizeof(p.typeCode), ac["t"] | "");
    if (!p.typeCode[0]) copyTrimmed(p.typeCode, sizeof(p.typeCode), ac["category"] | "");

    // Bu uçak başka ağdan zaten geldiyse konumu daha taze olan kayıt kalır
    int dup = -1;
    for (int i = 0; i < n; i++) {
      if (strcmp(fetchBuf[i].hex, p.hex) == 0) { dup = i; break; }
    }
    if (dup >= 0) {
      if (p.posAgeS < fetchBuf[dup].posAgeS) {
        fillMissing(p, fetchBuf[dup]);
        fetchBuf[dup] = p;
      } else {
        fillMissing(fetchBuf[dup], p);
      }
      continue;
    }

    if (n < MAX_PLANES) {
      fetchBuf[n++] = p;
    } else {
      // Dizi dolu: en uzaktaki uçak bundan daha uzaksa yerine bunu koy
      int far = 0;
      for (int i = 1; i < n; i++) {
        if (fetchBuf[i].distanceKm > fetchBuf[far].distanceKm) far = i;
      }
      if (d < fetchBuf[far].distanceKm) fetchBuf[far] = p;
    }
  }

  outCount = n;
  return 0;
}

// Bütün ağlardan veri çekip birleştirir. En az biri cevap verdiyse true döner;
// maskOut hangilerinin verdiğini söyler. Biri çalışırken hata veren ağ 5 dakika
// dinlendirilir (reddedilen istekleri üst üste yollamamak için).
static bool fetchAircraft(int& outCount, int& errorOut, int& maskOut) {
  outCount = 0;
  errorOut = 0;
  maskOut  = 0;
  if (WiFi.status() != WL_CONNECTED) return false;

  const bool haveLocal = fetchLocalUrl[0] != '\0';
  bool resting[TOTAL_SOURCES];
  for (int idx = 0; idx < TOTAL_SOURCES; idx++) {
    resting[idx] = sourceRetryMs[idx] != 0 && (int32_t)(millis() - sourceRetryMs[idx]) < 0;
  }
  // Yerel LAN kaynağı varsa birincil olarak önce denenir, ardından genel ağlar
  static const int ORDER[TOTAL_SOURCES] = {SRC_LOCAL, 0, 1};
  uint32_t lastSrcMs = 0;
  // İlk turda dinlenen ağlar atlanır; hiçbiri veri vermediyse ikinci turda onlar denenir
  for (int pass = 0; pass < 2 && maskOut == 0; pass++) {
    for (int o = 0; o < TOTAL_SOURCES; o++) {
      const int idx = ORDER[o];
      if (idx == SRC_LOCAL && !haveLocal) continue;
      if (resting[idx] != (pass == 1)) continue;
      // Önceki kaynaktan bu yana geçen süreyi mevcut posAgeS değerlerine ekle
      if (outCount > 0 && lastSrcMs != 0) {
        const float dtS = (float)(millis() - lastSrcMs) / 1000.0f;
        if (dtS > 0.0f && dtS < 60.0f) {
          for (int i = 0; i < outCount; i++) {
            if (fetchBuf[i].posAgeS < 900.0f) fetchBuf[i].posAgeS += dtS;
          }
        }
      }
      const uint32_t t0 = millis();
      const int err = fetchFromSource(idx, outCount);
      if (err == 0) {
        maskOut |= (1 << idx);
        sourceRetryMs[idx] = 0;
        lastSrcMs = millis();
        (void)t0;
      } else {
        errorOut = err;
        const uint32_t backoff = (idx == SRC_LOCAL) ? LOCAL_BACKOFF_MS : SOURCE_BACKOFF_MS;
        sourceRetryMs[idx] = (millis() + backoff) | 1;
      }
    }
  }
  return maskOut != 0;
}

// ---------- Güzergâh sorgusu (adsbdb.com) ----------
// Nereden nereye uçtuğu ADS-B verisinde yoktur; çağrı adından, gönüllülerin
// derlediği bir veritabanına sorulur. Yalnızca bir uçağın ayrıntı sayfası
// açıldığında, o uçak için tek bir istek gider. Kayıt her zaman doğru olmayabilir.
enum { ROUTE_NONE = 0, ROUTE_LOADING, ROUTE_OK, ROUTE_UNKNOWN, ROUTE_ERROR };
static char routeHex[8] = "";             // aşağıdaki sonucun ait olduğu uçak
static char routeCallsign[9] = "";        // ve çağrı adı
static int  routeState = ROUTE_NONE;
static char routeAirline[28] = "";
static char routeFrom[5] = "", routeTo[5] = "";             // havalimanı kodları
static char routeFromCity[14] = "", routeToCity[14] = "";
static float routeFromLat = 0, routeFromLon = 0, routeToLat = 0, routeToLon = 0;
// Aynı sorgu uçağın kendisini de döndürür; canlı veride tip yoksa bunlar kullanılır
static char routeAcType[6] = "", routeAcDesc[36] = "", routeOwner[26] = "";
static volatile bool routeReady = false;  // yeni sonuç geldi, sayfa yenilensin
static volatile bool routeJob   = false;  // arka plan görevi için bekleyen sorgu
static volatile bool dataJob    = false;  // bekleyen uçak verisi isteği

// Güzergâh satırı için şehir adı. Veritabanında belediye "Arnavutköy, Istanbul"
// gibi gelebiliyor; virgülden sonraki (büyük) yer adı alınır. Belediye yoksa
// havalimanının adı kullanılır.
static void routeCity(char* dst, size_t dstSize, const char* municipality, const char* airportName) {
  char tmp[48];
  asciiFold(tmp, sizeof(tmp), municipality[0] ? municipality : airportName);
  const char* city = tmp;
  const char* comma = strrchr(tmp, ',');
  if (comma && comma[1]) {
    city = comma + 1;
    while (*city == ' ') city++;
  }
  snprintf(dst, dstSize, "%.*s", (int)dstSize - 1, city);
}

// adsbdb'ye tek bir GET isteği yapar. 200 ise cevabı doc'a ayrıştırır.
// Dönen değer HTTP kodu (ya da eksi değerli bağlantı hatası).
static int routeHttpGet(const char* url, JsonDocument& doc) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(USER_AGENT);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    const String payload = http.getString();
    if (deserializeJson(doc, payload)) code = -2;       // cevap JSON değil
  }
  http.end();
  return code;
}

static void routeLookup() {
  char hex[8], cs[9];
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  snprintf(hex, sizeof(hex), "%s", routeHex);
  snprintf(cs, sizeof(cs), "%s", routeCallsign);
  xSemaphoreGive(dataMutex);

  int   state = ROUTE_ERROR;
  char  airline[28] = "", from[5] = "", to[5] = "", fromCity[14] = "", toCity[14] = "";
  char  acType[6] = "", acDesc[36] = "", owner[26] = "";
  float fromLat = 0, fromLon = 0, toLat = 0, toLon = 0;

  if (WiFi.status() == WL_CONNECTED) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc(&psramAllocator);
#else
    DynamicJsonDocument doc(8192);
#endif
    // Önce uçak + güzergâh birlikte; uçak tanınmıyorsa yalnızca çağrı adıyla
    char url[96];
    if (cs[0]) snprintf(url, sizeof(url), "https://api.adsbdb.com/v0/aircraft/%s?callsign=%s", hex, cs);
    else       snprintf(url, sizeof(url), "https://api.adsbdb.com/v0/aircraft/%s", hex);
    int code = routeHttpGet(url, doc);
    Serial.printf("adsbdb %s %s: HTTP %d\n", hex, cs, code);
    if (code != HTTP_CODE_OK && cs[0]) {
      snprintf(url, sizeof(url), "https://api.adsbdb.com/v0/callsign/%s", cs);
      code = routeHttpGet(url, doc);
      Serial.printf("adsbdb %s: HTTP %d\n", cs, code);
    }

    if (code == HTTP_CODE_OK) {
      state = ROUTE_UNKNOWN;
      JsonObject acft = doc["response"]["aircraft"];
      if (!acft.isNull()) {
        char maker[20], model[20];
        asciiFold(acType, sizeof(acType), acft["icao_type"] | "");
        asciiFold(maker, sizeof(maker), acft["manufacturer"] | "");
        asciiFold(model, sizeof(model), acft["type"] | "");
        snprintf(acDesc, sizeof(acDesc), "%.15s%s%.18s", maker, (maker[0] && model[0]) ? " " : "", model);
        asciiFold(owner, sizeof(owner), acft["registered_owner"] | "");
      }
      JsonObject fr = doc["response"]["flightroute"];
      if (!fr.isNull()) {
        // IATA kodu (IST) yoksa ICAO kodu (LTFM)
        const char* a = fr["origin"]["iata_code"] | "";
        asciiFold(from, sizeof(from), a[0] ? a : (fr["origin"]["icao_code"] | ""));
        a = fr["destination"]["iata_code"] | "";
        asciiFold(to, sizeof(to), a[0] ? a : (fr["destination"]["icao_code"] | ""));
        routeCity(fromCity, sizeof(fromCity), fr["origin"]["municipality"] | "", fr["origin"]["name"] | "");
        routeCity(toCity, sizeof(toCity), fr["destination"]["municipality"] | "", fr["destination"]["name"] | "");
        asciiFold(airline, sizeof(airline), fr["airline"]["name"] | "");
        fromLat = fr["origin"]["latitude"] | 0.0f;
        fromLon = fr["origin"]["longitude"] | 0.0f;
        toLat   = fr["destination"]["latitude"] | 0.0f;
        toLon   = fr["destination"]["longitude"] | 0.0f;
        if (from[0] && to[0]) state = ROUTE_OK;
      }
    } else if (code == 404) {
      state = ROUTE_UNKNOWN;                            // veritabanında yok
    }
  }

  xSemaphoreTake(dataMutex, portMAX_DELAY);
  if (strcmp(hex, routeHex) == 0 && strcmp(cs, routeCallsign) == 0) {   // bu arada başka uçak seçilmediyse
    routeState = state;
    snprintf(routeAirline,  sizeof(routeAirline),  "%s", airline);
    snprintf(routeFrom,     sizeof(routeFrom),     "%s", from);
    snprintf(routeTo,       sizeof(routeTo),       "%s", to);
    snprintf(routeFromCity, sizeof(routeFromCity), "%s", fromCity);
    snprintf(routeToCity,   sizeof(routeToCity),   "%s", toCity);
    snprintf(routeAcType,   sizeof(routeAcType),   "%s", acType);
    snprintf(routeAcDesc,   sizeof(routeAcDesc),   "%s", acDesc);
    snprintf(routeOwner,    sizeof(routeOwner),    "%s", owner);
    routeFromLat = fromLat;
    routeFromLon = fromLon;
    routeToLat   = toLat;
    routeToLon   = toLon;
    routeReady = true;
  }
  xSemaphoreGive(dataMutex);
}

// ---------- Harita karoları (OpenStreetMap) ----------
// Karolar bu arka plan görevinde indirilir (şifreli bağlantı geniş yığın ister)
// ve cihazın dosya sisteminde (FFat bölümü) saklanır: aynı karo ikinci kez
// indirilmez. OSM'nin kullanım kuralları bunu ve tanıtıcı bir User-Agent'ı şart koşar.
static volatile size_t tileLen = 0;
static volatile int  tileCode = 0;        // 0: tamam; değilse HTTP kodu ya da eksi hata
static volatile bool tileJob = false, tileDone = false;
static int  tileZ = 0, tileX = 0, tileY = 0;
static bool fsTried = false, fsReady = false, fsBroken = false;

// Dosya bölümünü bağlar. Bağlanamazsa yalnızca bölüm hiç kullanılmamışsa (baştaki 16 KB tamamen 0xFF, yani
// yeni ya da silinmiş flaş) biçimlendirir. İçinde veri olabilecek bir bölüm kendiliğinden asla biçimlendirilmez
// (defter, mesajlar, hava geçmişi, SSTV resimleri oradadır); o zaman fsBroken olur ve yalnızca FACTORY RESET siler.
static bool fsMountRaw();
// Bağlanınca: elektrik kesintisinde yarım kalan yeniden adlandırmaları tamamla (.tmp eksiksizdir)
static bool fsMount() {
  if (!fsMountRaw()) return false;
  static const char* const FILES[] = {"/qso.dat", "/mesh.dat", "/wx.dat", "/sstv/i.dat", "/repeaters.csv", "/repeaters_custom.csv"};
  for (const char* f : FILES) if (fsAtomicRecover(FFat, f)) Serial.printf("FFat: %s yarim kalan kayittan geri alindi\n", f);
  return true;
}
static bool fsMountRaw() {
  FsLockGuard guard;
  if (!guard.locked) return false;
  if (FFat.begin(false)) { fsBroken = false; return true; }
  const esp_partition_t* part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_FAT, nullptr);
  if (part == nullptr) { Serial.println("UYARI: FFat bolumu yok"); return false; }
  static uint8_t buf[512]; // guarded by FsLockGuard
  for (uint32_t off = 0; off < 16384 && off < part->size; off += sizeof(buf)) {
    if (esp_partition_read(part, off, buf, sizeof(buf)) != ESP_OK) { fsBroken = true; return false; }
    for (size_t i = 0; i < sizeof(buf); i++) if (buf[i] != 0xFF) {
      fsBroken = true;
      Serial.println("UYARI: FFat baglanamadi ve bos degil: kayitlar korunsun diye bicimlendirilmedi (FACTORY RESET bicimlendirir)");
      return false;
    }
  }
  Serial.println("FFat bos (ilk kullanim): bicimlendiriliyor");
  const bool ok = FFat.begin(true);
  if (ok) fsBroken = false;
  return ok;
}

// Harita belleği dolunca yer açar. Karoların tarihi tutulmadığı için "en eski" yerine "en az
// gerekli" olanlar silinir: önce ne kendi konumumuzun ne de o an çizilen haritanın çevresinde
// olan karolar (başka yerlere bakarken inenler), yetmezse şu an çizilen harita dışındakilerin
// hepsi. needFree bayt boş yer oluşunca durur.
const size_t TILE_PRUNE_FREE = 1536UL * 1024UL;
static long tileIndexX(double lon, int z);              // (aşağıda, harita bölümünde tanımlı)
static long tileIndexY(double lat, int z);
static double mapCenterLat();
static double mapCenterLon();

static bool tileNear(int z, long x, long y, double lat, double lon) {    // 480 piksellik görünüm en çok 3x3 karo kaplar
  return labs(x - tileIndexX(lon, z)) <= 1 && labs(y - tileIndexY(lat, z)) <= 1;
}

static int tilePrune(size_t needFree) {
  FsLockGuard guard;
  if (!guard.locked) return 0;
  int removed = 0;
  char path[48];
  for (int pass = 0; pass < 2; pass++) {
    File root = FFat.open("/t");
    if (!root || !root.isDirectory()) return removed;
    for (File zd = root.openNextFile(); zd; zd = root.openNextFile()) {
      if (!zd.isDirectory()) continue;
      const int z = atoi(zd.name());
      for (File xd = zd.openNextFile(); xd; xd = zd.openNextFile()) {
        if (!xd.isDirectory()) continue;
        const long x = atol(xd.name());
        for (File f = xd.openNextFile(); f; f = xd.openNextFile()) {
          const long y = atol(f.name());                // "123.png"
          f.close();
          const bool current = z == tileZ && tileNear(z, x, y, mapCenterLat(), mapCenterLon());
          const bool home = tileNear(z, x, y, homeLat, homeLon);
          if (current || (pass == 0 && home)) continue;
          snprintf(path, sizeof(path), "/t/%d/%ld/%ld.png", z, x, y);
          if (FFat.remove(path)) removed++;
          if (FFat.freeBytes() >= needFree) { Serial.printf("Harita bellegi: %d karo silindi\n", removed); return removed; }
        }
      }
    }
    root.close();
  }
  Serial.printf("Harita bellegi: %d karo silindi\n", removed);
  return removed;
}

// Bütün harita karolarını ve klasörlerini siler (/t altı). Bölümdeki öteki dosyalara (defter, mesajlar,
// hava geçmişi, SSTV resmi, röle listesi) dokunmaz. v5.18.1'e kadar bunun yerine bölüm biçimlendiriliyordu.
static int tileDeleteAll() {
  FsLockGuard guard;
  if (!guard.locked) return 0;
  int removed = 0;
  char path[48];
  File root = FFat.open("/t");
  if (!root || !root.isDirectory()) return 0;
  for (File zd = root.openNextFile(); zd; zd = root.openNextFile()) {
    if (!zd.isDirectory()) continue;
    const int z = atoi(zd.name());
    for (File xd = zd.openNextFile(); xd; xd = zd.openNextFile()) {
      if (!xd.isDirectory()) continue;
      const long x = atol(xd.name());
      for (File f = xd.openNextFile(); f; f = xd.openNextFile()) {
        snprintf(path, sizeof(path), "/t/%d/%ld/%s", z, x, f.name());
        f.close();
        if (FFat.remove(path)) removed++;
      }
      xd.close();
      snprintf(path, sizeof(path), "/t/%d/%ld", z, x);
      FFat.rmdir(path);
    }
    zd.close();
    snprintf(path, sizeof(path), "/t/%d", z);
    FFat.rmdir(path);
  }
  root.close();
  FFat.rmdir("/t");
  Serial.printf("Harita bellegi: %d karo silindi (oteki dosyalar duruyor)\n", removed);
  return removed;
}

// HTTPClient'ın indirdiğini doğrudan bir bellek alanına yazan akış
class MemStream : public Stream {
public:
  uint8_t* data = nullptr;
  size_t   len = 0, cap = 0;
  bool     overflow = false;
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t* buf, size_t n) override {
    if (len + n > cap) { overflow = true; return 0; }
    memcpy(data + len, buf, n);
    len += n;
    return n;
  }
  int  available() override { return 0; }
  int  read() override { return -1; }
  int  peek() override { return -1; }
  void flush() override {}
};

// Karo işi üç ayrı adımdır, çünkü dosya sistemi işlemleri sırasında ekran
// bozulur: flaş yazılır/okunurken işlemci PSRAM'e erişimi kısa süre durdurur ve
// LCD o an görüntüsünü (PSRAM'deki kare tamponunu) okuyamaz. Ana döngü bu yüzden
// TILE_CACHE ve TILE_SAVE adımlarını ekran tek renkken (bozulma görünmez) ister.
enum { TILE_CACHE = 0, TILE_NET, TILE_SAVE };
static int tileOp = TILE_CACHE;
static volatile uint32_t osmBackoffUntilMs = 0;         // HTTP 429 / 403 sonrası 60 sn OSM bekleme süresi

static void tileRun() {
  TileBufLock tbGuard;
  if (!tbGuard.locked || tileBuf == nullptr) { tileCode = -102; tileLen = 0; return; }
  char path[48];
  snprintf(path, sizeof(path), "/t/%d/%d/%d.png", tileZ, tileX, tileY);

  if (tileOp == TILE_CACHE) {                           // dosyadan oku; yoksa -110
    FsLockGuard guard;
    if (!guard.locked) { tileLen = 0; tileCode = -110; return; }
    if (!fsTried) {                                     // ilk kullanım: bölüm boşsa biçimlendirilir (fsMount)
      fsTried = true;
      fsReady = fsMount();
      if (!fsReady) Serial.println("UYARI: FFat baglanamadi; harita karolari saklanmayacak.");
    }
    tileLen = 0;
    tileCode = -110;
    if (fsReady && FFat.exists(path)) {
      File f = FFat.open(path, "r");
      if (f) {
        const size_t n = f.size();
        if (n > 0 && n <= TILE_BUF_SIZE && f.read(tileBuf, n) == n) {
          tileLen = n;
          tileCode = 0;
        }
        f.close();
      }
    }
    return;
  }

  if (tileOp == TILE_SAVE) {                            // tileBuf'taki karoyu sakla
    FsLockGuard guard;
    tileCode = 0;
    if (!guard.locked || !fsReady || tileLen == 0) return;
    if (FFat.freeBytes() < tileLen + 64 * 1024) {       // yer azaldı: önce gereksiz karoları sil
      tilePrune(TILE_PRUNE_FREE);
      if (FFat.freeBytes() < tileLen + 64 * 1024) {     // yine yetmiyorsa karo saklanmaz (bölüm asla biçimlendirilmez:
        Serial.println("Harita bellegi dolu: karo saklanmadi");   // defter, mesajlar, resim de oradadır)
        return;
      }
    }
    char dir[32];
    FFat.mkdir("/t");
    snprintf(dir, sizeof(dir), "/t/%d", tileZ);
    FFat.mkdir(dir);
    snprintf(dir, sizeof(dir), "/t/%d/%d", tileZ, tileX);
    FFat.mkdir(dir);
    File f = FFat.open(path, "w");
    if (f) {
      const size_t w = f.write(tileBuf, tileLen);
      f.close();
      if (w != tileLen) FFat.remove(path);
    }
    return;
  }

  // TILE_NET: internetten indir (dosya sistemine dokunmaz)
  tileLen = 0;
  if (WiFi.status() != WL_CONNECTED) { tileCode = -100; return; }
  char url[80];
  snprintf(url, sizeof(url), "https://tile.openstreetmap.org/%d/%d/%d.png", tileZ, tileX, tileY);
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, url)) { tileCode = -1; return; }
  http.setUserAgent(USER_AGENT);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    MemStream ms;
    ms.data = tileBuf;
    ms.cap  = TILE_BUF_SIZE;
    const int written = http.writeToStream(&ms);
    if (written > 0 && !ms.overflow) { tileLen = ms.len; code = 0; }
    else                             { code = -3; }
  } else if (code == 429 || code == 403) {
    osmBackoffUntilMs = millis() + 60000UL;             // OSM kullanım politikası: 429/403'te 60 sn geri çekil
  }
  http.end();
  Serial.printf("Karo %d/%d/%d: %s\n", tileZ, tileX, tileY, code == 0 ? "indirildi" : "HATA");
  tileCode = code;
}

// ---------- APRS-IS bağlantısı ----------
// Bağlanma (birkaç saniye sürebilir) bu görevde yapılır; gelen satırları ana
// döngü okur. Giriş satırındaki "filter r/enlem/boylam/km" yalnızca o çevredeki
// istasyonların paketlerini ister. İsteğe bağlı beacon ve mesajlaşma kullanıcı onayıyla gönderilir.
enum { APRS_OFF = 0, APRS_CONNECTING, APRS_ONLINE };
static WiFiClient aprsClient;
static volatile int  aprsState = APRS_OFF;
static volatile bool aprsJob = false;
static char* aprsLogin = nullptr;                       // (v5.37: sonuna açılışlardaki istasyonlar için b/ süzgeci eklenebilir)

static void aprsConnect() {
  aprsClient.stop();
  bool ok = false;
  const char* srv = aprsServer[0] ? aprsServer : APRS_SERVER;
  const uint16_t prt = aprsPort ? aprsPort : APRS_PORT;
  if (WiFi.status() == WL_CONNECTED && aprsClient.connect(srv, prt, 6000)) {
    aprsClient.print(aprsLogin);
    ok = true;
  }
  Serial.printf("APRS-IS %s:%u: %s\n", srv, (unsigned)prt, ok ? "baglandi" : "baglanamadi");
  aprsState = ok ? APRS_ONLINE : APRS_OFF;
}

// ---------- DMR: BrandMeister "Last Heard" akışı ----------
// BrandMeister'ın kendi sayfalarının kullandığı canlı akış: ağda başlayan ve
// biten her konuşma için bir kayıt gelir (ses değil, yalnızca kim / hangi grup).
// Bağlantı şifreli bir WebSocket'tir; üzerinde Socket.IO (Engine.IO v4) konuşulur.
// Belgelenmiş resmî bir arayüz değildir; BrandMeister değiştirirse bu mod çalışmaz.
const char* DMR_HOST = "api.brandmeister.network";
const char* DMR_PATH = "/lh/?version=2&EIO=4&transport=websocket";
enum { DMR_OFF = 0, DMR_CONNECTING, DMR_ONLINE };
static WiFiClientSecure dmrClient;
static volatile int  dmrState = DMR_OFF;
static volatile bool dmrJob = false;
static volatile bool otDnsJob = false, otDnsDone = false, otDnsOk = false;
static char          otDnsHost[48] = "";
static IPAddress     otDnsResult;

// Şifreli bağlantıyı kurar ve HTTP'den WebSocket'e geçiş ister (görevde çalışır)
// DMR'ın BrandMeister websocket'i kurulurken iç bellek azsa true: tamponları doğrudan PSRAM'e gider.
// v5.12.1'de her zaman PSRAM'e konuyordu: bellek yetti ama ekran yine atladı ve ses çözme 7 ms'den
// 45 ms'ye çıktı (akışın şifresi PSRAM'de çözülünce önbellek ve PSRAM yolu doluyor). Artık yalnızca
// iç bellek gerçekten azken; normalde iç bellekte durur ve ses çözücü açılırken yer yoksa APRS/MESH bekler.
static volatile bool     tlsPreferPsram = false;
static void dmrConnect() {
  dmrClient.stop();
  dmrClient.setInsecure();
  bool ok = false;
  char head[20] = "";
  const char* host = DMR_HOST;
  tlsPreferPsram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) < 32000;   // (yalnızca iç bellek kritik azsa PSRAM'e: bkz. tlsCalloc)
  if (tlsPreferPsram) Serial.printf("DMR: ic bellek az (bos %u), websocket tamponlari PSRAM'de\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  const bool connected = WiFi.status() == WL_CONNECTED && dmrClient.connect(host, 443);
  tlsPreferPsram = false;
  if (connected) {
    // Anahtar rastgele 16 baytın base64 yazımıdır; sunucu yalnızca biçimine bakar
    static const char* const B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    char key[25];
    uint32_t r = micros() ^ 0x5bd1e995u;
    for (int i = 0; i < 21; i++) { r = r * 1664525u + 1013904223u; key[i] = B64[(r >> 24) & 63]; }
    key[21] = "AQgw"[(r >> 8) & 3];
    key[22] = key[23] = '=';
    key[24] = '\0';
    char req[460];
    snprintf(req, sizeof(req),
             "GET %s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
             "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nUser-Agent: %s\r\n\r\n",
             DMR_PATH, host, key, USER_AGENT);
    dmrClient.print(req);

    // Cevap başlığı boş satırla biter; "HTTP/1.1 101" ile başlıyorsa geçiş kabul edilmiştir
    size_t hn = 0;
    int ends = 0;                                       // art arda gelen \r\n\r\n karakter sayısı
    const uint32_t t0 = millis();
    while (ends < 4 && millis() - t0 < 8000) {
      const int c = dmrClient.read();
      if (c < 0) {
        if (!dmrClient.connected()) break;              // soket kapandı: 8 sn boşuna bekleme
        delay(10);
        continue;
      }
      if (hn < sizeof(head) - 1) { head[hn++] = (char)c; head[hn] = '\0'; }
      ends = (c == ((ends & 1) ? '\n' : '\r')) ? ends + 1 : (c == '\r' ? 1 : 0);
    }
    ok = (ends == 4) && strncmp(head, "HTTP/1.1 101", 12) == 0;
  }
  if (!ok) dmrClient.stop();
  Serial.printf("DMR %s: %s %.19s\n", host, ok ? "baglandi" : "baglanamadi", head);
  dmrState = ok ? DMR_ONLINE : DMR_OFF;
}

// ---------- Uydular: yörünge verisi ve geçiş listesi ----------
// Yörünge öğeleri CelesTrak'tan (celestrak.org) OMM / JSON biçiminde alınır:
// önce "amateur" grubu tek istekte, grupta bulunmayan uydular tek tek.
// CelesTrak veriyi yaklaşık iki saatte bir yeniler; aynı verinin daha sık
// istenmemesini ve 200 dışında bir cevapta sorgunun hemen kesilmesini şart koşar.
// Bu yüzden öğeler cihazda saklanır, 12 saatte bir yenilenir ve hata alınırsa
// 6 saat boyunca yeniden denenmez.
const uint32_t SAT_REFRESH_S = 12UL * 3600UL;     // öğelerin yenilenme aralığı
const uint32_t SAT_BACKOFF_S = 6UL * 3600UL;      // hatadan sonra bekleme
const uint32_t SAT_PARTIAL_RETRY_S = 30UL * 60UL; // kısmi indirme hatasında (ör. ISS eksik) erken yeniden deneme
const uint32_t SAT_RECALC_S = 6UL * 3600UL;       // geçiş listesi bu aralıkla yeniden hesaplanır (kartta hesap ~25 sn sürüyor)
const int      SAT_WINDOW_H = 48;                 // geçişler kaç saat ileriye kadar hesaplanır
const int      SAT_MAX_PASSES = 160;              // bütün uyduların toplamı
const int      SAT_PER_SAT = 40;                  // bir uydu için en çok
const int      SAT_MIN_EL_STEPS = 4, SAT_ALARM_STEPS = 3;
static const uint8_t SAT_MIN_EL[SAT_MIN_EL_STEPS] = {5, 10, 20, 30};    // en yüksek noktası bundan alçak geçişler listelenmez
static const uint8_t SAT_ALARM_MIN[SAT_ALARM_STEPS] = {1, 2, 5};        // uyarı doğuştan kaç dakika önce çalar
enum { DOP_5K = 0, DOP_2K5, DOP_1K, DOP_LIN, DOP_MODES };
static const char* const DOP_MODE_LABEL[DOP_MODES] = {"5 kHz", "2.5 kHz", "1 kHz", "LINEAR"};

uint8_t  satMinElIdx = 0, satAlarmIdx = 1;        // ayarlar (kalıcı)
uint8_t  satDopStepIdx = DOP_5K;                  // Doppler adım ayarı (kalıcı)
uint16_t satEnabled = 0xFFFF;                     // izlenen uydular: SAT_LIST sırasıyla bit bit

static SatOrbit* satOrbits = nullptr;             // [SAT_COUNT], PSRAM
static uint16_t  satHaveMask = 0;                 // hangi uyduların öğesi var
static uint32_t  satFetchedUnix = 0;              // öğelerin indirildiği an
static uint32_t  satRetryUnix = 0;                // bundan önce yeniden indirme denenmez
static bool      satPartialMissing = false;       // son indirmede bazı uydular eksik kaldı
static bool      satForceFetch = false;           // kullanıcı elle REFRESH TLE istedi
static uint32_t  satManualReqMs = 0;
static int       satHttp = 0;                     // son indirme denemesinin sonucu (0: yok / başarılı)
static SatPass*  satPasses = nullptr;             // [SAT_MAX_PASSES], doğuş zamanına göre sıralı (PSRAM)
static int       satPassCount = 0;
static uint32_t  satPassesUnix = 0;               // geçiş listesinin hesaplandığı an
static double    satPassLat = 0, satPassLon = 0;  // hangi konum,
static uint8_t   satPassMinEl = 0;                // hangi en az yükseklik
static uint16_t  satPassMask = 0;                 // ve hangi uydular için
// Arka plan göreviyle paylaşılanlar
static volatile bool satJob = false, satBusy = false, satReady = false;
static bool      satWantFetch = false, satNewElements = false, satPendPartial = false;
static SatOrbit* satPendOrbits = nullptr;
static uint16_t  satPendMask = 0;
static SatPass*  satPendPasses = nullptr;
static SatPass*  satOnePasses = nullptr;          // [SAT_PER_SAT] tek uydunun geçişleri için çalışma alanı
static bool      satPendFetchOnly = false;        // biten iş yalnızca indirmeydi (geçişler sonraki işte)
// Son indirme denemesinin zamanı; yazılımsal yeniden başlatmada (çökme dahil) korunur. Cihaz bir
// hata yüzünden art arda yeniden başlarsa CelesTrak'a her seferinde yeniden istek gitmesin diye.
RTC_NOINIT_ATTR static uint32_t satAttemptUnix;
RTC_NOINIT_ATTR static uint32_t satAttemptMagic;
const uint32_t SAT_ATTEMPT_MAGIC = 0x5A7E11E5UL;
const uint32_t SAT_ATTEMPT_GAP_S = 30UL * 60UL;   // iki indirme denemesi arasında en az bu kadar beklenir
static int       satPendCount = 0, satPendHttp = 0;
static double    satJobLat = 0, satJobLon = 0, satJobAltM = 0.0;
static uint8_t   satJobMinEl = 5;
static uint16_t  satJobMask = 0;
static uint32_t  satAllocFailMs = 0;

static bool satAlloc() {
  if (satOrbits != nullptr) return true;
  if (satAllocFailMs != 0 && millis() - satAllocFailMs < 10000) return false;
  satOrbits     = (SatOrbit*)ps_malloc(sizeof(SatOrbit) * SAT_COUNT);
  satPendOrbits = (SatOrbit*)ps_malloc(sizeof(SatOrbit) * SAT_COUNT);
  satPasses     = (SatPass*)ps_malloc(sizeof(SatPass) * SAT_MAX_PASSES);
  satPendPasses = (SatPass*)ps_malloc(sizeof(SatPass) * SAT_MAX_PASSES);
  satOnePasses  = (SatPass*)ps_malloc(sizeof(SatPass) * SAT_PER_SAT);
  if (!satOrbits || !satPendOrbits || !satPasses || !satPendPasses || !satOnePasses) {
    free(satOrbits);     satOrbits = nullptr;
    free(satPendOrbits); satPendOrbits = nullptr;
    free(satPasses);     satPasses = nullptr;
    free(satPendPasses); satPendPasses = nullptr;
    free(satOnePasses);  satOnePasses = nullptr;
    satAllocFailMs = millis() ? millis() : 1;
    return false;
  }
  memset(satOrbits, 0, sizeof(SatOrbit) * SAT_COUNT);
  memset(satPendOrbits, 0, sizeof(SatOrbit) * SAT_COUNT);
  return true;
}

// JSON alanını sayı olarak okur (sayı ya da tırnak içinde sayı olabilir)
static double satJsonNumber(JsonVariant v) {
  if (v.is<const char*>()) return strtod(v.as<const char*>(), nullptr);
  return v.as<double>();
}

// CelesTrak cevabını tileBuf'a indirir (yaklaşık 60 KB'lik grup listesi dahili belleğe sığmaz)
static int satDownloadOnce(const char* url, size_t& len);
// Bağlantı kurulamazsa (-1: çoğu zaman şifreli bağlantının el sıkışması bellek yüzünden yarım kalır) bir kez daha dener
static int satDownload(const char* url, size_t& len) {
  int code = satDownloadOnce(url, len);
  if (code == -1) {
    delay(400);
    code = satDownloadOnce(url, len);
    Serial.printf("Indirme: baglanti kurulamadi, yeniden denendi -> %d (bos ic bellek %u)\n", code, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  }
  return code;
}

static int satDownloadOnce(const char* url, size_t& len) {
  len = 0;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(USER_AGENT);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    MemStream ms;
    ms.data = tileBuf;
    ms.cap  = TILE_BUF_SIZE;
    const int written = http.writeToStream(&ms);
    if (ms.overflow || written < 0) code = -3;          // akış hatası veya tampon taşması
    else if (written == 0)          code = 204;         // gerçek boş yanıt ("rapor yok")
    else                            len = ms.len;
  }
  http.end();
  return code;
}

// tileBuf'taki OMM listesini tarar; listemizdeki uyduların öğelerini orbits[]'e
// yazar ve mask'te işaretler. Kayıtlar düz (iç içe olmayan) nesneler olduğundan
// her biri ayrı ayrı çözülür; böylece bütün liste için büyük bir belge gerekmez.
static int satIngest(size_t len, SatOrbit* orbits, uint16_t& mask) {
  int found = 0;
  size_t i = 0;
  while (i < len) {
    while (i < len && tileBuf[i] != '{') i++;
    if (i >= len) break;
    // Tırnak içi '}' karakterlerini atlayarak nesne sınırını bul
    size_t j = i + 1;
    int depth = 1;
    bool inStr = false, esc = false;
    while (j < len && depth > 0) {
      const char ch = (char)tileBuf[j];
      if (inStr) {
        if (esc) esc = false;
        else if (ch == '\\') esc = true;
        else if (ch == '"')  inStr = false;
      } else {
        if (ch == '"')      inStr = true;
        else if (ch == '{') depth++;
        else if (ch == '}') depth--;
      }
      if (depth > 0) j++;
    }
    if (depth != 0 || j >= len) break;
#if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc(&psramAllocator);
#else
    DynamicJsonDocument doc(2048);
#endif
    if (!deserializeJson(doc, (const char*)(tileBuf + i), j - i + 1)) {
      const uint32_t catnr = (uint32_t)satJsonNumber(doc["NORAD_CAT_ID"]);
      if (catnr != 0) {
        const char* objName = doc["OBJECT_NAME"] | "";
        for (int k = 0; k < SAT_COUNT; k++) {
          if (SAT_LIST[k].catnr != catnr) continue;
          SatOrbit n;
          memset(&n, 0, sizeof(n));
          n.epochUnix        = satParseEpoch(doc["EPOCH"] | "");
          n.meanMotionRevDay = satJsonNumber(doc["MEAN_MOTION"]);
          n.eccentricity     = satJsonNumber(doc["ECCENTRICITY"]);
          n.inclinationDeg   = satJsonNumber(doc["INCLINATION"]);
          n.raanDeg          = satJsonNumber(doc["RA_OF_ASC_NODE"]);
          n.argPerigeeDeg    = satJsonNumber(doc["ARG_OF_PERICENTER"]);
          n.meanAnomalyDeg   = satJsonNumber(doc["MEAN_ANOMALY"]);
          n.bstar            = satJsonNumber(doc["BSTAR"]);
          if (n.epochUnix > 0 && n.meanMotionRevDay > 0 && satInit(n)) {
            orbits[k] = n;
            mask |= (uint16_t)(1u << k);
            found++;
            if (k >= SAT_FIXED_COUNT && objName[0] && !satCustom[k - SAT_FIXED_COUNT].name[0]) {
              snprintf(satCustom[k - SAT_FIXED_COUNT].name, sizeof(satCustom[0].name), "%.7s", objName);
              satSyncTable();
            }
          }
        }
      }
    }
    i = j + 1;
  }
  return found;
}

static void satYield() { vTaskDelay(1); }

// Arka plan görevinde çalışır. İstenmişse yalnızca öğeleri indirir (sonuç saklandıktan sonra
// geçişler ayrı bir işte hesaplanır); istenmemişse geçişleri hesaplar.
static void satRun() {
  memcpy(satPendOrbits, satOrbits, sizeof(SatOrbit) * SAT_COUNT);
  satPendMask = satHaveMask;
  satPendHttp = 0;
  satNewElements = false;
  satPendPartial = false;
  satPendFetchOnly = satWantFetch;

  if (satWantFetch && WiFi.status() == WL_CONNECTED && tileBuf != nullptr) {
    TileBufLock tbGuard;
    if (!tbGuard.locked) { satPendHttp = -1; satReady = true; return; }
    size_t len = 0;
    uint16_t got = 0;
    uint16_t wanted = 0;
    for (int k = 0; k < SAT_COUNT; k++) if (SAT_LIST[k].catnr != 0) wanted |= (uint16_t)(1u << k);
    int code = satDownload("https://celestrak.org/NORAD/elements/gp.php?GROUP=amateur&FORMAT=json", len);
    Serial.printf("Uydu verisi (CelesTrak, amator grubu): HTTP %d, %u bayt\n", code, (unsigned)len);
    if (code == HTTP_CODE_OK) {
      satIngest(len, satPendOrbits, got);
      // Grupta olmayanlar (ve kullanıcı özel CATNR'ları) katalog numarasıyla tek tek sorulur
      for (int k = 0; k < SAT_COUNT && code == HTTP_CODE_OK; k++) {
        if (SAT_LIST[k].catnr == 0 || (got & (1u << k))) continue;
        char url[96];
        snprintf(url, sizeof(url), "https://celestrak.org/NORAD/elements/gp.php?CATNR=%lu&FORMAT=json", (unsigned long)SAT_LIST[k].catnr);
        code = satDownload(url, len);
        if (code == HTTP_CODE_OK) satIngest(len, satPendOrbits, got);
        Serial.printf("Uydu verisi (%s): HTTP %d, %s\n", SAT_LIST[k].name, code, (got & (1u << k)) ? "alindi" : "veri yok");
      }
      if (got != 0) {
        satPendMask |= got;
        satNewElements = true;
        if ((got & wanted) != wanted && code != HTTP_CODE_OK) {
          satPendPartial = true;
          satPendHttp = code != 0 ? code : -1;
        }
      } else {
        satPendHttp = (code != HTTP_CODE_OK) ? (code != 0 ? code : -1) : -2;
      }
    } else {
      satPendHttp = code != 0 ? code : -1;
    }
  }
  if (satPendFetchOnly) { satReady = true; return; }

  // Seçili uyduların geçişleri tek listede toplanır; küresel en erken 160 geçiş korunur
  satPendCount = 0;
  const uint32_t now = (uint32_t)time(nullptr);
  const uint32_t startMs = millis();
  SatPass* one = satOnePasses;
  satYieldHook = satYield;
  for (int k = 0; k < SAT_COUNT; k++) {
    if (SAT_LIST[k].catnr == 0 || !(satJobMask & satPendMask & (1u << k))) continue;
    const int n = satFindPasses(satPendOrbits[k], satJobLat, satJobLon, satJobAltM, now, SAT_WINDOW_H, (float)satJobMinEl, one, SAT_PER_SAT);
    for (int i = 0; i < n; i++) {
      one[i].sat = (uint8_t)k;
      if (satPendCount < SAT_MAX_PASSES) {
        int j = satPendCount++;
        while (j > 0 && satPendPasses[j - 1].aos > one[i].aos) { satPendPasses[j] = satPendPasses[j - 1]; j--; }
        satPendPasses[j] = one[i];
      } else if (one[i].aos < satPendPasses[SAT_MAX_PASSES - 1].aos) {
        // En geç AOS'lu kaydı çıkar, daha erken bu geçişi sıralı ekle (RS-44/FO-29 düşmesin)
        int j = SAT_MAX_PASSES - 1;
        while (j > 0 && satPendPasses[j - 1].aos > one[i].aos) { satPendPasses[j] = satPendPasses[j - 1]; j--; }
        satPendPasses[j] = one[i];
      }
    }
    // Uydular arasında nefes al ve acil harita karosu isteği varsa bekletmeden işle
    if (tileJob) {
      tileJob = false;
      tileRun();
      tileDone = true;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  satYieldHook = nullptr;
  Serial.printf("Uydu gecisleri: %d gecis, hesap %lu ms\n", satPendCount, (unsigned long)(millis() - startMs));
  satReady = true;
}

// Öğeleri cihazın belleğinde saklar / oradan okur (yeniden başlatmalarda yeniden
// indirmemek için). Yalnızca ham öğeler saklanır; SGP4 sabitleri okurken yeniden üretilir.
struct SatStored { uint32_t catnr; double e[8]; };

static void satSave() {
  SatStored st[SAT_COUNT];
  int n = 0;
  for (int k = 0; k < SAT_COUNT; k++) {
    if (SAT_LIST[k].catnr == 0 || !(satHaveMask & (1u << k))) continue;
    const SatOrbit& o = satOrbits[k];
    st[n].catnr = SAT_LIST[k].catnr;
    st[n].e[0] = o.epochUnix;  st[n].e[1] = o.meanMotionRevDay; st[n].e[2] = o.eccentricity;   st[n].e[3] = o.inclinationDeg;
    st[n].e[4] = o.raanDeg;    st[n].e[5] = o.argPerigeeDeg;    st[n].e[6] = o.meanAnomalyDeg; st[n].e[7] = o.bstar;
    n++;
  }
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putBytes("sorbs", st, sizeof(SatStored) * n);
  prefs.putULong("sfetch", satFetchedUnix);
  prefs.remove("sorb");                                 // 2.13'ün tek uyduluk kaydı
  prefs.remove("sname");
  prefs.end();
}

static void satLoad() {
  SatStored st[SAT_COUNT];
  Preferences prefs;
  prefs.begin("airradar", true);
  const size_t bytes = prefs.getBytesLength("sorbs");
  if (bytes >= sizeof(SatStored) && bytes <= sizeof(st) && bytes % sizeof(SatStored) == 0) {
    prefs.getBytes("sorbs", st, bytes);
    satFetchedUnix = prefs.getULong("sfetch", 0);
    for (size_t i = 0; i < bytes / sizeof(SatStored); i++) {
      if (st[i].catnr == 0) continue;
      for (int k = 0; k < SAT_COUNT; k++) {
        if (SAT_LIST[k].catnr != st[i].catnr) continue;
        SatOrbit o;
        memset(&o, 0, sizeof(o));
        o.epochUnix = st[i].e[0];  o.meanMotionRevDay = st[i].e[1]; o.eccentricity = st[i].e[2];   o.inclinationDeg = st[i].e[3];
        o.raanDeg = st[i].e[4];    o.argPerigeeDeg = st[i].e[5];    o.meanAnomalyDeg = st[i].e[6]; o.bstar = st[i].e[7];
        if (o.epochUnix > 0 && satInit(o)) { satOrbits[k] = o; satHaveMask |= (uint16_t)(1u << k); }
      }
    }
  }
  prefs.end();
}

// Türkiye il sınırları (Natural Earth 1:10m admin-1, kamu malı), 440x192 haritaya göre sadeleştirilmiş.
// Boylam 25.5..45.0, enlem 35.7..42.3. Her nokta üç bayt: x (düşük, yüksek), y; 255,255,255 halka sonu.
const float TR_LON0 = 25.5f, TR_LON1 = 45.0f, TR_LAT0 = 35.7f, TR_LAT1 = 42.3f;
const int TR_W = 440, TR_H = 192, TR_PROVS = 81, TR_RINGS = 85;
static const uint8_t TR_OUTLINE[] PROGMEM = {
  235,0,158,233,0,161,230,0,161,228,0,162,227,0,163,229,0,162,230,0,162,228,0,163,228,0,164,230,0,163,
  228,0,166,225,0,165,226,0,166,224,0,166,222,0,168,215,0,163,213,0,162,216,0,160,216,0,153,213,0,152,
  212,0,147,210,0,143,211,0,138,210,0,134,211,0,133,216,0,133,219,0,130,227,0,132,229,0,132,228,0,126,
  236,0,121,240,0,114,245,0,111,248,0,116,246,0,119,245,0,126,245,0,133,243,0,135,239,0,135,236,0,143,
  236,0,148,239,0,149,239,0,151,238,0,154,237,0,154,235,0,156,235,0,158,255,255,255,18,1,139,13,1,136,
  14,1,133,16,1,130,29,1,128,30,1,127,31,1,124,36,1,119,40,1,119,39,1,121,44,1,122,54,1,119,
  54,1,121,54,1,123,50,1,125,50,1,127,48,1,128,48,1,130,47,1,130,46,1,131,48,1,131,48,1,132,
  46,1,133,47,1,133,44,1,134,46,1,135,41,1,136,37,1,140,32,1,140,30,1,142,28,1,141,27,1,141,
  23,1,139,18,1,139,255,255,255,99,0,105,104,0,102,107,0,94,110,0,92,112,0,90,116,0,93,121,0,90,
  123,0,92,130,0,88,134,0,93,140,0,93,139,0,96,140,0,97,138,0,102,138,0,106,134,0,110,130,0,113,
  129,0,112,126,0,110,119,0,117,114,0,119,107,0,125,105,0,131,98,0,132,97,0,130,94,0,129,94,0,126,
  102,0,120,99,0,113,96,0,112,99,0,105,255,255,255,172,1,77,171,1,83,169,1,85,163,1,84,162,1,85,
  162,1,86,159,1,87,155,1,86,152,1,87,144,1,84,143,1,86,140,1,87,140,1,88,141,1,88,141,1,92,
  131,1,95,130,1,96,131,1,89,126,1,82,127,1,74,124,1,73,122,1,71,126,1,70,129,1,68,133,1,69,
  140,1,67,145,1,67,146,1,68,147,1,73,148,1,73,151,1,72,153,1,72,155,1,75,159,1,77,172,1,77,
  255,255,255,188,0,104,190,0,102,189,0,98,190,0,96,193,0,97,194,0,99,197,0,98,198,0,102,197,0,106,
  200,0,107,200,0,111,202,0,113,203,0,114,195,0,125,180,0,127,177,0,124,175,0,119,178,0,110,180,0,106,
  188,0,104,255,255,255,216,0,35,225,0,37,230,0,41,238,0,42,240,0,41,242,0,38,243,0,38,247,0,42,
  246,0,43,248,0,45,246,0,50,244,0,50,244,0,52,241,0,53,239,0,54,235,0,52,233,0,52,231,0,57,
  227,0,59,226,0,61,222,0,61,222,0,57,224,0,54,225,0,51,224,0,49,218,0,47,216,0,46,215,0,43,
  216,0,35,255,255,255,154,0,55,157,0,51,157,0,47,160,0,46,168,0,50,175,0,57,177,0,57,178,0,55,
  183,0,57,182,0,66,178,0,67,175,0,75,176,0,77,178,0,81,182,0,90,187,0,94,190,0,95,189,0,98,
  190,0,102,188,0,104,180,0,106,177,0,102,178,0,95,176,0,93,172,0,90,170,0,90,169,0,93,166,0,91,
  162,0,95,160,0,94,157,0,96,153,0,94,149,0,95,144,0,91,148,0,88,146,0,86,146,0,80,143,0,75,
  144,0,72,141,0,69,141,0,66,134,0,66,133,0,65,130,0,65,128,0,66,126,0,66,123,0,66,121,0,63,
  124,0,60,126,0,55,130,0,57,134,0,56,137,0,58,145,0,57,151,0,54,154,0,55,255,255,255,160,0,181,
  155,0,178,147,0,167,143,0,166,132,0,160,119,0,159,117,0,157,114,0,161,114,0,168,112,0,172,113,0,173,
  111,0,177,110,0,175,107,0,174,105,0,175,104,0,176,103,0,176,98,0,178,94,0,180,93,0,178,92,0,178,
  93,0,177,88,0,177,88,0,175,87,0,177,85,0,175,87,0,170,90,0,169,90,0,168,92,0,166,92,0,162,
  95,0,157,97,0,155,99,0,149,108,0,145,111,0,147,119,0,147,123,0,143,125,0,144,130,0,142,134,0,144,
  143,0,145,154,0,155,154,0,158,157,0,160,158,0,166,161,0,171,161,0,175,160,0,181,255,255,255,131,1,21,
  135,1,21,134,1,23,135,1,24,136,1,23,139,1,27,143,1,29,141,1,31,143,1,31,144,1,33,148,1,33,
  149,1,35,135,1,41,134,1,49,128,1,49,123,1,42,123,1,40,124,1,37,128,1,34,128,1,32,126,1,25,
  128,1,23,129,1,21,131,1,21,255,255,255,126,1,25,128,1,32,128,1,34,124,1,37,123,1,40,117,1,40,
  115,1,41,115,1,44,112,1,50,109,1,48,103,1,51,101,1,49,102,1,45,97,1,43,102,1,36,100,1,33,
  98,1,29,103,1,26,105,1,23,110,1,24,112,1,26,115,1,23,120,1,23,126,1,25,255,255,255,43,0,142,
  41,0,144,38,0,144,39,0,142,39,0,140,38,0,141,39,0,137,34,0,135,39,0,133,40,0,131,39,0,129,
  46,0,126,53,0,126,58,0,125,62,0,125,69,0,122,72,0,122,74,0,125,74,0,130,77,0,133,73,0,137,
  70,0,137,69,0,138,70,0,140,67,0,140,63,0,137,60,0,141,57,0,141,51,0,140,45,0,138,43,0,142,
  255,255,255,47,0,58,52,0,58,54,0,56,52,0,55,49,0,52,51,0,51,57,0,53,54,0,56,61,0,55,
  59,0,58,60,0,60,59,0,62,62,0,67,63,0,70,69,0,74,72,0,74,72,0,77,74,0,78,77,0,78,
  78,0,79,77,0,84,75,0,88,71,0,89,71,0,91,69,0,91,64,0,93,60,0,95,59,0,94,56,0,89,
  53,0,89,54,0,87,54,0,86,49,0,86,45,0,84,43,0,85,42,0,83,40,0,82,29,0,91,28,0,88,
  25,0,88,26,0,87,26,0,88,30,0,84,29,0,83,32,0,82,33,0,80,31,0,79,26,0,80,27,0,75,
  30,0,75,34,0,73,40,0,74,44,0,71,45,0,63,43,0,62,47,0,59,47,0,58,255,255,255,49,0,48,
  50,0,48,50,0,49,47,0,50,46,0,49,46,0,48,49,0,48,255,255,255,150,0,20,153,0,17,160,0,14,
  165,0,13,166,0,18,165,0,19,165,0,21,162,0,23,161,0,25,158,0,28,153,0,28,154,0,26,152,0,22,
  150,0,20,255,255,255,103,1,110,106,1,109,108,1,110,109,1,117,106,1,123,104,1,123,103,1,127,106,1,129,
  110,1,131,112,1,133,105,1,138,102,1,139,100,1,138,98,1,134,95,1,132,95,1,129,97,1,127,99,1,122,
  99,1,113,103,1,111,103,1,110,255,255,255,78,1,66,74,1,65,72,1,66,68,1,66,67,1,63,68,1,59,
  67,1,51,68,1,49,69,1,49,72,1,51,75,1,52,82,1,51,84,1,59,89,1,60,88,1,63,82,1,66,
  78,1,66,255,255,255,116,0,57,118,0,62,116,0,62,114,0,64,113,0,68,109,0,69,107,0,71,107,0,74,
  105,0,77,100,0,78,95,0,75,94,0,73,94,0,70,97,0,69,95,0,64,95,0,62,98,0,58,97,0,56,
  99,0,52,100,0,51,103,0,56,105,0,56,111,0,55,113,0,57,116,0,57,255,255,255,82,1,82,84,1,80,
  87,1,81,90,1,79,93,1,82,96,1,83,98,1,85,98,1,87,100,1,94,97,1,99,100,1,104,93,1,107,
  84,1,107,82,1,109,82,1,111,78,1,111,76,1,107,78,1,104,79,1,104,80,1,102,77,1,96,80,1,91,
  79,1,89,72,1,93,72,1,86,75,1,85,76,1,84,79,1,83,80,1,81,82,1,82,255,255,255,127,1,98,
  134,1,94,138,1,93,139,1,97,143,1,100,142,1,102,139,1,104,136,1,109,132,1,112,133,1,119,134,1,120,
  132,1,127,130,1,126,122,1,122,118,1,118,114,1,120,109,1,119,108,1,110,106,1,109,109,1,107,113,1,108,
  115,1,107,117,1,104,117,1,101,119,1,101,120,1,99,123,1,98,127,1,98,255,255,255,158,0,46,157,0,47,
  157,0,51,154,0,55,151,0,54,145,0,57,137,0,58,134,0,56,130,0,57,126,0,55,124,0,60,121,0,63,
  117,0,61,115,0,55,117,0,50,120,0,50,120,0,47,122,0,46,132,0,47,134,0,46,135,0,42,141,0,40,
  142,0,37,153,0,38,153,0,39,158,0,42,159,0,43,158,0,46,255,255,255,92,0,141,91,0,137,98,0,132,
  102,0,132,103,0,134,109,0,130,113,0,134,117,0,135,120,0,141,122,0,142,123,0,143,119,0,147,111,0,147,
  108,0,145,103,0,147,99,0,149,97,0,155,95,0,157,93,0,154,88,0,155,88,0,149,92,0,142,92,0,141,
  255,255,255,61,0,55,67,0,55,67,0,56,71,0,56,74,0,55,80,0,56,81,0,54,82,0,54,80,0,53,
  79,0,53,78,0,50,84,0,52,87,0,50,91,0,51,97,0,49,100,0,50,100,0,51,98,0,53,97,0,56,
  98,0,58,95,0,62,95,0,64,97,0,69,92,0,70,89,0,69,85,0,76,85,0,79,82,0,80,79,0,80,
  77,0,78,74,0,78,72,0,77,72,0,74,69,0,74,63,0,70,62,0,67,59,0,62,60,0,60,59,0,58,
  61,0,55,255,255,255,33,0,51,27,0,54,25,0,57,19,0,61,20,0,62,16,0,65,15,0,65,16,0,64,
  17,0,60,16,0,58,24,0,52,27,0,52,30,0,50,29,0,46,32,0,46,33,0,51,255,255,255,26,0,80,
  17,0,82,14,0,83,13,0,82,15,0,77,14,0,72,15,0,68,16,0,67,18,0,66,20,0,64,20,0,61,
  23,0,61,24,0,59,28,0,55,34,0,56,36,0,54,40,0,53,41,0,56,47,0,58,47,0,59,43,0,62,
  45,0,63,44,0,71,40,0,74,34,0,73,30,0,75,27,0,75,26,0,80,255,255,255,12,0,62,11,0,63,
  6,0,64,4,0,63,6,0,61,9,0,60,11,0,60,10,0,62,12,0,62,255,255,255,159,0,44,164,0,41,
  165,0,39,170,0,37,171,0,35,178,0,39,188,0,35,188,0,36,187,0,39,188,0,40,192,0,42,194,0,44,
  193,0,46,194,0,50,195,0,55,194,0,58,191,0,59,178,0,55,177,0,56,177,0,57,175,0,57,168,0,50,
  162,0,47,158,0,46,159,0,44,255,255,255,202,0,29,211,0,32,212,0,30,214,0,35,216,0,35,215,0,43,
  217,0,47,224,0,49,225,0,51,222,0,60,219,0,61,218,0,65,216,0,66,213,0,65,210,0,67,202,0,67,
  193,0,70,194,0,65,191,0,59,194,0,58,195,0,55,193,0,47,194,0,44,192,0,42,198,0,40,198,0,39,
  197,0,38,197,0,36,201,0,29,202,0,29,255,255,255,72,0,122,74,0,122,75,0,118,87,0,119,88,0,117,
  92,0,117,93,0,116,93,0,113,96,0,112,99,0,113,102,0,120,94,0,126,94,0,129,97,0,130,98,0,132,
  91,0,137,92,0,142,89,0,148,86,0,156,82,0,155,80,0,151,76,0,148,75,0,147,73,0,144,71,0,143,
  69,0,139,70,0,137,73,0,137,77,0,134,77,0,132,75,0,132,74,0,130,74,0,125,72,0,122,255,255,255,
  100,1,104,102,1,106,103,1,111,99,1,113,99,1,122,97,1,127,95,1,129,95,1,132,84,1,133,82,1,135,
  80,1,135,74,1,139,71,1,143,69,1,138,68,1,131,63,1,129,59,1,126,53,1,124,54,1,123,54,1,120,
  54,1,119,51,1,119,52,1,117,51,1,115,65,1,114,69,1,110,70,1,111,81,1,111,84,1,107,91,1,108,
  100,1,104,255,255,255,123,0,35,129,0,35,132,0,33,137,0,36,142,0,37,141,0,40,135,0,42,134,0,46,
  132,0,47,124,0,46,122,0,46,121,0,40,123,0,37,123,0,35,255,255,255,30,0,10,32,0,18,29,0,27,
  30,0,33,27,0,40,29,0,48,23,0,49,13,0,49,12,0,46,14,0,45,16,0,41,18,0,40,19,0,39,
  19,0,38,20,0,37,19,0,36,19,0,31,21,0,30,23,0,28,25,0,28,26,0,26,25,0,20,24,0,21,
  22,0,19,22,0,18,19,0,17,19,0,16,20,0,14,23,0,14,24,0,11,25,0,10,30,0,10,255,255,255,
  62,1,102,67,1,101,68,1,99,69,1,94,79,1,89,80,1,91,77,1,96,80,1,102,79,1,104,78,1,104,
  76,1,107,78,1,111,70,1,111,69,1,110,65,1,114,48,1,116,46,1,115,44,1,112,42,1,113,37,1,111,
  35,1,110,34,1,108,37,1,103,40,1,103,39,1,97,40,1,95,43,1,95,44,1,96,43,1,99,44,1,100,
  50,1,99,59,1,103,62,1,102,255,255,255,43,1,68,43,1,65,47,1,65,57,1,70,61,1,70,66,1,69,
  68,1,66,72,1,66,74,1,65,78,1,66,77,1,69,82,1,69,84,1,74,87,1,76,85,1,81,75,1,79,
  71,1,81,68,1,79,64,1,81,56,1,81,49,1,83,45,1,86,45,1,89,43,1,89,42,1,91,43,1,95,
  42,1,95,39,1,93,34,1,92,35,1,90,34,1,84,36,1,83,34,1,80,35,1,76,38,1,72,35,1,72,
  35,1,68,43,1,68,255,255,255,126,1,82,121,1,84,120,1,87,117,1,89,113,1,91,109,1,90,104,1,85,
  98,1,85,96,1,83,93,1,82,90,1,79,87,1,81,85,1,81,87,1,76,84,1,74,82,1,69,77,1,69,
  78,1,66,82,1,66,88,1,63,89,1,61,84,1,59,82,1,51,89,1,49,90,1,47,92,1,46,97,1,43,
  98,1,44,102,1,45,101,1,49,103,1,51,109,1,48,112,1,50,115,1,44,115,1,41,117,1,40,123,1,40,
  123,1,42,128,1,49,128,1,54,120,1,58,120,1,60,122,1,62,124,1,63,127,1,65,129,1,68,126,1,70,
  122,1,71,124,1,73,127,1,74,126,1,82,255,255,255,118,0,62,121,0,63,123,0,66,126,0,66,128,0,66,
  130,0,65,133,0,65,134,0,66,141,0,66,141,0,69,144,0,72,143,0,75,146,0,82,146,0,86,148,0,88,
  146,0,89,144,0,91,143,0,93,141,0,93,134,0,93,130,0,88,123,0,92,121,0,90,117,0,93,114,0,92,
  109,0,85,108,0,81,105,0,77,107,0,74,107,0,71,109,0,69,113,0,68,114,0,64,116,0,62,118,0,62,
  255,255,255,27,1,159,15,1,164,10,1,160,9,1,160,1,1,153,0,1,156,252,0,159,247,0,155,252,0,148,
  1,1,144,2,1,144,3,1,147,4,1,147,8,1,145,16,1,143,17,1,142,18,1,139,23,1,139,25,1,140,
  27,1,141,26,1,141,23,1,145,23,1,148,22,1,148,23,1,152,26,1,153,27,1,159,255,255,255,29,1,39,
  36,1,40,52,1,36,51,1,41,52,1,44,49,1,45,47,1,47,45,1,53,50,1,56,50,1,57,47,1,59,
  47,1,65,43,1,65,39,1,63,36,1,64,31,1,60,30,1,52,27,1,49,27,1,42,29,1,39,255,255,255,
  67,1,51,68,1,59,67,1,63,68,1,66,66,1,69,63,1,70,57,1,70,47,1,65,47,1,59,50,1,57,
  50,1,56,45,1,53,47,1,47,49,1,45,53,1,45,54,1,44,56,1,48,63,1,50,65,1,48,67,1,51,
  255,255,255,150,1,147,147,1,145,148,1,141,147,1,137,148,1,133,155,1,132,160,1,132,162,1,128,164,1,128,
  169,1,129,171,1,131,171,1,132,174,1,132,175,1,134,174,1,136,175,1,137,174,1,142,178,1,144,180,1,146,
  178,1,148,179,1,150,175,1,149,169,1,153,168,1,155,167,1,155,166,1,152,166,1,150,167,1,149,166,1,146,
  161,1,145,159,1,148,157,1,148,156,1,147,150,1,147,255,255,255,252,0,159,249,0,169,250,0,172,250,0,174,
  252,0,174,252,0,177,248,0,177,247,0,177,245,0,177,245,0,183,244,0,183,243,0,184,241,0,185,240,0,188,
  237,0,187,236,0,185,235,0,186,236,0,183,232,0,174,238,0,168,241,0,166,242,0,164,241,0,160,240,0,158,
  237,0,156,235,0,158,235,0,156,237,0,154,242,0,154,245,0,155,247,0,155,252,0,159,255,255,255,180,1,77,
  175,1,74,172,1,76,172,1,77,167,1,78,159,1,77,152,1,72,147,1,73,146,1,68,147,1,66,151,1,65,
  154,1,64,162,1,67,164,1,66,169,1,66,173,1,69,175,1,72,177,1,73,180,1,77,255,255,255,130,0,113,
  130,0,115,138,0,122,138,0,123,134,0,125,134,0,131,133,0,134,132,0,136,132,0,139,132,0,142,125,0,144,
  123,0,143,120,0,141,117,0,135,115,0,134,113,0,134,109,0,130,103,0,134,102,0,132,105,0,131,107,0,125,
  114,0,119,119,0,117,126,0,110,130,0,113,255,255,255,61,0,22,77,0,30,81,0,31,80,0,33,81,0,34,
  80,0,36,79,0,38,77,0,38,75,0,39,71,0,39,69,0,35,69,0,38,66,0,37,60,0,35,60,0,32,
  61,0,27,60,0,23,61,0,22,255,255,255,85,0,41,80,0,38,79,0,37,80,0,36,81,0,33,83,0,31,
  99,0,33,98,0,37,94,0,39,94,0,40,89,0,38,85,0,41,255,255,255,40,0,128,39,0,125,37,0,125,
  33,0,123,31,0,124,28,0,119,26,0,119,25,0,122,23,0,120,21,0,119,20,0,117,19,0,118,17,0,117,
  18,0,116,18,0,114,20,0,116,20,0,115,22,0,114,21,0,113,22,0,113,23,0,112,21,0,111,20,0,112,
  19,0,107,21,0,105,23,0,106,26,0,110,26,0,111,25,0,112,25,0,113,26,0,116,27,0,113,29,0,114,
  32,0,114,34,0,113,36,0,113,38,0,112,32,0,112,30,0,109,31,0,110,30,0,109,30,0,108,28,0,106,
  28,0,104,30,0,103,32,0,104,32,0,103,32,0,101,33,0,102,33,0,101,35,0,99,35,0,98,31,0,99,
  29,0,97,29,0,95,31,0,94,29,0,91,40,0,82,43,0,84,46,0,93,45,0,96,41,0,98,39,0,103,
  41,0,107,42,0,108,47,0,109,48,0,111,51,0,113,53,0,115,54,0,115,55,0,113,59,0,114,60,0,116,
  64,0,116,67,0,117,69,0,122,62,0,125,58,0,125,53,0,126,46,0,126,43,0,128,40,0,128,255,255,255,
  248,0,116,252,0,112,253,0,108,1,1,107,5,1,108,10,1,108,9,1,110,9,1,112,14,1,112,20,1,115,
  21,1,117,20,1,122,16,1,130,13,1,134,14,1,137,18,1,139,17,1,142,11,1,144,7,1,145,4,1,147,
  3,1,147,2,1,144,1,1,144,253,0,146,250,0,143,244,0,144,243,0,143,242,0,139,243,0,137,243,0,135,
  245,0,133,245,0,126,246,0,119,248,0,116,255,255,255,159,0,44,158,0,42,153,0,39,153,0,38,150,0,37,
  151,0,31,153,0,28,158,0,28,161,0,25,162,0,23,165,0,21,166,0,22,169,0,21,171,0,22,172,0,26,
  170,0,27,167,0,30,168,0,33,171,0,35,170,0,37,165,0,39,164,0,41,159,0,44,255,255,255,184,0,135,
  187,0,136,187,0,140,193,0,146,195,0,150,186,0,153,178,0,155,174,0,157,173,0,160,172,0,159,169,0,160,
  170,0,164,172,0,165,174,0,167,174,0,168,172,0,167,170,0,170,161,0,171,159,0,169,157,0,164,163,0,158,
  163,0,156,160,0,155,161,0,152,170,0,141,181,0,138,184,0,135,255,255,255,149,1,35,149,1,37,153,1,40,
  155,1,45,155,1,49,154,1,52,151,1,53,153,1,55,152,1,57,155,1,62,154,1,63,154,1,64,147,1,66,
  146,1,68,140,1,67,133,1,69,129,1,68,127,1,65,124,1,63,122,1,62,120,1,60,120,1,58,128,1,54,
  128,1,49,134,1,49,135,1,41,149,1,35,255,255,255,165,0,13,177,0,8,197,0,10,195,0,16,204,0,17,
  205,0,19,202,0,23,202,0,29,201,0,29,198,0,33,196,0,37,197,0,38,198,0,39,198,0,40,191,0,42,
  188,0,40,187,0,39,188,0,36,188,0,35,178,0,39,168,0,33,167,0,29,170,0,27,172,0,26,171,0,22,
  169,0,21,166,0,22,165,0,21,165,0,19,166,0,18,165,0,13,255,255,255,219,0,130,219,0,127,220,0,126,
  219,0,120,215,0,120,212,0,114,216,0,109,216,0,105,213,0,100,215,0,95,220,0,96,231,0,89,233,0,86,
  239,0,90,247,0,90,249,0,91,255,0,91,1,1,92,2,1,95,254,0,108,252,0,112,248,0,116,245,0,111,
  240,0,114,236,0,121,228,0,126,229,0,132,227,0,132,219,0,130,255,255,255,15,1,164,14,1,165,9,1,164,
  5,1,165,3,1,161,252,0,159,0,1,156,1,1,153,9,1,160,10,1,160,15,1,164,255,255,255,181,0,88,
  175,0,75,178,0,67,182,0,66,183,0,57,191,0,59,192,0,63,194,0,65,193,0,68,193,0,72,190,0,75,
  187,0,81,184,0,84,181,0,88,255,255,255,39,0,6,46,0,12,49,0,10,52,0,10,52,0,9,57,0,10,
  57,0,12,56,0,12,56,0,14,58,0,18,59,0,20,61,0,22,60,0,24,47,0,26,44,0,30,43,0,30,
  39,0,27,30,0,28,29,0,27,32,0,18,30,0,9,32,0,9,35,0,6,38,0,7,39,0,6,255,255,255,
  190,0,96,190,0,95,187,0,94,182,0,90,181,0,88,184,0,84,187,0,81,190,0,75,193,0,72,198,0,75,
  201,0,76,205,0,81,208,0,83,208,0,84,206,0,84,205,0,85,206,0,90,207,0,93,201,0,97,201,0,100,
  200,0,100,197,0,98,194,0,99,193,0,97,190,0,96,255,255,255,99,0,33,105,0,34,108,0,32,111,0,33,
  110,0,35,111,0,37,112,0,37,113,0,38,112,0,40,108,0,40,109,0,40,107,0,42,107,0,46,104,0,49,
  101,0,50,97,0,49,91,0,51,88,0,51,89,0,47,90,0,46,91,0,47,100,0,46,100,0,45,99,0,45,
  96,0,45,94,0,44,87,0,45,86,0,43,85,0,43,86,0,43,85,0,41,89,0,38,94,0,40,94,0,39,
  98,0,37,99,0,33,255,255,255,172,0,90,176,0,93,178,0,95,177,0,102,180,0,106,178,0,110,175,0,117,
  175,0,119,177,0,124,180,0,127,195,0,125,196,0,128,199,0,129,202,0,133,201,0,140,203,0,144,203,0,145,
  195,0,150,193,0,146,187,0,140,187,0,136,186,0,135,184,0,135,181,0,138,179,0,139,170,0,141,161,0,152,
  160,0,155,163,0,156,163,0,157,157,0,164,157,0,160,153,0,158,154,0,155,147,0,149,143,0,145,134,0,144,
  132,0,142,132,0,139,132,0,136,133,0,134,134,0,131,134,0,125,138,0,123,138,0,122,130,0,115,130,0,113,
  134,0,110,138,0,106,138,0,102,140,0,98,140,0,97,139,0,96,140,0,93,143,0,93,144,0,91,149,0,95,
  153,0,94,157,0,96,160,0,94,162,0,95,166,0,91,169,0,93,170,0,90,172,0,90,255,255,255,94,0,70,
  94,0,73,95,0,75,100,0,78,105,0,77,108,0,81,109,0,85,112,0,90,110,0,92,107,0,94,104,0,102,
  99,0,105,99,0,102,98,0,100,95,0,99,92,0,100,91,0,103,85,0,104,81,0,103,80,0,104,79,0,99,
  79,0,97,77,0,94,72,0,93,71,0,91,71,0,89,75,0,88,78,0,79,82,0,80,85,0,79,88,0,70,
  89,0,69,92,0,70,94,0,70,255,255,255,29,1,94,34,1,92,40,1,94,42,1,95,39,1,96,40,1,103,
  37,1,103,34,1,108,34,1,109,42,1,113,44,1,112,48,1,115,51,1,115,52,1,117,51,1,119,49,1,121,
  44,1,122,39,1,121,40,1,119,36,1,119,31,1,124,30,1,127,29,1,128,16,1,130,21,1,117,20,1,115,
  14,1,112,9,1,112,9,1,110,10,1,108,17,1,102,16,1,96,19,1,96,25,1,94,29,1,94,255,255,255,
  71,0,91,73,0,93,77,0,94,79,0,97,80,0,102,80,0,104,76,0,108,77,0,112,75,0,116,77,0,118,
  75,0,118,74,0,122,69,0,122,67,0,117,63,0,115,60,0,116,59,0,114,56,0,113,55,0,113,54,0,115,
  53,0,115,52,0,113,48,0,111,47,0,109,42,0,108,39,0,104,41,0,98,46,0,95,43,0,85,45,0,84,
  49,0,86,54,0,86,54,0,87,53,0,89,56,0,89,60,0,95,64,0,93,69,0,91,71,0,91,255,255,255,
  114,1,150,105,1,152,98,1,152,91,1,151,87,1,151,77,1,156,74,1,152,74,1,149,71,1,147,71,1,143,
  74,1,139,78,1,137,80,1,135,82,1,135,84,1,133,96,1,132,100,1,138,102,1,139,105,1,138,112,1,133,
  114,1,140,114,1,142,109,1,145,109,1,146,114,1,148,114,1,150,255,255,255,213,0,162,208,0,159,204,0,161,
  194,0,171,194,0,174,192,0,174,191,0,177,190,0,175,189,0,174,185,0,179,184,0,178,182,0,180,180,0,179,
  173,0,179,171,0,181,168,0,180,165,0,182,160,0,181,161,0,175,161,0,171,170,0,170,172,0,167,174,0,168,
  174,0,166,170,0,164,169,0,160,172,0,159,173,0,160,174,0,157,178,0,155,189,0,153,200,0,147,203,0,144,
  208,0,143,210,0,143,212,0,147,213,0,152,216,0,153,216,0,160,213,0,162,255,255,255,85,0,175,81,0,172,
  82,0,171,81,0,169,82,0,167,79,0,167,80,0,165,81,0,165,81,0,164,78,0,161,76,0,163,76,0,165,
  77,0,164,75,0,166,75,0,165,73,0,163,70,0,163,70,0,160,67,0,160,67,0,158,65,0,158,66,0,159,
  65,0,160,64,0,160,63,0,160,64,0,159,63,0,158,62,0,160,63,0,162,62,0,162,59,0,166,56,0,167,
  55,0,166,57,0,166,58,0,165,57,0,165,57,0,163,56,0,163,59,0,162,58,0,162,59,0,161,59,0,160,
  55,0,162,50,0,161,49,0,164,46,0,163,45,0,164,42,0,163,43,0,163,44,0,161,46,0,161,48,0,160,
  51,0,161,54,0,160,57,0,161,58,0,160,57,0,158,58,0,158,57,0,156,60,0,157,61,0,154,62,0,155,
  64,0,153,59,0,154,56,0,153,51,0,154,47,0,154,47,0,155,44,0,153,42,0,154,42,0,153,41,0,154,
  41,0,155,40,0,155,39,0,152,40,0,151,42,0,150,45,0,151,47,0,150,46,0,149,48,0,148,48,0,146,
  46,0,146,45,0,148,45,0,146,44,0,147,45,0,144,44,0,145,43,0,145,44,0,143,43,0,142,45,0,138,
  46,0,138,51,0,140,57,0,141,60,0,141,63,0,137,64,0,138,67,0,140,70,0,140,71,0,143,73,0,144,
  75,0,147,76,0,148,80,0,151,82,0,155,85,0,157,88,0,152,88,0,155,93,0,154,95,0,157,92,0,162,
  92,0,166,90,0,168,90,0,169,87,0,170,85,0,175,255,255,255,113,1,91,117,1,89,120,1,87,121,1,84,
  126,1,82,131,1,89,130,1,96,127,1,98,123,1,98,119,1,99,119,1,101,117,1,101,117,1,104,116,1,105,
  113,1,108,109,1,107,103,1,109,102,1,106,100,1,104,97,1,99,100,1,94,98,1,87,98,1,85,104,1,85,
  109,1,90,113,1,91,255,255,255,210,0,115,207,0,113,204,0,114,202,0,113,200,0,111,200,0,107,198,0,107,
  196,0,105,198,0,102,197,0,98,200,0,100,201,0,100,201,0,97,207,0,93,205,0,86,206,0,84,209,0,85,
  212,0,89,214,0,91,215,0,95,213,0,100,216,0,105,216,0,109,212,0,114,210,0,115,255,255,255,203,0,144,
  201,0,140,202,0,133,199,0,129,196,0,128,195,0,125,203,0,114,207,0,113,210,0,115,212,0,114,215,0,120,
  219,0,120,220,0,126,219,0,127,219,0,130,216,0,133,211,0,133,210,0,134,211,0,138,210,0,143,208,0,143,
  203,0,144,255,255,255,7,1,34,10,1,34,15,1,37,17,1,36,19,1,34,21,1,34,21,1,36,24,1,38,
  29,1,39,27,1,42,28,1,46,27,1,49,30,1,52,26,1,53,26,1,55,24,1,55,21,1,57,19,1,56,
  17,1,50,14,1,50,8,1,47,4,1,47,253,0,44,253,0,42,0,1,41,3,1,38,7,1,34,255,255,255,
  243,0,135,243,0,137,242,0,139,244,0,144,249,0,143,253,0,146,250,0,151,247,0,155,245,0,155,242,0,154,
  238,0,154,239,0,149,236,0,148,236,0,143,239,0,135,243,0,135,255,255,255,79,1,38,82,1,36,84,1,37,
  90,1,32,92,1,32,96,1,30,98,1,29,99,1,32,102,1,36,97,1,43,92,1,46,90,1,47,89,1,49,
  82,1,51,82,1,47,79,1,38,255,255,255,111,0,33,118,0,35,123,0,35,123,0,37,121,0,40,122,0,45,
  120,0,47,120,0,50,117,0,50,115,0,54,116,0,56,116,0,57,113,0,57,112,0,56,103,0,56,100,0,50,
  106,0,48,107,0,42,109,0,40,108,0,40,112,0,40,112,0,37,111,0,37,110,0,35,111,0,33,255,255,255,
  226,0,19,228,0,19,236,0,16,235,0,19,236,0,17,240,0,20,240,0,24,246,0,30,249,0,30,251,0,27,
  0,1,28,3,1,29,4,1,33,7,1,34,6,1,35,3,1,38,255,0,41,253,0,42,250,0,40,247,0,42,
  242,0,38,240,0,41,238,0,42,230,0,41,225,0,37,214,0,35,212,0,30,217,0,26,219,0,29,221,0,30,
  226,0,30,225,0,23,226,0,19,255,255,255,59,1,163,53,1,164,49,1,163,42,1,163,37,1,158,31,1,157,
  27,1,159,26,1,153,23,1,152,23,1,145,26,1,141,28,1,141,30,1,142,32,1,140,38,1,139,41,1,136,
  46,1,135,44,1,134,47,1,133,46,1,133,48,1,132,48,1,131,46,1,131,48,1,130,48,1,128,50,1,127,
  50,1,125,53,1,124,58,1,125,64,1,130,65,1,130,66,1,130,68,1,131,69,1,138,71,1,143,71,1,147,
  74,1,149,74,1,152,77,1,156,66,1,162,59,1,163,255,255,255,118,1,118,131,1,127,133,1,126,133,1,122,
  134,1,120,139,1,121,139,1,129,139,1,135,138,1,136,125,1,134,122,1,134,120,1,135,115,1,135,112,1,133,
  110,1,131,106,1,129,103,1,127,103,1,125,104,1,123,106,1,123,109,1,119,114,1,120,118,1,118,255,255,255,
  197,0,10,209,0,10,212,0,9,213,0,6,215,0,6,217,0,8,219,0,8,217,0,9,217,0,11,219,0,16,
  226,0,19,225,0,23,226,0,28,225,0,30,221,0,30,219,0,29,217,0,26,213,0,28,211,0,32,207,0,30,
  203,0,30,202,0,23,205,0,19,204,0,17,195,0,16,197,0,10,255,255,255,137,1,145,134,1,143,133,1,144,
  129,1,150,125,1,151,124,1,151,124,1,147,123,1,146,121,1,146,121,1,145,118,1,148,114,1,150,114,1,148,
  109,1,146,109,1,145,114,1,142,114,1,140,112,1,133,115,1,135,120,1,135,122,1,134,125,1,134,138,1,136,
  139,1,133,141,1,132,148,1,133,147,1,137,148,1,141,147,1,145,141,1,143,137,1,145,255,255,255,26,1,55,
  26,1,53,30,1,52,32,1,61,36,1,64,39,1,63,41,1,64,43,1,65,43,1,67,43,1,68,35,1,68,
  35,1,72,38,1,72,35,1,76,34,1,80,36,1,83,34,1,84,35,1,90,34,1,92,29,1,94,25,1,94,
  21,1,96,16,1,96,16,1,97,17,1,101,15,1,104,10,1,108,5,1,108,1,1,107,254,0,108,2,1,95,
  1,1,92,253,0,91,249,0,91,247,0,90,239,0,90,233,0,86,241,0,77,242,0,74,239,0,69,251,0,67,
  254,0,61,11,1,59,15,1,58,18,1,53,21,1,57,24,1,55,26,1,55,255,255,255,60,0,35,57,0,37,
  55,0,39,50,0,37,46,0,38,40,0,46,38,0,49,35,0,49,33,0,51,32,0,46,29,0,46,28,0,42,
  28,0,38,30,0,33,30,0,28,39,0,27,43,0,30,46,0,29,47,0,26,60,0,23,61,0,27,60,0,32,
  60,0,35,255,255,255,253,0,42,253,0,43,2,1,46,8,1,47,14,1,50,17,1,50,18,1,53,15,1,58,
  11,1,59,254,0,61,252,0,66,248,0,68,239,0,69,237,0,64,231,0,64,229,0,64,226,0,61,227,0,59,
  231,0,57,233,0,52,237,0,53,240,0,54,241,0,53,247,0,48,248,0,45,246,0,42,250,0,40,253,0,42,
  255,255,255,52,1,36,55,1,36,58,1,35,63,1,38,65,1,37,68,1,39,71,1,38,74,1,40,78,1,39,
  79,1,38,80,1,40,82,1,47,82,1,51,75,1,52,72,1,51,69,1,49,67,1,51,65,1,48,63,1,50,
  56,1,48,55,1,44,54,1,44,52,1,45,51,1,43,52,1,36,255,255,255,75,1,79,84,1,80,82,1,82,
  80,1,81,79,1,83,76,1,84,75,1,85,72,1,86,72,1,92,68,1,94,68,1,98,67,1,101,61,1,102,
  59,1,103,50,1,99,44,1,100,43,1,99,44,1,96,42,1,91,43,1,89,45,1,89,45,1,86,52,1,82,
  56,1,81,61,1,82,66,1,81,68,1,79,71,1,81,75,1,79,255,255,255,95,0,99,98,0,100,99,0,102,
  99,0,105,96,0,112,93,0,113,93,0,116,92,0,117,88,0,117,87,0,119,84,0,119,82,0,118,80,0,119,
  79,0,118,75,0,116,77,0,112,76,0,108,81,0,103,85,0,104,91,0,103,92,0,100,95,0,99,255,255,255,
  163,1,86,163,1,90,166,1,92,165,1,97,166,1,100,168,1,101,167,1,106,168,1,107,168,1,114,171,1,114,
  172,1,115,167,1,125,166,1,128,162,1,128,160,1,132,155,1,132,145,1,133,141,1,132,139,1,133,138,1,131,
  140,1,125,139,1,121,133,1,119,132,1,113,132,1,112,136,1,109,139,1,104,142,1,102,143,1,100,138,1,95,
  138,1,93,141,1,91,141,1,88,140,1,88,140,1,87,143,1,86,144,1,84,152,1,87,155,1,86,159,1,87,
  163,1,86,255,255,255,79,0,53,74,0,52,74,0,51,79,0,48,85,0,48,88,0,46,89,0,47,88,0,51,
  87,0,50,84,0,52,78,0,50,79,0,53,255,255,255,226,0,61,229,0,64,237,0,64,238,0,65,238,0,67,
  242,0,74,241,0,77,237,0,80,231,0,89,220,0,96,215,0,95,214,0,91,212,0,89,209,0,85,205,0,81,
  201,0,76,198,0,75,196,0,73,194,0,72,193,0,70,202,0,67,206,0,67,210,0,67,213,0,65,216,0,66,
  218,0,64,219,0,61,222,0,60,223,0,61,226,0,61,255,255,255,132,0,33,133,0,32,133,0,29,144,0,23,
  150,0,20,152,0,22,154,0,26,153,0,28,151,0,31,150,0,37,137,0,36,132,0,33,255,255,255,
};
static const uint8_t TR_RING_PROV[TR_RINGS] PROGMEM = {0,1,2,3,4,5,6,7,8,9,10,11,11,12,13,14,15,16,17,18,19,20,21,21,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80};      // halkanın ait olduğu il
static const char* const TR_PROV_NAME[TR_PROVS] = {"ADANA", "ADIYAMAN", "AFYONKARAHISAR", "AGRI", "AKSARAY", "AMASYA", "ANKARA", "ANTALYA", "ARDAHAN", "ARTVIN", "AYDIN", "BALIKESIR", "BARTIN", "BATMAN", "BAYBURT", "BILECIK", "BINGOL", "BITLIS", "BOLU", "BURDUR", "BURSA", "CANAKKALE", "CANKIRI", "CORUM", "DENIZLI", "DIYARBAKIR", "DUZCE", "EDIRNE", "ELAZIG", "ERZINCAN", "ERZURUM", "ESKISEHIR", "GAZIANTEP", "GIRESUN", "GUMUSHANE", "HAKKARI", "HATAY", "IGDIR", "ISPARTA", "ISTANBUL", "IZMIR", "KAHRAMANMARAS", "KARABUK", "KARAMAN", "KARS", "KASTAMONU", "KAYSERI", "KILIS", "KIRIKKALE", "KIRKLARELI", "KIRSEHIR", "KOCAELI", "KONYA", "KUTAHYA", "MALATYA", "MANISA", "MARDIN", "MERSIN", "MUGLA", "MUS", "NEVSEHIR", "NIGDE", "ORDU", "OSMANIYE", "RIZE", "SAKARYA", "SAMSUN", "SANLIURFA", "SIIRT", "SINOP", "SIRNAK", "SIVAS", "TEKIRDAG", "TOKAT", "TRABZON", "TUNCELI", "USAK", "VAN", "YALOVA", "YOZGAT", "ZONGULDAK"};
static const uint16_t TR_PROV_X[TR_PROVS] PROGMEM = {228,295,116,405,189,233,157,118,391,366,50,49,158,358,332,104,342,381,137,103,79,28,180,206,83,333,129,22,309,309,364,130,272,297,310,422,243,421,122,73,31,257,161,174,400,185,234,261,186,47,197,96,165,89,289,60,348,186,59,369,207,208,272,243,348,113,237,298,381,213,386,271,45,248,321,316,86,413,82,218,141};       // il ortasının haritadaki yeri
static const uint8_t  TR_PROV_Y[TR_PROVS] PROGMEM = {152,131,108,81,110,48,75,169,30,32,136,73,18,122,58,64,94,110,50,142,62,67,47,48,133,120,39,31,105,78,64,79,151,47,56,142,171,72,128,34,111,130,33,156,53,25,107,161,70,13,88,42,125,87,110,103,144,168,158,95,99,131,42,146,37,46,29,143,126,19,143,79,37,54,42,90,111,108,50,74,29};

// ---------- MESH: Meshtastic ağına MQTT üzerinden bağlantı ----------
// Meshtastic düğümleri duydukları LoRa paketlerini bir MQTT sunucusuna aktarabilir. Bu mod
// yapılandırılan MQTT sunucusuna (varsayılan: TA Mesh topluluk sunucusu, veya mqtt.meshtastic.org)
// bağlanır; mesajları/düğümleri izler ve gönderir. İsteğe bağlı TLS (8883), anonim broker ve
// AES-128/256-CTR kanal PSK şifreleme/çözme desteklenir.
#define MESH_DEFAULT_HOST "mqtt.tamesh.org"
#define MESH_DEFAULT_ROOT "msh"
const uint16_t MESH_PORT = 1883;
#define MESH_DEFAULT_CHAN "TA_Mesh"
static uint8_t meshPosMode = 0;                         // konum paylaşma: 0 kapalı, 1 yaklaşık (~3 km), 2 tam
const uint32_t MESH_POS_EVERY_MS = 900000UL;            // konum en sık 15 dakikada bir gönderilir (ağın önerdiği aralık)
static char meshHost[40] = MESH_DEFAULT_HOST, meshUser[32] = "", meshPass[40] = "", meshRoot[24] = MESH_DEFAULT_ROOT, meshChan[14] = MESH_DEFAULT_CHAN, meshPsk[48] = "";
static uint16_t meshPort = MESH_PORT;
static bool     meshTls  = false;
enum { MESH_OFF = 0, MESH_WAIT_ACK, MESH_ONLINE };
static volatile int  meshState = MESH_OFF;
static volatile bool meshJob = false, meshBusy = false, meshReconnectWanted = false;
static WiFiClient       meshTcpClient;
static WiFiClientSecure meshTlsClient;
static bool             meshActiveTls = false;
static SemaphoreHandle_t meshClientMux = nullptr;

struct MeshClientLock {
  bool locked;
  explicit MeshClientLock(uint32_t timeoutMs = 200) : locked(false) {
    if (meshClientMux != nullptr) {
      const TickType_t ticks = (timeoutMs == 0xFFFFFFFFUL) ? portMAX_DELAY : pdMS_TO_TICKS(timeoutMs);
      locked = (xSemaphoreTakeRecursive(meshClientMux, ticks) == pdTRUE);
    }
  }
  ~MeshClientLock() {
    if (locked) xSemaphoreGiveRecursive(meshClientMux);
  }
  MeshClientLock(const MeshClientLock&) = delete;
  MeshClientLock& operator=(const MeshClientLock&) = delete;
};

static Client* meshNet() { return meshActiveTls ? (Client*)&meshTlsClient : (Client*)&meshTcpClient; }
static void meshStopLocked() { meshTcpClient.stop(); meshTlsClient.stop(); }
static void meshRequestReconnect();

static void meshPutStr(uint8_t* b, size_t& n, const char* s) {          // MQTT dizgisi: 2 bayt uzunluk + metin
  const size_t l = strlen(s);
  b[n++] = (uint8_t)(l >> 8);
  b[n++] = (uint8_t)(l & 255);
  memcpy(b + n, s, l);
  n += l;
}

// Arka plan görevinde: bağlanır ve MQTT CONNECT paketini yollar; cevabı ana döngü okur
static void meshConnect() {
  char host[40], user[32], pass[40];
  snprintf(host, sizeof(host), "%s", meshHost[0] ? meshHost : MESH_DEFAULT_HOST);
  snprintf(user, sizeof(user), "%s", meshUser);
  snprintf(pass, sizeof(pass), "%s", meshPass);
  const uint16_t port = meshPort ? meshPort : MESH_PORT;
  const bool useTls = meshTls;

  bool ok = false;
  {
    MeshClientLock guard(0xFFFFFFFFUL);
    if (guard.locked) {
      meshStopLocked();
      meshActiveTls = useTls;
      bool connected = false;
      if (WiFi.status() == WL_CONNECTED && !meshReconnectWanted) {
        if (useTls) {
          meshTlsClient.setInsecure();
          meshTlsClient.setTimeout(6);
          tlsPreferPsram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL) < 50000;
          connected = meshTlsClient.connect(host, port);
          tlsPreferPsram = false;
        } else {
          connected = meshTcpClient.connect(host, port, 6000);
        }
      }
      if (connected) {
        if (meshReconnectWanted) {
          meshStopLocked();                             // bağlantı sürerken ayar değişti: hemen yeni ayarla bağlan
        } else {
          uint8_t body[160], head[4];
          char id[20];
          size_t n = 0, h = 0;
          const bool hasUser = user[0] != '\0';
          const bool hasPass = hasUser && pass[0] != '\0';              // MQTT 3.1.1 §3.1.2.9: kullanıcı yoksa şifre bayrağı 0 olmalı
          snprintf(id, sizeof(id), "evb-%08lx", (unsigned long)(micros() * 2654435761UL));
          meshPutStr(body, n, "MQTT");
          body[n++] = 4;                                                // MQTT 3.1.1
          body[n++] = (uint8_t)(0x02 | (hasUser ? 0x80 : 0) | (hasPass ? 0x40 : 0));
          body[n++] = 0;
          body[n++] = 60;                                               // canlı tutma: 60 sn
          meshPutStr(body, n, id);
          if (hasUser) meshPutStr(body, n, user);
          if (hasPass) meshPutStr(body, n, pass);
          head[h++] = 0x10;
          size_t rem = n;
          do { uint8_t d = rem & 127; rem >>= 7; if (rem) d |= 128; head[h++] = d; } while (rem);
          Client* mc = meshNet();
          if (mc != nullptr) {
            mc->write(head, h);
            mc->write(body, n);
            ok = true;
          }
        }
      }
    }
  }
  Serial.printf("Mesh MQTT %s:%u%s: %s\n", host, (unsigned)port, useTls ? " (TLS)" : "", ok ? "baglandi, giris yapiliyor" : "baglanamadi");
  meshState = (ok && !meshReconnectWanted) ? MESH_WAIT_ACK : MESH_OFF;
  meshReconnectWanted = false;
  meshBusy = false;
}

// ---------- Yayılım (PROPAGATION): güneş ve jeomanyetik göstergeler ----------
// Kaynak: NOAA Uzay Havası Tahmin Merkezi (SWPC), services.swpc.noaa.gov (kamuya açık veri).
// SWPC bu dosyaların biçimini Mart 2026'da değiştirdi (dizi-içinde-dizi yerine nesneler, tırnaksız
// sayılar); yeni anahtar adları duyuruda yazmadığı için çözücü iki biçimi de kabul eder ve
// alanları adlarının içinde geçen sözcükle bulur ("kp", "flux", "speed", "bz", "bt").
const uint32_t PROP_REFRESH_S = 30UL * 60UL;            // sayfa açıkken veri bu aralıkla yenilenir
const uint32_t PROP_MIN_GAP_S = 10UL * 60UL;
const int      PROP_KP_N = 24;                          // son 24 üç saatlik Kp değeri (3 gün)
static float    propSfi = NAN, propWind = NAN, propBz = NAN, propBt = NAN;
static float    propKp[PROP_KP_N];
static int      propKpCount = 0;
static char     propKpTime[20] = "";                    // son Kp değerinin zamanı (UTC)
static uint32_t propFetchedUnix = 0, propTriedUnix = 0;
static int      propHttp = 0, propGot = 0;              // son hata; kaç dosya okunabildi
static volatile bool propJob = false, propBusy = false, propReady = false;
// AURORA: NOAA SWPC'nin dakikalık Kp tahmini (planetary_k_index_1m.json, son birkaç saat)
static volatile bool auroraJob = false, auroraBusy = false, auroraReady = false;
static float    auroraKp = NAN, auroraPendKp = NAN;
static char     auroraTime[20] = "", auroraPendTime[20] = "";
static int      auroraHttp = 0, auroraPendHttp = 0;
static uint32_t auroraFetchedUnix = 0, auroraTriedUnix = 0;
static float    propPendSfi, propPendWind, propPendBz, propPendBt, propPendKp[PROP_KP_N];
static int      propPendKpCount, propPendHttp, propPendGot;
static char     propPendKpTime[20];
// GOES X-ışını (5.34): xray-flares-latest.json. Şimdiki sınıf (ör. "C5.0"), ölçümün anı, son patlamanın en yüksek sınıfı ve anı.
// propGot / propHttp'ye katılmaz: bu dosya gelmezse sayfanın geri kalanı etkilenmez.
static char     propXrNow[8] = "", propXrMax[8] = "", propPendXrNow[8] = "", propPendXrMax[8] = "";
static uint32_t propXrTagUnix = 0, propXrMaxUnix = 0, propPendXrTagUnix = 0, propPendXrMaxUnix = 0;
static volatile bool ctJob = false;                     // yarışma takvimi (63_yarismalar.ino)
static volatile bool qkJob = false;                     // deprem listesi (61_deprem.ino)
static volatile bool swJob = false;                     // Türkçe yayın çizelgesi (63_yarismalar.ino)
static volatile bool ntJob = false;                     // çevrim listesi (63_yarismalar.ino)
static volatile bool ionoJob = false;                   // iyonosonda (71_iyonosonda.ino)

static bool propNumber(JsonVariantConst v, double& out) {      // sayı ya da tırnak içinde sayı
  if (v.is<const char*>()) {
    const char* s = v.as<const char*>();
    char* end = nullptr;
    out = strtod(s, &end);
    return end != s;
  }
  if (v.is<double>() || v.is<long>()) { out = v.as<double>(); return true; }
  return false;
}

static bool propKeyHas(const char* key, const char* needle) {  // büyük-küçük harf ayırmadan "içinde geçiyor mu"
  const size_t n = strlen(needle);
  for (const char* p = key; *p; p++) if (!strncasecmp(p, needle, n)) return true;
  return false;
}

// Nesnede (ya da tek öğeli dizideki nesnede) adı needle içeren ilk alanın sayısal değeri
static bool propField(JsonVariantConst root, const char* needle, double& out) {
  JsonVariantConst v = root;
  if (v.is<JsonArrayConst>()) { JsonArrayConst a = v.as<JsonArrayConst>(); if (a.size() == 0) return false; v = a[a.size() - 1]; }
  if (!v.is<JsonObjectConst>()) return false;
  for (JsonPairConst kv : v.as<JsonObjectConst>()) if (propKeyHas(kv.key().c_str(), needle) && propNumber(kv.value(), out)) return true;
  return false;
}

// "2026-12-12T00:35:00Z" (ya da Z'siz) -> Unix saniyesi (UTC); çözülemezse 0
static uint32_t isoUtcToUnix(const char* s) {
  int y, mo, d, h, mi, se = 0;
  if (s == nullptr || sscanf(s, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &se) < 5) return 0;
  if (y < 2020 || y > 2099 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 60) return 0;
  return (uint32_t)(gpsDaysFromCivil(y, (unsigned)mo, (unsigned)d) * 86400LL + h * 3600 + mi * 60 + se);
}

// GOES X-ışını sınıfı ("M5.6") -> akı, W/m2 (A 1e-8, B 1e-7, C 1e-6, M 1e-5, X 1e-4); geçersizse 0
static float xrayFlux(const char* cls) {
  if (cls == nullptr || !cls[0]) return 0.0f;
  float base;
  switch (cls[0]) {
    case 'A': base = 1e-8f; break;
    case 'B': base = 1e-7f; break;
    case 'C': base = 1e-6f; break;
    case 'M': base = 1e-5f; break;
    case 'X': base = 1e-4f; break;
    default: return 0.0f;
  }
  const float n = (float)atof(cls + 1);
  return n > 0.0f && n < 1000.0f ? base * n : 0.0f;
}

// NOAA radyo kesintisi ölçeği: M1 R1, M5 R2, X1 R3, X10 R4, X20 R5 (altı 0)
static int xrayRScale(const char* cls) {
  if (xrayFlux(cls) <= 0.0f) return 0;
  const float n = (float)atof(cls + 1);                 // (sınıf harfi ve sayıdan: akı çarpımının yuvarlama hatasına bağlı kalmasın)
  if (cls[0] == 'X') return n >= 20.0f ? 5 : n >= 10.0f ? 4 : 3;
  if (cls[0] == 'M') return n >= 5.0f ? 2 : n >= 1.0f ? 1 : 0;
  return 0;
}

static bool propFetchDoc(const char* url, JsonDocument& doc, int& http) {
  size_t len = 0;
  const int code = satDownload(url, len);
  if (code != HTTP_CODE_OK) { http = code != 0 ? code : -1; return false; }
  if (deserializeJson(doc, (const char*)tileBuf, len)) { http = -2; return false; }
  return true;
}

// Arka plan görevinde: dakikalık Kp tahmininin sonuncusu ("estimated_kp", yoksa "kp_index")
static void auroraRun() {
  auroraPendKp = NAN;
  auroraPendTime[0] = 0;
  auroraPendHttp = 0;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { auroraPendHttp = -1; auroraReady = true; return; }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(65536);
#endif
  if (propFetchDoc("https://services.swpc.noaa.gov/json/planetary_k_index_1m.json", doc, auroraPendHttp)) {
    JsonArrayConst a = doc.as<JsonArrayConst>();
    for (int i = (int)a.size() - 1; i >= 0; i--) {             // en yeni geçerli kayıt
      JsonVariantConst e = a[i];
      double x = -1;
      if (!propNumber(e["estimated_kp"], x)) propNumber(e["kp_index"], x);
      if (x < 0.0 || x > 9.5) continue;
      auroraPendKp = (float)x;
      snprintf(auroraPendTime, sizeof(auroraPendTime), "%.16s", e["time_tag"] | "");
      break;
    }
    if (isnan(auroraPendKp)) auroraPendHttp = -2;
  }
  Serial.printf("Aurora: Kp %.2f (%s), hata %d\n", auroraPendKp, auroraPendTime, auroraPendHttp);
  auroraReady = true;
}

// Arka plan görevinde: dört küçük dosya
static void propRun() {
  propPendSfi = propPendWind = propPendBz = propPendBt = NAN;
  propPendKpCount = 0;
  propPendHttp = 0;
  propPendGot = 0;
  propPendKpTime[0] = 0;
  double x;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { propPendHttp = -1; propReady = true; return; }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(16384);
#endif
  if (propFetchDoc("https://services.swpc.noaa.gov/products/noaa-planetary-k-index.json", doc, propPendHttp)) {
    JsonArrayConst a = doc.as<JsonArrayConst>();
    int kpCol = -1, timeCol = 0;
    const size_t n = a.size();
    if (n > 0 && a[0].is<JsonArrayConst>()) {           // eski biçim: ilk satır sütun adları
      JsonArrayConst h = a[0].as<JsonArrayConst>();
      for (size_t i = 0; i < h.size(); i++) {
        const char* name = h[i] | "";
        if (kpCol < 0 && propKeyHas(name, "kp")) kpCol = (int)i;
        if (propKeyHas(name, "time")) timeCol = (int)i;
      }
    }
    const size_t first = n > (size_t)PROP_KP_N ? n - PROP_KP_N : 0;
    for (size_t i = first; i < n; i++) {
      bool ok = false;
      const char* tt = "";
      if (a[i].is<JsonArrayConst>()) {
        if (i == 0 || kpCol < 0) continue;
        ok = propNumber(a[i][kpCol], x);
        tt = a[i][timeCol] | "";
      } else if (a[i].is<JsonObjectConst>()) {
        for (JsonPairConst kv : a[i].as<JsonObjectConst>()) {
          const char* key = kv.key().c_str();
          if (propKeyHas(key, "time")) tt = kv.value() | "";
          else if (!ok && propKeyHas(key, "kp") && !propKeyHas(key, "a_") && propNumber(kv.value(), x)) ok = true;
        }
      }
      if (ok && x >= 0.0 && x <= 9.5 && propPendKpCount < PROP_KP_N) {
        propPendKp[propPendKpCount++] = (float)x;
        snprintf(propPendKpTime, sizeof(propPendKpTime), "%.16s", tt);
      }
    }
    if (propPendKpCount > 0) propPendGot++;
  }
  if (propFetchDoc("https://services.swpc.noaa.gov/products/summary/10cm-flux.json", doc, propPendHttp) && propField(doc.as<JsonVariantConst>(), "flux", x) && x > 40 && x < 500) { propPendSfi = (float)x; propPendGot++; }
  if (propFetchDoc("https://services.swpc.noaa.gov/products/summary/solar-wind-speed.json", doc, propPendHttp) && propField(doc.as<JsonVariantConst>(), "speed", x) && x > 100 && x < 3000) { propPendWind = (float)x; propPendGot++; }
  if (propFetchDoc("https://services.swpc.noaa.gov/products/summary/solar-wind-mag-field.json", doc, propPendHttp)) {
    if (propField(doc.as<JsonVariantConst>(), "bz", x) && fabs(x) < 200) { propPendBz = (float)x; propPendGot++; }
    if (propField(doc.as<JsonVariantConst>(), "bt", x) && fabs(x) < 200) propPendBt = (float)x;
  }
  // GOES X-ışını: şimdiki sınıf ve son patlama (küçük dosya; hata sayfanın geri kalanını etkilemez)
  propPendXrNow[0] = propPendXrMax[0] = 0;
  propPendXrTagUnix = propPendXrMaxUnix = 0;
  int xrHttp = 0;
  if (propFetchDoc("https://services.swpc.noaa.gov/json/goes/primary/xray-flares-latest.json", doc, xrHttp)) {
    JsonVariantConst v = doc.as<JsonVariantConst>();
    if (v.is<JsonArrayConst>()) { JsonArrayConst a = v.as<JsonArrayConst>(); if (a.size() > 0) v = a[a.size() - 1]; }
    const char* cur = v["current_class"] | "";
    const char* mx = v["max_class"] | "";
    if (xrayFlux(cur) > 0.0f) {
      snprintf(propPendXrNow, sizeof(propPendXrNow), "%.7s", cur);
      propPendXrTagUnix = isoUtcToUnix(v["time_tag"] | "");
      if (xrayFlux(mx) > 0.0f) { snprintf(propPendXrMax, sizeof(propPendXrMax), "%.7s", mx); propPendXrMaxUnix = isoUtcToUnix(v["max_time"] | ""); }
    }
  }
  Serial.printf("Yayilim verisi (NOAA SWPC): %d / 4 dosya okundu, son hata %d; X-isini %s (hata %d)\n", propPendGot, propPendHttp, propPendXrNow[0] ? propPendXrNow : "-", xrHttp);
  propReady = true;
}

// ---------- POTA / SOTA spotları: veri ----------
// Kaynaklar: api.pota.app/spot/activator (POTA) ve api2.sota.org.uk/api/spots/50/all (SOTA).
// Yalnızca POTA/SOTA sayfası açıkken, 3 dakikada bir (DATA SAVER ağında 10 dakikada bir) indirilir.
#define POTA_URL "https://api.pota.app/spot/activator"
#define SOTA_URL "https://api2.sota.org.uk/api/spots/50/all"
// SOTA verisi yalnızca SOTA yönetiminin izniyle açılır (izin gelene kadar 0: hiç bağlanılmaz).
#ifndef SOTA_API_ALLOWED
#define SOTA_API_ALLOWED 0
#endif
const int      POTA_MAX = 160;
const uint32_t POTA_REFRESH_S = 180, POTA_REFRESH_SAVER_S = 600, POTA_MIN_GAP_S = 60, POTA_RETRY_S = 20;
struct PotaSpot {
  uint32_t unix;
  uint64_t freqHz;
  float    lat, lon;
  uint16_t distKm;
  bool     qrt;                 // yorumda QRT geçiyor: aktivatör bırakmış
  bool     sota;                // true: SOTA zirve spotu, false: POTA park spotu
  char     act[12], ref[14], loc[8], mode[6], grid[8], spotter[12], name[44], comment[32];
};
static PotaSpot* potaSpots = nullptr;                   // PSRAM: gösterilen liste
static PotaSpot* potaPend = nullptr;                    // PSRAM: indirme görevinin yazdığı liste
static int      potaCount = 0, potaPendCount = 0, potaHttp = 0, potaPendHttp = 0;
static uint32_t potaFetchedUnix = 0, potaTriedUnix = 0;
static volatile bool potaJob = false, potaBusy = false, potaReady = false;
static volatile bool spotSotaMode = false, potaPendSota = false;

// Metni ekranda gösterilebilir ASCII'ye indirir (yazı tipinde başka harf yok)
static void potaText(const char* in, char* out, size_t cap) {
  size_t n = 0;
  for (const unsigned char* s = (const unsigned char*)in; *s && n + 1 < cap; s++) {
    if (*s >= 32 && *s < 127) { if (!(*s == ' ' && (n == 0 || out[n - 1] == ' '))) out[n++] = (char)*s; }
  }
  while (n > 0 && out[n - 1] == ' ') n--;
  out[n] = 0;
}

// Yorumda gerçek QRT (sözcük sınırı ile; "QRT in 15 min", "NOT QRT", "QRT at 1800", "QRT soon" düşürülmez)
static bool spotIsQrt(const char* comment) {
  if (!comment || !comment[0]) return false;
  char up[96];
  size_t n = 0;
  for (const char* p = comment; *p && n < sizeof(up) - 1; p++) up[n++] = (char)toupper((unsigned char)*p);
  up[n] = 0;
  const char* p = up;
  while ((p = strstr(p, "QRT")) != nullptr) {
    const bool leftOk  = (p == up) || !isalnum((unsigned char)p[-1]);
    const bool rightOk = !isalnum((unsigned char)p[3]);
    if (leftOk && rightOk) {
      const char* b = p;
      while (b > up && (b[-1] == ' ' || b[-1] == '-')) b--;
      bool negated = false;
      if (b - up >= 3 && !strncmp(b - 3, "NOT", 3) && (b - 3 == up || !isalnum((unsigned char)b[-4]))) negated = true;
      if (b - up >= 2 && !strncmp(b - 2, "NO", 2) && (b - 2 == up || !isalnum((unsigned char)b[-3]))) negated = true;
      if (b - up >= 6 && !strncmp(b - 6, "ALMOST", 6) && (b - 6 == up || !isalnum((unsigned char)b[-7]))) negated = true;
      const char* a = p + 3;
      while (*a == ' ' || *a == ':' || *a == '-') a++;
      if (!strncmp(a, "IN ", 3) || !strncmp(a, "AT ", 3) || !strncmp(a, "SOON", 4) || *a == '@') negated = true;
      if (isdigit((unsigned char)*a)) {                 // saat ("QRT 1800", "QRT 18:00Z") veya süre ("QRT 15 MIN") ise henüz bırakmadı; "QRT 2-FER" bırakmıştır
        int d = 0;
        const char* t = a;
        while (isdigit((unsigned char)*t) || *t == ':') { if (*t != ':') d++; t++; }
        while (*t == ' ') t++;
        if (d >= 3 || !strncmp(t, "MIN", 3)) negated = true;
      }
      if (!negated) return true;
    }
    p += 3;
  }
  return false;
}

// Arka plan görevinde: POTA veya SOTA listesini indirir, QRT'leri çözerken eler ve en yeni POTA_MAX kaydı tutar
static void potaRun() {
  potaPendCount = 0;
  potaPendHttp = 0;
  const bool isSota = SOTA_API_ALLOWED && spotSotaMode;
  potaPendSota = isSota;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr || potaPend == nullptr) { potaPendHttp = -1; potaReady = true; return; }
  const char* url = isSota ? SOTA_URL : POTA_URL;
  size_t len = 0;
  int code = satDownload(url, len);
  if (code < 0 && code != -1) {                         // başka bir ağ hatası (çoğu kez geçici): bir kez daha dene (-1'i satDownload zaten yeniden dener)
    Serial.printf("%s: baglanti hatasi %d (ic bellek %u, en buyuk blok %u, PSRAM bos %u), yeniden deneniyor\n", isSota ? "SOTA" : "POTA", code, (unsigned)ESP.getFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    vTaskDelay(pdMS_TO_TICKS(2000));
    code = satDownload(url, len);
  }
  if (code != HTTP_CODE_OK) {
    Serial.printf("%s: indirilemedi, hata %d (bos bellek %u, en buyuk blok %u)\n", isSota ? "SOTA" : "POTA", code, (unsigned)ESP.getFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    potaPendHttp = code != 0 ? code : -1;
    potaReady = true;
    return;
  }
  size_t i = 0;
  while (i < len) {
    while (i < len && tileBuf[i] != '{') i++;
    if (i >= len) break;
    size_t j = i + 1;
    bool inStr = false;
    while (j < len) {                                   // kapanan parantez: tırnak içindekiler sayılmaz
      const char ch = (char)tileBuf[j];
      if (inStr) { if (ch == '\\') j++; else if (ch == '"') inStr = false; }
      else if (ch == '"') inStr = true;
      else if (ch == '}') break;
      j++;
    }
    if (j >= len) break;
#if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc(&psramAllocator);
#else
    DynamicJsonDocument doc(2048);
#endif
    if (!deserializeJson(doc, (const char*)(tileBuf + i), j - i + 1)) {
      PotaSpot s;
      memset(&s, 0, sizeof(s));
      s.sota = isSota;
      bool valid = false;
      const char* rawComments = doc["comments"] | "";
      if (isSota) {
        potaText(doc["activatorCallsign"] | "", s.act, sizeof(s.act));
        const double mhz = doc["frequency"].is<const char*>() ? atof(doc["frequency"].as<const char*>()) : (doc["frequency"] | 0.0);
        const char* stype = doc["type"] | "";
        const bool isQrt = (!strcasecmp(stype, "QRT")) || spotIsQrt(rawComments);
        if (s.act[0] && mhz >= 0.1 && mhz <= 10500.0 && !isQrt) {
          s.freqHz = (uint64_t)llround(mhz * 1e6);
          s.unix = (uint32_t)satParseEpoch(doc["timeStamp"] | "");
          s.lat = doc["latitude"] | 0.0f;
          s.lon = doc["longitude"] | 0.0f;
          const char* assoc = doc["associationCode"] | "";
          const char* scode = doc["summitCode"] | "";
          char refRaw[20];
          if (assoc[0] && scode[0]) snprintf(refRaw, sizeof(refRaw), "%s/%s", assoc, scode);
          else                      snprintf(refRaw, sizeof(refRaw), "%s%s", assoc, scode);
          potaText(refRaw, s.ref, sizeof(s.ref));
          potaText(assoc, s.loc, sizeof(s.loc));
          potaText(doc["mode"] | "", s.mode, sizeof(s.mode));
          for (char* mp = s.mode; *mp; mp++) *mp = (char)toupper((unsigned char)*mp);
          potaText(doc["callsign"] | "", s.spotter, sizeof(s.spotter));
          potaText(doc["summitDetails"] | "", s.name, sizeof(s.name));
          potaText(rawComments, s.comment, sizeof(s.comment));
          if (!s.name[0]) snprintf(s.name, sizeof(s.name), "%s", s.ref);
          valid = true;
        }
      } else {
        potaText(doc["activator"] | "", s.act, sizeof(s.act));
        const double khz = doc["frequency"].is<const char*>() ? atof(doc["frequency"].as<const char*>()) : (doc["frequency"] | 0.0);
        if (s.act[0] && khz >= 100.0 && khz < 4000000.0 && doc["invalid"].isNull() && !spotIsQrt(rawComments)) {
          s.freqHz = (uint64_t)llround(khz * 1000.0);
          s.unix = (uint32_t)satParseEpoch(doc["spotTime"] | "");
          s.lat = doc["latitude"] | 0.0f;
          s.lon = doc["longitude"] | 0.0f;
          potaText(doc["reference"] | "", s.ref, sizeof(s.ref));
          potaText(doc["locationDesc"] | "", s.loc, sizeof(s.loc));
          { char* comma = strchr(s.loc, ','); if (comma) *comma = 0; }       // birden çok bölge: ilki
          potaText(doc["mode"] | "", s.mode, sizeof(s.mode));
          potaText(doc["grid6"] | "", s.grid, sizeof(s.grid));
          potaText(doc["spotter"] | "", s.spotter, sizeof(s.spotter));
          potaText(doc["name"] | "", s.name, sizeof(s.name));
          potaText(rawComments, s.comment, sizeof(s.comment));
          if (!s.name[0]) snprintf(s.name, sizeof(s.name), "%s", s.ref);
          valid = true;
        }
      }
      if (valid) {
        if (potaPendCount < POTA_MAX) {
          int k = potaPendCount++;                      // en yeni başta
          while (k > 0 && potaPend[k - 1].unix < s.unix) { potaPend[k] = potaPend[k - 1]; k--; }
          potaPend[k] = s;
        } else if (s.unix > potaPend[POTA_MAX - 1].unix) {
          int k = POTA_MAX - 1;                         // dolu: en eski spotu atıp yenisini yerleştir
          while (k > 0 && potaPend[k - 1].unix < s.unix) { potaPend[k] = potaPend[k - 1]; k--; }
          potaPend[k] = s;
        }
      }
    }
    i = j + 1;
  }
  Serial.printf("%s: %d spot okundu (%u bayt)\n", isSota ? "SOTA" : "POTA", potaPendCount, (unsigned)len);
  potaReady = true;
}

// ---------- VHF/UHF yayılım açılışları: veri (APRS-Agent, TA3HX'in izniyle) ----------
// APRS-Agent, APRS-IS'te bir igate'in bir istasyonu kendi geçmişine göre olağandışı uzaktan doğrudan
// duyduğu yolları "açılış" olarak yayınlar (Atom akışı, bölge karesine göre). Akış 30 dakikada bir
// okunur: yalnızca sayfa açıkken ya da açılış uyarısı açıksa. Ev konumunun karesi ve bir kare sınırına
// yakınsa komşu kare okunur (en çok iki istek).
#define OPEN_URL_FMT "https://map.aprsagent.com/feed/prop.atom?grid=%.2s"
const int      OPEN_EVT_MAX = 12, OPEN_NPATH = 4;
const uint32_t OPEN_REFRESH_S = 30UL * 60UL, OPEN_RETRY_S = 5UL * 60UL, OPEN_MANUAL_S = 120UL, OPEN_RECENT_S = 3UL * 3600UL;
struct OpenPath { char from[10], to[10]; uint16_t km; };
struct OpenEvt {
  uint32_t unix, id;
  uint16_t maxKm, distKm;       // en uzun yol; olayın karesinin ortası ile ev arası
  uint16_t bearing;             // evden karenin ortasına yön (derece)
  int8_t   prov;                // karenin ortasına 150 km'den yakın il (TR_PROV_NAME sırası), yoksa -1
  uint8_t  nPaths;
  char     sq[5], kind[16];     // ör. "KM55", "tropo/medium" (akıştaki otomatik yorumdan)
  OpenPath p[OPEN_NPATH];
};
static OpenEvt* openEvts = nullptr;                     // PSRAM: gösterilen liste (en yeni başta)
static OpenEvt* openPend = nullptr;                     // PSRAM: indirme görevinin yazdığı liste
static int      openCount = 0, openPendCount = 0, openHttp = 0, openPendHttp = 0;
static uint32_t openFetchedUnix = 0, openTriedUnix = 0;
static char     openGrids[6] = "";                      // okunan kareler, ör. "KN KM"
static char     openPendGrids[6] = "";
static volatile bool openJob = false, openBusy = false, openReady = false;

// "<tag ...>...</tag>" arasını out'a yazar (niteliklere izin verir; yoksa false)
static bool openTag(const char* b, const char* e, const char* tag, char* out, size_t cap) {
  char t1[16], t2[16];
  const size_t tlen = strlen(tag);
  snprintf(t1, sizeof(t1), "<%s", tag);
  snprintf(t2, sizeof(t2), "</%s>", tag);
  const char* p = b;
  while ((p = strstr(p, t1)) != nullptr && p < e) {
    const char next = p[1 + tlen];
    if (next == '>' || next == ' ' || next == '\t' || next == '\r' || next == '\n' || next == '/') break;
    p += 1 + tlen;
  }
  if (p == nullptr || p >= e) return false;
  const char* gt = strchr(p + 1 + tlen, '>');
  if (gt == nullptr || gt >= e) return false;
  if (gt > p && gt[-1] == '/') { out[0] = 0; return true; }       // kendinden kapanan etiket (<tag/>)
  p = gt + 1;
  const char* q = strstr(p, t2);
  if (q == nullptr || q > e) return false;
  size_t n = (size_t)(q - p);
  if (n >= cap) n = cap - 1;
  memcpy(out, p, n);
  out[n] = 0;
  return true;
}

// Bir yol parçası: "YM4SRC → 5B4CY-1 292 km" (ok işareti ne olursa olsun: ilk sözcük, sondan üçüncü, sondan ikinci)
static bool openParsePath(const char* seg, char* from, char* to, uint16_t& kmOut) {      // (from, to: 10 bayt)
  char w[8][24];
  int n = 0;
  const char* s = seg;
  while (*s && n < 8) {
    while (*s == ' ') s++;
    if (!*s) break;
    int k = 0;
    while (*s && *s != ' ') { if (k < 23) w[n][k++] = *s; s++; }
    w[n][k] = 0;
    n++;
  }
  if (n < 4 || strcasecmp(w[n - 1], "km") != 0) return false;
  const long km = atol(w[n - 2]);
  if (km <= 0 || km > 5000) return false;
  potaText(w[0], from, 10);
  potaText(w[n - 3], to, 10);
  if (!from[0] || !to[0]) return false;
  kmOut = (uint16_t)km;
  return true;
}

// Atom akışındaki kayıtları openPend[]'e birleştirir (aynı kimlik bir kez); doluysa en eskisini atar, en yeni başta kalır
static char* mt13_sum = nullptr;   // 5.52: aşağıdaki işlevin sum[640] tamponu, PSRAM'de
static void openParse(const char* buf, size_t len) {
  OpenEvt* out = openPend;
  int& count = openPendCount;
  const char* end = buf + len;
  const char* p = buf;
  char* const sum = mt13_sum;                                 // (görev yığınını şişirmemek için)
  while (p < end) {
    const char* b = nullptr;
    for (const char* s = p; (s = strstr(s, "<entry")) != nullptr && s < end; s += 6) {
      const char nx = s[6];
      if (nx == '>' || nx == ' ' || nx == '\t' || nx == '\r' || nx == '\n') { b = s; break; }
    }
    if (b == nullptr || b >= end) break;
    const char* e = strstr(b, "</entry>");
    if (e == nullptr || e > end) break;
    p = e + 8;
    OpenEvt ev;
    memset(&ev, 0, sizeof(ev));
    char tmp[96];
    if (openTag(b, e, "id", tmp, sizeof(tmp))) { const char* sl = strrchr(tmp, '/'); ev.id = (uint32_t)strtoul(sl ? sl + 1 : tmp, nullptr, 10); }
    if (openTag(b, e, "updated", tmp, sizeof(tmp))) ev.unix = (uint32_t)satParseEpoch(tmp);
    const char* q = strstr(b, "?q=");
    if (q != nullptr && q < e) { int k = 0; q += 3; while (k < 4 && isalnum((unsigned char)q[k])) { ev.sq[k] = (char)toupper((unsigned char)q[k]); k++; } ev.sq[k] = 0; }
    if (ev.id == 0 || ev.unix == 0 || !openTag(b, e, "summary", sum, (sizeof(char) * (640)))) continue;
    char* ai = strstr(sum, "AI reading");
    if (ai != nullptr) {
      const char* lb = strchr(ai, '['), *rb = lb ? strchr(lb, ']') : nullptr;
      if (lb && rb && rb - lb - 1 < (int)sizeof(ev.kind)) { memcpy(ev.kind, lb + 1, rb - lb - 1); ev.kind[rb - lb - 1] = 0; }
      *ai = 0;
    }
    {                                                   // XML varlıklarını doğru çözümler (&amp;, &nbsp;, &quot;, &lt;, &gt;, &#8594; vb.)
      char* w = sum;
      for (char* r = sum; *r; ) {
        if (*r == '&') {
          char* sc = strchr(r, ';');
          if (sc && sc - r <= 10) {
            const size_t elen = (size_t)(sc - r - 1);
            const char* ent = r + 1;
            char rep = ' ';
            if (elen == 3 && !strncmp(ent, "amp", 3))       rep = '&';
            else if (elen == 4 && !strncmp(ent, "nbsp", 4)) rep = ' ';
            else if (elen == 4 && !strncmp(ent, "quot", 4)) rep = '"';
            else if (elen == 4 && !strncmp(ent, "apos", 4)) rep = '\'';
            else if (elen == 2 && !strncmp(ent, "lt", 2))   rep = '<';
            else if (elen == 2 && !strncmp(ent, "gt", 2))   rep = '>';
            else if (elen >= 2 && ent[0] == '#') {
              const long cp = (ent[1] == 'x' || ent[1] == 'X') ? strtol(ent + 2, nullptr, 16) : strtol(ent + 1, nullptr, 10);
              if (cp == 160) rep = ' ';
              else if (cp >= 32 && cp < 127) rep = (char)cp;
              else rep = '>';
            }
            *w++ = rep;
            r = sc + 1;
            continue;
          }
        }
        *w++ = *r++;
      }
      *w = 0;
    }
    char* seg = sum;                                    // yollar: ";" ile ayrılmış, sonda "." olabilir
    while (seg && *seg && ev.nPaths < OPEN_NPATH) {
      char* sc = strchr(seg, ';');
      if (sc) *sc = 0;
      size_t n = strlen(seg);
      while (n > 0 && (seg[n - 1] == ' ' || seg[n - 1] == '.')) seg[--n] = 0;
      if (openParsePath(seg, ev.p[ev.nPaths].from, ev.p[ev.nPaths].to, ev.p[ev.nPaths].km)) {
        if (ev.p[ev.nPaths].km > ev.maxKm) ev.maxKm = ev.p[ev.nPaths].km;
        ev.nPaths++;
      }
      seg = sc ? sc + 1 : nullptr;
    }
    if (ev.nPaths == 0) continue;
    bool dup = false;
    for (int i = 0; i < count; i++) if (out[i].id == ev.id) dup = true;
    if (dup) continue;
    if (count < OPEN_EVT_MAX) {
      int k = count++;
      while (k > 0 && out[k - 1].unix < ev.unix) { out[k] = out[k - 1]; k--; }
      out[k] = ev;
    } else if (ev.unix > out[OPEN_EVT_MAX - 1].unix) {
      int k = OPEN_EVT_MAX - 1;                         // dolu: en eskiyi çıkarıp daha yeni olayı (2. kare dahil) ekle
      while (k > 0 && out[k - 1].unix < ev.unix) { out[k] = out[k - 1]; k--; }
      out[k] = ev;
    }
  }
}

static void maidenhead(double latDeg, double lonDeg, char* out);      // aşağıda tanımlı
// Okunacak kareler: evin karesi; enlem/boylam sınırına yakınsa (2° / 4°) en yakın komşu kare
static void openGridsFor(double lat, double lon, char* out, size_t cap) {
  char g[8];
  maidenhead(lat, lon, g);
  const double la = fmod(lat + 90.0, 10.0), lo = fmod(lon + 180.0, 20.0);
  char n1 = 0, n2 = 0;
  if (la < 2.0 && g[1] > 'A')      { n1 = g[0]; n2 = (char)(g[1] - 1); }
  else if (la > 8.0 && g[1] < 'R') { n1 = g[0]; n2 = (char)(g[1] + 1); }
  else if (lo < 4.0 && g[0] > 'A') { n1 = (char)(g[0] - 1); n2 = g[1]; }
  else if (lo > 16.0 && g[0] < 'R'){ n1 = (char)(g[0] + 1); n2 = g[1]; }
  if (n1) snprintf(out, cap, "%c%c %c%c", g[0], g[1], n1, n2); else snprintf(out, cap, "%c%c", g[0], g[1]);
}

// Arka plan görevinde: bir ya da iki akış
static void openRun() {
  openPendCount = 0;
  openPendHttp = 0;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr || openPend == nullptr) { openPendHttp = -1; openReady = true; return; }
  int got = 0;
  for (int gi = 0; gi < 2; gi++) {
    const char* g = openPendGrids + gi * 3;
    if (strlen(openPendGrids) < (size_t)(gi * 3 + 2)) break;
    char url[96];
    snprintf(url, sizeof(url), OPEN_URL_FMT, g);
    size_t len = 0;
    const int code = satDownload(url, len);
    if (code != HTTP_CODE_OK) { openPendHttp = code != 0 ? code : -1; continue; }
    if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
    tileBuf[len] = 0;
    openParse((const char*)tileBuf, len);
    got++;
  }
  if (got > 0) openPendHttp = 0;
  Serial.printf("Yayilim acilislari (APRS-Agent, %s): %d olay, hata %d\n", openPendGrids, openPendCount, openPendHttp);
  openReady = true;
}

// ---------- Meydan hava raporu (METAR / TAF): veri ----------
// NOAA Aviation Weather Center'ın veri arayüzü (aviationweather.gov, ücretsiz; dakikada en çok 100 istek).
// Ham metin istenir ve cihazda çözülür. Sayfa açıkken 10 dakikada bir, elle en çok dakikada bir.
#define METAR_URL_FMT "https://aviationweather.gov/api/data/metar?ids=%s&format=raw"
#define TAF_URL_FMT   "https://aviationweather.gov/api/data/taf?ids=%s&format=raw"
const uint32_t METAR_REFRESH_S = 600UL, METAR_MANUAL_S = 60UL;
static char     metarIcao[5] = "";                      // NVS "metar"
static char* metarRaw = nullptr;   // 5.52: PSRAM (memInit)
static char* tafRaw = nullptr;   // 5.52: PSRAM (memInit)
static char* metarPendRaw = nullptr;   // 5.52: PSRAM (memInit)
static char* tafPendRaw = nullptr;   // 5.52: PSRAM (memInit)
static char* metarPendIcao = nullptr;   // 5.52: PSRAM (memInit)
static int      metarHttp = 0, metarPendHttp = 0;
static uint32_t metarFetchedUnix = 0, metarTriedUnix = 0;
static char     metarFetchedIcao[5] = "", metarTriedIcao[5] = "";
static volatile bool metarJob = false, metarBusy = false, metarReady = false;

// Ham cevaptan ilk raporu alır: satır sonları boşluğa, baştaki "METAR"/"SPECI"/"TAF" atılmaz (TAF'ta kalır)
static void metarClean(const char* in, size_t len, char* out, size_t cap, bool firstLineOnly) {
  size_t o = 0;
  bool space = true;
  for (size_t i = 0; i < len && o + 1 < cap; i++) {
    char c = in[i];
    if (c == '\r') continue;
    if (c == '\n') { if (firstLineOnly && o > 0) break; c = ' '; }
    if (c == '\t') c = ' ';
    if ((unsigned char)c < 32 || (unsigned char)c > 126) continue;
    if (c == ' ') { if (space) continue; space = true; } else space = false;
    out[o++] = c;
  }
  while (o > 0 && out[o - 1] == ' ') o--;
  out[o] = 0;
}

// Arka plan görevinde: METAR ve TAF (iki istek)
static void metarRun() {
  metarPendRaw[0] = tafPendRaw[0] = 0;
  metarPendHttp = 0;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { metarPendHttp = -1; metarReady = true; return; }
  char url[112];
  size_t len = 0;
  snprintf(url, sizeof(url), METAR_URL_FMT, metarPendIcao);
  int code = satDownload(url, len);
  if (code == HTTP_CODE_OK) {
    if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
    metarClean((const char*)tileBuf, len, metarPendRaw, (sizeof(char) * (200)), true);
    if (!strncmp(metarPendRaw, "METAR ", 6) || !strncmp(metarPendRaw, "SPECI ", 6)) memmove(metarPendRaw, metarPendRaw + 6, strlen(metarPendRaw + 6) + 1);
    snprintf(url, sizeof(url), TAF_URL_FMT, metarPendIcao);
    len = 0;
    if (satDownload(url, len) == HTTP_CODE_OK) {
      if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
      metarClean((const char*)tileBuf, len, tafPendRaw, (sizeof(char) * (700)), false);
    }
  } else if (code == 204) {
    // (bilinmeyen ya da rapor vermeyen meydan: gerçek boş cevap; hata değil, "rapor yok")
  } else {
    // (-3 akış/taşma hatası dahil geçici ağ hataları: önbellekteki raporu silme)
    metarPendHttp = code != 0 ? code : -1;
  }
  Serial.printf("METAR %s: %s | TAF %u karakter | hata %d\n", metarPendIcao, metarPendRaw[0] ? metarPendRaw : "(rapor yok)", (unsigned)strlen(tafPendRaw), metarPendHttp);
  metarReady = true;
}

// ---------- Çevredeki meydanlar (AIRPORT WEATHER listesi) ----------
// Ev konumu çevresindeki (yaklaşık 400 km) METAR veren meydanlar aviationweather.gov istasyon bilgisinden
// bir kez (günde en çok bir, ya da konum değişince) alınır; hepsinin güncel METAR'ı tek istekle (bbox) gelir.
#define APT_STN_URL_FMT   "https://aviationweather.gov/api/data/stationinfo?bbox=%.2f,%.2f,%.2f,%.2f&format=json"
#define APT_METAR_URL_FMT "https://aviationweather.gov/api/data/metar?bbox=%.2f,%.2f,%.2f,%.2f&format=raw"
const int   APT_MAX = 20;
const float APT_RADIUS_KM = 400.0f;
struct AptRow { char icao[5]; char name[22]; float lat, lon; uint16_t km; char raw[200]; };
static AptRow* apts = nullptr;                          // PSRAM: gösterilen liste (yakından uzağa)
static AptRow* aptPend = nullptr;                       // PSRAM: indirme görevinin yazdığı liste
static int      aptCount = 0, aptPendCount = 0, aptHttp = 0, aptPendHttp = 0, aptPendMetarHttp = 0;
static uint32_t aptStnUnix = 0, aptMetarUnix = 0, aptTriedUnix = 0;
static double   aptLat = 0, aptLon = 0;                 // istasyon listesinin alındığı ev konumu
static volatile bool aptJob = false, aptBusy = false, aptReady = false, aptWantStations = false;

static void aptBox(double lat, double lon, float& la0, float& lo0, float& la1, float& lo1) {
  const float cosLat = fmaxf(0.05f, cosf((float)lat * DEG_TO_RAD));
  const float dLat = APT_RADIUS_KM / 111.0f;
  const float dLon = fminf(180.0f, APT_RADIUS_KM / (111.0f * cosLat));
  la0 = fmaxf(-89.9f, (float)lat - dLat);
  la1 = fminf( 89.9f, (float)lat + dLat);
  lo0 = fmaxf(-180.0f, (float)lon - dLon);
  lo1 = fminf( 180.0f, (float)lon + dLon);
}

// Arka plan görevinde: gerekirse istasyonlar, sonra hepsinin METAR'ı
static void aptRun() {
  aptPendHttp = 0;
  aptPendMetarHttp = 0;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr || aptPend == nullptr) { aptPendHttp = -1; aptReady = true; return; }
  double snapLat = 0, snapLon = 0;
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  snapLat = homeLat;
  snapLon = homeLon;
  xSemaphoreGive(dataMutex);

  float la0, lo0, la1, lo1;
  aptBox(snapLat, snapLon, la0, lo0, la1, lo1);
  char url[160];
  size_t len = 0;
  if (aptWantStations) {
    aptPendCount = 0;
    snprintf(url, sizeof(url), APT_STN_URL_FMT, la0, lo0, la1, lo1);
    const int code = satDownload(url, len);
    if (code != HTTP_CODE_OK) { aptPendHttp = code != 0 ? code : -1; aptReady = true; return; }
    JsonDocument filter(&psramAllocator);                // (iç bellek dar: belge PSRAM'de)
    filter[0]["icaoId"] = true; filter[0]["site"] = true; filter[0]["lat"] = true; filter[0]["lon"] = true; filter[0]["siteType"] = true;
    JsonDocument doc(&psramAllocator);
    if (deserializeJson(doc, (const char*)tileBuf, len, DeserializationOption::Filter(filter))) { aptPendHttp = -2; aptReady = true; return; }
    for (JsonObject st : doc.as<JsonArray>()) {
      const char* id = st["icaoId"] | "";
      if (strlen(id) != 4) continue;
      bool metar = false;
      for (JsonVariant t : st["siteType"].as<JsonArray>()) if (strcmp(t | "", "METAR") == 0) metar = true;
      if (!metar) continue;
      const double la = st["lat"] | 999.0, lo = st["lon"] | 999.0;
      if (la > 90.0) continue;
      const float km = distanceKm(snapLat, snapLon, la, lo);
      if (km > APT_RADIUS_KM) continue;
      AptRow r;
      memset(&r, 0, sizeof(r));
      snprintf(r.icao, sizeof(r.icao), "%s", id);
      potaText(st["site"] | "", r.name, sizeof(r.name));
      r.lat = (float)la; r.lon = (float)lo; r.km = (uint16_t)km;
      int k = aptPendCount < APT_MAX ? aptPendCount++ : APT_MAX;    // yakından uzağa sıralı ekleme
      if (k == APT_MAX) { if (km >= aptPend[APT_MAX - 1].km) continue; k = APT_MAX - 1; }
      while (k > 0 && aptPend[k - 1].km > r.km) { aptPend[k] = aptPend[k - 1]; k--; }
      aptPend[k] = r;
    }
  }
  snprintf(url, sizeof(url), APT_METAR_URL_FMT, la0, lo0, la1, lo1);
  len = 0;
  const int code = satDownload(url, len);
  if (code == HTTP_CODE_OK) {
    for (int i = 0; i < aptPendCount; i++) aptPend[i].raw[0] = 0;
    if (len >= TILE_BUF_SIZE) len = TILE_BUF_SIZE - 1;
    tileBuf[len] = 0;
    char* p = (char*)tileBuf;
    while (*p) {                                        // satır satır: ilk sözcük meydan kodu
      char* e = strchr(p, '\n');
      if (e) *e = 0;
      char line[200];
      metarClean(p, strlen(p), line, sizeof(line), true);
      const char* body = line;
      if (!strncmp(body, "METAR ", 6) || !strncmp(body, "SPECI ", 6)) body += 6;
      for (int i = 0; i < aptPendCount; i++)
        if (!strncmp(body, aptPend[i].icao, 4) && body[4] == ' ' && !aptPend[i].raw[0]) snprintf(aptPend[i].raw, sizeof(aptPend[i].raw), "%s", body);
      if (!e) break;
      p = e + 1;
    }
  } else if (code == 204) {
    for (int i = 0; i < aptPendCount; i++) aptPend[i].raw[0] = 0;
  } else {
    // -3 akış/taşma hatası dahil ağ hatalarında mevcut önbellekteki METAR'ları silme
    aptPendMetarHttp = code != 0 ? code : -1;
  }
  int with = 0;
  for (int i = 0; i < aptPendCount; i++) if (aptPend[i].raw[0]) with++;
  Serial.printf("Meydanlar: %d meydan (%s), %d METAR, hata %d / %d\n", aptPendCount, aptWantStations ? "liste yenilendi" : "liste hazir", with, aptPendHttp, aptPendMetarHttp);
  aptReady = true;
}

// ---------- Röleler: liste verisi ----------
// Liste, projenin GitHub deposundaki CSV dosyasından indirilir, cihazda (FFat) saklanır ve
// haftada bir yenilenir. Sütunlar başlık satırındaki adlarıyla bulunur; sıra değişebilir.
#define RPT_URL "https://raw.githubusercontent.com/sserkantan/HamDeck-ESP32/main/Code/repeaters.csv"      // (5.31: depo adı değişti; eski adres GitHub yönlendirmesiyle çalışmaya devam eder)
#define RPT_FILE "/repeaters.csv"
#define RPT_CUSTOM_FILE "/repeaters_custom.csv"
const int      RPT_MAX = 1200;
const int      RPT_USER_MAX = 12;                       // elle eklenen röleler için ayrılan yer
const uint32_t RPT_REFRESH_S = 7UL * 24UL * 3600UL;     // liste bu kadar eskiyince yeniden indirilir
const uint32_t RPT_MIN_GAP_S = 300;                     // iki indirme arasında en az (GitHub da 5 dk önbellekler)
enum { RST_ACTIVE = 0, RST_PASSIVE, RST_DISPUTED, RST_MAINT };
struct Rpt {
  char     city[16], district[16], place[30], call[10], mode[12], op[10], ts[6], note[72];
  uint32_t rxHz, txHz, dmrId;
  uint16_t toneD;               // CTCSS x10 (0: yok)
  uint8_t  toneDir;             // 0 belirtilmemiş, 1 TX, 2 TX+RX, 3 RX
  uint8_t  cc, status;
  char     loc;                 // konumun güvenilirliği: 'A', 'B', 'C'; 0: konum yok (il ortası kullanılır)
  int8_t   prov;                // il (TR_PROV_NAME sırası), bilinmiyorsa -1
  int16_t  altM;                // rakım (m), CSV'de boşsa -32768
  float    lat, lon, distKm;
  uint16_t brg;
  uint8_t  user;                // elle eklendiyse sırası + 1, değilse 0
};
static Rpt*      rpts = nullptr;                // [RPT_MAX], PSRAM
static uint16_t* rptOrder = nullptr;            // süzgeçten geçenler, yakından uzağa
static int       rptCount = 0, rptShown = 0;
static bool      rptLoaded = false;             // saklanan dosya okunmaya çalışıldı
static bool      rptCustom = false;             // true: kullanıcı özel CSV yükledi (/repeaters_custom.csv)
static uint32_t  rptFetchedUnix = 0, rptTriedUnix = 0;
static int       rptHttp = 0;                   // son indirmenin sonucu (0: yok / başarılı)
static volatile bool rptJob = false, rptBusy = false, rptReady = false;
static size_t    rptPendLen = 0;
static int       rptPendHttp = 0;

static bool rptAlloc() {
  if (rpts != nullptr) return true;
  rpts     = (Rpt*)ps_malloc(sizeof(Rpt) * RPT_MAX);
  rptOrder = (uint16_t*)ps_malloc(sizeof(uint16_t) * RPT_MAX);
  if (!rpts || !rptOrder) { rpts = nullptr; return false; }
  return true;
}

// Arka plan görevinde: CSV'yi tileBuf'a indirir
static void rptRun() {
  size_t len = 0;
  int code = -1;
  if (WiFi.status() == WL_CONNECTED && tileBuf != nullptr) code = satDownload(RPT_URL, len);
  Serial.printf("Role listesi: HTTP %d, %u bayt\n", code, (unsigned)len);
  rptPendLen = code == HTTP_CODE_OK ? len : 0;
  rptPendHttp = code == HTTP_CODE_OK ? 0 : (code != 0 ? code : -1);
  rptReady = true;
}

// UTF-8 metni ekrandaki yazı tipinin gösterebildiği ASCII'ye çevirir (ç -> c, İ -> I ...)
static void rptFold(char* dst, size_t n, const char* src) {
  size_t o = 0;
  for (const uint8_t* p = (const uint8_t*)src; *p && o + 1 < n; p++) {
    if (*p < 0x80) { dst[o++] = (char)*p; continue; }
    char c = '?';
    const uint8_t a = p[0], b = p[1];
    if (a == 0xC3) {
      switch (b) {
        case 0x87: c = 'C'; break;  case 0xA7: c = 'c'; break;  case 0x96: c = 'O'; break;  case 0xB6: c = 'o'; break;
        case 0x9C: c = 'U'; break;  case 0xBC: c = 'u'; break;  case 0x82: c = 'A'; break;  case 0xA2: c = 'a'; break;
        case 0x8E: c = 'I'; break;  case 0xAE: c = 'i'; break;  case 0x9B: c = 'U'; break;  case 0xBB: c = 'u'; break;
      }
    } else if (a == 0xC4) {
      switch (b) { case 0x9E: c = 'G'; break;  case 0x9F: c = 'g'; break;  case 0xB0: c = 'I'; break;  case 0xB1: c = 'i'; break; }
    } else if (a == 0xC5) {
      switch (b) { case 0x9E: c = 'S'; break;  case 0x9F: c = 's'; break; }
    }
    dst[o++] = c;
    while ((p[1] & 0xC0) == 0x80) p++;                  // çok baytlı karakterin kalanını atla
  }
  dst[o] = 0;
}

static int rptProvOf(const char* cityAscii) {
  for (int i = 0; i < TR_PROVS; i++) if (!strcasecmp(cityAscii, TR_PROV_NAME[i])) return i;
  return -1;
}

static void rptProvLatLon(int prov, float& lat, float& lon) {           // il ortasının yaklaşık yeri (haritadan)
  lon = TR_LON0 + (TR_LON1 - TR_LON0) * (float)pgm_read_word(&TR_PROV_X[prov]) / TR_W;
  lat = TR_LAT1 - (TR_LAT1 - TR_LAT0) * (float)pgm_read_byte(&TR_PROV_Y[prov]) / TR_H;
}

// Bir CSV satırını yerinde alanlara böler (tırnaklı alanlar ve "" kaçışları dahil); alan sayısını döndürür
static int rptSplit(char* line, char** f, int maxF) {
  int n = 0;
  char* p = line;
  while (n < maxF) {
    if (*p == '"') {
      char* w = ++p;
      f[n++] = w;
      while (*p) {
        if (*p == '"') { if (p[1] == '"') { *w++ = '"'; p += 2; continue; } p++; break; }
        *w++ = *p++;
      }
      const bool more = *p == ',';
      if (*p) p++;
      *w = 0;
      if (!more) break;
    } else {
      f[n++] = p;
      while (*p && *p != ',') p++;
      if (!*p) break;
      *p++ = 0;
    }
  }
  return n;
}

// buf içindeki CSV'yi (len bayt; sonuna 0 yazılabilir olmalı) rpts[] dizisine çözer. buf değişir.
static int rptParse(char* buf, size_t len) {
  static const char* const COLS[] = {"city", "district", "place", "callsign", "mode", "rx", "tx", "tone", "tone_dir", "lat", "lon", "loc", "alt", "cc", "ts", "dmr_id", "status", "operator", "note"};
  enum { C_CITY, C_DISTRICT, C_PLACE, C_CALL, C_MODE, C_RX, C_TX, C_TONE, C_TDIR, C_LAT, C_LON, C_LOC, C_ALT, C_CC, C_TS, C_DMR, C_STATUS, C_OP, C_NOTE, C_N };
  int col[C_N];
  for (int i = 0; i < C_N; i++) col[i] = -1;
  char* f[32];
  int count = 0;
  const int csvMax = RPT_MAX - RPT_USER_MAX;            // elle eklenen rölelere her zaman yer kalsın
  bool header = true;
  buf[len] = 0;
  char* p = buf;
  if (len >= 3 && (uint8_t)p[0] == 0xEF && (uint8_t)p[1] == 0xBB && (uint8_t)p[2] == 0xBF) p += 3;      // BOM
  while (*p && count < csvMax) {
    char* line = p;
    bool inQ = false;
    while (*p && (inQ || (*p != '\n' && *p != '\r'))) { if (*p == '"') inQ = !inQ; p++; }
    while (*p == '\n' || *p == '\r') *p++ = 0;
    if (!*line) continue;
    const int n = rptSplit(line, f, 32);
    if (header) {
      header = false;
      for (int i = 0; i < n; i++) for (int c = 0; c < C_N; c++) if (!strcasecmp(f[i], COLS[c])) col[c] = i;
      if (col[C_CITY] < 0 || col[C_RX] < 0) return -1;                  // beklenen dosya değil
      continue;
    }
    #define RF(c) ((col[c] >= 0 && col[c] < n) ? f[col[c]] : "")
    Rpt& r = rpts[count];
    memset(&r, 0, sizeof(r));
    r.rxHz = (uint32_t)llround(strtod(RF(C_RX), nullptr) * 1e6);
    if (r.rxHz < 1000000UL) continue;                                   // frekanssız satır listelenmez
    r.txHz = (uint32_t)llround(strtod(RF(C_TX), nullptr) * 1e6);
    rptFold(r.city, sizeof(r.city), RF(C_CITY));
    rptFold(r.district, sizeof(r.district), RF(C_DISTRICT));
    rptFold(r.place, sizeof(r.place), RF(C_PLACE));
    rptFold(r.call, sizeof(r.call), RF(C_CALL));
    rptFold(r.mode, sizeof(r.mode), RF(C_MODE));
    rptFold(r.op, sizeof(r.op), RF(C_OP));
    rptFold(r.ts, sizeof(r.ts), RF(C_TS));
    rptFold(r.note, sizeof(r.note), RF(C_NOTE));
    r.toneD = (uint16_t)lround(strtod(RF(C_TONE), nullptr) * 10.0);
    const char* td = RF(C_TDIR);
    r.toneDir = !strcasecmp(td, "TX") ? 1 : (!strcasecmp(td, "TX+RX") || !strcasecmp(td, "RX+TX")) ? 2 : !strcasecmp(td, "RX") ? 3 : 0;
    r.cc = (uint8_t)atoi(RF(C_CC));
    r.dmrId = (uint32_t)strtoul(RF(C_DMR), nullptr, 10);
    const char* st = RF(C_STATUS);
    r.status = !strcasecmp(st, "passive") ? RST_PASSIVE : !strcasecmp(st, "disputed") ? RST_DISPUTED : !strcasecmp(st, "maintenance") ? RST_MAINT : RST_ACTIVE;
    r.prov = (int8_t)rptProvOf(r.city);
    r.altM = -32768;
    const char* altS = RF(C_ALT);
    if (altS[0]) {
      char* ae = nullptr;
      const long a = strtol(altS, &ae, 10);
      if (ae != altS && a >= -500 && a <= 9000) r.altM = (int16_t)a;
    }
    const char* latS = RF(C_LAT);
    const char* lonS = RF(C_LON);
    r.lat = (float)strtod(latS, nullptr);
    r.lon = (float)strtod(lonS, nullptr);
    r.loc = RF(C_LOC)[0];
    const bool hasCoord = latS[0] && lonS[0] && r.lat >= -90.0f && r.lat <= 90.0f && r.lon >= -180.0f && r.lon <= 180.0f && (fabsf(r.lat) > 1e-4f || fabsf(r.lon) > 1e-4f);
    if (!hasCoord) {                                                    // konum yok: il ortası
      r.loc = 0;
      r.lat = r.lon = 0;
      if (r.prov >= 0) rptProvLatLon(r.prov, r.lat, r.lon);
    } else if (!r.loc) {
      r.loc = 'A';
    }
    #undef RF
    count++;
  }
  return count;
}

static void fetchTask(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);    // loop() tetikleyene kadar uyu

    if (tileJob) {                              // harita karosu: ana döngü bunu bekliyor
      tileJob = false;
      tileRun();
      tileDone = true;
      continue;                                 // tileBuf Core 1 drawPng için tutuluyor; diğer tileBuf işlerine düşme
    }
    if (aprsJob) {
      aprsJob = false;
      aprsConnect();
    }
    if (dmrJob) {
      dmrJob = false;
      dmrConnect();
    }
    if (otDnsJob) {
      otDnsJob = false;
      IPAddress ip;
      const bool ok = (WiFi.status() == WL_CONNECTED) && WiFi.hostByName(otDnsHost, ip);
      otDnsResult = ip;
      otDnsOk = ok;
      otDnsDone = true;
    }
    if (satJob && (!satWantFetch || (!rptReady && !tileInUse))) {
      satJob = false;
      satRun();
    }
    if (rptJob && !rptReady && !tileInUse) {
      rptJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) rptRun();
    }
    if (propJob && !rptReady && !tileInUse) {
      propJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) propRun();
    }
    if (auroraJob && !rptReady && !tileInUse) {
      auroraJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) auroraRun();
    }
    if (potaJob && !rptReady && !tileInUse) {
      potaJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) potaRun();
    }
    if (aptJob && !rptReady && !tileInUse) {
      aptJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) aptRun();
    }
    if (metarJob && !rptReady && !tileInUse) {
      metarJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) metarRun();
    }
    if (openJob && !rptReady && !tileInUse) {   // (röle listesi veya harita karosu ortak tampondaysa sonra)
      openJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) openRun();
    }
    if (losJob && !rptReady && !tileInUse) {
      losJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) losRun();
    }
    if (dxcJob) {
      dxcJob = false;
      dxcConnect();
    }
    if (vhfJob) {
      vhfJob = false;
      vhfConnect();
    }
    if (altJob && !rptReady && !tileInUse) {
      altJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) altRun();
    }
    if (vhfWxJob && !rptReady && !tileInUse) {
      vhfWxJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) vhfWxRun();
    }
    if (fcJob && !rptReady && !tileInUse) {
      fcJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) fcRun();
    }
    if (ctJob && !rptReady && !tileInUse) {             // yarışma takvimi (akış ortak tampona indirilir)
      TileBufLock tbGuard;
      if (tbGuard.locked) { ctJob = false; ctRun(); }
    }
    if (qkJob && !rptReady && !tileInUse) {             // deprem listesi (AFAD)
      TileBufLock tbGuard;
      if (tbGuard.locked) { qkJob = false; qkRun(); }
    }
    if (swJob && !rptReady && !tileInUse) {             // Türkçe yayın çizelgesi (kendi depomuzdaki CSV)
      TileBufLock tbGuard;
      if (tbGuard.locked) { swJob = false; swRun(); }
    }
    if (ntJob && !rptReady && !tileInUse) {             // çevrim listesi (kendi depomuzdaki CSV)
      TileBufLock tbGuard;
      if (tbGuard.locked) { ntJob = false; ntRun(); }
    }
    if (ionoJob && !rptReady && !tileInUse) {
      ionoJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) ionoRun();
    }
    if (ognJob) {                                       // OGN sunucusuna bağlan (birkaç saniye sürebilir)
      ognJob = false;
      ognConnect();
    }
    if (ognDdbJob && !rptReady && !tileInUse) {         // OGN cihaz veritabanı: gizlilik seçimleri
      ognDdbJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) ognDdbRun();
    }
    if (sondeJob && !rptReady && !tileInUse) {          // SondeHub: yalnızca kullanıcı isteyince
      sondeJob = false;
      TileBufLock tbGuard;
      if (tbGuard.locked) sondeRun();
    }
    if (sondeWsJob && !rptReady && !tileInUse) {        // izlenen balonun canlı akışı (adres ortak tampona indirilir)
      TileBufLock tbGuard;
      if (tbGuard.locked) { sondeWsJob = false; stConnect(); }
    }
    if (sondePredJob && !rptReady && !tileInUse) {      // SondeHub'ın tahmini (cevap ortak tampona indirilir)
      TileBufLock tbGuard;
      if (tbGuard.locked) { sondePredJob = false; spRun(); }
    }
    if (meshJob) {
      meshJob = false;
      meshConnect();
    }

    if (routeJob) {                             // önce güzergâh: ekranda bekleyen var
      routeJob = false;
      routeLookup();
    }
    if (!dataJob) continue;
    dataJob = false;

    xSemaphoreTake(dataMutex, portMAX_DELAY);
    fetchLat     = homeLat;
    fetchLon     = homeLon;
    fetchRangeKm = rangeKm;
    snprintf(fetchLocalUrl, sizeof(fetchLocalUrl), "%s", adsbLocalUrl);
    const uint32_t epoch = cfgEpoch;
    xSemaphoreGive(dataMutex);

    int n = 0, err = 0, mask = 0;
    const bool ok = fetchAircraft(n, err, mask);

    xSemaphoreTake(dataMutex, portMAX_DELAY);
    if (epoch == cfgEpoch) {                    // ayar bu arada değişmediyse yayınla
      pendingOk     = ok;
      pendingError  = ok ? 0 : err;
      if (ok) pendingMask = mask;
      if (ok) {
        pendingCount  = n;
        pendingTimeMs = millis();
        memcpy(pendingPlanes, fetchBuf, n * sizeof(AircraftPoint));
      }
      pendingReady = true;
    }
    xSemaphoreGive(dataMutex);

    if (ok) Serial.printf("Veri (%s): tamam, %d ucak\n", SOURCE_MASK_NAME[mask & 3], n);
    else    Serial.printf("Veri: HATA (kod %d)\n", err);
    fetchInProgress = false;
  }
}

static void requestFetch() {
  if (fetchInProgress || fetchTaskHandle == nullptr) return;
  fetchInProgress = true;
  dataJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Bir karo adımını (TILE_CACHE / TILE_NET / TILE_SAVE) arka plan görevinden
// ister ve bitene kadar bekler. 0 dönerse başarılıdır; okuma ve indirmede karo
// tileBuf[0..tileLen) içindedir.
static int tileRequest(int op, int z, int x, int y) {
  if (fetchTaskHandle == nullptr || tileBuf == nullptr) return -102;
  if (op == TILE_NET && wifiMetered) return -103;       // veri tasarrufu: yeni karo indirilmez, saklananlar kullanılır
  if (op == TILE_NET && osmBackoffUntilMs != 0 && (int32_t)(osmBackoffUntilMs - millis()) > 0) return -104;  // HTTP 429/403 sonrası 60 sn bekleme
  // İlk kullanımda dosya sistemi biçimlendirilebilir; o zaman daha uzun beklenir
  // Saklama sırasında yer açmak (karo silme ya da biçimlendirme) gerekebilir; o da uzun sürer
  const uint32_t limit = (fsTried && op != TILE_SAVE) ? 30000 : 180000;
  tileOp = op;
  tileZ = z;
  tileX = x;
  tileY = y;
  tileDone = false;
  tileJob  = true;
  xTaskNotifyGive(fetchTaskHandle);
  const uint32_t start = millis();
  while (!tileDone && millis() - start < limit) delay(5);
  return tileDone ? (int)tileCode : -101;
}

// Uçağın tipini ve çağrı adının güzergâhını arka planda sorar; sonuç gelince
// routeReady olur. Aynı uçak ve çağrı adı için sonuç zaten varsa yeniden sormaz.
static void requestRoute(const char* hex, const char* callsign) {
  if (fetchTaskHandle == nullptr || !hex[0]) return;
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  const bool known = strcmp(routeHex, hex) == 0 && strcmp(routeCallsign, callsign) == 0 &&
                     (routeState == ROUTE_OK || routeState == ROUTE_UNKNOWN || routeState == ROUTE_LOADING);
  if (!known) {
    snprintf(routeHex, sizeof(routeHex), "%s", hex);
    snprintf(routeCallsign, sizeof(routeCallsign), "%s", callsign);
    routeState = ROUTE_LOADING;
    routeAirline[0] = routeAcType[0] = routeAcDesc[0] = routeOwner[0] = '\0';
  }
  xSemaphoreGive(dataMutex);
  if (known) return;
  routeJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Veritabanındaki güzergâh, uçağın gerçek konumu ve gidiş yönüyle bağdaşıyor mu?
// Çağrı adları yeniden kullanıldığı için kayıtlar eski kalabiliyor (ör. Ankara-Ordu
// uçuşu için "Ankara-Viyana" yazması). İki sınama: uçak güzergâhın çok dışında mı,
// ve iki havalimanından da uzaktayken varış yerinden uzaklaşıyor mu.
static bool routePlausible(float lat, float lon, float trackDeg, float speedKt, bool onGround, float fromLat, float fromLon, float toLat, float toLon) {
  const float total = distanceKm(fromLat, fromLon, toLat, toLon);
  const float done  = distanceKm(fromLat, fromLon, lat, lon);
  const float left  = distanceKm(lat, lon, toLat, toLon);
  if (done + left > 1.12f * total + 120.0f) return false;
  if (!onGround && trackDeg >= 0 && speedKt > 100 && done > 60 && left > 60) {
    float diff = fabsf(bearingDeg(lat, lon, toLat, toLon) - trackDeg);
    if (diff > 180) diff = 360 - diff;
    if (diff > 100) return false;
  }
  return true;
}

// Çağrı adının ilk üç harfi havayolunun ICAO kodudur. Sık görülenler burada
// durur; veritabanındaki ad bazen eski kalıyor (TKJ için eski bir şirket adı gibi).
struct AirlineCode {
  char        code[4];
  const char* name;
};
static const AirlineCode AIRLINES[] = {
  {"THY", "Turkish Airlines"}, {"TKJ", "AJet"}, {"PGT", "Pegasus Airlines"}, {"SXS", "SunExpress"},
  {"CAI", "Corendon Airlines"}, {"FHY", "Freebird Airlines"}, {"TWI", "Tailwind Airlines"}, {"MNB", "MNG Airlines"},
  {"DLH", "Lufthansa"}, {"EWG", "Eurowings"}, {"BAW", "British Airways"}, {"AFR", "Air France"}, {"KLM", "KLM"},
  {"SWR", "Swiss"}, {"AUA", "Austrian Airlines"}, {"SAS", "SAS"}, {"FIN", "Finnair"}, {"LOT", "LOT Polish Airlines"},
  {"TAP", "TAP Air Portugal"}, {"IBE", "Iberia"}, {"VLG", "Vueling"}, {"AEE", "Aegean Airlines"}, {"RYR", "Ryanair"},
  {"EZY", "easyJet"}, {"WZZ", "Wizz Air"}, {"BTI", "airBaltic"}, {"ROT", "TAROM"}, {"ASL", "Air Serbia"},
  {"AFL", "Aeroflot"}, {"QTR", "Qatar Airways"}, {"UAE", "Emirates"}, {"ETD", "Etihad Airways"}, {"FDB", "flydubai"},
  {"SVA", "Saudia"}, {"KAC", "Kuwait Airways"}, {"GFA", "Gulf Air"}, {"OMA", "Oman Air"}, {"MEA", "Middle East Airlines"},
  {"RJA", "Royal Jordanian"}, {"ELY", "El Al"}, {"MSR", "EgyptAir"}, {"IRA", "Iran Air"}, {"IAW", "Iraqi Airways"},
  {"AHY", "Azerbaijan Airlines"}, {"KZR", "Air Astana"}, {"UZB", "Uzbekistan Airways"}, {"UAL", "United Airlines"},
  {"AAL", "American Airlines"}, {"DAL", "Delta Air Lines"}, {"ACA", "Air Canada"}, {"ANA", "All Nippon Airways"},
  {"JAL", "Japan Airlines"}, {"KAL", "Korean Air"}, {"SIA", "Singapore Airlines"}, {"CPA", "Cathay Pacific"},
  {"CCA", "Air China"}, {"CES", "China Eastern"}, {"CSN", "China Southern"}, {"THA", "Thai Airways"},
  {"AIC", "Air India"}, {"IGO", "IndiGo"}, {"ETH", "Ethiopian Airlines"}, {"UPS", "UPS"}, {"FDX", "FedEx"},
  {"CLX", "Cargolux"}, {"BOX", "AeroLogic"}, {"GTI", "Atlas Air"},
};

// Çağrı adı "üç harf + rakam" biçimindeyse ve kod tabloda varsa havayolunun adı; yoksa ""
static const char* airlineFromCallsign(const char* callsign) {
  if (strlen(callsign) < 4 || !isdigit((unsigned char)callsign[3])) return "";
  for (size_t i = 0; i < sizeof(AIRLINES) / sizeof(AIRLINES[0]); i++) {
    if (strncmp(callsign, AIRLINES[i].code, 3) == 0) return AIRLINES[i].name;
  }
  return "";
}

// Konum ya da menzil değişti: eldeki uçaklar geçersiz. Ayar ekranından
// çıkılınca (dataDirty) yeni veri istenir.
static void invalidateData() {
  if (dataMutex != nullptr) xSemaphoreTake(dataMutex, portMAX_DELAY);
  cfgEpoch = cfgEpoch + 1;
  pendingReady = false;
  if (dataMutex != nullptr) xSemaphoreGive(dataMutex);
  planeCount = 0;
  trackIdx   = -1;
  apiOk      = false;
  haveResult = false;
  dataDirty  = true;
}

static void potaRecomputeDist();
static void openRecomputeDist();
static void mapResetPan();
static void applyLocation(double lat, double lon) {
  if (dataMutex != nullptr) xSemaphoreTake(dataMutex, portMAX_DELAY);
  homeLat = lat;
  homeLon = lon;
  if (dataMutex != nullptr) xSemaphoreGive(dataMutex);
  mapResetPan();
  potaRecomputeDist();
  openRecomputeDist();
  invalidateData();
}

static void applyRange(int idx, int distUnit) {
  if (dataMutex != nullptr) xSemaphoreTake(dataMutex, portMAX_DELAY);
  rangeIdx = idx;
  unitDist = (uint8_t)distUnit;
  updateRangeKm();
  if (dataMutex != nullptr) xSemaphoreGive(dataMutex);
  invalidateData();
}

// Yeni veri uygulanmadan hemen önce çağrılır: her yeni kaydın izi, aynı ICAO
// kodlu eski kayıttan devralınır ve eski konum ize eklenir.
static void carryTrails() {
  const AircraftPoint* fresh = pendingPlanes;
  const int freshCount = pendingCount;
  Trail* next = trailsNext;
  for (int j = 0; j < freshCount; j++) {
    Trail& t = next[j];
    t.n = 0;
    for (int i = 0; i < planeCount; i++) {
      if (strcmp(planes[i].hex, fresh[j].hex) != 0) continue;
      t = trails[i];
      const float b = planes[i].bearingDeg * DEG_TO_RAD;
      const float x = planes[i].distanceKm * sinf(b);
      const float y = planes[i].distanceKm * cosf(b);
      // Yerinde duran uçak için aynı noktayı tekrar tekrar ekleme
      if (t.n == 0 || fabsf(x - t.x[t.n - 1]) + fabsf(y - t.y[t.n - 1]) > 0.15f) {
        if (t.n == TRAIL_POINTS) {                      // dolu: en eskiyi at
          memmove(t.x, t.x + 1, (TRAIL_POINTS - 1) * sizeof(float));
          memmove(t.y, t.y + 1, (TRAIL_POINTS - 1) * sizeof(float));
          t.n--;
        }
        t.x[t.n] = x;
        t.y[t.n] = y;
        t.n++;
      }
      break;
    }
  }
  memcpy(trails, next, freshCount * sizeof(Trail));
}

// Arka planda hazırlanan veriyi ekrana çizilen diziye aktarır
static void acEmgCheck();                               // aşağıda tanımlı (ses ve LED yardımcılarından sonra)
static bool applyPendingData() {
  static int failCount = 0;
  if (!pendingReady) return false;

  xSemaphoreTake(dataMutex, portMAX_DELAY);
  apiOk      = pendingOk;
  apiError   = pendingError;
  sourceName = SOURCE_MASK_NAME[pendingMask & 7];
  haveResult = true;
  if (pendingOk) {
    failCount = 0;
    const int freshCount = pendingCount;
    for (int j = 0; j < freshCount; j++) {
      pendingPlanes[j].dataMs     = pendingTimeMs;
      pendingPlanes[j].lastRealMs = pendingTimeMs;
      pendingPlanes[j].coasting   = false;
    }

    // Yeni veride olmayan ama kısa süre önce görülen uçaklar: tahmini konumla sürdür
    for (int i = 0; i < planeCount && pendingCount < MAX_PLANES; i++) {
      const AircraftPoint& old = planes[i];
      if (old.src != AC_SRC_ADSB) continue;             // planör / balon: aşağıda kendi tablosundan eklenir
      if (old.onGround || old.trackDeg < 0 || old.speedKt < 50) continue;
      if (pendingTimeMs - old.lastRealMs > COAST_MS) continue;
      bool present = false;
      for (int j = 0; j < freshCount; j++) {
        if (strcmp(pendingPlanes[j].hex, old.hex) == 0) { present = true; break; }
      }
      if (present) continue;

      // Eski kayıttan bu ana kadar gidilen yolu ekleyip kaydı güncelle
      int32_t dtMs = (int32_t)(pendingTimeMs - old.dataMs);
      if (dtMs < 0) dtMs = 0;
      const float ageS = old.posAgeS < 900.0f ? old.posAgeS : 0.0f;
      const float t  = (float)dtMs / 1000.0f + ageS;
      const float km = old.speedKt * 0.000514444f * t;
      const float b  = old.bearingDeg * DEG_TO_RAD, tr = old.trackDeg * DEG_TO_RAD;
      const float x  = old.distanceKm * sinf(b) + km * sinf(tr);
      const float y  = old.distanceKm * cosf(b) + km * cosf(tr);
      const float d  = sqrtf(x * x + y * y);
      if (d > rangeKm) continue;                        // menzilden çıktı

      AircraftPoint& c = pendingPlanes[pendingCount++];
      c = old;
      c.distanceKm = d;
      c.bearingDeg = atan2f(x, y) / DEG_TO_RAD;
      if (c.bearingDeg < 0) c.bearingDeg += 360.0f;
      c.lat      = (float)(homeLat + (double)y / 111.32);
      c.lon      = (float)(homeLon + (double)x / (111.32 * fmax(0.05, cos(homeLat * DEG_TO_RAD))));
      c.posAgeS  = 0;
      c.dataMs   = pendingTimeMs;
      c.coasting = true;
    }

    pendingCount = xtInject(pendingPlanes, pendingCount, freshCount, pendingTimeMs);   // planörler (OGN) ve balonlar (SondeHub)
    carryTrails();                                      // izleri yeni sıraya taşı
    planeCount = pendingCount;
    memcpy(planes, pendingPlanes, planeCount * sizeof(AircraftPoint));
  } else if (++failCount >= 3) {
    planeCount = 0;                     // üst üste 3 hata: eski veriyi sil
  }
  pendingReady = false;
  xSemaphoreGive(dataMutex);
  findTrackedPlane();
  acEmgCheck();                                         // acil durum kodu yayınlayan uçak
  return true;
}

// ============================================================================
// [5] YERLEŞİM ve ÇİZİM
// ============================================================================
// Radar tuvali her iki ekranda da 480x480'dir.
const int MARGIN  = 5;
const int RADAR_X = MARGIN;
const int RADAR_Y = MARGIN;
const int RADAR_W = 470;
const int RADAR_H = 470;
const int CX = 240;
const int CY = 240;
const int R  = 212;                   // dış halka = seçili menzil

// Pikseller tam kare değilse dairenin yuvarlak görünmesi için düzeltme
// (= piksel yüksekliği / piksel genişliği). Daire yatık/dik görünürse oynayın.
//   SUB2 3.95" 480x480 (~71.9 x 70.2 mm) -> ~0.977
//   SUB3 4.3"  800x480 (~95.0 x 53.9 mm) -> ~0.944
const float PIXEL_ASPECT_SQUARE = 0.977f;
const float PIXEL_ASPECT_WIDE   = 0.944f;
float X_CORR = 1.0f;                  // yatay yarıçap çarpanı
float Y_CORR = 1.0f;                  // dikey yarıçap çarpanı (ekran 90/270 dönükken)

// Ekran yönü: 0, 1, 2, 3 = 0, 90, 180, 270 derece (saat yönünde)
int  displayRotation = 0;
bool ringReady = false;               // dış çerçeve tablosu güncel mi?

const float TRAIL_WIDTH_DEG   = 60.0f;  // tarama izinin açısal genişliği

// Bilgi paneli: 800x480'de sağda sabit, 480x480'de ayrı bir sayfa
struct InfoLayout {
  int x, y, w, h;         // dış çerçeve
  int rows;               // listelenecek uçak sayısı
  int rowH;               // satır yüksekliği
  int textSize;           // liste yazı boyutu
  int lineDy;             // satır altı çizgisinin satır başına uzaklığı
  int colCall, colDist, colAlt, colSpd, colType, colDot;   // sütun x'leri
  int dotR;
  int listTop;            // ilk satırın y'si (çerçeveye göre)
  int locY;               // konum bloğunun y'si
  int timeY;              // saat bloğunun y'si
};
InfoLayout info;

bool splitScreen = false;             // true: radar + liste aynı anda (800x480)

// 480x480'de o an gösterilen ekran
enum { SCR_RADAR = 0, SCR_LIST, SCR_MENU, SCR_WIFI_LIST, SCR_KEYBOARD, SCR_WIFI_RESULT, SCR_TOUCH_TEST,
       SCR_SETTINGS, SCR_LOCATION, SCR_DETAIL, SCR_APRS, SCR_STATION, SCR_BEACON, SCR_MESSAGES, SCR_STATIONS, SCR_DMR, SCR_DMR_ACCOUNT, SCR_SAT,
       SCR_HOME, SCR_COMMON, SCR_RESET, SCR_SYSINFO, SCR_SAT_INFO, SCR_SAT_PASS, SCR_SAT_PICK, SCR_HAM, SCR_HAM_CLOCK, SCR_HAM_BEACONS, SCR_HAM_BAND, SCR_HAM_SEG, SCR_HAM_RPT, SCR_HAM_RPTMAP, SCR_HAM_RPTINFO, SCR_HAM_PROP, SCR_MSG_VIEW, SCR_MSG_QUICK, SCR_MESH, SCR_MESH_MSG, SCR_MESH_NODES, SCR_MESH_NODE, SCR_MESH_MAP, SCR_MESH_FEED, SCR_SLEEP, SCR_SCREEN_LED, SCR_WIFI, SCR_WIFI_NET, SCR_HAM_TOOLS, SCR_HAM_GRID, SCR_HAM_CALC, SCR_HAM_REF, SCR_SAT_DOPPLER, SCR_WEB, SCR_SOUND, SCR_LOG, SCR_LOG_QSO, SCR_HAM_PREFIX, SCR_HAM_MORSE, SCR_HAM_CWRX, SCR_APRS_WX, SCR_SPOTS, SCR_SPOT, SCR_GPS, SCR_HAM_EMG, SCR_HAM_OPEN, SCR_HAM_DTMF, SCR_METAR, SCR_METAR_LIST, SCR_HAM_LOS, SCR_DXC, SCR_DXC_SPOT, SCR_GPS_SKY, SCR_HAM_AURORA, SCR_HAM_SSTV, SCR_SSTV_GAL, SCR_SSTV_VIEW, SCR_SSTV_SEND, SCR_HAM_VHFDX, SCR_APRS_RF, SCR_THEME, SCR_PROP_MENU, SCR_PROP_ALL, SCR_MOON, SCR_PROP_INFO, SCR_SAT_MAP, SCR_RF_LINKS, SCR_APRS_NET, SCR_APRS_FRIENDS, SCR_FORECAST, SCR_APRS_PROX, SCR_IONO, SCR_HAM_OPEN_DET, SCR_AIR_XTRA, SCR_SONDE_TRACK, SCR_HAM_CONTEST, SCR_QUAKE, SCR_DX_MENU, SCR_KEYER, SCR_HELPER, SCR_ACCOUNTS, SCR_HELPER_TEST };
int screen = SCR_RADAR;
static int      msgUnread();                              // okunmamış APRS mesajı (aşağıda tanımlı)
static uint16_t meshUnread = 0;                           // MESH ekranı kapalıyken gelen mesajlar

float sweepAngle = 0;

uint16_t greenBright, green, greenDim, greenDark;   // bilgi paneli (doğrudan ekrana) renkleri

// Piksel oranı düzeltmesini ekran yönüne göre kurar: ekran yan çevrildiğinde
// geniş olan piksel kenarı dikeye geçer
static void applyAspect() {
  if (splitScreen)              { X_CORR = PIXEL_ASPECT_WIDE;   Y_CORR = 1.0f; }
  else if (displayRotation & 1) { X_CORR = 1.0f;                Y_CORR = PIXEL_ASPECT_SQUARE; }
  else                          { X_CORR = PIXEL_ASPECT_SQUARE; Y_CORR = 1.0f; }
  ringReady = false;
}

static void setupLayout(bool wide) {
  splitScreen = wide;
  if (wide) {
    info = {485, MARGIN, 310, 470, 10, 26, 1, 17, 2, 76, 118, 188, 235, 272, 4, 44, 305, 392};
  } else {
    info = {MARGIN, MARGIN, 470, 470, 10, 26, 2, 20, 2, 106, 180, 278, 362, 438, 6, 46, 313, 392};
  }
  applyAspect();
}

static void setupColors() {                             // (tema değişince yeniden çağrılır)
  greenBright = uiRgb(0, 255, 35);
  green       = uiRgb(0, 180, 25);
  greenDim    = uiRgb(0, 90, 18);
  greenDark   = uiRgb(0, 45, 10);
}

static int rxCorr(float radius) { return (int)lroundf(radius * X_CORR); }
static int ryCorr(float radius) { return (int)lroundf(radius * Y_CORR); }

// Hedefin tarama çizgisinin kaç derece gerisinde kaldığı (0..360)
static float angleBehindSweep(float sweep, float targetBearing) {
  float d = fmodf(sweep - targetBearing, 360.0f);
  if (d < 0) d += 360.0f;
  return d;
}

// ---------- Radar tuvali ----------
// Kare tamponu PSRAM'dedir ve LCD onu saniyede 60 kez baştan sona okur. Aynı
// anda PSRAM'e yoğun biçimde yazıp okumak her şeyi yavaşlatır (tuval de
// PSRAM'deyken saniyede ancak ~4 kare çizilebiliyordu). Bu yüzden:
//   * Tuval 16 renklidir (4 bit) ve DAHİLİ RAM'de durur (115 KB).
//   * Her karede tuval baştan çizilir (hızlıdır, PSRAM'e dokunmaz),
//     ama ekrana yalnızca değişen bölgeler kopyalanır.
// Tuvale çizerken renk yerine aşağıdaki palet numaraları verilir.
enum {
  C_BLACK = 0,
  C_GRID,                 // koyu yeşil (ızgara)
  C_DIM,
  C_GREEN,
  C_BRIGHT,
  C_TRAIL,                // C_TRAIL .. C_TRAIL+6: tarama izi, koyudan açığa
  C_WHITE = 12,
  C_YELLOW,
  C_BLUE,
  C_RED
};
const int TRAIL_SHADES = 7;

static uint16_t pal565[16];     // palet renklerinin ekran belleğindeki (RGB565) karşılığı

static void setPaletteEntry(int index, uint8_t r, uint8_t g, uint8_t b) {
  uiTintRgb(r, g, b);
  radarCanvas.setPaletteColor(index, r, g, b);
  pal565[index] = lcd.swap565(r, g, b);
}

// ---------- Radar tuvali yalnızca radar ekranı açıkken bellekte durur (5.58) ----------
// Tuval 480 x 480, 4 bit = 115.200 bayt ve hız için İÇ bellekten alınır. Eskiden açılışta ayrılıp hiç bırakılmazdı:
// radar açık olmasa da iç belleğin üçte birini tutuyor, HTTPS indirmesi sırasında boş iç bellek 28 kB'a iniyor ve
// ses gibi iç bellek isteyen bir iş aynı ana gelince cihaz yeniden başlıyordu (kartta görüldü, 5.57). Artık radar
// ekranına girerken ayrılır, çıkarken bırakılır. İç bellekte tuvalden sonra RADAR_CANVAS_RESERVE kadar yer kalmıyorsa
// tuval PSRAM'den alınır (tarama biraz yavaşlar, cihaz ayakta kalır). 800x480 ekranda radar hep görünür: bırakılmaz.
const size_t RADAR_CANVAS_BYTES = 480 * 480 / 2, RADAR_CANVAS_RESERVE = 64 * 1024;
static bool     radarCanvasInPsram = false;
static uint32_t radarCanvasAllocs = 0;
static void     setupPalette();

static bool radarCanvasEnsure() {
  if (radarCanvas.getBuffer() != nullptr) return true;
  const size_t block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  bool psram = block < RADAR_CANVAS_BYTES + RADAR_CANVAS_RESERVE;
  radarCanvas.setPsram(psram);
  if (!radarCanvas.createSprite(480, 480)) {
    psram = !psram;                                     // öteki bellekte dene
    radarCanvas.setPsram(psram);
    if (!radarCanvas.createSprite(480, 480)) {
      Serial.println("HATA: radar tuvali icin bellek ayrilamadi");
      return false;
    }
  }
  radarCanvasInPsram = psram;
  radarCanvasAllocs++;
  setupPalette();
  Serial.printf("Radar tuvali ayrildi (%s); ic bos %u, en buyuk blok %u\n", psram ? "PSRAM: ic bellekte yer azdi" : "ic bellek",
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
  return true;
}

static void radarCanvasFree() {
  if (splitScreen || radarCanvas.getBuffer() == nullptr) return;
  radarCanvas.deleteSprite();                           // (palet silinmez; çizim çağrıları boş tuvalde kırpılır)
}

static void setupPalette() {                            // (tema değişince yeniden çağrılır; palet bir kez kurulur)
  static bool made = false;
  if (!made) { radarCanvas.createPalette(); made = true; }
  setPaletteEntry(C_BLACK,  0,   0,   0);
  setPaletteEntry(C_GRID,   0,   45,  10);
  setPaletteEntry(C_DIM,    0,   90,  18);
  setPaletteEntry(C_GREEN,  0,   180, 25);
  setPaletteEntry(C_BRIGHT, 0,   255, 35);
  for (int i = 0; i < TRAIL_SHADES; i++) {
    setPaletteEntry(C_TRAIL + i, 0, 18 + i * 18, 0);
  }
  setPaletteEntry(C_WHITE,  255, 255, 255);
  setPaletteEntry(C_YELLOW, 255, 220, 0);
  setPaletteEntry(C_BLUE,   0,   180, 255);
  setPaletteEntry(C_RED,    255, 60,  60);
}

static void radialLine(float angleDeg, float r1, float r2, int col) {
  const float rad = (angleDeg - 90) * DEG_TO_RAD;
  const float c = cosf(rad) * X_CORR, s = sinf(rad) * Y_CORR;
  radarCanvas.drawLine(CX + (int)lroundf(c * r1), CY + (int)lroundf(s * r1),
                       CX + (int)lroundf(c * r2), CY + (int)lroundf(s * r2), col);
}

static void drawGrid() {
  radarCanvas.fillSprite(C_BLACK);
  for (int d = -240; d <= 240; d += 40) {
    const int x = CX + rxCorr(d);
    if (x >= RADAR_X && x <= RADAR_X + RADAR_W) {
      radarCanvas.drawFastVLine(x, RADAR_Y, RADAR_H, C_GRID);
    }
    const int y = CY + ryCorr(d);
    if (y >= RADAR_Y && y <= RADAR_Y + RADAR_H) {
      radarCanvas.drawFastHLine(RADAR_X, y, RADAR_W, C_GRID);
    }
  }
  radarCanvas.drawRect(RADAR_X, RADAR_Y, RADAR_W, RADAR_H, C_GREEN);
}

static void drawSweep() {
  // Sönümlenen iz: merkezden çıkan ince üçgenler, eskiden yeniye parlaklaşır.
  // (fillEllipseArc kullanılmıyor: o, dilim başına on binlerce pikseli tek tek
  // sınadığı için ESP32'de kareyi çok yavaşlatıyor.)
  const int   N = TRAIL_SHADES * 2;                     // ton başına iki üçgen
  const float w = TRAIL_WIDTH_DEG / N;
  int px[N + 1], py[N + 1];
  for (int k = 0; k <= N; k++) {
    const float a = (sweepAngle - 90.0f - k * w) * DEG_TO_RAD;
    px[k] = CX + (int)lroundf(cosf(a) * R * X_CORR);
    py[k] = CY + (int)lroundf(sinf(a) * R * Y_CORR);
  }
  for (int k = N - 1; k >= 0; k--) {
    radarCanvas.fillTriangle(CX, CY, px[k], py[k], px[k + 1], py[k + 1],
                             C_TRAIL + (TRAIL_SHADES - 1 - k / 2));
  }
  const float rad = (sweepAngle - 90) * DEG_TO_RAD;
  const int sx = CX + (int)lroundf(cosf(rad) * R * X_CORR);
  const int sy = CY + (int)lroundf(sinf(rad) * R * Y_CORR);
  radarCanvas.drawLine(CX, CY, sx, sy, C_BRIGHT);
  radarCanvas.drawLine(CX + 1, CY, sx + 1, sy, C_BRIGHT);
}

// Kalın dış çerçeve (yarıçap R+4 .. R+7): satır satır doldurulur. Her satırın
// uç noktaları bir kez hesaplanır; ekran yönü değişince (ringReady) yenilenir.
static void drawOuterRing() {
  const int rIn = R + 4, rOut = R + 7;
  static int16_t outerX[R + 8], innerX[R + 8];          // satır |y| = 0 .. rOut
  const float ryOut = rOut * Y_CORR, ryIn = rIn * Y_CORR;
  const int rows = (int)ryOut;                          // çizilecek son satır
  if (!ringReady) {
    for (int y = 0; y <= rOut; y++) {
      const float fo = 1.0f - (y * y) / (ryOut * ryOut);
      outerX[y] = (int16_t)lroundf(X_CORR * rOut * sqrtf(fo > 0 ? fo : 0));
      if (y < ryIn) {
        const float fi = 1.0f - (y * y) / (ryIn * ryIn);
        innerX[y] = (int16_t)lroundf(X_CORR * rIn * sqrtf(fi > 0 ? fi : 0));
      } else {
        innerX[y] = -1;                                 // bu satırda iç boşluk yok
      }
    }
    ringReady = true;
  }
  for (int y = 0; y <= rows; y++) {
    const int xo = outerX[y], xi = innerX[y];
    for (int side = 0; side < 2; side++) {              // üst ve alt yarı
      const int yy = side ? CY + y : CY - y;
      if (xi < 0) {
        radarCanvas.drawFastHLine(CX - xo, yy, 2 * xo + 1, C_BRIGHT);
      } else {
        radarCanvas.drawFastHLine(CX - xo, yy, xo - xi + 1, C_BRIGHT);
        radarCanvas.drawFastHLine(CX + xi, yy, xo - xi + 1, C_BRIGHT);
      }
      if (y == 0) break;
    }
  }
}

static void drawRings() {
  for (int k = 1; k <= 4; k++) {                        // %20, 40, 60, 80
    const int r = R * k / 5;
    radarCanvas.drawEllipse(CX, CY, rxCorr(r), ryCorr(r), C_GREEN);
  }
  radarCanvas.drawEllipse(CX, CY, rxCorr(R), ryCorr(R), C_BRIGHT);
  drawOuterRing();
}

static void drawCrossLines() {
  radarCanvas.drawFastHLine(CX - rxCorr(R), CY, rxCorr(R) * 2, C_BRIGHT);
  radarCanvas.drawFastVLine(CX, CY - ryCorr(R), ryCorr(R) * 2, C_BRIGHT);

  for (int k = 0; k < 5; k++) {                         // halkaların ortası
    const int d = R * (2 * k + 1) / 10;
    radarCanvas.drawFastVLine(CX + rxCorr(d), CY - 7, 14, C_BRIGHT);
    radarCanvas.drawFastVLine(CX - rxCorr(d), CY - 7, 14, C_BRIGHT);
    radarCanvas.drawFastHLine(CX - 7, CY + ryCorr(d), 14, C_BRIGHT);
    radarCanvas.drawFastHLine(CX - 7, CY - ryCorr(d), 14, C_BRIGHT);
  }
  for (int a = 30; a < 360; a += 30) {
    if (a % 90 == 0) continue;
    radialLine(a, 0, R, C_DIM);
  }
}

static void drawDistanceLabels() {
  char buf[12];
  radarCanvas.setTextDatum(middle_center);
  radarCanvas.setTextSize(1);
  radarCanvas.setTextColor(C_BRIGHT, C_BLACK);
  for (int k = 1; k <= 4; k++) {
    const int r = ryCorr(R * k / 5);
    // En dıştaki etiket açı rakamlarıyla çakışmasın diye halkanın içine yazılır
    const int off = (k == 4) ? r - 9 : r + 9;
    snprintf(buf, sizeof(buf), "%d%s", (int)lroundf(rangeInUnit() * k / 5.0f), unitDist ? "nm" : "km");
    radarCanvas.drawString(buf, CX + 20, CY - off);
    radarCanvas.drawString(buf, CX + 20, CY + off);
  }
  radarCanvas.drawString("0", CX + 15, CY + 12);
}

static void drawAngleScale() {
  for (int a = 0; a < 360; a++) {
    int len = 4;
    if (a % 10 == 0)     len = 13;
    else if (a % 5 == 0) len = 8;
    radialLine(a, R - len, R, C_BRIGHT);
  }
  radarCanvas.setTextColor(C_BRIGHT, C_BLACK);
  radarCanvas.setTextSize(2);
  radarCanvas.setTextDatum(middle_center);
  for (int a = 0; a < 360; a += 30) {
    const float rad = (a - 90) * DEG_TO_RAD;
    radarCanvas.drawNumber(a, CX + (int)lroundf(cosf(rad) * (R - 28) * X_CORR),
                              CY + (int)lroundf(sinf(rad) * (R - 28) * Y_CORR));
  }
}

// ----- Hedefler -----
static int altitudeColorIndex(int altitudeFt) {
  if (altitudeFt == ALT_UNKNOWN) return C_RED;
  if (altitudeFt >= 30000)       return C_BLUE;
  if (altitudeFt >= 10000)       return C_BRIGHT;
  return C_YELLOW;
}

// Hedefin görünümü. "Tarama açığa çıkarma" efekti: hedef, çizgi üzerinden
// geçince etiketiyle belirir; bir süre sonra etiketi kalkar, solar (içi boş
// çizilir) ve çizgi yeniden gelene kadar kaybolur. Süreler etiket ayarına bağlı.
enum { T_HIDDEN = 0, T_LABELED, T_PLAIN, T_FADED };

uint32_t frameMs = 0;                     // çizilen karenin zamanı (millis)
const float MAX_PREDICT_S = 45.0f;        // konum en çok bu kadar ileri tahmin edilir

// Uçakların o karedeki durumu; updateLive() doldurur
int16_t liveX[MAX_PLANES], liveY[MAX_PLANES];   // tuvaldeki yeri
uint8_t liveState[MAX_PLANES];                  // T_...

static void updateLive() {
  // Tarama çizgisinin kaç derece gerisine kadar: etiketli / parlak / görünür
  // LONG: turun büyük bölümünde etiketli; çizgi gelmeden hemen önce kısa bir an kaybolur
  float labelDeg = 320.0f, fadeDeg = 320.0f, hideDeg = 345.0f;
  if (labelMode == LABELS_SHORT) { labelDeg = 60.0f; fadeDeg = 200.0f; hideDeg = 260.0f; }

  const float kx = R * X_CORR / rangeKm, ky = R * Y_CORR / rangeKm;

  for (int i = 0; i < planeCount; i++) {
    const AircraftPoint& p = planes[i];
    if (!planeMatchesFilter(p) && i != trackIdx) {
      liveState[i] = T_HIDDEN;
      continue;
    }
    const float b = p.bearingDeg * DEG_TO_RAD;
    float x = p.distanceKm * sinf(b);                   // km, doğuya
    float y = p.distanceKm * cosf(b);                   // km, kuzeye

    // Akıcı hareket: bildirilen konumdan bu yana hız ve rota ile gidilen yol
    if (smoothMotion && !p.onGround && p.trackDeg >= 0 && p.speedKt > 30) {
      int32_t dtMs = (int32_t)(frameMs - p.dataMs);
      if (dtMs < 0) dtMs = 0;                           // işaretsiz taşmayı engelle (45 sn sıçrama düzeltmesi)
      const float ageS = p.posAgeS < 900.0f ? p.posAgeS : 0.0f;
      float t = (float)dtMs / 1000.0f + ageS;
      if (t > MAX_PREDICT_S) t = MAX_PREDICT_S;
      if (t > 0) {
        const float km = p.speedKt * 0.000514444f * t;  // knot -> km/sn
        const float tr = p.trackDeg * DEG_TO_RAD;
        x += km * sinf(tr);
        y += km * cosf(tr);
      }
    }

    liveX[i] = (int16_t)(CX + (int)lroundf(x * kx));
    liveY[i] = (int16_t)(CY - (int)lroundf(y * ky));

    int state;
    if (x * x + y * y > rangeKm * rangeKm) {
      state = T_HIDDEN;                                 // menzilin dışına çıktı
    } else if (i == trackIdx || labelMode == LABELS_ALWAYS) {
      state = T_LABELED;                                // izlenen uçak hiç kaybolmaz
    } else {
      float bearing = atan2f(x, y) / DEG_TO_RAD;
      if (bearing < 0) bearing += 360.0f;
      const float age = angleBehindSweep(sweepAngle, bearing);
      if (age > hideDeg)        state = T_HIDDEN;
      else if (age < labelDeg)  state = T_LABELED;
      else if (age <= fadeDeg)  state = T_PLAIN;
      else                      state = T_FADED;
    }
    liveState[i] = (uint8_t)state;
  }
}

// İz noktaları: tarama efektinden bağımsız, hep görünür. Veri güncellemeleri
// arasında değişmedikleri için ekrana kopyalama mantığını etkilemezler.
static void drawAircraftTrails() {
  if (!showTrails) return;
  const float kx = R * X_CORR / rangeKm, ky = R * Y_CORR / rangeKm;
  const float r2 = rangeKm * rangeKm;
  for (int i = 0; i < planeCount; i++) {
    if (!planeMatchesFilter(planes[i]) && i != trackIdx) continue;
    const Trail& t = trails[i];
    for (int k = 0; k < t.n; k++) {
      if (t.x[k] * t.x[k] + t.y[k] * t.y[k] > r2) continue;
      radarCanvas.fillRect(CX + (int)lroundf(t.x[k] * kx) - 1, CY - (int)lroundf(t.y[k] * ky) - 1, 2, 2, C_GREEN);
    }
  }
}

static void drawTargets() {
  char buf[16];
  for (int i = 0; i < planeCount; i++) {
    const int state = liveState[i];
    if (state == T_HIDDEN) continue;

    const AircraftPoint& p = planes[i];
    const bool emg = squawkEmergency(p.squawk, p.emergency);
    const int col = emg ? C_RED : altitudeColorIndex(p.altitudeFt);
    const int x = liveX[i], y = liveY[i];

    int size = 4;
    if (p.altitudeFt != ALT_UNKNOWN && p.altitudeFt > 30000) size = 5;
    if (p.distanceKm < rangeKm * 0.2f) size = 6;

    if (state == T_FADED) {
      radarCanvas.drawCircle(x, y, size, col);
      continue;
    }
    if (p.src != AC_SRC_ADSB) {                         // planör: baklava; balon: halka ve sepeti (66_planor_balon.ino)
      xtDrawSymbol(x, y, p.src, col, i == trackIdx);
      if (state == T_LABELED) {
        radarCanvas.setTextDatum(top_left);
        radarCanvas.setTextSize(1);
        radarCanvas.setTextColor(C_WHITE, C_BLACK);
        radarCanvas.drawString(p.flight, x + 9, y - 12);
        if (!splitScreen && p.altitudeFt != ALT_UNKNOWN) {
          fmtAltitude(buf, sizeof(buf), p.altitudeFt);
          radarCanvas.setTextColor(C_BRIGHT, C_BLACK);
          radarCanvas.drawString(buf, x + 9, y - 2);
        }
      }
      continue;
    }
    if (p.coasting) {                                   // tahmini konum: içi boş çift halka
      radarCanvas.drawCircle(x, y, size, col);
      radarCanvas.drawCircle(x, y, size - 2, col);
    } else {
      radarCanvas.fillCircle(x, y, size, col);
    }
    radarCanvas.drawCircle(x, y, size + 2, C_DIM);
    if (i == trackIdx) {                                // izlenen uçak: beyaz çift halka
      radarCanvas.drawCircle(x, y, size + 5, C_WHITE);
      radarCanvas.drawCircle(x, y, size + 6, C_WHITE);
    }

    if (p.trackDeg >= 0) {                              // uçuş yönü çizgisi
      const float tr = (p.trackDeg - 90) * DEG_TO_RAD;
      radarCanvas.drawLine(x, y, x + (int)lroundf(cosf(tr) * 13 * X_CORR),
                                 y + (int)lroundf(sinf(tr) * 13 * Y_CORR), col);
    }

    if (emg && state != T_LABELED) {                    // acil durum: kod her zaman yazılır
      radarCanvas.setTextDatum(top_left);
      radarCanvas.setTextSize(1);
      radarCanvas.setTextColor(C_RED, C_BLACK);
      radarCanvas.drawString(p.squawk[0] ? p.squawk : "SOS", x + 9, y - 12);
    }
    if (state == T_LABELED) {
      radarCanvas.setTextDatum(top_left);
      radarCanvas.setTextSize(1);
      radarCanvas.setTextColor(emg ? C_RED : C_WHITE, C_BLACK);
      radarCanvas.drawString(p.flight[0] ? p.flight : "UNKNOWN", x + 9, y - 12);
      if (!splitScreen && p.altitudeFt != ALT_UNKNOWN) { // liste görünmüyorsa irtifa da
        if (p.onGround) snprintf(buf, sizeof(buf), "GND");
        else            fmtAltitude(buf, sizeof(buf), p.altitudeFt);
        radarCanvas.setTextColor(C_BRIGHT, C_BLACK);
        radarCanvas.drawString(buf, x + 9, y - 2);
      }
    }
  }
}

// Radarda (x, y) noktasına en yakın görünür uçak; 26 piksel içinde yoksa -1
static int planeAt(int x, int y) {
  int best = -1, bestD2 = 26 * 26;
  for (int i = 0; i < planeCount; i++) {
    if (liveState[i] == T_HIDDEN) continue;
    const int dx = liveX[i] - x, dy = liveY[i] - y;
    const int d2 = dx * dx + dy * dy;
    if (d2 <= bestD2) { bestD2 = d2; best = i; }
  }
  return best;
}

// ----- Köşelerdeki göstergeler -----
static bool statusFetching = false;     // bu karede "UPDATING" gösteriliyor mu?

static void drawStatus() {                              // sol üst köşe
  char buf[24];
  radarCanvas.setTextDatum(top_left);
  radarCanvas.setTextSize(2);
  if (apiOk) {
    radarCanvas.setTextColor(C_GREEN, C_BLACK);
    radarCanvas.drawString(sourceName, 12, 10);         // veri kaynağı
    int shown = 0;
    for (int i = 0; i < planeCount; i++) if (planeMatchesFilter(planes[i])) shown++;
    if (radarFilter == RFILT_ALL) {
      snprintf(buf, sizeof(buf), "AC: %d", planeCount);
      radarCanvas.setTextColor(C_BRIGHT, C_BLACK);
    } else {
      snprintf(buf, sizeof(buf), "%s:%d", RFILT_LABEL[radarFilter], shown);
      radarCanvas.setTextColor(C_YELLOW, C_BLACK);
    }
    radarCanvas.drawString(buf, 12, 32);
  } else if (!wifiOk) {
    radarCanvas.setTextColor(C_RED, C_BLACK);
    radarCanvas.drawString("NO WIFI", 12, 10);
  } else if (!haveResult) {                             // ilk cevap bekleniyor
    radarCanvas.setTextColor(C_DIM, C_BLACK);
    radarCanvas.drawString("CONNECTING", 12, 10);
  } else {
    radarCanvas.setTextColor(C_RED, C_BLACK);
    radarCanvas.drawString("NO API", 12, 10);
    if (apiError == ERR_JSON)  snprintf(buf, sizeof(buf), "BAD DATA");
    else if (apiError > 0)     snprintf(buf, sizeof(buf), "HTTP %d", apiError);
    else                       snprintf(buf, sizeof(buf), "NET ERR");
    radarCanvas.drawString(buf, 12, 32);                // hatanın nedeni
  }
  if (acEmgActive) {                                    // acil durum uçağı (UPDATING yerine)
    radarCanvas.setTextColor(C_RED, C_BLACK);
    radarCanvas.drawString(acEmgText, 12, 54);
  } else if (statusFetching) {
    radarCanvas.setTextColor(C_DIM, C_BLACK);
    radarCanvas.drawString("UPDATING", 12, 54);
  }
  if (msgUnread() > 0 || meshUnread > 0) {              // başka moddan gelen mesajlar
    radarCanvas.setTextSize(1);
    radarCanvas.setTextColor(C_YELLOW, C_BLACK);
    if (msgUnread() > 0) { snprintf(buf, sizeof(buf), "APRS %d", msgUnread() > 99 ? 99 : msgUnread()); radarCanvas.drawString(buf, 12, 76); }
    if (meshUnread > 0)  { snprintf(buf, sizeof(buf), "MESH %d", meshUnread > 99 ? 99 : (int)meshUnread); radarCanvas.drawString(buf, 12, 88); }
  }
}

static void drawCompass() {                             // sol alt köşe
  const int ccx = 50, ccy = 427;
  radarCanvas.drawCircle(ccx, ccy, 17, C_DIM);
  radarCanvas.drawCircle(ccx, ccy, 18, C_GRID);

  radarCanvas.fillTriangle(ccx, ccy - 16, ccx - 5, ccy - 4, ccx + 5, ccy - 4, C_BRIGHT);
  radarCanvas.drawTriangle(ccx, ccy - 16, ccx - 5, ccy - 4, ccx + 5, ccy - 4, C_WHITE);
  radarCanvas.fillTriangle(ccx, ccy + 16, ccx - 5, ccy + 4, ccx + 5, ccy + 4, C_DIM);
  radarCanvas.fillTriangle(ccx - 16, ccy, ccx - 4, ccy - 5, ccx - 4, ccy + 5, C_DIM);
  radarCanvas.fillTriangle(ccx + 16, ccy, ccx + 4, ccy - 5, ccx + 4, ccy + 5, C_DIM);
  radarCanvas.fillCircle(ccx, ccy, 2, C_BRIGHT);
  radarCanvas.drawCircle(ccx, ccy, 4, C_DIM);

  radarCanvas.setTextDatum(middle_center);
  radarCanvas.setTextSize(1);
  radarCanvas.setTextColor(C_BRIGHT, C_BLACK);
  radarCanvas.drawString("N", ccx, ccy - 29);
  radarCanvas.setTextColor(C_DIM, C_BLACK);
  radarCanvas.drawString("S", ccx, ccy + 29);
  radarCanvas.drawString("W", ccx - 29, ccy);
  radarCanvas.drawString("E", ccx + 29, ccy);
}

static void drawRangeBars() {                           // sağ üst: mesafe dağılımı
  const int bins = 5;
  int counts[bins] = {0};
  for (int i = 0; i < planeCount; i++) {
    if (!planeMatchesFilter(planes[i])) continue;
    int bin = (int)(planes[i].distanceKm / (rangeKm / bins));
    if (bin < 0) bin = 0;
    if (bin >= bins) bin = bins - 1;
    counts[bin]++;
  }

  const int startX = 395, baseY = 62, barW = 10, barGap = 14;
  const int tickH = 3, tickGap = 2, maxTicks = 8;
  char buf[8];

  radarCanvas.setTextDatum(top_left);
  radarCanvas.setTextSize(1);
  radarCanvas.setTextColor(C_GREEN, C_BLACK);
  radarCanvas.drawString("RANGE AC", startX, 12);

  for (int b = 0; b < bins; b++) {
    const int x = startX + b * barGap;
    const int c = counts[b] > maxTicks ? maxTicks : counts[b];
    for (int t = 0; t < c; t++) {
      radarCanvas.fillRect(x, baseY - t * (tickH + tickGap), barW, tickH, C_BRIGHT);
    }
    radarCanvas.drawFastHLine(x, baseY + 7, barW, C_GRID);
  }

  radarCanvas.setTextDatum(top_center);                 // 1., 3. ve 5. dilim
  for (int b = 0; b < bins; b += 2) {
    snprintf(buf, sizeof(buf), "%d", (int)lroundf(rangeInUnit() * (b + 1) / (float)bins));
    radarCanvas.drawString(buf, startX + b * barGap + barW / 2, baseY + 14);
  }
}

static void drawSweepIndicator() {                      // sağ alt: tarama açısı
  const int hx = 430, hy = 420;
  char buf[8];

  radarCanvas.drawCircle(hx, hy, 28, C_GRID);
  radarCanvas.drawCircle(hx, hy, 29, C_DIM);

  const float a = (sweepAngle - 90) * DEG_TO_RAD;
  const int tipX = hx + (int)lroundf(cosf(a) * 23);
  const int tipY = hy + (int)lroundf(sinf(a) * 23);
  radarCanvas.fillTriangle(tipX, tipY,
                           hx + (int)lroundf(cosf(a + 2.45f) * 10), hy + (int)lroundf(sinf(a + 2.45f) * 10),
                           hx + (int)lroundf(cosf(a - 2.45f) * 10), hy + (int)lroundf(sinf(a - 2.45f) * 10),
                           C_BRIGHT);
  radarCanvas.drawLine(hx, hy, tipX, tipY, C_WHITE);
  radarCanvas.fillCircle(hx, hy, 3, C_BRIGHT);

  radarCanvas.setTextDatum(middle_center);
  radarCanvas.setTextSize(2);
  radarCanvas.setTextColor(C_BRIGHT, C_BLACK);
  snprintf(buf, sizeof(buf), "%03d", ((int)sweepAngle) % 360);
  radarCanvas.drawString(buf, hx, hy + 42);

  radarCanvas.setTextSize(1);
  radarCanvas.setTextColor(C_GREEN, C_BLACK);
  radarCanvas.drawString("SWEEP", hx, hy - 38);
}

static void drawRadarFrame() {
  statusFetching = fetchInProgress;
  updateLive();
  drawGrid();
  drawSweep();
  drawRings();
  drawCrossLines();
  drawDistanceLabels();
  drawAngleScale();
  drawAircraftTrails();
  drawTargets();
  stDrawRadar();                          // izlenen balonun izi, patlama noktası, tahmini iniş (67_balon_takip.ino);
                                          // hedeflerden SONRA: etiketler iniş nişanını örtmesin
  drawStatus();
  stDrawRadarStatus();                    // izlenen balonun durum satırı, alt kenarda (67_balon_takip.ino)
  drawCompass();
  drawRangeBars();
  drawSweepIndicator();
}

// ----- Tuvalden ekrana: yalnızca değişen bölgeler -----
static bool     needFullPush = true;        // bir sonraki karede tüm tuval kopyalansın
static float    shownSweep = 0;             // ekrandaki tarama açısı
static uint8_t  shownState[MAX_PLANES];     // hedeflerin ekrandaki durumu
static int16_t  shownX[MAX_PLANES], shownY[MAX_PLANES];   // ve yeri
static uint32_t shownStatus = 0;            // sol üst köşenin ekrandaki hâli

// Tuvalin yalnızca verilen dikdörtgenini ekrana kopyalar. 4 bitlik pikseller
// küçük bir şerit tamponunda palet tablosuyla RGB565'e çevrilip ekrana yazılır
// (kütüphanenin genel amaçlı palet kopyasından birkaç kat hızlıdır).
//
// Ekran yönü burada elle uygulanır: şeritler her zaman ekranın fiziksel
// satırları boyunca yazılır, tuval ise dönük sırayla okunur. Böylece ekran yan
// dönükken de PSRAM'e yazma satır satır kalır. Çağrılırken lcd döndürülmemiş
// (rotation 0) olmalıdır; bunu presentRadar() ayarlar.
static void pushRect(int x, int y, int w, int h) {
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > 480) w = 480 - x;
  if (y + h > 480) h = 480 - y;
  if (w <= 0 || h <= 0) return;

  int px0, py0, pw, ph;       // dikdörtgenin ekrandaki (fiziksel) karşılığı
  int ax, ay;                 // fiziksel sol üst köşeye denk gelen tuval pikseli
  int ux, uy, vx, vy;         // fiziksel x / y bir artınca tuvalde gidilen yön
  switch (displayRotation) {
    case 1:  px0 = 480 - y - h; py0 = x;           pw = h; ph = w;
             ax = x;         ay = y + h - 1; ux = 0;  uy = -1; vx = 1;  vy = 0;  break;
    case 2:  px0 = 480 - x - w; py0 = 480 - y - h; pw = w; ph = h;
             ax = x + w - 1; ay = y + h - 1; ux = -1; uy = 0;  vx = 0;  vy = -1; break;
    case 3:  px0 = y;           py0 = 480 - x - w; pw = h; ph = w;
             ax = x + w - 1; ay = y;         ux = 0;  uy = 1;  vx = -1; vy = 0;  break;
    default: px0 = x;           py0 = y;           pw = w; ph = h;
             ax = x;         ay = y;         ux = 1;  uy = 0;  vx = 0;  vy = 1;  break;
  }

  const int STRIP_ROWS = 8;
  static uint16_t strip[480 * STRIP_ROWS];
  const uint8_t* canvas = (const uint8_t*)radarCanvas.getBuffer();
  if (canvas == nullptr) return;                        // (5.58: tuval yalnızca radar ekranı açıkken var)
  const int stride = 480 / 2;                           // satır başına bayt (4 bit/piksel)

  for (int row = 0; row < ph; row += STRIP_ROWS) {
    const int n = (ph - row < STRIP_ROWS) ? ph - row : STRIP_ROWS;
    uint16_t* dst = strip;
    for (int r = 0; r < n; r++) {
      int cx = ax + (row + r) * vx;                     // bu fiziksel satırın ilk tuval pikseli
      int cy = ay + (row + r) * vy;
      for (int i = 0; i < pw; i++) {
        const uint8_t b = canvas[cy * stride + (cx >> 1)];        // çift x: üst 4 bit
        *dst++ = pal565[(cx & 1) ? (b & 0x0F) : (b >> 4)];
        cx += ux;
        cy += uy;
      }
    }
    lcd.pushImage(px0, py0 + row, pw, n, strip);
  }
}

// a0..a1 derece (a1 >= a0) arasındaki daire diliminin sınır kutusunu kopyalar
static void pushSector(float a0, float a1) {
  if (a1 - a0 >= 360.0f) {
    pushRect(0, 0, 480, 480);
    return;
  }
  const float rr = R + 2;
  float minX = 0, maxX = 0, minY = 0, maxY = 0;         // merkez her zaman içinde
  // Dilimin iki ucu ve aradaki eksen yönleri (0, 90, 180, 270 ...)
  float a = a0;
  for (;;) {
    const float rad = a * DEG_TO_RAD;
    const float px = sinf(rad) * rr * X_CORR;
    const float py = -cosf(rad) * rr * Y_CORR;
    if (px < minX) minX = px;
    if (px > maxX) maxX = px;
    if (py < minY) minY = py;
    if (py > maxY) maxY = py;
    if (a >= a1) break;
    float next = floorf(a / 90.0f) * 90.0f + 90.0f;     // sıradaki eksen
    a = (next < a1) ? next : a1;
  }
  const int pad = 3;
  const int x0 = CX + (int)floorf(minX) - pad, x1 = CX + (int)ceilf(maxX) + pad;
  const int y0 = CY + (int)floorf(minY) - pad, y1 = CY + (int)ceilf(maxY) + pad;
  pushRect(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
}

static uint32_t statusSignature() {
  uint32_t s = (uint32_t)planeCount << 8;
  if (apiOk)          s |= 1;
  if (wifiOk)         s |= 2;
  if (haveResult)     s |= 4;
  if (statusFetching) s |= 8;
  if (acEmgActive)    s |= 16;
  s |= ((uint32_t)(radarFilter & 7) << 5);
  uint32_t emgHash = 0;
  if (acEmgActive) for (const char* p = acEmgText; *p; p++) emgHash = emgHash * 31u + (uint8_t)*p;
  const uint32_t unread = ((uint32_t)(msgUnread() & 0xFF) << 16) ^ ((uint32_t)(meshUnread & 0xFF) << 24);
  return s ^ ((uint32_t)apiError << 20) ^ (uint32_t)(uintptr_t)sourceName ^ unread ^ emgHash ^ stStatusHash();   // (balonun durum satırı dahil)
}

// Bir hedefin kapladığı alanı kopyalar: nokta, halkalar ve yön çizgisi; etiketli veya acil durumsa yazısı da
static void pushTarget(int x, int y, int state, bool emg) {
  if (state == T_HIDDEN) return;
  pushRect(x - 15, y - 15, (state == T_LABELED || emg) ? 88 : 31, 31);
}

// drawRadarFrame() ile çizilen tuvali ekrana yansıtır
static void presentRadar() {
  lcd.setRotation(0);                     // pushRect yönü kendisi uygular
  if (needFullPush) {
    pushRect(0, 0, 480, 480);
    needFullPush = false;
  } else {
    // 1) Tarama izi: eski izin kuyruğundan yeni çizginin ucuna kadar olan dilim
    const float advance = fmodf(sweepAngle - shownSweep + 360.0f, 360.0f);
    pushSector(shownSweep - TRAIL_WIDTH_DEG - 1.0f, shownSweep + advance + 1.0f);

    // 2) Sağ alttaki tarama göstergesi
    pushRect(396, 374, 70, 100);

    // 3) Görünümü ya da yeri değişen hedefler: eski yeri temizlenir, yenisi yazılır
    for (int i = 0; i < planeCount; i++) {
      const int state = liveState[i];
      if (state == shownState[i] && (state == T_HIDDEN || (liveX[i] == shownX[i] && liveY[i] == shownY[i]))) continue;
      const bool emg = squawkEmergency(planes[i].squawk, planes[i].emergency);
      pushTarget(shownX[i], shownY[i], shownState[i], emg);
      pushTarget(liveX[i], liveY[i], state, emg);
    }

    // 4) Sol üstteki durum yazıları (acil durum metni + APRS/MESH rozetleri dahil)
    if (statusSignature() != shownStatus) {
      pushRect(8, 6, 196, 98);
      pushRect(96, 462, 288, 14);         // alt kenardaki balon durum satırı
    }
  }

  lcd.setRotation(displayRotation);       // diğer sayfalar kütüphanenin döndürmesini kullanır

  shownSweep = sweepAngle;
  for (int i = 0; i < planeCount; i++) {
    shownState[i] = liveState[i];
    shownX[i] = liveX[i];
    shownY[i] = liveY[i];
  }
  shownStatus = statusSignature();
}

// ---------- Doğrudan ekrana çizilen sayfalar için yardımcılar ----------
static bool inRect(int px, int py, int x, int y, int w, int h) {
  return px >= x && px < x + w && py >= y && py < y + h;
}

// Çerçeveli düğme; "active" ise içi dolu çizilir
static void uiButton(int x, int y, int w, int h, const char* label, bool active) {
  lcd.fillRect(x, y, w, h, active ? green : (uint16_t)TFT_BLACK);
  lcd.drawRect(x, y, w, h, greenBright);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  lcd.setTextColor(active ? (uint16_t)TFT_BLACK : greenBright, active ? green : (uint16_t)TFT_BLACK);
  lcd.drawString(label, x + w / 2, y + h / 2);
}

// ---------- Bilgi paneli: yalnızca 800x480'de, radarın sağında ----------
static void drawAircraftList() {
  const int boxX = info.x + 10;
  const int boxW = info.w - 20;
  const int topY = info.y + 10;
  const int botY = info.y + info.locY - 10;
  char buf[24];

  lcd.fillRect(boxX, topY, boxW, botY - topY, TFT_BLACK);

  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(radarFilter == RFILT_ALL ? greenBright : (uint16_t)TFT_YELLOW, TFT_BLACK);
  if (radarFilter == RFILT_ALL) lcd.drawString("DETECTED AIRCRAFT", info.x + info.w / 2, topY + 2);
  else { snprintf(buf, sizeof(buf), "AIRCRAFT (%s)", RFILT_LABEL[radarFilter]); lcd.drawString(buf, info.x + info.w / 2, topY + 2); }

  // En yakın "rows" uçağı mesafeye göre sıralı seç (küçük ekleme sıralaması)
  int idx[16];
  int n = 0;
  const int maxRows = info.rows < 16 ? info.rows : 16;
  for (int i = 0; i < planeCount; i++) {
    if (!planeMatchesFilter(planes[i])) continue;
    int j = n;
    while (j > 0 && planes[i].distanceKm < planes[idx[j - 1]].distanceKm) j--;
    if (j >= maxRows) continue;
    if (n < maxRows) n++;
    for (int k = n - 1; k > j; k--) idx[k] = idx[k - 1];
    idx[j] = i;
  }

  if (n == 0) {
    lcd.setTextSize(info.textSize);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(planeCount == 0 ? "NO AIRCRAFT IN RANGE" : "NO MATCH FOR FILTER", info.x + info.w / 2, info.y + info.listTop + 16);
    return;
  }

  lcd.setTextDatum(top_left);
  lcd.setTextSize(info.textSize);

  int y = info.y + info.listTop;
  for (int row = 0; row < n; row++, y += info.rowH) {
    const AircraftPoint& p = planes[idx[row]];

    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.8s", p.flight[0] ? p.flight : "UNKNOWN");
    lcd.drawString(buf, boxX + info.colCall, y);

    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    fmtDistance(buf, sizeof(buf), p.distanceKm);
    lcd.drawString(buf, boxX + info.colDist, y);

    if (p.onGround)                      snprintf(buf, sizeof(buf), "GND");
    else if (p.altitudeFt != ALT_UNKNOWN) fmtAltitude(buf, sizeof(buf), p.altitudeFt);
    else                                 snprintf(buf, sizeof(buf), unitAlt ? "---m" : "---ft");
    lcd.drawString(buf, boxX + info.colAlt, y);

    fmtSpeed(buf, sizeof(buf), p.speedKt);
    lcd.drawString(buf, boxX + info.colSpd, y);

    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.5s", p.typeCode);
    lcd.drawString(buf, boxX + info.colType, y);

    uint8_t r, g, b;
    altitudeRGB(p.altitudeFt, r, g, b);
    lcd.fillCircle(boxX + info.colDot, y + 4 * info.textSize, info.dotR, uiRgb(r, g, b));

    lcd.drawFastHLine(boxX, y + info.lineDy, boxW, greenDark);
  }
}

static void drawLocationPanel() {
  const int boxY = info.y + info.locY;
  const int midX = info.x + info.w / 2;
  char buf[32];

  lcd.fillRect(info.x + 10, boxY, info.w - 20, 60, TFT_BLACK);
  lcd.drawFastHLine(info.x + 10, boxY - 10, info.w - 20, greenDark);

  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(homeName, midX, boxY);

  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.4f / %.4f", homeLat, homeLon);
  lcd.drawString(buf, midX, boxY + 32);
}

static void drawTimePanel() {
  const int boxY = info.y + info.timeY;
  const int midX = info.x + info.w / 2;
  char buf[12];

  lcd.fillRect(info.x + 18, boxY + 14, info.w - 36, 54, TFT_BLACK);
  lcd.drawFastHLine(info.x + 10, boxY - 17, info.w - 20, greenDark);

  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString("TIME:", midX, boxY - 7);

  // getLocalTime() saat henüz alınmadıysa saniyelerce bekletir; time() bekletmez
  const time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  if (t.tm_year > 120) snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
  else                 snprintf(buf, sizeof(buf), "--:--:--");

  lcd.setTextSize(5);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(buf, midX, boxY + 22);
}

static void drawInfoPanel() {
  lcd.fillRect(info.x, info.y, info.w, info.h, TFT_BLACK);
  lcd.drawRect(info.x, info.y, info.w, info.h, green);
  drawAircraftList();
  drawLocationPanel();
  drawTimePanel();
}

// ---------- Uçak listesi sayfası (480x480) ----------
// Satırlar parmakla seçilebilecek yükseklikte; satıra dokununca o uçağın
// ayrıntı sayfası açılır. Uçaklar yakından uzağa sıralıdır, < > sayfa değiştirir.
const int LIST_ROWS = 10, LIST_ROW_Y0 = 56, LIST_ROW_H = 32;
const int LB_Y = 8, LB_H = 40;                          // üst çubuktaki düğmeler
const int LB_RADAR_X = 8,   LB_RADAR_W = 92;
const int LB_PREV_X  = 108, LB_PREV_W  = 52;
const int LB_NEXT_X  = 320, LB_NEXT_W  = 52;
const int LB_MENU_X  = 380, LB_MENU_W  = 92;
const int LIST_FOOT_Y = 382;                            // konum ve saat

uint8_t listOrder[MAX_PLANES];        // uçak numaraları, yakından uzağa
int     listCount = 0;
int     listPage = 0;

static void sortPlanesByDistance() {
  listCount = 0;
  for (int i = 0; i < planeCount; i++) {                // küçük dizi: ekleme sıralaması
    if (!planeMatchesFilter(planes[i])) continue;
    int j = listCount++;
    while (j > 0 && planes[listOrder[j - 1]].distanceKm > planes[i].distanceKm) {
      listOrder[j] = listOrder[j - 1];
      j--;
    }
    listOrder[j] = (uint8_t)i;
  }
}

static int listPageCount() { return listCount > 0 ? (listCount + LIST_ROWS - 1) / LIST_ROWS : 1; }

static void drawListRows() {
  char buf[40];
  sortPlanesByDistance();
  if (listPage >= listPageCount()) listPage = listPageCount() - 1;
  if (listPage < 0) listPage = 0;
  const int first = listPage * LIST_ROWS;
  const int last  = (first + LIST_ROWS < listCount) ? first + LIST_ROWS : listCount;

  // Üst çubuğun ortası: hangi uçakların göründüğü ("1-10/38")
  const int midX = LB_PREV_X + LB_PREV_W + 2;
  lcd.fillRect(midX, LB_Y, LB_NEXT_X - midX - 2, LB_H, TFT_BLACK);
  if (listCount > 0) snprintf(buf, sizeof(buf), "%d-%d/%d", first + 1, last, listCount);
  else               snprintf(buf, sizeof(buf), radarFilter == RFILT_ALL ? "NO AIRCRAFT" : RFILT_LABEL[radarFilter]);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  lcd.setTextColor(radarFilter == RFILT_ALL ? greenBright : (uint16_t)TFT_YELLOW, TFT_BLACK);
  lcd.drawString(buf, 240, LB_Y + LB_H / 2);

  lcd.fillRect(MARGIN + 1, LIST_ROW_Y0 - 2, 468, LIST_ROWS * LIST_ROW_H + 2, TFT_BLACK);
  lcd.setTextDatum(top_left);
  for (int k = first; k < last; k++) {
    const AircraftPoint& p = planes[listOrder[k]];
    const int y = LIST_ROW_Y0 + (k - first) * LIST_ROW_H + 7;

    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.8s", p.flight[0] ? p.flight : "UNKNOWN");
    lcd.drawString(buf, 14, y);

    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    fmtDistance(buf, sizeof(buf), p.distanceKm);
    lcd.drawString(buf, 118, y);

    if (p.onGround)                      snprintf(buf, sizeof(buf), "GND");
    else if (p.altitudeFt != ALT_UNKNOWN) fmtAltitude(buf, sizeof(buf), p.altitudeFt);
    else                                 snprintf(buf, sizeof(buf), "---");
    lcd.drawString(buf, 192, y);

    fmtSpeed(buf, sizeof(buf), p.speedKt);
    lcd.drawString(buf, 290, y);

    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.4s", p.typeCode);
    lcd.drawString(buf, 376, y);

    uint8_t r, g, b;
    altitudeRGB(p.altitudeFt, r, g, b);
    lcd.fillCircle(454, y + 8, 6, uiRgb(r, g, b));

    lcd.drawFastHLine(12, y + LIST_ROW_H - 9, 456, greenDark);
  }
}

static void drawListFooter() {
  char buf[48];
  lcd.fillRect(MARGIN + 1, LIST_FOOT_Y, 468, 20, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.16s  %.3f / %.3f", homeName, homeLat, homeLon);
  lcd.drawString(buf, 240, LIST_FOOT_Y + 2);

  // getLocalTime() saat henüz alınmadıysa saniyelerce bekletir; time() bekletmez
  const time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  if (t.tm_year > 120) snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
  else                 snprintf(buf, sizeof(buf), "--:--:--");
  lcd.setTextSize(4);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(buf, 240, LIST_FOOT_Y + 32);
}

static void drawListPage() {
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(MARGIN, MARGIN, 470, 470, green);
  uiButton(LB_RADAR_X, LB_Y, LB_RADAR_W, LB_H, "RADAR", false);
  uiButton(LB_PREV_X,  LB_Y, LB_PREV_W,  LB_H, "<", false);
  uiButton(LB_NEXT_X,  LB_Y, LB_NEXT_W,  LB_H, ">", false);
  uiButton(LB_MENU_X,  LB_Y, LB_MENU_W,  LB_H, "MENU", false);
  drawListRows();
  drawListFooter();
}

// ============================================================================
// [6] DOKUNMATİK ARAYÜZ: menü, WiFi kurulumu, ekran klavyesi  (480x480 ekran)
// ============================================================================

// ---------- Çalışma modu ve harita ayarları ----------
// Cihaz üç moddan birinde çalışır: uçak radarı, APRS haritası ya da DMR izleme.
// Hangisi açıksa veriyi yalnızca o çeker (dahili bellek hepsine birden yetmez).
enum { MODE_RADAR = 0, MODE_APRS, MODE_DMR, MODE_SAT, MODE_HOME, MODE_MESH };     // MODE_HOME: açılış ekranı, hiçbir mod çalışmıyor
static uint8_t appMode = MODE_RADAR;
// Arka plan bağlantıları: açıksa APRS-IS / MESH (MQTT) hangi modda olunursa olunsun bağlı kalır, mesaj
// toplamayı ve yayını sürdürür. DMR modunda ikisi de bekler (orada iç bellek dardır).
// Ekran uykusu ve durum LED'i (HOME > SETTINGS > SCREEN & LED). Bu kartta arka ışık yazılımla kapatılamaz;
// "ekran kapalı" siyah ekran ve durmuş çizim demektir. Uykuda screen == SCR_SLEEP olur, sayfaların hepsi
// çizimini screen değerine göre yaptığından başka bir şey gerekmez.
const uint16_t  SLEEP_MIN[] = {0, 1, 5, 15, 30};          // dakika; 0: kapalı
const uint8_t   LED_LEVEL[] = {6, 24, 80};                // LOW / MEDIUM / HIGH (255 üzerinden)
static uint8_t  sleepIdx = 0, ledBright = 0;              // NVS: slp, ldb
static bool     ledStatus = true, ledMsg = true;          // NVS: lds, ldm
static uint32_t lastActivityMs = 0;                       // son dokunuş / BOOT basışı
static int      sleepPrevScreen = -1;                     // uyanınca dönülecek sayfa
// APRS acil durum alarmı (SCREEN & LED > EMERGENCY ALARM): Mic-E "Emergency" durumlu bir konum paketi
// gelince ekran açılır, LED kırmızı yanıp söner, hoparlörden uyarı çalar. İstasyonun sayfası açılınca
// ya da 10 dakika sonra susar; aynı istasyon için yarım saat içinde yeniden çalmaz.
static bool     emgAlarmOn = true;                        // NVS: emg (0 kapalı, 1 açık, 2 sessiz saatlerde de çalar)
static bool     emgInQuiet = false;
// Sesler (HOME > SETTINGS > SOUND)
static uint8_t  sndVol = 4;                               // 0 sessiz, 1..6 (NVS: svol)
static uint8_t  sndAprs = 1, sndMesh = 2;                 // mesaj sesi: 0 kapalı, 1..3 ton (NVS: sapr, smsh)
static bool     sndSat = true;                            // uydu geçiş uyarısının sesi (NVS: ssat)
static bool     sndClick = false;                         // dokunma sesi (NVS: sclk)
static uint8_t  sndQuiet = 0;                             // sessiz saatler: 0 yok, 1..3 hazır aralık (NVS: sqh)
static bool     emgActive = false;
static char     emgCall[10] = "";
static uint32_t emgStartMs = 0;
static bool     meshStoreDirty = false;                   // MESH mesajları değişti, dosyaya yazılacak
static uint8_t  bgAprs = 0, bgMesh = 0;                   // 0 kapalı, 1 bütün modlarda bağlı (NVS: bga, bgm)
static int      uiTitledScreen = -1, uiBadgeKey = -1;     // başlıklı sayfalarda sol üstteki "yeni mesaj" etiketi

const int MAP_ZOOM_MIN = 6, MAP_ZOOM_MAX = 13;
static int     mapZoom   = 9;                         // OSM yakınlık düzeyi
static uint8_t mapDimIdx = 2;                         // MAP_DIM içindeki sıra
static const uint8_t MAP_DIM[4] = {100, 70, 50, 35};  // harita parlaklığı (%)
static bool    aprsLabels  = true;                    // haritada çağrı işareti yazıları
static bool    rfLinksMap  = false;                   // haritada RF bağlantı çizgileri (72_rf_baglanti.ino; NVS "rflmap")
static uint8_t aprsKeepIdx = 1;                       // APRS_KEEP_H içindeki sıra
static const uint8_t APRS_KEEP_H[4] = {1, 3, 6, 12};  // duyulmayan istasyon kaç saat tutulur

// DMR izleme: hangi konuşma grupları gösterilsin
const int DMR_TG_SLOTS = 5;
static bool     dmrTurkey = true;                     // numarası 286 ile başlayan gruplar (Türkiye)
static uint32_t dmrTg[DMR_TG_SLOTS] = {0, 0, 0, 0, 0};   // ekrandan girilen gruplar (0: boş)
static uint32_t dmrUserId = 0;                        // sesli dinlemede girişte kullanılan DMR numarası
static char     dmrPassword[33] = "";                 // BrandMeister SelfCare'deki hotspot şifresi
static char     dmrMaster[48] = "";                   // ana sunucu adresi, ör. 2862.master.brandmeister.network
static uint8_t  dmrVolIdx = 3;                        // DMR_VOL içindeki sıra
static uint32_t dmrListenTg = 0;                       // NVS "dlt": sesi dinlenen tek konuşma grubu (0: seçilmedi)
static const uint8_t DMR_VOL[6] = {0x8F, 0x9F, 0xAF, 0xB5, 0xBA, 0xBF};   // kodek ses düzeyi: -24 ... 0 dB (kırpmasız)

// Kendi konumumuzu ağa bildirme (beacon). Varsayılan kapalıdır; açılmadan cihaz
// hiçbir şey göndermez. Konum, LOCATION ayarındaki noktadır.
static bool    beaconOn     = false;
static bool    beaconExact  = false;                  // false: 1 dakikalık belirsizlik (yaklaşık 1-2 km)
static uint8_t beaconSymIdx = 0;                      // BEACON_SYM içindeki sıra
static uint8_t beaconIntIdx = 1;                      // BEACON_MIN içindeki sıra
static char    beaconComment[37] = "EV-Board APRS display";
static char    beaconStatus[41]  = "";                // boşsa durum paketi gönderilmez
static const uint8_t BEACON_MIN[3] = {15, 30, 60};    // gönderim aralığı (dakika)
static const char* const BEACON_SYM[4]      = {"/-", "/y", "/I", "/L"};      // APRS simge tablosu + kodu
static const char* const BEACON_SYM_NAME[4] = {"HOUSE", "HOUSE + YAGI", "TCP-IP", "PC USER"};

// ---------- Kalıcı ayarlar: cihazın kendi belleğinde (NVS) saklanır ----------
// Yeni yazılım yüklendiğinde silinmez; bu yüzden WiFi bilgisini bir kez
// ekrandan girmek yeterlidir.
static char cfgSsid[33] = "";
static char cfgPass[65] = "";
static char cfgCall[10] = "";             // APRS-IS girişinde kullanılan çağrı işareti

// ---------- Kayıtlı WiFi ağları ----------
static void showScreen(int id);
// En çok üç ağ, şifreleriyle saklanır (NVS "wnets"). Açılışta ve bağlantı kopunca çevre taranır; menzildeki
// kayıtlı ağlardan önce "FIRST" işaretlisine, yoksa sinyali en güçlü olana bağlanılır. cfgSsid / cfgPass
// her zaman son bağlanılan ağı tutar. Şifreler NVS'te düz metin durur (kartı ele geçiren okuyabilir).
struct WifiNet {
  char     ssid[33];
  char     pass[65];
  uint8_t  flags;                         // WN_*
  uint32_t lastUsed;                      // sayaç: büyük olan daha yeni
  char     locName[17];                   // WN_LOC: bu ağa bağlanınca seçilecek konum
  double   lat, lon;
};
enum { WN_FIRST = 1, WN_METERED = 2, WN_LOC = 4, WN_HIDDEN = 8 };
const int WIFI_NETS = 3;
static WifiNet* wifiNets = nullptr;   // 5.52: PSRAM (memInit)
static int      wifiNetCount = 0;
static int      wifiCurNet = -1;          // bağlı olduğumuz kayıtlı ağ
static int      wifiSelNet = 0;           // ayrıntı sayfasında açık olan
static uint32_t wifiDrops = 0;            // açılıştan beri kopma sayısı

static int wifiNetFind(const char* ssid) {
  for (int i = 0; i < wifiNetCount; i++) if (strcmp(wifiNets[i].ssid, ssid) == 0) return i;
  return -1;
}

static uint32_t wifiNextUse() {
  uint32_t m = 0;
  for (int i = 0; i < wifiNetCount; i++) if (wifiNets[i].lastUsed > m) m = wifiNets[i].lastUsed;
  return m + 1;
}

static int wifiNetMostRecent() {
  int best = -1;
  for (int i = 0; i < wifiNetCount; i++) if (best < 0 || wifiNets[i].lastUsed > wifiNets[best].lastUsed) best = i;
  return best;
}

static void wifiNetsSave() {
  Preferences pf;
  pf.begin("airradar", false);
  pf.putUChar("wncnt", (uint8_t)wifiNetCount);
  pf.putBytes("wnets", wifiNets, (sizeof(WifiNet) * (WIFI_NETS)));
  pf.putString("ssid", cfgSsid);          // eski sürümlerle uyum: son ağ ayrıca da durur
  pf.putString("pass", cfgPass);
  pf.end();
}

// loadSettings'ten sonra çağrılır. Kayıt yoksa (eski sürümden gelindiyse) tek ağ listeye alınır.
static void wifiNetsLoad() {
  Preferences pf;
  memset(wifiNets, 0, (sizeof(WifiNet) * (WIFI_NETS)));
  wifiNetCount = 0;
  pf.begin("airradar", true);
  const int n = pf.getUChar("wncnt", 0);
  const bool ok = n > 0 && n <= WIFI_NETS && pf.getBytes("wnets", wifiNets, (sizeof(WifiNet) * (WIFI_NETS))) == (sizeof(WifiNet) * (WIFI_NETS));
  pf.end();
  if (ok) {
    wifiNetCount = n;
    for (int i = 0; i < wifiNetCount; i++) { wifiNets[i].ssid[32] = 0; wifiNets[i].pass[64] = 0; wifiNets[i].locName[16] = 0; }
  } else {
    memset(wifiNets, 0, (sizeof(WifiNet) * (WIFI_NETS)));
    if (cfgSsid[0]) {
      snprintf(wifiNets[0].ssid, sizeof(wifiNets[0].ssid), "%s", cfgSsid);
      snprintf(wifiNets[0].pass, sizeof(wifiNets[0].pass), "%s", cfgPass);
      wifiNets[0].lastUsed = 1;
      wifiNetCount = 1;
    }
  }
}

// Ağı ekler ya da şifresini günceller. Liste doluysa en uzun süredir kullanılmayan (FIRST olmayan) silinir.
static int wifiNetStore(const char* ssid, const char* pass, bool hidden) {
  int i = wifiNetFind(ssid);
  if (i < 0) {
    if (wifiNetCount < WIFI_NETS) {
      i = wifiNetCount++;
    } else {
      i = -1;
      for (int k = 0; k < wifiNetCount; k++) {
        if (wifiNets[k].flags & WN_FIRST) continue;
        if (i < 0 || wifiNets[k].lastUsed < wifiNets[i].lastUsed) i = k;
      }
      if (i < 0) i = 0;
      Serial.printf("WiFi: liste dolu, en eski ag silindi: %s\n", wifiNets[i].ssid);
    }
    memset(&wifiNets[i], 0, sizeof(wifiNets[i]));
    snprintf(wifiNets[i].ssid, sizeof(wifiNets[i].ssid), "%s", ssid);
    if (hidden) wifiNets[i].flags |= WN_HIDDEN;
  }
  snprintf(wifiNets[i].pass, sizeof(wifiNets[i].pass), "%s", pass);
  return i;
}

static void wifiNetForget(int i) {
  if (i < 0 || i >= wifiNetCount) return;
  const bool wasCurrent = strcmp(wifiNets[i].ssid, cfgSsid) == 0;
  for (int k = i; k + 1 < wifiNetCount; k++) wifiNets[k] = wifiNets[k + 1];
  wifiNetCount--;
  memset(&wifiNets[wifiNetCount], 0, sizeof(wifiNets[0]));
  wifiCurNet = -1;
  if (wasCurrent) {
    const int m = wifiNetMostRecent();
    snprintf(cfgSsid, sizeof(cfgSsid), "%s", m >= 0 ? wifiNets[m].ssid : "");
    snprintf(cfgPass, sizeof(cfgPass), "%s", m >= 0 ? wifiNets[m].pass : "");
    WiFi.disconnect(false, true);         // radyonun kendi belleğindeki kayıt da silinsin
    wifiMetered = false;
  }
  wifiNetsSave();
}

// Tarama sonucundan (n ağ) bağlanılacak kayıtlı ağı seçer: önce FIRST, sonra en güçlü sinyal. Yoksa -1.
static int wifiPickFromScan(int n) {
  int best = -1, bestRssi = -200;
  bool bestFirst = false;
  for (int s = 0; s < n; s++) {
    const String name = WiFi.SSID(s);
    const int i = wifiNetFind(name.c_str());
    if (i < 0) continue;
    const bool first = (wifiNets[i].flags & WN_FIRST) != 0;
    const int rssi = (int)WiFi.RSSI(s);
    if (best < 0 || (first && !bestFirst) || (first == bestFirst && rssi > bestRssi)) { best = i; bestRssi = rssi; bestFirst = first; }
  }
  return best;
}

// Bir kayıtlı ağa bağlanıldı: son ağ olarak işaretle, veri tasarrufunu ve (varsa) konumunu uygula
static void wifiNetApply(int i) {
  if (i < 0 || i >= wifiNetCount) return;
  WifiNet& nt = wifiNets[i];
  const bool changed = strcmp(cfgSsid, nt.ssid) != 0 || wifiNetMostRecent() != i;
  wifiCurNet = i;
  wifiMetered = (nt.flags & WN_METERED) != 0;
  snprintf(cfgSsid, sizeof(cfgSsid), "%s", nt.ssid);
  snprintf(cfgPass, sizeof(cfgPass), "%s", nt.pass);
  if (changed) { nt.lastUsed = wifiNextUse(); wifiNetsSave(); }
  Serial.printf("WiFi: kayitli ag %s%s%s\n", nt.ssid, wifiMetered ? ", veri tasarrufu acik" : "", (nt.flags & WN_LOC) ? ", konumu var" : "");
  if ((nt.flags & WN_LOC) && (fabs(nt.lat - homeLat) > 1e-6 || fabs(nt.lon - homeLon) > 1e-6 || strcmp(nt.locName, homeName) != 0)) {
    snprintf(homeName, sizeof(homeName), "%s", nt.locName);
    applyLocation(nt.lat, nt.lon);
    saveSettings();
    Serial.printf("Konum: ag ile degisti -> %s %.4f %.4f\n", homeName, homeLat, homeLon);
    if (screen == SCR_HOME) showScreen(SCR_HOME);
  }
}

// LOCATION ayarı değişti: bağlı ağ konumunu hatırlıyorsa o da güncellenir
static void wifiNetLocSync() {
  if (wifiCurNet < 0 || wifiCurNet >= wifiNetCount || !(wifiNets[wifiCurNet].flags & WN_LOC)) return;
  WifiNet& nt = wifiNets[wifiCurNet];
  snprintf(nt.locName, sizeof(nt.locName), "%s", homeName);
  nt.lat = homeLat;
  nt.lon = homeLon;
  wifiNetsSave();
}

// Ana döngüden. Bağlanınca ağın ayarlarını uygular; bağlantı 15 sn'dir yoksa ve birden çok kayıtlı ağ
// (ya da gizli ağ) varsa 30 sn'de bir arka planda tarayıp menzildeki kayıtlı ağa geçer.
static void wifiRoamService(uint32_t now) {
  static bool wasConn = false, scanning = false;
  static uint32_t downSince = 0, lastScanMs = 0;
  static int rotate = 0;
  if (wifiSetupActive) { scanning = false; wasConn = WiFi.status() == WL_CONNECTED; downSince = 0; return; }
  if (WiFi.status() == WL_CONNECTED) {
    if (!wasConn || wifiCurNet < 0) {
      const String name = WiFi.SSID();
      const int i = wifiNetFind(name.c_str());
      if (i >= 0 && (i != wifiCurNet || !wasConn)) wifiNetApply(i);
    }
    wasConn = true;
    downSince = 0;
    scanning = false;
    return;
  }
  if (wasConn) { wasConn = false; wifiDrops++; Serial.printf("WiFi: baglanti koptu (%lu. kez)\n", (unsigned long)wifiDrops); }
  if (downSince == 0) downSince = now ? now : 1;
  bool hidden = false;
  for (int i = 0; i < wifiNetCount; i++) if (wifiNets[i].flags & WN_HIDDEN) hidden = true;
  if (wifiNetCount == 0) return;
  if (wifiNetCount < 2 && !hidden) {                    // tek ağ: taramaya gerek yok; radyo kendisi dener, biz de dakikada bir yineleriz
    if (now - downSince >= 30000UL && (lastScanMs == 0 || now - lastScanMs >= 60000UL)) { lastScanMs = now ? now : 1; WiFi.begin(wifiNets[0].ssid, wifiNets[0].pass); }
    return;
  }
  if (scanning) {
    const int n = (int)WiFi.scanComplete();
    if (n == -1) return;                                // sürüyor
    scanning = false;
    int target = n > 0 ? wifiPickFromScan(n) : -1;
    WiFi.scanDelete();
    if (target < 0) { rotate = (rotate + 1) % wifiNetCount; target = rotate; }      // hiçbiri görünmüyor: sırayla dene (gizli ağlar için de)
    Serial.printf("WiFi: %s deneniyor (%d ag goruldu)\n", wifiNets[target].ssid, n);
    WiFi.begin(wifiNets[target].ssid, wifiNets[target].pass);
    return;
  }
  if (now - downSince >= 15000UL && (lastScanMs == 0 || now - lastScanMs >= 30000UL)) {
    lastScanMs = now ? now : 1;
    WiFi.disconnect();
    WiFi.scanNetworks(true, true);                      // arka planda; gizli ağlar dahil
    scanning = true;
  }
}

// Açılışta: birden çok kayıtlı ağ varsa tarayıp en uygununa, tek ağ varsa doğrudan ona bağlanır (15 sn bekler)
static void wifiBootConnect() {
  int target = wifiNetMostRecent();
  if (target < 0) return;
  if (wifiNetCount > 1) {
    showMessage("Looking for WiFi...", "saved networks");
    const int n = (int)WiFi.scanNetworks(false, true);
    const int pick = n > 0 ? wifiPickFromScan(n) : -1;
    WiFi.scanDelete();
    if (pick >= 0) target = pick;
  }
  showMessage("Connecting WiFi...", wifiNets[target].ssid);
  WiFi.begin(wifiNets[target].ssid, wifiNets[target].pass);
  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) delay(250);
  if (WiFi.status() == WL_CONNECTED) wifiNetApply(target);
}

static int tzPresetIndex() {
  for (int i = 0; i < TZ_PRESET_COUNT; i++) {
    if (strcmp(tzInfo, TZ_PRESETS[i].posix) == 0) return i;
  }
  return -1;
}

static void applyTimezone(const char* tz) {
  if (!tz || !tz[0]) tz = TZ_DEFAULT;
  char tmp[sizeof(tzInfo)];                             // (tz çoğu zaman tzInfo'nun kendisi: üst üste kopyalama tanımsızdır)
  snprintf(tmp, sizeof(tmp), "%.39s", tz);
  memcpy(tzInfo, tmp, sizeof(tzInfo));
  setenv("TZ", tzInfo, 1);
  tzset();
}

static bool     settingsDirty = false;

static void satAlarmsLoad();
static int  satEditCustIdx = 0;

static void loadSettings() {
  initDefaultSettings();                  // kayıt yoksa dosyadaki başlangıç değerleri geçerli
  Preferences prefs;
  prefs.begin("airradar", true);
  if (prefs.isKey("ssid")) prefs.getString("ssid", cfgSsid, sizeof(cfgSsid));
  if (prefs.isKey("pass")) prefs.getString("pass", cfgPass, sizeof(cfgPass));
  if (prefs.isKey("name")) prefs.getString("name", homeName, sizeof(homeName));
  if (prefs.isKey("call")) prefs.getString("call", cfgCall, sizeof(cfgCall));
  if (prefs.isKey("tz"))   prefs.getString("tz", tzInfo, sizeof(tzInfo));
  if (prefs.isKey("asrv")) prefs.getString("asrv", aprsServer, sizeof(aprsServer));
  if (prefs.isKey("adsbloc")) prefs.getString("adsbloc", adsbLocalUrl, sizeof(adsbLocalUrl));
  aprsPort        = prefs.getUShort("aprt", APRS_PORT);
  if (!aprsServer[0]) snprintf(aprsServer, sizeof(aprsServer), "%s", APRS_SERVER);
  if (aprsPort == 0)  aprsPort = APRS_PORT;
  homeLat         = prefs.getDouble("lat", homeLat);
  homeLon         = prefs.getDouble("lon", homeLon);
  rangeIdx        = prefs.getUChar("range", (uint8_t)rangeIdx);
  unitDist        = prefs.getUChar("udist", 0);
  unitAlt         = prefs.getUChar("ualt", 0);
  unitSpd         = prefs.getUChar("uspd", 0);
  displayRotation = prefs.getUChar("rot", 0) & 3;
  labelMode       = prefs.getUChar("labels", LABELS_LONG);
  showTrails      = prefs.getUChar("trails", 1) != 0;
  smoothMotion    = prefs.getUChar("smooth", 1) != 0;
  dmrTurkey       = prefs.getUChar("dtr", 1) != 0;
  dmrVolIdx       = prefs.getUChar("dvol", 3) % 6;
  satMinElIdx     = prefs.getUChar("smin", 0) % SAT_MIN_EL_STEPS;
  satAlarmIdx     = prefs.getUChar("salarm", 1) % SAT_ALARM_STEPS;
  satDopStepIdx   = prefs.getUChar("sdop", DOP_5K) % DOP_MODES;
  satEnabled      = prefs.getUShort("smask", 0xFFFF);
  for (int c = 0; c < SAT_CUSTOM_MAX; c++) {
    char kCat[8], kNam[8], kDn[8], kUp[8];
    snprintf(kCat, sizeof(kCat), "scat%d", c);
    snprintf(kNam, sizeof(kNam), "snam%d", c);
    snprintf(kDn,  sizeof(kDn),  "sdn%d",  c);
    snprintf(kUp,  sizeof(kUp),  "sup%d",  c);
    satCustom[c].catnr   = prefs.getULong(kCat, 0);
    satCustom[c].name[0] = '\0';
    if (prefs.isKey(kNam)) prefs.getString(kNam, satCustom[c].name, sizeof(satCustom[c].name));
    satCustom[c].downKHz = prefs.getULong(kDn, 0);
    satCustom[c].upKHz   = prefs.getULong(kUp, 0);
    { char kTn[8]; snprintf(kTn, sizeof(kTn), "stn%d", c); satCustom[c].toneDHz = prefs.getUShort(kTn, 0); }
  }
  dmrUserId       = prefs.getULong("did", 0);
  if (prefs.isKey("dpw")) prefs.getString("dpw", dmrPassword, sizeof(dmrPassword));
  if (prefs.isKey("dms")) prefs.getString("dms", dmrMaster, sizeof(dmrMaster));
  for (int i = 0; i < DMR_TG_SLOTS; i++) {
    char key[8];
    snprintf(key, sizeof(key), "dtg%d", i);
    dmrTg[i] = prefs.getULong(key, 0);
  }
  dmrListenTg     = prefs.getULong("dlt", 0);
  if (dmrListenTg == 0) {                               // eski sürümden: ilk girilen grup, yoksa 286
    for (int i = DMR_TG_SLOTS - 1; i >= 0; i--) if (dmrTg[i]) dmrListenTg = dmrTg[i];
    if (dmrListenTg == 0 && dmrTurkey) dmrListenTg = 286;
  }
  mapZoom         = prefs.getUChar("mzoom", 9);
  mapDimIdx       = prefs.getUChar("mdim", 2) & 3;
  aprsLabels      = prefs.getUChar("alabel", 1) != 0;
  rfLinksMap      = prefs.getUChar("rflmap", 0) != 0;
  aprsKeepIdx     = prefs.getUChar("akeep", 1) & 3;
  beaconOn        = prefs.getUChar("bcn", 0) != 0;
  beaconExact     = prefs.getUChar("bexact", 0) != 0;
  beaconSymIdx    = prefs.getUChar("bsym", 0) & 3;
  beaconIntIdx    = prefs.getUChar("bint", 1) % 3;
  if (prefs.isKey("bcmt"))  prefs.getString("bcmt", beaconComment, sizeof(beaconComment));
  if (prefs.isKey("bstat")) prefs.getString("bstat", beaconStatus, sizeof(beaconStatus));
  prefs.end();
  satSyncTable();
  satAlarmsLoad();
  applyTimezone(tzInfo);
  if (mapZoom < MAP_ZOOM_MIN || mapZoom > MAP_ZOOM_MAX) mapZoom = 9;
  if (labelMode > LABELS_ALWAYS) labelMode = LABELS_LONG;

  // Bozuk ya da eski bir kayıt ekranı kilitlemesin
  if (rangeIdx < 0 || rangeIdx >= RANGE_STEPS) rangeIdx = 2;
  if (!(homeLat >= -90.0 && homeLat <= 90.0) || !(homeLon >= -180.0 && homeLon <= 180.0)) {
    homeLat = HOME_LAT;
    homeLon = HOME_LON;
  }
  unitDist &= 1;
  unitAlt  &= 1;
  unitSpd  &= 1;
  updateRangeKm();

  if (!cfgSsid[0] && WIFI_SSID[0]) {      // ekrandan ayar yapılmadıysa dosyadaki değerler
    snprintf(cfgSsid, sizeof(cfgSsid), "%s", WIFI_SSID);
    snprintf(cfgPass, sizeof(cfgPass), "%s", WIFI_PASS);
  }
}

// Yalnızca değişmiş NVS anahtarlarını hemen yazar (flaş aşınmasını ve RGB LCD duraksamasını azaltır)
static void saveSettingsNow() {
  settingsDirty = false;
  Preferences prefs;
  prefs.begin("airradar", false);
  auto putStrDiff = [&](const char* k, const char* v) {
    char cur[104] = "";
    if (!prefs.isKey(k) || prefs.getString(k, cur, sizeof(cur)) == 0 || strcmp(cur, v) != 0) {
      if (!prefs.isKey(k) || strcmp(cur, v) != 0) prefs.putString(k, v);
    }
  };
  auto putU8Diff = [&](const char* k, uint8_t v) {
    if (!prefs.isKey(k) || prefs.getUChar(k, (uint8_t)(v ^ 1u)) != v) prefs.putUChar(k, v);
  };
  auto putU16Diff = [&](const char* k, uint16_t v) {
    if (!prefs.isKey(k) || prefs.getUShort(k, (uint16_t)(v ^ 1u)) != v) prefs.putUShort(k, v);
  };
  auto putU32Diff = [&](const char* k, uint32_t v) {
    if (!prefs.isKey(k) || prefs.getULong(k, v ^ 1UL) != v) prefs.putULong(k, v);
  };
  auto putDblDiff = [&](const char* k, double v) {
    if (!prefs.isKey(k) || fabs(prefs.getDouble(k, v + 1.0) - v) > 1e-9) prefs.putDouble(k, v);
  };
  putStrDiff("name", homeName);
  putStrDiff("call", cfgCall);
  putStrDiff("tz", tzInfo);
  putStrDiff("asrv", aprsServer);
  putStrDiff("adsbloc", adsbLocalUrl);
  putU16Diff("aprt", aprsPort);
  putDblDiff("lat", homeLat);
  putDblDiff("lon", homeLon);
  putU8Diff("range", (uint8_t)rangeIdx);
  putU8Diff("udist", unitDist);
  putU8Diff("ualt", unitAlt);
  putU8Diff("uspd", unitSpd);
  putU8Diff("rot", (uint8_t)displayRotation);
  putU8Diff("labels", labelMode);
  putU8Diff("trails", showTrails ? 1 : 0);
  putU8Diff("smooth", smoothMotion ? 1 : 0);
  putU8Diff("dtr", dmrTurkey ? 1 : 0);
  putU8Diff("dvol", dmrVolIdx);
  putU8Diff("smin", satMinElIdx);
  putU8Diff("salarm", satAlarmIdx);
  putU8Diff("sdop", satDopStepIdx);
  putU16Diff("smask", satEnabled);
  for (int c = 0; c < SAT_CUSTOM_MAX; c++) {
    char kCat[8], kNam[8], kDn[8], kUp[8];
    snprintf(kCat, sizeof(kCat), "scat%d", c);
    snprintf(kNam, sizeof(kNam), "snam%d", c);
    snprintf(kDn,  sizeof(kDn),  "sdn%d",  c);
    snprintf(kUp,  sizeof(kUp),  "sup%d",  c);
    putU32Diff(kCat, satCustom[c].catnr);
    putStrDiff(kNam, satCustom[c].name);
    putU32Diff(kDn,  satCustom[c].downKHz);
    putU32Diff(kUp,  satCustom[c].upKHz);
    { char kTn[8]; snprintf(kTn, sizeof(kTn), "stn%d", c); putU16Diff(kTn, satCustom[c].toneDHz); }
  }
  putU32Diff("did", dmrUserId);
  putStrDiff("dpw", dmrPassword);
  putStrDiff("dms", dmrMaster);
  for (int i = 0; i < DMR_TG_SLOTS; i++) {
    char key[8];
    snprintf(key, sizeof(key), "dtg%d", i);
    putU32Diff(key, dmrTg[i]);
  }
  putU32Diff("dlt", dmrListenTg);
  putU8Diff("mzoom", (uint8_t)mapZoom);
  putU8Diff("mdim", mapDimIdx);
  putU8Diff("alabel", aprsLabels ? 1 : 0);
  putU8Diff("rflmap", rfLinksMap ? 1 : 0);
  putU8Diff("akeep", aprsKeepIdx);
  putU8Diff("bcn", beaconOn ? 1 : 0);
  putU8Diff("bexact", beaconExact ? 1 : 0);
  putU8Diff("bsym", beaconSymIdx);
  putU8Diff("bint", beaconIntIdx);
  putStrDiff("bcmt", beaconComment);
  putStrDiff("bstat", beaconStatus);
  prefs.end();
}

// Yalnızca değişen NVS anahtarlarını hemen yazar (ekran karartılmış geçişte çalışır, 1.5 sn gecikmeli flaş atlamasını önler)
static void saveSettings() {
  saveSettingsNow();
}

static void settingsService(uint32_t now) {
  (void)now;
  if (settingsDirty) saveSettingsNow();
}

// ---------- Ortak çizim yardımcıları ----------
static void showMessage(const char* line1, const char* line2) {
  uiTitledScreen = -1;
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(line1, lcd.width() / 2, lcd.height() / 2 - 14);
  if (line2) lcd.drawString(line2, lcd.width() / 2, lcd.height() / 2 + 14);
}

static void uiTitle(const char* title) {
  uiTitledScreen = screen;                              // etiket yeniden çizilsin
  uiBadgeKey = -1;
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(MARGIN, MARGIN, 470, 470, green);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(title, 240, 17);
  lcd.drawFastHLine(15, 44, 450, greenDark);
}

static void uiCenterText(const char* text, int y, uint16_t color) {
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(text, 240, y);
}

// ---------- Menü ----------
const int MENU_X = 90, MENU_W = 300, MENU_H = 52, MENU_Y0 = 142, MENU_DY = 62;
// Mod içi menü: HOME'a dönüş, o modun ayarları (varsa), APRS'te mesajlar, BACK
enum { MI_HOME = 0, MI_SETTINGS, MI_MESSAGES, MI_BACK, MI_PACKETS, MI_METAR, MI_AFSK, MI_RFLINKS, MI_XTRA };

static int msgUnread();                   // okunmamış mesaj sayısı (aşağıda, APRS bölümünde tanımlı)

static void drawMenuStatus() {            // WiFi durumu; saniyede bir yenilenir
  char buf[48];
  lcd.fillRect(15, 58, 450, 78, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  if (WiFi.status() == WL_CONNECTED) {
    snprintf(buf, sizeof(buf), "WiFi: %.26s", WiFi.SSID().c_str());
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(buf, 240, 62);
    snprintf(buf, sizeof(buf), "%s  %d dBm", WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString(buf, 240, 88);
  } else {
    lcd.setTextColor(uiRgb(255, 80, 80), TFT_BLACK);
    lcd.drawString("WiFi: NOT CONNECTED", 240, 62);
    if (cfgSsid[0]) {
      snprintf(buf, sizeof(buf), "(%.28s)", cfgSsid);
      lcd.setTextColor(greenDim, TFT_BLACK);
      lcd.drawString(buf, 240, 88);
    }
  }
  if (appMode == MODE_RADAR && apiOk) {
    snprintf(buf, sizeof(buf), "Data: %s, %d aircraft", sourceName, planeCount);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(buf, 240, 114);
  }
}

// O anki modun menüsündeki satırlar (en çok beş)
static int menuItems(int* ids) {
  int n = 0;
  ids[n++] = MI_HOME;
  ids[n++] = MI_SETTINGS;
  if (appMode == MODE_APRS) ids[n++] = MI_MESSAGES;
  if (appMode == MODE_APRS) ids[n++] = MI_AFSK;
  if (appMode == MODE_APRS) ids[n++] = MI_RFLINKS;      // (APRS menüsü: en çok altı öğe, dizi dolu)
  if (appMode == MODE_MESH) ids[n++] = MI_PACKETS;
  if (appMode == MODE_RADAR) ids[n++] = MI_METAR;
  ids[n++] = MI_BACK;
  if (appMode == MODE_RADAR) ids[n++] = MI_XTRA;        // planörler ve balonlar (66_planor_balon.ino); BACK'ten sonra: BACK'in sırası değişmesin (kutu sırası aynı)
  return n;
}

static void drawMenu() {
  static const char* const TITLES[4] = {"RADAR MENU", "APRS MENU", "DMR MENU", "SATELLITE MENU"};
  int ids[6];
  char label[40];
  uiTitle(appMode <= MODE_SAT ? TITLES[appMode] : appMode == MODE_MESH ? "MESH MENU" : "MENU");
  drawMenuStatus();
  const int n = menuItems(ids);
  for (int i = 0; i < n; i++) {
    bool active = false;
    if (ids[i] == MI_HOME)          snprintf(label, sizeof(label), "HOME");
    else if (ids[i] == MI_SETTINGS) snprintf(label, sizeof(label), "%s SETTINGS", appMode == MODE_APRS ? "APRS" : appMode == MODE_DMR ? "DMR" : appMode == MODE_SAT ? "SATELLITE" : appMode == MODE_MESH ? "MESH" : "RADAR");
    else if (ids[i] == MI_BACK)     snprintf(label, sizeof(label), "BACK");
    else if (ids[i] == MI_PACKETS)  snprintf(label, sizeof(label), "PACKET LOG");
    else if (ids[i] == MI_METAR)    snprintf(label, sizeof(label), "AIRPORT WEATHER");
    else if (ids[i] == MI_AFSK)     snprintf(label, sizeof(label), "RF DECODER (AFSK)");
    else if (ids[i] == MI_RFLINKS)  snprintf(label, sizeof(label), "NETWORK");
    else if (msgUnread() > 0)       { snprintf(label, sizeof(label), "MESSAGES (%d NEW)", msgUnread()); active = true; }
    else                            snprintf(label, sizeof(label), "MESSAGES");
    (void)active;
  }
  drawMenuTiles();                                      // (5.24: kutular; çizimi 78_kutu_menuler.ino'da)
}

// ---------- Ayarlar ve konum sayfaları ----------
// İkisi de aynı satır düzenini kullanır: solda ad, sağda değer; satıra dokununca
// değer değişir ya da düzenleme ekranı açılır.
const int SET_X = 20, SET_W = 440, SET_Y0 = 54, SET_H = 44, SET_DY = 49;
const int SET_BACK_X = 150, SET_BACK_Y = 404, SET_BACK_W = 180, SET_BACK_H = 60;
const int STN_WX_X = 16, STN_GPS_X = 340, STN_BTN_W = 124;      // STATION (saat) sayfası: BACK'in solunda WEATHER, sağında GPS
// Ayarlar sayfası hangi moddaysa onun ayarlarını gösterir (7 satırdan fazlaysa sayfalanır)
const int SET_ROWS = 7;                   // bir ayar sayfasına sığan satır sayısı
static int settingsPage = 0;              // çok sayfalı ayar listeleri için etkin sayfa (0..)
enum { SET_RANGE = 0, SET_LABELS, SET_TRAILS, SET_MOTION, SET_FILTER, SET_LOCAL_URL, RSET_ROWS };         // uçak radarı
enum { ASET_BEACON = 0, ASET_BRIGHT, ASET_LABELS, ASET_KEEP, ASET_BG, ASET_SERVER, ASET_PORT, ASET_CLEARMSG, ASET_MAPCACHE, ASET_LINKS, ASET_ROWS };
static uint32_t aprsConfirmMs[2] = {0, 0};              // CLEAR satırlarına ilk dokunuşun anı (ikinci dokunuş onaylar)
static int messageCountNow();                           // (mesaj sayısı; APRS bölümünde tanımlı)                                 // APRS
enum { CSET_WIFI = 0, CSET_LOCATION, CSET_CALLSIGN, CSET_UNITS, CSET_TZ, CSET_TOUCH, CSET_SOUND, CSET_ROWS };   // ortak ayarlar
const int CBTN_Y = 404, CBTN_H = 60, CBTN_W = 180, CBTN_BACK_X = 150, CBTN_SIDE_W = 124, CBTN_INFO_X = 16, CBTN_RST_X = 340;   // 5.49: SYS INFO, BACK (ortada), RESET
enum { MSET_HOST = 0, MSET_PORT, MSET_TLS, MSET_USER, MSET_PASS, MSET_ROOT, MSET_CHAN, MSET_PSK_MODE, MSET_PSK, MSET_POS, MSET_BG, MSET_ROWS };  // MESH
enum { SSET_MINEL = 0, SSET_ALARM, SSET_DOPSTEP, SSET_SATS, SSET_CUST1, SSET_CUST2, SSET_ROWS };          // uydular
enum { DSET_ACCOUNT = 0, DSET_TURKEY, DSET_TG1, DSET_TG2, DSET_TG3, DSET_TG4, DSET_TG5, DSET_ROWS };                            // DMR

// Birim takımları: (mesafe, irtifa, hız). Tek tek seçmek yerine üç hazır takım.
const int UNIT_PRESETS = 3;
static const uint8_t UNIT_PRESET[UNIT_PRESETS][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 1}};
static const char* const UNIT_PRESET_NAME[UNIT_PRESETS] = {"km / ft / kt", "NM / ft / kt", "km / m / km/h"};

static int unitPreset() {
  for (int i = 0; i < UNIT_PRESETS; i++) {
    if (UNIT_PRESET[i][0] == unitDist && UNIT_PRESET[i][1] == unitAlt && UNIT_PRESET[i][2] == unitSpd) return i;
  }
  return -1;                              // eski sürümden kalan başka bir birleşim
}
enum { LOC_NAME = 0, LOC_LAT, LOC_LON, LOC_ALT, LOC_ROWS };

static void drawValueRow(int row, const char* label, const char* value) {
  const int y = SET_Y0 + row * SET_DY;
  lcd.fillRect(SET_X, y, SET_W, SET_H, TFT_BLACK);
  lcd.drawRect(SET_X, y, SET_W, SET_H, greenDim);
  lcd.setTextSize(2);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(label, SET_X + 12, y + SET_H / 2);
  lcd.setTextDatum(middle_right);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(value, SET_X + SET_W - 12, y + SET_H / 2);
}

static void drawSettingRow(int row) {
  const int slot = row - settingsPage * SET_ROWS;
  if (slot < 0 || slot >= SET_ROWS) return;
  char v[28];
  if (appMode == MODE_MESH) {
    if (row == MSET_HOST)          drawValueRow(slot, "SERVER", meshHost);
    else if (row == MSET_PORT)     { snprintf(v, sizeof(v), "%u >", (unsigned)meshPort); drawValueRow(slot, "PORT", v); }
    else if (row == MSET_TLS)      drawValueRow(slot, "TLS (8883)", meshTls ? "ON" : "OFF");
    else if (row == MSET_USER)     drawValueRow(slot, "USER NAME", meshUser[0] ? meshUser : "(anon) >");
    else if (row == MSET_PASS)     drawValueRow(slot, "PASSWORD", meshPass[0] ? "(set) >" : "(none) >");
    else if (row == MSET_ROOT)     drawValueRow(slot, "ROOT TOPIC", meshRoot);
    else if (row == MSET_CHAN)     drawValueRow(slot, "CHANNEL", meshChan);
    else if (row == MSET_PSK_MODE) {
      if (!meshPsk[0])                     snprintf(v, sizeof(v), "NONE (TA Mesh)");
      else if (strcmp(meshPsk, "AQ==") == 0) snprintf(v, sizeof(v), "AQ== (AES128)");
      else                                 snprintf(v, sizeof(v), "CUSTOM");
      drawValueRow(slot, "PSK PRESET", v);
    } else if (row == MSET_PSK) {
      uint8_t k[32];
      const size_t kl = meshPsk[0] ? meshExpandPsk(meshPsk, k) : 0;
      mesh_crypto_detail::secureZero(k, sizeof(k));
      if (!meshPsk[0]) snprintf(v, sizeof(v), "(none) >");
      else             snprintf(v, sizeof(v), "AES%u (custom) >", (unsigned)(kl * 8));
      drawValueRow(slot, "CUSTOM PSK", v);
    } else if (row == MSET_BG)     drawValueRow(slot, "STAY CONNECTED", bgMesh ? "IN ALL MODES" : "OFF");
    else                           drawValueRow(slot, "SHARE POSITION", meshPosMode == 0 ? "OFF" : meshPosMode == 1 ? "APPROX. 3 km" : "EXACT");
    return;
  }
  if (appMode == MODE_SAT) {
    if (row == SSET_MINEL)       { snprintf(v, sizeof(v), "%d deg", (int)SAT_MIN_EL[satMinElIdx]);       drawValueRow(slot, "LOWEST PASS SHOWN", v); }
    else if (row == SSET_ALARM)  { snprintf(v, sizeof(v), "%d min before", (int)SAT_ALARM_MIN[satAlarmIdx]); drawValueRow(slot, "ALARM", v); }
    else if (row == SSET_DOPSTEP){ drawValueRow(slot, "DOPPLER STEP", DOP_MODE_LABEL[satDopStepIdx]); }
    else if (row == SSET_SATS) {
      int on = 0, avail = 0;
      for (int k = 0; k < SAT_COUNT; k++) {
        if (SAT_LIST[k].catnr == 0) continue;
        avail++;
        on += (satEnabled >> k) & 1;
      }
      snprintf(v, sizeof(v), "%d of %d >", on, avail);
      drawValueRow(slot, "SATELLITES", v);
    } else {
      const int c = row - SSET_CUST1;
      char lbl[20];
      snprintf(lbl, sizeof(lbl), "CUSTOM SAT %d", c + 1);
      if (satCustom[c].catnr) snprintf(v, sizeof(v), "%lu %.7s >", (unsigned long)satCustom[c].catnr, satCustom[c].name);
      else                    snprintf(v, sizeof(v), "(none) >");
      drawValueRow(slot, lbl, v);
    }
    return;
  }
  if (appMode == MODE_DMR) {                            // DMR: izlenecek konuşma grupları
    char label[24];
    if (row == DSET_ACCOUNT) {                          // sesli dinleme için BrandMeister hesabı
      if (dmrUserId) snprintf(v, sizeof(v), "%lu >", (unsigned long)dmrUserId);
      else           snprintf(v, sizeof(v), "(not set) >");
      drawValueRow(slot, "ACCOUNT", v);
    }
    else if (row == DSET_TURKEY) { drawValueRow(slot, "TURKEY (286...)", dmrTurkey ? "ON" : "OFF"); }
    else {
      const int k = row - DSET_TG1;
      snprintf(label, sizeof(label), "GROUP %d", k + 1);
      if (dmrTg[k]) snprintf(v, sizeof(v), "%lu >", (unsigned long)dmrTg[k]);
      else          snprintf(v, sizeof(v), "(none) >");
      drawValueRow(slot, label, v);
    }
    return;
  }
  if (appMode == MODE_APRS) {
    switch (row) {
      case ASET_BRIGHT:   snprintf(v, sizeof(v), "%d %%", MAP_DIM[mapDimIdx]);                drawValueRow(slot, "MAP BRIGHTNESS", v); break;
      case ASET_LABELS:   drawValueRow(slot, "CALLSIGN LABELS", aprsLabels ? "ON" : "OFF");    break;
      case ASET_LINKS:    drawValueRow(slot, "RF LINKS ON MAP", rfLinksMap ? "ON" : "OFF");    break;
      case ASET_BEACON:   drawValueRow(slot, "BEACON", beaconOn ? "ON >" : "OFF >");            break;
      case ASET_BG:       drawValueRow(slot, "STAY CONNECTED", bgAprs ? "IN ALL MODES" : "OFF"); break;
      case ASET_SERVER:
        snprintf(v, sizeof(v), "%.18s >", aprsServer);
        drawValueRow(slot, "APRS SERVER", v);
        break;
      case ASET_PORT:
        snprintf(v, sizeof(v), "%u >", (unsigned)aprsPort);
        drawValueRow(slot, "APRS PORT", v);
        break;
      case ASET_CLEARMSG:
        if (aprsConfirmMs[0] && millis() - aprsConfirmMs[0] < 5000) snprintf(v, sizeof(v), "TAP AGAIN TO ERASE");
        else                                                        snprintf(v, sizeof(v), "%d stored", messageCountNow());
        drawValueRow(slot, "CLEAR MESSAGES", v);
        break;
      case ASET_MAPCACHE: {
        size_t tot = 0, used = 0;
        if (fsReady) {
          FsLockGuard guard;
          if (guard.locked) { tot = FFat.totalBytes(); used = FFat.usedBytes(); }
        }
        if (aprsConfirmMs[1] && millis() - aprsConfirmMs[1] < 5000) snprintf(v, sizeof(v), "TAP AGAIN TO ERASE");
        else if (fsReady && tot > 0)                                snprintf(v, sizeof(v), "%d %% full", (int)((uint64_t)used * 100 / tot));
        else if (fsBroken)                                          snprintf(v, sizeof(v), "STORAGE ERROR");
        else                                                        snprintf(v, sizeof(v), "not used yet");
        drawValueRow(slot, "CLEAR MAP CACHE", v);
        break;
      }
      default:            snprintf(v, sizeof(v), "%d h", APRS_KEEP_H[aprsKeepIdx]);           drawValueRow(slot, "KEEP STATIONS", v);  break;
    }
    return;
  }
  switch (row) {
    case SET_RANGE:     snprintf(v, sizeof(v), "%d %s", rangeInUnit(), unitDist ? "NM" : "km"); drawValueRow(slot, "RANGE", v);    break;
    case SET_LABELS:    drawValueRow(slot, "LABELS", labelMode == LABELS_SHORT ? "SHORT" : labelMode == LABELS_LONG ? "LONG" : "ALWAYS"); break;
    case SET_TRAILS:    drawValueRow(slot, "TRAILS", showTrails ? "ON" : "OFF");            break;
    case SET_MOTION:    drawValueRow(slot, "MOTION", smoothMotion ? "SMOOTH" : "STEPS");    break;
    case SET_FILTER:    drawValueRow(slot, "FILTER", RFILT_LABEL[radarFilter]);             break;
    default: {
      if (adsbLocalUrl[0]) snprintf(v, sizeof(v), "%.16s >", adsbLocalUrl + (!strncmp(adsbLocalUrl, "http://", 7) ? 7 : !strncmp(adsbLocalUrl, "https://", 8) ? 8 : 0));
      else                 snprintf(v, sizeof(v), "(off) >");
      drawValueRow(slot, "LOCAL ADS-B", v);
      break;
    }
  }
}

// O anki modun ayar sayfasındaki satır sayısı
static int settingRowCount() {
  return appMode == MODE_APRS ? (int)ASET_ROWS : appMode == MODE_DMR ? (int)DSET_ROWS : appMode == MODE_RADAR ? (int)RSET_ROWS : appMode == MODE_SAT ? (int)SSET_ROWS : appMode == MODE_MESH ? (int)MSET_ROWS : 0;
}

static void drawSettings() {
  const int total = settingRowCount();
  const int pages = (total + SET_ROWS - 1) / SET_ROWS;
  if (settingsPage >= pages) settingsPage = pages > 0 ? pages - 1 : 0;
  if (settingsPage < 0) settingsPage = 0;
  const char* baseTitle = appMode == MODE_APRS ? "APRS SETTINGS" : appMode == MODE_DMR ? "DMR SETTINGS" : appMode == MODE_SAT ? "SATELLITE SETTINGS" : appMode == MODE_MESH ? "MESH SETTINGS" : "RADAR SETTINGS";
  if (pages > 1) {
    char t[32];
    snprintf(t, sizeof(t), "%s %d/%d", baseTitle, settingsPage + 1, pages);
    uiTitle(t);
  } else {
    uiTitle(baseTitle);
  }
  const int start = settingsPage * SET_ROWS;
  for (int i = start; i < total && i < start + SET_ROWS; i++) drawSettingRow(i);
  if (pages > 1) {
    uiButton(20, SET_BACK_Y, 118, SET_BACK_H, "<", settingsPage > 0);
    uiButton(342, SET_BACK_Y, 118, SET_BACK_H, ">", settingsPage + 1 < pages);
  }
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

// ---------- Ortak ayarlar (HOME > SETTINGS) ----------
static void drawCommonRow(int row) { drawCommonTile(row); }   // (ayar değişince ilgili kutu yeniden çizilir)

static void drawCommon() {                              // (5.24: dokuz kutu; çizimi 78_kutu_menuler.ino'da)
  uiTitle("SETTINGS");
  drawCommonTiles();
  uiButton(CBTN_BACK_X, CBTN_Y, CBTN_W, CBTN_H, "BACK", false);
  uiButton(CBTN_INFO_X, CBTN_Y, CBTN_SIDE_W, CBTN_H, "SYS INFO", false);
  uiButton(CBTN_RST_X,  CBTN_Y, CBTN_SIDE_W, CBTN_H, "RESET", false);
}

// ---------- Fabrika ayarlarına dönüş ----------
const int RST_BTN_Y = 404, RST_BTN_H = 60, RST_ERASE_X = 20, RST_CANCEL_X = 250, RST_BTN_W = 210;

static void drawResetPage() {
  uiTitle("FACTORY RESET");
  uiCenterText("This erases everything stored", 70, TFT_YELLOW);
  uiCenterText("on the device:", 94, TFT_YELLOW);
  uiCenterText("WiFi network and password", 140, TFT_WHITE);
  uiCenterText("location and callsign", 166, TFT_WHITE);
  uiCenterText("all settings of every mode", 192, TFT_WHITE);
  uiCenterText("DMR account", 218, TFT_WHITE);
  uiCenterText("map tiles, orbit data, LOGBOOK,", 244, TFT_WHITE);
  uiCenterText("messages, weather, SSTV picture", 270, TFT_WHITE);
  uiCenterText("The device then restarts and", 300, green);
  uiCenterText("asks for a WiFi network again.", 324, green);
  uiButton(RST_ERASE_X,  RST_BTN_Y, RST_BTN_W, RST_BTN_H, "ERASE ALL", false);
  uiButton(RST_CANCEL_X, RST_BTN_Y, RST_BTN_W, RST_BTN_H, "CANCEL", true);
}

static void factoryReset() {
  showMessage("ERASING...", "please wait, up to 1 min");
  Preferences prefs;                                    // bütün ayarlar (WiFi, konum, hesaplar, yörünge verisi)
  prefs.begin("airradar", false);
  prefs.clear();
  prefs.end();
  WiFi.disconnect(true, true);                          // WiFi yığınının kendi sakladığı ağ bilgisi
  {
    FsLockGuard guard;
    FFat.end();                                         // harita karoları, defter, mesajlar, hava geçmişi, SSTV resmi
    FFat.format();
  }
  showMessage("DONE", "restarting...");
  delay(1500);
  ESP.restart();
}

// (LOCATION sayfası ve yükseklik 48_konum.ino dosyasındadır)

// "41.0082" ya da "41,0082" gibi bir yazıyı sayıya çevirir; sınır dışıysa false
static bool parseCoordinate(const char* text, double limit, double& out) {
  char tmp[24];
  snprintf(tmp, sizeof(tmp), "%.23s", text);
  for (char* c = tmp; *c; c++) {
    if (*c == ',') *c = '.';
  }
  if (!tmp[0]) return false;
  char* end = nullptr;
  const double v = strtod(tmp, &end);
  if (end == tmp || *end != '\0') return false;
  if (!(v >= -limit && v <= limit)) return false;
  out = v;
  return true;
}

// Ekran yönünü uygular (kütüphanenin döndürmesi + radarın piksel oranı)
static void applyRotation() {
  lcd.setRotation(displayRotation);
  applyAspect();
}

// Fiziksel dokunma konumunu döndürülmüş ekranın koordinatına çevirir
static void touchToScreen(int& x, int& y) {
  const int px = x, py = y;
  switch (displayRotation) {
    case 1: x = py;       y = 479 - px; break;
    case 2: x = 479 - px; y = 479 - py; break;
    case 3: x = 479 - py; y = px;       break;
    default: break;
  }
}

// ---------- Uçak ayrıntı sayfası ----------
// Listede bir satıra dokununca açılır. Seçili uçak ICAO koduyla izlenir ve
// her veri güncellemesinde sayfa yenilenir.
const int DET_ROW_Y0 = 136, DET_ROW_H = 27, DET_ROWS = 9, DET_VALUE_X = 168;
const int DET_BTN_Y = 398, DET_BTN_H = 62;
const int DET_BACK_X = 20, DET_BACK_W = 210, DET_TRACK_X = 250, DET_TRACK_W = 210;

static AircraftPoint selPlane;            // seçili uçağın son bilinen verisi
static bool selLost = false;              // son güncellemede artık yoktu
static bool detailFromRadar = false;      // BACK nereye dönecek

// buf'taki yazının sonuna biçimli yazı ekler (taşırmadan)
static void appendf(char* buf, size_t size, const char* fmt, ...) {
  const size_t len = strlen(buf);
  if (len + 1 >= size) return;
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf + len, size - len, fmt, args);
  va_end(args);
}

// ADS-B "emitter category" kodunun anlamı
static const char* categoryName(const char* code) {
  static const char* const A[8] = {"", "LIGHT", "SMALL", "LARGE", "HIGH VORTEX", "HEAVY", "HIGH PERF", "HELICOPTER"};
  static const char* const B[8] = {"", "GLIDER", "BALLOON", "PARACHUTE", "ULTRALIGHT", "", "DRONE", "SPACE"};
  const int n = (code[0] && code[1] >= '0' && code[1] <= '7') ? code[1] - '0' : 0;
  if (code[0] == 'A') return A[n];
  if (code[0] == 'B') return B[n];
  return "";
}

static void detailRow(int row, const char* label, const char* value, uint16_t color) {
  const int y = DET_ROW_Y0 + row * DET_ROW_H;
  lcd.fillRect(12, y, 456, DET_ROW_H - 2, TFT_BLACK);
  lcd.setTextDatum(top_left);
  lcd.setTextSize(2);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(label, 18, y + 4);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(value, DET_VALUE_X, y + 4);
}

// Üst bölüm: kim olduğu (çağrı adı, tescil, tip, havayolu) ve güzergâhı
static void drawDetailHeader() {
  const AircraftPoint& p = selPlane;
  const uint16_t red = uiRgb(255, 80, 80);
  char buf[64];

  // Sorgu sonucu arka plan göreviyle paylaşılıyor: kilit altında kopyala
  int   rState = ROUTE_NONE;
  char  airline[28] = "", from[5] = "", to[5] = "", fromCity[14] = "", toCity[14] = "";
  char  acType[6] = "", acDesc[36] = "", owner[26] = "";
  float fromLat = 0, fromLon = 0, toLat = 0, toLon = 0;
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  if (strcmp(routeHex, p.hex) == 0 && strcmp(routeCallsign, p.callsign) == 0) {
    rState = routeState;
    snprintf(airline,  sizeof(airline),  "%s", routeAirline);
    snprintf(from,     sizeof(from),     "%s", routeFrom);
    snprintf(to,       sizeof(to),       "%s", routeTo);
    snprintf(fromCity, sizeof(fromCity), "%s", routeFromCity);
    snprintf(toCity,   sizeof(toCity),   "%s", routeToCity);
    snprintf(acType,   sizeof(acType),   "%s", routeAcType);
    snprintf(acDesc,   sizeof(acDesc),   "%s", routeAcDesc);
    snprintf(owner,    sizeof(owner),    "%s", routeOwner);
    fromLat = routeFromLat;
    fromLon = routeFromLon;
    toLat   = routeToLat;
    toLon   = routeToLon;
  }
  xSemaphoreGive(dataMutex);

  // Canlı veride tip yoksa veritabanındaki kullanılır
  const bool liveType = p.desc[0] != '\0';
  const char* typeCode = liveType ? p.typeCode : acType;
  const char* typeDesc = liveType ? p.desc : acDesc;

  lcd.fillRect(12, 8, 456, 120, TFT_BLACK);
  lcd.setTextDatum(top_center);

  lcd.setTextSize(3);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(p.flight[0] ? p.flight : "UNKNOWN", 240, 10);

  lcd.setTextSize(2);
  // Tescil, tip ve ICAO kodu; çağrı adı yerine zaten yazılmış olan tekrar edilmez
  buf[0] = '\0';
  if (p.reg[0] && strcmp(p.reg, p.flight) != 0) appendf(buf, sizeof(buf), "%s  ", p.reg);
  if (typeCode[0])                              appendf(buf, sizeof(buf), "%s  ", typeCode);
  if (p.hex[0] && strcmp(p.hex, p.flight) != 0) appendf(buf, sizeof(buf), "%s", p.hex);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(buf, 240, 42);

  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(typeDesc[0] ? typeDesc : "(type unknown)", 240, 64);

  // Havayolu: çağrı adının ön ekinden; yoksa veritabanından; o da yoksa sahibi
  const char* known = airlineFromCallsign(p.callsign);
  if (p.military) {
    lcd.setTextColor(red, TFT_BLACK);
    lcd.drawString("MILITARY", 240, 86);
  } else if (known[0]) {
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(known, 240, 86);
  } else if (rState == ROUTE_OK && airline[0]) {
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(airline, 240, 86);
  } else if (p.owner[0]) {
    if (p.year > 0) snprintf(buf, sizeof(buf), "%.25s (%d)", p.owner, p.year);
    else            snprintf(buf, sizeof(buf), "%.25s", p.owner);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(buf, 240, 86);
  } else if (owner[0]) {
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(owner, 240, 86);
  }

  // Güzergâh: "IST Istanbul > LHR London". Kayıt uçağın gerçek konumu ve
  // yönüyle bağdaşmıyorsa yanlış bilgi göstermektense gösterilmez.
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (rState == ROUTE_OK) {
    if (routePlausible(p.lat, p.lon, p.trackDeg, p.speedKt, p.onGround, fromLat, fromLon, toLat, toLon)) {
      snprintf(buf, sizeof(buf), "%.4s %.13s > %.4s %.13s", from, fromCity, to, toCity);
      lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
      lcd.drawString(buf, 240, 108);
    } else {
      lcd.drawString("no reliable route data", 240, 108);
    }
  } else if (rState == ROUTE_LOADING) {
    lcd.drawString("looking up route...", 240, 108);
  } else if (rState == ROUTE_UNKNOWN) {
    lcd.drawString(p.callsign[0] ? "route not in database" : "no callsign, no route", 240, 108);
  } else if (rState == ROUTE_ERROR) {
    lcd.drawString("route lookup failed", 240, 108);
  }
  lcd.drawFastHLine(15, 130, 450, greenDark);
}

// Alt bölüm: uçuş verileri (her güncellemede yeniden yazılır)
static void drawDetailRows() {
  const AircraftPoint& p = selPlane;
  const uint16_t red = uiRgb(255, 80, 80);
  char v[56], a[16];

  // İrtifa ve dikey hız
  if (p.onGround)                       snprintf(v, sizeof(v), "ON GROUND");
  else if (p.altitudeFt == ALT_UNKNOWN) snprintf(v, sizeof(v), "---");
  else {
    fmtAltitude(a, sizeof(a), p.altitudeFt);
    if (p.vertRateFpm == NO_VALUE || abs(p.vertRateFpm) < 100) snprintf(v, sizeof(v), "%.15s  level", a);
    else if (unitAlt) snprintf(v, sizeof(v), "%.15s  %+.1fm/s", a, p.vertRateFpm * 0.00508f);
    else              snprintf(v, sizeof(v), "%.15s  %+dfpm", a, p.vertRateFpm);
  }
  detailRow(0, "ALTITUDE", v, TFT_WHITE);

  if (p.selAltFt != NO_VALUE) fmtAltitude(v, sizeof(v), p.selAltFt);
  else                        snprintf(v, sizeof(v), "---");
  detailRow(1, "SEL ALT", v, TFT_WHITE);

  fmtSpeed(v, sizeof(v), p.speedKt);
  if (p.iasKt != NO_VALUE) appendf(v, sizeof(v), "  IAS %d", p.iasKt);
  if (p.mach >= 0)         appendf(v, sizeof(v), "  M%.2f", p.mach);
  detailRow(2, "SPEED", v, TFT_WHITE);

  if (p.trackDeg >= 0) snprintf(v, sizeof(v), "%03d deg", ((int)lroundf(p.trackDeg)) % 360);
  else                 snprintf(v, sizeof(v), "---");
  detailRow(3, "TRACK", v, TFT_WHITE);

  // Transponder kodu; acil durum kodları kırmızı yazılır
  const bool emergency = squawkEmergency(p.squawk, p.emergency);
  if (!p.squawk[0]) {
    if (emergency) snprintf(v, sizeof(v), "EMERGENCY (%.9s)", p.emergency[0] ? p.emergency : "SOS");
    else           snprintf(v, sizeof(v), "---");
  } else if (emergency) snprintf(v, sizeof(v), "%.4s  EMERGENCY", p.squawk);
  else                  snprintf(v, sizeof(v), "%.4s", p.squawk);
  detailRow(4, "SQUAWK", v, emergency ? red : (uint16_t)TFT_WHITE);

  fmtDistance(a, sizeof(a), p.distanceKm);
  snprintf(v, sizeof(v), "%.15s  BRG %03d", a, ((int)lroundf(p.bearingDeg)) % 360);
  detailRow(5, "DISTANCE", v, TFT_WHITE);

  snprintf(v, sizeof(v), "%.4f / %.4f", p.lat, p.lon);
  detailRow(6, "POSITION", v, TFT_WHITE);

  // Uçağın kendi ölçtüğü rüzgâr ve dış sıcaklık (her uçak göndermez)
  v[0] = '\0';
  if (p.windDir != NO_VALUE && p.windKt != NO_VALUE) snprintf(v, sizeof(v), "%03d/%dkt", p.windDir, p.windKt);
  if (p.oatC != NO_VALUE) appendf(v, sizeof(v), "%s%dC", v[0] ? "  " : "", p.oatC);
  if (!v[0]) snprintf(v, sizeof(v), "---");
  detailRow(7, "WIND/OAT", v, TFT_WHITE);

  const char* cat = categoryName(p.category);
  if (cat[0])             snprintf(v, sizeof(v), "%.12s (%.2s)", cat, p.category);
  else if (p.category[0]) snprintf(v, sizeof(v), "%.2s", p.category);
  else                    snprintf(v, sizeof(v), "---");
  detailRow(8, "CATEGORY", v, TFT_WHITE);

  // Dip not: veri ne kadar taze
  lcd.fillRect(12, DET_ROW_Y0 + DET_ROWS * DET_ROW_H, 456, 14, TFT_BLACK);
  lcd.setTextDatum(top_center);
  if (selLost) {
    lcd.setTextSize(1);
    lcd.setTextColor(red, TFT_BLACK);
    lcd.drawString("NO LONGER IN RANGE - showing the last known data", 240, DET_ROW_Y0 + DET_ROWS * DET_ROW_H + 3);
  } else if (p.coasting) {
    snprintf(v, sizeof(v), "no signal for %d s - position is estimated", (int)((p.dataMs - p.lastRealMs) / 1000));
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(v, 240, DET_ROW_Y0 + DET_ROWS * DET_ROW_H + 3);
  } else if (p.seenS >= 0) {
    snprintf(v, sizeof(v), "last message %.1f s ago", p.seenS);
    if (p.rssi != 0) appendf(v, sizeof(v), ", %.1f dB", p.rssi);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(v, 240, DET_ROW_Y0 + DET_ROWS * DET_ROW_H + 3);
  }
}

// Alttaki düğmeler. TRACK açıkken uçak radarda beyaz halkayla işaretlenir ve
// tarama efektiyle kaybolmaz.
static void drawDetailButtons() {
  const bool tracking = strcmp(trackHex, selPlane.hex) == 0;
  uiButton(DET_BACK_X,  DET_BTN_Y, DET_BACK_W,  DET_BTN_H, "BACK", false);
  uiButton(DET_TRACK_X, DET_BTN_Y, DET_TRACK_W, DET_BTN_H, tracking ? "TRACK: ON" : "TRACK: OFF", tracking);
}

static void drawDetail() {
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(MARGIN, MARGIN, 470, 470, green);
  drawDetailHeader();
  drawDetailRows();
  drawDetailButtons();
}

// planes[idx] için ayrıntı sayfasını açar; uçak radarda işaretlenir ve
// güzergâhı sorulur
static void openDetail(int idx, bool fromRadar) {
  selPlane = planes[idx];
  selLost = false;
  detailFromRadar = fromRadar;
  snprintf(trackHex, sizeof(trackHex), "%s", selPlane.hex);
  findTrackedPlane();
  if (selPlane.src == AC_SRC_ADSB) requestRoute(selPlane.hex, selPlane.callsign);
  screen = SCR_DETAIL;
  drawDetail();
}

// Yeni veri geldi: seçili uçağı ICAO koduyla bul ve sayfayı yenile
static void updateDetail() {
  selLost = true;
  for (int i = 0; i < planeCount; i++) {
    if (strcmp(planes[i].hex, selPlane.hex) == 0) {
      selPlane = planes[i];
      selLost = false;
      break;
    }
  }
  drawDetailHeader();
  drawDetailRows();
}

// ---------- Dokunmatik testi ----------
static void drawTouchTest() {
  uiTitle("TOUCH TEST");
  uiCenterText("Touch the screen: a dot should", 60, greenBright);
  uiCenterText("appear right under your finger.", 84, greenBright);
  const int mx[5] = {40, 440, 40, 440, 240}, my[5] = {150, 150, 380, 380, 265};
  for (int i = 0; i < 5; i++) {           // hedef artıları
    lcd.drawFastHLine(mx[i] - 12, my[i], 25, green);
    lcd.drawFastVLine(mx[i], my[i] - 12, 25, green);
  }
  uiButton(170, 408, 140, 56, "BACK", false);
}

static void touchTestPoint(int x, int y) {
  char buf[24];
  if (inRect(x, y, 170, 408, 140, 56)) return;          // BACK düğmesinin üstü
  lcd.fillCircle(x, y, 4, TFT_YELLOW);
  snprintf(buf, sizeof(buf), " X=%3d  Y=%3d ", x, y);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(buf, 240, 112);
}

// ---------- WiFi ağ listesi ----------
const int WL_MAX = 24, WL_ROWS = 6, WL_ROW_Y0 = 54, WL_ROW_H = 56;
const int WL_BTN_Y = 400, WL_BTN_H = 60;
static char (*scanSsid)[33] = nullptr;   // 5.52: PSRAM (memInit)
static int8_t scanRssi[WL_MAX];
static bool   scanOpen[WL_MAX];
static int    scanCount = 0, scanPage = 0;

static char selSsid[33] = "";             // listeden seçilen ağ
static bool selOpen = false;
// Arka plan bağlantıları DMR modunda da sürer (ekran açılıp kapanınca yeniden bağlanılmaz). DMR modunda
// iç bellek azalırsa (DMR akışı TLS kullanır, şifreleme iç bellekte çalışır) bu moddan çıkana kadar bekletilir.
static bool bgLowMem = false;
static bool aprsActive() { return !wifiSetupActive && (appMode == MODE_APRS || screen == SCR_RF_LINKS || screen == SCR_APRS_NET || screen == SCR_APRS_FRIENDS || screen == SCR_APRS_PROX || screen == SCR_HAM_OPEN || screen == SCR_HAM_OPEN_DET || (bgAprs && !(appMode == MODE_DMR && bgLowMem))); }
static bool meshActive() { return !wifiSetupActive && (appMode == MODE_MESH || (bgMesh && !(appMode == MODE_DMR && bgLowMem))); }

// ---------- iç bellek uyarısı (sürüm 5.51) ----------
// 5.44 - 5.48'de iç RAM tükendi (boş 3,4 KB): hiçbir yere bağlanılamadı, Wi-Fi açılışta çöktü; simülatör ve CI bunu
// göremez. Bu bekçi boş iç belleği 5 saniyede bir ölçer; MEM_LOW_FREE'nin ya da en büyük blok MEM_LOW_BLOCK'un altına
// inince HOME'un alt satırında ve SYS INFO'da uyarır, seri porta yazar. Eşikler ölçüme değil tahmine dayanır
// (DMR modundaki bekçi 28000 / 16000 kullanıyor); kartta görülen değerlere göre ayarlanabilir.
const size_t   MEM_LOW_FREE = 16000, MEM_LOW_BLOCK = 8000, MEM_LOW_CLEAR = 4000;
static bool     memLow = false;
static uint32_t memLowLogMs = 0, memLowCount = 0;

static void memWatchService(uint32_t now) {
  static uint32_t lastMs = 0;
  static bool told = false;
  if (now - lastMs < 5000) return;
  lastMs = now;
  const size_t freeInt = heap_caps_get_free_size(MALLOC_CAP_INTERNAL), block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  if (!told && now > 60000) {                           // açılıştan bir dakika sonra tek satır: sürümler arasında karşılaştırmak için
    told = true;
    Serial.printf("Bellek: ic bos %u, en buyuk blok %u, en dusuk %u, PSRAM bos %u\n", (unsigned)freeInt, (unsigned)block,
                  (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    memStackLine();                                     // 5.52: yığınları kırpmadan önce ölçmek için
    Serial.printf("Bellek: radar tuvali %s (bugune dek %lu kez ayrildi)\n", radarCanvas.getBuffer() == nullptr ? "bellekte degil" : radarCanvasInPsram ? "PSRAM'de" : "ic bellekte", (unsigned long)radarCanvasAllocs);
  }
  const bool low = memLow ? (freeInt < MEM_LOW_FREE + MEM_LOW_CLEAR || block < MEM_LOW_BLOCK + MEM_LOW_CLEAR / 2)      // (histerezis)
                          : (freeInt < MEM_LOW_FREE || block < MEM_LOW_BLOCK);
  if (low && (!memLow || now - memLowLogMs > 600000UL)) {
    memLowLogMs = now;
    if (!memLow) memLowCount++;
    Serial.printf("Bellek: IC BELLEK AZ (bos %u, en buyuk blok %u): baglantilar kurulamayabilir\n", (unsigned)freeInt, (unsigned)block);
  }
  if (!low && memLow) Serial.printf("Bellek: ic bellek yeniden yeterli (bos %u)\n", (unsigned)freeInt);
  memLow = low;
}

// Ana döngüden: DMR modunda iç belleği izler; azalırsa arka plan bağlantılarını DMR modu boyunca bekletir
static void bgMemService(uint32_t now) {
  static uint32_t lastMs = 0;
  if (appMode != MODE_DMR) { bgLowMem = false; return; }
  if (bgLowMem || (!bgAprs && !bgMesh) || now - lastMs < 2000) return;
  lastMs = now;
  const size_t freeInt = heap_caps_get_free_size(MALLOC_CAP_INTERNAL), block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  if (freeInt < 28000 || block < 16000) {
    bgLowMem = true;
    Serial.printf("Arka plan: ic bellek az (bos %u, en buyuk blok %u), DMR modunda APRS/MESH bekletiliyor\n", (unsigned)freeInt, (unsigned)block);
  }
}

static void showScreen(int id);
// ---------- Ekran uykusu ve LED (HOME > SETTINGS > SCREEN & LED) ----------
enum { XSET_SLEEP = 0, XSET_STATUS, XSET_MSG, XSET_BRIGHT, XSET_ROT, XSET_TOUCH, XSET_ROWS };
const int XSET_BACK_X = 20, XSET_THEME_X = 250, XSET_BTN_W = 210;      // alt sıra: BACK ve THEME & CYCLE

static void drawScreenLedRow(int row) {
  char v[20];
  switch (row) {
    case XSET_SLEEP:
      if (SLEEP_MIN[sleepIdx] == 0) snprintf(v, sizeof(v), "NEVER"); else snprintf(v, sizeof(v), "%d MIN", (int)SLEEP_MIN[sleepIdx]);
      drawValueRow(row, "SCREEN OFF AFTER", v);
      break;
    case XSET_STATUS: drawValueRow(row, "STATUS LED", ledStatus ? "ON" : "OFF");   break;
    case XSET_MSG:    drawValueRow(row, "MESSAGE LED", ledMsg ? "ON" : "OFF");     break;
    case XSET_BRIGHT: drawValueRow(row, "LED BRIGHTNESS", ledBright == 0 ? "LOW" : ledBright == 1 ? "MEDIUM" : "HIGH"); break;
    case XSET_ROT:    snprintf(v, sizeof(v), "%d deg", displayRotation * 90); drawValueRow(row, "ROTATION", v); break;
    default:          drawValueRow(row, "TOUCH TEST", ">");                        break;
  }
}

static void drawScreenLed() {
  uiTitle("SCREEN & LED");
  for (int i = 0; i < XSET_ROWS; i++) drawScreenLedRow(i);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("screen off: black (backlight stays on), radar + DMR paused - touch wakes", 240, SET_Y0 + XSET_ROWS * SET_DY + 4);
  lcd.drawString("LED: green/red = running / no WiFi - yellow = APRS, blue = MESH message", 240, SET_Y0 + XSET_ROWS * SET_DY + 18);
  lcd.drawString("ROTATION: turns the picture 90 degrees with every tap", 240, SET_Y0 + XSET_ROWS * SET_DY + 32);
  uiButton(XSET_BACK_X, SET_BACK_Y, XSET_BTN_W, SET_BACK_H, "BACK", false);
  uiButton(XSET_THEME_X, SET_BACK_Y, XSET_BTN_W, SET_BACK_H, "THEME & CYCLE", false);
}

static void screenLedSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("slp", sleepIdx);
  prefs.putUChar("lds", ledStatus ? 1 : 0);
  prefs.putUChar("ldm", ledMsg ? 1 : 0);
  prefs.putUChar("ldb", ledBright);
  prefs.end();
}

static void screenLedTap(int row) {
  switch (row) {
    case XSET_SLEEP:  sleepIdx = (uint8_t)((sleepIdx + 1) % 5);   break;
    case XSET_STATUS: ledStatus = !ledStatus;                     break;
    case XSET_MSG:    ledMsg = !ledMsg;                           break;
    case XSET_BRIGHT: ledBright = (uint8_t)((ledBright + 1) % 3); break;
    case XSET_ROT:                                      // ekran hemen yeni yönde yeniden çizilir
      displayRotation = (displayRotation + 1) & 3;
      applyRotation();
      saveSettings();
      drawScreenLed();
      return;
    default:          showScreen(SCR_TOUCH_TEST);                 return;
  }
  screenLedSave();
  drawScreenLedRow(row);
}

// Ekranı kapatır: siyah ekran, çizim yok. Bağlantılar (APRS / MESH) sürer; radar ve DMR veri çekmez.
static void screenSleep() {
  if (screen == SCR_SLEEP) return;
  sleepPrevScreen = screen;
  Serial.printf("Ekran: %d dk islem yok, kapatildi (sayfa %d)\n", (int)SLEEP_MIN[sleepIdx], screen);
  showScreen(SCR_SLEEP);
}

// Uykudaysa ekranı kapandığı sayfayla geri açar (dokunuş, BOOT, uydu uyarısı)
static void screenWake() {
  lastActivityMs = millis();
  if (screen != SCR_SLEEP) return;
  const int back = sleepPrevScreen >= 0 ? sleepPrevScreen : (int)SCR_HOME;
  sleepPrevScreen = -1;
  if (appMode == MODE_RADAR) fetchWanted = true;        // radar: veriyi beklemeden yenile
  Serial.println("Ekran: acildi");
  showScreen(back);
}

static void sleepService(uint32_t now) {
  if (SLEEP_MIN[sleepIdx] == 0 || screen == SCR_SLEEP || splitScreen || wifiSetupActive) return;
  if (screen == SCR_KEYBOARD || screen == SCR_TOUCH_TEST || screen == SCR_WEB || screen == SCR_HAM_CWRX || screen == SCR_HAM_DTMF || screen == SCR_HAM_SSTV || screen == SCR_APRS_RF || screen == SCR_KEYER || sstvTxOn || sstvTxCountMs) { lastActivityMs = now; return; }      // yazarken / test ederken kapanmaz
  // (lastActivityMs, döngünün başında alınan "now"dan sonra yazılmış olabilir: dokunuşla uyanırken screenWake millis()'i yazar.
  //  İşaretsiz çıkarma o zaman taşar ve ekran uyanır uyanmaz yeniden kapanıyordu.)
  if ((int32_t)(now - lastActivityMs) < 0) return;
  if (now - lastActivityMs >= (uint32_t)SLEEP_MIN[sleepIdx] * 60000UL) screenSleep();
}

// Acil durum paketi gelen istasyon için alarmı başlatır (aprsUpdateStations'tan)
static void aprsEmergencyCheck(int index, uint32_t nowMs) {
  if (!emgAlarmOn || index < 0 || index >= stationCount) return;
  const AprsStation& st = stations[index];
  if (st.isObject || strcasecmp(st.name, cfgCall) == 0) return;          // nesneler ve kendi paketimiz sayılmaz
  const bool same = strcmp(emgCall, st.name) == 0;
  if (same && (emgActive || (emgStartMs != 0 && nowMs - emgStartMs < 1800000UL))) return;
  snprintf(emgCall, sizeof(emgCall), "%s", st.name);
  emgActive = true;
  emgStartMs = nowMs ? nowMs : 1;
  uiBadgeKey = -1;
  Serial.printf("APRS ACIL DURUM: %s (Mic-E Emergency)\n", emgCall);
  screenWake();
  if (!emgInQuiet && sndQuietNow()) Serial.println("APRS ACIL DURUM: sessiz saat, ses yok");
  else if (sndBegin()) { audioBeep(1760, 300); audioBeep(1175, 300); audioBeep(1760, 300); audioBeep(1175, 300); }
}

// Durum LED'i. Okunmamış mesaj: 1,2 saniyede bir kısa yanış (APRS sarı, MESH mavi; ikisi de varsa sırayla).
// Yoksa 5 saniyede bir çok kısa yanış: WiFi bağlıysa yeşil, değilse kırmızı. Yalnızca renk değişince yazılır.
static void ledService(uint32_t now) {
  static uint32_t lastKey = 0xFFFFFFFFUL;
  const uint8_t lv = LED_LEVEL[ledBright % 3];
  uint8_t r = 0, g = 0, b = 0;
  const int a = msgUnread(), m = (int)meshUnread;
  if (emgActive || acEmgActive) {                       // acil durum: hızlı kırmızı (LED ayarlarından bağımsız)
    if (now % 400 < 200) r = lv < 24 ? 24 : lv;
  } else if (ledMsg && (a > 0 || m > 0)) {
    if (now % 1200 < 150) {
      const bool mesh = m > 0 && (a == 0 || ((now / 1200) & 1));
      if (mesh) b = lv; else { r = lv; g = (uint8_t)(lv * 2 / 3); }
    }
  } else if (ledStatus) {
    if (now % 5000 < 70) { if (WiFi.status() == WL_CONNECTED) g = lv; else r = lv; }
  }
  const uint32_t key = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  if (key == lastKey) return;
  lastKey = key;
  rgbLedWrite(PIN_STATUS_LED, r, g, b);
}

static bool wifiSetupFromBoot = false;

// Çevredeki ağları tarar (2-4 saniye sürer)
static void wifiScan() {
  uiTitle("WIFI SETUP");
  uiCenterText("SCANNING...", 220, greenBright);

  // Yanlış şifreyle sürekli bağlanmayı denemek taramayı engeller
  if (WiFi.status() != WL_CONNECTED) WiFi.disconnect();
  const int n = WiFi.scanNetworks();

  scanCount = 0;
  for (int i = 0; i < n && scanCount < WL_MAX; i++) {
    const String ssid = WiFi.SSID(i);
    if (ssid.length() == 0 || ssid.length() > 32) continue;   // gizli ağ
    bool seen = false;                                        // aynı ağın diğer vericileri
    for (int k = 0; k < scanCount; k++) {
      if (strcmp(scanSsid[k], ssid.c_str()) == 0) seen = true;
    }
    if (seen) continue;
    snprintf(scanSsid[scanCount], sizeof(scanSsid[0]), "%s", ssid.c_str());
    scanRssi[scanCount] = (int8_t)WiFi.RSSI(i);
    scanOpen[scanCount] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
    scanCount++;
  }
  WiFi.scanDelete();
  scanPage = 0;
  Serial.printf("WiFi taramasi: %d ag bulundu\n", scanCount);
}

static void drawWifiList() {
  char buf[40];
  uiTitle("SELECT NETWORK");
  if (scanCount == 0) uiCenterText("NO NETWORKS FOUND", 240, greenDim);

  for (int r = 0; r < WL_ROWS; r++) {
    const int i = scanPage * WL_ROWS + r;
    if (i > scanCount) break;
    const int y = WL_ROW_Y0 + r * WL_ROW_H;
    lcd.drawRect(12, y, 456, WL_ROW_H - 6, greenDim);
    if (i == scanCount) {                               // listenin sonu: adı elle yazılan (gizli) ağ
      lcd.setTextDatum(top_left);
      lcd.setTextSize(2);
      lcd.setTextColor(greenBright, TFT_BLACK);
      lcd.drawString("HIDDEN NETWORK...", 22, y + 8);
      lcd.setTextSize(1);
      lcd.setTextColor(green, TFT_BLACK);
      lcd.drawString("type the network name", 22, y + 34);
      break;
    }

    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.30s", scanSsid[i]);
    lcd.drawString(buf, 22, y + 8);

    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%d dBm   %s", scanRssi[i], scanOpen[i] ? "OPEN" : "SECURED");
    lcd.drawString(buf, 22, y + 34);

    for (int b = 0; b < 4; b++) {                       // sinyal çubukları
      const int bh = 8 + b * 6;
      const bool on = scanRssi[i] > -90 + b * 10;
      lcd.fillRect(420 + b * 10, y + 40 - bh, 7, bh, on ? greenBright : greenDark);
    }
  }

  if (scanCount + 1 > WL_ROWS) {
    snprintf(buf, sizeof(buf), "%d/%d", scanPage + 1, (scanCount + 1 + WL_ROWS - 1) / WL_ROWS);
    lcd.setTextDatum(top_center);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(buf, 240, WL_BTN_Y - 11);
  }
  uiButton(12,  WL_BTN_Y, 132, WL_BTN_H, "RESCAN", false);
  uiButton(152, WL_BTN_Y, 84,  WL_BTN_H, "<", false);
  uiButton(244, WL_BTN_Y, 84,  WL_BTN_H, ">", false);
  uiButton(336, WL_BTN_Y, 132, WL_BTN_H, "BACK", false);
}

// ---------- Ekran klavyesi ----------
// Tuş numaraları: 0-9 üst sıra, 10-18 orta sıra, 19 SHIFT, 20-26 alt sıra,
// 27 DEL, 28 harf/rakam geçişi, 29 boşluk, 30 CANCEL, 31 OK
const int KB_KEYS = 32;
enum { KEY_NONE = 0, KEY_SHIFT = -1, KEY_DEL = -2, KEY_MODE = -3, KEY_CANCEL = -4, KEY_OK = -5 };
enum { KB_WIFI_PASS = 1, KB_LOC_NAME, KB_LOC_LAT, KB_LOC_LON, KB_CALLSIGN, KB_BCN_COMMENT, KB_BCN_STATUS, KB_MSG_TO, KB_MSG_TEXT, KB_DMR_TG, KB_DMR_ID, KB_DMR_PASS, KB_DMR_MASTER, KB_RPT_NAME, KB_RPT_FREQ, KB_RPT_TONE, KB_QUICK_CALL, KB_QUICK_PREFIX, KB_QUICK_TEXT, KB_MESH_HOST, KB_MESH_USER, KB_MESH_PASS, KB_MESH_ROOT, KB_MESH_CHAN, KB_MESH_TEXT, KB_WIFI_SSID, KB_GRID, KB_CALC_FREQ, KB_CALC_PWR, KB_CALC_SWR, KB_LOG_CALL, KB_LOG_FREQ, KB_LOG_RSTS, KB_LOG_RSTR, KB_LOG_NOTE, KB_LOG_TIME, KB_LOG_FIND, KB_PREFIX, KB_MORSE_TEXT, KB_METAR, KB_DXC_HOST, KB_DXC_WATCH, KB_ADSB_URL, KB_SAT_CATNR, KB_MESH_PORT, KB_MESH_PSK, KB_APRS_SERVER, KB_APRS_PORT, KB_LOC_ALT, KB_SAT_DX, KB_FRIEND, KB_KEYER };   // klavyenin ne için açıldığı

// ---------- WIFI sayfası: kayıtlı ağlar ----------
const int WN_ROW_Y0 = 128, WN_ROW_H = 64;
const int WP_ADD_X = 12, WP_ADD_W = 96, WP_REC_X = 116, WP_REC_W = 152, WP_WEB_X = 276, WP_WEB_W = 96, WP_BACK_X = 380, WP_BACK_W = 88;      // alt düğmeler
static bool     selHidden = false;                      // klavyeden adı yazılan gizli ağ
static int      wifiKbBack = SCR_WIFI_LIST;             // şifre klavyesinden vazgeçilince dönülecek sayfa
static uint32_t wifiForgetMs = 0;                       // FORGET satırına ilk dokunuş

static int wifiScanRssi(const char* ssid) {             // son taramada görüldüyse sinyali, yoksa 0
  for (int k = 0; k < scanCount; k++) if (strcmp(scanSsid[k], ssid) == 0) return scanRssi[k];
  return 0;
}

static void wifiBars(int x, int y, int rssi) {
  for (int b = 0; b < 4; b++) {
    const int bh = 8 + b * 6;
    lcd.fillRect(x + b * 10, y - bh, 7, bh, (rssi != 0 && rssi > -90 + b * 10) ? greenBright : greenDark);
  }
}

static void drawWifiPage() {
  char buf[72];
  uiTitle("WIFI");
  const bool conn = WiFi.status() == WL_CONNECTED;
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  if (conn) {
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "connected: %.24s", WiFi.SSID().c_str());
  } else {
    lcd.setTextColor(uiRgb(255, 80, 80), TFT_BLACK);
    snprintf(buf, sizeof(buf), "not connected");
  }
  lcd.drawString(buf, 240, 50);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  if (conn) snprintf(buf, sizeof(buf), "%d dBm - channel %d - IP %s%s", (int)WiFi.RSSI(), (int)WiFi.channel(), WiFi.localIP().toString().c_str(), wifiMetered ? " - DATA SAVER" : "");
  else      snprintf(buf, sizeof(buf), "looking for a saved network every 30 s");
  lcd.drawString(buf, 240, 76);
  snprintf(buf, sizeof(buf), "MAC %s - drops since start: %lu", WiFi.macAddress().c_str(), (unsigned long)wifiDrops);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(buf, 240, 90);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString("SAVED NETWORKS (tap for options)", 14, 112);

  for (int i = 0; i < WIFI_NETS; i++) {
    const int y = WN_ROW_Y0 + i * WN_ROW_H;
    lcd.drawRect(12, y, 456, WN_ROW_H - 8, i < wifiNetCount ? greenDim : greenDark);
    lcd.setTextDatum(top_left);
    if (i >= wifiNetCount) {
      lcd.setTextSize(1);
      lcd.setTextColor(greenDark, TFT_BLACK);
      lcd.drawString("(empty)", 22, y + 22);
      continue;
    }
    const WifiNet& nt = wifiNets[i];
    const bool here = conn && strcmp(WiFi.SSID().c_str(), nt.ssid) == 0;
    const int rssi = here ? (int)WiFi.RSSI() : wifiScanRssi(nt.ssid);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.30s", nt.ssid);
    lcd.drawString(buf, 22, y + 8);
    if (here)            snprintf(buf, sizeof(buf), "connected");
    else if (rssi != 0)  snprintf(buf, sizeof(buf), "in range, %d dBm", rssi);
    else                 snprintf(buf, sizeof(buf), (nt.flags & WN_HIDDEN) ? "hidden network" : "not in range");
    if (nt.flags & WN_FIRST)   snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), " - FIRST");
    if (nt.flags & WN_METERED) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), " - DATA SAVER");
    if (nt.flags & WN_LOC)     snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), " - LOC: %.16s", nt.locName);
    lcd.setTextSize(1);
    lcd.setTextColor(here ? greenBright : green, TFT_BLACK);
    lcd.drawString(buf, 22, y + 36);
    wifiBars(420, y + 42, rssi);
  }
  uiButton(WP_ADD_X,  WL_BTN_Y, WP_ADD_W,  WL_BTN_H, "ADD", false);
  uiButton(WP_REC_X,  WL_BTN_Y, WP_REC_W,  WL_BTN_H, "RECONNECT", false);
  uiButton(WP_WEB_X,  WL_BTN_Y, WP_WEB_W,  WL_BTN_H, "WEB", false);
  uiButton(WP_BACK_X, WL_BTN_Y, WP_BACK_W, WL_BTN_H, "BACK", false);
}

enum { WNR_CONNECT = 0, WNR_PRIORITY, WNR_SAVER, WNR_LOC, WNR_PASS, WNR_FORGET, WNR_ROWS };

static void drawWifiNetRow(int row) {
  char v[28];
  if (wifiSelNet < 0 || wifiSelNet >= wifiNetCount) return;
  const WifiNet& nt = wifiNets[wifiSelNet];
  const bool here = WiFi.status() == WL_CONNECTED && strcmp(WiFi.SSID().c_str(), nt.ssid) == 0;
  switch (row) {
    case WNR_CONNECT:
      if (here)                            snprintf(v, sizeof(v), "CONNECTED");
      else if (wifiScanRssi(nt.ssid) != 0) snprintf(v, sizeof(v), "%d dBm >", wifiScanRssi(nt.ssid));
      else                                 snprintf(v, sizeof(v), "NOT IN RANGE >");
      drawValueRow(row, "CONNECT NOW", v);
      break;
    case WNR_PRIORITY: drawValueRow(row, "PRIORITY", (nt.flags & WN_FIRST) ? "FIRST" : "NORMAL");   break;
    case WNR_SAVER:    drawValueRow(row, "DATA SAVER", (nt.flags & WN_METERED) ? "ON" : "OFF");     break;
    case WNR_LOC:
      if (nt.flags & WN_LOC) snprintf(v, sizeof(v), "%.16s", nt.locName); else snprintf(v, sizeof(v), "OFF");
      drawValueRow(row, "LOCATION HERE", v);
      break;
    case WNR_PASS:     drawValueRow(row, "PASSWORD", "CHANGE >");                                   break;
    default:
      drawValueRow(row, "FORGET NETWORK", (wifiForgetMs && millis() - wifiForgetMs < 5000) ? "TAP AGAIN TO ERASE" : ">");
      break;
  }
}

static void drawWifiNet() {
  char buf[40];
  if (wifiSelNet < 0 || wifiSelNet >= wifiNetCount) { showScreen(SCR_WIFI); return; }
  snprintf(buf, sizeof(buf), "%.30s", wifiNets[wifiSelNet].ssid);
  uiTitle(buf);
  for (int i = 0; i < WNR_ROWS; i++) drawWifiNetRow(i);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  const int y = SET_Y0 + WNR_ROWS * SET_DY;
  lcd.drawString("FIRST: chosen before the others when several are in range", 240, y + 2);
  lcd.drawString("DATA SAVER: no map download, no DMR, slower radar (phone hotspot)", 240, y + 14);
  lcd.drawString("LOCATION HERE: connecting to this network selects this location", 240, y + 26);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

static void wifiNetTap(int row) {
  if (wifiSelNet < 0 || wifiSelNet >= wifiNetCount) return;
  WifiNet& nt = wifiNets[wifiSelNet];
  if (row != WNR_FORGET) wifiForgetMs = 0;
  switch (row) {
    case WNR_CONNECT:
      snprintf(selSsid, sizeof(selSsid), "%s", nt.ssid);
      selOpen = nt.pass[0] == 0;
      selHidden = (nt.flags & WN_HIDDEN) != 0;
      wifiConnectSelected(nt.pass);
      return;
    case WNR_PRIORITY:
      if (nt.flags & WN_FIRST) nt.flags &= ~WN_FIRST;
      else { for (int i = 0; i < wifiNetCount; i++) wifiNets[i].flags &= ~WN_FIRST; nt.flags |= WN_FIRST; }      // yalnızca bir ağ FIRST olur
      break;
    case WNR_SAVER:
      nt.flags ^= WN_METERED;
      if (wifiSelNet == wifiCurNet) wifiMetered = (nt.flags & WN_METERED) != 0;
      break;
    case WNR_LOC:
      if (nt.flags & WN_LOC) nt.flags &= ~WN_LOC;
      else { nt.flags |= WN_LOC; snprintf(nt.locName, sizeof(nt.locName), "%s", homeName); nt.lat = homeLat; nt.lon = homeLon; }      // şu anki LOCATION ayarı
      break;
    case WNR_PASS:
      snprintf(selSsid, sizeof(selSsid), "%s", nt.ssid);
      selOpen = false;
      selHidden = (nt.flags & WN_HIDDEN) != 0;
      wifiKbBack = SCR_WIFI_NET;
      openKeyboard(KB_WIFI_PASS, "PASSWORD FOR", selSsid, "", 63, 0);
      return;
    default:
      if (wifiForgetMs && millis() - wifiForgetMs < 5000) {
        wifiForgetMs = 0;
        lcd.fillScreen(TFT_BLACK);
        wifiNetForget(wifiSelNet);
        showScreen(SCR_WIFI);
        return;
      }
      wifiForgetMs = millis() ? millis() : 1;
      drawWifiNetRow(row);
      return;
  }
  wifiNetsSave();
  drawWifiNetRow(row);
}

// RECONNECT: yeniden tarar, menzildeki en uygun kayıtlı ağa bağlanır
static void wifiReconnect() {
  wifiScan();
  int best = -1, bestRssi = -200;
  bool bestFirst = false;
  for (int i = 0; i < wifiNetCount; i++) {
    const int rssi = wifiScanRssi(wifiNets[i].ssid);
    const bool first = (wifiNets[i].flags & WN_FIRST) != 0;
    if (rssi == 0 && !(wifiNets[i].flags & WN_HIDDEN)) continue;
    if (best < 0 || (first && !bestFirst) || (first == bestFirst && rssi != 0 && rssi > bestRssi)) { best = i; bestRssi = rssi != 0 ? rssi : -199; bestFirst = first; }
  }
  if (best < 0) { drawWifiPage(); uiCenterText("NO SAVED NETWORK IN RANGE", 372, TFT_YELLOW); return; }
  snprintf(selSsid, sizeof(selSsid), "%s", wifiNets[best].ssid);
  selOpen = wifiNets[best].pass[0] == 0;
  selHidden = (wifiNets[best].flags & WN_HIDDEN) != 0;
  wifiConnectSelected(wifiNets[best].pass);
}

static void wifiPageTap(int x, int y) {
  if (inRect(x, y, WP_ADD_X, WL_BTN_Y, WP_ADD_W, WL_BTN_H)) {   // ADD: tarama listesi
    wifiScan();
    wifiKbBack = SCR_WIFI_LIST;
    showScreen(SCR_WIFI_LIST);
  } else if (inRect(x, y, WP_REC_X, WL_BTN_Y, WP_REC_W, WL_BTN_H)) {
    wifiReconnect();
  } else if (inRect(x, y, WP_WEB_X, WL_BTN_Y, WP_WEB_W, WL_BTN_H)) {      // WEB: yönetim paneli (yalnızca o sayfa açıkken çalışır)
    webStart();
    showScreen(SCR_WEB);
  } else if (inRect(x, y, WP_BACK_X, WL_BTN_Y, WP_BACK_W, WL_BTN_H)) {
    leaveWifiSetup();
  } else {
    for (int i = 0; i < wifiNetCount; i++) {
      if (inRect(x, y, 12, WN_ROW_Y0 + i * WN_ROW_H, 456, WN_ROW_H - 8)) { wifiSelNet = i; wifiForgetMs = 0; showScreen(SCR_WIFI_NET); break; }
    }
  }
}


static const char* const KB_ROWS[4][3] = {
  {"qwertyuiop", "asdfghjkl", "zxcvbnm"},               // 0: küçük harf
  {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"},               // 1: büyük harf
  {"1234567890", "-/:;()$&@", ".,?!'\"_"},              // 2: rakam ve işaretler
  {"[]{}#%^*+=", "\\|~<>`   ", ".,?!'\"_"},             // 3: diğer işaretler
};

static char kbText[65] = "";
static int  kbMaxLen   = 63;
static int  kbMode     = 0;
static int  kbPurpose  = 0;
static char kbPrompt[28] = "";            // üst satır: ne istendiği
static char kbTitle[40] = "";             // ikinci satır: ağ adı, ipucu vb.
static int  kbFlashKey = -1;              // basıldığı için parlak çizilen tuş
static uint32_t kbFlashUntil = 0;

static void kbKeyRect(int k, int& x, int& y, int& w, int& h) {
  const int pitch = 48, kw = 44, y0 = 126, dy = 64;
  h = 58;
  if (k < 10)       { x = 2 + k * pitch;          y = y0;          w = kw; }
  else if (k < 19)  { x = 26 + (k - 10) * pitch;  y = y0 + dy;     w = kw; }
  else if (k == 19) { x = 2;                      y = y0 + 2 * dy; w = 66; }
  else if (k < 27)  { x = 74 + (k - 20) * pitch;  y = y0 + 2 * dy; w = kw; }
  else if (k == 27) { x = 412;                    y = y0 + 2 * dy; w = 66; }
  else if (k == 28) { x = 2;                      y = y0 + 3 * dy; w = 92; }
  else if (k == 29) { x = 98;                     y = y0 + 3 * dy; w = 380; }
  else if (k == 30) { x = 2;                      y = y0 + 4 * dy + 6; w = 234; h = 70; }
  else              { x = 244;                    y = y0 + 4 * dy + 6; w = 234; h = 70; }
}

// Tuşun o anki sayfadaki anlamı: > 0 ise karakter, < 0 ise özel tuş
static int kbKeyCode(int k) {
  if (k < 10)  return KB_ROWS[kbMode][0][k];
  if (k < 19)  { const char c = KB_ROWS[kbMode][1][k - 10]; return c == ' ' ? 0 : c; }   // boşluk: tuş yok
  if (k == 19) return KEY_SHIFT;
  if (k < 27)  return KB_ROWS[kbMode][2][k - 20];
  if (k == 27) return KEY_DEL;
  if (k == 28) return KEY_MODE;
  if (k == 29) return ' ';
  if (k == 30) return KEY_CANCEL;
  return KEY_OK;
}

static void kbDrawKey(int k, bool pressed) {
  int x, y, w, h;
  char label[8];
  kbKeyRect(k, x, y, w, h);
  const int code = kbKeyCode(k);
  if (code == KEY_NONE) {                               // bu sayfada kullanılmayan tuş
    lcd.fillRect(x, y, w, h, TFT_BLACK);
    return;
  }
  // Büyük harf kilidi açıkken SHIFT tuşu dolu görünür
  const bool active = pressed || (k == 19 && kbMode == 1);

  if (code > ' ') {                                     // tek karakter: iri yazılır
    label[0] = (char)code;
    label[1] = '\0';
    uiButton(x, y, w, h, "", active);
    lcd.setTextSize(3);
    lcd.drawString(label, x + w / 2, y + h / 2);
    return;
  }
  if (code == KEY_SHIFT)       snprintf(label, sizeof(label), "%s", kbMode < 2 ? "SHIFT" : (kbMode == 2 ? "#+=" : "123"));
  else if (code == KEY_DEL)    snprintf(label, sizeof(label), "DEL");
  else if (code == KEY_MODE)   snprintf(label, sizeof(label), "%s", kbMode < 2 ? "123" : "ABC");
  else if (code == KEY_CANCEL) snprintf(label, sizeof(label), "CANCEL");
  else if (code == KEY_OK)     snprintf(label, sizeof(label), "OK");
  else                         snprintf(label, sizeof(label), "SPACE");
  uiButton(x, y, w, h, label, active);
}

static void kbDrawText() {
  char buf[40];
  const int len = (int)strlen(kbText);
  const int visible = 34;                               // kutuya sığan karakter sayısı
  snprintf(buf, sizeof(buf), "%.34s_", len > visible ? kbText + (len - visible) : kbText);
  lcd.fillRect(8, 70, 464, 44, TFT_BLACK);
  lcd.drawRect(8, 70, 464, 44, greenBright);
  lcd.setTextDatum(middle_left);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(buf, 18, 92);
}

static void drawKeyboard() {
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(kbPrompt, 240, 8);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(kbTitle, 240, 36);
  kbDrawText();
  for (int k = 0; k < KB_KEYS; k++) kbDrawKey(k, false);
  kbFlashKey = -1;
}

static void drawAllKeys() {
  for (int k = 0; k < 30; k++) kbDrawKey(k, false);     // CANCEL ve OK değişmez
  kbFlashKey = -1;
}

static int kbKeyAt(int px, int py) {
  for (int k = 0; k < KB_KEYS; k++) {
    int x, y, w, h;
    kbKeyRect(k, x, y, w, h);
    if (inRect(px, py, x, y, w, h)) return k;
  }
  return -1;
}

// İkinci satırı kırmızı bir uyarıyla değiştirir (geçersiz giriş)
static void kbShowError(const char* message) {
  lcd.fillRect(0, 34, 480, 22, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(uiRgb(255, 80, 80), TFT_BLACK);
  lcd.drawString(message, 240, 36);
}

// startMode: 0 küçük harf, 1 büyük harf, 2 rakam sayfasıyla açılır
static void openKeyboard(int purpose, const char* prompt, const char* title, const char* initial, int maxLen, int startMode) {
  kbPurpose = purpose;
  kbMaxLen  = maxLen < (int)sizeof(kbText) - 1 ? maxLen : (int)sizeof(kbText) - 1;
  kbMode    = startMode;
  snprintf(kbPrompt, sizeof(kbPrompt), "%.26s", prompt);
  snprintf(kbTitle, sizeof(kbTitle), "%.38s", title);
  snprintf(kbText, sizeof(kbText), "%.*s", kbMaxLen, initial);
  screen = SCR_KEYBOARD;
  drawKeyboard();
}

// ---------- WiFi bağlantı denemesi ve sonucu ----------
const int RES_BTN_Y = 330, RES_BTN_H = 64;
static bool wifiResultOk = false;

static void drawWifiResult(bool ok) {
  char buf[48];
  wifiResultOk = ok;
  screen = SCR_WIFI_RESULT;
  uiTitle("WIFI SETUP");
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.32s", selSsid);
  lcd.drawString(buf, 240, 110);
  if (ok) {
    uiCenterText("CONNECTED", 160, greenBright);
    uiCenterText(WiFi.localIP().toString().c_str(), 196, TFT_WHITE);
    uiCenterText("Settings saved.", 232, green);
    uiButton(150, RES_BTN_Y, 180, RES_BTN_H, "OK", false);
  } else {
    uiCenterText("CONNECTION FAILED", 160, uiRgb(255, 80, 80));
    uiCenterText("Check the password and", 208, green);
    uiCenterText("the signal strength.", 232, green);
    uiButton(40,  RES_BTN_Y, 180, RES_BTN_H, "RETRY", false);
    uiButton(260, RES_BTN_Y, 180, RES_BTN_H, "BACK", false);
  }
}

// Seçilen ağa bağlanmayı dener (en çok 15 sn bekler); olursa ayarı kaydeder
static void wifiConnectSelected(const char* pass) {
  char buf[48];
  screen = SCR_WIFI_RESULT;
  uiTitle("WIFI SETUP");
  uiCenterText("CONNECTING TO", 160, greenBright);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.32s", selSsid);
  lcd.drawString(buf, 240, 196);

  WiFi.disconnect();
  delay(100);
  WiFi.begin(selSsid, pass);

  const uint32_t start = millis();
  int dots = 0;
  bool ok = false;
  while (millis() - start < 15000) {
    if (WiFi.status() == WL_CONNECTED) { ok = true; break; }
    if ((int)((millis() - start) / 500) > dots) {       // ilerleme noktaları
      lcd.fillCircle(96 + (dots % 25) * 12, 250, 3, greenBright);
      dots++;
    }
    delay(50);
  }

  if (ok) {
    char keep[65];                                      // pass, listedeki kaydın kendisini gösteriyor olabilir
    snprintf(keep, sizeof(keep), "%s", pass);
    const int idx = wifiNetStore(selSsid, keep, selHidden);
    wifiNets[idx].lastUsed = wifiNextUse();
    snprintf(cfgSsid, sizeof(cfgSsid), "%s", selSsid);
    snprintf(cfgPass, sizeof(cfgPass), "%s", keep);
    wifiNetsSave();
    wifiNetApply(idx);
    Serial.printf("WiFi baglandi ve kaydedildi: %s (%d kayitli ag)\n", cfgSsid, wifiNetCount);
  } else {
    Serial.printf("WiFi baglanamadi: %s (durum %d)\n", selSsid, (int)WiFi.status());
  }
  drawWifiResult(ok);
}

static void enterWifiSetup(bool fromBoot) {
  wifiSetupActive   = true;
  wifiSetupFromBoot = fromBoot;
  wifiKbBack = SCR_WIFI_LIST;
  wifiScan();
  if (wifiNetCount > 0 && !fromBoot) {    // kayıtlı ağ var: WIFI sayfası (menzil bilgisi az önceki taramadan)
    screen = SCR_WIFI;
    drawWifiPage();
    return;
  }
  screen = SCR_WIFI_LIST;
  drawWifiList();
}

// ---------- APRS modu: harita ekranı ----------

// İki tam ekran 16 bit resim, ikisi de PSRAM'de ve ekranın fiziksel yönünde:
// taban harita ve onun üstüne çizilmiş hali (ekrana kopyalanan budur).
static LGFX_Sprite mapSprite;
static LGFX_Sprite aprsFrame;
static bool   mapSpritesOk = false;
// Haritaya başka bir yerden bakma (röle sayfasındaki ON MAP): harita o noktayı ortalar. APRS
// modundan çıkınca biter; istasyonlar yine kendi konumumuzun çevresinden gelir.
static bool   mapPeek = false, mapPeekNext = false, mapPanned = false;
static double mapPeekLat = 0, mapPeekLon = 0, mapPanLat = 0, mapPanLon = 0;
static char   mapPeekName[24] = "";
static double mapWorldX(double lon, int zoom);
static double mapWorldY(double lat, int zoom);
static long tileIndexX(double lon, int z) { return (long)floor(mapWorldX(lon, z) / 256.0); }
static long tileIndexY(double lat, int z) { return (long)floor(mapWorldY(lat, z) / 256.0); }
static double mapCenterLat() { return mapPanned ? mapPanLat : mapPeek ? mapPeekLat : homeLat; }
static double mapCenterLon() { return mapPanned ? mapPanLon : mapPeek ? mapPeekLon : homeLon; }
static double mapBuiltLat = 0, mapBuiltLon = 0;       // mapSprite'ın kurulduğu ayarlar
static int    mapBuiltZoom = -1, mapBuiltRot = -1, mapBuiltDim = -1;
static long   mapOriginX = 0, mapOriginY = 0;         // ekranın sol üst köşesi (dünya pikseli)
static char   mapError[36] = "";

// Web Mercator: enlem/boylamın o yakınlık düzeyindeki "dünya pikseli" karşılığı
static double mapWorldX(double lon, int zoom) {
  return (lon + 180.0) / 360.0 * 256.0 * (double)(1L << zoom);
}
static double mapWorldY(double lat, int zoom) {
  const double sn = sin(clampMercLat(lat) * M_PI / 180.0);
  return (0.5 - log((1.0 + sn) / (1.0 - sn)) / (4.0 * M_PI)) * 256.0 * (double)(1L << zoom);
}
static void mapResetPan() { mapPanned = false; }
static void mapPanBy(int dpx, int dpy) {
  const double world = 256.0 * (double)(1L << mapZoom);
  double wx = mapWorldX(mapCenterLon(), mapZoom) + (double)dpx;
  double wy = mapWorldY(mapCenterLat(), mapZoom) + (double)dpy;
  wx = fmod(wx, world);
  if (wx < 0.0) wx += world;
  if (wy < 0.0) wy = 0.0;
  if (wy > world) wy = world;
  const double lon = wx / world * 360.0 - 180.0;
  const double n = M_PI - 2.0 * M_PI * wy / world;
  const double lat = clampMercLat(180.0 / M_PI * atan(0.5 * (exp(n) - exp(-n))));
  mapPanLat = lat;
  mapPanLon = lon;
  mapPanned = true;
}
static long floorDiv256(long v) { return v >= 0 ? v / 256 : -((255 - v) / 256); }

static int homeScreen() { return appMode == MODE_MESH ? SCR_MESH : appMode == MODE_APRS ? SCR_APRS : appMode == MODE_DMR ? SCR_DMR : appMode == MODE_SAT ? SCR_SAT : appMode == MODE_HOME ? SCR_HOME : SCR_RADAR; }

// Taban haritayı karartır (üstüne çizilenler öne çıksın diye)
static void mapDim(int percent) {
  if (percent >= 100 && uiTheme == THEME_GREEN) return;
  const uint32_t k = (uint32_t)(percent > 100 ? 100 : percent) * 256 / 100;
  uint16_t* px = (uint16_t*)mapSprite.getBuffer();
  for (int i = 0; i < 480 * 480; i++) {
    uint16_t v = (uint16_t)((px[i] << 8) | (px[i] >> 8));           // bellekte bayt sırası ters
    uint32_t r = (((v >> 11) & 31) * k) >> 8;
    uint32_t g = (((v >> 5) & 63) * k) >> 8;
    uint32_t b = ((v & 31) * k) >> 8;
    if (uiTheme != THEME_GREEN) {                       // gece temaları: harita da tek renk tonunda (parlaklığı korunur)
      const uint32_t y = (r * 2 + g + b * 2) / 4 > 31 ? 31 : (r * 2 + g + b * 2) / 4;      // 0..31
      r = y;
      g = uiTheme == THEME_RED ? y / 8 : y * 5 / 4;     // (yeşil alan 6 bit: AMBER için ~%62)
      b = 0;
    }
    v = (uint16_t)((r << 11) | (g << 5) | b);
    px[i] = (uint16_t)((v << 8) | (v >> 8));
  }
}

// Ekrandaki alanın karolarını getirip taban haritayı kurar (karolar önbellekte
// değilse birkaç saniye sürer). Hata olsa da eldeki kadarını gösterir.
static void mapBuild() {
  char msg[32];
  mapError[0] = '\0';

  if (!mapSpritesOk) {
    mapSprite.setPsram(true);
    mapSprite.setColorDepth(16);
    aprsFrame.setPsram(true);
    aprsFrame.setColorDepth(16);
    mapSpritesOk = mapSprite.createSprite(480, 480) && aprsFrame.createSprite(480, 480);
    if (!mapSpritesOk) {
      snprintf(mapError, sizeof(mapError), "NO MEMORY FOR MAP");
      return;
    }
  }

  const long tiles = 1L << mapZoom;
  mapOriginX = (long)floor(mapWorldX(mapCenterLon(), mapZoom)) - 240;
  mapOriginY = (long)floor(mapWorldY(mapCenterLat(), mapZoom)) - 240;
  const long tx0 = floorDiv256(mapOriginX), tx1 = floorDiv256(mapOriginX + 479);
  const long ty0 = floorDiv256(mapOriginY), ty1 = floorDiv256(mapOriginY + 479);
  const int total = (int)((tx1 - tx0 + 1) * (ty1 - ty0 + 1));

  mapSprite.setRotation(displayRotation);
  mapSprite.fillSprite(uiRgb(60, 60, 60));

  // Dosya sistemi işlemleri sırasında görüntü bozulduğu için (bkz. tileRun)
  // ekran o adımlarda düz siyah tutulur; yazı yalnızca indirme sırasında görünür.
  if (!fsTried) {
    showMessage("PREPARING STORAGE", "screen stays dark, up to 1 min");
    delay(2500);
  }
  bool dark = false;
  bool netAbort = false;                                // HTTP 429/403, DATA SAVER veya WiFi yok: kalan karolarda ağa vurma
  int done = 0;
  tileInUse = true;
  for (long ty = ty0; ty <= ty1; ty++) {
    for (long tx = tx0; tx <= tx1; tx++) {
      done++;
      if (ty < 0 || ty >= tiles) continue;              // kutupların ötesi
      const long wx = ((tx % tiles) + tiles) % tiles;   // 180. boylamdan sarma
      if (!dark) { lcd.fillScreen(TFT_BLACK); dark = true; }
      int code = tileRequest(TILE_CACHE, mapZoom, (int)wx, (int)ty);
      if (code != 0) {                                  // saklanmamış: indir, sonra sakla
        if (netAbort) continue;
        if (!wifiMetered && (osmBackoffUntilMs == 0 || (int32_t)(osmBackoffUntilMs - millis()) <= 0)) {
          snprintf(msg, sizeof(msg), "%d / %d", done, total);
          showMessage("DOWNLOADING MAP", msg);
          dark = false;
        }
        code = tileRequest(TILE_NET, mapZoom, (int)wx, (int)ty);
        if (code == 0) {
          // Kısa yazmalarda ekran düz siyah tutulur (yazarken görüntü titrer). Yer açmak gerekiyorsa
          // iş uzun sürer; o zaman titrese de bir açıklama gösterilir ki cihaz kilitlenmiş sanılmasın.
          size_t freeB = 0;
          if (fsReady) { FsLockGuard guard; if (guard.locked) freeB = FFat.freeBytes(); }
          if (fsReady && freeB < tileLen + 64 * 1024) {
            showMessage("MAP STORAGE IS FULL", "removing old map tiles, up to 1 min");
            dark = false;
          } else {
            lcd.fillScreen(TFT_BLACK);
            dark = true;
          }
          tileRequest(TILE_SAVE, mapZoom, (int)wx, (int)ty);
        }
      }
      if (code != 0) {
        if (code == -103) {
          snprintf(mapError, sizeof(mapError), "DATA SAVER (OFFLINE MAP)");
          netAbort = true;
        } else if (code == 429 || code == 403 || code == -104) {
          snprintf(mapError, sizeof(mapError), "OSM RATE LIMIT (WAIT 60s)");
          netAbort = true;
        } else if (code == -100) {
          snprintf(mapError, sizeof(mapError), "MAP: NO WIFI");
          netAbort = true;
        } else if (code > 0) {
          snprintf(mapError, sizeof(mapError), "MAP TILE: HTTP %d", code);
        } else {
          snprintf(mapError, sizeof(mapError), "MAP TILE: ERROR %d", code);
        }
        continue;
      }
      {
        TileBufLock tbGuard;
        if (!tbGuard.locked || !mapSprite.drawPng(tileBuf, tileLen, (int)(tx * 256 - mapOriginX), (int)(ty * 256 - mapOriginY))) {
          snprintf(mapError, sizeof(mapError), "MAP TILE: BAD PNG");
        }
      }
    }
  }
  tileInUse = false;
  if (fetchTaskHandle != nullptr) xTaskNotifyGive(fetchTaskHandle);

  mapDim(MAP_DIM[mapDimIdx]);
  mapBuiltLat  = mapCenterLat();
  mapBuiltLon  = mapCenterLon();
  mapBuiltZoom = mapZoom;
  mapBuiltRot  = displayRotation;
  mapBuiltDim  = mapDimIdx;
}

// ---------- APRS: istasyonların haritada gösterimi ----------
// APRS'in iki yüze yakın simgesi yerine tür başına sade bir işaret çizilir.
enum { GL_DOT = 0, GL_CAR, GL_HOUSE, GL_DIGI, GL_IGATE, GL_WX, GL_PERSON, GL_AIR, GL_BOAT, GL_TOWER };

static int aprsGlyph(char table, char code) {
  if (code == '_') return GL_WX;
  if (code == '#') return GL_DIGI;
  if (code == '&') return GL_IGATE;
  if (table == '/') {                                   // birincil simge tablosu
    if (strchr(">kuvjUR<=abfPF*", code)) return GL_CAR;
    if (strchr("-yz", code))             return GL_HOUSE;
    if (code == '[')                     return GL_PERSON;
    if (strchr("'^XOg", code))           return GL_AIR;
    if (strchr("sYC", code))             return GL_BOAT;
    if (strchr("rnmI`", code))           return GL_TOWER;
  } else {                                              // ikincil tablo ya da bindirmeli simge
    if (strchr(">kuvj", code))           return GL_CAR;
    if (code == '-')                     return GL_HOUSE;
    if (code == '^')                     return GL_AIR;
    if (code == 's')                     return GL_BOAT;
    if (strchr("0nmr8", code))           return GL_TOWER;
  }
  return GL_DOT;
}

static const char* aprsGlyphName(int glyph) {
  static const char* const NAMES[] = {"Station", "Vehicle", "Home station", "Digipeater", "Gateway (iGate)",
                                      "Weather station", "Person", "Aircraft / balloon", "Boat", "Repeater / node"};
  return NAMES[glyph];
}

// Liste satırına sığan kısa tür adı
static const char* aprsGlyphShort(int glyph) {
  static const char* const NAMES[] = {"Station", "Vehicle", "Home", "Digi", "iGate", "Weather", "Person", "Aircraft", "Boat", "Repeater"};
  return NAMES[glyph];
}

const uint32_t APRS_OLD_MS = 30UL * 60UL * 1000UL;           // bundan eski istasyon soluk çizilir

static int16_t* staX = nullptr;       // ekrandaki yerleri (dokunma için)
static int16_t* staY = nullptr;   // 5.52: PSRAM (memInit)

// Siyah bir daire üstüne türün işareti; hareketli olanlar gittikleri yöne bakar
static void aprsDrawGlyph(int x, int y, int glyph, int course, bool old) {
  const uint16_t grey = uiRgb(150, 150, 150);
  uint16_t c = grey;
  aprsFrame.fillCircle(x, y, 10, TFT_BLACK);
  switch (glyph) {
    case GL_CAR: {
      if (!old) c = uiRgb(255, 80, 80);
      const float a = (course >= 0 ? course : 0) * DEG_TO_RAD;
      aprsFrame.fillTriangle(x + (int)lroundf(sinf(a) * 9),        y - (int)lroundf(cosf(a) * 9),
                             x + (int)lroundf(sinf(a + 2.5f) * 8), y - (int)lroundf(cosf(a + 2.5f) * 8),
                             x + (int)lroundf(sinf(a - 2.5f) * 8), y - (int)lroundf(cosf(a - 2.5f) * 8), c);
      break;
    }
    case GL_HOUSE:
      if (!old) c = TFT_YELLOW;
      aprsFrame.fillRect(x - 5, y - 1, 11, 7, c);
      aprsFrame.fillTriangle(x - 7, y - 1, x + 7, y - 1, x, y - 8, c);
      break;
    case GL_DIGI:                                       // altı köşeli yıldız
      if (!old) c = uiRgb(0, 255, 35);
      aprsFrame.fillTriangle(x, y - 8, x - 7, y + 4, x + 7, y + 4, c);
      aprsFrame.fillTriangle(x, y + 8, x - 7, y - 4, x + 7, y - 4, c);
      break;
    case GL_IGATE:                                      // baklava
      if (!old) c = uiRgb(0, 220, 255);
      aprsFrame.fillTriangle(x - 8, y, x + 8, y, x, y - 8, c);
      aprsFrame.fillTriangle(x - 8, y, x + 8, y, x, y + 8, c);
      break;
    case GL_WX:
      if (!old) c = uiRgb(60, 130, 255);
      aprsFrame.fillCircle(x, y, 7, c);
      aprsFrame.drawCircle(x, y, 7, TFT_WHITE);
      aprsFrame.fillCircle(x, y, 2, TFT_WHITE);
      break;
    case GL_PERSON:
      if (!old) c = uiRgb(255, 90, 255);
      aprsFrame.fillCircle(x, y - 5, 3, c);
      aprsFrame.fillRect(x - 1, y - 2, 3, 6, c);
      aprsFrame.drawLine(x, y + 3, x - 4, y + 8, c);
      aprsFrame.drawLine(x, y + 3, x + 4, y + 8, c);
      aprsFrame.drawFastHLine(x - 5, y - 1, 11, c);
      break;
    case GL_AIR:
      if (!old) c = TFT_WHITE;
      aprsFrame.fillTriangle(x, y - 9, x - 2, y + 7, x + 2, y + 7, c);
      aprsFrame.fillTriangle(x - 9, y + 2, x + 9, y + 2, x, y - 3, c);
      break;
    case GL_BOAT:
      if (!old) c = uiRgb(0, 220, 255);
      aprsFrame.fillTriangle(x - 8, y + 1, x + 8, y + 1, x, y + 7, c);
      aprsFrame.drawFastVLine(x, y - 8, 9, c);
      aprsFrame.fillTriangle(x + 1, y - 8, x + 1, y - 1, x + 6, y - 1, c);
      break;
    case GL_TOWER:
      if (!old) c = uiRgb(255, 150, 0);
      aprsFrame.drawTriangle(x, y - 8, x - 6, y + 7, x + 6, y + 7, c);
      aprsFrame.drawFastVLine(x, y - 8, 15, c);
      aprsFrame.drawFastHLine(x - 3, y, 7, c);
      break;
    default:
      if (!old) c = TFT_WHITE;
      aprsFrame.fillCircle(x, y, 4, c);
      break;
  }
}

// Ekranın içinde kalan istasyonları çerçeveye çizer
static void aprsDrawStations() {
  const uint32_t now = millis();
  const double world = 256.0 * (double)(1L << mapZoom);
  aprsFrame.setTextDatum(middle_left);
  aprsFrame.setTextSize(1);
  for (int i = 0; i < stationCount; i++) {
    const AprsStation& st = stations[i];
    double dx = (double)st.mx * world - (double)mapOriginX;
    if (dx < -world * 0.5) dx += world;
    else if (dx > world * 0.5) dx -= world;
    const int x = (int)lround(dx);
    const int y = (int)lround((double)st.my * world - (double)mapOriginY);
    if (x < 4 || x > 475 || y < LB_Y + LB_H + 14 || y > 470) {
      staX[i] = staY[i] = -1000;                        // ekranın dışında
      continue;
    }
    staX[i] = (int16_t)x;
    staY[i] = (int16_t)y;
    const bool old = (uint32_t)(now - st.heardMs) > APRS_OLD_MS;
    aprsDrawGlyph(x, y, aprsGlyph(st.symTable, st.symCode), st.course, old);
    const bool mine = strcasecmp(st.name, cfgCall) == 0;                // kendi istasyonumuz: sarı yazı, hep görünür
    if (aprsLabels || mine) {
      aprsFrame.setTextColor(mine ? (uint16_t)TFT_YELLOW : old ? uiRgb(150, 150, 150) : (uint16_t)TFT_WHITE, TFT_BLACK);
      aprsFrame.drawString(st.name, x + 12, y);
    }
  }
}

// Dokunulan noktaya en yakın istasyon; 24 piksel içinde yoksa -1
static int aprsStationAt(int x, int y) {
  int best = -1, bestD2 = 24 * 24;
  for (int i = 0; i < stationCount; i++) {
    const int dx = staX[i] - x, dy = staY[i] - y;
    const int d2 = dx * dx + dy * dy;
    if (d2 <= bestD2) { bestD2 = d2; best = i; }
  }
  return best;
}

// Ekranın köşelerini de kapsayan süzgeç yarıçapı (km)
static int aprsViewRadiusKm() {
  const double metersPerPixel = 156543.03392 * cos(clampMercLat(homeLat) * M_PI / 180.0) / (double)(1L << mapZoom);
  const int km = (int)ceil(metersPerPixel * 340.0 * 1.1 / 1000.0);
  return km < 10 ? 10 : km;
}

static uint32_t aprsLastRxMs = 0, aprsNextTryMs = 0, aprsLastDrawMs = 0, aprsPackets = 0;
static bool     aprsDirty = false;
static bool     aprsVerified = false;                   // sunucu girişi doğruladı mı (göndermek için şart)
static uint32_t aprsOnlineMs = 0;                       // bağlantının kurulduğu an
static bool     beaconSent = false;                     // açılıştan beri gönderildi mi
static bool     beaconNow = false;                      // SEND NOW ile istendi
static uint32_t beaconLastMs = 0, beaconNotBeforeMs = 0;
static float    aprsFilterLat = 0, aprsFilterLon = 0;
static int      aprsFilterKm = 0;                       // bağlantıda geçerli olan süzgeç

// ---------- APRS: mesajlar ----------
// Gelen ve giden mesajlar NVS'te saklanır. Giden
// mesaj, karşı taraf "alındı" (ack) diyene kadar artan aralıklarla yeniden
// gönderilir; dört denemede cevap gelmezse "ulaşmadı" sayılır.
struct AprsMessage {
  char     peer[10];        // karşı istasyon
  char     text[68];
  char     id[12];          // mesaj numarası (alındı cevabı bununla eşleşir)
  uint32_t timeMs;          // alındığı / yazıldığı an (millis)
  uint32_t unixTime;        // aynı anın gerçek zamanı (saat bilinmiyorsa 0); kalıcı kayıtta bu kullanılır
  uint32_t nextTryMs;       // giden: bir sonraki gönderim
  uint8_t  out;             // 1: bizim yazdığımız
  uint8_t  state;           // MSG_...
  uint8_t  tries;
};
enum { MSG_NEW = 0, MSG_READ, MSG_PENDING, MSG_DELIVERED, MSG_FAILED, MSG_REJECTED };
const int MAX_MESSAGES = 35, MSG_MAX_TRIES = 4;
static AprsMessage* messages = nullptr;              // eskiden yeniye
static int      messageCount = 0;
static int      msgSel = -1;                            // mesaj sayfasında gösterilen kayıt
static bool     msgDirty = false;                       // liste değişti, sayfa yenilensin
static uint16_t msgSeq = 0;                             // giden mesaj numarası sayacı
static char     msgTo[10] = "";                         // yazılmakta olan mesajın alıcısı

// Çağrı işaretini büyük harfe çevirir ve denetler: 3-9 karakter, harf / rakam / tire
static bool normalizeCallsign(char* call) {
  const size_t n = strlen(call);
  bool valid = n >= 3 && n <= 9;
  for (size_t c = 0; c < n; c++) {
    call[c] = (char)toupper((unsigned char)call[c]);
    if (!isalnum((unsigned char)call[c]) && call[c] != '-') valid = false;
  }
  return valid;
}

// Listeye mesaj ekler (doluysa en eskisi atılır); eklenen kaydın sırasını döndürür
static int msgAdd(const char* peer, const char* text, const char* id, bool out) {
  if (messageCount == MAX_MESSAGES) {
    memmove(&messages[0], &messages[1], (MAX_MESSAGES - 1) * sizeof(AprsMessage));
    messageCount--;
    if (msgSel > 0) msgSel--;                           // açık mesajın dizinini kaydırmayla eşitle
    else if (msgSel == 0) msgSel = -1;
  }
  AprsMessage& m = messages[messageCount];
  memset(&m, 0, sizeof(m));
  snprintf(m.peer, sizeof(m.peer), "%.9s", peer);
  snprintf(m.text, sizeof(m.text), "%.67s", text);
  snprintf(m.id, sizeof(m.id), "%.11s", id);
  m.timeMs = millis();
  { const time_t t = time(nullptr); m.unixTime = t > 1700000000 ? (uint32_t)t : 0; }
  m.out = out ? 1 : 0;
  m.state = out ? MSG_PENDING : MSG_NEW;
  msgDirty = true;
  return messageCount++;
}

static int msgUnread() {
  int n = 0;
  for (int i = 0; i < messageCount; i++) {
    if (!messages[i].out && messages[i].state == MSG_NEW) n++;
  }
  return n;
}

// Yeni bir mesajı gönderilmek üzere sıraya koyar
static void msgSend(const char* to, const char* text) {
  // Numara iki basamaklıdır (01-99): yanıt-alındı kullanan programlar iki
  // karakterlik numara bekler. Açılışlar arasında tekrarlanmasın diye sayaç
  // rastgele bir yerden başlar.
  char id[8];
  if (msgSeq == 0) msgSeq = (uint16_t)(millis() % 99);
  msgSeq = (uint16_t)(msgSeq % 99 + 1);
  snprintf(id, sizeof(id), "%02u", (unsigned)msgSeq);
  const int i = msgAdd(to, text, id, true);
  messages[i].nextTryMs = millis();                     // ilk gönderim hemen
}

// Son çözülen paket (aprsP) bir mesajsa işler: bize yazılmışsa saklar ve alındı
// cevabı yollar; alındı / ret cevabıysa bekleyen mesajımızın durumunu günceller.
static void aprsHandleMessage() {
  if (strcasecmp(aprsP.msgTo, cfgCall) != 0) return;    // başkasına yazılmış

  if (aprsP.isAck || aprsP.isRej) {
    for (int i = 0; i < messageCount; i++) {
      AprsMessage& m = messages[i];
      if (!m.out || m.state != MSG_PENDING || strcasecmp(m.peer, aprsP.name) != 0) continue;
      // Numara "12" ya da yanıt-alındı biçiminde "12}AB" gelebilir: "}" öncesi karşılaştırılır
      const size_t n = strcspn(aprsP.msgId, "}");
      if (n != strlen(m.id) || strncmp(aprsP.msgId, m.id, n) != 0) continue;
      m.state = aprsP.isAck ? MSG_DELIVERED : MSG_REJECTED;
      msgDirty = true;
      return;
    }
    return;
  }

  // Numaralı mesaj alındı cevabı bekler; aynı mesaj yeniden gelse de cevap yeniden gider
  if (aprsP.msgId[0] && aprsVerified && aprsState == APRS_ONLINE) {
    char out[96];
    aprsBuildAck(out, sizeof(out), cfgCall, aprsP.name, aprsP.msgId);
    aprsClient.print(out);
    Serial.printf("APRS gonderildi: %s", out);
  }
  // Yanıt-alındı biçimi: numara "MM}AA" ise AA bizim bir mesajımızın alındısıdır
  const char* replyAck = strchr(aprsP.msgId, '}');
  if (replyAck && replyAck[1]) {
    for (int i = 0; i < messageCount; i++) {
      AprsMessage& m = messages[i];
      if (m.out && m.state == MSG_PENDING && strcasecmp(m.peer, aprsP.name) == 0 && strcmp(m.id, replyAck + 1) == 0) {
        m.state = MSG_DELIVERED;
        msgDirty = true;
      }
    }
  }
  for (int i = 0; i < messageCount; i++) {              // tekrar gelen mesaj bir kez gösterilir
    const AprsMessage& m = messages[i];
    if (m.out || strcasecmp(m.peer, aprsP.name) != 0 || strcmp(m.text, aprsP.text) != 0) continue;
    if (aprsP.msgId[0] ? strcmp(m.id, aprsP.msgId) == 0 : (millis() - m.timeMs < 60000)) return;
  }
  msgAdd(aprsP.name, aprsP.text, aprsP.msgId, false);
  aprsDirty = true;
  Serial.printf("APRS mesaj (%s): %s\n", aprsP.name, aprsP.text);
}

// Bekleyen giden mesajları gönderir / yeniden dener (bağlı ve doğrulanmışken)
static void msgService(uint32_t now) {
  for (int i = 0; i < messageCount; i++) {
    AprsMessage& m = messages[i];
    if (!m.out || m.state != MSG_PENDING || (int32_t)(now - m.nextTryMs) < 0) continue;
    if (m.tries >= MSG_MAX_TRIES) {                     // son denemeye de cevap gelmedi
      m.state = MSG_FAILED;
      msgDirty = true;
      continue;
    }
    char out[160];
    aprsBuildMessage(out, sizeof(out), cfgCall, m.peer, m.text, m.id);
    aprsClient.print(out);
    Serial.printf("APRS gonderildi: %s", out);
    m.nextTryMs = now + (30000UL << m.tries);           // 30, 60, 120, 240 saniye sonra
    m.tries++;
    msgDirty = true;
  }
}

// Üst çubuğun altındaki tek satırlık durum yazısı
static void aprsDrawStatus() {
  if (mapPeek && !mapPanned) {                          // bakılan nokta: çift halka ve adı
    const int px = 240, py = 240;
    aprsFrame.drawCircle(px, py, 12, TFT_BLACK);
    aprsFrame.drawCircle(px, py, 11, TFT_CYAN);
    aprsFrame.drawCircle(px, py, 10, TFT_CYAN);
    aprsFrame.fillCircle(px, py, 3, TFT_CYAN);
    aprsFrame.setTextSize(2);
    aprsFrame.setTextDatum(top_center);
    aprsFrame.setTextColor(TFT_CYAN, TFT_BLACK);
    aprsFrame.drawString(mapPeekName, px, py + 18);
  }
  char buf[88];
  uint16_t color = TFT_WHITE;
  if (!cfgCall[0]) {
    snprintf(buf, sizeof(buf), " SET YOUR CALLSIGN: HOME > SETTINGS > CALLSIGN ");
    color = TFT_YELLOW;
  } else if (WiFi.status() != WL_CONNECTED) {
    snprintf(buf, sizeof(buf), " APRS-IS: no WiFi ");
    color = uiRgb(255, 80, 80);
  } else if (aprsState == APRS_ONLINE) {
    if (emgActive) {
      snprintf(buf, sizeof(buf), " EMERGENCY from %s - tap the station ", emgCall);
      color = uiRgb(255, 60, 60);
    } else if (friendMapNote(buf, sizeof(buf))) {       // arkadaş uyarısı (74_arkadas.ino)
      color = TFT_CYAN;
    } else if (pxMapNote(buf, sizeof(buf))) {           // yaklaşma alarmı (77_yakinlik.ino)
      color = TFT_CYAN;
    } else {
      snprintf(buf, sizeof(buf), " APRS-IS online: %d stations, %lu packets", stationCount, (unsigned long)aprsPackets);
      color = uiRgb(0, 255, 35);
      if (meshUnread > 0) { appendf(buf, sizeof(buf), ", MESH: %d NEW", (int)meshUnread); color = TFT_YELLOW; }
      if (wifiMetered) appendf(buf, sizeof(buf), ", DATA SAVER: no new map");
      if (beaconOn) {                                   // kendi gönderimimizin durumu
        if (!aprsVerified)   { appendf(buf, sizeof(buf), ", NOT VERIFIED"); color = TFT_YELLOW; }
        else if (beaconSent) appendf(buf, sizeof(buf), ", beacon %lum ago", (unsigned long)((millis() - beaconLastMs) / 60000));
        else                 appendf(buf, sizeof(buf), ", beacon soon");
      }
      appendf(buf, sizeof(buf), " ");
    }
  } else if (aprsState == APRS_CONNECTING) {
    snprintf(buf, sizeof(buf), " APRS-IS: connecting... ");
  } else {
    snprintf(buf, sizeof(buf), " APRS-IS: offline, retrying (%d stations kept) ", stationCount);
    color = uiRgb(255, 80, 80);
  }
  aprsFrame.setTextDatum(top_center);
  aprsFrame.setTextSize(1);
  aprsFrame.setTextColor(color, TFT_BLACK);
  aprsFrame.drawString(buf, 240, LB_Y + LB_H + 3);
}

const int MSG_BAN_X = 12, MSG_BAN_Y = 372, MSG_BAN_W = 456, MSG_BAN_H = 38;      // yeni mesaj şeridi
// Haritanın alt düğmeleri: merkeze dön (kaydırıldıysa), istasyon listesi ve mesajlar (zarf)
const int MAPB_Y = 418, MAPB_H = 42, MAPB_CTR_X = 248, MAPB_CTR_W = 84, MAPB_LIST_X = 340, MAPB_LIST_W = 60, MAPB_MSG_X = 408, MAPB_MSG_W = 60;
const int MAP_PAN_STEP = 160;

// Zarf düğmesi: yeni mesaj varsa sarı dolu çizilir ve köşesinde sayısı yazar
static void drawMessageButton() {
  const int unread = msgUnread();
  const uint16_t color = unread > 0 ? (uint16_t)TFT_YELLOW : greenBright;
  const int ex = MAPB_MSG_X + 13, ey = MAPB_Y + 11, ew = 34, eh = 21;      // zarfın kendisi
  aprsFrame.fillRect(MAPB_MSG_X, MAPB_Y, MAPB_MSG_W, MAPB_H, TFT_BLACK);
  aprsFrame.drawRect(MAPB_MSG_X, MAPB_Y, MAPB_MSG_W, MAPB_H, color);
  if (unread > 0) aprsFrame.fillRect(ex, ey, ew, eh, color);
  else            aprsFrame.drawRect(ex, ey, ew, eh, color);
  const uint16_t flap = unread > 0 ? (uint16_t)TFT_BLACK : color;          // kapağın iki çizgisi
  aprsFrame.drawLine(ex, ey, ex + ew / 2, ey + 12, flap);
  aprsFrame.drawLine(ex + ew - 1, ey, ex + ew / 2, ey + 12, flap);
  if (unread > 0) {
    char n[4];
    snprintf(n, sizeof(n), "%d", unread > 9 ? 9 : unread);
    aprsFrame.fillCircle(MAPB_MSG_X + MAPB_MSG_W - 4, MAPB_Y + 4, 9, uiRgb(255, 60, 60));
    aprsFrame.setTextDatum(middle_center);
    aprsFrame.setTextSize(1);
    aprsFrame.setTextColor(TFT_WHITE);
    aprsFrame.drawString(n, MAPB_MSG_X + MAPB_MSG_W - 4, MAPB_Y + 5);
  }
}

// Çerçeveye (haritanın üstüne) çizilen düğme
static void frameButton(int x, int y, int w, int h, const char* label, uint16_t col) {
  const uint16_t c = col ? col : greenBright;
  aprsFrame.fillRect(x, y, w, h, TFT_BLACK);
  aprsFrame.drawRect(x, y, w, h, c);
  aprsFrame.setTextDatum(middle_center);
  aprsFrame.setTextSize(2);
  aprsFrame.setTextColor(c, TFT_BLACK);
  aprsFrame.drawString(label, x + w / 2, y + h / 2);
}

// Harita kenarı kaydırma okları
static void drawPanArrow(int x, int y, int w, int h, const char* sym) {
  aprsFrame.fillRect(x, y, w, h, TFT_BLACK);
  aprsFrame.drawRect(x, y, w, h, greenDim);
  aprsFrame.setTextDatum(middle_center);
  aprsFrame.setTextSize(2);
  aprsFrame.setTextColor(greenBright, TFT_BLACK);
  aprsFrame.drawString(sym, x + w / 2, y + h / 2);
}

// APRS ekranını çizer. retry: daha önce hata alınmışsa haritayı yeniden dene.
static void drawAprsScreen(bool retry) {
  char buf[40];
  const bool stale = mapBuiltZoom != mapZoom || mapBuiltRot != displayRotation || mapBuiltDim != mapDimIdx ||
                     mapBuiltLat != mapCenterLat() || mapBuiltLon != mapCenterLon();
  if (!mapSpritesOk || stale || (retry && mapError[0])) mapBuild();
  if (!mapSpritesOk) {
    showMessage("MAP UNAVAILABLE", mapError);
    return;
  }

  // Taban haritanın üstüne: iki resim de aynı (fiziksel) yönde olduğundan düz kopya
  memcpy(aprsFrame.getBuffer(), mapSprite.getBuffer(), 480 * 480 * 2);
  aprsFrame.setRotation(displayRotation);

  // Merkez (ayarlardaki konum; ±180 boylam sarmalı)
  const double world = 256.0 * (double)(1L << mapZoom);
  double hdx = mapWorldX(homeLon, mapZoom) - (double)mapOriginX;
  if (hdx < -world * 0.5) hdx += world;
  else if (hdx > world * 0.5) hdx -= world;
  const int hx = (int)lround(hdx);
  const int hy = (int)lround(mapWorldY(homeLat, mapZoom) - mapOriginY);
  if (hx >= -16 && hx <= 496 && hy >= -16 && hy <= 496) {
    aprsFrame.drawCircle(hx, hy, 7, TFT_WHITE);
    aprsFrame.drawCircle(hx, hy, 8, TFT_BLACK);
    aprsFrame.drawFastHLine(hx - 12, hy, 25, TFT_WHITE);
    aprsFrame.drawFastVLine(hx, hy - 12, 25, TFT_WHITE);
  }

  rfLinksDrawMap();                                     // RF bağlantı çizgileri (açıksa), simgelerin altında
  aprsXDrawMap();                                       // PHG dairesi, sıcaklık, tahmini yer (73_aprs_ag.ino)
  aprsDrawStations();
  friendDrawMap();                                      // listedeki arkadaşların çevresinde halka (74_arkadas.ino)

  // Ölçek çubuğu: haritanın aktif merkez enlemini (mapCenterLat) kullanır
  static const int NICE[] = {1, 2, 5, 10, 20, 50, 100, 200, 500};
  const double metersPerPixel = 156543.03392 * cos(clampMercLat(mapCenterLat()) * M_PI / 180.0) / (double)(1L << mapZoom);
  const double unitMeters = unitDist ? 1852.0 : 1000.0;
  int pick = NICE[0];
  for (size_t i = 0; i < sizeof(NICE) / sizeof(NICE[0]); i++) {
    if (NICE[i] * unitMeters / metersPerPixel <= 150.0) pick = NICE[i];
  }
  const int barPx = (int)lround(pick * unitMeters / metersPerPixel);
  aprsFrame.fillRect(12, 438, barPx + 8, 30, TFT_BLACK);
  aprsFrame.drawFastHLine(16, 462, barPx, TFT_WHITE);
  aprsFrame.drawFastVLine(16, 456, 7, TFT_WHITE);
  aprsFrame.drawFastVLine(16 + barPx - 1, 456, 7, TFT_WHITE);
  snprintf(buf, sizeof(buf), "%d %s", pick, unitDist ? "NM" : "km");
  aprsFrame.setTextDatum(top_left);
  aprsFrame.setTextSize(1);
  aprsFrame.setTextColor(TFT_WHITE, TFT_BLACK);
  aprsFrame.drawString(buf, 18, 442);

  // Harita verisinin kaynağı (OSM'nin kullanım koşulu)
  aprsFrame.setTextDatum(bottom_right);
  aprsFrame.setTextColor(TFT_WHITE, TFT_BLACK);
  aprsFrame.drawString(" (c) OpenStreetMap contributors ", 476, 476);

  // Üst çubuk: mod, yakınlık, menü. Ortadaki yazıya dokunmak parlaklığı değiştirir.
  frameButton(LB_RADAR_X, LB_Y, LB_RADAR_W, LB_H, "HOME");
  frameButton(LB_PREV_X,  LB_Y, LB_PREV_W,  LB_H, "-");
  frameButton(LB_NEXT_X,  LB_Y, LB_NEXT_W,  LB_H, "+");
  frameButton(LB_MENU_X,  LB_Y, LB_MENU_W,  LB_H, "MENU");
  snprintf(buf, sizeof(buf), "ZOOM %d", mapZoom);
  frameButton(LB_PREV_X + LB_PREV_W + 8, LB_Y, LB_NEXT_X - LB_PREV_X - LB_PREV_W - 16, LB_H, buf);

  // Kaydırma okları (K/G/B/D) ve kaydırıldıysa merkeze dönüş düğmesi
  drawPanArrow(222, 62, 36, 24, "^");
  drawPanArrow(222, 344, 36, 24, "v");
  drawPanArrow(6, 206, 24, 36, "<");
  drawPanArrow(450, 206, 24, 36, ">");
  if (mapPanned || mapPeek) frameButton(MAPB_CTR_X, MAPB_Y, MAPB_CTR_W, MAPB_H, "CENTER", TFT_YELLOW);

  frameButton(MAPB_LIST_X, MAPB_Y, MAPB_LIST_W, MAPB_H, "LIST");
  drawMessageButton();

  // Okunmamış mesaj varsa haritanın altında şerit (dokununca mesajlar açılır)
  if (msgUnread() > 0) {
    int last = -1;
    for (int i = 0; i < messageCount; i++) {
      if (!messages[i].out && messages[i].state == MSG_NEW) last = i;
    }
    snprintf(buf, sizeof(buf), "MSG %s: %.22s", messages[last].peer, messages[last].text);
    aprsFrame.fillRect(MSG_BAN_X, MSG_BAN_Y, MSG_BAN_W, MSG_BAN_H, TFT_BLACK);
    aprsFrame.drawRect(MSG_BAN_X, MSG_BAN_Y, MSG_BAN_W, MSG_BAN_H, TFT_YELLOW);
    aprsFrame.setTextDatum(middle_center);
    aprsFrame.setTextSize(2);
    aprsFrame.setTextColor(TFT_YELLOW, TFT_BLACK);
    aprsFrame.drawString(buf, 240, MSG_BAN_Y + MSG_BAN_H / 2);
  }

  aprsDrawStatus();
  if (mapError[0]) {
    const bool softNotice = strncmp(mapError, "DATA SAVER", 10) == 0 || strncmp(mapError, "OSM RATE", 8) == 0;
    aprsFrame.setTextDatum(top_center);
    aprsFrame.setTextSize(2);
    aprsFrame.setTextColor(softNotice ? (uint16_t)TFT_YELLOW : uiRgb(255, 80, 80), TFT_BLACK);
    aprsFrame.drawString(mapError, 240, 92);
  }
  aprsDirty = false;
  aprsLastDrawMs = millis();

  // Çerçeve zaten fiziksel yönde: ekrana döndürmeden, satır satır kopyalanır
  lcd.setRotation(0);
  lcd.pushImage(0, 0, 480, 480, (const uint16_t*)aprsFrame.getBuffer());
  lcd.setRotation(displayRotation);
}

// ---------- APRS: bağlantının yürütülmesi (ana döngüden çağrılır) ----------
static void aprsHandleLine(const char* line, uint32_t now) {
  if (line[0] == '#') {                                 // sunucunun kendi satırları (karşılama, canlılık)
    if (strstr(line, "logresp")) {                      // giriş cevabı: "... verified" ya da "... unverified"
      aprsVerified = strstr(line, " verified") != nullptr;
      aprsDirty = true;
      Serial.printf("APRS-IS: %s\n", line);
    }
    return;
  }
  if (openBudLine(line, now)) return;                   // açılışlar için ayrıca istenen, alan dışındaki istasyon: yalnızca yeri öğrenilir (68_acilimlar.ino)
  aprsPackets++;
  if (!aprsParseLine(line)) { rfLinksLine(line); axLine(line, false); friendLine(line, false, false); return; }   // (çözülemeyen paketin de yolu okunur; telemetri)
  if (aprsP.isMessage) aprsHandleMessage();
  else if (aprsUpdateStations(now)) aprsDirty = true;
  rfLinksLine(line);                                    // RF LINKS: kim kimi doğrudan duydu (72_rf_baglanti.ino)
  axLine(line, true);                                   // PHG, frekans, bülten, telemetri (73_aprs_ag.ino)
  vhfAprsLine(line);                                    // VHF DX: aktarıcısız uzak duyum tropo işaretidir
  friendLine(line, true, false);                        // arkadaş uyarısı (74_arkadas.ino)
  pxLine();                                             // yaklaşma alarmı (77_yakinlik.ino)
}

// Konum işaretini (ve varsa durum yazısını) ağa gönderir
static void aprsSendBeacon(uint32_t now) {
  char out[128];
  const char* sym = BEACON_SYM[beaconSymIdx];
  aprsBuildPosition(out, sizeof(out), cfgCall, homeLat, homeLon, sym[0], sym[1], beaconComment, beaconExact ? 0 : 2);
  aprsClient.print(out);
  Serial.printf("APRS gonderildi: %s", out);
  // Sunucu kendi paketimizi bize geri yollamaz; haritada da görünelim diye
  // gönderdiğimiz paketi kendi tablomuza biz işleriz (başkalarının gördüğü yerde).
  out[strcspn(out, "\r")] = '\0';
  if (aprsParseLine(out)) aprsUpdateStations(now);
  if (beaconStatus[0]) {
    aprsBuildStatus(out, sizeof(out), cfgCall, beaconStatus);
    aprsClient.print(out);
    Serial.printf("APRS gonderildi: %s", out);
    out[strcspn(out, "\r")] = '\0';
    if (aprsParseLine(out)) aprsUpdateStations(now);
  }
  beaconLastMs = now;
  beaconSent = true;
  beaconNow = false;
  aprsDirty = true;
}

static char* mt14_line = nullptr;   // 5.52: aşağıdaki işlevin line[600] tamponu, PSRAM'de
static void aprsService(uint32_t now) {
  char* const line = mt14_line;   // 5.52: PSRAM (memInit)
  static size_t lineLen = 0;
  static int    lastState = APRS_OFF;
  static uint32_t lastExpireMs = 0;

  if (!aprsActive()) {                                  // APRS kapalı (mod dışı ve arka plan seçili değil): bağlantıyı bırak
    if (aprsState == APRS_ONLINE) {
      aprsClient.stop();
      aprsState = APRS_OFF;
    }
    return;
  }
  if (aprsState != lastState) {                         // durum yazısı yenilensin
    lastState = aprsState;
    aprsDirty = true;
    if (aprsState == APRS_ONLINE) {
      aprsLastRxMs = now;
      aprsOnlineMs = now;
      aprsVerified = false;                             // giriş cevabı gelince belli olur
      if (!beaconSent && (int32_t)(beaconNotBeforeMs - (now + 30000)) < 0) beaconNotBeforeMs = now + 30000;
    }
  }

  if (aprsState == APRS_ONLINE) {
    const bool viewChanged = aprsFilterKm != aprsViewRadiusKm() || aprsFilterLat != (float)homeLat || aprsFilterLon != (float)homeLon;
    if (viewChanged || openBudChanged(now)) {           // yeni alan ya da açılışlardaki istasyonlar değişti: yeni süzgeçle yeniden bağlan
      aprsClient.stop();
      aprsState = APRS_OFF;
      aprsNextTryMs = now;
    } else if (!aprsClient.connected() || now - aprsLastRxMs > 90000) {
      // Sunucu en geç 20 saniyede bir satır yollar; 90 saniye sessizlik kopukluk demektir
      aprsClient.stop();
      aprsState = APRS_OFF;
      aprsNextTryMs = now + 15000;
    } else {
      int budget = 3000;                                // bir turda en çok bu kadar bayt işle
      while (budget-- > 0 && aprsClient.available() > 0) {
        const int c = aprsClient.read();
        if (c < 0) break;
        aprsLastRxMs = now;
        if (c == '\n') {
          if (lineLen > 0 && line[lineLen - 1] == '\r') lineLen--;
          line[lineLen] = '\0';
          if (lineLen > 0) aprsHandleLine(line, now);
          lineLen = 0;
        } else if (lineLen < (sizeof(char) * (600)) - 1) {
          line[lineLen++] = (char)c;
        }
      }
    }
  }

  // Kendi konumumuz: yalnızca açıksa, giriş doğrulandıysa ve aralık dolduysa.
  // İlk gönderim bağlantıdan (ya da ayar değişikliğinden) 30 saniye sonradır;
  // yeniden bağlanmalar yeni gönderime yol açmaz.
  if (aprsState == APRS_ONLINE && beaconOn && aprsVerified && now - aprsOnlineMs >= 5000) {
    const uint32_t interval = (uint32_t)BEACON_MIN[beaconIntIdx] * 60000UL;
    const bool due = beaconSent ? (now - beaconLastMs >= interval) : ((int32_t)(now - beaconNotBeforeMs) >= 0);
    if (due || beaconNow) aprsSendBeacon(now);
  }
  if (aprsState == APRS_ONLINE && aprsVerified && now - aprsOnlineMs >= 3000) msgService(now);

  if (aprsState == APRS_OFF && cfgCall[0] && fetchTaskHandle != nullptr && WiFi.status() == WL_CONNECTED &&
      (int32_t)(now - aprsNextTryMs) >= 0) {
    aprsFilterLat = (float)homeLat;
    aprsFilterLon = (float)homeLon;
    aprsFilterKm  = aprsViewRadiusKm();
    // r/: haritadaki alan (yalnızca konum ve nesne paketleri); g/: alıcısı biz olan mesajlar (nereden gelirse gelsin)
    // ve bültenler (alıcısı BLN ile başlayanlar). Bülten konumsuz olduğu için alan süzgecinden geçmez; hepsi istenir,
    // cihaz yalnızca yakındaki ya da kendi ülkemizdeki göndericilerinkini tutar (axBulletinWanted, 73_aprs_ag.ino).
    // b/: VHF / UHF OPENINGS'teki istasyonların kendi paketleri (yerlerini öğrenmek için; en çok 20 çağrı işareti, 68_acilimlar.ino)
    const char* bud = openBudApply(now);
    snprintf(aprsLogin, (sizeof(char) * (420)), "user %s pass %d vers HamDeckESP32 %s filter r/%.4f/%.4f/%d g/%s/BLN*%s%s\r\n",
             cfgCall, aprsPasscode(cfgCall), FW_VERSION, homeLat, homeLon, aprsFilterKm, cfgCall, bud[0] ? " " : "", bud);
    lineLen = 0;
    aprsNextTryMs = now + 30000;                        // olmazsa 30 sn sonra yeniden
    aprsState = APRS_CONNECTING;
    aprsJob = true;
    xTaskNotifyGive(fetchTaskHandle);
  }

  if (now - lastExpireMs > 60000) {                     // dakikada bir: eskileri at
    lastExpireMs = now;
    if (aprsExpireStations(now, (uint32_t)APRS_KEEP_H[aprsKeepIdx] * 3600000UL)) aprsDirty = true;
  }

  // Harita ekranı: değişiklik olduysa en çok 2 saniyede bir, yoksa 30 saniyede bir yenile
  if (screen == SCR_APRS && ((aprsDirty && now - aprsLastDrawMs > 2000) || now - aprsLastDrawMs > 30000)) {
    drawAprsScreen(false);
  }
}

// ---------- APRS: istasyon ayrıntı sayfası ----------
static AprsStation selStation;            // seçili istasyonun son bilinen verisi

// Alarm, istasyonun sayfası açılınca ya da 10 dakika sonra susar
static void emgService(uint32_t now) {
  if (!emgActive) return;
  if (now - emgStartMs < 600000UL && !(screen == SCR_STATION && strcmp(selStation.name, emgCall) == 0)) return;
  emgActive = false;
  uiBadgeKey = -1;
}

static bool stationFromList = false;      // ayrıntı listeden mi açıldı (BACK oraya döner)

static void drawStationRows() {
  const AprsStation& st = selStation;
  char v[48], a[16];
  int row = 0;
  lcd.fillRect(12, DET_ROW_Y0 - 4, 456, DET_BTN_Y - DET_ROW_Y0, TFT_BLACK);

  const uint32_t age = (uint32_t)(millis() - st.heardMs) / 1000;
  if (age < 120)       snprintf(v, sizeof(v), "%lu s ago", (unsigned long)age);
  else if (age < 7200) snprintf(v, sizeof(v), "%lu min ago", (unsigned long)(age / 60));
  else                 snprintf(v, sizeof(v), "%lu h ago", (unsigned long)(age / 3600));
  appendf(v, sizeof(v), "  (%u pkts)", (unsigned)st.packets);
  detailRow(row++, "LAST HEARD", v, TFT_WHITE);

  fmtDistance(a, sizeof(a), distanceKm(homeLat, homeLon, st.lat, st.lon));
  snprintf(v, sizeof(v), "%.15s  BRG %03d", a, ((int)lroundf(bearingDeg(homeLat, homeLon, st.lat, st.lon))) % 360);
  detailRow(row++, "DISTANCE", v, TFT_WHITE);

  snprintf(v, sizeof(v), "%.4f / %.4f", st.lat, st.lon);
  detailRow(row++, "POSITION", v, TFT_WHITE);

  // APRS yer trafiğidir: hız km/sa, yükseklik metre (uçak birimi ayarından bağımsız)
  if (st.course >= 0 && st.speedKmh >= 0) {
    snprintf(v, sizeof(v), "%03d deg  %d km/h", st.course, (int)lroundf(st.speedKmh));
    detailRow(row++, "COURSE", v, TFT_WHITE);
  }
  if (st.altM != NO_VALUE) {
    snprintf(v, sizeof(v), "%d m", st.altM);
    detailRow(row++, "ALTITUDE", v, TFT_WHITE);
  }
  if (st.hasWx) {                                       // hava istasyonu ölçümleri
    if (st.tempC > -900) {
      snprintf(v, sizeof(v), "%.1f C", st.tempC);
      if (st.humidity >= 0) appendf(v, sizeof(v), "   %d %% RH", st.humidity);
      detailRow(row++, "TEMP", v, TFT_YELLOW);
    }
    if (st.windKmh > -900) {
      if (st.windDir >= 0) snprintf(v, sizeof(v), "%03d deg  %d km/h", st.windDir % 360, (int)lroundf(st.windKmh));
      else                 snprintf(v, sizeof(v), "%d km/h", (int)lroundf(st.windKmh));
      if (st.gustKmh > -900 && st.gustKmh > st.windKmh) appendf(v, sizeof(v), "  gust %d", (int)lroundf(st.gustKmh));
      detailRow(row++, "WIND", v, TFT_YELLOW);
    }
    if (st.pressureHpa > -900) {
      snprintf(v, sizeof(v), "%.1f hPa", st.pressureHpa);
      detailRow(row++, "PRESSURE", v, TFT_YELLOW);
    }
    if ((st.rainMm > -900 || st.rain24Mm > -900 || st.rainMidMm > -900) && row < DET_ROWS) {
      v[0] = '\0';
      if (st.rainMm > -900)    appendf(v, sizeof(v), "1h %.1f ", st.rainMm);
      if (st.rain24Mm > -900)  appendf(v, sizeof(v), "24h %.1f ", st.rain24Mm);
      if (st.rainMidMm > -900) appendf(v, sizeof(v), "day %.1f ", st.rainMidMm);
      appendf(v, sizeof(v), "mm");
      detailRow(row++, "RAIN", v, TFT_YELLOW);
    }
  }
  row = aprsXStationRows(row);                          // PHG, frekans, telemetri (73_aprs_ag.ino)
  // Yorum ve durum yazıları: satıra sığmazsa ikiye bölünür
  for (int k = 0; k < 2 && row < DET_ROWS; k++) {
    const char* text = k == 0 ? st.comment : st.status;
    if (!text[0]) continue;
    snprintf(v, sizeof(v), "%.24s", text);
    detailRow(row++, k == 0 ? "COMMENT" : "STATUS", v, TFT_WHITE);
    if (strlen(text) > 24 && row < DET_ROWS) {
      snprintf(v, sizeof(v), "%.24s", text + 24);
      detailRow(row++, "", v, TFT_WHITE);
    }
  }
}

// Hava istasyonu sayfasının düğmeleri: eşit genişlikte n düğme
static int stnBtnW(int n) { return (456 - (n - 1) * 8) / n; }
static int stnBtnX(int k, int n) { return 12 + k * (stnBtnW(n) + 8); }
static const char* stnBtnName(int k, int n) {
  static const char* const THREE[3] = {"MESSAGE", "GRAPH", "BACK"};
  return n == 3 ? THREE[k] : (k == 0 ? "GRAPH" : "BACK");
}

static void drawStation() {
  const AprsStation& st = selStation;
  char buf[48];
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(MARGIN, MARGIN, 470, 470, green);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(3);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(st.name, 240, 10);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(aprsGlyphName(aprsGlyph(st.symTable, st.symCode)), 240, 46);
  if (st.isObject && st.from[0]) snprintf(buf, sizeof(buf), "object reported by %.9s", st.from);
  else                           snprintf(buf, sizeof(buf), "APRS symbol %c%c", st.symTable, st.symCode);
  lcd.setTextColor(green, TFT_BLACK);
  if (st.emergency) { snprintf(buf, sizeof(buf), "EMERGENCY (Mic-E status)"); lcd.setTextColor(uiRgb(255, 60, 60), TFT_BLACK); }
  lcd.drawString(buf, 240, 72);
  aprsStationRepeater();                                // röle listesindeyse frekans bilgileri (72_rf_baglanti.ino)
  lcd.drawFastHLine(15, 130, 450, greenDark);
  drawStationRows();
  // Nesnelere mesaj yazılmaz; gerçek istasyonlarda MESSAGE düğmesi de çıkar. Hava istasyonlarında GRAPH eklenir.
  if (st.hasWx) {
    const int n = st.isObject ? 2 : 3;
    for (int k = 0; k < n; k++) uiButton(stnBtnX(k, n), DET_BTN_Y, stnBtnW(n), DET_BTN_H, stnBtnName(k, n), false);
    return;
  }
  if (!st.isObject) uiButton(DET_BACK_X, DET_BTN_Y, DET_BACK_W, DET_BTN_H, "MESSAGE", false);
  uiButton(st.isObject ? 150 : DET_TRACK_X, DET_BTN_Y, st.isObject ? 180 : DET_TRACK_W, DET_BTN_H, "BACK", false);
}

// ---------- APRS: hava grafiği ----------
const int WXG_X = 58, WXG_W = 406, WXG_Y0 = 52, WXG_H = 100, WXG_DY = 110;

// Bir panel: kind 0 sıcaklık, 1 basınç, 2 rüzgâr (çizgi) ve hamle (noktalar)
static void drawWxPanel(int h, int kind, uint32_t nowMin, uint32_t spanMin) {
  static const char* const NAME[3] = {"TEMPERATURE C", "PRESSURE hPa", "WIND km/h"};
  const WxHist& w = wxHist[h];
  const int y0 = WXG_Y0 + kind * WXG_DY;
  const uint16_t col = kind == 0 ? (uint16_t)TFT_YELLOW : kind == 1 ? uiRgb(90, 200, 255) : (uint16_t)TFT_WHITE;
  char buf[64];
  float lo = 1e9f, hi = -1e9f, last = 0;
  bool any = false;
  for (int i = 0; i < w.count; i++) {
    const WxPoint& q = w.pt[i];
    if (q.min > nowMin) continue;
    float v;
    if (kind == 0)      { if (q.t10 == -32768) continue; v = q.t10 / 10.0f; }
    else if (kind == 1) { if (q.p10 == 0) continue; v = q.p10 / 10.0f; }
    else                { if (q.wind == 255) continue; v = q.wind; if (q.gust != 255 && q.gust > v) { if (q.gust > hi) hi = q.gust; } }
    if (v < lo) lo = v;
    if (v > hi) hi = v;
    last = v;
    any = true;
  }
  lcd.drawRect(WXG_X, y0, WXG_W, WXG_H, greenDim);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(col, TFT_BLACK);
  if (!any) { snprintf(buf, sizeof(buf), "%s: not reported by this station", NAME[kind]); lcd.drawString(buf, WXG_X + 6, y0 + 5); return; }
  if (kind == 2) { lo = 0; if (hi < 10) hi = 10; }                        // rüzgâr sıfırdan başlar
  else {
    const float minSpan = kind == 0 ? 2.0f : 2.0f;                        // düz çizgi abartılmasın
    if (hi - lo < minSpan) { const float mid = (hi + lo) / 2; lo = mid - minSpan / 2; hi = mid + minSpan / 2; }
  }
  if (kind == 0 && w.pt[w.count - 1].hum != 255) snprintf(buf, sizeof(buf), "%s   now %.1f   humidity %d %%", NAME[kind], last, (int)w.pt[w.count - 1].hum);
  else if (kind == 2 && w.pt[w.count - 1].gust != 255) snprintf(buf, sizeof(buf), "%s   now %.0f   gust %d (dots)", NAME[kind], last, (int)w.pt[w.count - 1].gust);
  else snprintf(buf, sizeof(buf), kind == 2 ? "%s   now %.0f" : "%s   now %.1f", NAME[kind], last);
  lcd.drawString(buf, WXG_X + 6, y0 + 5);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.setTextDatum(middle_right);
  snprintf(buf, sizeof(buf), kind == 2 ? "%.0f" : "%.1f", hi); lcd.drawString(buf, WXG_X - 4, y0 + 20);
  snprintf(buf, sizeof(buf), kind == 2 ? "%.0f" : "%.1f", lo); lcd.drawString(buf, WXG_X - 4, y0 + WXG_H - 8);
  const int py0 = y0 + 20, ph = WXG_H - 28;                               // çizim alanı (üstte yazı için yer)
  int px = -1, py = -1;
  uint32_t pmin = 0;
  for (int i = 0; i < w.count; i++) {
    const WxPoint& q = w.pt[i];
    if (q.min > nowMin) continue;                                         // saat geri sıçradıysa işaretsiz taşma önlenir
    float v;
    if (kind == 0)      { if (q.t10 == -32768) continue; v = q.t10 / 10.0f; }
    else if (kind == 1) { if (q.p10 == 0) continue; v = q.p10 / 10.0f; }
    else                { if (q.wind == 255) continue; v = q.wind; }
    const uint32_t ago = nowMin - q.min;
    if (ago > spanMin) continue;
    const int x = WXG_X + WXG_W - 4 - (int)((uint64_t)ago * (uint32_t)(WXG_W - 8) / spanMin);
    const int y = py0 + ph - (int)lroundf((v - lo) / (hi - lo) * ph);
    if (px >= 0 && q.min >= pmin && q.min - pmin <= 45) lcd.drawLine(px, py, x, y, col);   // 45 dakikadan uzun boşlukta çizgi kesilir
    lcd.fillRect(x - 1, y - 1, 3, 3, col);
    if (kind == 2 && q.gust != 255 && q.gust > q.wind) lcd.fillRect(x - 1, py0 + ph - (int)lroundf((q.gust - lo) / (hi - lo) * ph) - 1, 2, 2, TFT_YELLOW);
    px = x; py = y; pmin = q.min;
  }
}

static uint32_t wxDrawMs = 0;
static void drawWx() {
  char buf[64];
  snprintf(buf, sizeof(buf), "%.9s WEATHER", selStation.name);
  uiTitle(buf);
  wxDrawMs = millis();
  wxLoad();
  const uint32_t nowMin = wxNowMin();
  wxPrune(nowMin);
  const int h = wxFind(selStation.name);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
  if (nowMin == 0) {
    uiCenterText("WAITING FOR TIME", 170, TFT_YELLOW);
    uiCenterText("NTP or GPS clock sync needed", 214, green);
    uiCenterText("before weather history can be plotted.", 240, green);
    return;
  }
  if (h < 0 || wxHist[h].count < 2) {
    uiCenterText("Collecting data.", 170, TFT_WHITE);
    uiCenterText("One point every 10 minutes", 214, green);
    uiCenterText("while APRS is connected.", 240, green);
    uiCenterText("STAY CONNECTED keeps it going", 284, green);
    uiCenterText("in the other modes.", 310, green);
    return;
  }
  const WxHist& w = wxHist[h];
  uint32_t span = (nowMin > w.pt[0].min) ? (nowMin - w.pt[0].min) : 60UL;
  if (span < 60) span = 60;                             // en az bir saatlik eksen
  for (int k = 0; k < 3; k++) drawWxPanel(h, k, nowMin, span);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.setTextDatum(top_left);
  if (span >= 120) snprintf(buf, sizeof(buf), "%.1f h ago", span / 60.0f); else snprintf(buf, sizeof(buf), "%d min ago", (int)span);
  lcd.drawString(buf, WXG_X, WXG_Y0 + 3 * WXG_DY - 6);
  lcd.setTextDatum(top_right);
  lcd.drawString("now", WXG_X + WXG_W, WXG_Y0 + 3 * WXG_DY - 6);
  lcd.setTextDatum(top_center);
  snprintf(buf, sizeof(buf), "%d points, last 24 h, kept after power off", (int)w.count);
  lcd.drawString(buf, WXG_X + WXG_W / 2, WXG_Y0 + 3 * WXG_DY - 6);
}

// Ana döngüden: grafik sayfası açıkken dakikada bir yenilenir
static void wxService(uint32_t now) {
  if (screen == SCR_APRS_WX && now - wxDrawMs >= 60000UL) drawWx();
  if (!wxLoaded && wxNowMin() != 0) wxLoad();          // saat gelince eski geçmişi oku
  if (wxDirty && (screen == SCR_SLEEP ? now - wxSavedMs > 10UL * 60000UL : now - wxSavedMs > 120UL * 60000UL)) wxSave();
}

// ---------- APRS: istasyon listesi sayfası ----------
// Uçak listesiyle aynı düzen: sayfada on satır, satıra dokununca ayrıntı açılır.
// SORT düğmesi sıralamayı "en yakın" ile "en son duyulan" arasında değiştirir.
const int STN_SORT_X = 12, STN_SORT_Y = 404, STN_SORT_W = 250, STN_SORT_H = 60;
static uint8_t  stnOrder[MAX_STATIONS];   // sıralı görünüm: stations[] içindeki yerler
static float* stnDist = nullptr;    // merkeze uzaklık (km), sıralama ve gösterim için
static int      stnPage = 0;
static bool     stnByAge = false;         // false: en yakın önce; true: en son duyulan önce
static uint32_t stnShownSig = 0, stnDrawnMs = 0;

static int stnPageCount() { return stationCount > 0 ? (stationCount + LIST_ROWS - 1) / LIST_ROWS : 1; }

// Tablo değişti mi anlamak için ucuz bir imza
static uint32_t stnSignature() {
  uint32_t sig = (uint32_t)stationCount * 65537u;
  for (int i = 0; i < stationCount; i++) sig += stations[i].packets;
  return sig;
}

static void drawStationList() {
  char buf[48], dist[12], age[8];
  const uint32_t now = millis();

  for (int i = 0; i < stationCount; i++) {
    stnOrder[i] = (uint8_t)i;
    stnDist[i] = distanceKm(homeLat, homeLon, stations[i].lat, stations[i].lon);
  }
  for (int i = 1; i < stationCount; i++) {              // araya sokarak sıralama (en çok 200 kayıt)
    const uint8_t v = stnOrder[i];
    int j = i - 1;
    while (j >= 0) {
      const uint8_t w = stnOrder[j];
      const bool before = stnByAge ? ((uint32_t)(now - stations[v].heardMs) < (uint32_t)(now - stations[w].heardMs))
                                   : (stnDist[v] < stnDist[w]);
      if (!before) break;
      stnOrder[j + 1] = w;
      j--;
    }
    stnOrder[j + 1] = v;
  }
  if (stnPage >= stnPageCount()) stnPage = stnPageCount() - 1;

  lcd.fillRect(MARGIN + 1, LIST_ROW_Y0 - 2, 468, LIST_ROWS * LIST_ROW_H + 2, TFT_BLACK);
  lcd.setTextSize(2);
  lcd.setTextDatum(middle_left);
  if (stationCount == 0) {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("No stations heard yet.", 24, LIST_ROW_Y0 + 40);
  }
  for (int r = 0; r < LIST_ROWS; r++) {
    const int k = stnPage * LIST_ROWS + r;
    if (k >= stationCount) break;
    const AprsStation& st = stations[stnOrder[k]];
    const uint32_t secs = (uint32_t)(now - st.heardMs) / 1000;
    if (secs < 100)        snprintf(age, sizeof(age), "%lus", (unsigned long)secs);
    else if (secs < 6000)  snprintf(age, sizeof(age), "%lum", (unsigned long)(secs / 60));
    else                   snprintf(age, sizeof(age), "%luh", (unsigned long)(secs / 3600));
    fmtDistance(dist, sizeof(dist), stnDist[stnOrder[k]]);
    // çağrı işareti, uzaklık, yön, en son ne zaman duyuldu, tür
    snprintf(buf, sizeof(buf), "%-9.9s %7.7s %03d %4.4s %.10s", st.name, dist,
             ((int)lroundf(bearingDeg(homeLat, homeLon, st.lat, st.lon))) % 360, age,
             aprsGlyphShort(aprsGlyph(st.symTable, st.symCode)));
    uint16_t color = greenBright;
    if (strcasecmp(st.name, cfgCall) == 0)             color = TFT_YELLOW;      // kendi istasyonumuz
    else if (secs * 1000UL > APRS_OLD_MS)              color = greenDim;        // yarım saattir duyulmadı
    lcd.setTextColor(color, TFT_BLACK);
    lcd.drawString(buf, 16, LIST_ROW_Y0 + r * LIST_ROW_H + LIST_ROW_H / 2);
  }

  // Üst çubuğun ortası: sayfa; alt: sıralama düğmesi ve istasyon sayısı
  snprintf(buf, sizeof(buf), "%d/%d", stnPage + 1, stnPageCount());
  lcd.fillRect(LB_PREV_X + LB_PREV_W + 4, LB_Y, LB_NEXT_X - LB_PREV_X - LB_PREV_W - 8, LB_H, TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(buf, 240, LB_Y + LB_H / 2);
  uiButton(STN_SORT_X, STN_SORT_Y, STN_SORT_W, STN_SORT_H, stnByAge ? "SORT: LATEST" : "SORT: NEAREST", false);
  snprintf(buf, sizeof(buf), "%d stations", stationCount);
  lcd.fillRect(STN_SORT_X + STN_SORT_W + 6, STN_SORT_Y, 468 - STN_SORT_X - STN_SORT_W - 6, STN_SORT_H, TFT_BLACK);
  lcd.setTextDatum(middle_right);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(buf, 462, STN_SORT_Y + STN_SORT_H / 2);

  stnShownSig = stnSignature();
  stnDrawnMs = now;
}

static void drawStationListPage() {
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(MARGIN, MARGIN, 470, 470, green);
  uiButton(LB_RADAR_X, LB_Y, LB_RADAR_W, LB_H, "MAP", false);
  uiButton(LB_PREV_X,  LB_Y, LB_PREV_W,  LB_H, "<", false);
  uiButton(LB_NEXT_X,  LB_Y, LB_NEXT_W,  LB_H, ">", false);
  uiButton(LB_MENU_X,  LB_Y, LB_MENU_W,  LB_H, "MENU", false);
  drawStationList();
}

// Seçili istasyonu tablodan tazeler (yeni paket gelmiş olabilir) ve satırları yeniler
static void updateStation() {
  const int i = aprsFindStation(selStation.name);
  if (i >= 0) selStation = stations[i];
  drawStationRows();
}

// ---------- APRS: beacon (kendi konumunu bildirme) sayfası ----------
enum { BCN_ON = 0, BCN_PRECISION, BCN_SYMBOL, BCN_COMMENT, BCN_STATUS, BCN_INTERVAL, BCN_ROWS };
const int BCN_BTN_Y = 404, BCN_BTN_H = 60, BCN_SEND_X = 20, BCN_SEND_W = 210, BCN_BACK_X = 250, BCN_BACK_W = 210;

static void drawBeaconRow(int row) {
  char v[28];
  switch (row) {
    case BCN_ON:        drawValueRow(row, "BEACON", beaconOn ? "ON" : "OFF");                          break;
    case BCN_PRECISION: drawValueRow(row, "POSITION", beaconExact ? "EXACT" : "APPROX 1-2 km");        break;
    case BCN_SYMBOL:    drawValueRow(row, "SYMBOL", BEACON_SYM_NAME[beaconSymIdx]);                    break;
    case BCN_COMMENT:
      snprintf(v, sizeof(v), "%.20s%s", beaconComment[0] ? beaconComment : "(none)", strlen(beaconComment) > 20 ? ".." : "");
      drawValueRow(row, "COMMENT", v);
      break;
    case BCN_STATUS:
      snprintf(v, sizeof(v), "%.20s%s", beaconStatus[0] ? beaconStatus : "(none)", strlen(beaconStatus) > 20 ? ".." : "");
      drawValueRow(row, "STATUS", v);
      break;
    default:
      snprintf(v, sizeof(v), "%d min", BEACON_MIN[beaconIntIdx]);
      drawValueRow(row, "EVERY", v);
      break;
  }
}

// Satırların altındaki bilgi: en son ne zaman gönderildi ya da neden gönderilmiyor
static void drawBeaconInfo() {
  char buf[48];
  uint16_t color = green;
  const uint32_t now = millis();
  if (!cfgCall[0])                      { snprintf(buf, sizeof(buf), "Set your callsign first.");          color = TFT_YELLOW; }
  else if (!beaconOn)                   { snprintf(buf, sizeof(buf), "Beacon is off: nothing is sent.");   color = greenDim; }
  else if (aprsState != APRS_ONLINE)    { snprintf(buf, sizeof(buf), "Not connected to APRS-IS.");         color = TFT_YELLOW; }
  else if (!aprsVerified)               { snprintf(buf, sizeof(buf), "Login not verified: cannot send.");  color = TFT_YELLOW; }
  else if (beaconSent) {
    const uint32_t age = (now - beaconLastMs) / 1000;
    if (age < 120) snprintf(buf, sizeof(buf), "Last sent %lu s ago.", (unsigned long)age);
    else           snprintf(buf, sizeof(buf), "Last sent %lu min ago.", (unsigned long)(age / 60));
  } else {
    const int32_t wait = (int32_t)(beaconNotBeforeMs - now) / 1000;
    snprintf(buf, sizeof(buf), "First beacon in %ld s.", (long)(wait > 0 ? wait : 0));
  }
  lcd.fillRect(15, 352, 450, 46, TFT_BLACK);
  uiCenterText(buf, 354, color);
  uiCenterText("Position: SETTINGS > LOCATION", 378, greenDim);
}

static void drawBeacon() {
  uiTitle("BEACON");
  for (int i = 0; i < BCN_ROWS; i++) drawBeaconRow(i);
  drawBeaconInfo();
  uiButton(BCN_SEND_X, BCN_BTN_Y, BCN_SEND_W, BCN_BTN_H, "SEND NOW", false);
  uiButton(BCN_BACK_X, BCN_BTN_Y, BCN_BACK_W, BCN_BTN_H, "BACK", false);
}

static void beaconTap(int row) {
  switch (row) {
    case BCN_ON:        beaconOn = !beaconOn;                               break;
    case BCN_PRECISION: beaconExact = !beaconExact;                         break;
    case BCN_SYMBOL:    beaconSymIdx = (uint8_t)((beaconSymIdx + 1) & 3);   break;
    case BCN_INTERVAL:  beaconIntIdx = (uint8_t)((beaconIntIdx + 1) % 3);   break;
    case BCN_COMMENT:
      openKeyboard(KB_BCN_COMMENT, "BEACON COMMENT", "shown with your station", beaconComment, 36, 0);
      return;
    default:
      openKeyboard(KB_BCN_STATUS, "STATUS TEXT", "empty = no status packet", beaconStatus, 40, 0);
      return;
  }
  // İlk gönderim, ayarlar bitsin diye son değişiklikten 30 saniye sonraya kalır
  if (!beaconSent) beaconNotBeforeMs = millis() + 30000;
  saveSettings();
  drawBeaconRow(row);
  drawBeaconInfo();
}

// ---------- APRS: mesajlar sayfası ----------
const int MSG_ROWS = 5, MSG_Y0 = 50, MSG_ROW_H = 68;
const int MSG_BTN_Y = 404, MSG_BTN_H = 60;
const int MSG_NEW_X = 12, MSG_NEW_W = 124, MSG_PREV_X = 146, MSG_PREV_W = 70, MSG_NEXT_X = 226, MSG_NEXT_W = 70, MSG_BACK_X = 344, MSG_BACK_W = 124;
static int msgPage = 0;

// ---------- Mesajlar: kalıcı saklama, mesaj sayfası, hızlı alıcılar ve metinler ----------
// Mesajlar cihazın ayar belleğinde (NVS) saklanır; harita karolarının durduğu bölümden bağımsızdır.
// Flaşa yazarken görüntü bozulduğu için kayıt ekran zaten değişirken (showScreen) yapılır; ekran
// uzun süre değişmezse bir dakika sonra ekran kısa bir an karartılarak yapılır.
const uint8_t  MSG_STORE_VERSION = 2;
const uint32_t MSG_SAVE_IDLE_MS = 60000;
static uint32_t msgSavedHash = 0, msgDirtySinceMs = 0;
static bool     msgLoaded = false;

static uint32_t msgHash() {                             // saklanması gereken alanların özeti
  uint32_t h = 2166136261UL ^ (uint32_t)messageCount;
  for (int i = 0; i < messageCount; i++) {
    const AprsMessage& m = messages[i];
    const uint8_t* parts[3] = {(const uint8_t*)m.peer, (const uint8_t*)m.text, (const uint8_t*)m.id};
    const size_t lens[3] = {sizeof(m.peer), sizeof(m.text), sizeof(m.id)};
    for (int k = 0; k < 3; k++) for (size_t j = 0; j < lens[k]; j++) h = (h ^ parts[k][j]) * 16777619UL;
    h = (h ^ m.out) * 16777619UL;
    h = (h ^ m.state) * 16777619UL;
    h = (h ^ m.unixTime) * 16777619UL;
  }
  return h;
}

static void msgSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("msgv", MSG_STORE_VERSION);
  if (messageCount > 0) prefs.putBytes("msgs", messages, sizeof(AprsMessage) * messageCount);
  else                  prefs.remove("msgs");
  prefs.end();
  msgSavedHash = msgHash();
  msgDirtySinceMs = 0;
}

static void msgLoad() {
  msgLoaded = true;
  Preferences prefs;
  prefs.begin("airradar", true);
  const size_t bytes = prefs.getBytesLength("msgs");
  if (prefs.getUChar("msgv", 0) == MSG_STORE_VERSION && bytes > 0 && bytes <= (sizeof(AprsMessage) * (MAX_MESSAGES)) && bytes % sizeof(AprsMessage) == 0) {
    prefs.getBytes("msgs", messages, bytes);
    messageCount = (int)(bytes / sizeof(AprsMessage));
    for (int i = 0; i < messageCount; i++) {
      AprsMessage& m = messages[i];
      m.peer[sizeof(m.peer) - 1] = m.text[sizeof(m.text) - 1] = m.id[sizeof(m.id) - 1] = 0;
      m.timeMs = millis();
      m.nextTryMs = 0;
      if (m.out && m.state == MSG_PENDING) m.state = MSG_FAILED;        // kapanırken yoldaydı: yeniden gönderilmez
    }
  }
  prefs.end();
  msgSavedHash = msgHash();
}

static int messageCountNow() { return messageCount; }

static void aprsClearMessages() {
  messageCount = 0;
  msgSel = -1;
  msgDirty = true;
}

// Yalnızca harita karolarını siler. Defter, mesajlar, hava geçmişi, SSTV resmi ve röle listesi aynı bölümdedir
// ve korunur. Bölüm bağlanamıyorsa hiçbir şey silinmez (v5.19.1; önceden biçimlendiriliyordu); biçimlendirme
// yalnızca FACTORY RESET'tedir.
static void aprsClearMapCache() {
  {
    FsLockGuard guard;
    if (guard.locked && !fsTried) { fsTried = true; fsReady = fsMount(); }
  }
  if (fsReady) {
    showMessage("CLEARING MAP TILES", "please wait, up to 1 min");
    tileDeleteAll();
    return;
  }
  Serial.println("FFat baglanamiyor: hicbir sey silinmedi");
  showMessage("STORAGE CANNOT BE OPENED", "nothing erased - FACTORY RESET formats it");
  delay(2500);
}

static bool msgNeedsSave() { return msgLoaded && msgHash() != msgSavedHash; }

// Ana döngüden: değişiklik bir dakikadır saklanmadıysa ekranı yeniden çizerek sakla
static void msgPersistService(uint32_t now) {
  static uint32_t lastCheckMs = 0;
  if (now - lastCheckMs < 2000) return;
  lastCheckMs = now;
  if (!msgNeedsSave()) { msgDirtySinceMs = 0; return; }
  if (msgDirtySinceMs == 0) { msgDirtySinceMs = now ? now : 1; return; }
  if (now - msgDirtySinceMs < MSG_SAVE_IDLE_MS || screen == SCR_KEYBOARD || wifiSetupActive) return;
  showScreen(screen);                                   // showScreen kaydı kendisi yapar
}

static void msgDelete(int index) {
  if (index < 0 || index >= messageCount) return;
  if (index < messageCount - 1) memmove(&messages[index], &messages[index + 1], (size_t)(messageCount - 1 - index) * sizeof(AprsMessage));
  messageCount--;
  if (msgSel == index) msgSel = -1;
  else if (msgSel > index) msgSel--;
  msgDirty = true;
}

// Mesajın zamanı: bugünse "14:32", değilse "02.12 14:32"; saat bilinmiyorsa geçen süre
static void msgWhen(int index, char* buf, size_t n) {
  const AprsMessage& m = messages[index];
  const time_t now = time(nullptr);
  if (m.unixTime > 1700000000UL && now > 1700000000) {
    const time_t t = (time_t)m.unixTime;
    struct tm a, b;
    localtime_r(&t, &a);
    localtime_r(&now, &b);
    if (a.tm_yday == b.tm_yday && a.tm_year == b.tm_year) snprintf(buf, n, "%02d:%02d", a.tm_hour, a.tm_min);
    else                                                  snprintf(buf, n, "%02d.%02d %02d:%02d", a.tm_mday, a.tm_mon + 1, a.tm_hour, a.tm_min);
    return;
  }
  const uint32_t age = (millis() - m.timeMs) / 60000;
  if (age < 1)        snprintf(buf, n, "now");
  else if (age < 120) snprintf(buf, n, "%lum", (unsigned long)age);
  else                snprintf(buf, n, "%luh", (unsigned long)(age / 60));
}

static const char* msgStateText(int index, char* tmp, size_t n, uint16_t& color) {
  const AprsMessage& m = messages[index];
  color = TFT_WHITE;
  if (m.out) {
    if (m.state == MSG_DELIVERED)     { color = greenBright; return "delivered"; }
    if (m.state == MSG_FAILED)        { color = uiRgb(255, 80, 80); return "NO ACK"; }
    if (m.state == MSG_REJECTED)      { color = uiRgb(255, 80, 80); return "REJECTED"; }
    color = TFT_YELLOW;
    if (m.tries == 0) return "queued";
    snprintf(tmp, n, "sent %d/%d, no ack", m.tries, MSG_MAX_TRIES);
    return tmp;
  }
  if (m.state == MSG_NEW) { color = TFT_YELLOW; return "NEW"; }
  return "";
}

// ----- Mesaj sayfası: metnin tamamı büyük yazıyla -----
const int MV_BTN_W = 144, MV_REPLY_X = 12, MV_DEL_X = 168, MV_BACK_X = 324;

static void drawMessageView() {
  char buf[64], tmp[24];
  if (msgSel < 0 || msgSel >= messageCount) { showScreen(SCR_MESSAGES); return; }
  AprsMessage& m = messages[msgSel];
  if (!m.out && m.state == MSG_NEW) m.state = MSG_READ;
  snprintf(buf, sizeof(buf), "%s %s", m.out ? "TO" : "FROM", m.peer);
  uiTitle(buf);
  uint16_t color;
  const char* st = msgStateText(msgSel, tmp, sizeof(tmp), color);
  char when[32];
  msgWhen(msgSel, when, sizeof(when));
  lcd.setTextSize(2);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(when, 18, 58);
  lcd.setTextDatum(top_right);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(st, 462, 58);
  lcd.drawFastHLine(15, 84, 450, greenDark);
  // Metin sözcük sınırlarından bölünür; satır başına 25 harf (en uzun mesaj üç-dört satır)
  lcd.setTextSize(3);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  const char* p = m.text;
  int y = 100;
  while (*p && y < 370) {
    int n = (int)strlen(p);
    if (n > 25) {
      n = 25;
      for (int k = 25; k > 12; k--) if (p[k] == ' ') { n = k; break; }
    }
    snprintf(buf, sizeof(buf), "%.*s", n, p);
    lcd.drawString(buf, 15, y);
    p += n;
    while (*p == ' ') p++;
    y += 34;
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%d characters - message %d of %d", (int)strlen(m.text), messageCount - msgSel, messageCount);
  lcd.drawString(buf, 240, 384);
  uiButton(MV_REPLY_X, MSG_BTN_Y, MV_BTN_W, MSG_BTN_H, m.out ? "AGAIN" : "REPLY", false);
  uiButton(MV_DEL_X, MSG_BTN_Y, MV_BTN_W, MSG_BTN_H, "DELETE", false);
  uiButton(MV_BACK_X, MSG_BTN_Y, MV_BTN_W, MSG_BTN_H, "BACK", false);
}

// ----- Hızlı alıcılar ve hızlı metinler -----
// NEW -> alıcı seçimi (hazır alıcılar ya da klavye) -> metin seçimi (hazır metinler ya da klavye).
// Hazır alıcının isteğe bağlı bir ön eki olabilir: APRS-WhatsApp geçidi (WTSAPP) için "@takmaad ".
const int QK_SLOTS = 6, QK_Y0 = 54, QK_H = 52, QK_DY = 57, QK_DEL_W = 56;
struct QuickTo { char call[10]; char prefix[22]; };
static QuickTo quickTo[QK_SLOTS];
static char    quickText[QK_SLOTS][44];
static bool    quickLoaded = false;
static int     quickMode = 0;                           // 0: alıcılar, 1: metinler
static int     quickSlot = 0;                           // klavyeyle doldurulmakta olan satır
static char    msgPrefix[22] = "";                      // seçilen alıcının ön eki

static void quickSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putBytes("mqr", quickTo, sizeof(quickTo));
  prefs.putBytes("mqt", quickText, sizeof(quickText));
  prefs.end();
}

static void quickLoad() {
  quickLoaded = true;
  memset(quickTo, 0, sizeof(quickTo));
  memset(quickText, 0, sizeof(quickText));
  Preferences prefs;
  prefs.begin("airradar", true);
  const bool have = prefs.getBytesLength("mqr") == sizeof(quickTo) && prefs.getBytesLength("mqt") == sizeof(quickText);
  if (have) {
    prefs.getBytes("mqr", quickTo, sizeof(quickTo));
    prefs.getBytes("mqt", quickText, sizeof(quickText));
  }
  prefs.end();
  if (!have) {                                          // ilk kullanım: örnekler (silinebilir)
    snprintf(quickTo[0].call, sizeof(quickTo[0].call), "WTSAPP");
    snprintf(quickTo[0].prefix, sizeof(quickTo[0].prefix), "@alias ");
    snprintf(quickTo[1].call, sizeof(quickTo[1].call), "WXBOT");
    snprintf(quickText[0], sizeof(quickText[0]), "73");
    snprintf(quickText[1], sizeof(quickText[1]), "QSL, thanks");
    snprintf(quickText[2], sizeof(quickText[2]), "On my way");
    snprintf(quickText[3], sizeof(quickText[3]), "Call me on the repeater");
  }
  for (int i = 0; i < QK_SLOTS; i++) {
    quickTo[i].call[sizeof(quickTo[i].call) - 1] = quickTo[i].prefix[sizeof(quickTo[i].prefix) - 1] = 0;
    quickText[i][sizeof(quickText[i]) - 1] = 0;
  }
}

static void drawQuick() {
  char buf[64];
  if (!quickLoaded) quickLoad();
  if (quickMode == 0) snprintf(buf, sizeof(buf), "MESSAGE TO"); else snprintf(buf, sizeof(buf), "TEXT FOR %s", msgTo);
  uiTitle(buf);
  for (int i = 0; i < QK_SLOTS; i++) {
    const int y = QK_Y0 + i * QK_DY;
    const bool used = quickMode == 0 ? quickTo[i].call[0] != 0 : quickText[i][0] != 0;
    lcd.drawRect(15, y, 450, QK_H, used ? green : greenDark);
    lcd.setTextSize(2);
    lcd.setTextDatum(middle_left);
    if (!used) {
      lcd.setTextColor(greenDim, TFT_BLACK);
      lcd.drawString(quickMode == 0 ? "+ add a station" : "+ add a text", 28, y + QK_H / 2);
      continue;
    }
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    if (quickMode == 0) snprintf(buf, sizeof(buf), "%-9.9s %.20s", quickTo[i].call, quickTo[i].prefix);
    else                snprintf(buf, sizeof(buf), "%.31s", quickText[i]);
    lcd.drawString(buf, 28, y + QK_H / 2);
    lcd.drawFastVLine(465 - QK_DEL_W, y, QK_H, green);                   // sağdaki X: satırı sil
    lcd.setTextDatum(middle_center);
    lcd.setTextColor(uiRgb(255, 90, 90), TFT_BLACK);
    lcd.drawString("X", 465 - QK_DEL_W / 2, y + QK_H / 2);
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(quickMode == 0 ? "tap a station - X removes it - the text shown goes before your message" : "tap a text to check and send it - X removes it", 240, 394);
  uiButton(12, MSG_BTN_Y, 220, MSG_BTN_H, quickMode == 0 ? "TYPE CALLSIGN" : "TYPE TEXT", false);
  uiButton(248, MSG_BTN_Y, 220, MSG_BTN_H, "BACK", false);
}

// Metin klavyesini ön ek + seçilen metinle açar (gönderilmeden önce görülür, düzeltilebilir)
static void quickCompose(const char* text) {
  char title[40], initial[68];
  snprintf(title, sizeof(title), "to %s", msgTo);
  snprintf(initial, sizeof(initial), "%s%s", msgPrefix, text);
  initial[64] = 0;
  openKeyboard(KB_MSG_TEXT, "MESSAGE", title, initial, 64, 0);
}

static void quickTap(int x, int y) {
  if (inRect(x, y, 248, MSG_BTN_Y, 220, MSG_BTN_H)) {                    // BACK
    if (quickMode == 1) { quickMode = 0; drawQuick(); } else showScreen(SCR_MESSAGES);
    return;
  }
  if (inRect(x, y, 12, MSG_BTN_Y, 220, MSG_BTN_H)) {                     // klavyeyle
    if (quickMode == 0) openKeyboard(KB_MSG_TO, "MESSAGE TO", "callsign, e.g. TA1ABC-7", "", 9, 1);
    else                quickCompose("");
    return;
  }
  for (int i = 0; i < QK_SLOTS; i++) {
    if (!inRect(x, y, 15, QK_Y0 + i * QK_DY, 450, QK_H)) continue;
    const bool used = quickMode == 0 ? quickTo[i].call[0] != 0 : quickText[i][0] != 0;
    if (!used) {                                                         // boş satır: doldur
      quickSlot = i;
      if (quickMode == 0) openKeyboard(KB_QUICK_CALL, "QUICK STATION", "callsign, e.g. WTSAPP or TA1ABC-7", "", 9, 1);
      else                openKeyboard(KB_QUICK_TEXT, "QUICK TEXT", "a text you send often", "", 40, 0);
    } else if (x >= 465 - QK_DEL_W) {                                    // X: sil
      if (quickMode == 0) memset(&quickTo[i], 0, sizeof(quickTo[i])); else quickText[i][0] = 0;
      quickSave();
      drawQuick();
    } else if (quickMode == 0) {                                         // alıcı seçildi
      if (strcasecmp(quickTo[i].call, cfgCall) == 0) return;
      snprintf(msgTo, sizeof(msgTo), "%.9s", quickTo[i].call);
      snprintf(msgPrefix, sizeof(msgPrefix), "%s", quickTo[i].prefix);
      quickMode = 1;
      drawQuick();
    } else {
      quickCompose(quickText[i]);
    }
    return;
  }
}

// Hızlı satır klavyelerinden dönüş
static void quickKeyboardDone(bool ok) {
  if (ok && kbText[0]) {
    if (kbPurpose == KB_QUICK_CALL) {
      if (!normalizeCallsign(kbText)) { kbShowError("INVALID: e.g. TA1ABC or WTSAPP"); return; }
      snprintf(quickTo[quickSlot].call, sizeof(quickTo[quickSlot].call), "%.9s", kbText);
      quickTo[quickSlot].prefix[0] = 0;
      quickSave();
      openKeyboard(KB_QUICK_PREFIX, "TEXT IN FRONT (OPTIONAL)", "e.g. @alias and a space for WTSAPP; empty = none", "", 20, 0);
      return;
    }
    if (kbPurpose == KB_QUICK_PREFIX) aprsCleanText(quickTo[quickSlot].prefix, sizeof(quickTo[quickSlot].prefix), kbText, true);
    else                              aprsCleanText(quickText[quickSlot], sizeof(quickText[quickSlot]), kbText);
    quickSave();
  }
  showScreen(SCR_MSG_QUICK);
}

static int msgPageCount() { return messageCount == 0 ? 1 : (messageCount + MSG_ROWS - 1) / MSG_ROWS; }

// Bir sayfada beş mesaj, en yenisi üstte. Her kayıt: yön + istasyon + durum,
// altında iki satıra bölünmüş metin.
static void drawMessages() {
  char buf[48];
  uiTitle("MESSAGES");
  if (msgPage >= msgPageCount()) msgPage = msgPageCount() - 1;
  if (messageCount == 0) uiCenterText("No messages yet.", 200, greenDim);

  const uint32_t now = millis();
  for (int r = 0; r < MSG_ROWS; r++) {
    const int idx = messageCount - 1 - (msgPage * MSG_ROWS + r);        // yeniden eskiye
    if (idx < 0) break;
    AprsMessage& m = messages[idx];
    const int y = MSG_Y0 + r * MSG_ROW_H;
    uint16_t color = TFT_WHITE;
    char stateBuf[24];
    const char* state = "";
    if (m.out) {
      // "delivered": karşı istasyon alındı dedi. Ağa ulaşmış olması yetmez; alındıyı
      // ancak o çağrı işaretiyle bağlı, mesaj alabilen bir istasyon gönderir.
      if (m.state == MSG_DELIVERED)     { state = "delivered";  color = greenBright; }
      else if (m.state == MSG_FAILED)   { state = "NO ACK";     color = uiRgb(255, 80, 80); }
      else if (m.state == MSG_REJECTED) { state = "REJECTED";   color = uiRgb(255, 80, 80); }
      else if (m.tries == 0)            { state = "queued";     color = TFT_YELLOW; }
      else {
        snprintf(stateBuf, sizeof(stateBuf), "sent %d/%d, no ack", m.tries, MSG_MAX_TRIES);
        state = stateBuf;
        color = TFT_YELLOW;
      }
    } else if (m.state == MSG_NEW)      { state = "NEW";        color = TFT_YELLOW; }
    char when[32];
    msgWhen(idx, when, sizeof(when));
    snprintf(buf, sizeof(buf), "%s %-9s %s", m.out ? "TO" : "FROM", m.peer, when);
    (void)now;
    lcd.drawFastHLine(15, y, 450, greenDark);
    lcd.setTextSize(2);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(m.out ? green : greenBright, TFT_BLACK);
    lcd.drawString(buf, 18, y + 6);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(color, TFT_BLACK);
    lcd.drawString(state, 462, y + 6);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.37s", m.text);
    lcd.drawString(buf, 18, y + 26);
    if (strlen(m.text) > 37) {
      snprintf(buf, sizeof(buf), "%.37s", m.text + 37);
      lcd.drawString(buf, 18, y + 46);
    }
    if (!m.out && m.state == MSG_NEW) m.state = MSG_READ;               // görüldü
  }

  uiButton(MSG_NEW_X,  MSG_BTN_Y, MSG_NEW_W,  MSG_BTN_H, "NEW", false);
  uiButton(MSG_PREV_X, MSG_BTN_Y, MSG_PREV_W, MSG_BTN_H, "<", false);
  uiButton(MSG_NEXT_X, MSG_BTN_Y, MSG_NEXT_W, MSG_BTN_H, ">", false);
  uiButton(MSG_BACK_X, MSG_BTN_Y, MSG_BACK_W, MSG_BTN_H, "BACK", false);
  snprintf(buf, sizeof(buf), "%d/%d", msgPage + 1, msgPageCount());
  lcd.setTextSize(1);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(buf, 320, MSG_BTN_Y + MSG_BTN_H / 2);
  msgDirty = false;
}

// Verilen istasyona mesaj yazmak için klavyeyi açar
static void composeMessage(const char* to) {
  char title[40];
  if (strcasecmp(to, cfgCall) == 0) {                   // sunucu kendi paketimizi bize geri yollamaz
    showMessage("THAT IS YOUR OWN CALLSIGN", "a message to yourself cannot arrive");
    delay(2500);
    showScreen(SCR_MESSAGES);
    return;
  }
  snprintf(msgTo, sizeof(msgTo), "%.9s", to);
  (void)title;
  msgPrefix[0] = 0;
  if (!quickLoaded) quickLoad();
  for (int i = 0; i < QK_SLOTS; i++) if (strcasecmp(quickTo[i].call, msgTo) == 0) snprintf(msgPrefix, sizeof(msgPrefix), "%s", quickTo[i].prefix);     // bilinen alıcının ön eki
  quickMode = 1;
  showScreen(SCR_MSG_QUICK);
}

// ---------- Ses çıkışı: ES8311 kodek + NS4150 hoparlör yükselteci ----------
// Kartın ses yolu: ESP32 -(I2S)-> ES8311 (sayısal/analog çevirici) -> NS4150
// yükselteç -> hoparlör konnektörü. Kodek I2C ile ayarlanır; yükseltecin açma
// hattı IO genişleticinin 0 numaralı ucundadır. Uçlar ve ayar sırası Espressif'in
// bu kart için yayımladığı destek paketinden (esp-bsp) ve es8311 sürücüsünden alındı.
#define I2C_ADDR_ES8311 0x18
#define EXP_PA_CTRL     0x01              // TCA9554 IO0: yükselteci açar
const int PIN_I2S_MCLK = 5, PIN_I2S_BCLK = 16, PIN_I2S_WS = 7, PIN_I2S_DOUT = 6, PIN_I2S_DIN = 15;      // DIN: ES7210 (mikrofon)
const int AUDIO_RATE = 16000;             // örnek/saniye; kodeğin ana saati bunun 256 katı

static i2s_chan_handle_t audioTx = nullptr, audioRx = nullptr;
static bool audioTried = false, audioReady = false, audioPaOn = false;
static volatile uint32_t audioActiveMs = 0;
static char audioStatus[28] = "";

static void es8311Write(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(I2C_ADDR_ES8311);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

static uint8_t es8311Read(uint8_t reg) {
  Wire.beginTransmission(I2C_ADDR_ES8311);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom((int)I2C_ADDR_ES8311, 1);
  return Wire.available() ? (uint8_t)Wire.read() : 0;
}

// NS4150 yükselteç (EXP_PA_CTRL) ve ES8311 DAC güç yönetimi (yalnızca Çekirdek 1'den çağrılır)
static void audioSetPa(bool on) {
  if (!audioReady || on == audioPaOn) return;
  if (on) {
    es8311Write(0x12, 0x00);                            // DAC aç
    expOut |= EXP_PA_CTRL;
    expWriteReg(0x01, expOut);                          // NS4150 PA aç
    audioPaOn = true;
    audioActiveMs = millis();
  } else {
    expOut &= (uint8_t)~EXP_PA_CTRL;
    expWriteReg(0x01, expOut);                          // NS4150 PA kapat
    es8311Write(0x12, 0x02);                            // DAC sustur / güç tasarrufu
    audioPaOn = false;
  }
}

// Ses yolunu ilk kullanımda kurar. Başarısızsa audioStatus nedenini söyler.
static bool audioInit() {
  if (audioTried) return audioReady;
  audioTried = true;
  if (!i2cProbe(I2C_ADDR_ES8311)) {
    snprintf(audioStatus, sizeof(audioStatus), "CODEC NOT FOUND");
    return false;
  }

  // I2S: kodek saatini (MCLK) buradan alır, o yüzden önce bu kurulur
  i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  chan.auto_clear = true;                               // veri bitince sessizlik gönder
  i2s_std_config_t cfg = {
    .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG((uint32_t)AUDIO_RATE),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
    .gpio_cfg = {
      .mclk = (gpio_num_t)PIN_I2S_MCLK,
      .bclk = (gpio_num_t)PIN_I2S_BCLK,
      .ws   = (gpio_num_t)PIN_I2S_WS,
      .dout = (gpio_num_t)PIN_I2S_DOUT,
      .din  = (gpio_num_t)PIN_I2S_DIN,
      .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
    },
  };
  if (i2s_new_channel(&chan, &audioTx, &audioRx) != ESP_OK) {
    audioTx = nullptr;
    audioRx = nullptr;
    snprintf(audioStatus, sizeof(audioStatus), "I2S ERROR");
    return false;
  }
  if (i2s_channel_init_std_mode(audioTx, &cfg) != ESP_OK || i2s_channel_enable(audioTx) != ESP_OK) {
    if (audioTx != nullptr) { i2s_del_channel(audioTx); audioTx = nullptr; }
    if (audioRx != nullptr) { i2s_del_channel(audioRx); audioRx = nullptr; }
    snprintf(audioStatus, sizeof(audioStatus), "I2S ERROR");
    return false;
  }
  // Giriş kanalı aynı saatleri kullanır; mikrofon istenince açılır (micInit). Kurulamazsa hoparlör yine çalışır.
  if (audioRx != nullptr && i2s_channel_init_std_mode(audioRx, &cfg) != ESP_OK) {
    i2s_del_channel(audioRx);
    audioRx = nullptr;
  }
  delay(20);

  // ES8311: Espressif sürücüsünün 16 kHz / 16 bit / saat MCLK ucundan ayarı
  es8311Write(0x00, 0x1F);                              // sıfırla
  delay(20);
  es8311Write(0x00, 0x00);
  es8311Write(0x00, 0x80);                              // çalıştır
  es8311Write(0x01, 0x3F);                              // bütün saatler açık, kaynak MCLK ucu
  es8311Write(0x06, es8311Read(0x06) & (uint8_t)~0x20);
  es8311Write(0x02, es8311Read(0x02) & 0x07);           // ön bölücü 1, çarpan 1
  es8311Write(0x03, 0x10);
  es8311Write(0x04, 0x10);
  es8311Write(0x05, 0x00);
  es8311Write(0x06, (uint8_t)((es8311Read(0x06) & 0xE0) | 0x03));
  es8311Write(0x07, es8311Read(0x07) & 0xC0);
  es8311Write(0x08, 0xFF);
  es8311Write(0x00, es8311Read(0x00) & 0xBF);           // köle (saatleri ESP32 üretir)
  es8311Write(0x09, 0x0C);                              // 16 bit giriş
  es8311Write(0x0A, 0x0C);
  es8311Write(0x0D, 0x01);                              // analog bölümü aç
  es8311Write(0x0E, 0x02);
  es8311Write(0x12, 0x00);                              // DAC'ı aç
  es8311Write(0x13, 0x10);                              // çıkış sürücüsü
  es8311Write(0x1C, 0x6A);
  es8311Write(0x37, 0x08);
  es8311Write(0x32, 0xBF);                              // ses düzeyi: 0 dB

  // Yükselteci aç (IO genişletici ucu çıkış ve yüksek)
  expWriteReg(0x03, expReadReg(0x03) & (uint8_t)~EXP_PA_CTRL);
  expOut |= EXP_PA_CTRL;
  expWriteReg(0x01, expOut);

  audioReady = true;
  audioPaOn = true;
  audioActiveMs = millis();
  snprintf(audioStatus, sizeof(audioStatus), "sound ready");
  Serial.println("Ses: ES8311 ve I2S kuruldu, yukseltec acildi.");
  return true;
}

// ---- Çalma kuyruğu ----
// Ağdan gelen ses ana döngüde veya ambeTask'ta çözülüp bu halka tampona yazılır; ayrı bir görev
// tampondan okuyup I2S'e gönderir (I2S yazımı beklettiği için ana döngüde yapılamaz).
const uint32_t AUDIO_RING = 16384;        // 16 kHz örnek, yaklaşık 1 saniye (2'nin kuvveti olmalı)
static int16_t* audioRing = nullptr;
static volatile uint32_t audioHead = 0, audioTail = 0;      // yazılan / okunan örnek sayacı
static volatile uint32_t audioLastPushMs = 0;
static TaskHandle_t audioTaskHandle = nullptr;
static portMUX_TYPE audioRingMux = portMUX_INITIALIZER_UNLOCKED;

static void audioPush(const int16_t* samples, int n) {
  if (audioRing == nullptr || samples == nullptr || n <= 0) return;
  const uint32_t now = millis();
  taskENTER_CRITICAL(&audioRingMux);
  for (int i = 0; i < n; i++) {
    if (audioHead - audioTail >= AUDIO_RING) break;     // tampon dolu: fazlası atılır
    audioRing[audioHead & (AUDIO_RING - 1)] = samples[i];
    audioHead = audioHead + 1;
  }
  audioLastPushMs = now;
  audioActiveMs = now;
  taskEXIT_CRITICAL(&audioRingMux);
}

static bool audioRingHasData() {
  if (audioRing == nullptr) return false;
  taskENTER_CRITICAL(&audioRingMux);
  const uint32_t have = audioHead - audioTail;
  const uint32_t lastMs = audioLastPushMs;
  taskEXIT_CRITICAL(&audioRingMux);
  return have > 0 || (lastMs != 0 && (int32_t)(millis() - lastMs) < 350);
}

static uint32_t audioRingFree() {
  if (audioRing == nullptr) return 0;
  taskENTER_CRITICAL(&audioRingMux);
  const uint32_t have = audioHead - audioTail;
  taskEXIT_CRITICAL(&audioRingMux);
  return (have < AUDIO_RING) ? (AUDIO_RING - have) : 0;
}

// Görevin bir adımı: çalınacak ses varsa 20 ms'lik bölümünü I2S'e yazar.
// Kısa kesintilerde takılmasın diye çalmaya 180 ms birikince başlar; son kalan
// kısa parça da 200 ms beklendikten sonra çalınır.
// 5.59.4: çalma tarafının ölçümü (bağlantı ses sınaması açar). Bağlantı ölçeri "kesinti 0" derken kulak kesinti
// duyabiliyor (kullanıcı, kartta): o zaman sorun parçaların gelişinde değil, kuyruk ile hoparlör arasındadır.
const int AUD_DIAG_N = 12;
static volatile bool     audDiagOn = false;
static volatile uint32_t audDiagT0 = 0, audDiagEmpty = 0, audDiagStepMaxMs = 0, audDiagWriteMaxMs = 0, audDiagLowMin = 0xFFFFFFFF, audDiagLastStepMs = 0;
static volatile uint32_t audDiagEmptyAt[AUD_DIAG_N];
// 5.59.5: takılmaların zaman damgalı kaydı. Her kaynak kendi dizisine yazar (tek yazan), sınama bitince basılır.
//   W = I2S yazması uzun sürdü (ses görevi, çekirdek 0)     R = iki ses parçası arası uzun (okuma görevi, çekirdek 0)
//   T = 5 ms'lik zamanlayıcı gecikti (esp_timer görevi, öncelik 22, çekirdek 0)     L = ana döngünün bir turu uzun (çekirdek 1)
// T de takılıyorsa çekirdek 0 tümüyle duruyor (flaş işlemi / kesmeler kapalı); yalnız W ve R takılıyorsa araya
// daha yüksek öncelikli bir görev giriyor.
const int AUD_EV_SRC = 4, AUD_EV_N = 14;
struct AudEv { uint32_t at; uint16_t dur; };
static AudEv audEv[AUD_EV_SRC][AUD_EV_N];
static volatile uint8_t audEvN[AUD_EV_SRC] = {0, 0, 0, 0};
static volatile uint32_t audEvMore[AUD_EV_SRC] = {0, 0, 0, 0}, audProbeLastMs = 0, audLoopLastMs = 0;
static inline void audEvAdd(int src, uint32_t startMs, uint32_t dur) {
  if (!audDiagOn) return;
  const uint8_t k = audEvN[src];
  if (k >= AUD_EV_N) { audEvMore[src] = audEvMore[src] + 1; return; }
  audEv[src][k].at = startMs - audDiagT0;
  audEv[src][k].dur = (uint16_t)(dur > 65535 ? 65535 : dur);
  audEvN[src] = k + 1;
}
#ifndef HAMDECK_NO_RX_TASK
#include <esp_timer.h>
static esp_timer_handle_t audProbeTimer = nullptr;
static void audProbeCb(void*) {
  const uint32_t now = millis();
  if (audProbeLastMs != 0 && now - audProbeLastMs > 25) audEvAdd(2, audProbeLastMs, now - audProbeLastMs);
  audProbeLastMs = now;
}
#endif
static void audProbeRun(bool on) {
#ifndef HAMDECK_NO_RX_TASK
  if (on && audProbeTimer == nullptr) {
    esp_timer_create_args_t a = {};
    a.callback = audProbeCb;
    a.name = "audprobe";
    if (esp_timer_create(&a, &audProbeTimer) != ESP_OK) audProbeTimer = nullptr;
  }
  if (audProbeTimer == nullptr) return;
  esp_timer_stop(audProbeTimer);
  audProbeLastMs = 0;
  if (on) esp_timer_start_periodic(audProbeTimer, 5000);
#else
  (void)on;
#endif
}
static void audDiagStart(uint32_t now) {
  audDiagOn = false;
  for (int i = 0; i < AUD_EV_SRC; i++) { audEvN[i] = 0; audEvMore[i] = 0; }
  audLoopLastMs = 0;
  audDiagT0 = now; audDiagEmpty = 0; audDiagStepMaxMs = 0; audDiagWriteMaxMs = 0; audDiagLowMin = 0xFFFFFFFF; audDiagLastStepMs = 0;
  audDiagOn = true;
}

static bool audioTaskStep() {
  static bool playing = false;
  static int16_t out[320];
  if (sstvTxOn) {                                       // SSTV gönderiliyor: öteki sesler atılır
    sstvTxBusy = true;
    __sync_synchronize();
    if (!sstvTxOn) { sstvTxBusy = false; return false; }
    taskENTER_CRITICAL(&audioRingMux);
    audioTail = audioHead;
    taskEXIT_CRITICAL(&audioRingMux);
    playing = false;
    const int n = sstvTxFill(out, 320);
    sstvTxBusy = false;
    if (n <= 0) {
      // K1: I2S DMA'daki son SSTV satırları bitmeden ES8311 kazancı değişmesin (~120 ms sessizlik)
      memset(out, 0, sizeof(out));
      for (int f = 0; f < 6 && sstvTxOn; f++) {
        audioActiveMs = millis();
        size_t zw = 0;
        i2s_channel_write(audioTx, out, sizeof(out), &zw, 500);
      }
      sstvTxOn = false;
      sstvTxEnded = true;
      return false;
    }
    audioActiveMs = millis();
    size_t w = 0;
    i2s_channel_write(audioTx, out, (size_t)n * sizeof(int16_t), &w, 500);
    return true;
  }
  uint32_t n = 0;
  const uint32_t now = millis();
  taskENTER_CRITICAL(&audioRingMux);
  const uint32_t have = audioHead - audioTail;
  if (!playing) {
    if (have >= 2880 || (have > 0 && (int32_t)(now - audioLastPushMs) > 200)) playing = true;
  }
  if (audDiagOn && playing) {
    if (audDiagLastStepMs != 0 && now - audDiagLastStepMs > audDiagStepMaxMs) audDiagStepMaxMs = now - audDiagLastStepMs;
    if (have < audDiagLowMin) audDiagLowMin = have;
    if (have == 0) {                                     // kuyruk boşaldı: çalma durur, yeniden 180 ms dolana dek sessizlik
      if (audDiagEmpty < (uint32_t)AUD_DIAG_N) audDiagEmptyAt[audDiagEmpty] = now - audDiagT0;
      audDiagEmpty = audDiagEmpty + 1;
    }
  }
  audDiagLastStepMs = playing ? now : 0;
  if (playing) {
    if (have == 0) {
      playing = false;
    } else {
      n = have < 320 ? have : 320;
      for (uint32_t i = 0; i < n; i++) out[i] = audioRing[(audioTail + i) & (AUDIO_RING - 1)];
      audioTail = audioTail + n;
      audioActiveMs = now;
    }
  }
  taskEXIT_CRITICAL(&audioRingMux);
  if (n == 0) return false;
  size_t written = 0;
  i2s_channel_write(audioTx, out, n * sizeof(int16_t), &written, 500);
  if (audDiagOn) { const uint32_t d = millis() - now; if (d > audDiagWriteMaxMs) audDiagWriteMaxMs = d; if (d > 45) audEvAdd(0, now, d); }
  return true;
}

// ---- Mikrofon (ES7210, kart üzerindeki iki mikrofondan birincisi) ----
// Ses görevi 20 ms'lik parçalar okur; her 4 ms'lik bölüm için 450-1650 Hz arasındaki 9 Goertzel diliminin
// genliği, tepe frekansı ve SNR değeri hesaplanıp halkaya yazılır. Mors çözücü bunu ana döngüde okur.
// Ayar sırası Espressif'in es7210 sürücüsünden (16 kHz, 16 bit, saat MCLK ucundan 256 x).
const int      MIC_BLOCK = 64;                          // örnek: 4 ms
const int      MIC_FREQS = 9;
const uint32_t MIC_RING = 512;                          // bölüm: yaklaşık 2 saniye (2'nin kuvveti)
const int      MIC_GAINS = 4;
static const uint16_t MIC_BIN_HZ[MIC_FREQS] = {450, 600, 750, 900, 1050, 1200, 1350, 1500, 1650};
static const uint8_t  MIC_GAIN_REG[MIC_GAINS] = {6, 8, 10, 13};          // 18, 24, 30, 36 dB
static const uint8_t  MIC_GAIN_DB[MIC_GAINS] = {18, 24, 30, 36};
static volatile bool     micOn = false;
static volatile bool     micCalibReset = false, micDspReset = false, dtmfDspReset = false, sstvDspReset = false;
static volatile uint32_t dtmfMuteUntil = 0;
static volatile uint16_t cwPitchHz = 0;
static volatile uint8_t  cwPitchBin = 0;
static volatile uint16_t cwPitchBars[MIC_FREQS] = {0};
static volatile int8_t   cwSnrDb = 0;
static bool              micTried = false, micReady = false;
static uint8_t           micAddr = 0, micGainIdx = 2;   // NVS: mgain
static char              micStatus[36] = "";
static uint16_t          micRing[MIC_RING];             // bit 15: saf ton, 0-14: genlik
static volatile uint32_t micHead = 0;
static uint32_t          micTail = 0;

static void micWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(micAddr);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

static void micSetGain() {
  if (!micReady) return;
  for (uint8_t reg = 0x43; reg <= 0x46; reg++) micWrite(reg, (uint8_t)(MIC_GAIN_REG[micGainIdx] | 0x10));
}

// ---- DTMF çözücü (HAM TOOLS > DTMF sayfası açıkken mikrofon buraya gelir) ----
// 25 ms'lik (400 örnek, 40 Hz çözünürlük) bölümlerde sekiz DTMF frekansı ölçülür. Bir satır ve bir sütun
// tonu birlikte, sesin çoğunu oluşturuyor ve gruplarındaki diğer tonlardan belirgin güçlüyse o tuş;
// aynı tuş iki bölüm (50 ms) üst üste görülünce bir kez yazılır, sessizlik gelince bir sonrakine hazırlanır.
const int DTMF_N = 400;
static const char DTMF_KEYS[4][4] = {{'1', '2', '3', 'A'}, {'4', '5', '6', 'B'}, {'7', '8', '9', 'C'}, {'*', '0', '#', 'D'}};
static const int  DTMF_HZ[8] = {697, 770, 852, 941, 1209, 1336, 1477, 1633};
static volatile bool     dtmfOn = false;
static volatile bool     afskOn = false;                // APRS RF çözücü (57_aprs_rf.ino) mikrofonu dinliyor
static volatile char     dtmfRing[32];
static volatile uint32_t dtmfHead = 0;
static uint32_t          dtmfTail = 0;
static volatile uint16_t dtmfLevel = 0;                 // son bölümdeki en güçlü satır tonunun genliği (gösterge)

static void dtmfProcess(const int16_t* s, int n) {
  static float coef[8], s1[8], s2[8], energy = 0, dc = 0;
  static int count = 0, same = 0;
  static char last = 0, sent = 0;
  if (coef[0] == 0.0f) for (int k = 0; k < 8; k++) coef[k] = 2.0f * cosf(2.0f * (float)M_PI * DTMF_HZ[k] / 16000.0f);
  if (dtmfDspReset) {
    dtmfDspReset = false;
    for (int k = 0; k < 8; k++) s1[k] = s2[k] = 0.0f;
    energy = 0.0f; dc = 0.0f;
    count = 0; same = 0;
    last = 0; sent = 0;
    dtmfLevel = 0;
  }
  for (int i = 0; i < n; i++) {
    dc += ((float)s[i] - dc) * (1.0f / 256.0f);
    const float x = (float)s[i] - dc;
    energy += x * x;
    for (int k = 0; k < 8; k++) { const float s0 = x + coef[k] * s1[k] - s2[k]; s2[k] = s1[k]; s1[k] = s0; }
    if (++count < DTMF_N) continue;
    float amp[8];
    for (int k = 0; k < 8; k++) {
      const float pw = s1[k] * s1[k] + s2[k] * s2[k] - coef[k] * s1[k] * s2[k];
      amp[k] = 2.0f * sqrtf(pw < 0 ? 0 : pw) / DTMF_N;
      s1[k] = s2[k] = 0;
    }
    int r = 0, c = 4;
    for (int k = 1; k < 4; k++) if (amp[k] > amp[r]) r = k;
    for (int k = 5; k < 8; k++) if (amp[k] > amp[c]) c = k;
    bool ok = amp[r] > 120.0f && amp[c] > 120.0f;                                  // (çok kısık değil)
    ok = ok && amp[r] < 4.0f * amp[c] && amp[c] < 4.0f * amp[r];                     // iki ton arası en çok 12 dB
    for (int k = 0; k < 4 && ok; k++) if (k != r && amp[k] > 0.5f * amp[r]) ok = false;   // grubunda tek baskın ton
    for (int k = 4; k < 8 && ok; k++) if (k != c && amp[k] > 0.5f * amp[c]) ok = false;
    ok = ok && (amp[r] * amp[r] + amp[c] * amp[c]) * 0.5f > 0.5f * (energy / DTMF_N);  // iki ton sesin en az yarısı
    const char key = ok ? DTMF_KEYS[r][c - 4] : 0;
    dtmfLevel = (uint16_t)(amp[r] > 65000.0f ? 65000 : (int)amp[r]);
    if (key != 0 && key == last) {
      if (++same >= 2 && sent != key) { dtmfRing[dtmfHead & 31] = key; dtmfHead = dtmfHead + 1; sent = key; }
    } else {
      same = key != 0 ? 1 : 0;
      if (key == 0) sent = 0;                           // (sessizlik: aynı tuş yeniden basılabilir)
    }
    last = key;
    energy = 0;
    count = 0;
  }
}

// ---- SSTV: ses tarafı (HAM TOOLS > SSTV sayfası açıkken mikrofon buraya gelir) ----
// 16 kHz örnek 1700 Hz'lik bir taşıyıcıyla karıştırılır (SSTV'nin 1100-2300 Hz aralığının ortası), 31 katsayılı
// alçak geçiren süzgeçten (750 Hz) geçer ve iki
// örnek arasındaki faz farkından o anki frekans bulunur. Her örneğin frekansı (Hz; ses yoksa 0) PSRAM'deki
// halkaya yazılır; çözme ana döngüde yapılır (sstvService).
const int      SSTV_RING_BITS = 17, SSTV_RING = 1 << SSTV_RING_BITS;      // 131072 örnek: ~8 saniye
const int      SSTV_FIR = 31;
static uint16_t*         sstvFreq = nullptr;             // PSRAM
static volatile uint32_t sstvHead = 0;
static volatile bool     sstvOn = false;
static volatile uint16_t sstvLevel = 0;                 // son 20 ms'nin genliği (gösterge)
static volatile uint16_t sstvNowHz = 0;                 // son 20 ms'nin ortalama frekansı (gösterge)

static void sstvProcess(const int16_t* s, int n) {
  static float h[SSTV_FIR], bi[SSTV_FIR], bq[SSTV_FIR], ct[160], st[160], dc = 0, pi_ = 0, pq_ = 0;
  static int bp = 0, ph = 0;
  static bool init = false;
  if (!init) {
    init = true;
    float sum = 0;
    for (int k = 0; k < SSTV_FIR; k++) {                  // pencereli sinc, kesim 750 Hz
      const float m = k - (SSTV_FIR - 1) / 2.0f, w = 0.54f - 0.46f * cosf(2.0f * (float)M_PI * k / (SSTV_FIR - 1));
      const float fc = 750.0f / 16000.0f;
      h[k] = (m == 0 ? 2.0f * fc : sinf(2.0f * (float)M_PI * fc * m) / ((float)M_PI * m)) * w;
      sum += h[k];
    }
    for (int k = 0; k < SSTV_FIR; k++) h[k] /= sum;
    for (int k = 0; k < 160; k++) { ct[k] = cosf(2.0f * (float)M_PI * 17.0f * k / 160.0f); st[k] = sinf(2.0f * (float)M_PI * 17.0f * k / 160.0f); }   // 1700 Hz = 17/160 * 16000 (1100-2300 Hz ortası)
  }
  if (sstvDspReset) {
    sstvDspReset = false;
    memset(bi, 0, sizeof(bi));
    memset(bq, 0, sizeof(bq));
    dc = pi_ = pq_ = 0.0f;
    bp = ph = 0;
    sstvLevel = 0;
    sstvNowHz = 0;
  }
  if (sstvFreq == nullptr) return;
  float lvl = 0, fsum = 0;
  int fcnt = 0;
  for (int i = 0; i < n; i++) {
    dc += ((float)s[i] - dc) * (1.0f / 256.0f);
    const float x = (float)s[i] - dc;
    bi[bp] = x * ct[ph];
    bq[bp] = -x * st[ph];
    if (++ph >= 160) ph = 0;
    float I = 0, Q = 0;
    int j = bp;
    for (int k = 0; k < SSTV_FIR; k++) { I += h[k] * bi[j]; Q += h[k] * bq[j]; if (--j < 0) j = SSTV_FIR - 1; }
    if (++bp >= SSTV_FIR) bp = 0;
    const float amp = 2.0f * sqrtf(I * I + Q * Q);        // tonun genliği (örnek birimi)
    const float re = I * pi_ + Q * pq_, im = Q * pi_ - I * pq_;
    pi_ = I; pq_ = Q;
    uint16_t f = 0;
    if (amp > 40.0f) {
      float hz = 1700.0f + atan2f(im, re) * (16000.0f / (2.0f * (float)M_PI));
      hz = hz < 900.0f ? 900.0f : hz > 2600.0f ? 2600.0f : hz;
      f = (uint16_t)hz;
      fsum += hz;
      fcnt++;
    }
    if (amp > lvl) lvl = amp;
    sstvFreq[sstvHead & (SSTV_RING - 1)] = f;
    sstvHead = sstvHead + 1;
  }
  sstvLevel = (uint16_t)(lvl > 60000.0f ? 60000 : lvl);
  sstvNowHz = fcnt > n / 2 ? (uint16_t)(fsum / fcnt) : 0;
}

// Örnekleri 4 ms'lik bölümlere ayırır; her bölüm için 9 frekansta (450-1650 Hz) Goertzel, en güçlüsü ve SNR alınır
static void micProcess(const int16_t* s, int n) {
  if (sstvOn) { sstvProcess(s, n); return; }
  if (dtmfOn) { dtmfProcess(s, n); return; }
  if (afskOn) { afskProcess(s, n); return; }
  static const float COEF[MIC_FREQS] = {1.9689f, 1.9447f, 1.9139f, 1.8764f, 1.8324f, 1.7820f, 1.7255f, 1.6629f, 1.5946f};      // 2 cos(2 pi f / 16000): 450 ... 1650 Hz, 150 Hz arayla
  static float s1[MIC_FREQS], s2[MIC_FREQS], energy = 0, dc = 0;
  static int count = 0;
  static uint32_t pitchHoldMs = 0;
  if (micDspReset) {
    micDspReset = false;
    for (int k = 0; k < MIC_FREQS; k++) { s1[k] = s2[k] = 0.0f; cwPitchBars[k] = 0; }
    energy = 0.0f; dc = 0.0f;
    count = 0;
    pitchHoldMs = 0;
    cwPitchHz = 0;
    cwPitchBin = 0;
    cwSnrDb = 0;
  }
  for (int i = 0; i < n; i++) {
    dc += ((float)s[i] - dc) * (1.0f / 256.0f);
    const float x = (float)s[i] - dc;
    energy += x * x;
    for (int k = 0; k < MIC_FREQS; k++) { const float s0 = x + COEF[k] * s1[k] - s2[k]; s2[k] = s1[k]; s1[k] = s0; }
    if (++count < MIC_BLOCK) continue;
    float best = 0.0f;
    int bestIdx = 0;
    for (int k = 0; k < MIC_FREQS; k++) {
      const float pw = s1[k] * s1[k] + s2[k] * s2[k] - COEF[k] * s1[k] * s2[k];
      const float binAmp = 2.0f * sqrtf(pw < 0.0f ? 0.0f : pw) / MIC_BLOCK;
      const uint16_t cur = (uint16_t)(binAmp > 32767.0f ? 32767 : (int)binAmp);
      cwPitchBars[k] = (uint16_t)(((uint32_t)cwPitchBars[k] * 3u + (uint32_t)cur) / 4u);
      if (pw > best) { best = pw; bestIdx = k; }
      s1[k] = s2[k] = 0.0f;
    }
    const float amp = 2.0f * sqrtf(best < 0.0f ? 0.0f : best) / MIC_BLOCK;           // tonun genliği (örnek birimi)
    const float totPwr = energy / MIC_BLOCK;
    const float tonePwr = amp * amp * 0.5f;
    const bool pure = energy > 1.0f && tonePwr > 0.30f * totPwr;                    // sesin en az %30'u o ton
    const uint32_t nowMs = millis();
    if (amp > 120.0f && pure) {
      cwPitchBin = (uint8_t)bestIdx;
      cwPitchHz = MIC_BIN_HZ[bestIdx];
      pitchHoldMs = nowMs;
      float noisePwr = totPwr - tonePwr;
      if (noisePwr < 1.0f) noisePwr = 1.0f;
      const float ratio = tonePwr / noisePwr;
      int snr = ratio > 1.0f ? (int)lroundf(10.0f * log10f(ratio)) : 0;
      if (snr < 0) snr = 0; else if (snr > 40) snr = 40;
      cwSnrDb = (int8_t)snr;
    } else if (pitchHoldMs != 0 && (uint32_t)(nowMs - pitchHoldMs) > 1200) {
      cwPitchHz = 0;
      cwSnrDb = 0;
      pitchHoldMs = 0;
    }
    micRing[micHead & (MIC_RING - 1)] = (uint16_t)((amp > 32767.0f ? 32767 : (int)amp) | (pure ? 0x8000 : 0));
    micHead = micHead + 1;
    energy = 0.0f;
    count = 0;
  }
}

// I2S girişinden gelen örnekler. Bu kartta ES7210 iki kanalı sırayla verir (32 kHz); K2: akış boşluklarında
// (>250 ms), açılış/kapanışta ve TX sırasında ölçüm penceresi sıfırlanır, böylece <1 s ziyaretler veya TX
// patlamaları asla micStride = 1 olarak kalıcı kilitlenmez.
static volatile uint8_t micStride = 0;                  // 0: ölçülüyor, 1: tek kanal, 2: iki kanal sırayla
static uint32_t micRate = 0;

static void micStart() {
  micCalibReset = true;
  micDspReset = true;
  dtmfDspReset = true;
  sstvDspReset = true;
  micOn = true;
}

static void micStop() {
  if (!micOn) return;
  micOn = false;
  micCalibReset = true;
}

static void micFeed(const int16_t* in, int n) {
  static uint32_t t0 = 0, cnt = 0, lastMs = 0;
  static int16_t one[320];
  const uint32_t now = millis();
  if (micCalibReset || (lastMs != 0 && (uint32_t)(now - lastMs) > 250)) {
    micCalibReset = false;
    t0 = 0;
    cnt = 0;
  }
  lastMs = now ? now : 1;
  if (micStride == 0) {
    // TX etkinken kalibrasyon yapılmaz (TX beklemesi örnek hızını düşürmesin)
    if (audioRingHasData() || sstvTxOn || sstvTxCountMs) { t0 = 0; cnt = 0; return; }
    if (t0 == 0) { t0 = now ? now : 1; cnt = 0; return; }              // (ilk parça birikmiş eski ses olabilir)
    cnt += (uint32_t)n;
    const uint32_t dt = now - t0;
    if (dt < 1000) return;
    if (dt > 1500) { t0 = 0; cnt = 0; return; }                        // kesintili pencere: temiz baştan ölç
    const uint32_t rate = cnt * 1000UL / dt;
    if (rate >= 24000 && rate <= 40000) { micRate = rate; micStride = 2; }
    else if (rate >= 13000 && rate <= 19000) { micRate = rate; micStride = 1; }
    t0 = 0;
    cnt = 0;
    return;
  }
  // DTMF tuş tonu çalınırken akustik geri beslemeyi engelle
  if (dtmfOn && dtmfMuteUntil != 0) {
    if ((int32_t)(now - dtmfMuteUntil) < 0) { dtmfDspReset = true; return; }
    dtmfMuteUntil = 0;
  }
  if (micStride == 1) { micProcess(in, n); return; }
  int i = 0;
  while (i < n) {
    int m = 0;
    for (; i < n && m < 320; i += 2) one[m++] = in[i];
    if (m > 0) micProcess(one, m);
  }
}

static bool audioStart(bool setDmrVol = true);

// Mikrofonu ilk kullanımda kurar. Başarısızsa micStatus nedenini söyler.
static bool micInit() {
  if (micTried) return micReady;
  micTried = true;
  if (!audioStart(false) || audioRx == nullptr) { snprintf(micStatus, sizeof(micStatus), "NO SOUND INPUT (I2S)"); return false; }
  micAddr = i2cProbe(0x41) ? 0x41 : i2cProbe(0x40) ? 0x40 : 0;
  if (micAddr == 0) { snprintf(micStatus, sizeof(micStatus), "MICROPHONE CHIP NOT FOUND"); return false; }
  micWrite(0x00, 0xFF);                                 // sıfırla
  micWrite(0x00, 0x32);
  micWrite(0x09, 0x30);                                 // açılış süreleri
  micWrite(0x0A, 0x30);
  micWrite(0x23, 0x2A);                                 // yüksek geçiren süzgeçler
  micWrite(0x22, 0x0A);
  micWrite(0x21, 0x2A);
  micWrite(0x20, 0x0A);
  micWrite(0x11, 0x60);                                 // I2S, 16 bit
  micWrite(0x12, 0x00);                                 // TDM kapalı: ADC1 sol, ADC2 sağ kanal
  micWrite(0x40, 0xC3);                                 // analog besleme
  micWrite(0x41, 0x70);                                 // mikrofon ön gerilimi 2,87 V
  micWrite(0x42, 0x70);
  for (uint8_t reg = 0x43; reg <= 0x46; reg++) micWrite(reg, (uint8_t)(MIC_GAIN_REG[micGainIdx] | 0x10));
  for (uint8_t reg = 0x47; reg <= 0x4A; reg++) micWrite(reg, 0x08);
  micWrite(0x07, 0x20);                                 // 16 kHz, MCLK 4,096 MHz: OSR, bölücü + çiftleyici + DLL, LRCK
  micWrite(0x02, 0xC1);
  micWrite(0x04, 0x01);
  micWrite(0x05, 0x00);
  micWrite(0x06, 0x04);
  micWrite(0x4B, 0x0F);                                 // mikrofon, ADC ve yükselteç beslemeleri
  micWrite(0x4C, 0x0F);
  micWrite(0x00, 0x71);                                 // çalıştır
  micWrite(0x00, 0x41);
  if (i2s_channel_enable(audioRx) != ESP_OK) { snprintf(micStatus, sizeof(micStatus), "SOUND INPUT ERROR (I2S)"); return false; }
  micReady = true;
  snprintf(micStatus, sizeof(micStatus), "microphone ready");
  Serial.printf("Mikrofon: ES7210 (0x%02X) kuruldu, kazanc %d dB\n", micAddr, (int)MIC_GAIN_DB[micGainIdx]);
  return true;
}

static void audioTask(void*) {
  static int16_t in[640];                               // 20 ms @ 2-ch 32 kHz (K2: eşzamanlı TX/RX kayıpsız)
  for (;;) {
    bool busy = audioTaskStep();
    if (micOn && audioRx != nullptr) {                  // (2-ch 32 kHz için 640 örnek = 20 ms)
      const size_t want = (micStride == 1 ? 320u : 640u) * sizeof(int16_t);
      size_t got = 0;
      i2s_channel_read(audioRx, in, want, &got, pdMS_TO_TICKS(60));
      if (got >= 2) { micFeed(in, (int)(got / 2)); busy = true; }
    }
    if (!busy) vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// Ses yolunu ve çalma görevini hazırlar
static bool audioStart(bool setDmrVol) {
  if (!audioInit()) return false;
  if (audioRing == nullptr) {
    audioRing = (int16_t*)ps_malloc(AUDIO_RING * sizeof(int16_t));
    if (audioRing == nullptr) {
      snprintf(audioStatus, sizeof(audioStatus), "NO MEMORY FOR SOUND");
      return false;
    }
    xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 2, &audioTaskHandle, 0);
  }
  audioSetPa(true);
  if (setDmrVol && !sstvTxOn && !sstvTxCountMs) es8311Write(0x32, DMR_VOL[dmrVolIdx]);
  return true;
}

// Kısa bir uyarı sesi (dinleme açılınca hoparlörün çalıştığı duyulsun)
static void audioBeep(int hz, int ms) {
  if (sstvTxOn || sstvTxCountMs) return;                // K1: SSTV TX / geri sayımda ses karıştırılmaz
  if (audioReady) audioSetPa(true);
  int16_t chunk[160];
  const int total = AUDIO_RATE * ms / 1000;
  for (int done = 0; done < total; done += 160) {
    for (int i = 0; i < 160; i++) {
      const int k = done + i;
      float env = 1.0f;
      if (k < 240)              env = k / 240.0f;
      else if (k > total - 240) env = (total - k) / 240.0f;
      chunk[i] = (int16_t)(sinf(2.0f * (float)M_PI * hz * k / AUDIO_RATE) * 6000.0f * (env < 0 ? 0 : env));
    }
    audioPush(chunk, 160);
  }
}

// 8 kHz, 16 bit (küçük sonlu) ses örneklerini 11-tık yarı-bant FIR ile 16 kHz'e çıkarıp kuyruğa yazar
static portMUX_TYPE pcm8kMux = portMUX_INITIALIZER_UNLOCKED;
static FirUpsample2x audioFir;

static void audioFirReset() {
  taskENTER_CRITICAL(&pcm8kMux);
  audioFir.reset();
  taskEXIT_CRITICAL(&pcm8kMux);
}

static void audioPushPcm8k(const uint8_t* data, int bytes) {
  if (data == nullptr || bytes < 2) return;
  int16_t out[240];
  int i = 0;
  while (i + 1 < bytes) {
    int m = 0;
    taskENTER_CRITICAL(&pcm8kMux);
    while (i + 1 < bytes && m + 2 <= 240) {
      const int16_t v = (int16_t)((uint16_t)data[i] | ((uint16_t)data[i + 1] << 8));
      audioFir.processSample(v, out[m], out[m + 1]);
      m += 2;
      i += 2;
    }
    taskEXIT_CRITICAL(&pcm8kMux);
    if (m > 0) audioPush(out, m);
  }
}

// 12 sn @ 8 kHz PSRAM DMR konuşma tekrar tamponu (src/audio_dsp.h)
static DmrReplayBuf       dmrReplay;
static SemaphoreHandle_t  dmrReplayMutex = nullptr;

static bool dmrReplayTake(uint32_t ms) {
  if (dmrReplayMutex == nullptr) dmrReplayMutex = xSemaphoreCreateMutex();
  if (dmrReplayMutex == nullptr) return false;
  return xSemaphoreTake(dmrReplayMutex, pdMS_TO_TICKS(ms)) == pdTRUE;
}
static void dmrReplayGive() {
  if (dmrReplayMutex != nullptr) xSemaphoreGive(dmrReplayMutex);
}
static int16_t dmrReplayStage[320];                     // 40 ms iç RAM tamponu (PSRAM yazımını azaltır)
static size_t  dmrReplayStageN = 0;

static void dmrReplayFlushLocked() {
  if (dmrReplayStageN == 0) return;
  if (!dmrReplay.isPlaying()) dmrReplay.pushSamples(dmrReplayStage, dmrReplayStageN);
  dmrReplayStageN = 0;
}
static void dmrReplayBeginCall(const char* cs, uint32_t tg) {
  if (!dmrReplayTake(20)) return;
  dmrReplayStageN = 0;
  if (dmrReplay.alloc()) dmrReplay.beginCall(cs, tg);
  dmrReplayGive();
}
static void dmrReplayUpdateCallsign(const char* cs, uint32_t tg) {
  if (!cs || !cs[0] || !dmrReplayTake(10)) return;
  if (dmrReplay.tg == tg) {
    snprintf(dmrReplay.callsign, sizeof(dmrReplay.callsign), "%.15s", cs);
  }
  dmrReplayGive();
}
static void dmrReplayPushSamples(const int16_t* pcm, size_t n) {
  if (!pcm || n == 0 || !dmrReplayTake(5)) return;
  if (!dmrReplay.isPlaying()) {
    while (n > 0) {
      const size_t space = (sizeof(dmrReplayStage) / sizeof(dmrReplayStage[0])) - dmrReplayStageN;
      const size_t take = n < space ? n : space;
      memcpy(dmrReplayStage + dmrReplayStageN, pcm, take * sizeof(int16_t));
      dmrReplayStageN += take;
      pcm += take;
      n -= take;
      if (dmrReplayStageN >= sizeof(dmrReplayStage) / sizeof(dmrReplayStage[0])) dmrReplayFlushLocked();
    }
  }
  dmrReplayGive();
}
static void dmrReplayStop() {
  if (!dmrReplayTake(20)) return;
  dmrReplayFlushLocked();
  dmrReplay.stopPlayback();
  dmrReplayGive();
  audioFirReset();
}

// ---------- DMR: konuşma tablosu ----------
struct DmrCall {
  char     session[14];     // oturum kimliğinin başı: aynı konuşmanın kayıtlarını eşler
  uint32_t srcId, tg;       // konuşanın DMR numarası ve konuşma grubu
  uint32_t start, stop;     // başlangıç / bitiş (epoch); stop 0: sürüyor ya da bilinmiyor
  char     call[10], name[14], tgName[20];
  uint32_t updatedMs;       // bu konuşmayla ilgili son kaydın geldiği an
  bool     active;
};
const int MAX_DMR_CALLS = 35;                           // beş sayfa
static DmrCall* dmrCalls = nullptr;                // yeniden eskiye
static int      dmrCallCount = 0;
static int      dmrPage = 0;                            // listede gösterilen sayfa (0: en yeniler)
static bool     dmrDirty = false;
static uint32_t dmrEvents = 0, dmrLastRxMs = 0, dmrNextTryMs = 0;
static bool     dmrJoined = false;                      // Socket.IO bağlantısı onaylandı
static bool     dmrFirstEvent = false;                  // bu bağlantıda ilk kayıt bekleniyor
static int      dmrEditIdx = 0;                         // klavyeyle düzenlenen grup satırı
static bool     dmrListen = false;                      // LISTEN açık: ses bağlantısı kullanılır
static char     dmrNote[36] = "";                       // ekranda gösterilecek uyarı (ör. sunucu reddetti)

// ---------- Sesler (HOME > SETTINGS > SOUND) ----------
// Ses düzeyi DMR dinlemesinden ayrıdır (o kendi sayfasındaki -/+ ile ayarlanır). Sessiz saatlerde mesaj
// sesleri ve dokunma sesi çalmaz; kurulu uydu uyarısı çalar; acil durum alarmı kendi ayarına bakar.
enum { NSET_VOL = 0, NSET_APRS, NSET_MESH, NSET_SAT, NSET_EMG, NSET_CLICK, NSET_QUIET, NSET_ROWS };
static const uint8_t QH_FROM[4] = {0, 22, 23, 0}, QH_TO[4] = {0, 7, 7, 8};
static const char* const QH_NAME[4] = {"OFF", "22:00 - 07:00", "23:00 - 07:00", "00:00 - 08:00"};
static const char* const SND_TONE_NAME[4] = {"OFF", "DOUBLE", "SINGLE", "TRIPLE"};

static bool sndQuietAt(int hour) {
  if (sndQuiet == 0) return false;
  const int from = QH_FROM[sndQuiet], to = QH_TO[sndQuiet];
  return from < to ? (hour >= from && hour < to) : (hour >= from || hour < to);
}

// Şu an sessiz saat mi? Saat henüz alınmadıysa (internet yok) sessiz saat uygulanmaz.
static bool sndQuietNow() {
  if (sndQuiet == 0) return false;
  const time_t t = time(nullptr);
  struct tm tmv;
  if (t < 1700000000 || !localtime_r(&t, &tmv)) return false;
  return sndQuietAt(tmv.tm_hour);
}

// Ana döngüden (Çekirdek 1): ses boşta >2 s kaldığında, uykuda, sessizde veya sessiz saatlerde
// NS4150 yükselteci ve ES8311 DAC'ı kapatarak dip gürültüsünü ve güç tüketimini önler.
static void audioService(uint32_t now) {
  if (!audioReady) return;
  const bool dmrActive  = (dmrListen || dmrReplay.isPlaying()) && appMode == MODE_DMR && screen != SCR_SLEEP;
  const bool sstvActive = sstvTxOn || (sstvTxCountMs != 0);
  const bool playing    = audioRingHasData();
  if (dmrActive || sstvActive || playing) {
    audioActiveMs = now;
    if (!audioPaOn) audioSetPa(true);
    return;
  }
  const bool forceOff = (screen == SCR_SLEEP) || (sndVol == 0) || (sndQuietNow() && !emgActive && !acEmgActive);
  if (audioPaOn && (forceOff || (int32_t)(now - audioActiveMs) > 2000)) {
    audioSetPa(false);
  }
}

// Uyarı sesi çalmadan önce: ses yolunu açar, ses düzeyini yazar. Sessizdeyse false döner.
static bool sndBegin() {
  if (sndVol == 0 || sstvTxOn || sstvTxCountMs) return false;
  const bool dmrBusy = (dmrListen || dmrReplay.isPlaying()) && appMode == MODE_DMR && screen != SCR_SLEEP;      // konuşma sesi sürüyor: düzeyine dokunma
  if (!audioStart(dmrBusy)) return false;
  if (!dmrBusy) es8311Write(0x32, DMR_VOL[sndVol - 1]);
  return true;
}

// Radar verisi her yenilendiğinde: acil durum kodu yayınlayan uçak için alarm (aynı uçak 30 dakikada bir).
// Ayar APRS acil durum alarmıyla ortaktır (SETTINGS > SOUND > EMERGENCY ALARM).
static void acEmgCheck() {
  static char     doneHex[8][8];
  static uint32_t doneMs[8] = {0};
  if (!emgAlarmOn) return;
  const uint32_t now = millis();
  for (int i = 0; i < planeCount; i++) {
    const AircraftPoint& p = planes[i];
    if (p.coasting || !squawkEmergency(p.squawk, p.emergency) || !p.hex[0]) continue;
    int slot = -1, oldest = 0;
    bool recent = false;
    for (int k = 0; k < 8; k++) {
      if (strcmp(doneHex[k], p.hex) == 0) { slot = k; recent = doneMs[k] != 0 && now - doneMs[k] < 1800000UL; }
      if (doneMs[k] < doneMs[oldest]) oldest = k;
    }
    if (recent) continue;
    if (slot < 0) slot = oldest;
    snprintf(doneHex[slot], sizeof(doneHex[slot]), "%s", p.hex);
    doneMs[slot] = now ? now : 1;
    snprintf(acEmgHex, sizeof(acEmgHex), "%s", p.hex);
    snprintf(acEmgText, sizeof(acEmgText), "%.4s %.8s", p.squawk[0] ? p.squawk : "SOS", p.flight[0] ? p.flight : p.hex);
    acEmgActive = true;
    acEmgStartMs = now ? now : 1;
    Serial.printf("RADAR ACIL DURUM: %s (squawk %s, emergency \"%s\", %.0f km)\n", p.flight[0] ? p.flight : p.hex, p.squawk, p.emergency, p.distanceKm);
    screenWake();
    if (!emgInQuiet && sndQuietNow()) Serial.println("RADAR ACIL DURUM: sessiz saat, ses yok");
    else if (sndBegin()) { for (int k = 0; k < 3; k++) { audioBeep(1500, 150); audioBeep(0, 80); } audioBeep(1000, 300); }     // (toplam 1 s: ses halkasına sığar)
    return;                                             // (bir kerede bir uçak)
  }
}

// Alarm, uçağın ayrıntı sayfası açılınca, uçak listeden çıkınca, acil durum kodunu kaldırınca ya da 10 dk sonra susar
static void acEmgService(uint32_t now) {
  if (!acEmgActive) return;
  bool stillEmg = false;
  for (int i = 0; i < planeCount; i++) {
    if (strcmp(planes[i].hex, acEmgHex) == 0 && squawkEmergency(planes[i].squawk, planes[i].emergency)) {
      stillEmg = true;
      break;
    }
  }
  const bool seen = screen == SCR_DETAIL && strcmp(selPlane.hex, acEmgHex) == 0;
  if (now - acEmgStartMs < 600000UL && stillEmg && !seen) return;
  acEmgActive = false;
}

static void sndTone(int tone) {
  if (tone == 1)      { audioBeep(1319, 90); audioBeep(1760, 130); }
  else if (tone == 2) { audioBeep(988, 260); }
  else if (tone == 3) { audioBeep(1047, 80); audioBeep(1319, 80); audioBeep(1568, 110); }
}

// Yeni mesaj sesi (badgeService'ten)
static void sndMessage(bool mesh) {
  const int tone = mesh ? sndMesh : sndAprs;
  if (tone == 0 || sndVol == 0 || sndQuietNow()) return;
  Serial.printf("Mesaj uyarisi: yeni mesaj, sesli uyari (%s, ton %d)\n", mesh ? "MESH" : "APRS", tone);
  if (sndBegin()) sndTone(tone);
}

// Dokunma sesi: 10 ms'lik kısa bir tık
static void sndKeyClick() {
  if (!sndClick || sndVol == 0 || sstvTxOn || sstvTxCountMs || (dmrListen && appMode == MODE_DMR) || screen == SCR_HAM_CWRX || sndQuietNow()) return;
  if (!sndBegin()) return;
  int16_t chunk[160];
  for (int i = 0; i < 160; i++) {
    const float env = i < 8 ? i / 8.0f : (160 - i) / 152.0f;
    chunk[i] = (int16_t)(sinf(2.0f * (float)M_PI * 2000.0f * i / AUDIO_RATE) * 5000.0f * env * env);
  }
  audioPush(chunk, 160);
}

static void sndSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("svol", sndVol);
  prefs.putUChar("sapr", sndAprs);
  prefs.putUChar("smsh", sndMesh);
  prefs.putUChar("ssat", sndSat ? 1 : 0);
  prefs.putUChar("sclk", sndClick ? 1 : 0);
  prefs.putUChar("sqh", sndQuiet);
  prefs.putUChar("emg", !emgAlarmOn ? 0 : emgInQuiet ? 2 : 1);
  prefs.end();
}

static void drawSoundRow(int row) {
  char v[20];
  switch (row) {
    case NSET_VOL:
      if (sndVol == 0) snprintf(v, sizeof(v), "MUTED"); else snprintf(v, sizeof(v), "%d / 6", (int)sndVol);
      drawValueRow(row, "VOLUME", v);
      break;
    case NSET_APRS:  drawValueRow(row, "APRS MESSAGE", SND_TONE_NAME[sndAprs]);  break;
    case NSET_MESH:  drawValueRow(row, "MESH MESSAGE", SND_TONE_NAME[sndMesh]);  break;
    case NSET_SAT:   drawValueRow(row, "SATELLITE ALARM", sndSat ? "ON" : "OFF"); break;
    case NSET_EMG:   drawValueRow(row, "EMERGENCY ALARM", !emgAlarmOn ? "OFF" : emgInQuiet ? "ON + QUIET HRS" : "ON"); break;
    case NSET_CLICK: drawValueRow(row, "KEY CLICK", sndClick ? "ON" : "OFF");    break;
    default:         drawValueRow(row, "QUIET HOURS", QH_NAME[sndQuiet]);        break;
  }
}

static void drawSound() {
  uiTitle("SOUND");
  for (int i = 0; i < NSET_ROWS; i++) drawSoundRow(i);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

// Satıra dokunma: değeri değiştirir ve yeni sesi bir kez çalar (sessiz saatte de: kullanıcı kendisi istedi)
static void soundTap(int row) {
  switch (row) {
    case NSET_VOL:
      sndVol = (uint8_t)((sndVol + 1) % 7);
      if (sndBegin()) audioBeep(1319, 120);
      break;
    case NSET_APRS:  sndAprs = (uint8_t)((sndAprs + 1) % 4); if (sndAprs && sndBegin()) sndTone(sndAprs); break;
    case NSET_MESH:  sndMesh = (uint8_t)((sndMesh + 1) % 4); if (sndMesh && sndBegin()) sndTone(sndMesh); break;
    case NSET_SAT:   sndSat = !sndSat; if (sndSat && sndBegin()) audioBeep(1175, 120); break;
    case NSET_EMG:
      if (!emgAlarmOn)      { emgAlarmOn = true; emgInQuiet = false; }
      else if (!emgInQuiet) { emgInQuiet = true; }
      else                  { emgAlarmOn = false; emgInQuiet = false; emgActive = false; acEmgActive = false; }
      break;
    case NSET_CLICK: sndClick = !sndClick; break;
    default:         sndQuiet = (uint8_t)((sndQuiet + 1) % 4); break;
  }
  sndSave();
  drawSoundRow(row);
}
static bool     dmrButtonsDirty = false;
// Bu konuşma grubu izleniyor mu: 286 ile başlayanlar (Türkiye) ya da listedekiler
static bool dmrWanted(uint32_t tg) {
  if (tg == 0) return false;
  for (int i = 0; i < DMR_TG_SLOTS; i++) {
    if (dmrTg[i] == tg) return true;
  }
  if (!dmrTurkey) return false;
  while (tg >= 1000) tg /= 10;
  return tg == 286;
}

// İstemciden sunucuya giden WebSocket çerçevesi (kural gereği maskelenir; 125 bayta kadar)
static void dmrSendFrame(uint8_t opcode, const char* data, size_t n) {
  uint8_t f[6 + 125];
  if (n > 125) n = 125;
  const uint32_t m = micros() * 2654435761u;
  f[0] = (uint8_t)(0x80 | opcode);
  f[1] = (uint8_t)(0x80 | n);
  for (int i = 0; i < 4; i++) f[2 + i] = (uint8_t)(m >> (8 * i));
  for (size_t i = 0; i < n; i++) f[6 + i] = (uint8_t)data[i] ^ f[2 + (i & 3)];
  dmrClient.write(f, 6 + n);
}

// Bir "mqtt" olayını işler. Gelen yazı: ["mqtt",{"topic":"LH","payload":"{\"LinkName\":...}"}]
// Kayıtların çoğu izlenmeyen gruplara aittir; o yüzden önce yalnızca grup
// numarasına bakılır, ayrıntılı çözümleme ancak eşleşenler için yapılır.
static void dmrHandleEvent(char* text, uint32_t now) {
  dmrEvents++;
  const char* d = strstr(text, "DestinationID");
  if (!d) return;
  d += 13;
  while (*d && (*d < '0' || *d > '9') && *d != ',') d++;
  const uint32_t tg = (uint32_t)strtoul(d, nullptr, 10);
  if (!dmrWanted(tg)) return;

  // "payload" iç içe yazılmış bir JSON'dur: kaçış işaretlerini güvenli biçimde çöz
  char* p = strstr(text, "\"payload\":\"");
  if (!p) return;
  p += 11;
  char* w = p;
  for (const char* r = p; *r && *r != '"'; r++) {
    if (*r == '\\' && r[1]) {
      if (r[1] == 'u' && isxdigit((unsigned char)r[2]) && isxdigit((unsigned char)r[3]) &&
          isxdigit((unsigned char)r[4]) && isxdigit((unsigned char)r[5])) {      // \uXXXX -> UTF-8
        char hex[5] = {r[2], r[3], r[4], r[5], 0};
        const uint32_t cp = (uint32_t)strtoul(hex, nullptr, 16);
        // İç JSON yapısını bozabilecek '"' (0x22), '\\' (0x5C) ve kontrol karakterlerini kaçışlı bırak
        if (cp == '"' || cp == '\\' || cp < 0x20) {
          for (int q = 0; q < 6; q++) *w++ = r[q];
        } else if (cp < 0x80)  { *w++ = (char)cp; }
        else if (cp < 0x800)   { *w++ = (char)(0xC0 | (cp >> 6)); *w++ = (char)(0x80 | (cp & 0x3F)); }
        else                   { *w++ = (char)(0xE0 | (cp >> 12)); *w++ = (char)(0x80 | ((cp >> 6) & 0x3F)); *w++ = (char)(0x80 | (cp & 0x3F)); }
        r += 5;
        continue;
      }
      r++;
      if (*r == 'n')      *w++ = '\n';
      else if (*r == 'r') *w++ = '\r';
      else if (*r == 't') *w++ = '\t';
      else if (*r == 'b') *w++ = '\b';
      else if (*r == 'f') *w++ = '\f';
      else                *w++ = *r;                     // \" -> ", \\ -> \, \/ -> /
      continue;
    }
    *w++ = *r;
  }
  *w = '\0';

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(4096);
#endif
  if (deserializeJson(doc, (const char*)p)) return;
  bool group = false, voice = false;                    // yalnızca grup sesli konuşmaları
  for (JsonVariant v : doc["CallTypes"].as<JsonArray>()) {
    const char* t = v | "";
    if (strcmp(t, "Group") == 0) group = true;
    if (strcmp(t, "Voice") == 0) voice = true;
  }
  if (!group || !voice) return;

  const char* session = doc["SessionID"] | "";
  const char* event = doc["Event"] | "";
  int i = -1;
  for (int k = 0; k < dmrCallCount; k++) {
    if (session[0] && strncmp(dmrCalls[k].session, session, sizeof(dmrCalls[k].session) - 1) == 0) { i = k; break; }
  }
  if (i < 0) {                                          // yeni konuşma: en üste
    const int keep = dmrCallCount < MAX_DMR_CALLS ? dmrCallCount : MAX_DMR_CALLS - 1;
    memmove(&dmrCalls[1], &dmrCalls[0], keep * sizeof(DmrCall));
    dmrCallCount = keep + 1;
    i = 0;
    memset(&dmrCalls[0], 0, sizeof(DmrCall));
    snprintf(dmrCalls[0].session, sizeof(dmrCalls[0].session), "%.13s", session);
  }
  DmrCall& c = dmrCalls[i];
  char tmp[40];
  c.srcId = doc["SourceID"] | 0u;
  c.tg    = tg;
  c.start = doc["Start"] | 0u;
  c.stop  = doc["Stop"] | 0u;
  snprintf(c.call, sizeof(c.call), "%.9s", doc["SourceCall"] | "");
  asciiFold(tmp, sizeof(tmp), doc["SourceName"] | "");
  snprintf(c.name, sizeof(c.name), "%.13s", tmp);
  asciiFold(tmp, sizeof(tmp), doc["DestinationName"] | "");
  snprintf(c.tgName, sizeof(c.tgName), "%.19s", tmp);
  c.active = strcmp(event, "Session-Stop") != 0;
  c.updatedMs = now;
  dmrDirty = true;
}

// Sunucudan gelen bir yazı çerçevesi: Engine.IO paket türü ilk karakterdir
static void dmrHandleText(char* t, uint32_t now) {
  if (t[0] == '0') {                                    // açılış: Socket.IO'ya bağlanma isteği gönder
    Serial.printf("DMR acilis: %.70s\n", t);
    dmrSendFrame(1, "40", 2);
  } else if (t[0] == '2') {                             // sunucunun yoklaması: cevap ver
    dmrSendFrame(1, "3", 1);
  } else if (t[0] == '4' && t[1] == '0') {              // bağlantı onayı
    // Sunucu kayıtları kendiliğinden göndermez. BrandMeister'ın sayfası bu
    // noktada "everything" odasına katılır ve süren konuşmaları ister; aynısı yapılır.
    static const char JOIN[] = "42[\"join\",\"everything\"]";
    static const char CURRENT[] = "42[\"sendCurrentSessions\"]";
    dmrSendFrame(1, JOIN, sizeof(JOIN) - 1);
    dmrSendFrame(1, CURRENT, sizeof(CURRENT) - 1);
    dmrJoined = true;
    dmrFirstEvent = true;
    dmrDirty = true;
    Serial.println("DMR: akisa katilma istegi gonderildi");
  } else if (t[0] == '4' && t[1] == '2') {              // olay
    if (dmrFirstEvent) {                                // akışın gerçekten başladığının kaydı
      dmrFirstEvent = false;
      Serial.printf("DMR ilk kayit: %.80s\n", t);
    }
    dmrHandleEvent(t + 2, now);
  }
}

// ---------- DMR: sesli dinleme (BrandMeister Open Terminal, "Rewind" protokolü) ----------
// BrandMeister'ın kullanıcıların kendi cihazları için sunduğu yol: cihaz, sizin
// DMR numaranız ve SelfCare'deki hotspot şifrenizle ana sunucuya (UDP 54006) girer
// ve seçili grupları ister. Yalnızca dinler; ağa ses göndermez.
// Ses DMR'ın kendi kodeğiyle (AMBE+2) gelir: 27 baytlık paket = 3 x 72 bitlik çerçeve,
// DMR'ın havadaki (serpiştirilmiş) bit sırasıyla. Çerçeveler ayrı bir görevde
// src/ambe'deki çözücüyle 8 kHz sese çevrilip çalınır. (Protokoldeki çözülmüş ses
// isteme seçeneği de gönderilir; sunucu kabul ederse o ses doğrudan çalınır.)
// Protokolün ayrıntıları BrandMeister'ın kendi "callrec" programından ve açık
// kaynaklı pyspot_rx istemcisinden alındı.
const uint16_t OT_PORT = 54006;
enum { OT_OFF = 0, OT_RESOLVING, OT_LOGIN, OT_ONLINE };
static WiFiUDP   otUdp;
static IPAddress otAddr;
static int       otState = OT_OFF;
static uint32_t  otSeq = 0, otKeepMs = 0, otAckMs = 0, otLoginMs = 0, otTalkMs = 0, otFrames = 0, otSubSig = 0;
static int       otChallenges = 0;
static bool      otLinear = false, otAmbeSeen = false, otFirstFrame = true, otCallActive = false;

// ---- AMBE+2 çözme görevi ----
// Ana döngüyü bekletmemek için çözme ayrı görevde (çekirdek 0) yapılır; paketler bir sıradan gelir.
// Bir paket (60 ms ses) 60 ms'den kısa sürede çözülmelidir; süreler konuşma sonunda seri porta yazılır.
struct AmbeItem { uint8_t kind; uint8_t data[27]; };   // kind 0: ses paketi, 1: yeni konuşma (çözücü sıfırlanır), 2: kapan
static QueueHandle_t     ambeQueue = nullptr;
static TaskHandle_t      ambeTaskHandle = nullptr;
static volatile bool     ambeTaskDone = false;
static uint32_t          ambeStackFree = 0;              // görev yığınında hiç kullanılmamış en az bayt (ayar için)
static bool              ambeTried = false, ambeOk = false;
static portMUX_TYPE      ambeStatMux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t          ambeDecoded = 0, ambeDropped = 0, ambeErrs = 0, ambeUsSum = 0, ambeUsMax = 0, ambeUsLast = 0;      // (yalnızca istatistik)

static void ambeTask(void*) {
  AmbeItem it;
  int16_t pcm[160];
  for (;;) {
    if (xQueueReceive(ambeQueue, &it, portMAX_DELAY) != pdTRUE) continue;
    if (it.kind == 1) { dmrAmbeReset(); audioFirReset(); continue; }
    if (it.kind == 2) {                                 // dinleme bitti: iç belleği geri ver
      ambeStackFree = (uint32_t)uxTaskGetStackHighWaterMark(nullptr);
      dmrAmbeFree();
      ambeTaskDone = true;
      vTaskDelete(nullptr);
    }
    const uint32_t t0 = micros();
    uint32_t pktErrs = 0;
    for (int k = 0; k < 3; k++) {
      pktErrs += (uint32_t)dmrAmbeDecodeAir(it.data + 9 * k, pcm);
      dmrReplayPushSamples(pcm, 160);
      if (audioReady && audioRing) audioPushPcm8k((const uint8_t*)pcm, (int)sizeof(pcm));
    }
    const uint32_t us = micros() - t0;
    taskENTER_CRITICAL(&ambeStatMux);
    ambeErrs += pktErrs;
    ambeUsLast = us;
    ambeUsSum += us;
    if (us > ambeUsMax) ambeUsMax = us;
    ambeDecoded++;
    taskEXIT_CRITICAL(&ambeStatMux);
    // Her paketten sonra 1 ms bırak: çözme gerçek zamandan yavaş kalıp sıra hiç boşalmazsa bu görev
    // çekirdek 0'ı saniyelerce tutuyor, boştaki görev çalışamıyor ve gözcü (watchdog) kartı yeniden başlatıyordu.
    vTaskDelay(1);
  }
}

static uint32_t ambeFailMs = 0;

// Çözücüyü ilk dinlemede kurar (görev yığını 6 kB + AmbeParms iç bellek)
static bool ambeStart() {
  if (ambeOk) return true;
  const uint32_t now = millis();
  if (ambeTried && (int32_t)(now - ambeFailMs) < 5000) return false;
  ambeTried = true;
  ambeTaskDone = false;
  if (!bgLowMem && (bgAprs || bgMesh) && heap_caps_get_free_size(MALLOC_CAP_INTERNAL) < 48000) {
    bgLowMem = true;
    Serial.printf("Arka plan: ses cozucu icin ic bellek az (bos %u), DMR modunda APRS/MESH kapatiliyor\n",
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    // Soketleri HEMEN kapat ki ambeTask yığını için iç bellek açılsın
    if (aprsClient.connected()) aprsClient.stop();
    if (aprsState != APRS_OFF) aprsState = APRS_OFF;
  }
  if (!dmrAmbeInit()) {
    ambeFailMs = now ? now : 1;
    Serial.println("DMR ses: AMBE cozucu icin bellek yok");
    return false;
  }
  ambeQueue = xQueueCreate(24, sizeof(AmbeItem));      // 24 paket: yaklaşık 1,4 saniye
  if (ambeQueue == nullptr || xTaskCreatePinnedToCore(ambeTask, "ambe", 6144, nullptr, 1, &ambeTaskHandle, 0) != pdPASS) {
    if (ambeQueue != nullptr) { vQueueDelete(ambeQueue); ambeQueue = nullptr; }
    ambeTaskHandle = nullptr;
    dmrAmbeFree();                                      // kısmi kurulum sızıntısını önle
    ambeFailMs = now ? now : 1;
    Serial.printf("DMR ses: AMBE cozme gorevi baslatilamadi (bos %u, blok %u)\n",
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    return false;
  }
  ambeOk = true;
  ambeFailMs = 0;
  Serial.printf("DMR ses: AMBE+2 cozucu hazir (bos bellek %u)\n", (unsigned)ESP.getFreeHeap());
  return true;
}

// Dinleme bitince (DMR modundan çıkış, ekran uykusu, LISTEN kapalı): görev ve çözücü belleği bırakılır.
// Görev yığını (8 kB) ve FFT planı iç bellektedir; diğer sayfalardaki HTTPS bağlantıları bu belleği
// kullanabilsin (yoksa şifreleme tamponları PSRAM'e düşer ve ekran kayar). Sonraki dinlemede yeniden kurulur.
static void ambeStop() {
  if (!ambeTried) return;
  if (ambeOk && ambeQueue != nullptr) {
    AmbeItem it;
    it.kind = 2;
    xQueueReset(ambeQueue);                             // (bekleyen ses paketleri atılır)
    if (xQueueSend(ambeQueue, &it, pdMS_TO_TICKS(500)) == pdTRUE) {
      for (int k = 0; k < 100 && !ambeTaskDone; k++) delay(5);
    }
    if (!ambeTaskDone) { Serial.println("DMR ses: cozme gorevi kapanmadi, bellek tutuluyor"); return; }
    vQueueDelete(ambeQueue);
  } else if (ambeQueue != nullptr) {
    vQueueDelete(ambeQueue);
  }
  ambeQueue = nullptr;
  ambeTaskHandle = nullptr;
  ambeTried = ambeOk = false;
  Serial.printf("DMR ses: cozucu kapatildi, bellek birakildi (bos bellek %u, gorev yiginindan kullanilmayan %lu bayt)\n",
                (unsigned)ESP.getFreeHeap(), (unsigned long)ambeStackFree);
}

// Konuşma bitti: süreleri bildirir, çözücüyü ve FIR filtresini sıradaki konuşma için sıfırlatır
static void ambeTalkEnd() {
  audioFirReset();
  if (!ambeOk) return;
  uint32_t dec = 0, drp = 0, err = 0, sum = 0, mx = 0;
  taskENTER_CRITICAL(&ambeStatMux);
  dec = ambeDecoded; drp = ambeDropped; err = ambeErrs; sum = ambeUsSum; mx = ambeUsMax;
  ambeDecoded = ambeDropped = ambeErrs = ambeUsSum = ambeUsMax = 0;
  taskEXIT_CRITICAL(&ambeStatMux);
  if (dec > 0) {
    Serial.printf("DMR ses: konusma cozuldu, %lu paket, ortalama %lu ms, en uzun %lu ms (60 ms icinde olmali), atilan %lu, duzeltilen bit %lu\n",
                  (unsigned long)dec, (unsigned long)(sum / dec / 1000), (unsigned long)(mx / 1000), (unsigned long)drp, (unsigned long)err);
  }
  AmbeItem it;
  it.kind = 1;
  if (ambeQueue != nullptr) {
    if (xQueueSend(ambeQueue, &it, pdMS_TO_TICKS(10)) != pdTRUE) {
      xQueueReset(ambeQueue);                           // kuyruk doluysa eski paketleri at ve sıfırlamayı garantile
      xQueueSend(ambeQueue, &it, 0);
    }
  }
}
static char      otTalker[28] = "";       // sesi gelen konuşma: "TA1ABC > 286"
static uint32_t  otTalkSrc = 0, otTalkDst = 0;          // sesi gelen konuşmanın kaynağı ve hedef grubu
static bool      otIgnore = false;                      // şu anki konuşma seçilen grubun değil (sesi atılır)
static bool      otSubPending = false;    // gruplar henüz istenmedi (ayar onayı bekleniyor)
static uint32_t  otSubAtMs = 0, otSubSentMs = 0;
static int       otSubCount = 0, otSubAcks = 0, otSubTries = 0, otLogLeft = 0;

// SHA-256 (giriş cevabı için; çekirdek sürümleri arasında başlık dosyası
// değiştiği için kütüphaneye bağlı kalmadan burada)
static void sha256(const uint8_t* data, size_t len, uint8_t out[32]) {
  static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
  uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  uint8_t block[64];
  const size_t total = len + 1 + 8;                     // veri + 0x80 + 64 bit uzunluk
  const size_t padded = (total + 63) / 64 * 64;
  for (size_t off = 0; off < padded; off += 64) {
    for (size_t i = 0; i < 64; i++) {
      const size_t pos = off + i;
      uint8_t b = 0;
      if (pos < len)                b = data[pos];
      else if (pos == len)          b = 0x80;
      else if (pos >= padded - 8)   b = (uint8_t)(((uint64_t)len * 8) >> (8 * (padded - 1 - pos)));
      block[i] = b;
    }
    uint32_t w[64];
    for (int i = 0; i < 16; i++) w[i] = ((uint32_t)block[4 * i] << 24) | ((uint32_t)block[4 * i + 1] << 16) | ((uint32_t)block[4 * i + 2] << 8) | block[4 * i + 3];
    for (int i = 16; i < 64; i++) {
      const uint32_t s0 = ((w[i - 15] >> 7) | (w[i - 15] << 25)) ^ ((w[i - 15] >> 18) | (w[i - 15] << 14)) ^ (w[i - 15] >> 3);
      const uint32_t s1 = ((w[i - 2] >> 17) | (w[i - 2] << 15)) ^ ((w[i - 2] >> 19) | (w[i - 2] << 13)) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 64; i++) {
      const uint32_t S1 = ((e >> 6) | (e << 26)) ^ ((e >> 11) | (e << 21)) ^ ((e >> 25) | (e << 7));
      const uint32_t t1 = hh + S1 + ((e & f) ^ (~e & g)) + K[i] + w[i];
      const uint32_t S0 = ((a >> 2) | (a << 30)) ^ ((a >> 13) | (a << 19)) ^ ((a >> 22) | (a << 10));
      const uint32_t t2 = S0 + ((a & b) ^ (a & c) ^ (b & c));
      hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
  }
  for (int i = 0; i < 8; i++) {
    out[4 * i] = (uint8_t)(h[i] >> 24); out[4 * i + 1] = (uint8_t)(h[i] >> 16); out[4 * i + 2] = (uint8_t)(h[i] >> 8); out[4 * i + 3] = (uint8_t)h[i];
  }
}

// Paket: "REWIND01" + tür (2) + bayraklar (2) + sıra numarası (4) + veri uzunluğu (2) + veri; sayılar küçük sonlu
static void otSend(uint16_t type, const uint8_t* payload, size_t n) {
  uint8_t pkt[18 + 64];
  if (n > 64) return;
  memcpy(pkt, "REWIND01", 8);
  pkt[8] = (uint8_t)type;  pkt[9] = (uint8_t)(type >> 8);
  pkt[10] = 0;             pkt[11] = 0;
  pkt[12] = (uint8_t)otSeq; pkt[13] = (uint8_t)(otSeq >> 8); pkt[14] = (uint8_t)(otSeq >> 16); pkt[15] = (uint8_t)(otSeq >> 24);
  pkt[16] = (uint8_t)n;    pkt[17] = 0;
  if (n) memcpy(pkt + 18, payload, n);
  otSeq++;
  otUdp.beginPacket(otAddr, OT_PORT);
  otUdp.write(pkt, 18 + n);
  otUdp.endPacket();
}

static void otPut32(uint8_t* p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t otGet32(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }

static uint32_t otGroupSig() {
  return dmrListenTg * 2654435761u + 1u;                // sesi yalnızca seçilen grup
}

// Dinlenecek grupları bildirir: önce eskileri iptal, sonra her grup için bir istek.
// "286 ile başlayanlar" burada ifade edilemez; Türkiye açıksa yalnızca 286 istenir.
static void otSubscribeAll(bool cancelFirst) {
  uint8_t pl[8];
  if (cancelFirst) otSend(0x0902, nullptr, 0);
  otPut32(pl, 7);                                       // 7: grup sesli konuşması
  otSubCount = 0;
  if (dmrListenTg) {                                    // tek grup: iki grubun sesi birbirine karışmasın
    otPut32(pl + 4, dmrListenTg);
    otSend(0x0901, pl, 8);
    otSubCount++;
    Serial.printf("DMR ses: grup %lu isteniyor (yalnizca bu grup dinlenir)\n", (unsigned long)dmrListenTg);
  }
  otSubSig = otGroupSig();
  otSubPending = false;
  otSubAcks = 0;
  otSubSentMs = millis();
}

static void otStop() {
  if (otState == OT_LOGIN || otState == OT_ONLINE) {
    otSend(0x0001, nullptr, 0);                         // oturumu kapat
    otUdp.stop();
  }
  otState = OT_OFF;
  otTalker[0] = '\0';
  otTalkSrc = 0;
  otTalkDst = 0;
  otIgnore = false;
  otCallActive = false;
  ambeTalkEnd();                                        // (yarım kalan konuşma: istatistik)
  ambeStop();                                           // (görev ve çözücü belleği bırakılır)
}

// Sunucudan gelen bir paket
static void otHandle(const uint8_t* p, int n, uint32_t now) {
  if (n < 18 || memcmp(p, "REWIND01", 8) != 0) return;
  const uint16_t type = (uint16_t)(p[8] | (p[9] << 8));
  const int plen = p[16] | (p[17] << 8);
  const uint8_t* q = p + 18;
  if (18 + plen > n) return;

  // Tanılama: girişten sonra gelen ilk paketlerin türü ve boyutu (canlılık cevapları hariç)
  if (otLogLeft > 0 && type != 0x0000) {
    otLogLeft--;
    Serial.printf("DMR ses <- tur 0x%04X, %d bayt\n", type, plen);
  }

  if (type == 0x0002) {                                 // sınama: sayı + şifrenin özetiyle cevap ver
    uint8_t in[16 + 32], digest[32];
    const size_t pw = strlen(dmrPassword);
    if (plen > 16) return;
    memcpy(in, q, plen);
    memcpy(in + plen, dmrPassword, pw);
    sha256(in, plen + pw, digest);
    otSend(0x0003, digest, 32);
    otChallenges++;
  } else if (type == 0x0000) {                          // canlılık cevabı: giriş kabul edilmiş demektir
    otAckMs = now;
    if (otState == OT_LOGIN) {
      otState = OT_ONLINE;
      otChallenges = 0;
      Serial.println("DMR ses: giris kabul edildi");
      uint8_t opt[4];
      otPut32(opt, 0x03);                               // konuşma başlığı + çözülmüş (linear) ses iste
      otSend(0x0900, opt, 4);
      otSubPending = true;                              // gruplar ayar onayından sonra istenir
      otSubAtMs = now + 2000;                           // onay gelmezse en geç 2 saniye sonra
      otSubTries = 0;
      otLogLeft = 40;
      dmrDirty = true;
    }
  } else if (type == 0x0900) {                          // ayar onayı
    Serial.println("DMR ses: ayar istegi onaylandi");
    if (otSubPending) otSubscribeAll(true);
  } else if (type == 0x0901) {                          // grup isteği onayı
    otSubAcks++;
    Serial.printf("DMR ses: grup istegi onaylandi (%d / %d)\n", otSubAcks, otSubCount);
  } else if (type == 0x0001) {                          // sunucu oturumu kapattı
    Serial.println("DMR ses: sunucu oturumu kapatti");
    otState = OT_LOGIN;
    otLoginMs = now;
  } else if (type == 0x0928 && plen >= 22) {            // konuşma başlığı: tür, kaynak, hedef, çağrı işaretleri
    const uint32_t src = otGet32(q + 4);
    const uint32_t dst = otGet32(q + 8);
    char call[11] = "";
    int clen = 0;
    for (int i = 0; i < 10 && q[12 + i] != 0; i++) {
      const char ch = (char)q[12 + i];
      if (ch >= 33 && ch <= 126) call[clen++] = ch;
    }
    call[clen] = '\0';
    const bool newCall = !otCallActive || (src != 0 && src != otTalkSrc) || (dst != 0 && dst != otTalkDst);
    if (newCall) {
      if (otCallActive) ambeTalkEnd();
      if (src != 0) otTalkSrc = src;
      if (dst != 0) otTalkDst = dst;
      otIgnore = dmrListenTg != 0 && otTalkDst != 0 && otTalkDst != dmrListenTg;
      otCallActive = true;
      if (!otIgnore) {
        if (dmrReplay.isPlaying()) { dmrReplayStop(); dmrButtonsDirty = true; }
        char idBuf[16];
        if (!call[0]) snprintf(idBuf, sizeof(idBuf), "ID %lu", (unsigned long)otTalkSrc);
        dmrReplayBeginCall(call[0] ? call : idBuf, otTalkDst);
      }
    } else if (call[0] && !otIgnore) {
      dmrReplayUpdateCallsign(call, otTalkDst);
    }
    if (call[0]) snprintf(otTalker, sizeof(otTalker), "%s > %lu", call, (unsigned long)otTalkDst);
    else         snprintf(otTalker, sizeof(otTalker), "%lu > %lu", (unsigned long)otTalkSrc, (unsigned long)otTalkDst);
    otTalkMs = now;
    dmrDirty = true;
  } else if (type == 0x0911 && plen >= 9) {             // DMR başlığı: hedef ve kaynak 3'er bayt, büyük sonlu
    const uint32_t dst = ((uint32_t)q[3] << 16) | ((uint32_t)q[4] << 8) | q[5];
    const uint32_t src = ((uint32_t)q[6] << 16) | ((uint32_t)q[7] << 8) | q[8];
    const bool changed = !otCallActive || src != otTalkSrc || dst != otTalkDst;
    if (otCallActive && changed) ambeTalkEnd();         // önceki konuşmanın 0x0912 paketi düştüyse sıfırla
    otTalkSrc = src;
    otTalkDst = dst;
    otIgnore = dmrListenTg != 0 && dst != dmrListenTg;  // seçilen grubun konuşması değil: sesi çalınmaz
    if (changed) {
      otCallActive = true;
      char cs[16] = "";
      for (int i = 0; i < dmrCallCount; i++) {
        if (dmrCalls[i].srcId == src && dmrCalls[i].call[0]) { snprintf(cs, sizeof(cs), "%.15s", dmrCalls[i].call); break; }
      }
      if (cs[0]) snprintf(otTalker, sizeof(otTalker), "%s > %lu", cs, (unsigned long)dst);
      else       snprintf(otTalker, sizeof(otTalker), "%lu > %lu", (unsigned long)src, (unsigned long)dst);
      if (!otIgnore) {
        if (dmrReplay.isPlaying()) { dmrReplayStop(); dmrButtonsDirty = true; }
        if (!cs[0]) snprintf(cs, sizeof(cs), "ID %lu", (unsigned long)src);
        dmrReplayBeginCall(cs, dst);
      }
      Serial.printf("DMR ses: konusma basladi, %lu > TG %lu%s\n", (unsigned long)src, (unsigned long)dst, otIgnore ? " (baska grup, calinmiyor)" : "");
      dmrDirty = true;
    }
    otTalkMs = now;
  } else if (type == 0x0912) {                          // konuşma bitti
    otTalker[0] = '\0';
    otTalkSrc = 0;
    otTalkDst = 0;
    otIgnore = false;
    otCallActive = false;
    ambeTalkEnd();
    dmrDirty = true;
  } else if (type == 0x0920) {                          // ses
    otFrames++;
    otTalkMs = now;
    const bool ambe = (plen == 27);                     // 3 x 9 bayt AMBE
    if (ambe) otAmbeSeen = true;
    if (ambe && ambeOk && !otIgnore) {                  // çözme görevine (sıra doluysa paket atılır)
      AmbeItem it;
      it.kind = 0;
      memcpy(it.data, q, 27);
      if (xQueueSend(ambeQueue, &it, 0) != pdTRUE) {
        taskENTER_CRITICAL(&ambeStatMux);
        ambeDropped++;
        taskEXIT_CRITICAL(&ambeStatMux);
      }
    }
    else if (plen >= 160 && (plen & 1) == 0 && !otIgnore) { // çözülmüş ses: 8 kHz, 16 bit
      otLinear = true;
      dmrReplayPushSamples((const int16_t*)q, (size_t)(plen / 2));
      if (audioReady && audioRing) audioPushPcm8k(q, plen);
    }
    if (otFirstFrame) {
      otFirstFrame = false;
      dmrDirty = true;
      Serial.printf("DMR ses paketi: %d bayt (%s)\n", plen, !ambe ? "cozulmus ses" : ambeOk ? "AMBE kodlu, cihazda cozuluyor" : "AMBE kodlu, cozucu yok");
    }
  } else if (type == 0x0929) {                          // hata bildirimi
    Serial.printf("DMR ses: sunucu hata kodu bildirdi (%d bayt)\n", plen);
  }
}

static uint8_t* mt15_pkt = nullptr;   // 5.52: aşağıdaki işlevin pkt[1200] tamponu, PSRAM'de
static void otService(uint32_t now) {
  uint8_t* const pkt = mt15_pkt;   // 5.52: PSRAM (memInit)
  if (!dmrListen || appMode != MODE_DMR || screen == SCR_SLEEP || wifiSetupActive || WiFi.status() != WL_CONNECTED) {
    if (otState != OT_OFF) otStop();
    return;
  }
  if (otState == OT_OFF) {                              // başlat: DNS çözümünü Çekirdek 0'a (fetchTask) ver
    if (audioReady) es8311Write(0x32, DMR_VOL[dmrVolIdx]);
    if (fetchTaskHandle == nullptr) return;
    snprintf(otDnsHost, sizeof(otDnsHost), "%s", dmrMaster);
    otDnsDone = false;
    otDnsOk = false;
    otDnsJob = true;
    otState = OT_RESOLVING;
    otLoginMs = now;
    xTaskNotifyGive(fetchTaskHandle);
    dmrDirty = true;
    return;
  }
  if (otState == OT_RESOLVING) {
    if (!otDnsDone) {
      if (now - otLoginMs > 15000) {
        snprintf(dmrNote, sizeof(dmrNote), "MASTER DNS TIMEOUT");
        dmrListen = false;
        otState = OT_OFF;
        dmrButtonsDirty = dmrDirty = true;
      }
      return;
    }
    if (!otDnsOk) {
      snprintf(dmrNote, sizeof(dmrNote), "MASTER ADDRESS NOT FOUND");
      dmrListen = false;
      otState = OT_OFF;
      dmrButtonsDirty = dmrDirty = true;
      return;
    }
    otAddr = otDnsResult;
    otUdp.begin((uint16_t)(50000 + (micros() & 0x3FF)));
    otState = OT_LOGIN;
    otSeq = 0;
    otKeepMs = now - 5000;
    otLoginMs = now;
    otChallenges = 0;
    otFrames = 0;
    otLinear = otAmbeSeen = false;
    otFirstFrame = true;
    otCallActive = false;
    ambeStart();
    Serial.printf("DMR ses: %s (%s) adresine giris deneniyor\n", dmrMaster, otAddr.toString().c_str());
    dmrDirty = true;
  }
  if (now - otKeepMs >= 5000) {                         // 5 saniyede bir kimlik + canlılık paketi
    uint8_t pl[40];
    otKeepMs = now;
    otPut32(pl, dmrUserId);
    pl[4] = 0x21;                                       // hizmet türü: Open Terminal
    const int d = snprintf((char*)pl + 5, sizeof(pl) - 5, "HamDeckESP32 %s", FW_VERSION);
    const size_t dLen = (d < 0) ? 0 : ((size_t)d >= sizeof(pl) - 5 ? sizeof(pl) - 6 : (size_t)d);
    otSend(0x0000, pl, 5 + dLen);
  }
  for (int k = 0; k < 24; k++) {                        // gelen paketler (yalnızca oturum sunucusu ve portu)
    if (otUdp.parsePacket() <= 0) break;
    const IPAddress remIp = otUdp.remoteIP();
    const uint16_t remPort = otUdp.remotePort();
    const int n = otUdp.read(pkt, (sizeof(uint8_t) * (1200)));
    if (remIp != otAddr || remPort != OT_PORT) continue;
    if (n > 0) otHandle(pkt, n, now);
  }
  if (otState == OT_LOGIN && now - otLoginMs > 20000) { // giriş olmadı: üsteleme
    snprintf(dmrNote, sizeof(dmrNote), "%s", otChallenges > 0 ? "LOGIN REJECTED: ID / PASSWORD?" : "NO ANSWER FROM MASTER");
    Serial.printf("DMR ses: %s\n", dmrNote);
    dmrListen = false;
    dmrButtonsDirty = dmrDirty = true;
    otStop();
    return;
  }
  if (otState == OT_ONLINE) {
    if (now - otAckMs > 20000) { otState = OT_LOGIN; otLoginMs = now; }       // cevap kesildi: yeniden gir
    else if (otSubPending && (int32_t)(now - otSubAtMs) >= 0) otSubscribeAll(true);        // ayar onayı gelmedi: yine de iste
    else if (!otSubPending && otSubSig != otGroupSig()) { otSubTries = 0; otSubscribeAll(true); }   // grup listesi değişti
    else if (!otSubPending && otSubAcks < otSubCount && now - otSubSentMs > 3000 && otSubTries < 3) {
      otSubTries++;                                     // onaylanmayan istek: yeniden gönder (UDP'de paket kaybolabilir)
      otSubscribeAll(false);
    }
    if ((otTalker[0] || otCallActive) && now - otTalkMs > 3000) {
      otTalker[0] = '\0';
      otTalkSrc = 0;
      otTalkDst = 0;
      otIgnore = false;
      otCallActive = false;
      ambeTalkEnd();                                    // 0x0912 gelmeden konuşma bittiyse çözücüyü ve FIR'ı sıfırla
      dmrDirty = true;
    }
  }
}

// Kayıtlı son DMR konuşmasını FIR üst-örnekleyici üzerinden tekrar çalar (ana döngüden)
static void dmrReplayService() {
  if (!dmrReplay.isPlaying()) return;
  if (appMode != MODE_DMR || screen == SCR_SLEEP || wifiSetupActive) {
    dmrReplayStop();
    dmrButtonsDirty = dmrDirty = true;
    return;
  }
  if (!audioReady || !audioRing) {
    dmrReplayStop();
    dmrButtonsDirty = dmrDirty = true;
    return;
  }
  int16_t chunk[160];
  while (audioRingFree() >= 640) {
    size_t got = 0;
    bool still = false;
    if (!dmrReplayTake(5)) break;
    got = dmrReplay.readPlaybackChunk(chunk, 160);
    still = dmrReplay.isPlaying();
    dmrReplayGive();
    if (got > 0) audioPushPcm8k((const uint8_t*)chunk, (int)(got * sizeof(int16_t)));
    if (!still || got == 0) {
      audioFirReset();
      dmrButtonsDirty = dmrDirty = true;
      break;
    }
  }
}

// Bağlantıyı yürütür: gelen baytları WebSocket çerçevelerine ayırır (ana döngüden çağrılır)
static uint8_t* mt16_buf = nullptr;   // 5.52: aşağıdaki işlevin buf[3072] tamponu, PSRAM'de
static void dmrService(uint32_t now) {
  uint8_t* const buf = mt16_buf;                             // en büyük kayıt 1 KB'ın altında
  static uint8_t* fragBuf = nullptr;                    // parçalanmış WebSocket metin çerçeveleri için (yalnızca gerektiğinde PSRAM)
  static const size_t FRAG_BUF_SZ = 3072;
  static size_t  len = 0, skip = 0, fragLen = 0;
  static uint8_t fragOpcode = 0;
  static int     lastState = DMR_OFF;

  if (appMode != MODE_DMR || wifiSetupActive || screen == SCR_SLEEP || wifiMetered) {      // DMR modu kapalı, ekran uykuda ya da veri tasarrufu: bağlantıyı bırak
    dmrListen = false;
    if (dmrState == DMR_ONLINE) {
      dmrClient.stop();
      dmrState = DMR_OFF;
    }
    return;
  }
  if (dmrState != lastState) {
    lastState = dmrState;
    dmrDirty = true;
    if (dmrState == DMR_ONLINE) {
      dmrLastRxMs = now;
      len = 0;
      skip = 0;
      fragLen = 0;
      fragOpcode = 0;
      dmrJoined = false;
    }
  }
  if (dmrState == DMR_ONLINE) {
    if (!dmrClient.connected() || now - dmrLastRxMs > 60000) {      // koptu ya da bir dakikadır sessiz
      dmrClient.stop();
      dmrState = DMR_OFF;
      dmrNextTryMs = now + 10000;
    } else {
      int budget = 8192;                                // bir turda en çok bu kadar bayt
      while (budget > 0) {
        const int avail = dmrClient.available();
        if (avail <= 0) break;
        dmrLastRxMs = now;
        if (skip > 0) {                                 // sığmayan bir çerçevenin kalanı: at
          uint8_t trash[256];
          const size_t want = skip < sizeof(trash) ? skip : sizeof(trash);
          const int n = dmrClient.read(trash, (size_t)avail < want ? (size_t)avail : want);
          if (n <= 0) break;
          skip -= (size_t)n;
          budget -= n;
          continue;
        }
        const size_t room = (sizeof(uint8_t) * (3072)) - 1 - len;
        const int n = dmrClient.read(buf + len, (size_t)avail < room ? (size_t)avail : room);
        if (n <= 0) break;
        len += (size_t)n;
        budget -= n;

        for (;;) {                                      // tampondaki tam çerçeveleri işle
          if (len < 2) break;
          const bool fin = (buf[0] & 0x80) != 0;
          const uint8_t opcode = buf[0] & 0x0F;
          const bool masked = (buf[1] & 0x80) != 0;
          size_t hdr = 2;
          uint64_t plen64 = buf[1] & 0x7F;
          if (plen64 == 126) {
            if (len < 4) break;
            plen64 = ((uint64_t)buf[2] << 8) | buf[3];
            hdr = 4;
          } else if (plen64 == 127) {
            if (len < 10) break;
            const uint32_t hi = ((uint32_t)buf[2] << 24) | ((uint32_t)buf[3] << 16) | ((uint32_t)buf[4] << 8) | buf[5];
            const uint32_t lo = ((uint32_t)buf[6] << 24) | ((uint32_t)buf[7] << 16) | ((uint32_t)buf[8] << 8) | buf[9];
            hdr = 10;
            if (masked) hdr += 4;
            // 64 bit üst 32 bit sıfır değilse veya tampon sınırını aşarsa taşmadan önce hemen reddet
            if (hi != 0 || lo > (uint32_t)((sizeof(uint8_t) * (3072)) - 1 - hdr)) {
              dmrClient.stop();
              dmrState = DMR_OFF;
              dmrNextTryMs = now + 10000;
              len = 0; skip = 0; fragLen = 0; fragOpcode = 0;
              break;
            }
            plen64 = lo;
          }
          if (masked && hdr < 14 && (buf[1] & 0x7F) != 127) hdr += 4;
          // hdr + plen64 toplamında 32-bit taşmayı önle
          if (plen64 > (uint64_t)((sizeof(uint8_t) * (3072)) - 1 - hdr)) {
            if (plen64 > 65536ULL) {                    // aşırı büyük çerçeve: bağlantıyı kapat
              dmrClient.stop();
              dmrState = DMR_OFF;
              dmrNextTryMs = now + 10000;
              len = 0; skip = 0; fragLen = 0; fragOpcode = 0;
              break;
            }
            const size_t total = hdr + (size_t)plen64;
            fragLen = 0; fragOpcode = 0;                // sığmayan çerçeve: devam eden parçalı iletiyi sıfırla
            if (len >= total) { memmove(buf, buf + total, len - total); len -= total; continue; }
            skip = total - len;
            len = 0;
            break;
          }
          const size_t plen = (size_t)plen64;
          const size_t total = hdr + plen;
          if (len < total) break;                       // devamı henüz gelmedi
          uint8_t* payload = buf + hdr;
          if (masked) {
            for (size_t k = 0; k < plen; k++) payload[k] ^= buf[hdr - 4 + (k & 3)];
          }
          const uint8_t saved = payload[plen];          // sonlandırıcı için bir baytı ödünç al
          payload[plen] = 0;
          if (opcode == 9) {                            // kontrol çerçevesi: parçalı ileti arasına girebilir
            dmrSendFrame(10, (const char*)payload, plen);
          } else if (opcode == 8) {
            dmrClient.stop(); dmrState = DMR_OFF; dmrNextTryMs = now + 10000;
          } else if (opcode == 1) {                     // metin çerçevesi
            if (fin) {
              fragLen = 0; fragOpcode = 0;
              dmrHandleText((char*)payload, now);
            } else {
              if (plen < FRAG_BUF_SZ) {
                if (!fragBuf) fragBuf = (uint8_t*)ps_malloc(FRAG_BUF_SZ);
                if (fragBuf) {
                  memcpy(fragBuf, payload, plen);
                  fragLen = plen;
                  fragOpcode = 1;
                } else {
                  fragLen = 0; fragOpcode = 0;
                }
              } else {
                fragLen = 0; fragOpcode = 0;
              }
            }
          } else if (opcode == 0) {                     // devam çerçevesi (fragmentation)
            if (fragOpcode == 1 && fragBuf) {
              if (fragLen + plen < FRAG_BUF_SZ) {
                memcpy(fragBuf + fragLen, payload, plen);
                fragLen += plen;
                if (fin) {
                  fragBuf[fragLen] = 0;
                  dmrHandleText((char*)fragBuf, now);
                  fragLen = 0; fragOpcode = 0;
                }
              } else {
                fragLen = 0; fragOpcode = 0;
              }
            }
          }
          payload[plen] = saved;
          memmove(buf, buf + total, len - total);
          len -= total;
          if (dmrState != DMR_ONLINE) { len = 0; fragLen = 0; fragOpcode = 0; break; }
        }
        if (dmrState != DMR_ONLINE) break;
      }
    }
  }

  if (dmrState == DMR_OFF && fetchTaskHandle != nullptr && WiFi.status() == WL_CONNECTED && (int32_t)(now - dmrNextTryMs) >= 0) {
    dmrNextTryMs = now + 30000;                         // olmazsa 30 sn sonra yeniden
    dmrState = DMR_CONNECTING;
    dmrJob = true;
    xTaskNotifyGive(fetchTaskHandle);
  }

  // Bitiş kaydı kaçan konuşma sonsuza dek "konuşuyor" görünmesin
  for (int i = 0; i < dmrCallCount; i++) {
    if (dmrCalls[i].active && now - dmrCalls[i].updatedMs > 20000) { dmrCalls[i].active = false; dmrDirty = true; }
  }
}

// ---------- DMR: ekran ----------
const int DMR_NOW_Y = 70, DMR_NOW_H = 112, DMR_LIST_Y = 216, DMR_ROW_H = 28, DMR_ROWS = 7;
const int DMR_BTN_Y = 422, DMR_BTN_H = 46;
const int DMR_GRP_X = 12,  DMR_GRP_W = 86;
const int DMR_LIS_X = 104, DMR_LIS_W = 122;
const int DMR_REP_X = 232, DMR_REP_W = 104;
const int DMR_VDN_X = 342, DMR_VUP_X = 408, DMR_VOL_W = 60;
const int DMR_PG_PREV_X = 382, DMR_PG_NEXT_X = 426, DMR_PG_Y = DMR_LIST_Y - 33, DMR_PG_W = 40, DMR_PG_H = 18;      // liste sayfası

// Alttaki düğmeler: gruplar, dinleme, tekrar çal, ses düzeyi
static void drawDmrButtons() {
  uiButton(DMR_GRP_X, DMR_BTN_Y, DMR_GRP_W, DMR_BTN_H, "GROUPS", false);
  uiButton(DMR_LIS_X, DMR_BTN_Y, DMR_LIS_W, DMR_BTN_H, dmrListen ? "LISTEN ON" : "LISTEN", dmrListen);
  uiButton(DMR_REP_X, DMR_BTN_Y, DMR_REP_W, DMR_BTN_H, dmrReplay.isPlaying() ? "STOP" : "REPLAY", dmrReplay.isPlaying());
  uiButton(DMR_VDN_X, DMR_BTN_Y, DMR_VOL_W, DMR_BTN_H, "VOL-", false);
  uiButton(DMR_VUP_X, DMR_BTN_Y, DMR_VOL_W, DMR_BTN_H, "VOL+", false);
}


// Üst bölüm: şu an konuşan (izlenen gruplarda en son başlayan)
// ----- DMR numarasından ülke -----
// DMR numaraları ülkenin mobil ülke koduyla (MCC, ITU E.212) başlar: 286xxxx Türkiye, 262xxxx Almanya...
// Bu yüzden ülke internetsiz bulunur. Tabloda olmayan kodlar için ülke gösterilmez.
struct DmrCountry { uint16_t mcc; char iso[3]; const char* name; };
static const DmrCountry DMR_COUNTRIES[] = {
  {202, "GR", "Greece"}, {204, "NL", "Netherlands"}, {206, "BE", "Belgium"}, {208, "FR", "France"},
  {212, "MC", "Monaco"}, {213, "AD", "Andorra"}, {214, "ES", "Spain"}, {216, "HU", "Hungary"},
  {218, "BA", "Bosnia"}, {219, "HR", "Croatia"}, {220, "RS", "Serbia"}, {222, "IT", "Italy"},
  {226, "RO", "Romania"}, {228, "CH", "Switzerland"}, {230, "CZ", "Czechia"}, {231, "SK", "Slovakia"},
  {232, "AT", "Austria"}, {234, "GB", "United Kingdom"}, {235, "GB", "United Kingdom"}, {238, "DK", "Denmark"},
  {240, "SE", "Sweden"}, {242, "NO", "Norway"}, {244, "FI", "Finland"}, {246, "LT", "Lithuania"},
  {247, "LV", "Latvia"}, {248, "EE", "Estonia"}, {250, "RU", "Russia"}, {255, "UA", "Ukraine"},
  {257, "BY", "Belarus"}, {259, "MD", "Moldova"}, {260, "PL", "Poland"}, {262, "DE", "Germany"},
  {263, "DE", "Germany"}, {264, "DE", "Germany"}, {266, "GI", "Gibraltar"}, {268, "PT", "Portugal"},
  {270, "LU", "Luxembourg"}, {272, "IE", "Ireland"}, {274, "IS", "Iceland"}, {276, "AL", "Albania"},
  {278, "MT", "Malta"}, {280, "CY", "Cyprus"}, {282, "GE", "Georgia"}, {283, "AM", "Armenia"},
  {284, "BG", "Bulgaria"}, {286, "TR", "Turkey"}, {288, "FO", "Faroe Islands"}, {290, "GL", "Greenland"},
  {292, "SM", "San Marino"}, {293, "SI", "Slovenia"}, {294, "MK", "North Macedonia"}, {295, "LI", "Liechtenstein"},
  {297, "ME", "Montenegro"}, {302, "CA", "Canada"}, {310, "US", "United States"}, {311, "US", "United States"},
  {312, "US", "United States"}, {313, "US", "United States"}, {314, "US", "United States"}, {315, "US", "United States"},
  {316, "US", "United States"}, {317, "US", "United States"}, {318, "US", "United States"}, {319, "US", "United States"},
  {330, "PR", "Puerto Rico"}, {334, "MX", "Mexico"}, {338, "JM", "Jamaica"}, {368, "CU", "Cuba"},
  {370, "DO", "Dominican Rep."}, {374, "TT", "Trinidad"}, {400, "AZ", "Azerbaijan"}, {401, "KZ", "Kazakhstan"},
  {404, "IN", "India"}, {405, "IN", "India"}, {410, "PK", "Pakistan"}, {413, "LK", "Sri Lanka"},
  {415, "LB", "Lebanon"}, {416, "JO", "Jordan"}, {417, "SY", "Syria"}, {418, "IQ", "Iraq"},
  {419, "KW", "Kuwait"}, {420, "SA", "Saudi Arabia"}, {422, "OM", "Oman"}, {424, "AE", "UAE"},
  {425, "IL", "Israel"}, {426, "BH", "Bahrain"}, {427, "QA", "Qatar"}, {432, "IR", "Iran"},
  {434, "UZ", "Uzbekistan"}, {437, "KG", "Kyrgyzstan"}, {440, "JP", "Japan"}, {441, "JP", "Japan"},
  {450, "KR", "South Korea"}, {452, "VN", "Vietnam"}, {454, "HK", "Hong Kong"}, {460, "CN", "China"},
  {466, "TW", "Taiwan"}, {470, "BD", "Bangladesh"}, {502, "MY", "Malaysia"}, {505, "AU", "Australia"},
  {510, "ID", "Indonesia"}, {515, "PH", "Philippines"}, {520, "TH", "Thailand"}, {525, "SG", "Singapore"},
  {530, "NZ", "New Zealand"}, {602, "EG", "Egypt"}, {603, "DZ", "Algeria"}, {604, "MA", "Morocco"},
  {605, "TN", "Tunisia"}, {621, "NG", "Nigeria"}, {639, "KE", "Kenya"}, {655, "ZA", "South Africa"},
  {704, "GT", "Guatemala"}, {706, "SV", "El Salvador"}, {708, "HN", "Honduras"}, {710, "NI", "Nicaragua"},
  {712, "CR", "Costa Rica"}, {714, "PA", "Panama"}, {716, "PE", "Peru"}, {722, "AR", "Argentina"},
  {724, "BR", "Brazil"}, {730, "CL", "Chile"}, {732, "CO", "Colombia"}, {734, "VE", "Venezuela"},
  {736, "BO", "Bolivia"}, {740, "EC", "Ecuador"}, {744, "PY", "Paraguay"}, {748, "UY", "Uruguay"},
};

// DMR numarasının ilk üç hanesine göre tablodaki sırası (yoksa -1). Kullanıcı numaraları 7,
// röleler 6, erişim noktaları 9 hanelidir; hepsi ülke koduyla başlar.
static int dmrCountryIndex(uint32_t id) {
  if (id < 100000UL) return -1;
  while (id >= 1000UL) id /= 10;
  for (size_t i = 0; i < sizeof(DMR_COUNTRIES) / sizeof(DMR_COUNTRIES[0]); i++) if (DMR_COUNTRIES[i].mcc == id) return (int)i;
  return -1;
}

static void drawDmrNow() {
  char buf[96];
  lcd.fillRect(MARGIN + 1, 50, 468, DMR_NOW_Y + DMR_NOW_H - 50, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  if (WiFi.status() != WL_CONNECTED) {
    lcd.setTextColor(uiRgb(255, 80, 80), TFT_BLACK);
    lcd.drawString("no WiFi", 240, 54);
  } else if (dmrNote[0]) {                              // ör. ses sunucusu reddetti
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(dmrNote, 240, 54);
  } else if (audioTried && !audioReady) {               // ses kurulamadı
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(audioStatus, 240, 54);
  } else if (dmrReplay.isPlaying()) {
    snprintf(buf, sizeof(buf), "REPLAY: %.12s TG %lu (%.1f / %.1f s)", dmrReplay.callsign[0] ? dmrReplay.callsign : "?",
             (unsigned long)dmrReplay.tg, dmrReplay.playbackProgressMs() / 1000.0f, dmrReplay.durationMs() / 1000.0f);
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.drawString(buf, 240, 54);
  } else if (dmrListen) {                               // sesli dinleme durumu
    if (otState == OT_RESOLVING)          snprintf(buf, sizeof(buf), "audio: resolving %.40s...", dmrMaster);
    else if (otState != OT_ONLINE)        snprintf(buf, sizeof(buf), "audio: logging in to %.40s...", dmrMaster);
    else if (otAmbeSeen && !otLinear && !ambeOk) snprintf(buf, sizeof(buf), "audio decoder could not start (memory)");
    else if (otTalker[0] && ambeUsLast > 60000) snprintf(buf, sizeof(buf), "audio: decoding too slow (%lu ms per 60 ms)", (unsigned long)(ambeUsLast / 1000));
    else                                  snprintf(buf, sizeof(buf), "audio online - %lu packets - volume %d/6", (unsigned long)otFrames, dmrVolIdx + 1);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(buf, 240, 54);
  } else if (dmrState == DMR_ONLINE && dmrJoined) {
    snprintf(buf, sizeof(buf), "online - %lu events - LISTEN for sound", (unsigned long)dmrEvents);
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString(buf, 240, 54);
  } else {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(wifiMetered ? "paused: DATA SAVER is on for this WiFi network" : dmrState == DMR_OFF ? "offline, retrying" : "connecting...", 240, 54);
  }

  lcd.drawRect(12, DMR_NOW_Y, 456, DMR_NOW_H, green);
  // Başlık: dinlenen grup ve adı (adı yazılı akıştaki son kayıttan)
  const char* tgName = "";
  int now = -1, last = -1;
  for (int i = 0; i < dmrCallCount; i++) {
    if (dmrCalls[i].tg != dmrListenTg) continue;
    if (!tgName[0] && dmrCalls[i].tgName[0]) tgName = dmrCalls[i].tgName;
    if (dmrCalls[i].active && now < 0) now = i;
    if (last < 0) last = i;
  }
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  if (dmrListenTg) snprintf(buf, sizeof(buf), "TG %lu  %.20s", (unsigned long)dmrListenTg, tgName);
  else             snprintf(buf, sizeof(buf), "tap a row below to choose");
  lcd.drawString(buf, 240, DMR_NOW_Y + 8);
  const time_t t = time(nullptr);
  if (dmrReplay.isPlaying()) {
    lcd.setTextSize(3);
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    snprintf(buf, sizeof(buf), "REPLAY %.10s", dmrReplay.callsign[0] ? dmrReplay.callsign : "?");
    lcd.drawString(buf, 240, DMR_NOW_Y + 38);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "TG %lu  %.1f / %.1f s", (unsigned long)dmrReplay.tg,
             dmrReplay.playbackProgressMs() / 1000.0f, dmrReplay.durationMs() / 1000.0f);
    lcd.drawString(buf, 240, DMR_NOW_Y + 80);
    return;
  }
  if (now >= 0) {                                       // bu grupta şu an konuşan
    const DmrCall& c = dmrCalls[now];
    lcd.setTextSize(3);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s  %.10s", c.call[0] ? c.call : "?", c.name);
    lcd.drawString(buf, 240, DMR_NOW_Y + 38);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    const int ci = dmrCountryIndex(c.srcId);
    const char* country = ci >= 0 ? DMR_COUNTRIES[ci].name : "";
    if (c.start > 1600000000UL && (uint32_t)t >= c.start && (uint32_t)t - c.start < 3600)
      snprintf(buf, sizeof(buf), "%s%stalking for %lu s", country, ci >= 0 ? " - " : "", (unsigned long)((uint32_t)t - c.start));
    else snprintf(buf, sizeof(buf), "%s%stalking now", country, ci >= 0 ? " - " : "");
    lcd.drawString(buf, 240, DMR_NOW_Y + 80);
    return;
  }
  if (dmrListen && otTalker[0] && !otIgnore) {          // ses geliyor ama yazılı akışta henüz yok
    lcd.setTextSize(3);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "ID %lu", (unsigned long)otTalkSrc);
    lcd.drawString(buf, 240, DMR_NOW_Y + 38);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString("talking now", 240, DMR_NOW_Y + 80);
    return;
  }
  lcd.setTextSize(2);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (last >= 0) {                                      // bu grupta son konuşan
    const DmrCall& c = dmrCalls[last];
    char hm[8] = "--:--";
    const time_t ts = (time_t)c.start;
    struct tm tmv;
    if (c.start > 1600000000UL && localtime_r(&ts, &tmv)) snprintf(hm, sizeof(hm), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    lcd.drawString("no one is talking", 240, DMR_NOW_Y + 38);
    snprintf(buf, sizeof(buf), "last: %s %.10s at %s", c.call[0] ? c.call : "?", c.name, hm);
    lcd.drawString(buf, 240, DMR_NOW_Y + 68);
  } else {
    lcd.drawString(dmrListenTg ? "no one is talking" : "", 240, DMR_NOW_Y + 46);
  }
  if (dmrReplay.hasAudio()) {
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "replay ready: %.12s TG %lu (%.1f s)",
             dmrReplay.callsign[0] ? dmrReplay.callsign : "?", (unsigned long)dmrReplay.tg, dmrReplay.durationMs() / 1000.0f);
    lcd.drawString(buf, 240, DMR_NOW_Y + 96);
  }
}

// Alt bölüm: son konuşmalar (saat, çağrı işareti, ad, ülke, grup, süre), sayfalı
static void drawDmrList() {
  char buf[64], hm[8], dur[12];
  lcd.fillRect(MARGIN + 1, DMR_LIST_Y - 32, 468, DMR_ROWS * DMR_ROW_H + 34, TFT_BLACK);
  lcd.setTextSize(2);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("TIME  CALL      NAME    CC TG      SEC", 16, DMR_LIST_Y - 10);
  const int pages = dmrCallCount > 0 ? (dmrCallCount + DMR_ROWS - 1) / DMR_ROWS : 1;
  if (dmrPage >= pages) dmrPage = pages - 1;
  if (dmrPage < 0) dmrPage = 0;
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.drawString("all watched groups - tap a row to listen to its TG", 16, DMR_LIST_Y - 31);
  if (pages > 1) {                                      // sayfa: < >
    snprintf(buf, sizeof(buf), "%d/%d", dmrPage + 1, pages);
    lcd.setTextDatum(top_right);
    lcd.drawString(buf, DMR_PG_PREV_X - 6, DMR_LIST_Y - 31);
    uiButton(DMR_PG_PREV_X, DMR_PG_Y, DMR_PG_W, DMR_PG_H, "<", false);
    uiButton(DMR_PG_NEXT_X, DMR_PG_Y, DMR_PG_W, DMR_PG_H, ">", false);
  }
  lcd.setTextSize(2);
  lcd.setTextDatum(middle_left);
  for (int r = 0; r < DMR_ROWS && dmrPage * DMR_ROWS + r < dmrCallCount; r++) {
    const DmrCall& c = dmrCalls[dmrPage * DMR_ROWS + r];
    const time_t ts = (time_t)c.start;
    struct tm tmv;
    if (c.start > 1600000000UL && localtime_r(&ts, &tmv)) snprintf(hm, sizeof(hm), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    else                                                  snprintf(hm, sizeof(hm), "--:--");
    if (c.active)                              snprintf(dur, sizeof(dur), "now");
    else if (c.stop >= c.start && c.stop > 0)  snprintf(dur, sizeof(dur), "%lu", (unsigned long)(c.stop - c.start));
    else                                       snprintf(dur, sizeof(dur), "?");
    const int ci = dmrCountryIndex(c.srcId);
    snprintf(buf, sizeof(buf), "%s %-9.9s %-7.7s %-2.2s %-7lu %3.3s", hm, c.call[0] ? c.call : "?", c.name, ci >= 0 ? DMR_COUNTRIES[ci].iso : "", (unsigned long)c.tg, dur);
    const bool mine = dmrListenTg != 0 && c.tg == dmrListenTg;   // dinlenen grup: beyaz / sarı, diğerleri yeşil
    lcd.setTextColor(c.active ? (mine ? (uint16_t)TFT_YELLOW : greenBright) : (mine ? (uint16_t)TFT_WHITE : green), TFT_BLACK);
    lcd.drawString(buf, 16, DMR_LIST_Y + r * DMR_ROW_H + DMR_ROW_H / 2);
  }
  dmrDirty = false;
}

static void drawDmrScreen() {
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(MARGIN, MARGIN, 470, 470, green);
  lcd.setTextDatum(middle_left);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString("DMR  BrandMeister", 18, LB_Y + LB_H / 2);
  uiButton(LB_MENU_X, LB_Y, LB_MENU_W, LB_H, "MENU", false);
  drawDmrButtons();
  drawDmrNow();
  drawDmrList();
}

// ---------- DMR: hesap sayfası (sesli dinleme için giriş bilgileri) ----------
enum { ACC_ID = 0, ACC_PASS, ACC_MASTER, ACC_ROWS };

static void drawAccountRow(int row) {
  char v[28];
  if (row == ACC_ID) {
    if (dmrUserId) snprintf(v, sizeof(v), "%lu", (unsigned long)dmrUserId);
    else           snprintf(v, sizeof(v), "(not set)");
    drawValueRow(row, "DMR ID", v);
  } else if (row == ACC_PASS) {
    drawValueRow(row, "PASSWORD", dmrPassword[0] ? "********" : "(not set)");     // şifre ekranda gösterilmez
  } else {
    snprintf(v, sizeof(v), "%.22s%s", dmrMaster[0] ? dmrMaster : "(not set)", strlen(dmrMaster) > 22 ? ".." : "");
    drawValueRow(row, "MASTER", v);
  }
}

static void drawAccount() {
  uiTitle("DMR ACCOUNT");
  for (int i = 0; i < ACC_ROWS; i++) drawAccountRow(i);
  uiCenterText("Needed only for LISTEN (sound).", 222, green);
  uiCenterText("Your own DMR ID and the hotspot", 252, greenDim);
  uiCenterText("password from BrandMeister SelfCare.", 276, greenDim);
  uiCenterText("Master: its number (4 digits) or", 314, greenDim);
  uiCenterText("the full address of your master.", 338, greenDim);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

// (Uydu ekranları 40_uydu_ekran.ino dosyasındadır)

// ---------- HAM RADIO: istasyon saati, işaret istasyonları, bant planı ----------
// HOME'dan açılır; bir mod değildir (ağdan veri çekmez, appMode HOME kalır).
// SCR_HAM          menü
// SCR_HAM_CLOCK    UTC / yerel saat, locator, gün doğumu-batımı, gece-gündüz haritası
// SCR_HAM_BEACONS  NCDXF/IARU işaret istasyonları: şu an hangisi hangi bantta
// SCR_HAM_BAND     bant planı: IARU R1 HF + 6 m, Türkiye 2 m / 70 cm; SCR_HAM_SEG bir bölümün ayrıntısı

// Dünya kara sınırları (Natural Earth 1:110m, kamu malı), 440x220 eş-dikdörtgen haritaya göre sadeleştirilmiş.
// Her nokta üç bayt: x (düşük, yüksek), y. 255,255,255 bir halkanın sonu.
static const uint8_t WORLD_OUTLINE[] PROGMEM = {
  147,0,208,146,0,209,140,0,208,147,0,208,255,255,255,25,0,207,20,0,206,23,0,206,25,0,207,255,255,255,
  165,0,205,166,0,206,167,0,208,158,0,209,154,0,208,161,0,205,165,0,205,255,255,255,72,0,200,75,0,200,
  71,0,200,70,0,200,72,0,200,255,255,255,99,0,198,102,0,199,97,0,199,95,0,198,99,0,198,255,255,255,
  136,0,197,136,0,198,133,0,199,128,0,198,130,0,197,132,0,197,132,0,195,134,0,194,136,0,197,255,255,255,
  148,0,188,144,0,189,143,0,190,144,0,191,140,0,193,144,0,196,146,0,200,134,0,204,126,0,204,130,0,205,
  125,0,206,125,0,207,149,0,212,159,0,210,168,0,210,185,0,208,184,0,207,176,0,207,177,0,205,199,0,202,
  201,0,201,200,0,200,201,0,199,207,0,197,211,0,198,212,0,197,220,0,198,229,0,195,233,0,197,236,0,196,
  253,0,196,3,1,195,5,1,194,11,1,195,31,1,190,39,1,193,48,1,193,49,1,195,47,1,196,48,1,196,
  47,1,198,49,1,198,54,1,195,59,1,195,65,1,192,70,1,192,72,1,191,74,1,192,86,1,192,90,1,190,
  94,1,192,103,1,191,107,1,192,126,1,191,129,1,191,129,1,190,132,1,192,142,1,192,146,1,194,153,1,194,
  161,1,196,172,1,197,173,1,198,171,1,200,167,1,201,164,1,203,165,1,206,168,1,206,162,1,207,159,1,209,
  171,1,212,183,1,214,183,1,219,0,0,219,0,0,214,1,0,213,12,0,213,27,0,214,45,0,214,32,0,212,
  33,0,210,28,0,209,36,0,209,41,0,208,30,0,207,27,0,205,26,0,204,35,0,205,41,0,203,41,0,202,
  43,0,202,81,0,200,83,0,201,97,0,202,98,0,202,95,0,201,93,0,199,102,0,200,110,0,200,111,0,199,
  120,0,200,122,0,199,128,0,200,138,0,199,136,0,195,137,0,192,143,0,189,149,0,187,150,0,188,148,0,188,
  255,255,255,137,0,176,140,0,177,137,0,178,130,0,176,129,0,175,133,0,176,135,0,174,137,0,176,255,255,255,
  148,0,172,149,0,173,146,0,174,145,0,173,148,0,172,255,255,255,142,1,160,145,1,160,144,1,162,143,1,163,
  141,1,160,142,1,160,255,255,255,175,1,160,177,1,161,176,1,164,170,1,167,168,1,166,168,1,165,175,1,160,
  255,255,255,177,1,154,180,1,156,182,1,156,179,1,160,178,1,161,178,1,159,176,1,158,178,1,156,175,1,152,
  177,1,154,255,255,255,25,1,127,26,1,129,25,1,129,22,1,140,20,1,141,18,1,141,17,1,136,18,1,135,
  18,1,130,22,1,128,24,1,125,25,1,127,255,255,255,139,1,127,142,1,128,143,1,133,146,1,135,151,1,142,
  151,1,149,147,1,156,143,1,158,141,1,156,140,1,157,136,1,156,135,1,154,133,1,154,133,1,152,131,1,153,
  132,1,150,130,1,153,128,1,150,125,1,148,107,1,153,105,1,152,106,1,149,104,1,145,103,1,142,104,1,142,
  103,1,140,104,1,137,104,1,138,107,1,135,112,1,134,118,1,127,119,1,127,122,1,128,124,1,125,126,1,125,
  126,1,124,129,1,125,131,1,124,131,1,125,130,1,128,135,1,132,137,1,128,138,1,123,139,1,127,255,255,255,
  116,1,122,115,1,123,116,1,121,118,1,120,120,1,120,116,1,122,255,255,255,114,1,120,112,1,121,111,1,120,
  114,1,120,255,255,255,97,1,118,99,1,118,105,1,120,99,1,120,93,1,118,94,1,117,97,1,118,255,255,255,
  150,1,117,147,1,118,145,1,117,147,1,116,148,1,117,150,1,115,150,1,117,255,255,255,123,1,114,124,1,115,
  121,1,114,121,1,113,123,1,114,255,255,255,128,1,111,128,1,113,130,1,114,133,1,112,141,1,115,144,1,117,
  144,1,119,146,1,121,148,1,123,145,1,122,141,1,119,138,1,121,134,1,120,132,1,120,133,1,119,133,1,117,
  127,1,114,127,1,115,125,1,113,127,1,113,124,1,111,126,1,110,128,1,111,255,255,255,117,1,108,115,1,110,
  111,1,110,112,1,112,115,1,111,113,1,112,115,1,117,113,1,116,114,1,115,112,1,116,112,1,113,111,1,114,
  111,1,117,110,1,117,109,1,113,111,1,109,112,1,108,117,1,108,255,255,255,121,1,109,121,1,111,120,1,110,
  120,1,108,121,1,109,255,255,255,93,1,117,89,1,115,85,1,108,81,1,104,83,1,104,91,1,110,90,1,111,
  94,1,114,93,1,117,255,255,255,108,1,108,109,1,109,108,1,109,106,1,115,104,1,115,99,1,114,97,1,109,
  98,1,108,99,1,108,107,1,102,110,1,103,107,1,106,108,1,108,255,255,255,118,1,100,117,1,103,115,1,100,
  114,1,101,113,1,102,113,1,100,117,1,99,117,1,98,118,1,100,255,255,255,63,1,102,62,1,102,62,1,98,
  63,1,99,64,1,101,63,1,102,255,255,255,109,1,99,107,1,100,109,1,97,109,1,99,255,255,255,112,1,87,
  113,1,87,114,1,89,113,1,92,115,1,93,116,1,95,115,1,94,111,1,93,112,1,92,111,1,92,111,1,90,
  112,1,87,255,255,255,131,0,86,137,0,87,133,0,88,129,0,88,132,0,87,130,0,86,131,0,86,255,255,255,
  123,0,82,129,0,85,125,0,86,126,0,85,123,0,84,120,0,82,116,0,83,119,0,82,123,0,82,255,255,255,
  112,1,82,112,1,83,111,1,82,112,1,80,113,1,79,112,1,82,255,255,255,249,0,66,252,0,67,250,0,67,
  249,0,66,255,255,255,239,0,63,238,0,65,237,0,65,235,0,63,239,0,63,255,255,255,136,1,65,135,1,67,
  130,1,69,129,1,68,124,1,69,125,1,69,124,1,72,122,1,69,126,1,67,130,1,67,131,1,64,132,1,65,
  134,1,63,135,1,60,137,1,59,137,1,61,136,1,65,255,255,255,140,1,56,142,1,56,142,1,57,139,1,59,
  137,1,58,136,1,59,135,1,59,138,1,54,140,1,56,255,255,255,69,0,51,66,0,50,63,0,48,66,0,49,
  69,0,51,255,255,255,151,0,48,151,0,49,155,0,50,155,0,53,154,0,53,154,0,52,152,0,53,151,0,52,
  148,0,52,150,0,48,152,0,47,151,0,48,255,255,255,140,1,48,141,1,50,139,1,50,138,1,52,139,1,54,
  138,1,53,138,1,54,138,1,49,137,1,47,138,1,44,140,1,48,255,255,255,212,0,46,208,0,47,209,0,45,
  208,0,44,211,0,43,213,0,43,212,0,46,255,255,255,33,0,40,31,0,40,32,0,39,34,0,40,33,0,40,
  255,255,255,216,0,38,215,0,40,218,0,39,216,0,42,222,0,46,222,0,47,213,0,49,216,0,47,214,0,46,
  215,0,46,214,0,45,216,0,44,214,0,43,214,0,42,213,0,42,212,0,41,214,0,38,216,0,38,255,255,255,
  10,0,32,14,0,33,13,0,33,10,0,32,255,255,255,116,0,30,122,0,32,119,0,32,113,0,32,115,0,30,
  116,0,30,255,255,255,202,0,29,203,0,30,197,0,32,192,0,32,193,0,31,191,0,31,193,0,30,190,0,30,
  191,0,29,195,0,30,202,0,29,255,255,255,6,0,29,10,0,28,12,0,29,9,0,30,9,0,31,5,0,30,
  2,0,30,2,0,29,0,0,29,0,0,31,0,0,26,6,0,28,6,0,29,255,255,255,103,0,26,100,0,26,
  98,0,25,99,0,25,103,0,26,255,255,255,109,0,25,109,0,26,111,0,25,113,0,28,115,0,26,115,0,25,
  119,0,25,121,0,25,120,0,27,121,0,27,118,0,29,115,0,29,113,0,31,106,0,34,104,0,38,106,0,38,
  107,0,40,119,0,43,120,0,45,122,0,47,124,0,46,122,0,43,126,0,41,124,0,38,125,0,37,125,0,34,
  130,0,34,135,0,35,135,0,38,137,0,39,141,0,36,145,0,40,144,0,41,150,0,43,152,0,46,147,0,49,
  139,0,49,133,0,53,140,0,50,142,0,50,140,0,51,141,0,53,145,0,54,146,0,53,147,0,54,140,0,57,
  139,0,56,141,0,55,138,0,55,134,0,57,134,0,59,130,0,60,132,0,60,130,0,60,128,0,62,128,0,63,
  127,0,65,127,0,62,127,0,63,126,0,63,127,0,67,121,0,72,122,0,77,122,0,79,120,0,78,117,0,73,
  111,0,73,111,0,74,110,0,74,105,0,74,102,0,75,100,0,83,102,0,86,105,0,88,108,0,87,109,0,86,
  110,0,84,114,0,84,111,0,91,118,0,91,118,0,96,120,0,99,123,0,98,126,0,99,128,0,96,132,0,95,
  133,0,95,132,0,96,132,0,99,133,0,97,135,0,95,137,0,97,144,0,97,144,0,98,150,0,103,154,0,103,
  157,0,105,159,0,108,158,0,110,161,0,110,161,0,112,162,0,111,165,0,112,166,0,113,171,0,114,176,0,116,
  178,0,119,177,0,121,173,0,126,172,0,132,170,0,137,162,0,140,160,0,145,154,0,152,151,0,153,149,0,151,
  151,0,155,148,0,157,144,0,157,143,0,160,140,0,160,141,0,161,142,0,162,140,0,163,140,0,165,138,0,166,
  137,0,167,140,0,168,135,0,172,137,0,174,133,0,175,133,0,176,128,0,173,128,0,169,129,0,167,128,0,167,
  129,0,164,130,0,164,131,0,162,129,0,163,131,0,158,130,0,155,133,0,150,134,0,134,133,0,131,127,0,128,
  123,0,119,121,0,118,120,0,116,123,0,113,121,0,113,121,0,111,126,0,105,124,0,100,123,0,99,121,0,101,
  115,0,98,113,0,94,108,0,93,104,0,90,102,0,91,93,0,88,91,0,86,90,0,82,81,0,71,80,0,71,
  80,0,73,86,0,81,86,0,82,83,0,80,83,0,78,79,0,76,80,0,75,77,0,70,73,0,68,68,0,61,
  69,0,54,68,0,51,70,0,51,70,0,52,70,0,50,64,0,48,64,0,46,56,0,39,40,0,36,35,0,38,
  36,0,35,32,0,37,33,0,38,31,0,39,26,0,42,19,0,44,27,0,40,28,0,38,22,0,38,22,0,37,
  20,0,37,17,0,35,19,0,33,24,0,32,23,0,31,18,0,31,15,0,30,19,0,29,22,0,29,16,0,26,
  29,0,23,53,0,26,63,0,24,66,0,25,68,0,24,68,0,25,72,0,25,79,0,26,81,0,26,79,0,27,
  87,0,28,88,0,27,87,0,27,88,0,26,90,0,26,96,0,27,100,0,27,101,0,26,103,0,27,103,0,28,
  105,0,26,102,0,24,104,0,22,106,0,23,108,0,24,107,0,25,109,0,25,255,255,255,80,0,21,86,0,21,
  88,0,22,88,0,21,91,0,21,92,0,23,96,0,25,94,0,25,95,0,26,89,0,26,82,0,26,78,0,25,
  77,0,24,83,0,24,76,0,24,78,0,23,74,0,23,76,0,21,80,0,21,255,255,255,127,0,21,122,0,21,
  121,0,20,122,0,20,127,0,21,255,255,255,114,0,21,115,0,21,119,0,20,121,0,22,125,0,21,129,0,23,
  132,0,23,137,0,24,138,0,25,136,0,26,144,0,28,142,0,31,137,0,29,141,0,33,136,0,32,139,0,34,
  129,0,31,124,0,31,125,0,30,130,0,30,131,0,27,123,0,24,112,0,24,111,0,24,112,0,23,110,0,23,
  110,0,22,112,0,20,115,0,20,114,0,21,255,255,255,97,0,20,101,0,20,100,0,21,102,0,21,102,0,22,
  100,0,23,95,0,21,97,0,21,96,0,20,97,0,20,255,255,255,140,1,21,135,1,20,136,1,20,140,1,21,
  255,255,255,106,0,21,103,0,22,103,0,21,103,0,20,109,0,20,106,0,21,255,255,255,73,0,23,70,0,23,
  66,0,22,69,0,20,67,0,19,71,0,19,79,0,20,73,0,23,255,255,255,106,0,18,103,0,19,102,0,18,
  106,0,18,255,255,255,141,1,18,140,1,19,134,1,19,131,1,18,134,1,17,141,1,18,255,255,255,100,0,16,
  101,0,17,100,0,18,97,0,18,95,0,18,95,0,17,100,0,16,255,255,255,88,0,17,91,0,17,90,0,18,
  81,0,19,83,0,18,78,0,18,76,0,18,79,0,17,87,0,18,85,0,17,88,0,17,255,255,255,34,1,24,
  30,1,24,27,1,22,32,1,18,39,1,17,48,1,16,35,1,19,32,1,22,34,1,24,255,255,255,104,0,16,
  111,0,18,121,0,17,122,0,18,122,0,19,107,0,19,105,0,17,101,0,16,104,0,16,255,255,255,78,0,15,
  77,0,16,70,0,17,78,0,15,255,255,255,95,1,16,103,1,17,98,1,19,115,1,21,115,1,20,119,1,20,
  124,1,23,126,1,22,135,1,23,134,1,21,136,1,21,147,1,22,151,1,23,158,1,23,161,1,25,169,1,25,
  171,1,26,173,1,26,172,1,24,182,1,25,183,1,26,183,1,31,181,1,31,183,1,34,176,1,35,172,1,37,
  170,1,36,164,1,37,162,1,39,163,1,40,162,1,43,160,1,44,160,1,45,158,1,45,156,1,48,154,1,42,
  155,1,41,164,1,35,165,1,34,160,1,36,159,1,34,156,1,35,152,1,37,153,1,38,138,1,38,129,1,43,
  133,1,44,135,1,44,137,1,46,135,1,51,133,1,53,129,1,57,126,1,57,120,1,61,122,1,65,122,1,67,
  119,1,68,118,1,65,119,1,65,116,1,63,117,1,62,112,1,62,113,1,61,113,1,60,108,1,62,108,1,63,
  109,1,64,114,1,64,110,1,67,113,1,71,112,1,73,113,1,74,113,1,76,109,1,80,106,1,82,99,1,84,
  99,1,85,97,1,83,93,1,86,98,1,94,97,1,96,93,1,99,92,1,98,86,1,94,85,1,99,90,1,103,
  91,1,108,88,1,107,86,1,102,84,1,100,85,1,96,83,1,89,81,1,91,79,1,90,79,1,88,76,1,82,
  75,1,82,74,1,83,70,1,84,70,1,85,62,1,91,62,1,97,59,1,100,54,1,90,53,1,84,50,1,84,
  45,1,79,34,1,79,33,1,77,31,1,78,27,1,76,25,1,73,23,1,73,26,1,80,26,1,78,27,1,78,
  27,1,81,30,1,81,33,1,78,33,1,80,37,1,83,35,1,85,35,1,87,32,1,89,23,1,93,17,1,95,
  16,1,89,12,1,84,11,1,81,6,1,76,7,1,74,5,1,76,4,1,74,7,1,82,9,1,83,10,1,87,
  17,1,95,16,1,96,19,1,97,26,1,95,26,1,99,21,1,107,13,1,113,11,1,117,13,1,123,14,1,128,
  12,1,130,7,1,134,7,1,139,4,1,141,3,1,145,254,0,150,245,0,153,242,0,152,242,0,149,239,0,143,
  237,0,137,234,0,130,237,0,123,235,0,116,231,0,111,231,0,105,230,0,104,227,0,105,225,0,102,218,0,104,
  209,0,104,205,0,101,200,0,95,198,0,92,200,0,88,199,0,83,202,0,78,208,0,73,209,0,70,213,0,66,
  217,0,67,222,0,65,232,0,64,234,0,65,233,0,69,243,0,73,245,0,71,246,0,70,255,0,72,2,1,71,
  5,1,72,8,1,68,8,1,65,254,0,65,252,0,62,0,1,60,5,1,59,11,1,60,15,1,59,9,1,55,
  12,1,52,7,1,53,8,1,55,5,1,56,4,1,55,5,1,54,2,1,53,254,0,58,255,0,60,252,0,61,
  250,0,60,249,0,60,249,0,61,248,0,61,249,0,64,248,0,64,248,0,65,247,0,65,244,0,61,244,0,59,
  236,0,54,235,0,55,235,0,56,243,0,61,241,0,61,241,0,62,240,0,64,239,0,61,231,0,56,228,0,57,
  224,0,57,224,0,59,221,0,60,220,0,63,217,0,65,213,0,66,212,0,65,209,0,65,209,0,57,218,0,56,
  219,0,54,214,0,50,218,0,51,218,0,49,222,0,49,226,0,45,230,0,45,231,0,44,230,0,40,233,0,39,
  233,0,41,232,0,42,233,0,44,244,0,43,246,0,43,246,0,40,249,0,40,250,0,39,249,0,38,0,1,37,
  248,0,37,246,0,36,246,0,33,251,0,30,249,0,29,247,0,30,246,0,31,242,0,33,241,0,35,243,0,37,
  241,0,38,239,0,41,236,0,42,233,0,37,230,0,39,227,0,38,226,0,34,233,0,31,238,0,27,250,0,23,
  254,0,23,2,1,24,1,1,24,2,1,25,13,1,27,14,1,28,13,1,29,5,1,29,7,1,29,7,1,31,
  9,1,32,9,1,31,9,1,30,12,1,31,13,1,31,13,1,30,15,1,29,18,1,29,18,1,28,17,1,26,
  21,1,27,20,1,28,21,1,29,30,1,26,31,1,26,29,1,27,36,1,26,37,1,27,39,1,26,37,1,25,
  38,1,25,48,1,27,49,1,26,46,1,25,46,1,23,49,1,21,53,1,21,52,1,23,53,1,24,53,1,26,
  54,1,26,51,1,29,53,1,29,56,1,27,56,1,26,54,1,25,55,1,24,53,1,23,56,1,22,55,1,21,
  57,1,22,56,1,23,57,1,23,57,1,22,59,1,22,64,1,22,62,1,20,70,1,20,69,1,19,71,1,18,
  87,1,17,92,1,15,95,1,16,255,255,255,250,0,15,247,0,15,245,0,14,250,0,15,255,255,255,103,0,15,
  100,0,15,99,0,14,103,0,15,255,255,255,92,1,14,86,1,15,89,1,13,92,1,14,255,255,255,242,0,13,
  246,0,13,243,0,14,241,0,16,236,0,15,233,0,13,242,0,13,255,255,255,251,0,12,253,0,12,252,0,13,
  243,0,12,241,0,12,245,0,11,251,0,12,255,255,255,86,1,14,80,1,13,75,1,12,81,1,11,86,1,12,
  86,1,14,255,255,255,114,0,13,115,0,13,109,0,14,103,0,13,102,0,12,104,0,11,107,0,11,114,0,13,
  255,255,255,136,0,8,144,0,9,137,0,10,140,0,10,133,0,12,126,0,13,128,0,14,123,0,16,125,0,16,
  111,0,17,113,0,16,112,0,15,116,0,15,112,0,14,116,0,13,114,0,12,120,0,12,113,0,12,108,0,10,
  123,0,8,136,0,8,255,255,255,187,0,8,195,0,9,182,0,10,205,0,11,195,0,12,198,0,12,196,0,14,
  196,0,15,197,0,16,194,0,16,196,0,17,196,0,18,195,0,18,196,0,19,191,0,20,193,0,22,190,0,22,
  193,0,24,189,0,23,189,0,24,188,0,24,193,0,24,171,0,30,168,0,33,167,0,37,163,0,36,160,0,35,
  154,0,29,154,0,28,158,0,25,153,0,25,154,0,23,157,0,24,152,0,22,153,0,21,150,0,19,145,0,17,
  136,0,17,133,0,16,138,0,15,131,0,14,140,0,13,137,0,12,146,0,10,158,0,9,166,0,10,163,0,9,
  167,0,8,187,0,8,255,255,255,
};
const int WORLD_W = 440, WORLD_H = 220;

// ----- Güneş -----
// Güneşin o anki yeri (düşük duyarlıklı formüller, yaklaşık 0,01 derece): tam altında olduğu
// noktanın enlemi (= sapma) ve boylamı.
static void sunPosition(double unixTime, double& declDeg, double& subLonDeg) {
  const double d = unixTime / 86400.0 - 10957.5;                        // J2000'den bu yana gün
  const double g = (357.529 + 0.98560028 * d) * SAT_DEG;                // ortalama ayrıklık
  const double q = 280.459 + 0.98564736 * d;                            // ortalama boylam
  const double L = (q + 1.915 * sin(g) + 0.020 * sin(2 * g)) * SAT_DEG; // ekliptik boylam
  const double e = (23.439 - 0.00000036 * d) * SAT_DEG;
  const double ra = atan2(cos(e) * sin(L), cos(L));
  declDeg = asin(sin(e) * sin(L)) / SAT_DEG;
  double eot = fmod(q - ra / SAT_DEG, 360.0);                           // zaman denklemi (derece)
  if (eot > 180.0) eot -= 360.0;
  if (eot < -180.0) eot += 360.0;
  const double utcH = fmod(unixTime, 86400.0) / 3600.0;
  subLonDeg = fmod(-(utcH - 12.0) * 15.0 - eot + 540.0, 360.0) - 180.0;
}

// O günün gün doğumu ve batımı (unix). Kutup gündüzü / gecesi: false.
static bool sunRiseSet(double unixTime, double latDeg, double lonDeg, uint32_t& rise, uint32_t& set) {
  // Bulunulan yerin güneş gününe göre (UTC gününe göre değil) o günün öğleni
  const double noonGuess = floor((unixTime + lonDeg * 240.0) / 86400.0) * 86400.0 + 43200.0 - lonDeg * 240.0;
  double decl, sub;
  sunPosition(noonGuess, decl, sub);
  double dLon = sub - lonDeg;
  while (dLon > 180.0)  dLon -= 360.0;
  while (dLon < -180.0) dLon += 360.0;
  const double noon = noonGuess + dLon * 240.0;                         // güneşin tam güneyde olduğu an (güneş saatte 15 derece batıya gider)
  const double c = (sin(-0.833 * SAT_DEG) - sin(latDeg * SAT_DEG) * sin(decl * SAT_DEG)) / (cos(latDeg * SAT_DEG) * cos(decl * SAT_DEG));
  if (c < -1.0 || c > 1.0) return false;
  const double h = acos(c) / SAT_DEG * 240.0;                           // saat açısı (saniye)
  rise = (uint32_t)(noon - h);
  set  = (uint32_t)(noon + h);
  return true;
}

// Maidenhead locator (6 hane)
static void maidenhead(double latDeg, double lonDeg, char* out) {
  double lon = lonDeg + 180.0, lat = latDeg + 90.0;
  if (lon < 0) lon = 0;
  if (lon >= 360) lon = 359.9999;
  if (lat < 0) lat = 0;
  if (lat >= 180) lat = 179.9999;
  out[0] = (char)('A' + (int)(lon / 20));
  out[1] = (char)('A' + (int)(lat / 10));
  out[2] = (char)('0' + (int)(fmod(lon, 20.0) / 2));
  out[3] = (char)('0' + (int)fmod(lat, 10.0));
  out[4] = (char)('a' + (int)(fmod(lon, 2.0) * 12));
  out[5] = (char)('a' + (int)(fmod(lat, 1.0) * 24));
  out[6] = 0;
}

// İki nokta arası büyük çember uzaklığı (km) ve ilk yön (derece)
static void greatCircle(double lat1, double lon1, double lat2, double lon2, double& km, double& bearingDeg) {
  const double p1 = lat1 * SAT_DEG, p2 = lat2 * SAT_DEG, dl = (lon2 - lon1) * SAT_DEG;
  const double a = sin((p2 - p1) / 2) * sin((p2 - p1) / 2) + cos(p1) * cos(p2) * sin(dl / 2) * sin(dl / 2);
  km = 6371.0 * 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
  bearingDeg = fmod(atan2(sin(dl) * cos(p2), cos(p1) * sin(p2) - sin(p1) * cos(p2) * cos(dl)) / SAT_DEG + 360.0, 360.0);
}

// ----- Menü -----
const int HAM_QK_X = 16, HAM_QK_W = 124;    // HAM RADIO menüsünde HOME'un solundaki QUAKES düğmesi (61_deprem.ino)
const int HAM_CT_X = 340, HAM_CT_W = 124;   // HAM RADIO menüsünde HOME'un sağındaki CONTESTS düğmesi (63_yarismalar.ino)
const int HAM_ITEMS = 7, HAM_TILES = 9;   // 5.49: yedi kutu (Miller: bir menüde en çok yedi seçenek); son iki kutu boş
enum { HM_BAND = 0, HM_RPT, HM_PROP, HM_DX, HM_ONAIR, HM_TOOLS, HM_EMG };   // HAM RADIO kutularının sırası
const int HAM_COLS = 3, HAM_X0 = 13, HAM_W = 146, HAM_DX = 154, HAM_Y0 = 50, HAM_H = 108, HAM_DY = 114;
const int TOOL_ITEMS = 7;                 // 5.49: GRID, ANTENNA/RF, REFERENCE, MORSE, DTMF, SSTV (PREFIX: DX & LOG menüsünde); 5.50: KEYER
enum { TL_GRID = 0, TL_CALC, TL_REF, TL_MORSE, TL_DTMF, TL_SSTV, TL_KEYER };
static int hamTileX(int i) { return HAM_X0 + (i % HAM_COLS) * HAM_DX; }
static int hamTileY(int i) { return HAM_Y0 + (i / HAM_COLS) * HAM_DY; }

// POTA simgesi: ağaç
static void drawPotaIcon(int cx, int cy, uint16_t c) {
  lcd.fillTriangle(cx, cy - 19, cx - 11, cy - 4, cx + 11, cy - 4, c);
  lcd.fillTriangle(cx, cy - 10, cx - 15, cy + 9, cx + 15, cy + 9, c);
  lcd.fillRect(cx - 2, cy + 9, 5, 9, c);
}

// Kutuların simgeleri; (cx, cy) simgenin ortası
static void drawHamIcon(int item, int cx, int cy, uint16_t c) {
  switch (item) {
    case 0:                                             // saat
      lcd.drawCircle(cx, cy, 18, c);
      lcd.drawCircle(cx, cy, 17, c);
      lcd.drawLine(cx, cy, cx, cy - 12, c);
      lcd.drawLine(cx, cy, cx + 9, cy + 5, c);
      lcd.fillCircle(cx, cy, 2, c);
      break;
    case 9:                                             // DX kümesi: küre ve üstünde konuşma balonu
      lcd.drawCircle(cx - 4, cy + 4, 14, c);
      lcd.drawEllipse(cx - 4, cy + 4, 6, 14, c);
      lcd.drawFastHLine(cx - 18, cy + 4, 28, c);
      lcd.fillRoundRect(cx + 4, cy - 20, 18, 12, 3, c);
      lcd.fillTriangle(cx + 7, cy - 9, cx + 13, cy - 9, cx + 6, cy - 4, c);
      break;
    case 1:                                             // işaret vericisi: nokta ve yayılan halkalar
      lcd.fillCircle(cx, cy, 4, c);
      lcd.drawCircle(cx, cy, 10, c);
      lcd.drawCircle(cx, cy, 17, c);
      break;
    case 2: {                                           // bant planı: çubuklar
      static const int8_t BAR[6] = {8, 20, 14, 28, 10, 22};
      lcd.drawFastHLine(cx - 19, cy + 16, 38, c);
      for (int k = 0; k < 6; k++) lcd.fillRect(cx - 17 + k * 6, cy + 15 - BAR[k], 4, BAR[k], c);
      break;
    }
    case 3:                                             // röle: anten direği ve dalgalar
      lcd.drawLine(cx, cy - 6, cx - 9, cy + 18, c);
      lcd.drawLine(cx, cy - 6, cx + 9, cy + 18, c);
      lcd.drawFastHLine(cx - 4, cy + 4, 9, c);
      lcd.drawFastHLine(cx - 7, cy + 12, 15, c);
      lcd.fillCircle(cx, cy - 7, 3, c);
      lcd.drawArc(cx, cy - 7, 9, 8, 300, 60, c);
      lcd.drawArc(cx, cy - 7, 9, 8, 120, 240, c);
      lcd.drawArc(cx, cy - 7, 15, 14, 310, 50, c);
      lcd.drawArc(cx, cy - 7, 15, 14, 130, 230, c);
      break;
    case 4:                                             // yayılım: güneş
      lcd.fillCircle(cx, cy, 8, c);
      for (int k = 0; k < 8; k++) {
        const float a = k * (float)M_PI / 4.0f;
        lcd.drawLine(cx + (int)lroundf(cosf(a) * 12), cy + (int)lroundf(sinf(a) * 12), cx + (int)lroundf(cosf(a) * 18), cy + (int)lroundf(sinf(a) * 18), c);
      }
      break;
    case 8: {                                           // acil durum: üçgen ve ünlem
      lcd.drawTriangle(cx, cy - 19, cx - 21, cy + 17, cx + 21, cy + 17, c);
      lcd.drawTriangle(cx, cy - 17, cx - 19, cy + 16, cx + 19, cy + 16, c);
      lcd.fillRect(cx - 2, cy - 7, 5, 13, c);
      lcd.fillRect(cx - 2, cy + 9, 5, 4, c);
      break;
    }
    case 6:                                             // defter: açık kitap
      lcd.drawRect(cx - 19, cy - 14, 19, 28, c);
      lcd.drawRect(cx, cy - 14, 19, 28, c);
      for (int k = 0; k < 4; k++) {
        lcd.drawFastHLine(cx - 15, cy - 8 + k * 6, 11, c);
        lcd.drawFastHLine(cx + 4, cy - 8 + k * 6, 11, c);
      }
      break;
    default:                                            // araçlar: hesap makinesi
      lcd.drawRoundRect(cx - 14, cy - 19, 28, 38, 3, c);
      lcd.fillRect(cx - 10, cy - 15, 20, 8, c);
      for (int r = 0; r < 3; r++)
        for (int k = 0; k < 3; k++) lcd.fillRect(cx - 10 + k * 8, cy - 3 + r * 7, 4, 4, c);
      break;
  }
}

static bool openRecentNear();             // aşağıda tanımlı (yayılım açılışları)
static void drawHam() {
  static const char* const NAMES[HAM_ITEMS] = {"BAND PLAN", "REPEATERS", "PROPAGATION", "DX & LOG", "ON AIR", "TOOLS", "EMERGENCY"};
  static const char* const HINT[HAM_ITEMS] = {"HF, 6 m, TR 2 m / 70 cm", "list, map, LOS path", "SFI, Kp, beacons, VHF", "cluster, POTA, logbook", "nets, contests, SWL", "calculators, decoders", "frequencies, quakes"};
  static const int8_t ICON[HAM_ITEMS] = {2, 3, 4, 9, -1, 5, 8};        // drawHamIcon numaraları; -1: ON AIR (dalga simgesi)
  uiTitle("HAM RADIO");
  for (int i = 0; i < HAM_TILES; i++) {
    const int x = hamTileX(i), y = hamTileY(i);
    if (i >= HAM_ITEMS) { lcd.drawRoundRect(x, y, HAM_W, HAM_H, 8, greenDim); continue; }      // boş kutu
    const bool openNow = i == HM_PROP && openRecentNear();
    const bool onAir = i == HM_ONAIR && (ctRunningNow() || ntRunningNow());   // yarışma ya da çevrim sürüyor (63_yarismalar.ino)
    const bool quake = i == HM_EMG && qkAlertActive();                         // son bir saatte deprem uyarısı (61_deprem.ino)
    const uint16_t c = (onAir || quake) ? (uint16_t)TFT_YELLOW : greenBright;
    lcd.drawRoundRect(x, y, HAM_W, HAM_H, 8, c);
    if (ICON[i] < 0) tileIcon(TI_WAVE, x + HAM_W / 2, y + 34, c);
    else             drawHamIcon(ICON[i], x + HAM_W / 2, y + 34, c);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(c, TFT_BLACK);
    lcd.drawString(NAMES[i], x + HAM_W / 2, y + 72);
    lcd.setTextSize(1);
    lcd.setTextColor((openNow || onAir || quake) ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
    lcd.drawString(openNow ? "VHF OPENING NOW" : onAir ? "ON AIR NOW" : quake ? "EARTHQUAKE ALERT" : HINT[i], x + HAM_W / 2, y + 94);
  }
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "HOME", false);
}

// ----- TOOLS: çevrimdışı hesaplayıcılar ve başvuru kartları (kutu görünümü) -----
static void drawToolIcon(int item, int cx, int cy, uint16_t c) {
  switch (item) {
    case 0:                                             // lokator ve yön: pusula gülü
      lcd.drawCircle(cx, cy, 17, c);
      lcd.fillTriangle(cx, cy - 15, cx - 5, cy, cx + 5, cy, c);
      lcd.drawTriangle(cx, cy + 15, cx - 5, cy, cx + 5, cy, c);
      lcd.drawLine(cx - 17, cy, cx - 12, cy, c);
      lcd.drawLine(cx + 12, cy, cx + 17, cy, c);
      break;
    case 1:                                             // anten: dipol ve besleme
      lcd.drawLine(cx - 20, cy - 10, cx + 20, cy - 10, c);
      lcd.drawLine(cx - 20, cy - 9, cx + 20, cy - 9, c);
      lcd.drawLine(cx, cy - 9, cx, cy + 16, c);
      lcd.drawLine(cx + 1, cy - 9, cx + 1, cy + 16, c);
      lcd.drawCircle(cx, cy - 9, 3, c);
      lcd.drawArc(cx, cy - 9, 14, 12, 200, 340, c);
      break;
    case 2:                                             // fonetik: "ABC"
    case 3:                                             // Q kodları: "QSL"
    case 4:                                             // RST: "599"
      lcd.setTextDatum(middle_center);
      lcd.setTextSize(3);
      lcd.setTextColor(c, TFT_BLACK);
      lcd.drawString(item == 2 ? "ABC" : item == 3 ? "QSL" : "599", cx, cy);
      break;
    case 5:                                             // önek: küre
      lcd.drawCircle(cx, cy, 17, c);
      lcd.drawEllipse(cx, cy, 7, 17, c);
      lcd.drawLine(cx - 17, cy, cx + 17, cy, c);
      lcd.drawLine(cx - 14, cy - 9, cx + 14, cy - 9, c);
      lcd.drawLine(cx - 14, cy + 9, cx + 14, cy + 9, c);
      break;
    case 6:                                             // Mors: nokta çizgi
      lcd.fillCircle(cx - 20, cy, 4, c);
      lcd.fillRoundRect(cx - 11, cy - 4, 18, 9, 3, c);
      lcd.fillCircle(cx + 15, cy, 4, c);
      lcd.fillRoundRect(cx - 20, cy + 10, 18, 7, 3, c);
      lcd.fillCircle(cx + 6, cy + 13, 3, c);
      break;
    case 7:                                             // DTMF: 3x4 tuş takımı
      for (int r = 0; r < 4; r++)
        for (int k = 0; k < 3; k++) lcd.fillRoundRect(cx - 16 + k * 12, cy - 19 + r * 10, 9, 7, 2, c);
      break;
    case 8:                                             // SSTV: çerçeveli resim, dağ ve güneş
      lcd.drawRect(cx - 21, cy - 16, 42, 32, c);
      lcd.fillTriangle(cx - 17, cy + 12, cx - 4, cy - 4, cx + 9, cy + 12, c);
      lcd.fillTriangle(cx + 1, cy + 12, cx + 9, cy + 2, cx + 17, cy + 12, c);
      lcd.fillCircle(cx + 11, cy - 8, 4, c);
      break;
  }
}

static void drawHamTools() {
  static const char* const NAMES[TOOL_ITEMS] = {"GRID", "ANTENNA/RF", "REFERENCE", "MORSE", "DTMF", "SSTV", "KEYER"};
  static const char* const HINT[TOOL_ITEMS] = {"distance and bearing", "lengths, dBm, SWR", "phonetic, Q codes, RST", "trainer and decoder", "keypad and decoder", "RX / gallery / TX", "CW and voice memories"};
  static const int8_t ICON[TOOL_ITEMS] = {0, 1, 2, 6, 7, 8, -1};       // drawToolIcon numaraları (eski dokuz kutunun simgeleri); -1: KEYER (hoparlör simgesi)
  uiTitle("HAM TOOLS");
  for (int i = 0; i < HAM_TILES; i++) {
    const int x = hamTileX(i), y = hamTileY(i);
    if (i >= TOOL_ITEMS) { lcd.drawRoundRect(x, y, HAM_W, HAM_H, 8, greenDim); continue; }     // boş kutu
    lcd.drawRoundRect(x, y, HAM_W, HAM_H, 8, greenBright);
    if (ICON[i] < 0) tileIcon(TI_SOUND, x + HAM_W / 2, y + 34, greenBright);
    else             drawToolIcon(ICON[i], x + HAM_W / 2, y + 34, greenBright);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString(NAMES[i], x + HAM_W / 2, y + 72);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(HINT[i], x + HAM_W / 2, y + 94);
  }
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

// Lokator (4 ya da 6 karakter, ör. KN41 ya da KM68ab) -> karenin ortası. Geçersizse false.
static bool gridToLatLon(const char* g, double& lat, double& lon) {
  const size_t n = strlen(g);
  if (n != 4 && n != 6) return false;
  const int a = toupper((unsigned char)g[0]) - 'A', b = toupper((unsigned char)g[1]) - 'A';
  if (a < 0 || a > 17 || b < 0 || b > 17 || !isdigit((unsigned char)g[2]) || !isdigit((unsigned char)g[3])) return false;
  lon = a * 20.0 - 180.0 + (g[2] - '0') * 2.0;
  lat = b * 10.0 - 90.0 + (g[3] - '0') * 1.0;
  if (n == 6) {
    const int c = toupper((unsigned char)g[4]) - 'A', d = toupper((unsigned char)g[5]) - 'A';
    if (c < 0 || c > 23 || d < 0 || d > 23) return false;
    lon += (c + 0.5) * (2.0 / 24.0);
    lat += (d + 0.5) * (1.0 / 24.0);
  } else {
    lon += 1.0;
    lat += 0.5;
  }
  return true;
}

static char gridTarget[8] = "";

static void drawHamGrid() {
  char buf[64], loc[8];
  uiTitle("GRID & BEARING");
  maidenhead(homeLat, homeLon, loc);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("YOUR LOCATOR (from the LOCATION setting)", 240, 54);
  lcd.setTextSize(3);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(loc, 240, 68);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.4f %c  %.4f %c  -  %.16s", fabs(homeLat), homeLat >= 0 ? 'N' : 'S', fabs(homeLon), homeLon >= 0 ? 'E' : 'W', homeName);
  lcd.drawString(buf, 240, 98);
  snprintf(buf, sizeof(buf), "%s >", gridTarget[0] ? gridTarget : "TAP TO ENTER");
  drawValueRow(2, "TARGET LOCATOR", buf);
  double tlat, tlon;
  if (!gridTarget[0] || !gridToLatLon(gridTarget, tlat, tlon)) {
    uiCenterText("Enter a 4 or 6 character locator,", 250, greenDim);
    uiCenterText("e.g. JO62 or KM68ab.", 276, greenDim);
  } else {
    double km, brg;
    greatCircle(homeLat, homeLon, tlat, tlon, km, brg);
    const double lpKm = 2.0 * M_PI * 6371.0 - km, lpBrg = fmod(brg + 180.0, 360.0);
    double backKm, backBrg;
    greatCircle(tlat, tlon, homeLat, homeLon, backKm, backBrg);
    lcd.setTextDatum(top_center);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("SHORT PATH", 240, 214);
    lcd.setTextSize(3);
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.0f km  %03d %s", km, ((int)lround(brg)) % 360, compass16((float)brg));
    lcd.drawString(buf, 240, 228);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("LONG PATH", 240, 268);
    lcd.setTextSize(3);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.0f km  %03d %s", lpKm, ((int)lround(lpBrg)) % 360, compass16((float)lpBrg));
    lcd.drawString(buf, 240, 282);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "centre of %s: %.3f %c  %.3f %c  -  %.0f miles", gridTarget, fabs(tlat), tlat >= 0 ? 'N' : 'S', fabs(tlon), tlon >= 0 ? 'E' : 'W', km * 0.621371);
    lcd.drawString(buf, 240, 326);
    snprintf(buf, sizeof(buf), "bearing from there back to you: %03d %s", ((int)lround(backBrg)) % 360, compass16((float)backBrg));
    lcd.drawString(buf, 240, 342);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("bearings are true (not magnetic), measured to the centre of the square", 240, 366);
  }
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

// Anten ve RF hesaplayıcı: üç giriş (frekans, güç, SWR), sonuçlar altta
static double calcFreqMHz = 145.000, calcPowerW = 5.0, calcSwr = 1.5;

static void calcFmtLen(char* buf, size_t n, double metres) {
  if (metres >= 10.0)     snprintf(buf, n, "%.2f m", metres);
  else if (metres >= 1.0) snprintf(buf, n, "%.3f m", metres);
  else                    snprintf(buf, n, "%.1f cm", metres * 100.0);
}

static void drawHamCalc() {
  char buf[120], a[16], b[16];
  uiTitle("ANTENNA & RF CALCULATOR");
  snprintf(buf, sizeof(buf), "%.3f MHz >", calcFreqMHz);
  drawValueRow(0, "FREQUENCY", buf);
  if (calcPowerW >= 1.0) snprintf(buf, sizeof(buf), "%.4g W >", calcPowerW); else snprintf(buf, sizeof(buf), "%.4g mW >", calcPowerW * 1000.0);
  drawValueRow(1, "POWER", buf);
  snprintf(buf, sizeof(buf), "%.2f : 1 >", calcSwr);
  drawValueRow(2, "SWR", buf);

  const double lambda = 299.792458 / calcFreqMHz, K = 0.95;              // K: tel antenlerde uç etkisi için kısaltma katsayısı
  int y = SET_Y0 + 3 * SET_DY + 2;
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("ANTENNA LENGTHS (5 % shorter for end effect - trim for best SWR)", 12, y);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  calcFmtLen(a, sizeof(a), lambda);
  snprintf(buf, sizeof(buf), "wavelength    %s", a);
  lcd.drawString(buf, 18, y + 14);
  calcFmtLen(a, sizeof(a), K * lambda / 2.0);
  calcFmtLen(b, sizeof(b), K * lambda / 4.0);
  snprintf(buf, sizeof(buf), "1/2 dipole    %s", a);
  lcd.drawString(buf, 18, y + 36);
  snprintf(buf, sizeof(buf), "1/4 vertical  %s", b);
  lcd.drawString(buf, 18, y + 58);
  calcFmtLen(a, sizeof(a), K * lambda * 0.625);
  snprintf(buf, sizeof(buf), "5/8 vertical  %s", a);
  lcd.drawString(buf, 18, y + 80);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), "(each dipole leg = the 1/4 vertical length: %s)", b);
  lcd.drawString(buf, 18, y + 102);

  const double dbm = 10.0 * log10(calcPowerW * 1000.0);
  const double g = (calcSwr - 1.0) / (calcSwr + 1.0), refl = g * g;
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("POWER AND SWR", 12, y + 120);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.1f dBm = %.1f dBW", dbm, dbm - 30.0);
  lcd.drawString(buf, 18, y + 134);
  if (calcSwr <= 1.0001) snprintf(buf, sizeof(buf), "perfect match, nothing reflected");
  else                   snprintf(buf, sizeof(buf), "return loss %.1f dB, %.1f %% back", -20.0 * log10(g), refl * 100.0);
  lcd.drawString(buf, 18, y + 156);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(buf, sizeof(buf), "of %.4g W: %.3g W refl, %.4g W fwd, loss %.2f dB", calcPowerW, calcPowerW * refl, calcPowerW * (1.0 - refl), calcSwr <= 1.0001 ? 0.0 : -10.0 * log10(1.0 - refl));
  lcd.drawString(buf, 18, y + 178);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

// "145.5" ya da "145,5" -> sayı; aralık dışındaysa false
static bool calcParse(const char* text, double lo, double hi, double& out) {
  char tmp[24];
  snprintf(tmp, sizeof(tmp), "%.23s", text);
  for (char* c = tmp; *c; c++) if (*c == ',') *c = '.';
  char* end = nullptr;
  const double v = strtod(tmp, &end);
  if (end == tmp || *end != 0 || !(v >= lo && v <= hi)) return false;
  out = v;
  return true;
}

// Klavyeden dönüş: lokator ve hesaplayıcı girişleri
static void toolsKeyboardDone(bool ok) {
  if (kbPurpose == KB_GRID) {
    if (ok && kbText[0]) {
      double la, lo;
      if (!gridToLatLon(kbText, la, lo)) { kbShowError("INVALID: e.g. JO62 or KM68ab"); return; }
      snprintf(gridTarget, sizeof(gridTarget), "%.6s", kbText);
      for (int i = 0; i < 4 && gridTarget[i]; i++) gridTarget[i] = (char)toupper((unsigned char)gridTarget[i]);
      for (int i = 4; i < 6 && gridTarget[i]; i++) gridTarget[i] = (char)tolower((unsigned char)gridTarget[i]);
    }
    showScreen(SCR_HAM_GRID);
    return;
  }
  if (ok && kbText[0]) {
    bool good = false;
    if (kbPurpose == KB_CALC_FREQ)      { good = calcParse(kbText, 0.1, 30000.0, calcFreqMHz); if (!good) { kbShowError("INVALID: 0.1 .. 30000 MHz"); return; } }
    else if (kbPurpose == KB_CALC_PWR)  { good = calcParse(kbText, 0.000001, 100000.0, calcPowerW); if (!good) { kbShowError("INVALID: WATTS, e.g. 5 or 0.5"); return; } }
    else                                { good = calcParse(kbText, 1.0, 99.0, calcSwr); if (!good) { kbShowError("INVALID: 1.0 .. 99"); return; } }
  }
  showScreen(SCR_HAM_CALC);
}

// Başvuru kartları: 0 fonetik alfabe, 1 Q kodları, 2 RST
static int refPage = 0;

static void drawHamRef() {
  static const char* const PHON[26] = {"Alfa", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot", "Golf", "Hotel", "India", "Juliett", "Kilo", "Lima", "Mike",
                                       "November", "Oscar", "Papa", "Quebec", "Romeo", "Sierra", "Tango", "Uniform", "Victor", "Whiskey", "X-ray", "Yankee", "Zulu"};
  static const char* const QC[16][2] = {{"QRG", "exact frequency"}, {"QRL", "the frequency is in use / are you busy?"}, {"QRM", "interference from other stations"}, {"QRN", "static, atmospheric noise"},
    {"QRO", "increase power"}, {"QRP", "reduce power / low power operation"}, {"QRT", "stop transmitting, closing down"}, {"QRV", "ready"},
    {"QRX", "stand by, wait"}, {"QRZ", "who is calling me?"}, {"QSB", "the signal is fading"}, {"QSL", "confirmed, I acknowledge receipt"},
    {"QSO", "a contact"}, {"QSY", "change frequency"}, {"QTH", "location"}, {"QTR", "exact time"}};
  static const char* const RS_R[5] = {"1  unreadable", "2  barely readable", "3  readable with difficulty", "4  readable, almost no difficulty", "5  perfectly readable"};
  static const char* const RS_S[9] = {"1  faint, barely perceptible", "2  very weak", "3  weak", "4  fair", "5  fairly good", "6  good", "7  moderately strong", "8  strong", "9  extremely strong"};
  char buf[32];
  uiTitle(refPage == 0 ? "PHONETIC ALPHABET" : refPage == 1 ? "Q CODES" : "RST REPORT");
  lcd.setTextDatum(top_left);
  if (refPage == 0) {
    lcd.setTextSize(2);
    for (int i = 0; i < 26; i++) {
      const int x = i < 13 ? 40 : 260, y = 56 + (i % 13) * 25;
      snprintf(buf, sizeof(buf), "%c", 'A' + i);
      lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
      lcd.drawString(buf, x, y);
      lcd.setTextColor(greenBright, TFT_BLACK);
      lcd.drawString(PHON[i], x + 30, y);
    }
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.setTextDatum(top_center);
    lcd.drawString("ITU / NATO spelling alphabet", 240, 386);
  } else if (refPage == 1) {
    for (int i = 0; i < 16; i++) {
      const int y = 54 + i * 21;
      lcd.setTextSize(2);
      lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
      lcd.drawString(QC[i][0], 22, y);
      lcd.setTextSize(1);
      lcd.setTextColor(greenBright, TFT_BLACK);
      lcd.drawString(QC[i][1], 80, y + 4);
    }
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.setTextDatum(top_center);
    lcd.drawString("followed by a question mark the code is a question", 240, 390);
  } else {
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString("R  READABILITY", 18, 54);
    lcd.drawString("S  STRENGTH", 18, 166);
    lcd.drawString("T  TONE (CW)", 250, 166);
    lcd.setTextSize(1);
    lcd.setTextColor(greenBright, TFT_BLACK);
    for (int i = 0; i < 5; i++) lcd.drawString(RS_R[i], 26, 78 + i * 15);
    for (int i = 0; i < 9; i++) lcd.drawString(RS_S[i], 26, 190 + i * 15);
    lcd.drawString("1  very rough, hissing note", 258, 190);
    lcd.drawString("3  rough, low-pitched AC note", 258, 205);
    lcd.drawString("5  musically modulated note", 258, 220);
    lcd.drawString("7  near pure, trace of ripple", 258, 235);
    lcd.drawString("9  perfect, pure tone", 258, 250);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString("voice: R and S only, e.g. 59", 258, 280);
    lcd.drawString("CW and digital: RST, e.g. 599", 258, 295);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.setTextDatum(top_center);
    lcd.drawString("S9 on a calibrated meter is 50 microvolts at the receiver input (HF)", 240, 340);
  }
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
}

// ----- İstasyon saati -----
const int HC_MAP_X = 20, HC_MAP_Y = 172;                // 440 x 220 harita
static uint32_t clockLastMapMin = 0;

static void drawHamClockSunLine(time_t now) {
  char buf[112];
  uint32_t rise = 0, set = 0;
  lcd.fillRect(10, 142, 460, 22, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  if (now > 1700000000 && sunRiseSet((double)now, homeLat, homeLon, rise, set)) {
    const time_t tr = (time_t)rise, ts = (time_t)set;
    struct tm r, s;
    localtime_r(&tr, &r);
    localtime_r(&ts, &s);
    snprintf(buf, sizeof(buf), "SUN %02d:%02d - %02d:%02d  DAY %luh%02lum", r.tm_hour, r.tm_min, s.tm_hour, s.tm_min, (unsigned long)((set - rise) / 3600), (unsigned long)(((set - rise) / 60) % 60));
  } else {
    snprintf(buf, sizeof(buf), now > 1700000000 ? "SUN: no sunrise or sunset today" : "waiting for the clock (NTP/GPS)");
  }
  lcd.drawString(buf, 240, 144);
}

// Dünya haritasının tabanı: gece tarafı, kara sınırları, ekvator, güneşin tepede olduğu nokta, kendi yerimiz.
// (STATION CLOCK ve uydu haritası ortak kullanır; x0, y0 haritanın sol üst köşesi, 440 x 220)
static void worldMapBase(int x0, int y0, double now) {
  lcd.fillRect(x0, y0, WORLD_W, WORLD_H, TFT_BLACK);
  double decl, subLon;
  sunPosition(now, decl, subLon);
  if (fabs(decl) < 0.1) decl = decl < 0 ? -0.1 : 0.1;                   // (ekinoksta sıfıra bölmemek için)
  // Gece tarafı: her sütunda gece-gündüz çizgisinin enlemi bulunur, gece kalan parça koyu boyanır
  const uint16_t night = uiRgb(0, 28, 60);
  for (int x = 0; x < WORLD_W; x++) {
    const double lon = (x + 0.5) * 360.0 / WORLD_W - 180.0;
    const double latT = atan(-cos((lon - subLon) * SAT_DEG) / tan(decl * SAT_DEG)) / SAT_DEG;
    int yT = (int)lround((90.0 - latT) * WORLD_H / 180.0);
    if (yT < 0) yT = 0;
    if (yT > WORLD_H) yT = WORLD_H;
    if (decl > 0) { if (yT < WORLD_H) lcd.drawFastVLine(x0 + x, y0 + yT, WORLD_H - yT, night); }      // kuzey yazı: gece çizginin güneyinde
    else          { if (yT > 0)       lcd.drawFastVLine(x0 + x, y0, yT, night); }
  }
  // Kara sınırları
  int px = -1, py = -1;
  for (size_t i = 0; i + 2 < sizeof(WORLD_OUTLINE); i += 3) {
    const int x = pgm_read_byte(&WORLD_OUTLINE[i]) | (pgm_read_byte(&WORLD_OUTLINE[i + 1]) << 8), y = pgm_read_byte(&WORLD_OUTLINE[i + 2]);
    if (y == 255) { px = -1; continue; }
    if (px >= 0 && abs(x - px) < WORLD_W / 2) lcd.drawLine(x0 + px, y0 + py, x0 + x, y0 + y, green);
    px = x;
    py = y;
  }
  lcd.drawFastHLine(x0, y0 + WORLD_H / 2, WORLD_W, greenDark);     // ekvator
  lcd.drawRect(x0 - 1, y0 - 1, WORLD_W + 2, WORLD_H + 2, greenDim);
  // Güneşin tam tepede olduğu nokta ve kendi yerimiz
  const int sx = x0 + (int)((subLon + 180.0) * WORLD_W / 360.0), sy = y0 + (int)((90.0 - decl) * WORLD_H / 180.0);
  lcd.fillCircle(sx, sy, 5, TFT_YELLOW);
  const int hx = x0 + (int)((homeLon + 180.0) * WORLD_W / 360.0), hy = y0 + (int)((90.0 - homeLat) * WORLD_H / 180.0);
  lcd.drawCircle(hx, hy, 4, TFT_WHITE);
  lcd.drawFastHLine(hx - 7, hy, 15, TFT_WHITE);
  lcd.drawFastVLine(hx, hy - 7, 15, TFT_WHITE);
}


static void drawHamClockMap() {
  const time_t nowT = time(nullptr);
  lcd.fillRect(HC_MAP_X, HC_MAP_Y, WORLD_W, WORLD_H, TFT_BLACK);
  lcd.drawRect(HC_MAP_X - 1, HC_MAP_Y - 1, WORLD_W + 2, WORLD_H + 2, greenDim);
  if (nowT < 1700000000) {
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString("WAITING FOR TIME SYNC", HC_MAP_X + WORLD_W / 2, HC_MAP_Y + WORLD_H / 2);
    return;
  }
  worldMapBase(HC_MAP_X, HC_MAP_Y, (double)nowT);
  issDrawOnMap(HC_MAP_X, HC_MAP_Y, (uint32_t)nowT);     // ISS'in yeri ve yer izi (62_gunun_bilgisi.ino)
}

// Saniyede bir yenilenen bölüm: saatler; harita dakikada bir
static void drawHamClockTick() {
  char buf[64];
  const time_t t = time(nullptr);
  const bool valid = t > 1700000000;
  struct tm u, l;
  gmtime_r(&t, &u);
  localtime_r(&t, &l);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(4);
  lcd.setTextPadding(200);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  if (valid) snprintf(buf, sizeof(buf), "%02d:%02d:%02d", u.tm_hour, u.tm_min, u.tm_sec); else snprintf(buf, sizeof(buf), "--:--:--");
  lcd.drawString(buf, 125, 66);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  if (valid) snprintf(buf, sizeof(buf), "%02d:%02d:%02d", l.tm_hour, l.tm_min, l.tm_sec); else snprintf(buf, sizeof(buf), "--:--:--");
  lcd.drawString(buf, 355, 66);
  lcd.setTextSize(1);
  lcd.setTextPadding(200);
  lcd.setTextColor(green, TFT_BLACK);
  if (valid) snprintf(buf, sizeof(buf), "%04d-%02d-%02d  day %d", u.tm_year + 1900, u.tm_mon + 1, u.tm_mday, u.tm_yday + 1); else buf[0] = 0;
  lcd.drawString(buf, 125, 102);
  if (valid) snprintf(buf, sizeof(buf), "%02d.%02d.%04d", l.tm_mday, l.tm_mon + 1, l.tm_year + 1900); else buf[0] = 0;
  lcd.drawString(buf, 355, 102);
  lcd.setTextPadding(0);
  if (valid && (uint32_t)(t / 60) != clockLastMapMin) {
    const bool firstSync = (clockLastMapMin == 0);
    clockLastMapMin = (uint32_t)(t / 60);
    if (firstSync) drawHamClockSunLine(t);
    drawHamClockMap();
    tipDrawClock();                                     // günün bilgisi / hatırlatma (62_gunun_bilgisi.ino)
  }
}

static void drawHamClock() {
  char buf[112], loc[8];
  uiTitle("STATION CLOCK");
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("UTC", 125, 52);
  lcd.drawString("LOCAL", 355, 52);
  maidenhead(homeLat, homeLon, loc);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%s  %s  %.14s", cfgCall[0] ? cfgCall : "-", loc, homeName);
  lcd.drawString(buf, 240, 120);
  const time_t now = time(nullptr);
  drawHamClockSunLine(now);
  clockLastMapMin = (now > 1700000000) ? (uint32_t)(now / 60) : 0;
  drawHamClockMap();
  tipDrawClock();
  drawHamClockTick();
  fcClockLine();                                        // hava ya da harita açıklaması (76_hava.ino)
  uiButton(SET_BACK_X, 410, SET_BACK_W, 56, "BACK", false);
  uiButton(STN_WX_X, 410, STN_BTN_W, 56, "WEATHER", false);       // 5.49: STATION = saat + hava + GPS
  uiButton(STN_GPS_X, 410, STN_BTN_W, 56, "GPS", false);
}

// ----- NCDXF / IARU işaret istasyonları -----
// 18 istasyon beş bantta sırayla 10'ar saniye yayın yapar; tur üç dakikada tamamlanır. Çizelge
// UTC saatine bağlıdır: 14.100'de sıra 0. saniyede 4U1UN ile başlar, sonraki her bantta aynı
// istasyon 10 saniye sonra çıkar. Koordinatlar yaklaşıktır (uzaklık ve yön için). Bazı
// istasyonlar zaman zaman yayında olmayabilir; cihaz bunu bilemez.
static const NcdxfBeacon NCDXF[18] = {
  {"4U1UN",  "New York",     40.75f,  -73.97f}, {"VE8AT",  "N. Canada",    79.99f,  -85.94f}, {"W6WX",   "California",   37.15f, -121.90f},
  {"KH6RS",  "Hawaii",       20.75f, -156.43f}, {"ZL6B",   "New Zealand", -41.05f,  175.60f}, {"VK6RBP", "Australia", -32.11f,  116.05f},
  {"JA2IGY", "Japan",        34.45f,  136.78f}, {"RR9O",   "Novosibirsk",  54.98f,   82.90f}, {"VR2B",   "Hong Kong",    22.27f,  114.15f},
  {"4S7B",   "Sri Lanka",     6.90f,   79.87f}, {"ZS6DN",  "S. Africa",-25.90f,   28.27f}, {"5Z4B",   "Kenya",        -3.63f,   39.85f},
  {"4X6TU",  "Israel",       32.11f,   34.80f}, {"OH2B",   "Finland",      60.25f,   24.00f}, {"CS3B",   "Madeira",      32.75f,  -16.90f},
  {"LU4AA",  "Argentina",   -34.62f,  -58.35f}, {"OA4B",   "Peru",        -12.07f,  -76.95f}, {"YV5B",   "Venezuela",     9.10f,  -67.83f},
};
static const char* const NCDXF_BANDS[5] = {"14.100", "18.110", "21.150", "24.930", "28.200"};
const int HB_Y0 = 92, HB_H = 17;
static int hamBeaconSlot = -1;

static void drawHamBeaconRows() {
  char buf[48];
  const time_t t = time(nullptr);
  const int slot = (int)((t % 180) / 10);
  hamBeaconSlot = slot;
  lcd.setTextSize(2);
  for (int i = 0; i < 18; i++) {
    const int band = (slot - i + 18) % 18;                              // bu istasyon şu an hangi bantta (0-4), değilse yayında değil
    const int y = HB_Y0 + i * HB_H;
    const bool on = band < 5;
    double km, brg;
    greatCircle(homeLat, homeLon, NCDXF[i].lat, NCDXF[i].lon, km, brg);
    lcd.fillRect(15, y - 1, 450, HB_H, on ? greenDark : (uint16_t)TFT_BLACK);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(on ? (uint16_t)TFT_YELLOW : green, on ? greenDark : (uint16_t)TFT_BLACK);
    snprintf(buf, sizeof(buf), "%-6s %-11.11s%6dkm %03d", NCDXF[i].call, NCDXF[i].place, (int)(lround(km / 100.0) * 100), ((int)lround(brg)) % 360);
    lcd.drawString(buf, 18, y);
    if (on) { lcd.setTextDatum(top_right); lcd.drawString(NCDXF_BANDS[band], 462, y); }
  }
}

static void drawHamBeaconTick() {
  char buf[64];
  const time_t t = time(nullptr);
  if (t < 1700000000) return;
  if ((int)((t % 180) / 10) != hamBeaconSlot) drawHamBeaconRows();
  struct tm u;
  gmtime_r(&t, &u);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextPadding(440);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  snprintf(buf, sizeof(buf), "UTC %02d:%02d:%02d   next in %2d s", u.tm_hour, u.tm_min, u.tm_sec, (int)(10 - t % 10));
  lcd.drawString(buf, 240, 52);
  lcd.setTextPadding(0);
}

static void drawHamBeacons() {
  uiTitle("BEACONS (NCDXF/IARU)");
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("CALL    PLACE                    DISTANCE  BEARING         ON AIR NOW (MHz)", 18, 78);
  if (time(nullptr) < 1700000000) {
    lcd.setTextSize(2);
    lcd.setTextDatum(middle_center);
    lcd.drawString("Waiting for the clock (needs WiFi)", 240, 220);
  } else {
    drawHamBeaconRows();
    drawHamBeaconTick();
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("10 s per band at 100, 10, 1 and 0.1 W - some may be off the air", 240, 400);
  uiButton(SET_BACK_X, 412, SET_BACK_W, 54, "BACK", false);
}

// ----- Bant planı: Türkiye VHF 144-146 ve UHF 430-440 MHz (kanallarıyla) -----
// Kaynak: TA3UFS Fırat Soygül, "Türkiye Amatör Radyo Bandı Planı" v2024.02.28 (GNU GPLv3),
// github.com/firatsoygul/TurkiyeAmatorRadyoBandiPlani. O planın dayanakları: BTK MFP (01.02.2019),
// FTM Yönetmeliği ve Teknik Ölçütler Kararı, IARU R1 VHF Handbook v9.01. Burada yalnızca frekans
// bilgisi kullanıldı; bağlayıcı olan yürürlükteki mevzuattır.

static const BandSeg VHF_SEGS[] = {
  {144000000, 144025000, BK_SAT,     "SATELLITE (downlink only)",  "all modes",               "2.7 kHz"},
  {144025000, 144100000, BK_WEAK,    "CW / METEOR SCATTER",        "CW",                      "500 Hz"},
  {144100000, 144150000, BK_WEAK,    "EARTH-MOON-EARTH (EME)",     "CW, MGM",                 "500 Hz"},
  {144150000, 144400000, BK_WEAK,    "METEOR SCATTER / DX SSB",    "CW, MGM, SSB",            "2.7 kHz"},
  {144400000, 144490000, BK_BEACON,  "BEACONS",                    "CW, MGM",                 "500 Hz"},
  {144490000, 144500000, BK_BEACON,  "EXPERIMENTAL MGM / WSPR",    "CW, MGM",                 "500 Hz"},
  {144500000, 144795000, BK_ALL,     "ALL MODES",                  "analog, digital",         "20 kHz"},
  {144795000, 144975000, BK_DIGI,    "DIGITAL / APRS / ECHOLINK",  "MGM, EchoLink",           "12 kHz"},
  {144975000, 145194000, BK_RPT_IN,  "REPEATER INPUT",             "FM, digital voice",       "12 kHz"},
  {145194000, 145206000, BK_SPACE,   "SPACE STATIONS (ISS)",       "FM, digital voice",       "12 kHz"},
  {145206000, 145600000, BK_SIMPLEX, "SIMPLEX",                    "FM, digital voice",       "12 kHz"},
  {145600000, 145794000, BK_RPT_OUT, "REPEATER OUTPUT",            "FM, digital voice",       "12 kHz"},
  {145794000, 145806000, BK_SPACE,   "SPACE STATIONS",             "FM, digital voice",       "12 kHz"},
  {145806000, 146000000, BK_SAT,     "SATELLITE",                  "all modes",               "12 kHz"},
};
static const BandSpot VHF_SPOTS[] = {
  {144050000, "CW calling"}, {144100000, "random meteor scatter"}, {144110000, "EME MGM, from here"}, {144160000, "EME MGM, up to here"},
  {144174000, "FT8 calling"}, {144195000, "random MS SSB, from"}, {144200000, "MS SSB calling"}, {144205000, "random MS SSB, to"},
  {144300000, "SSB calling"}, {144360000, "MSK144 calling"}, {144370000, "FSK441 calling"},
  {144500000, "SSTV, fax"}, {144600000, "data (MGM)"}, {144630000, "linear transponder SSB, from"}, {144690000, "linear transponder SSB, to"}, {144750000, "ATV"},
  {144800000, "APRS"}, {144850000, "EchoLink, from here"}, {144975000, "EchoLink, up to here"},
  {145200000, "simplex (ISS)"},
  {145237500, "internet voice gateway"}, {145287500, "internet voice gateway"}, {145337500, "internet voice gateway"},
  {145375000, "digital voice calling"}, {145387500, "digital voice calling"}, {145400000, "digital voice calling"}, {145412500, "digital voice calling"}, {145425000, "digital voice calling"},
  {145500000, "FM calling"},
  {145800000, "split channel (ISS)"},
};
static const BandSeg UHF_SEGS[] = {
  {430000000, 430200000, BK_CLOSED,  "CLOSED",                     "-",                       "-"},
  {430200000, 430700000, BK_RPT_IN,  "RPT INPUT (grey in plan)", "-",          "-"},
  {430700000, 431550000, BK_CLOSED,  "CLOSED",                     "-",                       "-"},
  {431550000, 431825000, BK_RPT_IN,  "REPEATER INPUT",             "FM, digital voice",       "12 kHz"},
  {431825000, 432000000, BK_CLOSED,  "CLOSED",                     "-",                       "-"},
  {432000000, 432025000, BK_WEAK,    "EARTH-MOON-EARTH (EME)",     "CW",                      "500 Hz"},
  {432025000, 432100000, BK_WEAK,    "METEOR SCATTER / EME",       "CW, MGM",                 "500 Hz"},
  {432100000, 432400000, BK_WEAK,    "METEOR SCATTER / DX SSB",    "CW, MGM, SSB",            "2.7 kHz"},
  {432400000, 432490000, BK_BEACON,  "BEACONS",                    "CW, MGM",                 "500 Hz"},
  {432500000, 432975000, BK_ALL,     "ALL MODES",                  "analog, digital",         "12 kHz"},
  {432975000, 433400000, BK_CLOSED,  "CLOSED",                     "-",                       "-"},
  {433400000, 433575000, BK_SIMPLEX, "SIMPLEX",                    "FM, digital voice, EchoLink", "12 kHz"},
  {433575000, 435000000, BK_CLOSED,  "CLOSED",                     "-",                       "-"},
  {435000000, 437975000, BK_SAT,     "SATELLITE",                  "all modes",               "20 kHz"},
  {437975000, 439150000, BK_CLOSED,  "CLOSED",                     "-",                       "-"},
  {439150000, 439425000, BK_RPT_OUT, "REPEATER OUTPUT",            "FM, digital voice",       "12 kHz"},
  {439425000, 440000000, BK_CLOSED,  "CLOSED",                     "-",                       "-"},
};
static const BandSpot UHF_SPOTS[] = {
  {432065000, "FT8 calling"}, {432200000, "SSB calling"}, {432300000, "MSK144 calling"}, {432370000, "FSK441 calling"},
  {432500000, "APRS"}, {432600000, "RTTY"}, {432700000, "fax"},
  {433450000, "digital voice calling"}, {433500000, "FM calling"},
};
// ----- Bant planı: IARU Bölge 1, HF (2200 m - 10 m) ve 6 m -----
// Kaynak: IARU Region 1 HF Band Plan (16 Ekim 2020'de kabul edildi) ve IARU R1 VHF Managers Handbook v10.03
// (50 MHz). Bunlar tavsiyedir; bağlayıcı olan BTK'nın frekans tahsisleri ve lisans sınıfıdır.
static const BandSeg B2200_SEGS[] = {
  {135700, 137800, BK_CW,    "CW / NARROW DIGITAL",       "CW, narrow digital",      "200 Hz"},
};
static const BandSpot B2200_SPOTS[] = { {136000, "WSPR / narrow digital"}, {137500, "QRSS (very slow CW)"} };
static const BandSeg B630_SEGS[] = {
  {472000, 475000, BK_CW,    "CW ONLY",                   "CW",                      "200 Hz"},
  {475000, 479000, BK_DIGI,  "CW / DIGITAL MODES",        "CW, digital",             "500 Hz"},
};
static const BandSpot B630_SPOTS[] = { {474200, "FT8 / WSPR"} };
static const BandSeg B160_SEGS[] = {
  {1810000, 1838000, BK_CW,    "CW",                        "CW",                      "200 Hz"},
  {1838000, 1840000, BK_DIGI,  "NARROW DIGITAL MODES",      "narrow digital",          "500 Hz"},
  {1840000, 1843000, BK_ALL,   "ALL MODES / DIGITAL",       "all modes, digital",      "2.7 kHz"},
  {1843000, 2000000, BK_PHONE, "ALL MODES (SSB)",           "SSB, all modes",          "2.7 kHz"},
};
static const BandSpot B160_SPOTS[] = { {1836000, "QRP CW centre"}, {1840000, "FT8"} };
static const BandSeg B80_SEGS[] = {
  {3500000, 3510000, BK_CW,    "CW - DX PRIORITY",          "CW",                      "200 Hz"},
  {3510000, 3560000, BK_CW,    "CW - CONTEST PREFERRED",    "CW",                      "200 Hz"},
  {3560000, 3570000, BK_CW,    "CW",                        "CW",                      "200 Hz"},
  {3570000, 3600000, BK_DIGI,  "NARROW DIGITAL MODES",      "narrow digital",          "500 Hz"},
  {3600000, 3620000, BK_ALL,   "ALL MODES / DIGITAL",       "all modes, digital",      "2.7 kHz"},
  {3620000, 3650000, BK_PHONE, "SSB - CONTEST PREFERRED",   "SSB, all modes",          "2.7 kHz"},
  {3650000, 3700000, BK_PHONE, "ALL MODES (SSB)",           "SSB, all modes",          "2.7 kHz"},
  {3700000, 3775000, BK_PHONE, "SSB - CONTEST PREFERRED",   "SSB, all modes",          "2.7 kHz"},
  {3775000, 3800000, BK_PHONE, "SSB - DX PRIORITY",         "SSB, all modes",          "2.7 kHz"},
};
static const BandSpot B80_SPOTS[] = {
  {3555000, "slow CW (QRS) centre"}, {3560000, "QRP CW centre"}, {3573000, "FT8"}, {3590000, "unattended data, from"},
  {3630000, "digital voice centre"}, {3690000, "QRP SSB centre"}, {3735000, "image (SSTV) centre"}, {3760000, "Region 1 emergency centre"},
};
static const BandSeg B60_SEGS[] = {
  {5351500, 5354000, BK_CW,    "CW / NARROW DIGITAL",       "CW, narrow digital",      "200 Hz"},
  {5354000, 5366000, BK_PHONE, "ALL MODES (USB)",           "USB, all modes",          "2.7 kHz"},
  {5366000, 5366500, BK_WEAK,  "WEAK SIGNAL NARROW",        "weak signal",             "20 Hz"},
};
static const BandSpot B60_SPOTS[] = { {5357000, "FT8"} };
static const BandSeg B40_SEGS[] = {
  {7000000, 7040000, BK_CW,    "CW",                        "CW",                      "200 Hz"},
  {7040000, 7050000, BK_DIGI,  "NARROW DIGITAL MODES",      "narrow digital",          "500 Hz"},
  {7050000, 7060000, BK_ALL,   "ALL MODES / DIGITAL",       "all modes, digital",      "2.7 kHz"},
  {7060000, 7100000, BK_PHONE, "SSB - CONTEST PREFERRED",   "SSB, all modes",          "2.7 kHz"},
  {7100000, 7130000, BK_PHONE, "ALL MODES (SSB)",           "SSB, all modes",          "2.7 kHz"},
  {7130000, 7175000, BK_PHONE, "SSB - CONTEST PREFERRED",   "SSB, all modes",          "2.7 kHz"},
  {7175000, 7200000, BK_PHONE, "SSB - DX PRIORITY",         "SSB, all modes",          "2.7 kHz"},
};
static const BandSpot B40_SPOTS[] = {
  {7030000, "QRP CW centre"}, {7047000, "unattended data, from"}, {7070000, "digital voice centre"}, {7074000, "FT8"},
  {7090000, "QRP SSB centre"}, {7110000, "Region 1 emergency centre"}, {7165000, "image (SSTV) centre"},
};
static const BandSeg B30_SEGS[] = {
  {10100000, 10130000, BK_CW,   "CW",                        "CW",                      "200 Hz"},
  {10130000, 10150000, BK_DIGI, "NARROW DIGITAL MODES",      "narrow digital",          "500 Hz"},
};
static const BandSpot B30_SPOTS[] = { {10116000, "QRP CW centre"}, {10136000, "FT8"} };
static const BandSeg B20_SEGS[] = {
  {14000000, 14060000, BK_CW,     "CW - CONTEST PREFERRED",    "CW",                      "200 Hz"},
  {14060000, 14070000, BK_CW,     "CW",                        "CW",                      "200 Hz"},
  {14070000, 14099000, BK_DIGI,   "NARROW DIGITAL MODES",      "narrow digital",          "500 Hz"},
  {14099000, 14101000, BK_BEACON, "IBP BEACONS ONLY",          "beacons",                 "-"},
  {14101000, 14125000, BK_ALL,    "ALL MODES / DIGITAL",       "all modes, digital",      "2.7 kHz"},
  {14125000, 14300000, BK_PHONE,  "SSB - CONTEST PREFERRED",   "SSB, all modes",          "2.7 kHz"},
  {14300000, 14350000, BK_PHONE,  "ALL MODES (SSB)",           "SSB, all modes",          "2.7 kHz"},
};
static const BandSpot B20_SPOTS[] = {
  {14055000, "slow CW (QRS) centre"}, {14060000, "QRP CW centre"}, {14074000, "FT8"}, {14089000, "unattended data, from"},
  {14100000, "NCDXF / IARU beacons"}, {14130000, "digital voice centre"}, {14195000, "DXpedition priority"},
  {14230000, "image (SSTV) centre"}, {14285000, "QRP SSB centre"}, {14300000, "global emergency centre"},
};
static const BandSeg B17_SEGS[] = {
  {18068000, 18095000, BK_CW,     "CW",                        "CW",                      "200 Hz"},
  {18095000, 18109000, BK_DIGI,   "NARROW DIGITAL MODES",      "narrow digital",          "500 Hz"},
  {18109000, 18111000, BK_BEACON, "IBP BEACONS ONLY",          "beacons",                 "-"},
  {18111000, 18120000, BK_ALL,    "ALL MODES / DIGITAL",       "all modes, digital",      "2.7 kHz"},
  {18120000, 18168000, BK_PHONE,  "ALL MODES (SSB)",           "SSB, all modes",          "2.7 kHz"},
};
static const BandSpot B17_SPOTS[] = {
  {18086000, "QRP CW centre"}, {18100000, "FT8"}, {18110000, "NCDXF / IARU beacons"}, {18130000, "QRP SSB centre"},
  {18150000, "digital voice centre"}, {18160000, "global emergency centre"},
};
static const BandSeg B15_SEGS[] = {
  {21000000, 21070000, BK_CW,     "CW",                        "CW",                      "200 Hz"},
  {21070000, 21110000, BK_DIGI,   "NARROW DIGITAL MODES",      "narrow digital",          "500 Hz"},
  {21110000, 21120000, BK_ALL,    "DIGITAL (NO SSB)",          "digital, unattended",     "2.7 kHz"},
  {21120000, 21149000, BK_DIGI,   "NARROW BAND MODES",         "CW, narrow digital",      "500 Hz"},
  {21149000, 21151000, BK_BEACON, "IBP BEACONS ONLY",          "beacons",                 "-"},
  {21151000, 21450000, BK_PHONE,  "ALL MODES (SSB)",           "SSB, all modes",          "2.7 kHz"},
};
static const BandSpot B15_SPOTS[] = {
  {21055000, "slow CW (QRS) centre"}, {21060000, "QRP CW centre"}, {21074000, "FT8"}, {21090000, "unattended data, from"},
  {21150000, "NCDXF / IARU beacons"}, {21180000, "digital voice centre"}, {21285000, "QRP SSB centre"},
  {21340000, "image (SSTV) centre"}, {21360000, "global emergency centre"},
};
static const BandSeg B12_SEGS[] = {
  {24890000, 24915000, BK_CW,     "CW",                        "CW",                      "200 Hz"},
  {24915000, 24929000, BK_DIGI,   "NARROW DIGITAL MODES",      "narrow digital",          "500 Hz"},
  {24929000, 24931000, BK_BEACON, "IBP BEACONS ONLY",          "beacons",                 "-"},
  {24931000, 24940000, BK_ALL,    "ALL MODES / DIGITAL",       "all modes, digital",      "2.7 kHz"},
  {24940000, 24990000, BK_PHONE,  "ALL MODES (SSB)",           "SSB, all modes",          "2.7 kHz"},
};
static const BandSpot B12_SPOTS[] = {
  {24906000, "QRP CW centre"}, {24915000, "FT8"}, {24930000, "NCDXF / IARU beacons"}, {24950000, "QRP SSB centre"}, {24960000, "digital voice centre"},
};
static const BandSeg B10_SEGS[] = {
  {28000000, 28070000, BK_CW,     "CW",                        "CW",                      "200 Hz"},
  {28070000, 28150000, BK_DIGI,   "NARROW DIGITAL MODES",      "narrow digital",          "500 Hz"},
  {28150000, 28190000, BK_DIGI,   "NARROW BAND MODES",         "CW, narrow digital",      "500 Hz"},
  {28190000, 28225000, BK_BEACON, "BEACONS",                   "beacons",                 "-"},
  {28225000, 28300000, BK_ALL,    "ALL MODES / BEACONS",       "all modes",               "2.7 kHz"},
  {28300000, 28320000, BK_ALL,    "ALL MODES / DIGITAL",       "all modes, digital",      "2.7 kHz"},
  {28320000, 29100000, BK_PHONE,  "ALL MODES (SSB)",           "SSB, all modes",          "2.7 kHz"},
  {29100000, 29200000, BK_SIMPLEX,"FM SIMPLEX (10 kHz steps)", "FM",                      "6 kHz"},
  {29200000, 29300000, BK_ALL,    "ALL MODES / DIGITAL",       "all modes, digital",      "6 kHz"},
  {29300000, 29510000, BK_SAT,    "SATELLITE DOWNLINK",        "satellite",               "-"},
  {29510000, 29520000, BK_CLOSED, "GUARD CHANNEL",             "-",                       "-"},
  {29520000, 29590000, BK_RPT_IN, "FM REPEATER INPUT",         "FM",                      "6 kHz"},
  {29590000, 29610000, BK_SIMPLEX,"FM CALLING / SIMPLEX",      "FM",                      "6 kHz"},
  {29610000, 29700000, BK_RPT_OUT,"FM REPEATER OUTPUT",        "FM",                      "6 kHz"},
};
static const BandSpot B10_SPOTS[] = {
  {28055000, "slow CW (QRS) centre"}, {28060000, "QRP CW centre"}, {28074000, "FT8"}, {28120000, "unattended data, from"},
  {28200000, "NCDXF / IARU beacons"}, {28330000, "digital voice centre"}, {28360000, "QRP SSB centre"},
  {28680000, "image (SSTV) centre"}, {29600000, "FM calling"},
};
static const BandSeg B6_SEGS[] = {
  {50000000, 50100000, BK_CW,     "CW ONLY",                   "CW",                      "500 Hz"},
  {50100000, 50300000, BK_PHONE,  "SSB / CW",                  "SSB, CW",                 "2.7 kHz"},
  {50300000, 50400000, BK_DIGI,   "NARROW DIGITAL / CW",       "MGM, CW",                 "2.7 kHz"},
  {50400000, 50500000, BK_BEACON, "BEACONS ONLY",              "beacons",                 "1 kHz"},
  {50500000, 51210000, BK_ALL,    "ALL MODES",                 "all modes",               "12 kHz"},
  {51210000, 51390000, BK_RPT_IN, "FM REPEATER INPUT",         "FM",                      "12 kHz"},
  {51390000, 51810000, BK_SIMPLEX,"FM SIMPLEX / ALL MODES",    "FM, all modes",           "12 kHz"},
  {51810000, 51990000, BK_RPT_OUT,"FM REPEATER OUTPUT",        "FM",                      "12 kHz"},
  {51990000, 52000000, BK_ALL,    "ALL MODES",                 "all modes",               "12 kHz"},
};
static const BandSpot B6_SPOTS[] = {
  {50090000, "CW calling (DX)"}, {50110000, "intercontinental calling"}, {50150000, "SSB centre"},
  {50313000, "FT8"}, {50510000, "SSTV"}, {50600000, "RTTY"}, {51510000, "FM calling"},
};

#define BP_N(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
static const BandDef BANDS[] = {
  {"2m",    "2 m TURKEY 144-146",     144000000, 146000000, VHF_SEGS,   BP_N(VHF_SEGS),   VHF_SPOTS,   BP_N(VHF_SPOTS),   1},
  {"70cm",  "70 cm TURKEY 430-440",   430000000, 440000000, UHF_SEGS,   BP_N(UHF_SEGS),   UHF_SPOTS,   BP_N(UHF_SPOTS),   2},
  {"2200m", "2200 m 135.7-137.8 kHz",    135700,    137800, B2200_SEGS, BP_N(B2200_SEGS), B2200_SPOTS, BP_N(B2200_SPOTS), 0},
  {"630m",  "630 m 472-479 kHz",         472000,    479000, B630_SEGS,  BP_N(B630_SEGS),  B630_SPOTS,  BP_N(B630_SPOTS),  0},
  {"160m",  "160 m 1.810-2.000",        1810000,   2000000, B160_SEGS,  BP_N(B160_SEGS),  B160_SPOTS,  BP_N(B160_SPOTS),  0},
  {"80m",   "80 m 3.500-3.800",         3500000,   3800000, B80_SEGS,   BP_N(B80_SEGS),   B80_SPOTS,   BP_N(B80_SPOTS),   0},
  {"60m",   "60 m 5.3515-5.3665",       5351500,   5366500, B60_SEGS,   BP_N(B60_SEGS),   B60_SPOTS,   BP_N(B60_SPOTS),   0},
  {"40m",   "40 m 7.000-7.200",         7000000,   7200000, B40_SEGS,   BP_N(B40_SEGS),   B40_SPOTS,   BP_N(B40_SPOTS),   0},
  {"30m",   "30 m 10.100-10.150",      10100000,  10150000, B30_SEGS,   BP_N(B30_SEGS),   B30_SPOTS,   BP_N(B30_SPOTS),   0},
  {"20m",   "20 m 14.000-14.350",      14000000,  14350000, B20_SEGS,   BP_N(B20_SEGS),   B20_SPOTS,   BP_N(B20_SPOTS),   0},
  {"17m",   "17 m 18.068-18.168",      18068000,  18168000, B17_SEGS,   BP_N(B17_SEGS),   B17_SPOTS,   BP_N(B17_SPOTS),   0},
  {"15m",   "15 m 21.000-21.450",      21000000,  21450000, B15_SEGS,   BP_N(B15_SEGS),   B15_SPOTS,   BP_N(B15_SPOTS),   0},
  {"12m",   "12 m 24.890-24.990",      24890000,  24990000, B12_SEGS,   BP_N(B12_SEGS),   B12_SPOTS,   BP_N(B12_SPOTS),   0},
  {"10m",   "10 m 28.000-29.700",      28000000,  29700000, B10_SEGS,   BP_N(B10_SEGS),   B10_SPOTS,   BP_N(B10_SPOTS),   0},
  {"6m",    "6 m 50-52",               50000000,  52000000, B6_SEGS,    BP_N(B6_SEGS),    B6_SPOTS,    BP_N(B6_SPOTS),    0},
};
const int BP_BANDS = (int)(sizeof(BANDS) / sizeof(BANDS[0]));
static const uint8_t BP_ORDER[] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 0, 1};   // seçicide frekans sırası

const int BP_TAB_Y = 50, BP_TAB_H = 40, BP_BAR_Y = 100, BP_BAR_H = 26, BP_ROWS = 9, BP_Y0 = 152, BP_H = 27;
const int BP_ARR_W = 60, BP_MID_X = 88, BP_MID_W = 304, BP_NEXT_X = 400;          // < bant adı >
const int BP_PICK_Y = 104, BP_PICK_H = 62, BP_PICK_DY = 72, BP_PICK_W = 82, BP_PICK_DX = 88;   // bant seçici: 5 x 3
const int BS_ROWS = 9, BS_Y0 = 176, BS_H = 24;
static int  bpBand = 0, bpPage = 0;            // BANDS[] sırası: 0 Türkiye 2 m, 1 Türkiye 70 cm, 2.. IARU R1
static int  bpSeg = 0, bpSegPage = 0;
static bool bpPick = false;                    // bant seçici açık

static const BandSeg& bpSegAt(int i) { return BANDS[bpBand].segs[i]; }
static int bpSegCount() { return BANDS[bpBand].nSegs; }
static int bpOrderPos() { for (int i = 0; i < BP_BANDS; i++) if (BP_ORDER[i] == bpBand) return i; return 0; }
static void bpSetBand(int b) { bpBand = b; bpPage = 0; bpPick = false; }

static uint16_t bpColor(uint8_t kind) {
  switch (kind) {
    case BK_SAT:     return uiRgb(60, 200, 200);
    case BK_WEAK:    return uiRgb(240, 190, 0);
    case BK_BEACON:  return uiRgb(240, 130, 0);
    case BK_ALL:     return uiRgb(200, 200, 60);
    case BK_DIGI:    return uiRgb(170, 110, 230);
    case BK_RPT_IN:  return uiRgb(40, 110, 230);
    case BK_RPT_OUT: return uiRgb(90, 160, 255);
    case BK_SPACE:   return uiRgb(200, 200, 200);
    case BK_SIMPLEX: return uiRgb(0, 200, 90);
    case BK_CW:      return uiRgb(230, 80, 140);
    case BK_PHONE:   return uiRgb(150, 230, 90);
    default:         return uiRgb(110, 30, 30);
  }
}

static void bpFmt(char* buf, size_t n, uint32_t hz) {           // "145.2125" / "144.800"
  const uint32_t khz10 = hz / 100;                              // 0,1 kHz
  if (khz10 % 10) snprintf(buf, n, "%lu.%04lu", (unsigned long)(khz10 / 10000), (unsigned long)(khz10 % 10000));
  else            snprintf(buf, n, "%lu.%03lu", (unsigned long)(khz10 / 10000), (unsigned long)((khz10 / 10) % 1000));
}

static void drawBandPick() {                    // 15 bant düğmesi, frekans sırasıyla
  lcd.fillRect(15, BP_BAR_Y - 4, 450, 300, TFT_BLACK);
  for (int i = 0; i < BP_BANDS; i++) {
    const int b = BP_ORDER[i];
    uiButton(20 + (i % 5) * BP_PICK_DX, BP_PICK_Y + (i / 5) * BP_PICK_DY, BP_PICK_W, BP_PICK_H, BANDS[b].tab, b == bpBand);
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("2200m - 6m: IARU Region 1 plan     2m, 70cm: Turkey plan with channels", 240, BP_PICK_Y + 3 * BP_PICK_DY + 4);
}

static void drawBandPlan() {
  char buf[96], f1[12];
  const BandDef& bd = BANDS[bpBand];
  uiTitle(bd.tr ? "BAND PLAN - TURKEY" : "BAND PLAN - IARU REGION 1");
  uiButton(20, BP_TAB_Y, BP_ARR_W, BP_TAB_H, "<", false);
  uiButton(BP_MID_X, BP_TAB_Y, BP_MID_W, BP_TAB_H, bd.title, true);
  uiButton(BP_NEXT_X, BP_TAB_Y, BP_ARR_W, BP_TAB_H, ">", false);
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
  lcd.fillRect(15, 394, 450, 12, TFT_BLACK);
  if (bpPick) { drawBandPick(); return; }
  // Renkli bant çubuğu
  const uint32_t lo = bd.lo, hi = bd.hi;
  lcd.fillRect(15, BP_BAR_Y - 4, 450, 300, TFT_BLACK);
  lcd.drawRect(19, BP_BAR_Y - 1, 442, BP_BAR_H + 2, greenDim);
  for (int i = 0; i < bpSegCount(); i++) {
    const BandSeg& s = bpSegAt(i);
    const int x0 = 20 + (int)((uint64_t)(s.lo - lo) * 440 / (hi - lo)), x1 = 20 + (int)((uint64_t)(s.hi - lo) * 440 / (hi - lo));
    lcd.fillRect(x0, BP_BAR_Y, x1 - x0 > 1 ? x1 - x0 - 1 : 1, BP_BAR_H, bpColor(s.kind));
  }
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.setTextDatum(top_left);
  bpFmt(f1, sizeof(f1), lo);  lcd.drawString(f1, 20, BP_BAR_Y + BP_BAR_H + 4);
  lcd.setTextDatum(top_center);
  bpFmt(f1, sizeof(f1), lo + (hi - lo) / 2);  lcd.drawString(f1, 240, BP_BAR_Y + BP_BAR_H + 4);
  lcd.setTextDatum(top_right);
  bpFmt(f1, sizeof(f1), hi);  lcd.drawString(f1, 460, BP_BAR_Y + BP_BAR_H + 4);
  // Bölüm listesi
  const int pages = (bpSegCount() + BP_ROWS - 1) / BP_ROWS;
  if (bpPage >= pages) bpPage = pages - 1;
  lcd.setTextSize(2);
  for (int r = 0; r < BP_ROWS; r++) {
    const int i = bpPage * BP_ROWS + r, y = BP_Y0 + r * BP_H;
    lcd.fillRect(15, y, 450, BP_H, TFT_BLACK);
    if (i >= bpSegCount()) continue;
    const BandSeg& s = bpSegAt(i);
    bpFmt(f1, sizeof(f1), s.lo);
    lcd.fillRect(18, y + 4, 8, 16, bpColor(s.kind));
    lcd.setTextDatum(top_left);
    lcd.setTextColor(s.kind == BK_CLOSED ? greenDim : (uint16_t)TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%-8.8s %.27s", f1, s.name);
    lcd.drawString(buf, 32, y + 4);
    lcd.drawFastHLine(18, y + BP_H - 2, 444, greenDark);
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (bd.tr) snprintf(buf, sizeof(buf), "page %d/%d - %s, repeater shift %s MHz - tap a row for details", bpPage + 1, pages, bd.tr == 1 ? "primary" : "secondary", bd.tr == 1 ? "-0.6" : "-7.6");
  else       snprintf(buf, sizeof(buf), "page %d/%d - MHz - tap the band name to pick a band, a row for details", bpPage + 1, pages);
  lcd.drawString(buf, 240, 396);
}

// Bir bölümün satırları: Türkiye 2 m / 70 cm röle ve simplex bölümlerinde kanallar, öbürlerinde o aralıktaki bilinen frekanslar
static int bpSegLineCount() {
  const BandDef& bd = BANDS[bpBand];
  const BandSeg& s = bpSegAt(bpSeg);
  if (s.kind == BK_CLOSED) return 0;
  if (bd.tr && s.modes[0] == '-') return 0;
  if (bd.tr && (s.kind == BK_RPT_IN || s.kind == BK_RPT_OUT)) return bd.tr == 1 ? 16 : 23;       // RV48-RV63 / RU732-RU754
  if (bd.tr && s.kind == BK_SIMPLEX)                          return bd.tr == 1 ? 29 : 15;       // V17-V45 / U272-U286
  int n = 0;
  for (int i = 0; i < bd.nSpots; i++) if (bd.spots[i].hz >= s.lo && bd.spots[i].hz <= s.hi) n++;
  return n;
}

static void bpSegLine(int k, char* buf, size_t n) {
  char f1[12], f2[12];
  const BandDef& bd = BANDS[bpBand];
  const BandSeg& s = bpSegAt(bpSeg);
  const BandSpot* sp = bd.spots;
  const int spN = bd.nSpots;
  const bool vhf = bd.tr == 1;
  const uint32_t shift = vhf ? 600000UL : 7600000UL;
  if (bd.tr && (s.kind == BK_RPT_OUT || s.kind == BK_RPT_IN)) {
    // Kanal adları çıkış frekansına göredir: VHF'te RV48 = 145.600, UHF'te RU732 = 439.150
    const uint32_t first = vhf ? 145600000UL : 439150000UL;
    const uint32_t out = first + (uint32_t)k * 12500UL;
    bpFmt(f1, sizeof(f1), out);
    bpFmt(f2, sizeof(f2), out - shift);
    snprintf(buf, n, "%s%-3d listen %s send %s", vhf ? "RV" : "RU", (vhf ? 48 : 732) + (int)((out - first) / 12500), f1, f2);
  } else if (bd.tr && s.kind == BK_SIMPLEX) {
    const uint32_t first = vhf ? 145212500UL : 433400000UL;
    const uint32_t hz = first + (uint32_t)k * 12500UL;
    const char* what = "";
    for (int i = 0; i < spN; i++) if (sp[i].hz == hz) what = sp[i].text;
    bpFmt(f1, sizeof(f1), hz);
    snprintf(buf, n, "%s%-3d %-8s %.22s", vhf ? "V" : "U", (vhf ? 17 : 272) + k, f1, what);
  } else {
    for (int i = 0; i < spN; i++) {
      if (sp[i].hz < s.lo || sp[i].hz > s.hi) continue;
      if (k-- == 0) { bpFmt(f1, sizeof(f1), sp[i].hz); snprintf(buf, n, "%-8s %.28s", f1, sp[i].text); return; }
    }
    buf[0] = 0;
  }
}

static void drawBandSegLines() {
  char buf[96];
  const BandDef& bd = BANDS[bpBand];
  const int total = bpSegLineCount(), pages = total > 0 ? (total + BS_ROWS - 1) / BS_ROWS : 1;
  if (bpSegPage >= pages) bpSegPage = pages - 1;
  if (bpSegPage < 0) bpSegPage = 0;
  lcd.fillRect(15, BS_Y0 - 14, 450, BS_ROWS * BS_H + 16, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenDim, TFT_BLACK);
  const BandSeg& s = bpSegAt(bpSeg);
  const bool chans = bd.tr && (s.kind == BK_RPT_IN || s.kind == BK_RPT_OUT || s.kind == BK_SIMPLEX);
  if (total > 0) snprintf(buf, sizeof(buf), "%s  %d-%d OF %d", chans ? "CHANNELS (12.5 kHz steps)" : "FREQUENCIES IN THE PLAN (MHz)",
                          bpSegPage * BS_ROWS + 1, (bpSegPage + 1) * BS_ROWS < total ? (bpSegPage + 1) * BS_ROWS : total, total);
  else           snprintf(buf, sizeof(buf), "no individual frequencies listed in the plan");
  lcd.drawString(buf, 18, BS_Y0 - 12);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  for (int r = 0; r < BS_ROWS; r++) {
    const int k = bpSegPage * BS_ROWS + r;
    if (k >= total) break;
    bpSegLine(k, buf, sizeof(buf));
    lcd.drawString(buf, 18, BS_Y0 + r * BS_H + 3);
  }
}

static void drawBandSeg() {
  char buf[80], f1[12], f2[12];
  const BandDef& bd = BANDS[bpBand];
  const BandSeg& s = bpSegAt(bpSeg);
  bpFmt(f1, sizeof(f1), s.lo);
  bpFmt(f2, sizeof(f2), s.hi);
  snprintf(buf, sizeof(buf), "%s - %s MHz", f1, f2);
  uiTitle(buf);
  lcd.fillRect(18, 52, 444, 6, bpColor(s.kind));
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(s.kind == BK_CLOSED ? uiRgb(255, 90, 90) : (uint16_t)TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.37s", s.name);
  lcd.drawString(buf, 240, 66);
  lcd.setTextColor(greenBright, TFT_BLACK);
  if (s.kind == BK_CLOSED) {
    lcd.drawString(bd.tr ? "not open to amateur use" : "keep clear", 240, 92);
  } else if (s.modes[0] != '-') {
    snprintf(buf, sizeof(buf), "%.24s, max %s", s.modes, s.bw);
    lcd.drawString(buf, 240, 92);
  }
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  if (bd.tr && s.kind != BK_CLOSED) {
    if (s.kind == BK_RPT_IN || s.kind == BK_RPT_OUT) lcd.drawString("repeaters 25 W - listen on the output, send on the input", 240, 116);
    else                                             lcd.drawString("class A and B: mobile 5 W, fixed 75 W - class C: 5 W", 240, 116);
    if (s.kind == BK_WEAK || s.kind == BK_SAT || s.kind == BK_BEACON) lcd.drawString("no voice contacts on meteor scatter, EME and satellite frequencies", 240, 130);
    else                                                             lcd.drawString("FM in Turkey is 12 kHz wide: set the radio to NARROW", 240, 130);
    lcd.drawString(bd.tr == 1 ? "amateur service: primary" : "amateur service: secondary", 240, 144);
  } else if (!bd.tr) {
    lcd.drawString("IARU Region 1 band plan: a recommendation, not a licence", 240, 116);
    if (s.kind == BK_CW)            lcd.drawString("telegraphy (CW) segment - no phone here", 240, 130);
    else if (s.kind == BK_DIGI)     lcd.drawString("narrow modes only - no phone here", 240, 130);
    else if (s.kind == BK_BEACON)   lcd.drawString("beacons only - do not transmit here", 240, 130);
    else if (bd.hi < 10000000UL)    lcd.drawString("SSB below 10 MHz: LSB (60 m: USB)", 240, 130);
    else                            lcd.drawString("SSB from 10 MHz up: USB", 240, 130);
    lcd.drawString("BTK allocations and your licence class decide what you may use", 240, 144);
  }
  drawBandSegLines();
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(bd.tr ? "source: TA3UFS band plan v2024.02.28 - check the current regulations"
                       : (bd.lo >= 50000000UL ? "source: IARU Region 1 VHF Handbook v10.03 - check BTK limits"
                                              : "source: IARU Region 1 HF band plan (2020) - check BTK limits"), 240, 394);
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
}

// ---------- TOOLS: PREFIX LOOKUP (çağrı işaretinden ülke) ----------
// ITU'nun uluslararası çağrı işareti dizileri. Önce amatörlerin ayrı saydığı bazı bölgeler (daha özel olan
// önce gelir), sonra ülke blokları. Kısa uçlar doldurulur: "TA".."TC" = TA0..TCZ.
struct PfxRow { const char* from; const char* to; const char* name; };
static const PfxRow PFX[] = {
  // --- özel bölgeler
  {"1A", "1A", "Sov. Mil. Order of Malta (unofficial)"}, {"1B", "1B", "Northern Cyprus (unofficial)"},
  {"GD", "GD", "Isle of Man"}, {"GI", "GI", "Northern Ireland"}, {"GJ", "GJ", "Jersey"}, {"GM", "GM", "Scotland"}, {"GU", "GU", "Guernsey"}, {"GW", "GW", "Wales"},
  {"MD", "MD", "Isle of Man"}, {"MI", "MI", "Northern Ireland"}, {"MJ", "MJ", "Jersey"}, {"MM", "MM", "Scotland"}, {"MU", "MU", "Guernsey"}, {"MW", "MW", "Wales"},
  {"EA6", "EA6", "Balearic Islands (Spain)"}, {"EA8", "EA8", "Canary Islands (Spain)"}, {"EA9", "EA9", "Ceuta and Melilla (Spain)"},
  {"CT3", "CT3", "Madeira (Portugal)"}, {"CU", "CU", "Azores (Portugal)"}, {"IS0", "IS0", "Sardinia (Italy)"}, {"TK", "TK", "Corsica (France)"},
  {"OH0", "OH0", "Aland Islands (Finland)"}, {"OX", "OX", "Greenland"}, {"OY", "OY", "Faroe Islands"}, {"JW", "JW", "Svalbard (Norway)"}, {"JX", "JX", "Jan Mayen (Norway)"},
  {"SV5", "SV5", "Dodecanese (Greece)"}, {"SV9", "SV9", "Crete (Greece)"}, {"HB0", "HB0", "Liechtenstein"}, {"ZB", "ZB", "Gibraltar"}, {"ZC4", "ZC4", "UK bases on Cyprus"},
  {"KH6", "KH6", "Hawaii (USA)"}, {"KL", "KL", "Alaska (USA)"}, {"KP4", "KP4", "Puerto Rico"}, {"KP2", "KP2", "US Virgin Islands"}, {"KH2", "KH2", "Guam"}, {"KG4", "KG4", "Guantanamo Bay"},
  {"AH6", "AH6", "Hawaii (USA)"}, {"NH6", "NH6", "Hawaii (USA)"}, {"WH6", "WH6", "Hawaii (USA)"}, {"AL", "AL", "Alaska (USA)"}, {"NL", "NL", "Alaska (USA)"}, {"WL", "WL", "Alaska (USA)"},
  {"NP4", "NP4", "Puerto Rico"}, {"WP4", "WP4", "Puerto Rico"},
  {"FG", "FG", "Guadeloupe"}, {"FH", "FH", "Mayotte"}, {"FK", "FK", "New Caledonia"}, {"FM", "FM", "Martinique"}, {"FO", "FO", "French Polynesia"}, {"FP", "FP", "St Pierre and Miquelon"},
  {"FR", "FR", "Reunion"}, {"FS", "FS", "Saint Martin"}, {"FW", "FW", "Wallis and Futuna"}, {"FY", "FY", "French Guiana"},
  {"PJ2", "PJ2", "Curacao"}, {"PJ4", "PJ4", "Bonaire"}, {"PJ7", "PJ7", "Sint Maarten"}, {"VP8", "VP8", "Falkland Islands"}, {"VP9", "VP9", "Bermuda"}, {"ZD7", "ZD7", "St Helena"}, {"ZD8", "ZD8", "Ascension Island"}, {"ZF", "ZF", "Cayman Islands"},
  {"UA0", "UA0", "Russia (Asiatic)"}, {"UA8", "UA9", "Russia (Asiatic)"}, {"RA0", "RA0", "Russia (Asiatic)"}, {"RA8", "RA9", "Russia (Asiatic)"}, {"R0", "R0", "Russia (Asiatic)"}, {"R8", "R9", "Russia (Asiatic)"},
  {"BM", "BQ", "Taiwan"}, {"BU", "BX", "Taiwan"}, {"JD1", "JD1", "Ogasawara / Minami Torishima (Japan)"}, {"9M6", "9M6", "East Malaysia"}, {"9M8", "9M8", "East Malaysia"},
  {"3D0", "3D9", "Fiji"}, {"3DA", "3DM", "Eswatini"}, {"3DN", "3DZ", "Fiji"}, {"SSA", "SSM", "Egypt"}, {"SSN", "STZ", "Sudan"},
  // --- ITU blokları
  {"AA", "AL", "United States"}, {"AM", "AO", "Spain"}, {"AP", "AS", "Pakistan"}, {"AT", "AW", "India"}, {"AX", "AX", "Australia"}, {"AY", "AZ", "Argentina"},
  {"A2", "A2", "Botswana"}, {"A3", "A3", "Tonga"}, {"A4", "A4", "Oman"}, {"A5", "A5", "Bhutan"}, {"A6", "A6", "United Arab Emirates"}, {"A7", "A7", "Qatar"}, {"A8", "A8", "Liberia"}, {"A9", "A9", "Bahrain"},
  {"B", "B", "China"},
  {"CA", "CE", "Chile"}, {"CF", "CK", "Canada"}, {"CL", "CM", "Cuba"}, {"CN", "CN", "Morocco"}, {"CO", "CO", "Cuba"}, {"CP", "CP", "Bolivia"}, {"CQ", "CU", "Portugal"}, {"CV", "CX", "Uruguay"}, {"CY", "CZ", "Canada"},
  {"C2", "C2", "Nauru"}, {"C3", "C3", "Andorra"}, {"C4", "C4", "Cyprus"}, {"C5", "C5", "Gambia"}, {"C6", "C6", "Bahamas"}, {"C8", "C9", "Mozambique"},
  {"DA", "DR", "Germany"}, {"DS", "DT", "South Korea"}, {"DU", "DZ", "Philippines"}, {"D2", "D3", "Angola"}, {"D4", "D4", "Cape Verde"}, {"D5", "D5", "Liberia"}, {"D6", "D6", "Comoros"}, {"D7", "D9", "South Korea"},
  {"EA", "EH", "Spain"}, {"EI", "EJ", "Ireland"}, {"EK", "EK", "Armenia"}, {"EL", "EL", "Liberia"}, {"EM", "EO", "Ukraine"}, {"EP", "EQ", "Iran"}, {"ER", "ER", "Moldova"}, {"ES", "ES", "Estonia"}, {"ET", "ET", "Ethiopia"},
  {"EU", "EW", "Belarus"}, {"EX", "EX", "Kyrgyzstan"}, {"EY", "EY", "Tajikistan"}, {"EZ", "EZ", "Turkmenistan"}, {"E2", "E2", "Thailand"}, {"E3", "E3", "Eritrea"}, {"E4", "E4", "Palestine"}, {"E5", "E5", "Cook Islands"}, {"E6", "E6", "Niue"}, {"E7", "E7", "Bosnia and Herzegovina"},
  {"F", "F", "France"}, {"G", "G", "England (United Kingdom)"},
  {"HA", "HA", "Hungary"}, {"HB", "HB", "Switzerland"}, {"HC", "HD", "Ecuador"}, {"HE", "HE", "Switzerland"}, {"HF", "HF", "Poland"}, {"HG", "HG", "Hungary"}, {"HH", "HH", "Haiti"}, {"HI", "HI", "Dominican Republic"},
  {"HJ", "HK", "Colombia"}, {"HL", "HL", "South Korea"}, {"HM", "HM", "North Korea"}, {"HN", "HN", "Iraq"}, {"HO", "HP", "Panama"}, {"HQ", "HR", "Honduras"}, {"HS", "HS", "Thailand"}, {"HT", "HT", "Nicaragua"},
  {"HU", "HU", "El Salvador"}, {"HV", "HV", "Vatican City"}, {"HW", "HY", "France"}, {"HZ", "HZ", "Saudi Arabia"}, {"H2", "H2", "Cyprus"}, {"H3", "H3", "Panama"}, {"H4", "H4", "Solomon Islands"}, {"H6", "H7", "Nicaragua"}, {"H8", "H9", "Panama"},
  {"I", "I", "Italy"},
  {"JA", "JS", "Japan"}, {"JT", "JV", "Mongolia"}, {"JW", "JX", "Norway"}, {"JY", "JY", "Jordan"}, {"JZ", "JZ", "Indonesia"}, {"J2", "J2", "Djibouti"}, {"J3", "J3", "Grenada"}, {"J4", "J4", "Greece"},
  {"J5", "J5", "Guinea-Bissau"}, {"J6", "J6", "Saint Lucia"}, {"J7", "J7", "Dominica"}, {"J8", "J8", "St Vincent and the Grenadines"},
  {"K", "K", "United States"},
  {"LA", "LN", "Norway"}, {"LO", "LW", "Argentina"}, {"LX", "LX", "Luxembourg"}, {"LY", "LY", "Lithuania"}, {"LZ", "LZ", "Bulgaria"}, {"L2", "L9", "Argentina"},
  {"M", "M", "England (United Kingdom)"}, {"N", "N", "United States"},
  {"OA", "OC", "Peru"}, {"OD", "OD", "Lebanon"}, {"OE", "OE", "Austria"}, {"OF", "OJ", "Finland"}, {"OK", "OL", "Czech Republic"}, {"OM", "OM", "Slovakia"}, {"ON", "OT", "Belgium"}, {"OU", "OZ", "Denmark"},
  {"PA", "PI", "Netherlands"}, {"PJ", "PJ", "Dutch Caribbean"}, {"PK", "PO", "Indonesia"}, {"PP", "PY", "Brazil"}, {"PZ", "PZ", "Suriname"}, {"P2", "P2", "Papua New Guinea"}, {"P3", "P3", "Cyprus"}, {"P4", "P4", "Aruba"}, {"P5", "P9", "North Korea"},
  {"R", "R", "Russia"},
  {"SA", "SM", "Sweden"}, {"SN", "SR", "Poland"}, {"SU", "SU", "Egypt"}, {"SV", "SZ", "Greece"}, {"S2", "S3", "Bangladesh"}, {"S5", "S5", "Slovenia"}, {"S6", "S6", "Singapore"}, {"S7", "S7", "Seychelles"}, {"S8", "S8", "South Africa"}, {"S9", "S9", "Sao Tome and Principe"},
  {"TA", "TC", "Turkey"}, {"TD", "TD", "Guatemala"}, {"TE", "TE", "Costa Rica"}, {"TF", "TF", "Iceland"}, {"TG", "TG", "Guatemala"}, {"TH", "TH", "France"}, {"TI", "TI", "Costa Rica"}, {"TJ", "TJ", "Cameroon"},
  {"TL", "TL", "Central African Republic"}, {"TM", "TM", "France"}, {"TN", "TN", "Republic of the Congo"}, {"TO", "TQ", "France"}, {"TR", "TR", "Gabon"}, {"TS", "TS", "Tunisia"}, {"TT", "TT", "Chad"}, {"TU", "TU", "Ivory Coast"},
  {"TV", "TX", "France"}, {"TY", "TY", "Benin"}, {"TZ", "TZ", "Mali"}, {"T2", "T2", "Tuvalu"}, {"T3", "T3", "Kiribati"}, {"T4", "T4", "Cuba"}, {"T5", "T5", "Somalia"}, {"T6", "T6", "Afghanistan"}, {"T7", "T7", "San Marino"}, {"T8", "T8", "Palau"},
  {"UA", "UI", "Russia"}, {"UJ", "UM", "Uzbekistan"}, {"UN", "UQ", "Kazakhstan"}, {"UR", "UZ", "Ukraine"},
  {"VA", "VG", "Canada"}, {"VH", "VN", "Australia"}, {"VO", "VO", "Canada"}, {"VP", "VQ", "United Kingdom (overseas)"}, {"VR", "VR", "Hong Kong"}, {"VS", "VS", "United Kingdom (overseas)"}, {"VT", "VW", "India"}, {"VX", "VY", "Canada"}, {"VZ", "VZ", "Australia"},
  {"V2", "V2", "Antigua and Barbuda"}, {"V3", "V3", "Belize"}, {"V4", "V4", "St Kitts and Nevis"}, {"V5", "V5", "Namibia"}, {"V6", "V6", "Micronesia"}, {"V7", "V7", "Marshall Islands"}, {"V8", "V8", "Brunei"},
  {"W", "W", "United States"},
  {"XA", "XI", "Mexico"}, {"XJ", "XO", "Canada"}, {"XP", "XP", "Denmark"}, {"XQ", "XR", "Chile"}, {"XS", "XS", "China"}, {"XT", "XT", "Burkina Faso"}, {"XU", "XU", "Cambodia"}, {"XV", "XV", "Vietnam"}, {"XW", "XW", "Laos"}, {"XX", "XX", "Macau"}, {"XY", "XZ", "Myanmar"},
  {"YA", "YA", "Afghanistan"}, {"YB", "YH", "Indonesia"}, {"YI", "YI", "Iraq"}, {"YJ", "YJ", "Vanuatu"}, {"YK", "YK", "Syria"}, {"YL", "YL", "Latvia"}, {"YM", "YM", "Turkey"}, {"YN", "YN", "Nicaragua"}, {"YO", "YR", "Romania"},
  {"YS", "YS", "El Salvador"}, {"YT", "YU", "Serbia"}, {"YV", "YY", "Venezuela"}, {"Y2", "Y9", "Germany"},
  {"ZA", "ZA", "Albania"}, {"ZB", "ZJ", "United Kingdom (overseas)"}, {"ZK", "ZM", "New Zealand"}, {"ZN", "ZO", "United Kingdom (overseas)"}, {"ZP", "ZP", "Paraguay"}, {"ZQ", "ZQ", "United Kingdom (overseas)"}, {"ZR", "ZU", "South Africa"}, {"ZV", "ZZ", "Brazil"},
  {"Z2", "Z2", "Zimbabwe"}, {"Z3", "Z3", "North Macedonia"}, {"Z6", "Z6", "Kosovo (unofficial)"}, {"Z8", "Z8", "South Sudan"},
  {"2", "2", "United Kingdom"}, {"3A", "3A", "Monaco"}, {"3B", "3B", "Mauritius"}, {"3C", "3C", "Equatorial Guinea"}, {"3E", "3F", "Panama"}, {"3G", "3G", "Chile"}, {"3H", "3U", "China"}, {"3V", "3V", "Tunisia"},
  {"3W", "3W", "Vietnam"}, {"3X", "3X", "Guinea"}, {"3Y", "3Y", "Norway"}, {"3Z", "3Z", "Poland"},
  {"4A", "4C", "Mexico"}, {"4D", "4I", "Philippines"}, {"4J", "4K", "Azerbaijan"}, {"4L", "4L", "Georgia"}, {"4M", "4M", "Venezuela"}, {"4O", "4O", "Montenegro"}, {"4P", "4S", "Sri Lanka"}, {"4T", "4T", "Peru"},
  {"4U", "4U", "United Nations"}, {"4V", "4V", "Haiti"}, {"4W", "4W", "Timor-Leste"}, {"4X", "4X", "Israel"}, {"4Z", "4Z", "Israel"},
  {"5A", "5A", "Libya"}, {"5B", "5B", "Cyprus"}, {"5C", "5G", "Morocco"}, {"5H", "5I", "Tanzania"}, {"5J", "5K", "Colombia"}, {"5L", "5M", "Liberia"}, {"5N", "5O", "Nigeria"}, {"5P", "5Q", "Denmark"}, {"5R", "5S", "Madagascar"},
  {"5T", "5T", "Mauritania"}, {"5U", "5U", "Niger"}, {"5V", "5V", "Togo"}, {"5W", "5W", "Samoa"}, {"5X", "5X", "Uganda"}, {"5Y", "5Z", "Kenya"},
  {"6A", "6B", "Egypt"}, {"6C", "6C", "Syria"}, {"6D", "6J", "Mexico"}, {"6K", "6N", "South Korea"}, {"6O", "6O", "Somalia"}, {"6P", "6S", "Pakistan"}, {"6T", "6U", "Sudan"}, {"6V", "6W", "Senegal"}, {"6X", "6X", "Madagascar"}, {"6Y", "6Y", "Jamaica"}, {"6Z", "6Z", "Liberia"},
  {"7A", "7I", "Indonesia"}, {"7J", "7N", "Japan"}, {"7O", "7O", "Yemen"}, {"7P", "7P", "Lesotho"}, {"7Q", "7Q", "Malawi"}, {"7R", "7R", "Algeria"}, {"7S", "7S", "Sweden"}, {"7T", "7Y", "Algeria"}, {"7Z", "7Z", "Saudi Arabia"},
  {"8A", "8I", "Indonesia"}, {"8J", "8N", "Japan"}, {"8O", "8O", "Botswana"}, {"8P", "8P", "Barbados"}, {"8Q", "8Q", "Maldives"}, {"8R", "8R", "Guyana"}, {"8S", "8S", "Sweden"}, {"8T", "8Y", "India"}, {"8Z", "8Z", "Saudi Arabia"},
  {"9A", "9A", "Croatia"}, {"9B", "9D", "Iran"}, {"9E", "9F", "Ethiopia"}, {"9G", "9G", "Ghana"}, {"9H", "9H", "Malta"}, {"9I", "9J", "Zambia"}, {"9K", "9K", "Kuwait"}, {"9L", "9L", "Sierra Leone"}, {"9M", "9M", "Malaysia"}, {"9N", "9N", "Nepal"},
  {"9O", "9T", "DR Congo"}, {"9U", "9U", "Burundi"}, {"9V", "9V", "Singapore"}, {"9W", "9W", "Malaysia"}, {"9X", "9X", "Rwanda"}, {"9Y", "9Z", "Trinidad and Tobago"}};
const int PFX_COUNT = sizeof(PFX) / sizeof(PFX[0]);
static char pfxInput[16] = "";

// Çağrı işaretinin ülkeyi belirleyen parçası: src/ham_extras.h -> hamPrefixCore()
// (/P, /M, /MM, /AM, /QRP, /LH, /POTA, /SOTA, /YL, /AG, VP2E/W1A vb. destekli)
static void pfxCore(const char* call, char* out, size_t cap) {
  hamPrefixCore(call, out, cap);
}

// Çağrı işaretinin önek tablosundaki (PFX[]) satırı; yoksa -1. Anahtar: çekirdeğin ilk üç harfi ("TA" -> "TA0".."TAZ")
static int pfxIndex(const char* call) {
  char core[16], key[4];
  pfxCore(call, core, sizeof(core));
  if (!core[0]) return -1;
  snprintf(key, sizeof(key), "%.3s", core);
  for (size_t i = strlen(key); i < 3; i++) key[i] = '0';
  key[3] = 0;
  for (int i = 0; i < PFX_COUNT; i++) {
    char lo[3], hi[3];
    size_t k = 0;
    for (; k < 3 && PFX[i].from[k]; k++) lo[k] = PFX[i].from[k];
    for (; k < 3; k++) lo[k] = '0';
    for (k = 0; k < 3 && PFX[i].to[k]; k++) hi[k] = PFX[i].to[k];
    for (; k < 3; k++) hi[k] = 'Z';
    if (memcmp(key, lo, 3) < 0 || memcmp(key, hi, 3) > 0) continue;
    return i;
  }
  return -1;
}

// Ülke adını döner (yoksa nullptr); block'a eşleşen dizi yazılır ("TA - TC")
static const char* pfxLookup(const char* call, char* block, size_t bn) {
  if (block && bn) block[0] = 0;
  const int i = pfxIndex(call);
  if (i < 0) return nullptr;
  if (block && bn) {
    if (strcmp(PFX[i].from, PFX[i].to) == 0) snprintf(block, bn, "%s", PFX[i].from);
    else snprintf(block, bn, "%s - %s", PFX[i].from, PFX[i].to);
  }
  return PFX[i].name;
}

static void drawHamPrefix() {
  char v[28], block[12];
  uiTitle("PREFIX LOOKUP");
  snprintf(v, sizeof(v), "%s >", pfxInput[0] ? pfxInput : "(tap to type)");
  drawValueRow(0, "CALLSIGN OR PREFIX", v);
  if (pfxInput[0]) {
    const char* name = pfxLookup(pfxInput, block, sizeof(block));
    lcd.setTextDatum(middle_center);
    if (name) {
      lcd.setTextSize(strlen(name) <= 24 ? 3 : 2);
      lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
      lcd.drawString(name, 240, 190);
      lcd.setTextSize(2);
      lcd.setTextColor(greenBright, TFT_BLACK);
      snprintf(v, sizeof(v), "block  %s", block);
      lcd.drawString(v, 240, 240);
    } else {
      lcd.setTextSize(2);
      lcd.setTextColor(uiRgb(255, 80, 80), TFT_BLACK);
      lcd.drawString("NOT IN THE TABLE", 240, 200);
    }
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("from the ITU call sign series plus some regions amateurs count separately", 240, 330);
  lcd.drawString("a guide only: special event calls and DXCC exceptions are not covered", 240, 346);
  lcd.drawString("handles /P /LH /POTA /SOTA /YL /AG, VP2E/W1A, DL/TA1ABC, TA1ABC-7", 240, 362);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

// (Mors ve DTMF kodu 55_mors_dtmf.ino dosyasındadır)
// (SSTV kodu 60_sstv.ino dosyasındadır)

// ---------- LOGBOOK: küçük QSO defteri (HAM RADIO > LOGBOOK) ----------
// Görüşmeler /qso.dat dosyasında saklanır (en çok 500). NEW ile çağrı işareti yazılır; saat o an (UTC),
// frekans ve mod bir önceki kayıttan gelir. Web panelinden ADIF dosyası olarak indirilir.
const int QSO_MAX = 500, QSO_MODES = 10, QSO_RECENT = 12;
const int LOG_ROWS = 8, LOG_Y0 = 66, LOG_H = 41;
const int LOG_VROWS = 7, LOG_VY0 = 100, LOG_VH = 42;
const int LOG_TB_Y = 46, LOG_TB_H = 34, LOG_FIND_X = 16, LOG_FIND_W = 194, LOG_CLR_X = 216, LOG_CLR_W = 74, LOG_STAT_X = 298, LOG_STAT_W = 166;
const int LOG_BTN_Y = 404, LOG_BTN_H = 60, LOG_PREV_X = 20, LOG_NEXT_X = 390, LOG_PN_W = 70, LOG_NEW_X = 100, LOG_BACK_X = 250, LOG_MID_W = 130;
const int LQ_DEL_X = 20, LQ_BACK_X = 260, LQ_BTN_W = 200;
const uint32_t QSO_MAGIC = 0x314F5351UL;                // "QSO1"
enum { LQ_CALL = 0, LQ_TIME, LQ_FREQ, LQ_MODE, LQ_RSTS, LQ_RSTR, LQ_NOTE, LQ_ROWS };
// v5.16: kendi konumumuz eklendi (myLat/myLon 1e-5 derece, myGrid 6 haneli lokatör, mySrc 0 yok / 1 konum ayarı / 2 GPS)
struct Qso { uint32_t utc; uint32_t freqHz; char call[12]; char rstS[4]; char rstR[4]; char note[25]; uint8_t mode; uint8_t pad[2];
             int32_t myLat, myLon; char myGrid[7]; uint8_t mySrc; };
const uint16_t QSO_V1_SIZE = 56;                       // v5.15'e kadarki kayıt (myLat'tan öncesi)
struct QsoHead { uint32_t magic; uint16_t recSize; uint16_t count; };
static const char* const QSO_MODE[QSO_MODES] = {"FM", "SSB", "CW", "AM", "DMR", "C4FM", "DSTAR", "FT8", "FT4", "RTTY"};
static Qso*     qsoLog = nullptr;                       // PSRAM
static int      qsoCount = 0, qsoPage = 0, qsoSel = -1;
static bool     qsoLoaded = false, qsoDirty = false, qsoSaveFailed = false, qsoLastDupe = false;
static bool     qsoStatsMode = false;
static char     qsoFind[12] = "";                       // çağrı işareti alt-dize süzgeci
static uint16_t* qsoFiltIdx = nullptr;   // 5.52: PSRAM (memInit)
static int      qsoFiltCount = 0;
static uint32_t qsoDelMs = 0;                           // DELETE'e ilk dokunuşun anı (ikinci dokunuş onaylar)

const uint32_t QSO_CRC_MAGIC = 0x324F5351UL;            // "QSO2" (CRC32'li biçim)

static void qsoLoad() {
  if (qsoLoaded) return;
  qsoCount = 0;
  if (qsoLog == nullptr) qsoLog = (Qso*)ps_malloc(sizeof(Qso) * QSO_MAX);
  if (qsoLog == nullptr || !meshFsReady()) return;
  FsLockGuard guard;
  if (!guard.locked) return;
  qsoLoaded = true;
  size_t got = 0;
  const FsReadStatus st = fsReadWithCrc(FFat, "/qso.dat", QSO_CRC_MAGIC, (uint16_t)sizeof(Qso),
                                        qsoLog, sizeof(Qso) * QSO_MAX, &got, false);
  if (st == FS_READ_OK && got % sizeof(Qso) == 0) {
    qsoCount = (int)(got / sizeof(Qso));
    if (qsoCount > QSO_MAX) qsoCount = QSO_MAX;
  } else if (st == FS_READ_CORRUPT) {
    // Eski QSO1 biçiminden okuma (geriye dönük uyumluluk)
    File f = FFat.open("/qso.dat", "r");
    if (f) {
      QsoHead h;
      if (f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && h.magic == QSO_MAGIC && h.count <= QSO_MAX) {
        if (h.recSize == sizeof(Qso)) {
          if (f.read((uint8_t*)qsoLog, sizeof(Qso) * h.count) == sizeof(Qso) * h.count) qsoCount = h.count;
        } else if (h.recSize == QSO_V1_SIZE) {              // eski kayıtlar: kendi konumumuz bilinmiyor (mySrc 0)
          bool ok = true;
          for (int i = 0; i < h.count && ok; i++) {
            memset(&qsoLog[i], 0, sizeof(Qso));
            ok = f.read((uint8_t*)&qsoLog[i], QSO_V1_SIZE) == QSO_V1_SIZE;
          }
          if (ok) { qsoCount = h.count; qsoDirty = qsoCount > 0; Serial.printf("Defter: %d eski kayit yeni bicime cevrildi\n", qsoCount); }
        }
      }
      f.close();
    }
  }
  if ((st == FS_READ_CORRUPT || st == FS_READ_TOO_LARGE) && qsoCount == 0 && FFat.exists("/qso.dat")) {
    // Okunamayan defter yeni kayıtla ezilmesin: kenara al (bilgisayarda kurtarılabilir)
    // 5.51.1: önceki kurtarma kopyası silinmez; boş bir ad bulunur (/qso.bad, /qso.bad1 .. /qso.bad9). Hepsi doluysa
    // defter yüklenmemiş sayılır: ne eski kopyalar ne okunamayan dosya ezilir.
    char bad[16] = "";
    for (int k = 0; k < 10 && !bad[0]; k++) {
      char cand[16];
      if (k == 0) snprintf(cand, sizeof(cand), "/qso.bad"); else snprintf(cand, sizeof(cand), "/qso.bad%d", k);
      if (!FFat.exists(cand)) snprintf(bad, sizeof(bad), "%s", cand);
    }
    const bool moved = bad[0] && FFat.rename("/qso.dat", bad);
    Serial.printf("UYARI: /qso.dat okunamadi (%d), %s%s\n", (int)st, moved ? "saklandi: " : "kenara alinamadi", moved ? bad : (bad[0] ? "" : " (on kurtarma kopyasi da dolu)"));
    if (!moved) { qsoLoaded = false; qsoCount = 0; return; }   // ezmek yerine yüklenmemiş say
  }
  for (int i = 0; i < qsoCount; i++) {
    Qso& q = qsoLog[i];
    q.call[sizeof(q.call) - 1] = q.rstS[sizeof(q.rstS) - 1] = q.rstR[sizeof(q.rstR) - 1] = q.note[sizeof(q.note) - 1] = 0;
    if (q.mode >= QSO_MODES) q.mode = 0;
    q.myGrid[sizeof(q.myGrid) - 1] = 0;
    if (q.mySrc > 2) q.mySrc = 0;
  }
  Serial.printf("Defter: %d kayit yuklendi\n", qsoCount);
}

static bool qsoSave() {
  qsoDirty = false;
  qsoSaveFailed = true;
  if (!qsoLoaded || qsoLog == nullptr || !meshFsReady()) return false;   // okunmamış defterin üstüne yazılmaz
  const bool ok = fsAtomicWriteWithCrc(FFat, "/qso.dat", QSO_CRC_MAGIC, (uint16_t)sizeof(Qso),
                                       qsoLog, sizeof(Qso) * (size_t)qsoCount);
  qsoSaveFailed = !ok;
  Serial.printf("Defter: %d kayit %s\n", qsoCount, ok ? "saklandi" : "SAKLANAMADI");
  return ok;
}

static bool qsoRstDefault(const char* rst) { return strcmp(rst, "59") == 0 || strcmp(rst, "599") == 0; }
static const char* qsoRstFor(int mode) { return (mode == 2 || mode == 9) ? "599" : "59"; }      // CW ve RTTY: üç haneli

// Çağrı işareti: 3-11 karakter, harf / rakam / eğik çizgi / tire, en az bir harf ve bir rakam. Büyük harfe çevrilir.
static bool qsoCallOk(const char* text, char* out, size_t cap) {
  if (!text || !out || cap < 4) return false;
  while (*text == ' ' || *text == '\t') text++;
  size_t n = strlen(text);
  while (n > 0 && (text[n - 1] == ' ' || text[n - 1] == '\t')) n--;
  bool letter = false, digit = false;
  if (n < 3 || n >= cap) return false;
  for (size_t i = 0; i < n; i++) {
    const unsigned char ch = (unsigned char)text[i];
    if (isalpha(ch)) letter = true; else if (isdigit(ch)) digit = true; else if (ch != '/' && ch != '-') return false;
    out[i] = (char)toupper(ch);
  }
  out[n] = 0;
  return letter && digit;
}

// Rapor: 1-3 karakter; rakam, + ve - (FT8 raporları için)
static bool qsoRstOk(const char* text) {
  const size_t n = strlen(text);
  if (n < 1 || n > 3) return false;
  for (size_t i = 0; i < n; i++) if (!isdigit((unsigned char)text[i]) && text[i] != '+' && text[i] != '-') return false;
  return true;
}

// ADIF bant adı; amatör bandı dışındaysa nullptr
struct QsoBandRow { uint32_t lo, hi; const char* name; };
static const QsoBandRow QSO_BANDS[] = {
    {135700, 137800, "2190m"}, {472000, 479000, "630m"},
    {1800000, 2000000, "160m"}, {3500000, 4000000, "80m"}, {5060000, 5450000, "60m"}, {7000000, 7300000, "40m"}, {10100000, 10150000, "30m"},
    {14000000, 14350000, "20m"}, {18068000, 18168000, "17m"}, {21000000, 21450000, "15m"}, {24890000, 24990000, "12m"}, {28000000, 29700000, "10m"},
    {50000000, 54000000, "6m"}, {70000000, 71000000, "4m"}, {144000000, 148000000, "2m"}, {222000000, 225000000, "1.25m"},
    {420000000, 450000000, "70cm"}, {902000000UL, 928000000UL, "33cm"}, {1240000000UL, 1300000000UL, "23cm"},
    {2300000000UL, 2450000000UL, "13cm"}, {3300000000UL, 3500000000UL, "9cm"}};
const int QSO_BAND_N = sizeof(QSO_BANDS) / sizeof(QSO_BANDS[0]);   // 21: DX CLUSTER'daki "yeni bant" bit maskesi buna dayanır (< 31)

// Frekansın defterdeki bant sırası (QSO_BANDS[]); bant dışıysa -1
static int qsoBandIdx(uint32_t hz) {
  for (int i = 0; i < QSO_BAND_N; i++) {
    if (hz >= QSO_BANDS[i].lo && hz <= QSO_BANDS[i].hi) return i;
  }
  return -1;
}

static const char* qsoBand(uint32_t hz) {
  const int i = qsoBandIdx(hz);
  return i >= 0 ? QSO_BANDS[i].name : nullptr;
}

// Aynı çağrı işareti aynı bant ve modda defterde başka bir kayıtta zaten var mı (DUPE)
static bool qsoIsDupe(const char* call, uint32_t freqHz, uint8_t mode, int excludeIdx) {
  if (!qsoLog || !call || !call[0]) return false;
  const char* b1 = qsoBand(freqHz);
  for (int i = 0; i < qsoCount; i++) {
    if (i == excludeIdx) continue;
    if (qsoLog[i].mode != mode) continue;
    if (strcasecmp(qsoLog[i].call, call) != 0) continue;
    const char* b2 = qsoBand(qsoLog[i].freqHz);
    if (b1 && b2) { if (strcmp(b1, b2) == 0) return true; }
    else if (!b1 && !b2) {
      const int64_t df = (int64_t)qsoLog[i].freqHz - (int64_t)freqHz;
      if (df >= -50000 && df <= 50000) return true;
    }
  }
  return false;
}

// Yeni kayıt ekler; sırasını döner (yer yoksa ya da bilgi hatalıysa -1, nedeni err'de)
// Kendi konumumuz: GPS konumu varsa o, yoksa konum ayarı
static void gpsMyPos(double& lat, double& lon, uint8_t& src);
static void qsoSetMyPos(int i) {                         // (Arduino: işlev imzasında yapı türü olmaz)
  Qso& q = qsoLog[i];
  double lat, lon;
  uint8_t src;
  gpsMyPos(lat, lon, src);
  q.myLat = (int32_t)lround(lat * 1e5);
  q.myLon = (int32_t)lround(lon * 1e5);
  maidenhead(lat, lon, q.myGrid);
  q.myGrid[6] = 0;
  q.mySrc = src;
}

// ADIF konum biçimi: "N040 39.084" (yön, 3 haneli derece, dakika)
static void adifLoc(char* out, size_t n, int32_t e5, bool lat) {
  const char hemi = lat ? (e5 < 0 ? 'S' : 'N') : (e5 < 0 ? 'W' : 'E');
  const double v = fabs(e5 / 1e5);
  int deg = (int)v;
  double mn = (v - deg) * 60.0;
  if (mn >= 59.9995) { mn = 0; deg++; }
  snprintf(out, n, "%c%03d %06.3f", hemi, deg, mn);
}

static int qsoAdd(const char* call, double mhz, int mode, const char* sent, const char* rcvd, const char* note, char* err, size_t en) {
  qsoLoad();
  char c[12];
  if (qsoLog == nullptr)                         { snprintf(err, en, "no memory for the logbook"); return -1; }
  if (qsoCount >= QSO_MAX)                       { snprintf(err, en, "logbook full: download the ADIF file, then clear"); return -1; }
  if (!qsoCallOk(call, c, sizeof(c)))            { snprintf(err, en, "callsign: 3-11 letters and digits"); return -1; }
  if (!(mhz >= 0.1 && mhz <= 4000.0))            { snprintf(err, en, "frequency: 0.1 .. 4000 MHz"); return -1; }
  if (mode < 0 || mode >= QSO_MODES)             { snprintf(err, en, "mode: unknown"); return -1; }
  if (!qsoRstOk(sent) || !qsoRstOk(rcvd))        { snprintf(err, en, "report: 1-3 digits, e.g. 59, 599 or -12"); return -1; }
  if (strlen(note) > 24)                         { snprintf(err, en, "note: at most 24 characters"); return -1; }
  for (const char* s = note; *s; s++) if ((unsigned char)*s < 32 || (unsigned char)*s > 126) { snprintf(err, en, "note: plain characters only"); return -1; }
  const uint32_t hz = (uint32_t)llround(mhz * 1e6);
  qsoLastDupe = qsoIsDupe(c, hz, (uint8_t)mode, -1);
  Qso& q = qsoLog[qsoCount];
  memset(&q, 0, sizeof(q));
  const time_t t = time(nullptr);
  q.utc = t > 1700000000 ? (uint32_t)t : 0;              // saat alınmadıysa boş kalır
  q.freqHz = hz;
  q.mode = (uint8_t)mode;
  snprintf(q.call, sizeof(q.call), "%s", c);
  snprintf(q.rstS, sizeof(q.rstS), "%s", sent);
  snprintf(q.rstR, sizeof(q.rstR), "%s", rcvd);
  snprintf(q.note, sizeof(q.note), "%s", note);
  qsoSetMyPos(qsoCount);
  qsoDirty = true;
  return qsoCount++;
}

// Tarih ve saat (UTC). full: "04.12.2026 11:40 UTC", değilse "04.12 11:40"
static void qsoTimeText(uint32_t utc, bool full, char* out, size_t n) {
  struct tm u;
  const time_t t = (time_t)utc;
  if (utc == 0 || !gmtime_r(&t, &u)) { snprintf(out, n, full ? "(not set)" : "--.-- --:--"); return; }
  if (full) snprintf(out, n, "%02d.%02d.%04d %02d:%02d UTC", u.tm_mday, u.tm_mon + 1, u.tm_year + 1900, u.tm_hour, u.tm_min);
  else      snprintf(out, n, "%02d.%02d %02d:%02d", u.tm_mday, u.tm_mon + 1, u.tm_hour, u.tm_min);
}

// "YYYYMMDD HHMM" (veya "YYYYMMDDHHMM" / "YYYY-MM-DD HH:MM") -> UTC Unix zamanı
static bool qsoParseUtcInput(const char* text, uint32_t& outUtc) {
  char d[16];
  size_t n = 0;
  for (const char* p = text; *p && n < 15; p++) {
    if (isdigit((unsigned char)*p)) d[n++] = *p;
  }
  d[n] = 0;
  if (n != 12 && n != 14) return false;
  auto dec2 = [](const char* s) { return (s[0] - '0') * 10 + (s[1] - '0'); };
  const int Y = dec2(d) * 100 + dec2(d + 2);
  const int M = dec2(d + 4), D = dec2(d + 6), h = dec2(d + 8), m = dec2(d + 10);
  const int sec = (n == 14) ? dec2(d + 12) : 0;
  if (Y < 2000 || Y > 2099 || M < 1 || M > 12 || D < 1 || h > 23 || m > 59 || sec > 59) return false;
  static const uint8_t MDAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = (Y % 4 == 0 && (Y % 100 != 0 || Y % 400 == 0));
  const int maxD = MDAYS[M - 1] + (M == 2 && leap ? 1 : 0);
  if (D > maxD) return false;
  char iso[24];
  snprintf(iso, sizeof(iso), "%04d-%02d-%02dT%02d:%02d:%02d", Y, M, D, h, m, sec);
  const double ep = satParseEpoch(iso);
  if (ep <= 0.0) return false;
  outUtc = (uint32_t)llround(ep);
  return true;
}

static size_t adifField(char* out, size_t cap, const char* name, const char* val) {
  if (val == nullptr || !val[0] || cap < 2) return 0;
  const int n = snprintf(out, cap, "<%s:%u>%s ", name, (unsigned)strlen(val), val);
  return (n < 0 || (size_t)n >= cap) ? 0 : (size_t)n;
}

// Dosyanın başlığı (i < 0) ya da i. kaydın ADIF satırı; uzunluğu döner
static size_t qsoAdif(int i, char* out, size_t cap) {
  size_t n = 0;
  char v[32];
  if (i < 0) {
    n = (size_t)snprintf(out, cap, "ADIF export from HamDeck ESP32\r\n");
    n += adifField(out + n, cap - n, "ADIF_VER", "3.1.4");
    n += adifField(out + n, cap - n, "PROGRAMID", "HamDeck ESP32");
    n += adifField(out + n, cap - n, "PROGRAMVERSION", FW_VERSION);
    n += (size_t)snprintf(out + n, cap - n, "<EOH>\r\n");
    return n;
  }
  const Qso& q = qsoLog[i];
  struct tm u;
  const time_t t = (time_t)q.utc;
  n += adifField(out + n, cap - n, "CALL", q.call);
  if (q.utc != 0 && gmtime_r(&t, &u)) {
    snprintf(v, sizeof(v), "%04d%02d%02d", u.tm_year + 1900, u.tm_mon + 1, u.tm_mday);
    n += adifField(out + n, cap - n, "QSO_DATE", v);
    snprintf(v, sizeof(v), "%02d%02d%02d", u.tm_hour, u.tm_min, u.tm_sec);
    n += adifField(out + n, cap - n, "TIME_ON", v);
  }
  n += adifField(out + n, cap - n, "BAND", qsoBand(q.freqHz));
  snprintf(v, sizeof(v), "%.4f", q.freqHz / 1e6);
  n += adifField(out + n, cap - n, "FREQ", v);
  if (q.mode >= 4 && q.mode <= 6) {                       // DMR, C4FM, D-STAR: sayısal ses alt modları (ADIF 3.1.4: D-STAR tireli)
    n += adifField(out + n, cap - n, "MODE", "DIGITALVOICE");
    n += adifField(out + n, cap - n, "SUBMODE", q.mode == 6 ? "D-STAR" : QSO_MODE[q.mode]);
  } else if (q.mode == 8) {                               // FT4, MFSK'nın alt modudur
    n += adifField(out + n, cap - n, "MODE", "MFSK");
    n += adifField(out + n, cap - n, "SUBMODE", "FT4");
  } else {
    n += adifField(out + n, cap - n, "MODE", QSO_MODE[q.mode]);
  }
  n += adifField(out + n, cap - n, "RST_SENT", q.rstS);
  n += adifField(out + n, cap - n, "RST_RCVD", q.rstR);
  // Not "POTA <ref>" veya "SOTA <ref>" ile başlıyorsa ADIF SIG / SIG_INFO alanlarını da üret
  const bool isPota = !strncasecmp(q.note, "POTA ", 5);
  const bool isSota = !strncasecmp(q.note, "SOTA ", 5);
  if (isPota || isSota) {
    const char* p = q.note + 5;
    while (*p == ' ') p++;
    char sigRef[20];
    size_t sk = 0;
    while (*p && *p != ' ' && *p != ',' && sk < sizeof(sigRef) - 1) sigRef[sk++] = *p++;
    sigRef[sk] = 0;
    if (sigRef[0]) {
      n += adifField(out + n, cap - n, "SIG", isPota ? "POTA" : "SOTA");
      n += adifField(out + n, cap - n, "SIG_INFO", sigRef);
    }
  }
  n += adifField(out + n, cap - n, "COMMENT", q.note);
  if (cfgCall[0]) {                                       // kendi çağrı işaretimiz (tam uzunluk, SSID'siz)
    snprintf(v, sizeof(v), "%s", cfgCall);
    char* dash = strchr(v, '-');
    if (dash) *dash = 0;
    n += adifField(out + n, cap - n, "STATION_CALLSIGN", v);
  }
  if (q.mySrc != 0 && q.myGrid[0]) {                     // görüşme anındaki konumumuz
    n += adifField(out + n, cap - n, "MY_GRIDSQUARE", q.myGrid);
    adifLoc(v, sizeof(v), q.myLat, true);
    n += adifField(out + n, cap - n, "MY_LAT", v);
    adifLoc(v, sizeof(v), q.myLon, false);
    n += adifField(out + n, cap - n, "MY_LON", v);
  } else {                                                // (v5.16'dan önceki kayıtlar: bugünkü konum ayarı)
    maidenhead(homeLat, homeLon, v);
    n += adifField(out + n, cap - n, "MY_GRIDSQUARE", v);
  }
  n += (size_t)snprintf(out + n, cap - n, "<EOR>\r\n");
  return n;
}

static void qsoBuildFiltered() {
  qsoFiltCount = 0;
  for (int i = qsoCount - 1; i >= 0; i--) {
    if (qsoFind[0]) {
      // Büyük/küçük harf duyarsız alt-dize araması (q.call ve qsoFind zaten büyük harf)
      if (strstr(qsoLog[i].call, qsoFind) == nullptr) continue;
    }
    qsoFiltIdx[qsoFiltCount++] = (uint16_t)i;
  }
}

static void drawLogStats() {
  char buf[96];
  int uniqCalls = 0, uniqCty = 0;
  static const char* const STAT_BANDS[] = {"2190m", "630m", "160m", "80m", "60m", "40m", "30m", "20m", "17m", "15m", "12m", "10m", "6m", "4m", "2m", "1.25m", "70cm", "33cm", "23cm", "13cm", "9cm"};
  const int NB = (int)(sizeof(STAT_BANDS) / sizeof(STAT_BANDS[0]));
  uint16_t bandCnt[22] = {0};
  uint16_t otherBand = 0;
  uint16_t modeCnt[QSO_MODES] = {0};

  for (int i = 0; i < qsoCount; i++) {
    const Qso& q = qsoLog[i];
    bool seenCall = false;
    for (int j = 0; j < i; j++) if (!strcasecmp(qsoLog[j].call, q.call)) { seenCall = true; break; }
    if (!seenCall) uniqCalls++;

    const char* cty = pfxLookup(q.call, nullptr, 0);
    char core[12] = "";
    if (!cty) hamPrefixCore(q.call, core, sizeof(core));
    bool seenCty = false;
    for (int j = 0; j < i; j++) {
      const char* c2 = pfxLookup(qsoLog[j].call, nullptr, 0);
      if (cty && c2) { if (!strcmp(cty, c2)) { seenCty = true; break; } }
      else if (!cty && !c2) {
        char k2[12] = "";
        hamPrefixCore(qsoLog[j].call, k2, sizeof(k2));
        if (!strcmp(core, k2)) { seenCty = true; break; }
      }
    }
    if (!seenCty && (cty || core[0])) uniqCty++;

    const char* b = qsoBand(q.freqHz);
    bool matchedB = false;
    if (b) {
      for (int bi = 0; bi < NB; bi++) if (!strcmp(b, STAT_BANDS[bi])) { bandCnt[bi]++; matchedB = true; break; }
    }
    if (!matchedB) otherBand++;
    if (q.mode < QSO_MODES) modeCnt[q.mode]++;
  }

  // Özet kartları
  lcd.drawRect(16, 92, 144, 54, greenDim);
  lcd.drawRect(168, 92, 144, 54, greenDim);
  lcd.drawRect(320, 92, 144, 54, greenDim);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("TOTAL QSOs", 88, 97);
  lcd.drawString("UNIQUE CALLS", 240, 97);
  lcd.drawString("DXCC / COUNTRIES", 392, 97);
  lcd.setTextSize(3);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%d", qsoCount);  lcd.drawString(buf, 88, 114);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%d", uniqCalls); lcd.drawString(buf, 240, 114);
  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%d", uniqCty);   lcd.drawString(buf, 392, 114);

  // Sol sütun: Bant dağılımı (en çok 10 satır)
  lcd.drawRect(16, 154, 218, 240, greenDark);
  lcd.drawRect(246, 154, 218, 240, greenDark);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString("BY BAND", 125, 160);
  lcd.drawString("BY MODE", 355, 160);
  lcd.drawFastHLine(22, 172, 206, greenDark);
  lcd.drawFastHLine(252, 172, 206, greenDark);

  int by = 178, bShown = 0;
  for (int bi = 0; bi < NB && bShown < 10; bi++) {
    if (!bandCnt[bi]) continue;
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString(STAT_BANDS[bi], 24, by);
    const int barW = qsoCount > 0 ? (int)((long)bandCnt[bi] * 86L / qsoCount) : 0;
    lcd.fillRect(92, by + 4, barW > 2 ? barW : 2, 10, green);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%u", (unsigned)bandCnt[bi]);
    lcd.drawString(buf, 226, by);
    by += 21;
    bShown++;
  }
  if (otherBand && bShown < 10) {
    lcd.setTextDatum(top_left); lcd.setTextSize(2); lcd.setTextColor(greenDim, TFT_BLACK); lcd.drawString("other", 24, by);
    lcd.setTextDatum(top_right); snprintf(buf, sizeof(buf), "%u", (unsigned)otherBand); lcd.drawString(buf, 226, by);
    bShown++;
  }
  if (bShown == 0) { lcd.setTextDatum(middle_center); lcd.setTextSize(1); lcd.setTextColor(greenDim, TFT_BLACK); lcd.drawString("no contacts", 125, 270); }

  // Sağ sütun: Mod dağılımı
  int my = 178, mShown = 0;
  for (int mi = 0; mi < QSO_MODES && mShown < 10; mi++) {
    if (!modeCnt[mi]) continue;
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString(QSO_MODE[mi], 254, my);
    const int barW = qsoCount > 0 ? (int)((long)modeCnt[mi] * 74L / qsoCount) : 0;
    lcd.fillRect(334, my + 4, barW > 2 ? barW : 2, 10, TFT_CYAN);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%u", (unsigned)modeCnt[mi]);
    lcd.drawString(buf, 456, my);
    my += 21;
    mShown++;
  }
  if (mShown == 0) { lcd.setTextDatum(middle_center); lcd.setTextSize(1); lcd.setTextColor(greenDim, TFT_BLACK); lcd.drawString("no contacts", 355, 270); }
}

static void drawLog() {
  char buf[96], tm[48];
  qsoLoad();
  qsoBuildFiltered();
  const int pages = qsoFiltCount > 0 ? (qsoFiltCount + LOG_VROWS - 1) / LOG_VROWS : 1;
  if (qsoPage >= pages) qsoPage = pages - 1;
  if (qsoPage < 0) qsoPage = 0;
  uiTitle(qsoStatsMode ? "LOGBOOK - STATS" : "LOGBOOK");
  if (qsoFind[0]) snprintf(buf, sizeof(buf), "FIND: %.9s", qsoFind);
  else            snprintf(buf, sizeof(buf), "FIND");
  uiButton(LOG_FIND_X, LOG_TB_Y, LOG_FIND_W, LOG_TB_H, buf, qsoFind[0] != 0);
  uiButton(LOG_CLR_X,  LOG_TB_Y, LOG_CLR_W,  LOG_TB_H, "CLR", qsoFind[0] != 0);
  uiButton(LOG_STAT_X, LOG_TB_Y, LOG_STAT_W, LOG_TB_H, qsoStatsMode ? "LIST" : "STATS", qsoStatsMode);
  if (qsoStatsMode) {
    drawLogStats();
  } else {
    lcd.setTextSize(1);
    lcd.setTextDatum(top_center);
    lcd.setTextColor(qsoSaveFailed ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
    if (qsoSaveFailed)   snprintf(buf, sizeof(buf), "COULD NOT STORE THE LOGBOOK - it is kept until power off");
    else if (qsoFind[0]) snprintf(buf, sizeof(buf), "%d match%s of %d contacts (filter: %s) - page %d / %d", qsoFiltCount, qsoFiltCount == 1 ? "" : "es", qsoCount, qsoFind, qsoPage + 1, pages);
    else                 snprintf(buf, sizeof(buf), "%d of %d contacts - newest first - UTC - page %d / %d", qsoCount, QSO_MAX, qsoPage + 1, pages);
    lcd.drawString(buf, 240, 85);
    if (qsoFiltCount == 0) {
      if (qsoCount == 0) {
        uiCenterText("No contacts yet.", 186, TFT_WHITE);
        uiCenterText("After a QSO tap NEW and", 224, green);
        uiCenterText("type the callsign.", 248, green);
      } else {
        uiCenterText("No contacts match filter.", 210, TFT_YELLOW);
      }
    }
    for (int r = 0; r < LOG_VROWS; r++) {
      const int k = qsoPage * LOG_VROWS + r;
      if (k >= qsoFiltCount) break;
      const int i = (int)qsoFiltIdx[k];
      const Qso& q = qsoLog[i];
      const int y = LOG_VY0 + r * LOG_VH;
      const bool dupe = qsoIsDupe(q.call, q.freqHz, q.mode, i);
      lcd.drawFastHLine(10, y + LOG_VH - 1, 460, greenDim);
      lcd.setTextDatum(middle_left);
      lcd.setTextSize(2);
      qsoTimeText(q.utc, false, tm, sizeof(tm));
      lcd.setTextColor(green, TFT_BLACK);
      lcd.drawString(tm, 10, y + LOG_VH / 2);
      snprintf(buf, sizeof(buf), "%-10.10s%8.3f %s", q.call, q.freqHz / 1e6, QSO_MODE[q.mode]);
      lcd.setTextColor(dupe ? (uint16_t)TFT_YELLOW : greenBright, TFT_BLACK);
      lcd.drawString(buf, 150, y + LOG_VH / 2);
    }
  }
  uiButton(LOG_PREV_X, LOG_BTN_Y, LOG_PN_W, LOG_BTN_H, "<", false);
  uiButton(LOG_NEW_X, LOG_BTN_Y, LOG_MID_W, LOG_BTN_H, "NEW", true);
  uiButton(LOG_BACK_X, LOG_BTN_Y, LOG_MID_W, LOG_BTN_H, "BACK", false);
  uiButton(LOG_NEXT_X, LOG_BTN_Y, LOG_PN_W, LOG_BTN_H, ">", false);
}

static void drawLogQsoRow(int row) {
  char v[48], tbuf[36];
  const Qso& q = qsoLog[qsoSel];
  switch (row) {
    case LQ_CALL: snprintf(v, sizeof(v), "%s >", q.call);                    drawValueRow(row, "CALLSIGN", v);  break;
    case LQ_TIME: qsoTimeText(q.utc, true, tbuf, sizeof(tbuf)); snprintf(v, sizeof(v), "%s >", tbuf); drawValueRow(row, "TIME", v); break;
    case LQ_FREQ: snprintf(v, sizeof(v), "%.4f MHz >", q.freqHz / 1e6);      drawValueRow(row, "FREQUENCY", v); break;
    case LQ_MODE: drawValueRow(row, "MODE", QSO_MODE[q.mode]);               break;
    case LQ_RSTS: snprintf(v, sizeof(v), "%s >", q.rstS);                    drawValueRow(row, "REPORT SENT", v); break;
    case LQ_RSTR: snprintf(v, sizeof(v), "%s >", q.rstR);                    drawValueRow(row, "REPORT RECEIVED", v); break;
    default:      snprintf(v, sizeof(v), "%.24s >", q.note[0] ? q.note : "(none)"); drawValueRow(row, "NOTE", v); break;
  }
}

// Çağrı işaretinin ülkesi (PREFIX LOOKUP tablosundan) + DUPE uyarısı, satırların altında küçük yazıyla
static void drawLogQsoCountry() {
  char buf[120], block[12];
  const Qso& q = qsoLog[qsoSel];
  const bool dupe = qsoIsDupe(q.call, q.freqHz, q.mode, qsoSel);
  const char* name = pfxLookup(q.call, block, sizeof(block));
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextPadding(450);
  lcd.setTextColor(dupe ? (uint16_t)TFT_YELLOW : green, TFT_BLACK);
  char my[48] = "";
  if (q.mySrc && q.myGrid[0]) snprintf(my, sizeof(my), "%sfrom %s (%s)", name ? " - " : "", q.myGrid, q.mySrc == 2 ? "GPS" : "location setting");
  if (dupe) {
    snprintf(buf, sizeof(buf), "DUPE (same band & mode) - %s%s%.24s", q.call, name ? ": " : "", name ? name : "");
  } else if (name) {
    snprintf(buf, sizeof(buf), "%s: %.30s%s", q.call, name, my);
  } else {
    snprintf(buf, sizeof(buf), "%s", my[0] == ' ' ? my + 3 : my);
  }
  lcd.drawString(buf, 240, 393);
  lcd.setTextPadding(0);
}

static void drawLogQsoButtons() {
  const bool sure = qsoDelMs != 0 && millis() - qsoDelMs < 4000;
  uiButton(LQ_DEL_X, LOG_BTN_Y, LQ_BTN_W, LOG_BTN_H, sure ? "TAP AGAIN" : "DELETE", sure);
  uiButton(LQ_BACK_X, LOG_BTN_Y, LQ_BTN_W, LOG_BTN_H, "BACK", false);
}

static void drawLogQso() {
  if (qsoLog == nullptr || qsoSel < 0 || qsoSel >= qsoCount) { screen = SCR_LOG; drawLog(); return; }
  uiTitle("CONTACT");
  const Qso& q = qsoLog[qsoSel];
  if (qsoIsDupe(q.call, q.freqHz, q.mode, qsoSel)) {
    const uint16_t warnBg = uiRgb(200, 50, 20);
    lcd.fillRoundRect(392, 10, 74, 24, 4, warnBg);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, warnBg);
    lcd.drawString("DUPE", 429, 22);
  }
  for (int i = 0; i < LQ_ROWS; i++) drawLogQsoRow(i);
  drawLogQsoCountry();
  drawLogQsoButtons();
}

static void logKeyboardDone(bool ok) {
  if (kbPurpose == KB_LOG_FIND) {
    if (ok) {
      size_t k = 0;
      for (const char* p = kbText; *p && k < sizeof(qsoFind) - 1; p++) {
        if (*p != ' ') qsoFind[k++] = (char)toupper((unsigned char)*p);
      }
      qsoFind[k] = 0;
      qsoPage = 0;
      qsoStatsMode = false;
    }
    showScreen(SCR_LOG);
    return;
  }
  if (kbPurpose == KB_LOG_CALL && qsoSel < 0) {           // yeni kayıt: frekans ve mod bir öncekinden
    if (!ok || !kbText[0]) { showScreen(SCR_LOG); return; }
    char err[64] = "";
    const double mhz = qsoCount > 0 ? qsoLog[qsoCount - 1].freqHz / 1e6 : 145.5;
    const int mode = qsoCount > 0 ? qsoLog[qsoCount - 1].mode : 0;
    const int i = qsoAdd(kbText, mhz, mode, qsoRstFor(mode), qsoRstFor(mode), "", err, sizeof(err));
    if (i < 0) { snprintf(err, sizeof(err), "%.28s", qsoCount >= QSO_MAX ? "LOGBOOK FULL (500)" : "INVALID: e.g. TA1ABC"); kbShowError(err); return; }
    qsoSel = i;
    qsoPage = 0;
    qsoDelMs = 0;
    showScreen(SCR_LOG_QSO);
    return;
  }
  if (qsoLog == nullptr || qsoSel < 0 || qsoSel >= qsoCount) { showScreen(SCR_LOG); return; }
  Qso& q = qsoLog[qsoSel];
  if (ok) {
    if (kbPurpose == KB_LOG_CALL) {
      char c[12];
      if (!qsoCallOk(kbText, c, sizeof(c))) { kbShowError("INVALID: e.g. TA1ABC"); return; }
      snprintf(q.call, sizeof(q.call), "%s", c);
    } else if (kbPurpose == KB_LOG_TIME) {
      uint32_t newUtc = 0;
      if (!qsoParseUtcInput(kbText, newUtc)) { kbShowError("USE YYYYMMDD HHMM (UTC)"); return; }
      q.utc = newUtc;
    } else if (kbPurpose == KB_LOG_FREQ) {
      double mhz = 0;
      if (!calcParse(kbText, 0.1, 4000.0, mhz)) { kbShowError("INVALID: 0.1 .. 4000 MHz"); return; }
      q.freqHz = (uint32_t)llround(mhz * 1e6);
    } else if (kbPurpose == KB_LOG_RSTS || kbPurpose == KB_LOG_RSTR) {
      if (!qsoRstOk(kbText)) { kbShowError("INVALID: e.g. 59, 599, -12"); return; }
      snprintf(kbPurpose == KB_LOG_RSTS ? q.rstS : q.rstR, 4, "%.3s", kbText);
    } else {
      snprintf(q.note, sizeof(q.note), "%.24s", kbText);
    }
    qsoDirty = true;
  }
  showScreen(SCR_LOG_QSO);
}

static void logTap(int x, int y) {
  char v[20];
  if (screen == SCR_LOG) {
    if (inRect(x, y, LOG_FIND_X, LOG_TB_Y, LOG_FIND_W, LOG_TB_H)) {
      openKeyboard(KB_LOG_FIND, "FIND CALLSIGN", "substring match; empty = show all", qsoFind, 11, 1);
      return;
    }
    if (inRect(x, y, LOG_CLR_X, LOG_TB_Y, LOG_CLR_W, LOG_TB_H)) {
      if (qsoFind[0]) { qsoFind[0] = 0; qsoPage = 0; qsoStatsMode = false; showScreen(SCR_LOG); }
      return;
    }
    if (inRect(x, y, LOG_STAT_X, LOG_TB_Y, LOG_STAT_W, LOG_TB_H)) {
      qsoStatsMode = !qsoStatsMode;
      showScreen(SCR_LOG);
      return;
    }
    if (y >= LOG_BTN_Y - 4) {
      const int pages = qsoFiltCount > 0 ? (qsoFiltCount + LOG_VROWS - 1) / LOG_VROWS : 1;
      if (inRect(x, y, LOG_BACK_X, LOG_BTN_Y, LOG_MID_W, LOG_BTN_H))      { qsoStatsMode = false; showScreen(SCR_DX_MENU); }
      else if (inRect(x, y, LOG_NEW_X, LOG_BTN_Y, LOG_MID_W, LOG_BTN_H)) { qsoSel = -1; qsoStatsMode = false; openKeyboard(KB_LOG_CALL, "CALLSIGN WORKED", "new contact: time is taken now", "", 11, 1); }
      else if (!qsoStatsMode && inRect(x, y, LOG_PREV_X, LOG_BTN_Y, LOG_PN_W, LOG_BTN_H)) { if (qsoPage > 0) { qsoPage--; showScreen(SCR_LOG); } }
      else if (!qsoStatsMode && inRect(x, y, LOG_NEXT_X, LOG_BTN_Y, LOG_PN_W, LOG_BTN_H)) { if (qsoPage + 1 < pages) { qsoPage++; showScreen(SCR_LOG); } }
      return;
    }
    if (!qsoStatsMode && y >= LOG_VY0 && y < LOG_VY0 + LOG_VROWS * LOG_VH) {
      const int k = qsoPage * LOG_VROWS + (y - LOG_VY0) / LOG_VH;
      if (k >= 0 && k < qsoFiltCount) { qsoSel = (int)qsoFiltIdx[k]; qsoDelMs = 0; showScreen(SCR_LOG_QSO); }
    }
    return;
  }
  // SCR_LOG_QSO
  if (qsoLog == nullptr || qsoSel < 0 || qsoSel >= qsoCount) { showScreen(SCR_LOG); return; }
  Qso& q = qsoLog[qsoSel];
  if (inRect(x, y, LQ_BACK_X, LOG_BTN_Y, LQ_BTN_W, LOG_BTN_H)) { showScreen(SCR_LOG); return; }
  if (inRect(x, y, LQ_DEL_X, LOG_BTN_Y, LQ_BTN_W, LOG_BTN_H)) {
    if (qsoDelMs != 0 && millis() - qsoDelMs < 4000) {      // ikinci dokunuş: sil
      memmove(&qsoLog[qsoSel], &qsoLog[qsoSel + 1], sizeof(Qso) * (size_t)(qsoCount - 1 - qsoSel));
      qsoCount--;
      qsoSel = -1;
      qsoDelMs = 0;
      qsoDirty = true;
      showScreen(SCR_LOG);
    } else {
      qsoDelMs = millis() ? millis() : 1;
      drawLogQsoButtons();
    }
    return;
  }
  for (int row = 0; row < LQ_ROWS; row++) {
    if (!inRect(x, y, SET_X, SET_Y0 + row * SET_DY, SET_W, SET_H)) continue;
    switch (row) {
      case LQ_CALL: openKeyboard(KB_LOG_CALL, "CALLSIGN WORKED", "", q.call, 11, 1); break;
      case LQ_TIME: {
        struct tm u;
        const time_t t = q.utc != 0 ? (time_t)q.utc : time(nullptr);
        if (t > 1700000000L && gmtime_r(&t, &u)) {
          snprintf(v, sizeof(v), "%04d%02d%02d %02d%02d", u.tm_year + 1900, u.tm_mon + 1, u.tm_mday, u.tm_hour, u.tm_min);
        } else {
          v[0] = 0;
        }
        openKeyboard(KB_LOG_TIME, "UTC DATE TIME", "YYYYMMDD HHMM, e.g. 20261207 1830", v, 13, 2);
        break;
      }
      case LQ_FREQ: snprintf(v, sizeof(v), "%.4f", q.freqHz / 1e6); openKeyboard(KB_LOG_FREQ, "FREQUENCY MHz", "e.g. 145.500 or 14.074", v, 10, 2); break;
      case LQ_MODE: {
        const bool ds = qsoRstDefault(q.rstS), dr = qsoRstDefault(q.rstR);
        q.mode = (uint8_t)((q.mode + 1) % QSO_MODES);
        if (ds) snprintf(q.rstS, sizeof(q.rstS), "%s", qsoRstFor(q.mode));      // dokunulmamış rapor moda uyar (59 / 599)
        if (dr) snprintf(q.rstR, sizeof(q.rstR), "%s", qsoRstFor(q.mode));
        lcd.fillScreen(TFT_BLACK);                        // hemen sakla (güç kesintisinde kayıp olmasın)
        qsoSave();
        drawLogQso();
        break;
      }
      case LQ_RSTS: openKeyboard(KB_LOG_RSTS, "REPORT SENT", "e.g. 59, 599 or -12", q.rstS, 3, 2); break;
      case LQ_RSTR: openKeyboard(KB_LOG_RSTR, "REPORT RECEIVED", "e.g. 59, 599 or -12", q.rstR, 3, 2); break;
      case LQ_NOTE: openKeyboard(KB_LOG_NOTE, "NOTE", "name, place, rig ...", q.note, 24, 0); break;
      default: break;
    }
    return;
  }
}

// (GPS kodu 50_gps.ino dosyasındadır)

// ---------- Watchlist: DX Cluster & POTA/SOTA çağrı / önek uyarı listesi (NVS "watch") ----------
static char hamWatch[96] = "";                          // virgülle ayrılmış önek/çağrı listesi, ör. "TA,3Y0,W1AW"
struct WatchHit { char call[13]; uint32_t khz; uint32_t ms; };
static WatchHit* watchHits = nullptr;   // 5.52: PSRAM (memInit)
static int      watchHitN = 0;

static void hamWatchSave() {
  lcd.fillScreen(TFT_BLACK);                            // (kayıt sırasında ekran titrer)
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putString("watch", hamWatch);
  prefs.end();
}

static void hamWatchResetHits() { watchHitN = 0; }

// İzleme listesi eşleşmesi: 0 yok, 1 çağrı işareti / önek, 2 spot yorumunda geçen sözcük.
// Yorum sözcüğü '?' ile başlar ("?IOTA", "?SES"); alt çizgi boşluk yerine geçer ("?SPECIAL_EVENT").
// Sözcük sınırı aranır: "?SES" yalnızca ayrı duran SES'e uyar, "SESSION" içindekine değil.
static int hamWatchKind(const char* call, const char* comment) {
  if (!hamWatch[0]) return 0;
  char uc[16] = "", core[16] = "", cm[40] = "";
  size_t ul = 0, cl = 0;
  if (call) {
    for (const char* p = call; *p && ul < sizeof(uc) - 1; p++) uc[ul++] = (char)toupper((unsigned char)*p);
    uc[ul] = 0;
    hamPrefixCore(uc, core, sizeof(core));
  }
  if (comment) {
    for (const char* p = comment; *p && cl < sizeof(cm) - 1; p++) cm[cl++] = (char)toupper((unsigned char)*p);
    cm[cl] = 0;
  }
  int kind = 0;
  const char* p = hamWatch;
  while (*p) {
    while (*p == ' ' || *p == ',') p++;
    if (!*p) break;
    char tok[24];
    size_t tl = 0;
    while (*p && *p != ',') {
      if (*p != ' ' && tl < sizeof(tok) - 1) tok[tl++] = *p == '_' ? ' ' : (char)toupper((unsigned char)*p);
      p++;
    }
    tok[tl] = 0;
    if (tl == 0) continue;
    if (tok[0] == '?') {                                  // yorum sözcüğü (en az iki harf)
      if (tl >= 3 && cm[0] && dxcWordHas(cm, tok + 1)) kind = 2;
      continue;
    }
    if (uc[0] && (strncmp(uc, tok, tl) == 0 || (core[0] && strncmp(core, tok, tl) == 0))) return 1;
  }
  return kind;
}

static bool hamWatchMatches(const char* call) {
  return hamWatchKind(call, nullptr) == 1;
}

// comment: spot yorumu (yoksa nullptr; POTA / SOTA yalnızca çağrı işaretine bakar)
static void hamWatchAlertSpot(const char* call, const char* comment, uint64_t hz) {
  const int kind = hamWatchKind(call, comment);
  if (!kind) return;
  const uint32_t now = millis();
  const uint32_t khz = (uint32_t)(hz / 1000ULL);
  for (int i = 0; i < watchHitN; i++) {
    const int32_t dk = (int32_t)watchHits[i].khz - (int32_t)khz;
    if (!strcasecmp(watchHits[i].call, call) && dk >= -2 && dk <= 2 && now - watchHits[i].ms < 600000UL) return;
  }
  int slot = 0;
  if (watchHitN < 16) slot = watchHitN++;
  else {                                                  // dolu: en eskisinin yerine
    for (int i = 1; i < 16; i++) if ((int32_t)(watchHits[i].ms - watchHits[slot].ms) < 0) slot = i;
  }
  snprintf(watchHits[slot].call, sizeof(watchHits[slot].call), "%.12s", call);
  watchHits[slot].khz = khz;
  watchHits[slot].ms = now;
  Serial.printf("WATCH alert: %s @ %.3f MHz%s%s\n", call, hz / 1e6, kind == 2 ? " (comment word)" : "", sndQuietNow() ? " (quiet)" : "");
  if (sndVol > 0 && !sndQuietNow() && sndBegin()) sndTone(1);
}

static void hamWatchAlert(const char* call, uint64_t hz) {
  hamWatchAlertSpot(call, nullptr, hz);
}

// ---------- POTA / SOTA spotları: sayfalar (HAM RADIO > POTA) ----------
enum { PF_ALL = 0, PF_NEAR, PF_CW, PF_PHONE, PF_DIGI, PF_COUNT };
static const char* const POTA_FILTER[PF_COUNT] = {"ALL", "NEAR", "CW", "SSB", "DIGI"};
const int PB_FIL_X = 98, PB_FIL_W = 160, PB_BACK_X = 266, PB_BACK_W = 116;       // FILTER düğmesi seçili süzgeci de yazar
const int SPOT_TAB_Y = 44, SPOT_TAB_H = 30, SPOT_TAB_W = 215;
const int SPOT_ROWS = 7, SPOT_Y0 = 92, SPOT_H = 44;
const float POTA_NEAR_KM = 3000.0f;
const uint16_t SPOT_NO_DIST = 0xFFFF;
static uint8_t  potaFilter = PF_ALL;
static uint8_t  potaView[POTA_MAX];                     // süzgeçten geçenlerin potaSpots[] içindeki yerleri
static int      potaViewCount = 0, potaPage = 0, potaSel = -1;
static uint32_t potaDrawMs = 0;
static char     potaNote[28] = "";

static bool spotHasPos(float lat, float lon) { return fabsf(lat) > 1e-4f || fabsf(lon) > 1e-4f; }

static int potaModeClass(const char* m) {               // 0 CW, 1 fonik, 2 sayısal
  if (!strcasecmp(m, "CW")) return 0;
  if (!m[0] || !strcasecmp(m, "SSB") || !strcasecmp(m, "USB") || !strcasecmp(m, "LSB") || !strcasecmp(m, "FM") || !strcasecmp(m, "AM")) return 1;
  return 2;
}

static void potaRecomputeDist() {
  if (potaSpots == nullptr || potaCount <= 0) return;
  for (int i = 0; i < potaCount; i++) {
    if (!spotHasPos(potaSpots[i].lat, potaSpots[i].lon)) {
      potaSpots[i].distKm = SPOT_NO_DIST;
    } else {
      const float km = distanceKm(homeLat, homeLon, potaSpots[i].lat, potaSpots[i].lon);
      potaSpots[i].distKm = (uint16_t)(km > 65000.0f ? 65000.0f : km);
    }
  }
}

static void potaBuildView() {
  potaViewCount = 0;
  for (int i = 0; i < potaCount; i++) {
    const PotaSpot& s = potaSpots[i];
    if (s.qrt) continue;                                // bırakmış aktivatörler gösterilmez
    if (potaFilter == PF_NEAR && (s.distKm == SPOT_NO_DIST || s.distKm > POTA_NEAR_KM)) continue;
    if (potaFilter >= PF_CW && potaModeClass(s.mode) != potaFilter - PF_CW) continue;
    potaView[potaViewCount++] = (uint8_t)i;
  }
  const int pages = potaViewCount > 0 ? (potaViewCount + SPOT_ROWS - 1) / SPOT_ROWS : 1;
  if (potaPage >= pages) potaPage = pages - 1;
  if (potaPage < 0) potaPage = 0;
}

static void potaAge(uint32_t unix, char* out, size_t n) {
  const uint32_t now = (uint32_t)time(nullptr);
  if (unix == 0 || now < 1700000000UL || now < unix) { snprintf(out, n, "--"); return; }
  const uint32_t m = (now - unix) / 60;
  if (m < 100) snprintf(out, n, "%lu min", (unsigned long)m); else snprintf(out, n, "%lu h", (unsigned long)(m / 60));
}

static void potaRequest() {
  if (potaBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED) return;
  if (potaSpots == nullptr) potaSpots = (PotaSpot*)ps_malloc(sizeof(PotaSpot) * POTA_MAX);
  if (potaPend == nullptr)  potaPend = (PotaSpot*)ps_malloc(sizeof(PotaSpot) * POTA_MAX);
  if (potaSpots == nullptr || potaPend == nullptr) return;
  potaTriedUnix = (uint32_t)time(nullptr);
  potaBusy = true;
  potaJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

static void drawSpots() {
  char buf[96], a[16];
  potaBuildView();
  const int pages = potaViewCount > 0 ? (potaViewCount + SPOT_ROWS - 1) / SPOT_ROWS : 1;
  uiTitle(spotSotaMode ? "SOTA SPOTS" : "POTA SPOTS");
  uiButton(20, SPOT_TAB_Y, SPOT_TAB_W, SPOT_TAB_H, "POTA", !spotSotaMode);
  uiButton(245, SPOT_TAB_Y, SPOT_TAB_W, SPOT_TAB_H, SOTA_API_ALLOWED ? "SOTA" : "SOTA (OFF)", spotSotaMode);
  potaDrawMs = millis();
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(potaHttp != 0 ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  if (WiFi.status() != WL_CONNECTED)      snprintf(buf, sizeof(buf), "NO WIFI");
  else if (potaBusy && potaCount == 0)    snprintf(buf, sizeof(buf), spotSotaMode ? "downloading from sota.org.uk ..." : "downloading from pota.app ...");
  else if (potaHttp != 0)                 snprintf(buf, sizeof(buf), potaCount ? "DOWNLOAD FAILED (%d) - showing last list, retrying" : "DOWNLOAD FAILED (%d) - retrying in 20 s", potaHttp);
  else if (potaFetchedUnix == 0)          snprintf(buf, sizeof(buf), "waiting for the clock ...");
  else { potaAge(potaFetchedUnix, a, sizeof(a)); snprintf(buf, sizeof(buf), "%d %s spots - filter %s - %s ago - page %d / %d", potaViewCount, spotSotaMode ? "SOTA" : "POTA", POTA_FILTER[potaFilter], a, potaPage + 1, pages); }
  lcd.drawString(buf, 240, 78);
  if (potaViewCount == 0 && potaFetchedUnix != 0) uiCenterText(potaCount ? "No spot passes this filter." : "No spots right now.", 220, TFT_WHITE);
  const uint16_t watchBg = uiRgb(42, 34, 0), gold = uiRgb(255, 215, 0);
  for (int r = 0; r < SPOT_ROWS; r++) {
    const int k = potaPage * SPOT_ROWS + r;
    if (k >= potaViewCount) break;
    const PotaSpot& s = potaSpots[potaView[k]];
    const int y = SPOT_Y0 + r * SPOT_H;
    const bool watched = hamWatchMatches(s.act);
    const uint16_t bg = watched ? watchBg : (uint16_t)TFT_BLACK;
    if (watched) lcd.fillRect(10, y, 460, SPOT_H - 1, bg);
    lcd.drawFastHLine(10, y + SPOT_H - 1, 460, watched ? gold : greenDim);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(watched ? gold : greenBright, bg);
    snprintf(buf, sizeof(buf), "%8.3f %-4.4s %-10.10s", s.freqHz / 1e6, s.mode[0] ? s.mode : "?", s.act);
    lcd.drawString(buf, 10, y + 4);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(TFT_YELLOW, bg);
    lcd.drawString(s.loc, 470, y + 4);
    lcd.setTextSize(1);
    lcd.setTextColor(watched ? (uint16_t)TFT_YELLOW : green, bg);
    potaAge(s.unix, a, sizeof(a));
    if (s.distKm != SPOT_NO_DIST) snprintf(buf, sizeof(buf), "%s  %d km", a, (int)s.distKm);
    else                          snprintf(buf, sizeof(buf), "%s", a);
    lcd.drawString(buf, 470, y + 28);
    lcd.setTextDatum(top_left);
    snprintf(buf, sizeof(buf), "%s%s  %.44s", watched ? "* " : "", s.ref, s.name);
    lcd.drawString(buf, 10, y + 28);
  }
  uiButton(LOG_PREV_X, LOG_BTN_Y, LOG_PN_W, LOG_BTN_H, "<", false);
  snprintf(buf, sizeof(buf), "FILTER %s", POTA_FILTER[potaFilter]);
  uiButton(PB_FIL_X, LOG_BTN_Y, PB_FIL_W, LOG_BTN_H, buf, potaFilter != PF_ALL);
  uiButton(PB_BACK_X, LOG_BTN_Y, PB_BACK_W, LOG_BTN_H, "BACK", false);
  uiButton(LOG_NEXT_X, LOG_BTN_Y, LOG_PN_W, LOG_BTN_H, ">", false);
}

static void drawSpot() {
  char v[64], a[16], block[12];
  if (potaSel < 0 || potaSel >= potaCount) { screen = SCR_SPOTS; drawSpots(); return; }
  const PotaSpot& s = potaSpots[potaSel];
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(MARGIN, MARGIN, 470, 470, green);
  if (hamWatchMatches(s.act)) {
    const uint16_t gold = uiRgb(255, 215, 0);
    lcd.fillRoundRect(392, 12, 74, 24, 4, gold);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_BLACK, gold);
    lcd.drawString("WATCH", 429, 24);
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(3);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(s.act, 240, 10);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  const char* country = pfxLookup(s.act, block, sizeof(block));
  lcd.drawString(country ? country : (s.sota ? "SOTA activator" : "POTA activator"), 240, 46);
  lcd.setTextColor(green, TFT_BLACK);
  snprintf(v, sizeof(v), "%s  %s", s.ref, s.loc);
  lcd.drawString(v, 240, 72);
  lcd.setTextSize(1);
  lcd.setTextColor(potaNote[0] ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  lcd.drawString(potaNote[0] ? potaNote : (s.sota ? "Summits on the Air - sota.org.uk" : "Parks on the Air - pota.app"), 240, 104);
  lcd.drawFastHLine(15, 130, 450, greenDark);
  int row = 0;
  snprintf(v, sizeof(v), "%.4f MHz  %s", s.freqHz / 1e6, s.mode);
  detailRow(row++, "FREQUENCY", v, TFT_YELLOW);
  snprintf(v, sizeof(v), "%.24s", s.name);
  detailRow(row++, s.sota ? "SUMMIT" : "PARK", v, TFT_WHITE);
  if (strlen(s.name) > 24) { snprintf(v, sizeof(v), "%.24s", s.name + 24); detailRow(row++, "", v, TFT_WHITE); }
  if (s.grid[0]) detailRow(row++, "LOCATOR", s.grid, TFT_WHITE);
  if (spotHasPos(s.lat, s.lon)) {
    fmtDistance(a, sizeof(a), distanceKm(homeLat, homeLon, s.lat, s.lon));
    const int brgDeg = (((int)lroundf(bearingDeg(homeLat, homeLon, s.lat, s.lon))) % 360 + 360) % 360;
    snprintf(v, sizeof(v), "%.15s  BRG %03d", a, brgDeg);
    detailRow(row++, "DISTANCE", v, TFT_WHITE);
  }
  potaAge(s.unix, a, sizeof(a));
  if (a[0] == '-') snprintf(v, sizeof(v), "time unknown"); else snprintf(v, sizeof(v), "%s ago", a);
  detailRow(row++, "SPOTTED", v, TFT_WHITE);
  if (s.spotter[0]) { snprintf(v, sizeof(v), "%.24s", s.spotter); detailRow(row++, "BY", v, TFT_WHITE); }
  if (s.comment[0]) { snprintf(v, sizeof(v), "%.24s", s.comment); detailRow(row++, "COMMENT", v, TFT_WHITE); }
  uiButton(DET_BACK_X, DET_BTN_Y, DET_BACK_W, DET_BTN_H, "LOG IT", false);
  uiButton(DET_TRACK_X, DET_BTN_Y, DET_TRACK_W, DET_BTN_H, "BACK", false);
}

// Ana döngüden: indirilen listeyi alır; sayfa açıkken yeniler
static void potaService(uint32_t now) {
  if (potaReady) {
    potaReady = false;
    potaBusy = false;
    if (potaPendSota != spotSotaMode) {                 // sekme değişirken gelen eski yanıt: yenisini iste
      potaRequest();
      if (screen == SCR_SPOTS) drawSpots();
      return;
    }
    potaHttp = potaPendHttp;
    if (potaPendHttp == 0) {
      char selAct[12] = "", selRef[14] = "";            // açık spot yeni listede de bulunsun
      if (potaSel >= 0 && potaSel < potaCount) { snprintf(selAct, sizeof(selAct), "%s", potaSpots[potaSel].act); snprintf(selRef, sizeof(selRef), "%s", potaSpots[potaSel].ref); }
      memcpy(potaSpots, potaPend, sizeof(PotaSpot) * (size_t)potaPendCount);
      potaCount = potaPendCount;
      potaRecomputeDist();
      for (int i = 0; i < potaCount; i++) hamWatchAlert(potaSpots[i].act, potaSpots[i].freqHz);
      potaFetchedUnix = (uint32_t)time(nullptr);
      if (screen == SCR_SPOT) {
        int found = -1;
        for (int i = 0; i < potaCount; i++) if (!strcmp(potaSpots[i].act, selAct) && !strcmp(potaSpots[i].ref, selRef)) { found = i; break; }
        if (found >= 0) potaSel = found; else { potaSel = -1; showScreen(SCR_SPOTS); }
      }
    }
    if (screen == SCR_SPOTS) drawSpots();
  }
  if (screen != SCR_SPOTS && screen != SCR_SPOT) return;
  if (screen == SCR_SPOTS && now - potaDrawMs >= 60000UL && !potaBusy) drawSpots();        // "x min ago" yazıları yenilensin
  if (potaBusy) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL || (potaTriedUnix != 0 && unix - potaTriedUnix < (potaHttp != 0 ? POTA_RETRY_S : POTA_MIN_GAP_S))) return;
  if (potaHttp != 0 || potaFetchedUnix == 0 || unix - potaFetchedUnix >= (wifiMetered ? POTA_REFRESH_SAVER_S : POTA_REFRESH_S)) { potaRequest(); if (potaBusy && screen == SCR_SPOTS && potaCount == 0) drawSpots(); }
}

static void potaTap(int x, int y) {
  if (screen == SCR_SPOTS) {
    if (inRect(x, y, 20, SPOT_TAB_Y, SPOT_TAB_W, SPOT_TAB_H) || inRect(x, y, 245, SPOT_TAB_Y, SPOT_TAB_W, SPOT_TAB_H)) {
      const bool nextSota = x >= 245;
      if (nextSota && !SOTA_API_ALLOWED) {              // izin yok: sota.org.uk'a bağlanılmaz
        lcd.setTextSize(1); lcd.setTextDatum(top_center); lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
        lcd.fillRect(0, SPOT_TAB_Y + SPOT_TAB_H + 2, 480, 12, TFT_BLACK);
        lcd.drawString("SOTA: off until sota.org.uk gives permission for its data", 240, SPOT_TAB_Y + SPOT_TAB_H + 3);
        return;
      }
      if (nextSota != spotSotaMode) {
        spotSotaMode = nextSota;
        potaCount = 0;
        potaPage = 0;
        potaSel = -1;
        potaFetchedUnix = 0;
        potaTriedUnix = 0;
        potaHttp = 0;
        potaRequest();
        drawSpots();
      }
      return;
    }
    if (y >= LOG_BTN_Y - 4) {
      const int pages = potaViewCount > 0 ? (potaViewCount + SPOT_ROWS - 1) / SPOT_ROWS : 1;
      if (inRect(x, y, PB_BACK_X, LOG_BTN_Y, PB_BACK_W, LOG_BTN_H))      showScreen(SCR_DX_MENU);
      else if (inRect(x, y, PB_FIL_X, LOG_BTN_Y, PB_FIL_W, LOG_BTN_H)) { potaFilter = (uint8_t)((potaFilter + 1) % PF_COUNT); potaPage = 0; drawSpots(); }
      else if (inRect(x, y, LOG_PREV_X, LOG_BTN_Y, LOG_PN_W, LOG_BTN_H)) { if (potaPage > 0) { potaPage--; drawSpots(); } }
      else if (inRect(x, y, LOG_NEXT_X, LOG_BTN_Y, LOG_PN_W, LOG_BTN_H)) { if (potaPage + 1 < pages) { potaPage++; drawSpots(); } }
      return;
    }
    if (y >= SPOT_Y0 && y < SPOT_Y0 + SPOT_ROWS * SPOT_H) {
      const int k = potaPage * SPOT_ROWS + (y - SPOT_Y0) / SPOT_H;
      if (k < potaViewCount) { potaSel = potaView[k]; potaNote[0] = 0; showScreen(SCR_SPOT); }
    }
    return;
  }
  if (inRect(x, y, DET_TRACK_X, DET_BTN_Y, DET_TRACK_W, DET_BTN_H)) { showScreen(SCR_SPOTS); return; }
  if (inRect(x, y, DET_BACK_X, DET_BTN_Y, DET_BACK_W, DET_BTN_H) && potaSel >= 0 && potaSel < potaCount) {      // deftere yaz: çağrı, frekans, mod, not olarak park/zirve
    const PotaSpot& s = potaSpots[potaSel];
    char err[64] = "";
    const char* m = s.mode;
    const int mode = !strcasecmp(m, "CW") ? 2 : !strcasecmp(m, "FM") ? 0 : !strcasecmp(m, "AM") ? 3
                   : !strcasecmp(m, "DMR") ? 4 : !strcasecmp(m, "C4FM") ? 5
                   : (!strcasecmp(m, "DSTAR") || !strcasecmp(m, "D-STAR")) ? 6
                   : (!strcasecmp(m, "FT8") || !strcasecmp(m, "DATA")) ? 7 : !strcasecmp(m, "FT4") ? 8 : !strcasecmp(m, "RTTY") ? 9 : 1;
    char note[25];
    snprintf(note, sizeof(note), "%s %s", s.sota ? "SOTA" : "POTA", s.ref);
    const int i = qsoAdd(s.act, s.freqHz / 1e6, mode, qsoRstFor(mode), qsoRstFor(mode), note, err, sizeof(err));
    if (i < 0) { snprintf(potaNote, sizeof(potaNote), "%.27s", err[0] ? err : (qsoCount >= QSO_MAX ? "LOGBOOK FULL" : "COULD NOT ADD TO LOGBOOK")); drawSpot(); return; }
    qsoSel = i;
    qsoPage = 0;
    qsoDelMs = 0;
    showScreen(SCR_LOG_QSO);
  }
}

// ---------- HAM RADIO > EMERGENCY: afet, acil sağlık ve IARU / uluslararası acil frekansları ----------
// Sekme 0: T.C. Sağlık Bakanlığı / AFAD VHF-UHF (standart EIA CTCSS tonları).
// Sekme 1: IARU Bölge 1 HF CoA, amatör VHF/UHF çağrı, deniz Ch 16 ve havacılık acil frekansı.
const int EMG_TAB_Y = 44, EMG_TAB_H = 34, EMG_TAB_W = 140;
static const int EMG_TAB_X[3] = {20, 170, 320};          // 5.49: üçüncü sekme QUAKES (deprem sayfasını açar)
static uint8_t hamEmgTab = 0;

static void emgSection(int& y, const char* title, const char* const* head, int cols, const char* const* rows, int nrows) {
  static const int X4[4] = {40, 146, 276, 412}, X3[3] = {90, 240, 390}, X2[2] = {170, 340};
  const int* X = cols == 4 ? X4 : cols == 3 ? X3 : X2;
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.drawString(title, 240, y);
  y += 12;
  lcd.setTextColor(green, TFT_BLACK);
  for (int k = 0; k < cols; k++) lcd.drawString(head[k], X[k], y);
  y += 11;
  lcd.drawFastHLine(20, y, 440, greenDim);
  y += 4;
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  for (int r = 0; r < nrows; r++) {
    for (int k = 0; k < cols; k++) lcd.drawString(rows[r * cols + k], X[k], y);
    y += 20;
  }
  y += 5;
}

static void drawHamEmg() {
  static const char* const H_LINK[3]   = {"", "TX (MHz)", "RX (MHz)"};
  static const char* const R_LINK[6]   = {"1", "435.125", "440.125", "2", "435.150", "440.150"};
  static const char* const H_AFAD[3]   = {"TX (MHz)", "RX (MHz)", "SIMPLEX"};
  static const char* const R_AFAD[3]   = {"147.875", "147.375", "147.875"};
  static const char* const H_HEALTH[4] = {"CH", "TX (MHz)", "RX (MHz)", "CTCSS Hz"};
  static const char* const R_HEALTH[20] = {
    "1", "168.000",  "168.550",  "103.5",
    "2", "168.275",  "168.775",  "107.2",
    "3", "168.2875", "168.7875", "110.9",
    "4", "168.300",  "168.800",  "100.0",
    "5", "168.350",  "168.850",  "94.8"
  };
  static const char* const H_IARU[3]   = {"BAND", "FREQ (kHz)", "MODE"};
  static const char* const R_IARU[15]  = {
    "80 m", "3760",  "LSB",
    "40 m", "7110",  "LSB",
    "20 m", "14300", "USB",
    "17 m", "18160", "USB",
    "15 m", "21360", "USB"
  };
  static const char* const H_INTL[3]   = {"SERVICE", "FREQ (MHz)", "MODE"};
  static const char* const R_INTL[12]  = {
    "2m CALL",   "145.500", "FM",
    "70cm CALL", "433.500", "FM",
    "MARINE 16", "156.800", "FM",
    "AIR DISTR", "121.500", "AM"
  };
  uiTitle("EMERGENCY FREQUENCIES");
  uiButton(EMG_TAB_X[0], EMG_TAB_Y, EMG_TAB_W, EMG_TAB_H, "TR AFAD", hamEmgTab == 0);
  uiButton(EMG_TAB_X[1], EMG_TAB_Y, EMG_TAB_W, EMG_TAB_H, "IARU / INTL", hamEmgTab == 1);
  uiButton(EMG_TAB_X[2], EMG_TAB_Y, EMG_TAB_W, EMG_TAB_H, "QUAKES", qkAlertActive());
  int y = 84;
  if (hamEmgTab == 0) {
    emgSection(y, "WIDE AREA COVERAGE SYSTEM - LINK", H_LINK, 3, R_LINK, 2);
    emgSection(y, "DISASTER - VHF FOR ALL AGENCIES", H_AFAD, 3, R_AFAD, 1);
    emgSection(y, "EMERGENCY HEALTH SYSTEM - VHF", H_HEALTH, 4, R_HEALTH, 5);
    lcd.setTextSize(1);
    lcd.setTextDatum(top_center);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("Source: TR Ministry of Health (standard EIA CTCSS Hz).", 240, y);
    lcd.drawString("TX / RX as seen by the agency radio.", 240, y + 12);
    lcd.drawString("For listening only: transmitting requires agency authorisation.", 240, y + 24);
  } else {
    emgSection(y, "IARU REGION 1 HF CENTRES OF ACTIVITY", H_IARU, 3, R_IARU, 5);
    y += 4;
    emgSection(y, "VHF / UHF CALLING, MARINE & AVIATION", H_INTL, 3, R_INTL, 4);
    lcd.setTextSize(1);
    lcd.setTextDatum(top_center);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("IARU R1 CoA: keep clear during emergency traffic.", 240, y + 4);
    lcd.drawString("145.500 / 433.500 MHz: amateur VHF / UHF FM calling.", 240, y + 17);
    lcd.drawString("Marine Ch 16 (156.800) & Air (121.500): distress only.", 240, y + 30);
  }
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

static void hamEmgTap(int x, int y) {
  if (inRect(x, y, EMG_TAB_X[0], EMG_TAB_Y, EMG_TAB_W, EMG_TAB_H)) { if (hamEmgTab != 0) { hamEmgTab = 0; showScreen(SCR_HAM_EMG); } return; }
  if (inRect(x, y, EMG_TAB_X[1], EMG_TAB_Y, EMG_TAB_W, EMG_TAB_H)) { if (hamEmgTab != 1) { hamEmgTab = 1; showScreen(SCR_HAM_EMG); } return; }
  if (inRect(x, y, EMG_TAB_X[2], EMG_TAB_Y, EMG_TAB_W, EMG_TAB_H)) { showScreen(SCR_QUAKE); return; }      // (61_deprem.ino)
  if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) showScreen(SCR_HAM);
}

// HAM RADIO ekranlarındaki dokunmalar
static void hamTap(int x, int y) {
  switch (screen) {
    case SCR_HAM:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_HOME); break; }
      for (int i = 0; i < HAM_ITEMS; i++) {
        if (!inRect(x, y, hamTileX(i), hamTileY(i), HAM_W, HAM_H)) continue;
        if (i == HM_BAND)       { bpPage = 0; bpPick = false; showScreen(SCR_HAM_BAND); }
        else if (i == HM_RPT)   openRepeaters();
        else if (i == HM_PROP)  showScreen(SCR_PROP_MENU);
        else if (i == HM_DX)    showScreen(SCR_DX_MENU);          // DX CLUSTER, POTA, LOGBOOK, PREFIX (78_kutu_menuler.ino)
        else if (i == HM_ONAIR) contestOpen();                    // NETS, CONTESTS, SWL sekmeleri (63_yarismalar.ino)
        else if (i == HM_TOOLS) showScreen(SCR_HAM_TOOLS);
        else                    showScreen(SCR_HAM_EMG);          // frekanslar; QUAKES sekmesi deprem sayfasını açar
        break;
      }
      break;
    case SCR_HAM_TOOLS:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_HAM); break; }
      for (int i = 0; i < TOOL_ITEMS; i++) {
        if (!inRect(x, y, hamTileX(i), hamTileY(i), HAM_W, HAM_H)) continue;
        if (i == TL_GRID)       showScreen(SCR_HAM_GRID);
        else if (i == TL_CALC)  showScreen(SCR_HAM_CALC);
        else if (i == TL_REF)   { refPage = 0; showScreen(SCR_HAM_REF); }     // PHONETIC; < ve > ile Q CODES ve RST
        else if (i == TL_MORSE) showScreen(SCR_HAM_MORSE);
        else if (i == TL_DTMF)  showScreen(SCR_HAM_DTMF);
        else if (i == TL_SSTV)  showScreen(SCR_HAM_SSTV);
        else                    showScreen(SCR_KEYER);            // hafızalı keyer (56_keyer.ino)
        break;
      }
      break;
    case SCR_HAM_GRID:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) showScreen(SCR_HAM_TOOLS);
      else if (inRect(x, y, SET_X, SET_Y0 + 2 * SET_DY, SET_W, SET_H)) openKeyboard(KB_GRID, "TARGET LOCATOR", "4 or 6 characters, e.g. JO62 or KM68ab", gridTarget, 6, 0);
      break;
    case SCR_HAM_CALC:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) showScreen(SCR_HAM_TOOLS);
      else if (inRect(x, y, SET_X, SET_Y0, SET_W, SET_H))              openKeyboard(KB_CALC_FREQ, "FREQUENCY (MHz)", "e.g. 145.5 or 7.1", "", 9, 2);
      else if (inRect(x, y, SET_X, SET_Y0 + SET_DY, SET_W, SET_H))     openKeyboard(KB_CALC_PWR, "POWER (W)", "watts, e.g. 5 or 0.5", "", 9, 2);
      else if (inRect(x, y, SET_X, SET_Y0 + 2 * SET_DY, SET_W, SET_H)) openKeyboard(KB_CALC_SWR, "SWR", "e.g. 1.5", "", 5, 2);
      break;
    case SCR_HAM_REF:
      if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) showScreen(SCR_HAM_TOOLS);
      else if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) { refPage = (refPage + 2) % 3; drawHamRef(); }
      else if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) { refPage = (refPage + 1) % 3; drawHamRef(); }
      break;
    case SCR_HAM_CLOCK:                                 // (saat HOME ekranından açılır)
      if (y >= 404 && inRect(x, y, STN_WX_X, 404, STN_BTN_W, 62))       stationWeather(SCR_HAM_CLOCK);   // (76_hava.ino)
      else if (y >= 404 && inRect(x, y, STN_GPS_X, 404, STN_BTN_W, 62)) showScreen(SCR_GPS);
      else if (y >= 404) showScreen(SCR_HOME);
      else fcClockTap(x, y);                            // hava satırı: hava sayfası (76_hava.ino)
      break;
    case SCR_HAM_BEACONS:
      if (y >= 404) showScreen(SCR_PROP_MENU);              // 5.49: işaretçiler PROPAGATION menüsünde
      break;
    case SCR_HAM_BAND:
      if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) showScreen(SCR_HAM);
      else if (inRect(x, y, 20, BP_TAB_Y, BP_ARR_W, BP_TAB_H))        { bpSetBand(BP_ORDER[(bpOrderPos() + BP_BANDS - 1) % BP_BANDS]); drawBandPlan(); }
      else if (inRect(x, y, BP_NEXT_X, BP_TAB_Y, BP_ARR_W, BP_TAB_H)) { bpSetBand(BP_ORDER[(bpOrderPos() + 1) % BP_BANDS]); drawBandPlan(); }
      else if (inRect(x, y, BP_MID_X, BP_TAB_Y, BP_MID_W, BP_TAB_H))  { bpPick = !bpPick; drawBandPlan(); }
      else if (bpPick) {                                      // bant seçici açıkken yalnızca düğmeler
        for (int i = 0; i < BP_BANDS; i++)
          if (inRect(x, y, 20 + (i % 5) * BP_PICK_DX, BP_PICK_Y + (i / 5) * BP_PICK_DY, BP_PICK_W, BP_PICK_H)) { bpSetBand(BP_ORDER[i]); drawBandPlan(); break; }
      }
      else if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) { if (bpPage > 0) { bpPage--; drawBandPlan(); } }
      else if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) { if ((bpPage + 1) * BP_ROWS < bpSegCount()) { bpPage++; drawBandPlan(); } }
      else if (y >= BP_Y0 && y < BP_Y0 + BP_ROWS * BP_H) {
        const int i = bpPage * BP_ROWS + (y - BP_Y0) / BP_H;
        if (i < bpSegCount()) { bpSeg = i; bpSegPage = 0; showScreen(SCR_HAM_SEG); }
      } else if (y >= BP_BAR_Y - 6 && y < BP_BAR_Y + BP_BAR_H + 6 && x >= 20 && x < 460) {            // çubuğa dokunmak: o frekanstaki bölüm
        const uint32_t lo = BANDS[bpBand].lo, span = BANDS[bpBand].hi - BANDS[bpBand].lo;
        const uint32_t hz = lo + (uint32_t)((uint64_t)(x - 20) * span / 440);
        for (int i = 0; i < bpSegCount(); i++) if (hz >= bpSegAt(i).lo && hz < bpSegAt(i).hi) { bpSeg = i; bpSegPage = 0; showScreen(SCR_HAM_SEG); break; }
      }
      break;
    default:                                              // SCR_HAM_SEG
      if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) showScreen(SCR_HAM_BAND);
      else if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) { if (bpSegPage > 0) { bpSegPage--; drawBandSegLines(); } }
      else if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) { if ((bpSegPage + 1) * BS_ROWS < bpSegLineCount()) { bpSegPage++; drawBandSegLines(); } }
      break;
  }
}

// ----- DX CLUSTER: telnet DX kümesinden canlı spotlar (RBN skimmer spotları isteğe bağlı) -----
// Varsayılan küme dxmaps.com:7300 (CC Cluster). Kayıtsız kullanıcılar yalnızca okuyabilir; bu sayfa da spot
// göndermez. RBN spotları için doğrudan telnet.reversebeacon.net'e bağlanılmaz: RBN o sunucuların kümelere
// yayın için olduğunu, son kullanıcının kümeye bağlanmasını ister. Küme "set/skimmer" ile RBN spotlarını da yollar.
// Bağlantı yalnızca bu sayfalar açıkken durur; giriş çağrı işaretiyle (SETTINGS > CALLSIGN) yapılır.
#define DXC_DEFAULT_HOST "dxmaps.com:7300"
const int DXC_MAX = 120;
enum { DXC_OFF = 0, DXC_CONNECTING, DXC_LOGIN, DXC_ONLINE, DXC_FAILED };
enum { DXM_ALL = 0, DXM_CW, DXM_PHONE, DXM_DIGI, DXM_N };
enum { DXC_IAC_NONE = 0, DXC_IAC_CMD, DXC_IAC_OPT, DXC_IAC_SB, DXC_IAC_SB_IAC };
static WiFiClient dxcClient;
static DxSpot*  dxcSpots = nullptr;                     // [DXC_MAX], PSRAM; 0 en yeni
static DxSpot   dxcCurSpot;                             // SCR_DXC_SPOT için sabit kopya (canlı kaymadan etkilenmez)
static bool     dxcHasCurSpot = false;
static int      dxcCount = 0, dxcSel = 0;
static int      dxcBandF = -1, dxcModeF = DXM_ALL;      // dxcBandF: BANDS[] sırası, -1 hepsi
static bool     dxcRbn = false;                         // NVS "dxcr"
static bool     dxcNewF = false;                        // NEW süzgeci: yalnızca defterime göre yeni ülke / yeni bant (69_dx_yeni_ulke.ino)
enum { DXN_NONE = 0, DXN_WORKED, DXN_NEW_BAND, DXN_NEW_CTY };   // dxnState() sonucu; sıra önemli (>= DXN_NEW_BAND "yeni")
static char     dxcHost[40] = DXC_DEFAULT_HOST;         // NVS "dxch": host:port
static volatile int      dxcState = DXC_OFF;
static volatile uint32_t dxcHostGen = 0;                // HOST değiştiğinde artırılır (CONNECTING sırasında algılanır)
static volatile bool     dxcReconnectReq = false;
static uint32_t dxcStateMs = 0, dxcRetryMs = 0, dxcDrawMs = 0, dxcLastRxMs = 0, dxcLastKaMs = 0;
static bool     dxcSetupSent = false, dxcDirty = false;
static char     dxcLine[160];
static int      dxcLineLen = 0;
static uint8_t  dxcIacState = DXC_IAC_NONE;
static int* dxcShown = nullptr;                      // süzgeçten geçenlerin sırası
static int      dxcShownN = 0;

static void dxcHostPort(char* host, size_t hn, uint16_t& port) {
  snprintf(host, hn, "%s", dxcHost);
  port = 7300;
  char* c = strrchr(host, ':');
  if (c) { *c = 0; const long p = atol(c + 1); if (p > 0 && p < 65536) port = (uint16_t)p; }
}

// Görevde: TCP bağlantısı (şifresiz telnet)
static void dxcConnect() {
  const uint32_t gen = dxcHostGen;
  char host[40];
  uint16_t port;
  dxcHostPort(host, sizeof(host), port);
  dxcClient.stop();
  const bool ok = WiFi.status() == WL_CONNECTED && dxcClient.connect(host, port, 6000);
  Serial.printf("DX cluster %s:%u: %s\n", host, (unsigned)port, ok ? "baglandi" : "baglanamadi");
  dxcLineLen = 0;
  dxcIacState = DXC_IAC_NONE;
  dxcSetupSent = false;
  const uint32_t now = millis();
  dxcStateMs = now;
  dxcLastRxMs = now;
  dxcLastKaMs = now;
  if (gen != dxcHostGen) {                              // bağlanırken HOST değişti: hemen kesip yeni sunucuya geç
    dxcClient.stop();
    dxcState = DXC_OFF;
    return;
  }
  dxcState = ok ? DXC_LOGIN : DXC_FAILED;
}

static int dxcBandOf(uint64_t hz) {
  if (hz > 0xFFFFFFFFULL) return -1;
  for (int b = 0; b < BP_BANDS; b++) if (hz >= BANDS[b].lo && hz <= BANDS[b].hi) return b;
  return -1;
}

static const char* dxcBandLabel(uint64_t hz) {
  const int b = dxcBandOf(hz);
  if (b >= 0) return BANDS[b].tab;
  if (hz >= 902000000ULL && hz <= 928000000ULL)     return "33cm";
  if (hz >= 1240000000ULL && hz <= 1300000000ULL)   return "23cm";
  if (hz >= 2300000000ULL && hz <= 2450000000ULL)   return "13cm";
  if (hz >= 3300000000ULL && hz <= 3500000000ULL)   return "9cm";
  if (hz >= 5650000000ULL && hz <= 5850000000ULL)   return "6cm";
  if (hz >= 10489000000ULL && hz <= 10490500000ULL) return "3cm / QO-100";
  if (hz >= 10000000000ULL && hz <= 10500000000ULL) return "3cm";
  return "outside the amateur bands";
}

static const BandSeg* dxcSegOf(uint64_t hz) {
  const int b = dxcBandOf(hz);
  if (b < 0) return nullptr;
  for (int i = 0; i < BANDS[b].nSegs; i++) if (hz >= BANDS[b].segs[i].lo && hz < BANDS[b].segs[i].hi) return &BANDS[b].segs[i];
  return nullptr;
}

// Yorum içinde tam sözcük eşleşmesi (ör. "FM" -> "FROM" ile eşleşmez)
static bool dxcWordHas(const char* up, const char* kw) {
  const size_t klen = strlen(kw);
  const char* p = up;
  while ((p = strstr(p, kw)) != nullptr) {
    const bool leftOk  = (p == up) || !isalnum((unsigned char)p[-1]);
    const bool rightOk = !isalnum((unsigned char)p[klen]);
    if (leftOk && rightOk) return true;
    p += klen;
  }
  return false;
}

// Spotun QSO modu (QSO_MODE[] sırası): önce yorumdaki mod anahtar sözcükleri, sonra frekans / bant planı
static int dxcInferQsoMode(const DxSpot& s) {
  char up[34];
  size_t k = 0;
  for (const char* p = s.comment; *p && k < sizeof(up) - 1; p++) up[k++] = (char)toupper((unsigned char)*p);
  up[k] = 0;
  if (dxcWordHas(up, "FT8"))  return 7;
  if (dxcWordHas(up, "FT4"))  return 8;
  if (dxcWordHas(up, "RTTY")) return 9;
  if (dxcWordHas(up, "DMR"))  return 4;
  if (dxcWordHas(up, "C4FM") || dxcWordHas(up, "YSF")) return 5;
  if (dxcWordHas(up, "DSTAR") || dxcWordHas(up, "D-STAR")) return 6;
  if (dxcWordHas(up, "SSB") || dxcWordHas(up, "USB") || dxcWordHas(up, "LSB")) return 1;
  if (dxcWordHas(up, "CW") || dxcWordHas(up, "WPM")) return 2;
  if (dxcWordHas(up, "FM"))   return 0;
  if (dxcWordHas(up, "AM"))   return 3;
  // Frekans / bant planı varsayılanı
  if (s.hz >= 29500000ULL && s.hz <= 29700000ULL) return 0;             // 10m FM
  if ((s.hz >= 50100000ULL && s.hz <= 50300000ULL) ||
      (s.hz >= 144150000ULL && s.hz <= 144400000ULL) ||
      (s.hz >= 432100000ULL && s.hz <= 432400000ULL)) return 1;         // 6m/2m/70cm SSB
  const BandSeg* g = dxcSegOf(s.hz);
  if (g != nullptr) {
    if (g->kind == BK_CW) return 2;
    if (g->kind == BK_DIGI || g->kind == BK_WEAK) return 7;
    if (g->kind == BK_SIMPLEX || g->kind == BK_RPT_OUT || g->kind == BK_RPT_IN) return 0;
    if (g->kind == BK_PHONE) return s.hz >= 50000000ULL ? 0 : 1;
  }
  return s.hz >= 50000000ULL && s.hz < 1000000000ULL ? 0 : 1;
}

// Spotun süzgeç sınıfı: önce yorumdaki sözcük, yoksa bant planındaki bölüm
static int dxcModeOf(const DxSpot& s) {
  char up[34];
  size_t k = 0;
  for (const char* p = s.comment; *p && k < sizeof(up) - 1; p++) up[k++] = (char)toupper((unsigned char)*p);
  up[k] = 0;
  if (dxcWordHas(up, "FT8") || dxcWordHas(up, "FT4") || dxcWordHas(up, "RTTY") ||
      dxcWordHas(up, "PSK") || dxcWordHas(up, "JS8") || dxcWordHas(up, "MSK") || dxcWordHas(up, "WSPR")) return DXM_DIGI;
  if (dxcWordHas(up, "WPM") || dxcWordHas(up, "CW")) return DXM_CW;
  if (dxcWordHas(up, "SSB") || dxcWordHas(up, "USB") || dxcWordHas(up, "LSB") ||
      dxcWordHas(up, "FM") || dxcWordHas(up, "AM") || dxcWordHas(up, "DMR") ||
      dxcWordHas(up, "DSTAR") || dxcWordHas(up, "D-STAR") || dxcWordHas(up, "C4FM")) return DXM_PHONE;
  const BandSeg* g = dxcSegOf(s.hz);
  if (g == nullptr) return DXM_ALL;
  if (g->kind == BK_CW) return DXM_CW;
  if (g->kind == BK_DIGI || g->kind == BK_WEAK) return DXM_DIGI;
  if (g->kind == BK_PHONE || g->kind == BK_SIMPLEX || g->kind == BK_RPT_OUT || g->kind == BK_RPT_IN) return DXM_PHONE;
  return DXM_ALL;
}

static void dxcFilter() {
  dxnRefresh();                                           // defter değiştiyse "görüşülen ülkeler" yeniden sayılır
  dxcShownN = 0;
  for (int i = 0; i < dxcCount; i++) {
    const DxSpot& s = dxcSpots[i];
    if (dxcBandF >= 0 && dxcBandOf(s.hz) != dxcBandF) continue;
    if (dxcModeF != DXM_ALL && dxcModeOf(s) != dxcModeF) continue;
    if (dxcNewF && dxnState(s.call, s.hz) < DXN_NEW_BAND) continue;
    dxcShown[dxcShownN++] = i;
  }
}

// Spot ekler. Canlı spot en üste; aynı istasyon aynı frekansta (1 kHz) yeniden gelirse eskisi güncellenip üste alınır.
// history: "sh/dx" cevabı en yeniden eskiye gelir, listenin sonuna eklenir.
static void dxcAdd(const DxSpot& n, bool history) {
  if (dxcSpots == nullptr) return;
  for (int i = 0; i < dxcCount; i++) {
    DxSpot& o = dxcSpots[i];
    if (strcmp(o.call, n.call) != 0) continue;
    const int64_t d = (int64_t)o.hz - (int64_t)n.hz;
    if (d > 1000 || d < -1000) continue;
    if (history) return;                                  // (zaten var)
    DxSpot u = n;
    u.seen = o.seen < 255 ? o.seen + 1 : 255;
    memmove(&dxcSpots[1], &dxcSpots[0], sizeof(DxSpot) * (size_t)i);
    dxcSpots[0] = u;
    dxcDirty = true;
    return;
  }
  if (history) {
    if (dxcCount < DXC_MAX) { dxcSpots[dxcCount++] = n; dxcDirty = true; }
    return;
  }
  const int keep = dxcCount < DXC_MAX ? dxcCount : DXC_MAX - 1;
  memmove(&dxcSpots[1], &dxcSpots[0], sizeof(DxSpot) * (size_t)keep);
  dxcSpots[0] = n;
  dxcCount = keep + 1;
  dxcDirty = true;
  hamWatchAlertSpot(n.call, n.comment, n.hz);
}

static void dxcCopyTok(const char*& p, char* out, size_t cap) {
  while (*p == ' ') p++;
  size_t k = 0;
  while (*p && *p != ' ' && k < cap - 1) out[k++] = (char)toupper((unsigned char)*p++);
  out[k] = 0;
  while (*p && *p != ' ') p++;
}

static bool dxcCallOk(const char* c) {
  const size_t n = strlen(c);
  if (n < 3) return false;
  bool digit = false, alpha = false;
  for (const char* p = c; *p; p++) {
    if (isdigit((unsigned char)*p)) digit = true;
    else if (isalpha((unsigned char)*p)) alpha = true;
    else if (*p != '/' && *p != '-') return false;
  }
  return digit && alpha;
}

// Bir satırı çözer: "DX de SP5ABC-#:  14025.0  JA1XYZ  CW 25 dB 28 WPM CQ  1923Z"
// ya da "sh/dx" cevabı: "  14074.0  JA1XYZ   6-Dec-2026 1922Z  FT8 -12 dB   <SP5ABC>"
static bool dxcParse(const char* line, DxSpot& s, bool& history) {
  memset(&s, 0, sizeof(s));
  s.seen = 1;
  const char* p = line;
  history = false;
  if (!strncmp(p, "DX de ", 6)) {
    p += 6;
    const char* colon = strchr(p, ':');
    if (colon == nullptr) return false;
    size_t k = 0;
    while (p < colon && k < sizeof(s.spotter) - 1) { if (*p != ' ') s.spotter[k++] = (char)toupper((unsigned char)*p); p++; }
    s.spotter[k] = 0;
    p = colon + 1;
  } else {
    while (*p == ' ') p++;
    if (!isdigit((unsigned char)*p)) return false;
    history = true;
  }
  char* end = nullptr;
  const double khz = strtod(p, &end);
  if (end == p || khz < 100.0 || khz > 10500000.0) return false;        // 100 kHz .. 10500 MHz (23cm, 13cm, QO-100 dahil)
  s.hz = (uint64_t)llround(khz * 1000.0);
  p = end;
  dxcCopyTok(p, s.call, sizeof(s.call));
  if (!dxcCallOk(s.call)) return false;
  while (*p == ' ') p++;
  // Geri kalan: yorum ve saat ("1923Z"); sh/dx'te önce tarih, sonda <spotter>
  char rest[120];
  snprintf(rest, sizeof(rest), "%s", p);
  if (history) {
    char* lt = strrchr(rest, '<');
    char* gt = lt ? strchr(lt, '>') : nullptr;
    if (lt && gt) { *gt = 0; snprintf(s.spotter, sizeof(s.spotter), "%.12s", lt + 1); *lt = 0; }
  }
  // saat: "dddd" + 'Z' olan son sözcük
  char* tz = nullptr;
  for (char* q = rest; *q; q++)
    if (isdigit((unsigned char)q[0]) && isdigit((unsigned char)q[1]) && isdigit((unsigned char)q[2]) && isdigit((unsigned char)q[3]) && q[4] == 'Z' &&
        (q == rest || q[-1] == ' ') && (q[5] == 0 || q[5] == ' ' || q[5] == '\r')) tz = q;
  if (tz) {
    memcpy(s.hhmm, tz, 4);
    s.hhmm[4] = 0;
    if (history) memmove(rest, tz + 5, strlen(tz + 5) + 1);     // sh/dx: yorum saatten sonra
    else         *tz = 0;                                       // DX de: yorum saatten önce
  }
  char* c = rest;
  while (*c == ' ') c++;
  size_t n = strlen(c);
  while (n && (c[n - 1] == ' ' || c[n - 1] == '\r')) c[--n] = 0;
  char tmp[34];
  size_t k = 0;
  bool sp = false;
  for (const char* q = c; *q && k < sizeof(tmp) - 1; q++) {     // fazla boşlukları sıkıştır
    if (*q == ' ') { if (!sp && k) tmp[k++] = ' '; sp = true; }
    else if ((unsigned char)*q >= 32 && (unsigned char)*q < 127) { tmp[k++] = *q; sp = false; }
  }
  while (k && tmp[k - 1] == ' ') k--;
  tmp[k] = 0;
  snprintf(s.comment, sizeof(s.comment), "%s", tmp);
  const size_t sl = strlen(s.spotter);
  s.rbn = sl >= 2 && s.spotter[sl - 1] == '#' && s.spotter[sl - 2] == '-';
  return true;
}

static void dxcSendSetup() {
  dxcClient.print(dxcRbn ? "set/skimmer\r\n" : "unset/skimmer\r\n");
  dxcClient.print("sh/dx 30\r\n");
  dxcSetupSent = true;
}

static void dxcSendLogin() {
  char b[20];
  snprintf(b, sizeof(b), "%s\r\n", cfgCall);
  dxcClient.print(b);
  dxcState = DXC_ONLINE;
  dxcStateMs = millis();
  dxcLastRxMs = dxcStateMs;
  dxcLastKaMs = dxcStateMs;
}

static void dxcHandleLine() {
  dxcLine[dxcLineLen] = 0;
  DxSpot s;
  bool hist = false;
  if (dxcParse(dxcLine, s, hist)) dxcAdd(s, hist);
  dxcLineLen = 0;
}

static bool dxcScreen() { return screen == SCR_DXC || screen == SCR_DXC_SPOT; }
static void drawDxcList();
static void drawDxcStatus();

// Ana döngüden: sayfa açıkken bağlan, oku, çöz; sayfadan çıkınca kapat
static void dxcService(uint32_t now) {
  if (!dxcScreen()) {
    if (dxcState != DXC_OFF && dxcState != DXC_CONNECTING) { dxcClient.stop(); dxcState = DXC_OFF; }
    return;
  }
  if (dxcSpots == nullptr) dxcSpots = (DxSpot*)ps_malloc(sizeof(DxSpot) * DXC_MAX);
  if (dxcSpots == nullptr) return;
  if (dxcReconnectReq && dxcState != DXC_CONNECTING) {
    dxcReconnectReq = false;
    dxcClient.stop();
    dxcState = DXC_OFF;
    dxcRetryMs = 0;
  }
  if (dxcState == DXC_OFF || dxcState == DXC_FAILED) {
    if (!cfgCall[0] || WiFi.status() != WL_CONNECTED || fetchTaskHandle == nullptr || wifiSetupActive) return;
    if (dxcState == DXC_FAILED && (int32_t)(now - dxcRetryMs) < 0) return;
    dxcState = DXC_CONNECTING;
    dxcRetryMs = now + 30000;
    dxcJob = true;
    xTaskNotifyGive(fetchTaskHandle);
    if (screen == SCR_DXC) drawDxcStatus();
    return;
  }
  if (dxcState == DXC_CONNECTING) return;
  if (!dxcClient.connected() && dxcClient.available() <= 0) {
    dxcClient.stop();
    dxcState = DXC_FAILED;
    dxcRetryMs = now + 30000;
    if (screen == SCR_DXC) drawDxcStatus();
    return;
  }
  // 180 s boyunca hiç veri gelmezse yarı açık bağlantıyı kapatıp yeniden bağlan; 90 s boşta Telnet IAC NOP gönder
  if (dxcState == DXC_ONLINE && dxcLastRxMs != 0) {
    if (now - dxcLastRxMs > 180000UL) {
      Serial.println("DX cluster: 180 s veri yok, yeniden baglaniliyor");
      dxcClient.stop();
      dxcState = DXC_FAILED;
      dxcRetryMs = now + 5000;
      if (screen == SCR_DXC) drawDxcStatus();
      return;
    }
    if (dxcSetupSent && now - dxcLastRxMs > 90000UL && now - dxcLastKaMs > 60000UL) {
      const uint8_t ka[2] = {255, 241};                 // Telnet IAC NOP
      dxcClient.write(ka, 2);
      dxcLastKaMs = now;
    }
  }
  int budget = 1500;
  while (budget-- > 0 && dxcClient.available() > 0) {
    const int c = dxcClient.read();
    if (c < 0) break;
    dxcLastRxMs = now;
    // RFC 854 Telnet IAC ayrıştırıcı: 2 bayt komut, 3 bayt WILL/WONT/DO/DONT, IAC SB ... IAC SE
    if (dxcIacState == DXC_IAC_CMD) {
      if (c == 250) dxcIacState = DXC_IAC_SB;           // IAC SB
      else if (c >= 251 && c <= 254) dxcIacState = DXC_IAC_OPT; // WILL/WONT/DO/DONT + seçenek baytı
      else dxcIacState = DXC_IAC_NONE;                  // 2 baytlık komut (NOP/GA/IAC vb.)
      continue;
    }
    if (dxcIacState == DXC_IAC_OPT) { dxcIacState = DXC_IAC_NONE; continue; }
    if (dxcIacState == DXC_IAC_SB)  { if (c == 255) dxcIacState = DXC_IAC_SB_IAC; continue; }
    if (dxcIacState == DXC_IAC_SB_IAC) {
      if (c == 240) dxcIacState = DXC_IAC_NONE;         // IAC SE
      else if (c != 255) dxcIacState = DXC_IAC_SB;
      continue;
    }
    if (c == 255) { dxcIacState = DXC_IAC_CMD; continue; }
    if (c == '\n' || c == '\r') { if (dxcLineLen) dxcHandleLine(); continue; }
    if (c < 32 || c == 127) continue;
    if (dxcLineLen < (int)sizeof(dxcLine) - 1) dxcLine[dxcLineLen++] = (char)c;
    if (dxcState == DXC_LOGIN && dxcLineLen >= 5) {        // giriş istemi satır sonu beklemeden gelir
      dxcLine[dxcLineLen] = 0;
      char low[160];
      size_t k = 0;
      for (const char* q = dxcLine; *q && k < sizeof(low) - 1; q++) low[k++] = (char)tolower((unsigned char)*q);
      low[k] = 0;
      if (strstr(low, "login:") || strstr(low, "call:") || strstr(low, "callsign:") || strstr(low, "enter your call")) { dxcLineLen = 0; dxcSendLogin(); }
    }
  }
  if (dxcState == DXC_LOGIN && now - dxcStateMs > 8000) dxcSendLogin();       // istem tanınmadıysa yine de gönder
  if (dxcState == DXC_ONLINE && !dxcSetupSent && now - dxcStateMs > 2500) { dxcSendSetup(); if (screen == SCR_DXC) drawDxcStatus(); }
  if (dxcDirty && screen == SCR_DXC && now - dxcDrawMs > 1500) {   // en çok 1,5 saniyede bir yeniden çiz
    dxcDirty = false;
    dxcDrawMs = now;
    if (dxcPage == 0) drawDxcList();
    else drawDxcStatus();
  }
}

const int DXC_BTN_Y = 50, DXC_BTN_H = 40, DXC_ROWS = 9, DXC_Y0 = 112, DXC_H = 30;
const int DXC_BAND_X = 16, DXC_BAND_W = 70, DXC_MODE_X = 90, DXC_MODE_W = 70, DXC_RBN_X = 164, DXC_RBN_W = 70, DXC_NEW_X = 238, DXC_NEW_W = 70,
          DXC_WATCH_X = 312, DXC_WATCH_W = 74, DXC_HOST_X = 390, DXC_HOST_W = 74;      // altı düğme (v5.35: NEW eklendi)
static const char* const DXM_NAME[DXM_N] = {"ALL", "CW", "PHONE", "DIGI"};

static void drawDxcStatus() {
  char buf[96], host[40];
  uint16_t port;
  dxcHostPort(host, sizeof(host), port);
  lcd.fillRect(15, 94, 450, 16, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  const char* st = !cfgCall[0] ? "set your CALLSIGN in SETTINGS first" : WiFi.status() != WL_CONNECTED ? "no WiFi" :
                   dxcState == DXC_CONNECTING ? "connecting..." : dxcState == DXC_LOGIN ? "logging in..." :
                   dxcState == DXC_ONLINE ? (dxcSetupSent ? "connected" : "logged in") : dxcState == DXC_FAILED ? "no connection - retry soon" : "off";
  lcd.setTextColor(dxcState == DXC_ONLINE ? green : (uint16_t)TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.22s:%u  %s  -  %d spots%s", host, (unsigned)port, st, dxcCount, dxcShownN != dxcCount ? " (filt)" : "");
  lcd.drawString(buf, 240, 96);
}

static void drawDxcButtons() {
  char b[16];
  snprintf(b, sizeof(b), "%s", dxcBandF < 0 ? "BANDS" : BANDS[dxcBandF].tab);
  uiButton(DXC_BAND_X, DXC_BTN_Y, DXC_BAND_W, DXC_BTN_H, b, dxcBandF >= 0);
  uiButton(DXC_MODE_X, DXC_BTN_Y, DXC_MODE_W, DXC_BTN_H, dxcModeF == DXM_ALL ? "MODES" : DXM_NAME[dxcModeF], dxcModeF != DXM_ALL);
  uiButton(DXC_RBN_X, DXC_BTN_Y, DXC_RBN_W, DXC_BTN_H, "RBN", dxcRbn);
  uiButton(DXC_NEW_X, DXC_BTN_Y, DXC_NEW_W, DXC_BTN_H, "NEW", dxcNewF);
  uiButton(DXC_WATCH_X, DXC_BTN_Y, DXC_WATCH_W, DXC_BTN_H, "WATCH", hamWatch[0] != 0);
  uiButton(DXC_HOST_X, DXC_BTN_Y, DXC_HOST_W, DXC_BTN_H, "HOST", false);
}

static void drawDxcList() {
  char buf[96], f[16];
  dxcFilter();
  const int pages = dxcShownN > 0 ? (dxcShownN + DXC_ROWS - 1) / DXC_ROWS : 1;
  if (dxcPage >= pages) dxcPage = pages - 1;
  drawDxcStatus();
  const uint16_t watchBg = uiRgb(42, 34, 0), gold = uiRgb(255, 215, 0);
  for (int r = 0; r < DXC_ROWS; r++) {
    const int y = DXC_Y0 + r * DXC_H, k = dxcPage * DXC_ROWS + r;
    lcd.fillRect(15, y, 450, DXC_H, TFT_BLACK);
    if (k >= dxcShownN) continue;                         // (boş liste yazısı döngüden sonra: sonraki satırlar silmesin)
    const DxSpot& s = dxcSpots[dxcShown[k]];
    const bool watched = hamWatchKind(s.call, s.comment) != 0;
    const int nw = dxnState(s.call, s.hz);                // defterime göre: yeni ülke / bu bantta yeni
    const uint16_t bg = watched ? watchBg : (uint16_t)TFT_BLACK;
    if (watched) lcd.fillRect(15, y, 450, DXC_H - 1, bg);
    const BandSeg* g = dxcSegOf(s.hz);
    lcd.fillRect(18, y + 6, 6, 16, watched ? gold : (g ? bpColor(g->kind) : greenDark));
    if (s.hz >= 10000000000ULL)     snprintf(f, sizeof(f), "%.1fM", s.hz / 1e6);
    else if (s.hz >= 1000000000ULL) snprintf(f, sizeof(f), "%.2fM", s.hz / 1e6);
    else                            snprintf(f, sizeof(f), "%llu.%llu", (unsigned long long)(s.hz / 1000ULL), (unsigned long long)((s.hz % 1000ULL) / 100ULL));
    snprintf(buf, sizeof(buf), "%8s %-10.10s %4s", f, s.call, s.hhmm[0] ? s.hhmm : "");
    lcd.setTextDatum(top_left);
    lcd.setTextSize(2);
    lcd.setTextColor(watched ? gold : nw >= DXN_NEW_BAND ? dxnColor(nw) : s.rbn ? green : (uint16_t)TFT_WHITE, bg);
    lcd.drawString(buf, 30, y + 6);
    lcd.setTextSize(1);
    lcd.setTextColor(watched ? (uint16_t)TFT_YELLOW : s.rbn ? greenDim : green, bg);
    snprintf(buf, sizeof(buf), "%.21s", s.comment);
    lcd.drawString(buf, 330, y + 4);
    const char* cty = pfxLookup(s.call, nullptr, 0);
    const char* tag = nw == DXN_NEW_CTY ? "NEW " : nw == DXN_NEW_BAND ? "NEW BAND " : s.rbn && !watched ? "RBN " : "";
    snprintf(buf, sizeof(buf), "%s%s%.*s", watched ? "* " : "", tag, 21 - (watched ? 2 : 0) - (int)strlen(tag), cty ? cty : "");
    if (nw >= DXN_NEW_BAND) lcd.setTextColor(dxnColor(nw), bg);
    lcd.drawString(buf, 330, y + 16);
    lcd.drawFastHLine(18, y + DXC_H - 1, 444, greenDark);
  }
  if (dxcShownN == 0) {                                   // en çok 37 harf
    uiCenterText(!dxcCount ? "waiting for spots..." : dxcNewF && qsoCount == 0 ? "NEW: your LOGBOOK is empty" :
                 dxcNewF ? "no new country or new band" : "no spots match the filter", DXC_Y0 + 40, greenDim);
  }
  lcd.fillRect(15, 392, 450, 12, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (qsoCount > 0) snprintf(buf, sizeof(buf), "page %d/%d - kHz (M=MHz), UTC - newest on top - NEW: not in your LOGBOOK", dxcPage + 1, pages);
  else              snprintf(buf, sizeof(buf), "page %d/%d - kHz (M=MHz), UTC - newest on top - read only", dxcPage + 1, pages);
  lcd.drawString(buf, 240, 394);
}

static void drawDxc() {
  uiTitle("DX CLUSTER");
  drawDxcButtons();
  drawDxcList();
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
}

static void drawDxcSpot() {
  char buf[96], f[20];
  if (!dxcHasCurSpot) { uiTitle("DX SPOT"); uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false); return; }
  const DxSpot& s = dxcCurSpot;
  uiTitle(s.call);
  dxnRefresh();
  const int nw = dxnState(s.call, s.hz);
  if (hamWatchKind(s.call, s.comment) != 0) {
    const uint16_t gold = uiRgb(255, 215, 0);
    lcd.fillRoundRect(392, 10, 74, 24, 4, gold);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_BLACK, gold);
    lcd.drawString("WATCH", 429, 22);
  }
  const char* cty = pfxLookup(s.call, nullptr, 0);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(cty && strlen(cty) > 24 ? 2 : 3);
  lcd.setTextColor(nw >= DXN_NEW_BAND ? dxnColor(nw) : (uint16_t)TFT_YELLOW, TFT_BLACK);
  lcd.drawString(cty ? cty : "country not in the table", 240, 60);
  if (s.hz <= 0xFFFFFFFFULL) bpFmt(f, sizeof(f), (uint32_t)s.hz);
  else {
    snprintf(f, sizeof(f), "%.4f", s.hz / 1e6);
    size_t fl = strlen(f);
    while (fl > 2 && f[fl - 1] == '0' && f[fl - 2] != '.') f[--fl] = 0;
  }
  const int qm = dxcInferQsoMode(s);
  lcd.setTextSize(3);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%s MHz", f);
  lcd.drawString(buf, 240, 100);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%s  -  %s", dxcBandLabel(s.hz), QSO_MODE[qm]);
  lcd.drawString(buf, 240, 136);
  const BandSeg* g = dxcSegOf(s.hz);
  if (g) {
    lcd.fillRect(60, 166, 360, 5, bpColor(g->kind));
    snprintf(buf, sizeof(buf), "band plan: %.27s", g->name);
    lcd.drawString(buf, 240, 178);
  }
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.33s", s.comment[0] ? s.comment : "(no comment)");
  lcd.drawString(buf, 240, 214);
  const char* sc = pfxLookup(s.spotter, nullptr, 0);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "by %s%s%.16s%s", s.spotter[0] ? s.spotter : "?", sc ? " (" : "", sc ? sc : "", sc ? ")" : "");
  lcd.drawString(buf, 240, 250);
  snprintf(buf, sizeof(buf), "at %s UTC", s.hhmm[0] ? s.hhmm : "--");
  if (s.seen > 1) snprintf(buf, sizeof(buf), "at %s UTC - spotted %d times", s.hhmm[0] ? s.hhmm : "--", (int)s.seen);
  lcd.drawString(buf, 240, 276);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(s.rbn ? "Reverse Beacon Network: heard by a skimmer (CW, RTTY, FT8 decoder)"
                       : "spotted by an operator on the DX cluster", 240, 310);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("check the band plan and your licence before you call", 240, 326);
  if (dxnSpotLine(nw, s.call, s.hz, buf, sizeof(buf))) {    // defterime göre: yeni ülke / yeni bant / zaten var
    lcd.setTextColor(nw >= DXN_NEW_BAND ? dxnColor(nw) : green, TFT_BLACK);
    lcd.drawString(buf, 240, 341);
  }
  uiButton(SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H, "LOG QSO", false);
  uiButton(SATP_ALARM_X, SATB_Y, SATP_BTN_W, SATB_H, "BACK", false);
}

static void dxcSaveSettings() {
  lcd.fillScreen(TFT_BLACK);                            // (kayıt sırasında ekran titrer)
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putString("dxch", dxcHost);
  prefs.putUChar("dxcr", dxcRbn ? 1 : 0);
  prefs.end();
}

static void dxcTap(int x, int y) {
  if (screen == SCR_DXC_SPOT) {
    if (inRect(x, y, SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H) && dxcHasCurSpot) {   // deftere yaz (sabit kopyadan)
      const DxSpot& s = dxcCurSpot;
      char err[64] = "", callBuf[12];
      size_t ck = 0;
      for (const char* p = s.call; *p && ck < sizeof(callBuf) - 1; p++) {
        if (*p != '#') callBuf[ck++] = *p;
      }
      callBuf[ck] = 0;
      const int mode = dxcInferQsoMode(s);
      const int i = qsoAdd(callBuf, s.hz / 1e6, mode, qsoRstFor(mode), qsoRstFor(mode), "DX cluster", err, sizeof(err));
      if (i < 0) {
        lcd.fillRect(15, 352, 450, 22, TFT_BLACK);
        uiCenterText(err[0] ? err : (qsoCount >= QSO_MAX ? "LOGBOOK FULL" : "COULD NOT ADD TO LOGBOOK"), 360, uiRgb(255, 90, 90));
        return;
      }
      qsoSel = i;
      qsoPage = 0;
      qsoDelMs = 0;
      showScreen(SCR_LOG_QSO);
    } else if (y >= SATB_Y - 4) {
      showScreen(SCR_DXC);
    }
    return;
  }
  if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) {
    if (accReturn()) return;                            // ACCOUNTS sayfasından gelindiyse oraya dön
    showScreen(SCR_DX_MENU);
    return;
  }
  if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) { if (dxcPage > 0) { dxcPage--; drawDxcList(); } return; }
  if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) { if ((dxcPage + 1) * DXC_ROWS < dxcShownN) { dxcPage++; drawDxcList(); } return; }
  if (inRect(x, y, DXC_BAND_X, DXC_BTN_Y, DXC_BAND_W, DXC_BTN_H)) {     // hepsi > 2200m ... 6m > 2m > 70cm > hepsi
    int pos = -1;
    for (int i = 0; i < BP_BANDS; i++) if (BP_ORDER[i] == dxcBandF) pos = i;
    dxcBandF = pos + 1 < BP_BANDS ? BP_ORDER[pos + 1] : -1;
    dxcPage = 0;
    drawDxcButtons();
    drawDxcList();
    return;
  }
  if (inRect(x, y, DXC_MODE_X, DXC_BTN_Y, DXC_MODE_W, DXC_BTN_H)) { dxcModeF = (dxcModeF + 1) % DXM_N; dxcPage = 0; drawDxcButtons(); drawDxcList(); return; }
  if (inRect(x, y, DXC_RBN_X, DXC_BTN_Y, DXC_RBN_W, DXC_BTN_H)) {
    dxcRbn = !dxcRbn;
    dxcSaveSettings();
    if (dxcState == DXC_ONLINE && dxcSetupSent) dxcClient.print(dxcRbn ? "set/skimmer\r\n" : "unset/skimmer\r\n");
    showScreen(SCR_DXC);
    return;
  }
  if (inRect(x, y, DXC_NEW_X, DXC_BTN_Y, DXC_NEW_W, DXC_BTN_H)) { dxcNewF = !dxcNewF; dxcPage = 0; drawDxcButtons(); drawDxcList(); return; }
  if (inRect(x, y, DXC_WATCH_X, DXC_BTN_Y, DXC_WATCH_W, DXC_BTN_H)) {
    openKeyboard(KB_DXC_WATCH, "WATCH: CALL, PREFIX, ?WORD", "TA,3Y0,W1AW,?IOTA (?=word in comment)", hamWatch, 80, 1);   // başlık en çok 26, ipucu 38 harf
    return;
  }
  if (inRect(x, y, DXC_HOST_X, DXC_BTN_Y, DXC_HOST_W, DXC_BTN_H)) { openKeyboard(KB_DXC_HOST, "CLUSTER host:port", "e.g. " DXC_DEFAULT_HOST "; empty = default", dxcHost, 39, 0); return; }
  if (y >= DXC_Y0 && y < DXC_Y0 + DXC_ROWS * DXC_H) {
    const int k = dxcPage * DXC_ROWS + (y - DXC_Y0) / DXC_H;
    if (k < dxcShownN) {
      dxcSel = dxcShown[k];
      dxcCurSpot = dxcSpots[dxcSel];
      dxcHasCurSpot = true;
      showScreen(SCR_DXC_SPOT);
    }
  }
}

static void dxcKeyboardDone(bool ok) {
  if (kbPurpose == KB_DXC_WATCH) {
    if (ok) {
      char w[96];
      size_t k = 0;
      for (const char* p = kbText; *p && k < sizeof(w) - 1; p++) {
        const unsigned char ch = (unsigned char)*p;
        if (isalnum(ch) || ch == ',' || ch == '/' || ch == '-' || ch == '?' || ch == '_') w[k++] = (char)toupper(ch);   // ?SÖZCÜK: yorumda aranır
      }
      w[k] = 0;
      snprintf(hamWatch, sizeof(hamWatch), "%s", w);
      hamWatchSave();
      hamWatchResetHits();
    }
    showScreen(SCR_DXC);
    return;
  }
  if (ok) {
    char h[40];
    size_t k = 0;
    for (const char* p = kbText; *p && k < sizeof(h) - 1; p++) if (*p != ' ') h[k++] = (char)tolower((unsigned char)*p);
    h[k] = 0;
    if (!h[0]) snprintf(h, sizeof(h), "%s", DXC_DEFAULT_HOST);
    const char* c = strrchr(h, ':');
    const long port = c ? atol(c + 1) : 0;
    if (c == nullptr || c == h || port <= 0 || port > 65535 || !strchr(h, '.')) { kbShowError("host:port, e.g. dxmaps.com:7300"); return; }
    if (strcmp(h, dxcHost) != 0) {
      snprintf(dxcHost, sizeof(dxcHost), "%s", h);
      dxcHostGen = dxcHostGen + 1;
      dxcSaveSettings();
      if (dxcState == DXC_CONNECTING) {
        dxcReconnectReq = true;                         // bağlantı tamamlanınca hemen yeni sunucuya geç
      } else {
        dxcClient.stop();
        dxcState = DXC_OFF;
        dxcRetryMs = 0;
      }
      dxcCount = 0;
      dxcPage = 0;
      dxcHasCurSpot = false;
    }
  }
  showScreen(SCR_DXC);
}

// ----- Röleler: ekranlar -----
// SCR_HAM_RPT      konuma en yakından başlayan sayfalı liste, bant / mod süzgeçleri
// SCR_HAM_RPTMAP   Türkiye haritası: röleler nokta olarak; ile dokununca o ilin röleleri
// SCR_HAM_RPTINFO  bir rölenin ayrıntısı
const int RL_BTN_Y = 50, RL_BTN_H = 40, RL_ROWS = 8, RL_Y0 = 98, RL_H = 36;
const int RL_MAP_X = 20, RL_MAP_W = 70, RL_BAND_X = 95, RL_BAND_W = 80, RL_MODE_X = 180, RL_MODE_W = 110, RL_UPD_X = 295, RL_UPD_W = 90, RL_ADD_X = 390, RL_ADD_W = 70;
const int RM_X = 20, RM_Y = 62;                         // haritanın sol üst köşesi
// Elle eklenen röleler (RPT_USER_MAX yukarıda RPT_MAX yanında tanımlı)
struct RptUser { char name[20]; uint32_t rxHz; uint16_t toneD; float lat, lon; };
static RptUser* rptUser = nullptr;   // 5.52: PSRAM (memInit)
static int     rptUserCount = 0;
static bool    rptUserLoaded = false;
static char    rptNewName[20];
static uint32_t rptNewHz = 0;
static char    rptBanner[56] = "";
static uint32_t rptBannerMs = 0;

static int rptBandF = 0;                                // 0 hepsi, 1 VHF, 2 UHF
static int rptModeF = 0;                                // 0 hepsi, 1 FM, 2 dijital ses, 3 APRS, 4 EchoLink, 5 CROSS
static int rptProvF = -1;                               // yalnızca bu il (-1: hepsi)
static int rptPage = 0, rptSel = 0;
static const char* const RPT_BAND_NAME[3] = {"ALL BANDS", "VHF", "UHF"};
static const char* const RPT_MODE_NAME[6] = {"ALL MODES", "FM", "DIGITAL", "APRS", "ECHOLINK", "CROSS"};

static bool rptMatches(int index) {
  const Rpt& r = rpts[index];
  if (rptProvF >= 0 && r.prov != rptProvF) return false;
  if (rptBandF == 1 && r.rxHz > 200000000UL) return false;
  if (rptBandF == 2 && r.rxHz < 200000000UL) return false;
  const bool aprs = !strcasecmp(r.mode, "APRS"), echo = !strcasecmp(r.mode, "ECHOLINK");
  const bool cross = strstr(r.mode, "CROSS") != nullptr;
  const bool digital = strstr(r.mode, "DMR") || strstr(r.mode, "C4FM") || strstr(r.mode, "NXDN") ||
                       strstr(r.mode, "DIGITAL") || strstr(r.mode, "DSTAR") || strstr(r.mode, "D-STAR");
  switch (rptModeF) {
    case 1: return !strncmp(r.mode, "FM", 2);
    case 2: return digital;
    case 3: return aprs;
    case 4: return echo;
    case 5: return cross;
    default: return true;
  }
}

// Uzaklıkları hesaplar, süzgeçten geçenleri yakından uzağa sıralar
static void rptSort() {
  rptShown = 0;
  for (int i = 0; i < rptCount; i++) {
    Rpt& r = rpts[i];
    if (r.lat != 0.0f || r.lon != 0.0f) {
      double km, brg;
      greatCircle(homeLat, homeLon, r.lat, r.lon, km, brg);
      r.distKm = (float)km;
      r.brg = (uint16_t)(((int)lround(brg)) % 360);
    } else {
      r.distKm = 99999.0f;                              // yeri bilinmiyor: en sona
      r.brg = 0;
    }
    if (rptMatches(i)) rptOrder[rptShown++] = (uint16_t)i;
  }
  for (int gap = rptShown / 2; gap > 0; gap /= 2) {     // kabuk sıralaması
    for (int i = gap; i < rptShown; i++) {
      const uint16_t v = rptOrder[i];
      int j = i;
      while (j >= gap && rpts[rptOrder[j - gap]].distKm > rpts[v].distKm) { rptOrder[j] = rptOrder[j - gap]; j -= gap; }
      rptOrder[j] = v;
    }
  }
  if (rptPage * RL_ROWS >= rptShown) rptPage = 0;
}

// Saklanan dosyayı okur (varsa önce özel CSV /repeaters_custom.csv, yoksa /repeaters.csv)
static void rptLoadFile() {
  rptLoaded = true;
  if (!meshFsReady()) { rptCount = 0; rptAppendUser(); return; }
  Preferences prefs;
  prefs.begin("airradar", true);
  rptFetchedUnix = prefs.getULong("rptt", 0);
  prefs.end();
  if (tileBuf == nullptr) { rptCount = 0; rptAppendUser(); return; }
  TileBufLock tbGuard;
  if (!tbGuard.locked) { rptCount = 0; rptAppendUser(); return; }
  size_t got = 0;
  size_t size = 0;
  {
    FsLockGuard guard;
    if (!guard.locked) { rptCount = 0; rptAppendUser(); return; }
    const char* path = nullptr;
    if (FFat.exists(RPT_CUSTOM_FILE)) { path = RPT_CUSTOM_FILE; rptCustom = true; }
    else if (FFat.exists(RPT_FILE))   { path = RPT_FILE;        rptCustom = false; }
    else                              { rptCustom = false; rptCount = 0; rptAppendUser(); return; }
    File f = FFat.open(path, "r");
    if (!f) { rptCount = 0; rptAppendUser(); return; }
    size = f.size();
    if (size > 0 && size < TILE_BUF_SIZE - 1) got = f.read(tileBuf, size);
    f.close();
  }
  const int n = (size > 0 && got == size) ? rptParse((char*)tileBuf, got) : -1;
  rptCount = n > 0 ? n : 0;
  rptAppendUser();
  Serial.printf("Role listesi (%s): %d kayit\n", rptCustom ? "ozel" : "varsayilan", rptCount);
}

static void rptStatusText(char* buf, size_t n) {
  const uint32_t unix = (uint32_t)time(nullptr);
  if (rptBusy)                                  snprintf(buf, n, "downloading the list...");
  else if (rptCount == 0 && rptHttp != 0)       snprintf(buf, n, "list could not be downloaded (error %d)", rptHttp);
  else if (rptCount == 0)                       snprintf(buf, n, WiFi.status() == WL_CONNECTED ? "no list yet - tap UPDATE" : "no list yet - needs WiFi");
  else if (rptCustom)                           snprintf(buf, n, "%d of %d shown - custom CSV - nearest first", rptShown, rptCount);
  else {
    char when[40] = "date unknown";
    if (rptFetchedUnix > 1700000000UL) {
      const time_t t = (time_t)rptFetchedUnix;
      struct tm tmv;
      localtime_r(&t, &tmv);
      snprintf(when, sizeof(when), "%02d.%02d.%04d", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900);
    }
    if (rptHttp != 0) snprintf(buf, n, "%d of %d shown - list of %s - last update failed (%d)", rptShown, rptCount, when, rptHttp);
    else              snprintf(buf, n, "%d of %d shown - list of %s - nearest first", rptShown, rptCount, when);
    (void)unix;
  }
}

static void drawRptRows() {
  char buf[96], f1[12];
  const int pages = rptShown > 0 ? (rptShown + RL_ROWS - 1) / RL_ROWS : 1;
  if (rptPage >= pages) rptPage = pages - 1;
  if (rptPage < 0) rptPage = 0;
  lcd.fillRect(15, RL_Y0 - 4, 450, RL_ROWS * RL_H + 18, TFT_BLACK);
  if (rptShown == 0) {
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(rptCount == 0 ? (rptBusy ? "Downloading the list..." : "No repeater list yet") : "No repeater matches the filters", 240, RL_Y0 + 3 * RL_H);
  }
  for (int r = 0; r < RL_ROWS; r++) {
    const int k = rptPage * RL_ROWS + r, y = RL_Y0 + r * RL_H;
    if (k >= rptShown) break;
    const Rpt& p = rpts[rptOrder[k]];
    bpFmt(f1, sizeof(f1), p.rxHz);
    lcd.setTextSize(2);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(p.user ? (uint16_t)TFT_CYAN : p.status == RST_ACTIVE ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
    lcd.drawString(f1, 18, y);
    lcd.setTextColor(p.status == RST_ACTIVE ? (uint16_t)TFT_WHITE : greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.19s", p.place[0] ? p.place : p.call[0] ? p.call : p.district[0] ? p.district : p.city);
    lcd.drawString(buf, 126, y);
    lcd.setTextDatum(top_right);
    if (p.distKm < 9000.0f) snprintf(buf, sizeof(buf), "%s%dkm", p.loc ? "" : "~", (int)lroundf(p.distKm)); else snprintf(buf, sizeof(buf), "?");
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString(buf, 462, y);
    lcd.setTextSize(1);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(green, TFT_BLACK);
    char tone[20] = "no tone";
    if (p.toneD) snprintf(tone, sizeof(tone), "tone %d.%d", p.toneD / 10, p.toneD % 10);
    snprintf(buf, sizeof(buf), "%s%s%s - %s - %s%s%s%s", p.city, p.district[0] ? " / " : "", p.district, p.mode, tone,
             p.status == RST_PASSIVE ? " - PASSIVE" : p.status == RST_MAINT ? " - MAINTENANCE" : p.status == RST_DISPUTED ? " - status disputed" : "",
             p.distKm < 9000.0f ? " - " : "", p.distKm < 9000.0f ? compass16((float)p.brg) : "");
    buf[74] = 0;
    lcd.drawString(buf, 18, y + 19);
    lcd.drawFastHLine(18, y + RL_H - 5, 444, greenDark);
  }
  const bool showBanner = rptBanner[0] && rptBannerMs != 0 && millis() - rptBannerMs < 4000;
  if (showBanner) snprintf(buf, sizeof(buf), "%s", rptBanner);
  else            rptStatusText(buf, sizeof(buf));
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor((showBanner || rptHttp != 0) ? (uint16_t)TFT_YELLOW : greenDim, TFT_BLACK);
  lcd.drawString(buf, 240, RL_Y0 + RL_ROWS * RL_H + 2);
}

static void drawRptButtons() {
  uiButton(RL_MAP_X, RL_BTN_Y, RL_MAP_W, RL_BTN_H, "MAP", false);
  uiButton(RL_BAND_X, RL_BTN_Y, RL_BAND_W, RL_BTN_H, rptBandF ? RPT_BAND_NAME[rptBandF] : "BAND", rptBandF != 0);
  uiButton(RL_MODE_X, RL_BTN_Y, RL_MODE_W, RL_BTN_H, rptModeF ? RPT_MODE_NAME[rptModeF] : "MODE", rptModeF != 0);
  uiButton(RL_UPD_X, RL_BTN_Y, RL_UPD_W, RL_BTN_H, "UPDATE", rptBusy);
  uiButton(RL_ADD_X, RL_BTN_Y, RL_ADD_W, RL_BTN_H, "ADD", false);
}

static void drawRptList() {
  char buf[48];
  if (rptProvF >= 0) snprintf(buf, sizeof(buf), "REPEATERS - %s", TR_PROV_NAME[rptProvF]); else snprintf(buf, sizeof(buf), "REPEATERS");
  uiTitle(buf);
  drawRptButtons();
  if (rpts != nullptr) drawRptRows();
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
}

static void openRepeaters() {
  if (!rptAlloc()) return;
  if (!rptLoaded) rptLoadFile();
  rptSort();
  rptPage = 0;
  showScreen(SCR_HAM_RPT);
}

// İndirme isteği (elle ya da kendiliğinden)
static void rptRequest() {
  if (rptBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED) return;
  rptTriedUnix = (uint32_t)time(nullptr);
  rptBusy = true;
  rptJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Ana döngüden: biten indirmeyi işler, liste yoksa ya da eskidiyse yenisini ister
static void rptService() {
  const bool ours = screen == SCR_HAM_RPT || screen == SCR_HAM_RPTMAP || screen == SCR_HAM_RPTINFO;
  if (rptReady) {
    rptBusy = false;
    rptHttp = rptPendHttp;
    bool needReload = false;
    if (rptPendHttp == 0 && rptPendLen > 100 && rpts != nullptr) {
      // Önce dosya saklanır (çözme tamponu değiştirir). Flaşa yazarken ekran düz siyah tutulur.
      if (ours) showMessage("SAVING THE REPEATER LIST", "one moment");
      int n = -1;
      {
        TileBufLock tbGuard;
        if (tbGuard.locked && tileBuf != nullptr && rptPendLen < TILE_BUF_SIZE - 1) {
          tileBuf[rptPendLen] = 0;                          // (satDownload tamponun son baytını boş bırakır)
          const size_t bomOff = (rptPendLen >= 3 && tileBuf[0] == 0xEF && tileBuf[1] == 0xBB && tileBuf[2] == 0xBF) ? 3 : 0;
          const bool looksRight = !strncmp((const char*)tileBuf + bomOff, "city,", 5) && strstr((const char*)tileBuf, ",rx,") != nullptr;
          if (looksRight && meshFsReady()) {
            fsAtomicWrite(FFat, RPT_FILE, tileBuf, rptPendLen);
          }
          n = looksRight ? rptParse((char*)tileBuf, rptPendLen) : -1;
        }
      }
      if (n > 0) {
        rptCustom = false;
        rptCount = n;
        rptAppendUser();
        rptFetchedUnix = (uint32_t)time(nullptr);
        Preferences prefs;
        prefs.begin("airradar", false);
        prefs.putULong("rptt", rptFetchedUnix);
        prefs.end();
        if (rptSel >= rptCount) rptSel = 0;
      } else {
        rptHttp = -2;                                   // dosya beklenen biçimde değil; eldeki liste kalır
        needReload = (rptCount > 0 || !rptLoaded);
      }
    }
    rptReady = false;                                   // tileBuf serbest bırakıldıktan SONRA bayrağı indir
    if (fetchTaskHandle != nullptr) xTaskNotifyGive(fetchTaskHandle);
    if (needReload) rptLoadFile();
    if (rptPendHttp == 0 && rptPendLen > 100 && rpts != nullptr) {
      rptSort();
      if (ours) showScreen(screen == SCR_HAM_RPTINFO ? SCR_HAM_RPT : screen);
    } else if (ours) {
      if (screen == SCR_HAM_RPT) { drawRptButtons(); drawRptRows(); }
    }
  }
  if (!ours || rptBusy || rpts == nullptr || rptCustom) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL || (rptTriedUnix != 0 && unix - rptTriedUnix < RPT_MIN_GAP_S)) return;
  if (rptCount - rptUserCount <= 0 || (rptFetchedUnix != 0 && unix > rptFetchedUnix && unix - rptFetchedUnix > RPT_REFRESH_S)) {
    rptRequest();
    if (rptBusy && screen == SCR_HAM_RPT) { drawRptButtons(); drawRptRows(); }
  }
}

// ----- Harita -----
static void rptMapXY(float lat, float lon, int& x, int& y) {
  x = RM_X + (int)lroundf((lon - TR_LON0) / (TR_LON1 - TR_LON0) * TR_W);
  y = RM_Y + (int)lroundf((TR_LAT1 - lat) / (TR_LAT1 - TR_LAT0) * TR_H);
}

// Harita iki yakınlıkta çizilir: bütün Türkiye (1x) ve dokunulan yerin çevresi (3x). Yakın
// görünümde iller büyür ve adları yazılır; il seçmek orada kolaydır.
const int RM_ZOOM = 3, RM_VIEW_H = 300;                 // yakın görünümün büyütmesi ve yüksekliği
static int   rptZoom = 1;
static float rptViewX = 0, rptViewY = 0;                // görünümün sol üst köşesi (1x harita pikseli)

static void rptViewXY(float bx, float by, int& x, int& y) {             // 1x harita noktası -> ekran
  x = RM_X + (int)lroundf((bx - rptViewX) * rptZoom);
  y = RM_Y + (int)lroundf((by - rptViewY) * rptZoom);
}

static void drawRptMap() {
  char buf[80];
  const int vh = rptZoom == 1 ? TR_H : RM_VIEW_H;
  uiTitle(rptZoom == 1 ? "REPEATERS - MAP" : "REPEATERS - MAP (ZOOM)");
  lcd.setClipRect(RM_X, RM_Y, TR_W, vh);
  int px = -1, py = -1, ring = 0, x, y;
  for (size_t i = 0; i + 2 < sizeof(TR_OUTLINE); i += 3) {                // il sınırları; seçili il parlak
    const int bx = pgm_read_byte(&TR_OUTLINE[i]) | (pgm_read_byte(&TR_OUTLINE[i + 1]) << 8), by = pgm_read_byte(&TR_OUTLINE[i + 2]);
    if (by == 255) { px = -1; ring++; continue; }
    rptViewXY((float)bx, (float)by, x, y);
    const bool sel = ring < TR_RINGS && pgm_read_byte(&TR_RING_PROV[ring]) == rptProvF;
    if (px >= 0) lcd.drawLine(px, py, x, y, sel ? (uint16_t)TFT_WHITE : greenDim);
    px = x;
    py = y;
  }
  if (rptZoom > 1) {                                                      // yakın görünümde il adları
    lcd.setTextSize(1);
    lcd.setTextDatum(middle_center);
    for (int p = 0; p < TR_PROVS; p++) {
      rptViewXY((float)pgm_read_word(&TR_PROV_X[p]), (float)pgm_read_byte(&TR_PROV_Y[p]), x, y);
      if (x < RM_X - 40 || x > RM_X + TR_W + 40 || y < RM_Y - 8 || y > RM_Y + vh + 8) continue;
      lcd.setTextColor(p == rptProvF ? (uint16_t)TFT_WHITE : green);
      lcd.drawString(TR_PROV_NAME[p], x, y);
    }
  }
  int shown = 0;
  const int half = rptZoom == 1 ? 1 : 2;
  for (int k = 0; k < rptShown; k++) {                                   // süzgeçten geçen röleler
    const Rpt& r = rpts[rptOrder[k]];
    if (!r.loc) continue;                                                // yeri bilinmeyenler çizilmez
    int bx, by;
    rptMapXY(r.lat, r.lon, bx, by);
    rptViewXY((float)(bx - RM_X), (float)(by - RM_Y), x, y);
    shown++;
    if (x < RM_X || x >= RM_X + TR_W || y < RM_Y || y >= RM_Y + vh) continue;
    lcd.fillRect(x - half, y - half, 2 * half + 1, 2 * half + 1, r.status != RST_ACTIVE ? greenDim : r.rxHz < 200000000UL ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_CYAN);
  }
  int hbx, hby;
  rptMapXY((float)homeLat, (float)homeLon, hbx, hby);
  rptViewXY((float)(hbx - RM_X), (float)(hby - RM_Y), x, y);
  lcd.drawCircle(x, y, 5, TFT_WHITE);
  lcd.drawFastHLine(x - 8, y, 17, TFT_WHITE);
  lcd.drawFastVLine(x, y - 8, 17, TFT_WHITE);
  lcd.clearClipRect();
  if (rptZoom > 1) lcd.drawRect(RM_X - 1, RM_Y - 1, TR_W + 2, vh + 2, greenDim);
  lcd.setTextDatum(top_center);
  if (rptZoom == 1) {
    lcd.setTextSize(2);
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s: %d repeaters", rptProvF >= 0 ? TR_PROV_NAME[rptProvF] : "TURKEY", rptShown);
    lcd.drawString(buf, 240, RM_Y + TR_H + 14);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%d on the map (%s, %s) - yellow VHF, cyan UHF, cross: you", shown, RPT_BAND_NAME[rptBandF], RPT_MODE_NAME[rptModeF]);
    lcd.drawString(buf, 240, RM_Y + TR_H + 40);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString("tap the map to zoom in, then tap a province to list its repeaters", 240, RM_Y + TR_H + 56);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("rows marked ~ in the list have no position and are not drawn", 240, RM_Y + TR_H + 70);
  } else {
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString("tap a province to list its repeaters - tap near an edge to move the map", 240, RM_Y + vh + 8);
  }
  uiButton(SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H, rptZoom == 1 ? "ALL TURKEY" : "ZOOM OUT", rptZoom == 1 && rptProvF < 0);
  uiButton(SATP_ALARM_X, SATB_Y, SATP_BTN_W, SATB_H, "BACK", false);
}

// Yakın görünümü (bx, by) 1x harita noktası ortada olacak biçimde kurar
static void rptZoomTo(float bx, float by) {
  const float vw = (float)TR_W / RM_ZOOM, vhh = (float)RM_VIEW_H / RM_ZOOM;
  rptZoom = RM_ZOOM;
  rptViewX = bx - vw / 2;
  rptViewY = by - vhh / 2;
  if (rptViewX < 0) rptViewX = 0;
  if (rptViewX > TR_W - vw) rptViewX = TR_W - vw;
  if (rptViewY < 0) rptViewY = 0;
  if (rptViewY > TR_H - vhh) rptViewY = TR_H - vhh;
}

// Haritadaki (mx, my) noktası hangi ilin içinde (yoksa -1)
static int rptProvAt(int mx, int my) {
  int ring = 0, hit = -1;
  bool inside = false;
  int fx = -1, fy = -1, px = -1, py = -1;
  for (size_t i = 0; i + 2 < sizeof(TR_OUTLINE); i += 3) {
    const int x = pgm_read_byte(&TR_OUTLINE[i]) | (pgm_read_byte(&TR_OUTLINE[i + 1]) << 8), y = pgm_read_byte(&TR_OUTLINE[i + 2]);
    const bool end = y == 255;
    const int cx = end ? fx : x, cy = end ? fy : y;                     // halka son noktadan ilkine kapanır
    if (px >= 0 && ((py > my) != (cy > my)) && mx < (float)(cx - px) * (my - py) / (float)(cy - py) + px) inside = !inside;
    if (end) {
      if (inside && ring < TR_RINGS) hit = pgm_read_byte(&TR_RING_PROV[ring]);
      inside = false;
      px = -1;
      fx = -1;
      ring++;
    } else {
      if (fx < 0) { fx = x; fy = y; }
      px = x;
      py = y;
    }
  }
  return hit;
}

// ----- Elle eklenen röleler -----
// Liste sayfasındaki ADD ile girilir (ad, dinleme frekansı, ton); cihazın ayar belleğinde ayrı
// saklanır ve indirilen liste yenilense de kalır. Gönderme frekansı Türkiye'deki standart
// kaymadan hesaplanır; yer olarak eklendiği andaki konum yazılır.
static void rptUserLoad() {
  rptUserLoaded = true;
  Preferences prefs;
  prefs.begin("airradar", true);
  const size_t bytes = prefs.getBytesLength("rptu");
  if (bytes > 0 && bytes <= (sizeof(RptUser) * (RPT_USER_MAX)) && bytes % sizeof(RptUser) == 0) {
    prefs.getBytes("rptu", rptUser, bytes);
    rptUserCount = (int)(bytes / sizeof(RptUser));
  }
  prefs.end();
}

static void rptUserSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  if (rptUserCount > 0) prefs.putBytes("rptu", rptUser, sizeof(RptUser) * rptUserCount);
  else                  prefs.remove("rptu");
  prefs.end();
}

static uint32_t rptStandardTx(uint32_t rxHz) {          // röle çıkış aralığındaysa standart kayma, değilse simplex
  if (rxHz >= 145575000UL && rxHz <= 145800000UL) return rxHz - 600000UL;
  if (rxHz >= 438650000UL && rxHz <= 440000000UL) return rxHz - 7600000UL;
  return rxHz;
}

// Elle eklenenleri indirilen listenin sonuna koyar (her çözmeden sonra çağrılır)
static void rptAppendUser() {
  if (!rptUserLoaded) rptUserLoad();
  for (int i = 0; i < rptUserCount && rptCount < RPT_MAX; i++) {
    Rpt& r = rpts[rptCount++];
    memset(&r, 0, sizeof(r));
    snprintf(r.place, sizeof(r.place), "%.19s", rptUser[i].name);
    snprintf(r.mode, sizeof(r.mode), "FM");
    snprintf(r.op, sizeof(r.op), "MY LIST");
    snprintf(r.note, sizeof(r.note), "added on this device; position: where it was added");
    r.rxHz = rptUser[i].rxHz;
    r.txHz = rptStandardTx(r.rxHz);
    r.toneD = rptUser[i].toneD;
    r.toneDir = r.toneD ? 1 : 0;
    r.lat = rptUser[i].lat;
    r.lon = rptUser[i].lon;
    r.altM = -32768;
    r.loc = 'B';
    r.user = (uint8_t)(i + 1);
    r.prov = -1;
    int x, y;
    rptMapXY(r.lat, r.lon, x, y);
    if (x >= RM_X && x < RM_X + TR_W && y >= RM_Y && y < RM_Y + TR_H) {
      r.prov = (int8_t)rptProvAt(x - RM_X, y - RM_Y);
      if (r.prov < 0) {                                 // kıyıda sadeleştirilmiş sınırın dışına düştü: en yakın il
        long best = 40L * 40L;
        for (int p = 0; p < TR_PROVS; p++) {
          const long dx = (long)pgm_read_word(&TR_PROV_X[p]) - (x - RM_X), dy = (long)pgm_read_byte(&TR_PROV_Y[p]) - (y - RM_Y);
          if (dx * dx + dy * dy < best) { best = dx * dx + dy * dy; r.prov = (int8_t)p; }
        }
      }
    }
    if (r.prov >= 0) snprintf(r.city, sizeof(r.city), "%s", TR_PROV_NAME[r.prov]);
  }
}

static void rptUserDelete(int userIndex) {              // userIndex: 0..
  if (userIndex < 0 || userIndex >= rptUserCount) return;
  for (int i = userIndex; i + 1 < rptUserCount; i++) rptUser[i] = rptUser[i + 1];
  rptUserCount--;
  rptUserSave();
  // Listeden de çıkar: elle eklenenler sondadır, yeniden dizilir
  int n = 0;
  for (int i = 0; i < rptCount; i++) if (!rpts[i].user) rpts[n++] = rpts[i];
  rptCount = n;
  rptAppendUser();
  rptSort();
}

// Klavyeden dönüş: ad -> frekans -> ton
static void rptKeyboardDone(bool ok) {
  if (!ok) { showScreen(SCR_HAM_RPT); return; }
  if (kbPurpose == KB_RPT_NAME) {
    if (!kbText[0]) { kbShowError("TYPE A NAME"); return; }
    snprintf(rptNewName, sizeof(rptNewName), "%.19s", kbText);
    openKeyboard(KB_RPT_FREQ, "LISTEN FREQUENCY (MHz)", "e.g. 145.750 or 439.2875", "", 9, 2);
  } else if (kbPurpose == KB_RPT_FREQ) {
    for (char* c = kbText; *c; c++) if (*c == ',') *c = '.';
    const double mhz = strtod(kbText, nullptr);
    if (!((mhz >= 144.0 && mhz <= 146.0) || (mhz >= 430.0 && mhz <= 440.0))) { kbShowError("USE 144-146 OR 430-440 MHz"); return; }
    rptNewHz = (uint32_t)llround(mhz * 1e6);
    openKeyboard(KB_RPT_TONE, "TONE (Hz)", "e.g. 88.5 - leave empty for none", "", 5, 2);
  } else {
    for (char* c = kbText; *c; c++) if (*c == ',') *c = '.';
    const double tone = kbText[0] ? strtod(kbText, nullptr) : 0.0;
    if (kbText[0] && (tone < 60.0 || tone > 260.0)) { kbShowError("USE 67 .. 254.1, OR EMPTY"); return; }
    if (rptUserCount < RPT_USER_MAX) {
      RptUser& u = rptUser[rptUserCount++];
      memset(&u, 0, sizeof(u));
      snprintf(u.name, sizeof(u.name), "%s", rptNewName);
      u.rxHz = rptNewHz;
      u.toneD = (uint16_t)lround(tone * 10.0);
      u.lat = (float)homeLat;
      u.lon = (float)homeLon;
      rptUserSave();
      int n = 0;
      for (int i = 0; i < rptCount; i++) if (!rpts[i].user) rpts[n++] = rpts[i];
      rptCount = n;
      rptAppendUser();
      rptSort();
      rptPage = 0;
    }
    showScreen(SCR_HAM_RPT);
  }
}

// ----- Ayrıntı -----
const int RI_B1_X = 20, RI_B2_X = 170, RI_B3_X = 320, RI_BW = 140;   // ayrıntının alt düğmeleri
static void losOpen();
// Kaymayı MHz olarak en çok 3 ondalıkla, sondaki sıfırları atarak yazar (-7.575, -7.55, -0.6)
static void rptFmtShift(char* out, size_t n, long shHz) {
  const char sign = shHz < 0 ? '-' : '+';
  const long khz = (labs(shHz) + 500L) / 1000L;
  const long mhz = khz / 1000L;
  const long frac = khz % 1000L;
  if (frac == 0)            snprintf(out, n, "%c%ld", sign, mhz);
  else if (frac % 100 == 0) snprintf(out, n, "%c%ld.%ld", sign, mhz, frac / 100L);
  else if (frac % 10 == 0)  snprintf(out, n, "%c%ld.%02ld", sign, mhz, frac / 10L);
  else                      snprintf(out, n, "%c%ld.%03ld", sign, mhz, frac);
}

static void drawRptInfo() {
  char buf[96], f1[12], f2[12], loc[8];
  if (rptSel < 0 || rptSel >= rptCount) { uiTitle("REPEATER"); return; }
  const Rpt& r = rpts[rptSel];
  snprintf(buf, sizeof(buf), "%.24s", r.place[0] ? r.place : r.call[0] ? r.call : r.city);
  uiTitle(buf);
  int y = 54;
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%s%s%s  %s", r.city, r.district[0] ? " / " : "", r.district, r.call);
  buf[37] = 0;
  lcd.drawString(buf, 240, y); y += 30;
  bpFmt(f1, sizeof(f1), r.rxHz);
  bpFmt(f2, sizeof(f2), r.txHz);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "LISTEN %s MHz", f1);
  lcd.drawString(buf, 240, y); y += 26;
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  if (r.txHz) {
    const long sh = (long)r.txHz - (long)r.rxHz;
    if (sh == 0) snprintf(buf, sizeof(buf), "SEND   %s (simplex)", f2);
    else {
      char shs[16];
      rptFmtShift(shs, sizeof(shs), sh);
      snprintf(buf, sizeof(buf), "SEND   %s (%s)", f2, shs);
    }
  } else {
    snprintf(buf, sizeof(buf), "SEND   not known");
  }
  lcd.drawString(buf, 240, y); y += 26;
  if (r.toneD) snprintf(buf, sizeof(buf), "TONE %d.%d Hz%s", r.toneD / 10, r.toneD % 10, r.toneDir == 2 ? " (send+receive)" : r.toneDir == 3 ? " (receive)" : r.toneDir == 1 ? " (send)" : "");
  else         snprintf(buf, sizeof(buf), "TONE none listed");
  lcd.drawString(buf, 240, y); y += 26;
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "MODE %s", r.mode);
  lcd.drawString(buf, 240, y); y += 26;
  if (r.dmrId || r.cc || r.ts[0]) {
    snprintf(buf, sizeof(buf), "DMR CC %d  TS %s  ID %lu", (int)r.cc, r.ts[0] ? r.ts : "-", (unsigned long)r.dmrId);
    lcd.drawString(buf, 240, y); y += 26;
  }
  const uint16_t red = uiRgb(255, 90, 90);
  lcd.setTextColor(r.status == RST_ACTIVE ? greenBright : r.status == RST_DISPUTED ? (uint16_t)TFT_YELLOW : red, TFT_BLACK);
  snprintf(buf, sizeof(buf), "STATUS %s%s%s", r.status == RST_ACTIVE ? "active" : r.status == RST_PASSIVE ? "PASSIVE" : r.status == RST_MAINT ? "MAINTENANCE" : "sources disagree",
           r.op[0] ? "  BY " : "", r.op);
  lcd.drawString(buf, 240, y); y += 30;
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  if (r.distKm < 9000.0f) {
    if (r.altM != -32768) snprintf(buf, sizeof(buf), "%s%d km  %s (%03d)  alt %d m", r.loc ? "" : "about ", (int)lroundf(r.distKm), compass16((float)r.brg), (int)r.brg, (int)r.altM);
    else                  snprintf(buf, sizeof(buf), "%s%d km  %s (%03d)", r.loc ? "" : "about ", (int)lroundf(r.distKm), compass16((float)r.brg), (int)r.brg);
  } else if (r.altM != -32768) {
    snprintf(buf, sizeof(buf), "distance not known  alt %d m", (int)r.altM);
  } else {
    snprintf(buf, sizeof(buf), "distance not known");
  }
  lcd.drawString(buf, 240, y); y += 26;
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  if (r.loc) {
    maidenhead(r.lat, r.lon, loc);
    snprintf(buf, sizeof(buf), "%.4f N  %.4f E  %s  -  %s", r.lat, r.lon, loc, r.loc == 'A' ? "position confirmed by two sources" : r.loc == 'B' ? "position from one source" : "position may be a town centre");
  } else {
    snprintf(buf, sizeof(buf), "no position in the list: the distance is to the centre of the province");
  }
  lcd.drawString(buf, 240, y); y += 16;
  if (r.note[0]) {                                      // not iki satıra bölünür
    snprintf(buf, sizeof(buf), "%.70s", r.note);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(buf, 240, y); y += 12;
    if (strlen(r.note) > 70) lcd.drawString(r.note + 70, 240, y);
  }
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (r.user) {
    uiButton(RI_B1_X, SATB_Y, RI_BW, SATB_H, "DELETE", false);
    uiButton(RI_B2_X, SATB_Y, RI_BW, SATB_H, "PATH", false);
    uiButton(RI_B3_X, SATB_Y, RI_BW, SATB_H, "BACK", false);
  } else {
    lcd.drawString("from a volunteer-compiled list: check on the air before relying on it", 240, 388);
    if (r.loc) {                                        // yeri biliniyorsa APRS haritasında gösterilebilir, görüş hattı çizilebilir
      uiButton(RI_B1_X, SATB_Y, RI_BW, SATB_H, "ON MAP", false);
      uiButton(RI_B2_X, SATB_Y, RI_BW, SATB_H, "PATH", false);
      uiButton(RI_B3_X, SATB_Y, RI_BW, SATB_H, "BACK", false);
    } else {
      uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false);
    }
  }
}

static void rptTap(int x, int y) {
  if (rpts == nullptr) { showScreen(SCR_HAM); return; }
  switch (screen) {
    case SCR_HAM_RPT:
      if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) {
        if (rptProvF >= 0) { rptProvF = -1; rptSort(); rptPage = 0; drawRptList(); }     // önce il süzgecini kaldır
        else showScreen(SCR_HAM);
      }
      else if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) { if (rptPage > 0) { rptPage--; drawRptRows(); } }
      else if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) { if ((rptPage + 1) * RL_ROWS < rptShown) { rptPage++; drawRptRows(); } }
      else if (inRect(x, y, RL_MAP_X, RL_BTN_Y, RL_MAP_W, RL_BTN_H))   showScreen(SCR_HAM_RPTMAP);
      else if (inRect(x, y, RL_BAND_X, RL_BTN_Y, RL_BAND_W, RL_BTN_H)) { rptBandF = (rptBandF + 1) % 3; rptSort(); rptPage = 0; drawRptButtons(); drawRptRows(); }
      else if (inRect(x, y, RL_MODE_X, RL_BTN_Y, RL_MODE_W, RL_BTN_H)) { rptModeF = (rptModeF + 1) % 6; rptSort(); rptPage = 0; drawRptButtons(); drawRptRows(); }
      else if (inRect(x, y, RL_UPD_X, RL_BTN_Y, RL_UPD_W, RL_BTN_H))   { rptRequest(); drawRptButtons(); drawRptRows(); }
      else if (inRect(x, y, RL_ADD_X, RL_BTN_Y, RL_ADD_W, RL_BTN_H)) {
        if (rptUserCount < RPT_USER_MAX) {
          rptBanner[0] = 0;
          openKeyboard(KB_RPT_NAME, "REPEATER NAME", "your own entry; kept when the list updates", "", 19, 0);
        } else {
          snprintf(rptBanner, sizeof(rptBanner), "MY LIST FULL (%d / %d) - delete an entry first", rptUserCount, RPT_USER_MAX);
          rptBannerMs = millis() ? millis() : 1;
          drawRptRows();
        }
      }
      else if (y >= RL_Y0 && y < RL_Y0 + RL_ROWS * RL_H) {
        const int k = rptPage * RL_ROWS + (y - RL_Y0) / RL_H;
        if (k < rptShown) { rptSel = rptOrder[k]; showScreen(SCR_HAM_RPTINFO); }
      }
      break;
    case SCR_HAM_RPTMAP:
      if (inRect(x, y, SATP_ALARM_X, SATB_Y, SATP_BTN_W, SATB_H)) { rptZoom = 1; rptViewX = rptViewY = 0; showScreen(SCR_HAM_RPT); }
      else if (inRect(x, y, SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H)) {
        if (rptZoom > 1) { rptZoom = 1; rptViewX = rptViewY = 0; drawRptMap(); }                    // ZOOM OUT
        else { rptProvF = -1; rptSort(); rptPage = 0; showScreen(SCR_HAM_RPT); }                    // ALL TURKEY
      } else if (rptZoom == 1) {
        if (x >= RM_X && x < RM_X + TR_W && y >= RM_Y && y < RM_Y + TR_H) { rptZoomTo((float)(x - RM_X), (float)(y - RM_Y)); drawRptMap(); }      // dokunulan yere yaklaş
      } else if (x >= RM_X && x < RM_X + TR_W && y >= RM_Y && y < RM_Y + RM_VIEW_H) {
        const float bx = rptViewX + (float)(x - RM_X) / rptZoom, by = rptViewY + (float)(y - RM_Y) / rptZoom;
        const bool edge = x < RM_X + 36 || x >= RM_X + TR_W - 36 || y < RM_Y + 30 || y >= RM_Y + RM_VIEW_H - 30;
        const float oldX = rptViewX, oldY = rptViewY;
        if (edge) rptZoomTo(bx, by);                                                               // kenara dokunmak haritayı o yöne kaydırır
        if (edge && (rptViewX != oldX || rptViewY != oldY)) { drawRptMap(); break; }
        const int p = rptProvAt((int)lroundf(bx), (int)lroundf(by));
        if (p >= 0) { rptProvF = p; rptSort(); rptPage = 0; rptZoom = 1; rptViewX = rptViewY = 0; showScreen(SCR_HAM_RPT); }
      }
      break;
    default:                                            // SCR_HAM_RPTINFO
      if (rptSel >= 0 && rptSel < rptCount && (rpts[rptSel].user || rpts[rptSel].loc) && inRect(x, y, RI_B2_X, SATB_Y, RI_BW, SATB_H)) {
        losOpen();                                      // PATH: görüş hattı
      } else if (rptSel >= 0 && rptSel < rptCount && rpts[rptSel].user && inRect(x, y, RI_B1_X, SATB_Y, RI_BW, SATB_H)) {
        rptUserDelete(rpts[rptSel].user - 1);           // elle eklenen: DELETE
        rptSel = 0;
        showScreen(SCR_HAM_RPT);
      } else if (rptSel >= 0 && rptSel < rptCount && !rpts[rptSel].user && rpts[rptSel].loc && inRect(x, y, RI_B1_X, SATB_Y, RI_BW, SATB_H)) {
        const Rpt& r = rpts[rptSel];                    // ON MAP: APRS haritası bu röleyi ortalayarak açılır
        mapPeekLat = r.lat;
        mapPeekLon = r.lon;
        snprintf(mapPeekName, sizeof(mapPeekName), "%.23s", r.place[0] ? r.place : r.call[0] ? r.call : r.city);
        mapPeekNext = true;
        setMode(MODE_APRS);
      } else if (y >= SATB_Y - 4) {
        showScreen(SCR_HAM_RPT);
      }
      break;
  }
}

// ----- Röleye görüş hattı (arazi profili) -----
// Konumunuzla röle arasındaki 100 noktanın yüksekliği Open-Meteo'nun yükseklik servisinden alınır
// (Copernicus DEM GLO-90, 90 m; ticari olmayan kullanım ücretsiz, CC BY 4.0; tek istekte 100 nokta).
// Dünyanın eğriliği k = 4/3 (standart kırılma) ile eklenir; 1. Fresnel bölgesinin %60'ı açık mı diye bakılır.
// Ağaçlar ve binalar modelde yoktur; rölenin anten yüksekliği listede olmadığı için seçilen değer varsayılır.
#define LOS_URL_HEAD "https://api.open-meteo.com/v1/elevation?latitude="
const int LOS_N = 100;
const int LOS_MY_N = 5, LOS_RPT_N = 5;
static const uint8_t LOS_MY_DM[LOS_MY_N]  = {15, 20, 50, 100, 200};     // dm
static const uint8_t LOS_RPT_M[LOS_RPT_N] = {5, 10, 15, 30, 50};        // m
static uint8_t  losMyIdx = 1, losRptIdx = 2;                           // NVS "losm", "losr"
static float* losElev = nullptr;   // 5.52: PSRAM (memInit)
static float* losPendElev = nullptr;   // 5.52: PSRAM (memInit)
static double   losLat0 = 0, losLon0 = 0, losLat1 = 0, losLon1 = 0;    // istek: ev ve röle
static double   losHaveLat0 = 999, losHaveLon0 = 0, losHaveLat1 = 999, losHaveLon1 = 0;
static int      losHttp = 0, losPendHttp = 0;
static bool     losHave = false;
static volatile bool losBusy = false, losReady = false;
static char*    losUrl = nullptr;                                      // PSRAM, ~1,8 KB

// Görevde: 100 noktanın yüksekliği
static void losRun() {
  losPendHttp = 0;
  if (WiFi.status() != WL_CONNECTED || tileBuf == nullptr) { losPendHttp = -1; losReady = true; return; }
  if (losUrl == nullptr) losUrl = (char*)ps_malloc(2200);
  if (losUrl == nullptr) { losPendHttp = -4; losReady = true; return; }
  size_t n = snprintf(losUrl, 2200, "%s", LOS_URL_HEAD);
  for (int i = 0; i < LOS_N; i++) n += snprintf(losUrl + n, 2200 - n, "%s%.4f", i ? "," : "", losLat0 + (losLat1 - losLat0) * i / (LOS_N - 1));
  n += snprintf(losUrl + n, 2200 - n, "&longitude=");
  for (int i = 0; i < LOS_N; i++) n += snprintf(losUrl + n, 2200 - n, "%s%.4f", i ? "," : "", losLon0 + (losLon1 - losLon0) * i / (LOS_N - 1));
  size_t len = 0;
  const int code = satDownload(losUrl, len);
  if (code != HTTP_CODE_OK) { losPendHttp = code != 0 ? code : -1; losReady = true; return; }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc(&psramAllocator);
#else
  DynamicJsonDocument doc(8192);
#endif
  if (deserializeJson(doc, (const char*)tileBuf, len)) { losPendHttp = -2; losReady = true; return; }
  JsonArray a = doc["elevation"].as<JsonArray>();
  if (a.isNull() || (int)a.size() != LOS_N) { losPendHttp = -2; losReady = true; return; }
  int i = 0;
  for (JsonVariant v : a) losPendElev[i++] = v.as<float>();
  Serial.printf("Gorus hatti: %d nokta, %.0f m -> %.0f m\n", LOS_N, losPendElev[0], losPendElev[LOS_N - 1]);
  losReady = true;
}

static bool losRptPos(double& lat, double& lon) {
  if (rpts == nullptr || rptSel < 0 || rptSel >= rptCount) return false;
  const Rpt& r = rpts[rptSel];
  if (!r.loc && !r.user) return false;
  if (r.lat == 0.0f && r.lon == 0.0f) return false;
  lat = r.lat;
  lon = r.lon;
  return true;
}

static void losRequest() {
  double la, lo;
  if (losBusy || rptBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || wifiSetupActive || !losRptPos(la, lo)) return;
  losLat0 = homeLat; losLon0 = homeLon; losLat1 = la; losLon1 = lo;
  losBusy = true;
  losJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

static bool losCurrent() {                              // eldeki profil bu röle ve bu konum için mi
  double la, lo;
  if (!losHave || !losRptPos(la, lo)) return false;
  return fabs(losHaveLat0 - homeLat) < 1e-4 && fabs(losHaveLon0 - homeLon) < 1e-4 && fabs(losHaveLat1 - la) < 1e-4 && fabs(losHaveLon1 - lo) < 1e-4;
}

static void drawHamLos();
static void losService() {
  if (losReady) {
    losReady = false;
    losBusy = false;
    losHttp = losPendHttp;
    if (losPendHttp == 0) {
      memcpy(losElev, losPendElev, (sizeof(float) * (LOS_N)));
      losHave = true;
      losHaveLat0 = losLat0; losHaveLon0 = losLon0; losHaveLat1 = losLat1; losHaveLon1 = losLon1;
    }
    if (screen == SCR_HAM_LOS) drawHamLos();
  }
  if (screen == SCR_HAM_LOS && losJob && !rptReady && fetchTaskHandle != nullptr) xTaskNotifyGive(fetchTaskHandle);
}

// Hesap: her noktada görüş çizgisinin araziden (eğrilik eklenmiş) yüksekliği ve %60 Fresnel payı
static void losCompute(float fMhz, float& km, float& minClear, float& minClearKm, float& fresMargin, float& fresKm, float& fresClearPct) {
  km = distanceKm(losHaveLat0, losHaveLon0, losHaveLat1, losHaveLon1);
  const float h0 = losElev[0] + LOS_MY_DM[losMyIdx] / 10.0f, h1 = losElev[LOS_N - 1] + LOS_RPT_M[losRptIdx];
  minClear = 1e9f; minClearKm = 0; fresMargin = 1e9f; fresKm = 0; fresClearPct = 100.0f;
  if (km < 0.05f) {
    minClear = (h0 < h1 ? h0 : h1) - losElev[0];
    fresMargin = minClear;
    return;
  }
  const float fGhz = fMhz > 1.0f ? fMhz / 1000.0f : 0.145f;
  for (int i = 1; i < LOS_N - 1; i++) {
    const float d1 = km * i / (LOS_N - 1), d2 = km - d1;
    const float bulge = d1 * d2 / (12.742f * 4.0f / 3.0f);                    // m, k = 4/3
    const float line = h0 + (h1 - h0) * i / (LOS_N - 1);
    const float clear = line - (losElev[i] + bulge);
    const float r1 = 17.32f * sqrtf(d1 * d2 / (fGhz * km));                   // 1. Fresnel yarıçapı (m)
    const float f60 = 0.6f * r1;                                              // m
    if (clear < minClear) { minClear = clear; minClearKm = d1; }
    if (clear - f60 < fresMargin) {
      fresMargin = clear - f60;
      fresKm = d1;
      fresClearPct = r1 > 0.01f ? (clear / r1 * 100.0f) : 100.0f;
    }
  }
}

const int LOS_X = 20, LOS_W = 440, LOS_Y = 76, LOS_H = 158;
const int LOS_BTN_Y = 344, LOS_BTN_H = 40;

static void drawHamLos() {
  char buf[112], f[12];
  double la, lo;
  const bool pos = losRptPos(la, lo);
  const Rpt* r = (rpts && rptSel >= 0 && rptSel < rptCount) ? &rpts[rptSel] : nullptr;
  snprintf(buf, sizeof(buf), "PATH TO %.20s", r ? (r->place[0] ? r->place : r->call[0] ? r->call : r->city) : "REPEATER");
  uiTitle(buf);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false);
  snprintf(buf, sizeof(buf), "MY ANT %d.%d m", LOS_MY_DM[losMyIdx] / 10, LOS_MY_DM[losMyIdx] % 10);
  uiButton(20, LOS_BTN_Y, 210, LOS_BTN_H, buf, false);
  snprintf(buf, sizeof(buf), "RPT ANT %d m", (int)LOS_RPT_M[losRptIdx]);
  uiButton(250, LOS_BTN_Y, 210, LOS_BTN_H, buf, false);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("terrain: Copernicus GLO-90 / Open-Meteo (CC BY 4.0), no trees or buildings", 240, 391);
  if (!pos || r == nullptr) { uiCenterText("this repeater has no position", 180, uiRgb(255, 90, 90)); return; }
  const float fMhz = r->rxHz / 1e6f;
  if (!losCurrent()) {
    uiCenterText(losBusy ? "DOWNLOADING TERRAIN..." : losHttp ? "TERRAIN DOWNLOAD FAILED" : WiFi.status() != WL_CONNECTED ? "NO WIFI" : "WAITING...", 170,
                 losHttp && !losBusy ? uiRgb(255, 90, 90) : greenBright);
    if (losHttp && !losBusy) { snprintf(buf, sizeof(buf), "error %d - BACK and open again to retry", losHttp); uiCenterText(buf, 200, greenDim); }
    return;
  }
  float km, minClear, minKm, fres, fresKm, fresPct;
  losCompute(fMhz, km, minClear, minKm, fres, fresKm, fresPct);
  const float h0 = losElev[0] + LOS_MY_DM[losMyIdx] / 10.0f, h1 = losElev[LOS_N - 1] + LOS_RPT_M[losRptIdx];
  bpFmt(f, sizeof(f), r->rxHz);
  double gk, brg;
  greatCircle(losHaveLat0, losHaveLon0, losHaveLat1, losHaveLon1, gk, brg);
  const int brgDeg = (((int)lround(brg)) % 360 + 360) % 360;
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  if (km < 0.05f) snprintf(buf, sizeof(buf), "< 50 m  %s MHz", f);
  else            snprintf(buf, sizeof(buf), "%.1f km  %s (%03d)  %s MHz", km, compass16((float)brgDeg), brgDeg, f);
  lcd.drawString(buf, 240, 50);

  if (km < 0.05f) {
    lcd.drawRect(LOS_X - 1, LOS_Y - 1, LOS_W + 2, LOS_H + 2, greenDark);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString("SAME LOCATION (< 50 m)", 240, LOS_Y + LOS_H / 2 - 10);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString("path profile and Fresnel zone skipped at zero distance", 240, LOS_Y + LOS_H / 2 + 16);
    lcd.setTextDatum(top_center);
    lcd.setTextColor(green, TFT_BLACK);
    if (r->altM != -32768) snprintf(buf, sizeof(buf), "ground %.0f m - RPT alt %d m (DEM %.0f m)", losElev[0], (int)r->altM, losElev[LOS_N - 1]);
    else                   snprintf(buf, sizeof(buf), "ground %.0f m - antennas at %.0f m / %.0f m ASL", losElev[0], h0, h1);
    lcd.drawString(buf, 240, 316);
    return;
  }

  // Ölçek: en alçak arazi .. en yüksek (arazi+eğrilik, görüş çizgisi)
  float lo_ = 1e9f, hi_ = -1e9f;
  float top[LOS_N];
  for (int i = 0; i < LOS_N; i++) {
    const float d1 = km * i / (LOS_N - 1), d2 = km - d1;
    top[i] = losElev[i] + d1 * d2 / (12.742f * 4.0f / 3.0f);
    if (losElev[i] < lo_) lo_ = losElev[i];
    if (top[i] > hi_) hi_ = top[i];
  }
  if (h0 > hi_) hi_ = h0;
  if (h1 > hi_) hi_ = h1;
  lo_ -= 10.0f; hi_ += 20.0f;
  if (hi_ - lo_ < 60.0f) hi_ = lo_ + 60.0f;
  const int plotTop = LOS_Y, plotBottom = LOS_Y + LOS_H - 1;
  auto py = [&](float h) {
    int y = LOS_Y + LOS_H - (int)((h - lo_) * LOS_H / (hi_ - lo_));
    if (y < plotTop) y = plotTop;
    if (y > plotBottom) y = plotBottom;
    return y;
  };
  lcd.drawRect(LOS_X - 1, LOS_Y - 1, LOS_W + 2, LOS_H + 2, greenDark);
  lcd.setClipRect(LOS_X, LOS_Y, LOS_W, LOS_H);
  const uint16_t earth = uiRgb(120, 90, 50), earthTop = uiRgb(170, 140, 80);
  for (int x = 0; x < LOS_W; x++) {
    const float t = (float)x * (LOS_N - 1) / (LOS_W - 1);
    const int i = (int)t;
    const float fr = t - i;
    const float h = i >= LOS_N - 1 ? top[LOS_N - 1] : top[i] + (top[i + 1] - top[i]) * fr;
    const int y = py(h);
    if (y <= plotBottom) lcd.drawFastVLine(LOS_X + x, y, LOS_Y + LOS_H - y, earth);
    lcd.drawPixel(LOS_X + x, y, earthTop);
  }
  // %60 Fresnel sınırı (kesik, grafik çerçevesine sıkıştırılmış) ve görüş çizgisi
  const float fGhz = fMhz > 1.0f ? fMhz / 1000.0f : 0.145f;
  const uint16_t cyan = uiRgb(60, 200, 220);
  for (int x = 0; x < LOS_W; x += 4) {
    const float d1 = km * x / (LOS_W - 1), d2 = km - d1;
    const float line = h0 + (h1 - h0) * x / (LOS_W - 1);
    const float f60 = (d1 > 0 && d2 > 0) ? 0.6f * 17.32f * sqrtf(d1 * d2 / (fGhz * km)) : 0.0f;
    const int fy = py(line - f60);
    lcd.drawFastHLine(LOS_X + x, fy, 2, cyan);
  }
  const uint16_t lineC = minClear < 0 ? uiRgb(255, 90, 90) : (uint16_t)TFT_YELLOW;
  lcd.drawLine(LOS_X, py(h0), LOS_X + LOS_W - 1, py(h1), lineC);
  lcd.fillCircle(LOS_X + 2, py(h0), 3, TFT_WHITE);
  lcd.fillCircle(LOS_X + LOS_W - 3, py(h1), 3, TFT_WHITE);
  if (minClear < 0 && km > 0.0f) {
    int bx = LOS_X + (int)(minKm * (LOS_W - 1) / km);
    if (bx < LOS_X) bx = LOS_X;
    if (bx > LOS_X + LOS_W - 1) bx = LOS_X + LOS_W - 1;
    lcd.drawFastVLine(bx, LOS_Y, LOS_H, uiRgb(255, 90, 90));
  }
  lcd.clearClipRect();
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.setTextDatum(top_left);
  snprintf(buf, sizeof(buf), "%.0f m", hi_);   lcd.drawString(buf, LOS_X + 3, LOS_Y + 2);
  snprintf(buf, sizeof(buf), "%.0f m", lo_);   lcd.drawString(buf, LOS_X + 3, LOS_Y + LOS_H - 10);
  lcd.drawString("ME", LOS_X, LOS_Y + LOS_H + 4);
  lcd.setTextDatum(top_right);
  lcd.drawString("REPEATER", LOS_X + LOS_W, LOS_Y + LOS_H + 4);
  lcd.setTextDatum(top_center);
  lcd.drawString("yellow: line of sight   cyan dashes: 60% of 1st Fresnel zone   k = 4/3", 240, LOS_Y + LOS_H + 16);
  // Sonuç
  lcd.setTextSize(2);
  if (minClear < 0) {
    lcd.setTextColor(uiRgb(255, 90, 90), TFT_BLACK);
    lcd.drawString("BLOCKED BY TERRAIN", 240, 268);
    snprintf(buf, sizeof(buf), "ground %.0f m above line at %.1f km", -minClear, minKm);
  } else if (fres < 0) {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString("LINE OF SIGHT, FRESNEL CUT", 240, 268);
    snprintf(buf, sizeof(buf), "Fresnel %.0f%% at %.1f km (min %.0f m at %.1f km)", fresPct, fresKm, minClear, minKm);
  } else {
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString("CLEAR LINE OF SIGHT", 240, 268);
    snprintf(buf, sizeof(buf), "lowest %.0f m at %.1f km (Fresnel %.0f%% at %.1f km)", minClear, minKm, fresPct, fresKm);
  }
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(buf, 240, 290);
  // Serbest uzay yol kaybı (FSPL) ve tahmini alım düzeyi (5 W, 0 dBi)
  const float fspl = hamFsplDb(km, fMhz);
  const float rxDbm = hamEstRxDbm(5.0f, 0.0f, 0.0f, fspl);
  lcd.setTextColor(cyan, TFT_BLACK);
  snprintf(buf, sizeof(buf), "FSPL %.1f dB  -  est RX %.0f dBm (5 W, 0 dBi)", fspl, rxDbm);
  lcd.drawString(buf, 240, 304);
  // Yükseklik (röle rakımı CSV'de varsa + DEM uç noktaları)
  lcd.setTextColor(green, TFT_BLACK);
  if (r->altM != -32768) snprintf(buf, sizeof(buf), "ME %.0f m / RPT alt %d m (DEM %.0f m) - ant %.0f/%.0f m ASL", losElev[0], (int)r->altM, losElev[LOS_N - 1], h0, h1);
  else                   snprintf(buf, sizeof(buf), "ground %.0f m / %.0f m - antennas %.0f m / %.0f m ASL", losElev[0], losElev[LOS_N - 1], h0, h1);
  lcd.drawString(buf, 240, 317);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(r->loc == 'C' ? "repeater position may be a town centre - the result is a rough guide" : "from your LOCATION setting; antenna heights above ground below", 240, 330);
}

static void losSaveSettings() {
  lcd.fillScreen(TFT_BLACK);
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("losm", losMyIdx);
  prefs.putUChar("losr", losRptIdx);
  prefs.end();
}

static void losOpen() {
  if (!losCurrent() && !losBusy) losRequest();
  showScreen(SCR_HAM_LOS);
}

static void losTap(int x, int y) {
  if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) { showScreen(SCR_HAM_RPTINFO); return; }
  if (inRect(x, y, 20, LOS_BTN_Y, 210, LOS_BTN_H))  { losMyIdx = (uint8_t)((losMyIdx + 1) % LOS_MY_N); losSaveSettings(); showScreen(SCR_HAM_LOS); return; }
  if (inRect(x, y, 250, LOS_BTN_Y, 210, LOS_BTN_H)) { losRptIdx = (uint8_t)((losRptIdx + 1) % LOS_RPT_N); losSaveSettings(); showScreen(SCR_HAM_LOS); return; }
}

// ----- Yayılım sayfası -----
// X-ışını satırı (5.34). Dönüş: 0 veri yok, 1 bilgi, 2 uyarı (R1: M1 ve üstü), 3 kuvvetli (R2: M5 ve üstü).
// Uyarı yalnızca ölçüm son bir saatin içindeyse verilir; patlamanın etkisi (D katmanı emilimi) Dünya'nın gündüz tarafındadır.
static int propXrayLine(char* out, size_t cap) {
  out[0] = 0;
  if (!propXrNow[0] || propXrTagUnix == 0) return 0;
  const uint32_t unix = (uint32_t)time(nullptr);
  const time_t tg = (time_t)propXrTagUnix, tx = (time_t)propXrMaxUnix;
  struct tm a, b;
  gmtime_r(&tg, &a);
  gmtime_r(&tx, &b);
  const int r = xrayRScale(propXrNow);
  const bool fresh = unix + 600UL >= propXrTagUnix && unix <= propXrTagUnix + 3600UL;
  if (r >= 1 && fresh) {
    double az, el;
    sunAzEl((double)unix, homeLat, homeLon, az, el);
    if (r >= 2) snprintf(out, cap, "X-RAY %s %02d:%02d UTC (R%d): HF fade-out likely, sunlit side (%s here)", propXrNow, a.tm_hour, a.tm_min, r, el > 0 ? "day" : "night");
    else        snprintf(out, cap, "X-RAY %s %02d:%02d UTC (R1): weak HF fade possible, sunlit side (%s here)", propXrNow, a.tm_hour, a.tm_min, el > 0 ? "day" : "night");
    return r >= 2 ? 3 : 2;
  }
  if (propXrMax[0] && propXrMaxUnix != 0 && propXrTagUnix >= propXrMaxUnix && propXrTagUnix - propXrMaxUnix < 86400UL)
    snprintf(out, cap, "X-RAY %s %02d:%02d UTC - last flare %s %02d:%02d UTC - guide: SFI / Kp / Bz", propXrNow, a.tm_hour, a.tm_min, propXrMax, b.tm_hour, b.tm_min);
  else if (propXrMax[0] && propXrMaxUnix != 0)
    snprintf(out, cap, "X-RAY %s %02d:%02d UTC - last flare %s on %02d.%02d - guide: SFI / Kp / Bz", propXrNow, a.tm_hour, a.tm_min, propXrMax, b.tm_mday, b.tm_mon + 1);
  else
    snprintf(out, cap, "X-RAY %s %02d:%02d UTC - band guide from SFI / Kp / Bz", propXrNow, a.tm_hour, a.tm_min);
  return 1;
}

// ALL VIEW paneli için kısa biçim (en çok 34 harf). Dönüş propXrayLine ile aynı: 0 veri yok, 1 bilgi, 2 zayıf kararma (R1), 3 kararma (R2+)
static int propXrayShort(char* out, size_t cap) {
  char big[112];
  const int lv = propXrayLine(big, sizeof(big));
  out[0] = 0;
  if (lv == 0) return 0;
  if (lv == 3)      snprintf(out, cap, "X-RAY %.6s: HF fade-out likely", propXrNow);
  else if (lv == 2) snprintf(out, cap, "X-ray %.6s: weak HF fade possible", propXrNow);
  else if (propXrMax[0] && propXrMaxUnix != 0 && propXrTagUnix >= propXrMaxUnix && propXrTagUnix - propXrMaxUnix < 86400UL)
    snprintf(out, cap, "X-ray %.6s, last flare %.6s", propXrNow, propXrMax);
  else snprintf(out, cap, "X-ray %.6s", propXrNow);
  return lv;
}

static const char* propKpWord(float kp) {
  return kp < 3.0f ? "quiet" : kp < 4.0f ? "unsettled" : kp < 5.0f ? "active" : kp < 6.0f ? "storm G1" : kp < 7.0f ? "storm G2" : kp < 8.0f ? "storm G3" : kp < 9.0f ? "storm G4" : "storm G5";
}

static uint16_t propKpColor(float kp) {
  return kp < 4.0f ? greenBright : kp < 5.0f ? (uint16_t)TFT_YELLOW : uiRgb(255, 80, 80);
}

static void drawPropagation() {
  char buf[96];
  uiTitle("PROPAGATION");
  const float kp = propKpCount > 0 ? propKp[propKpCount - 1] : NAN;
  lcd.drawRect(20, 48, 215, 92, greenDim);
  lcd.drawRect(245, 48, 215, 92, greenDim);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("SOLAR FLUX (10.7 cm)", 127, 53);
  lcd.drawString("PLANETARY K INDEX", 352, 53);
  lcd.setTextSize(5);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  if (isnan(propSfi)) snprintf(buf, sizeof(buf), "--"); else snprintf(buf, sizeof(buf), "%d", (int)lroundf(propSfi));
  lcd.drawString(buf, 127, 68);
  lcd.setTextColor(isnan(kp) ? greenDim : propKpColor(kp), TFT_BLACK);
  if (isnan(kp)) snprintf(buf, sizeof(buf), "--"); else snprintf(buf, sizeof(buf), "%.1f", kp);
  lcd.drawString(buf, 352, 68);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(isnan(propSfi) ? "" : propSfi < 80 ? "low" : propSfi < 120 ? "moderate" : propSfi < 160 ? "high" : "very high", 127, 116);
  lcd.drawString(isnan(kp) ? "" : propKpWord(kp), 352, 116);

  char w[24] = "--", bz[16] = "--", bt[16] = "--";
  if (!isnan(propWind)) snprintf(w, sizeof(w), "%d", (int)lroundf(propWind));
  if (!isnan(propBz)) snprintf(bz, sizeof(bz), "%+.0f", propBz);
  if (!isnan(propBt)) snprintf(bt, sizeof(bt), "%.0f", propBt);
  snprintf(buf, sizeof(buf), "WIND %s km/s  Bz %s  Bt %s nT", w, bz, bt);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(buf, 240, 146);

  // Kp'nin son üç günü: her çubuk üç saat; çizgi fırtına eşiği (Kp 5); çubuklar 9.0 ile sınırlı
  const int gx = 40, gy = 168, gw = 400, gh = 62;
  lcd.drawRect(gx - 1, gy - 1, gw + 2, gh + 2, greenDim);
  lcd.drawFastHLine(gx, gy + gh - (int)(5.0f / 9.0f * gh), gw, greenDark);
  for (int i = 0; i < propKpCount; i++) {
    const float kClamped = propKp[i] > 9.0f ? 9.0f : (propKp[i] < 0.0f ? 0.0f : propKp[i]);
    int h = (int)lroundf(kClamped / 9.0f * gh);
    if (h > gh) h = gh;
    if (h < 1) h = 1;
    const int x = gx + (PROP_KP_N - propKpCount + i) * gw / PROP_KP_N;
    lcd.fillRect(x + 2, gy + gh - h, gw / PROP_KP_N - 3, h, propKpColor(propKp[i]));
  }
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("Kp, last 3 days - one bar = 3 hours - line = storm level (5)", 240, gy + gh + 4);

  // HF bant durum matrisi (80m..10m, Gündüz / Gece) — src/ham_extras.h
  const int mx0 = 18, my0 = 248;
  lcd.drawRect(mx0, my0, 444, 114, greenDark);
  lcd.drawFastVLine(240, my0 + 1, 112, greenDark);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.drawString("BAND", 46, my0 + 4);  lcd.drawString("DAY", 122, my0 + 4);  lcd.drawString("NIGHT", 198, my0 + 4);
  lcd.drawString("BAND", 268, my0 + 4); lcd.drawString("DAY", 344, my0 + 4);  lcd.drawString("NIGHT", 420, my0 + 4);
  lcd.drawFastHLine(mx0 + 2, my0 + 15, 440, greenDark);
  if (!isnan(propSfi) || !isnan(kp)) {
    HfBandCond bands[8];
    hamComputeHfBands(propSfi, kp, propBz, bands);
    auto drawBadge = [&](int cx, int ry, uint8_t rating) {
      const uint16_t bg = rating == HAM_BAND_GOOD ? uiRgb(0, 96, 32)
                        : rating == HAM_BAND_FAIR ? uiRgb(104, 84, 0)
                                                  : uiRgb(116, 22, 22);
      const uint16_t fg = rating == HAM_BAND_GOOD ? greenBright
                        : rating == HAM_BAND_FAIR ? (uint16_t)TFT_YELLOW
                                                  : uiRgb(255, 110, 110);
      const char* lbl = rating == HAM_BAND_GOOD ? "GOOD" : rating == HAM_BAND_FAIR ? "FAIR" : "POOR";
      lcd.fillRoundRect(cx - 32, ry, 64, 18, 3, bg);
      lcd.setTextDatum(middle_center);
      lcd.setTextSize(1);
      lcd.setTextColor(fg, bg);
      lcd.drawString(lbl, cx, ry + 9);
    };
    for (int i = 0; i < 8; i++) {
      const int col = i / 4;
      const int row = i % 4;
      const int ry = my0 + 20 + row * 23;
      const int bx = col == 0 ? 46 : 268;
      const int dx = col == 0 ? 122 : 344;
      const int nx = col == 0 ? 198 : 420;
      lcd.setTextDatum(middle_center);
      lcd.setTextSize(2);
      lcd.setTextColor(TFT_WHITE, TFT_BLACK);
      lcd.drawString(bands[i].band, bx, ry + 9);
      drawBadge(dx, ry, bands[i].dayRating);
      drawBadge(nx, ry, bands[i].nightRating);
    }
  } else {
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("HF bands: waiting for NOAA data", 240, my0 + 64);
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  char xr[112];
  const int xl = propXrayLine(xr, sizeof(xr));          // X-ışını: uyarı her şeyin önünde, bilgi en sonda
  if (xl >= 2) {
    lcd.setTextColor(xl >= 3 ? uiRgb(255, 110, 110) : (uint16_t)TFT_YELLOW, TFT_BLACK);
    lcd.drawString(xr, 240, 366);
  } else if (!isnan(propBz) && propBz <= -10.0f) {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString("Bz strongly south: Kp may rise - HF guide from SFI/Kp/Bz", 240, 366);
  } else if (xl == 1) {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(xr, 240, 366);
  } else {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("HF band guide from SFI / Kp / Bz - not a forecast", 240, 366);
  }

  const uint32_t unix = (uint32_t)time(nullptr);
  uint16_t color = green;
  if (propBusy)                         snprintf(buf, sizeof(buf), "NOAA SWPC: downloading...");
  else if (propFetchedUnix == 0) {
    if (propHttp != 0)                  { snprintf(buf, sizeof(buf), "NOAA SWPC: no data (error %d) - tap UPDATE to retry", propHttp); color = TFT_YELLOW; }
    else                                snprintf(buf, sizeof(buf), WiFi.status() == WL_CONNECTED ? "NOAA SWPC: waiting" : "NOAA SWPC: needs WiFi");
  } else {
    const uint32_t ageMin = unix > propFetchedUnix ? (unix - propFetchedUnix) / 60 : 0;
    if (propGot < 4 || propHttp != 0)   { snprintf(buf, sizeof(buf), "NOAA SWPC: %d of 4 values read (error %d) - %lu min ago", propGot, propHttp, (unsigned long)ageMin); color = TFT_YELLOW; }
    else                                { snprintf(buf, sizeof(buf), "NOAA SWPC - Kp of %s UTC - downloaded %lu min ago", propKpTime, (unsigned long)ageMin); if (ageMin > 90) color = TFT_YELLOW; }   // (5.34: eskiyen veri sarı)
  }
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 381);
  uiButton(PRI_UPD_X, MB_Y, PRI_UPD_W, MB_H, "UPDATE", propBusy);
  uiButton(PRI_ION_X, MB_Y, PRI_ION_W, MB_H, "IONOSONDE", false);      // 5.49: iyonosonda HF INDICES sayfasından açılır (71_iyonosonda.ino)
  uiButton(PRI_BACK_X, MB_Y, PRI_BACK_W, MB_H, "BACK", false);
}

static void propRequest() {
  if (propBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED) return;
  propTriedUnix = (uint32_t)time(nullptr);
  propBusy = true;
  propJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

static void propService() {
  if (propReady) {
    propReady = false;
    propBusy = false;
    propHttp = propPendHttp;
    if (propPendGot > 0) {                              // en az bir değer geldiyse göster; gelmeyenler boş kalır
      propSfi = propPendSfi; propWind = propPendWind; propBz = propPendBz; propBt = propPendBt;
      propKpCount = propPendKpCount;
      memcpy(propKp, propPendKp, sizeof(propKp));
      snprintf(propKpTime, sizeof(propKpTime), "%s", propPendKpTime);
      propGot = propPendGot;
      propFetchedUnix = (uint32_t)time(nullptr);
    }
    if (propPendXrNow[0]) {                             // X-ışını geldiyse yenile (gelmediyse eskisi kalır, anı ekranda yazar)
      memcpy(propXrNow, propPendXrNow, sizeof(propXrNow));
      memcpy(propXrMax, propPendXrMax, sizeof(propXrMax));
      propXrTagUnix = propPendXrTagUnix;
      propXrMaxUnix = propPendXrMaxUnix;
    }
    if (screen == SCR_HAM_PROP) drawPropagation();
  }
  if ((screen != SCR_HAM_PROP && screen != SCR_PROP_ALL) || propBusy) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL || (propTriedUnix != 0 && unix - propTriedUnix < PROP_MIN_GAP_S)) return;
  if (propFetchedUnix == 0 || unix - propFetchedUnix > PROP_REFRESH_S) {
    propRequest();
    if (propBusy && screen == SCR_HAM_PROP) drawPropagation();   // (ALL VIEW açıkken INDICES sayfası onun üstüne çizilmesin: v5.35.1)
  }
}

static void propTap(int x, int y) {
  if (propInfoHit(x, y)) return;                        // SFI, Kp, WIND, Bz, Bt: açıklama kartı
  if (inRect(x, y, PRI_BACK_X, MB_Y, PRI_BACK_W, MB_H)) showScreen(SCR_PROP_MENU);
  else if (inRect(x, y, PRI_ION_X, MB_Y, PRI_ION_W, MB_H)) showScreen(SCR_IONO);
  else if (inRect(x, y, PRI_UPD_X, MB_Y, PRI_UPD_W, MB_H)) {
    const uint32_t unix = (uint32_t)time(nullptr);
    if (propTriedUnix == 0 || unix - propTriedUnix >= 60) { propRequest(); drawPropagation(); }       // elle: dakikada en çok bir
  }
}

// ----- AURORA (HAM RADIO > PROPAGATION > AURORA) -----
// Oval'in ekvatora yakın kenarı NOAA G ölçeğinden: Kp 5 ~60°, 6 ~55°, 7 ~50°, 8 ~45°, 9 ~40° jeomanyetik enlem;
// arası doğrusal (85 - 5 Kp), sakin günlerde en çok 67°. Jeomanyetik enlem eğik dipolden (IGRF 2025 kutbu
// 80,8° K, 72,7° B). Kaba bir yol göstericidir. Görülebilir: bulunduğunuz enlem ovalin kenarına ulaşmış.
// VHF aurora (radyo yansıması): oval 10° (yaklaşık 1100 km) kutba doğru ya da daha yakında.
const uint32_t AURORA_PAGE_S = 10UL * 60UL, AURORA_BG_S = 15UL * 60UL, AURORA_RETRY_S = 5UL * 60UL;
static uint8_t  auroraAlert = 0;                         // NVS "aual": 0 kapalı, 1 VHF, 2 görülebilir
static int      auroraLevel = -1;                        // son hesaplanan düzey (0 yok, 1 VHF, 2 görülebilir)
static int      auroraRangLevel = 0;                     // son uyarılan düzey (VHF -> SEEN yükseltmesine izin için)
static uint32_t auroraRangUnix = 0;
static const char* const AURORA_ALERT_NAME[3] = {"ALERT OFF", "ALERT VHF", "ALERT SEEN"};

static float auroraGeomagLat(double lat, double lon) {
  const double pl = 80.8 * M_PI / 180.0, plo = -72.7 * M_PI / 180.0;
  const double la = lat * M_PI / 180.0, lo = lon * M_PI / 180.0;
  const double sm = sin(la) * sin(pl) + cos(la) * cos(pl) * cos(lo - plo);
  return (float)(asin(sm < -1 ? -1 : sm > 1 ? 1 : sm) * 180.0 / M_PI);
}

static float auroraEdge(float kp) {                      // ovalin kenarı, jeomanyetik enlem (derece)
  const float e = 85.0f - 5.0f * kp;
  return e > 67.0f ? 67.0f : e < 35.0f ? 35.0f : e;
}

static int auroraLevelFor(float kp, float myGm) {
  if (isnan(kp)) return -1;
  const float e = auroraEdge(kp), m = fabsf(myGm);
  return m >= e ? 2 : m >= e - 10.0f ? 1 : 0;
}

static void auroraRequest() {
  if (auroraBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || wifiSetupActive) return;
  auroraTriedUnix = (uint32_t)time(nullptr);
  auroraBusy = true;
  auroraJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

static void drawAurora() {
  char buf[128];
  uiTitle("AURORA");
  const float gm = auroraGeomagLat(homeLat, homeLon), m = fabsf(gm);
  const float kp = auroraKp, edge = isnan(kp) ? NAN : auroraEdge(kp);
  const int lvl = auroraLevelFor(kp, gm);
  const bool south = homeLat < 0.0;
  lcd.drawRect(20, 52, 215, 100, greenDim);
  lcd.drawRect(245, 52, 215, 100, greenDim);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("Kp NOW (1-minute estimate)", 127, 58);
  lcd.drawString("OVAL REACHES (geomagnetic)", 352, 58);
  lcd.setTextSize(5);
  lcd.setTextColor(isnan(kp) ? greenDim : propKpColor(kp), TFT_BLACK);
  if (isnan(kp)) snprintf(buf, sizeof(buf), "--"); else snprintf(buf, sizeof(buf), "%.1f", kp);
  lcd.drawString(buf, 127, 76);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  if (isnan(edge)) snprintf(buf, sizeof(buf), "--"); else snprintf(buf, sizeof(buf), "%d", (int)lroundf(edge));
  lcd.drawString(buf, 352, 76);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(isnan(kp) ? "" : propKpWord(kp), 127, 126);
  lcd.drawString(isnan(edge) ? "" : "degrees", 352, 126);
  // Enlem şeridi: 30°..70° jeomanyetik; sarı VHF bölgesi, yeşil oval, beyaz üçgen bulunduğunuz yer
  const int bx = 40, bw = 400, by = 182, bh = 26;
  auto xOf = [&](float g) { float t = (g - 30.0f) / 40.0f; t = t < 0 ? 0 : t > 1 ? 1 : t; return bx + (int)lroundf(t * bw); };
  lcd.drawRect(bx - 1, by - 1, bw + 2, bh + 2, greenDim);
  if (!isnan(edge)) {
    lcd.fillRect(xOf(edge - 10.0f), by, xOf(edge) - xOf(edge - 10.0f), bh, uiRgb(120, 110, 0));
    lcd.fillRect(xOf(edge), by, bx + bw - xOf(edge), bh, uiRgb(0, 150, 70));
  }
  const int mx = xOf(m);
  lcd.fillTriangle(mx, by + bh + 2, mx - 7, by + bh + 14, mx + 7, by + bh + 14, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  for (int g = 30; g <= 70; g += 10) { lcd.setTextDatum(bottom_center); snprintf(buf, sizeof(buf), "%d", g); lcd.drawString(buf, xOf((float)g), by - 3); }
  lcd.setTextDatum(top_center);
  snprintf(buf, sizeof(buf), "YOU %.0f", m);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(buf, mx < 70 ? 70 : mx > 410 ? 410 : mx, by + bh + 17);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("geomagnetic latitude   green: aurora oval   yellow: VHF aurora reach", 240, by + bh + 31);
  // Sonuç
  lcd.setTextSize(2);
  if (lvl == 2)      { lcd.setTextColor(uiRgb(255, 90, 90), TFT_BLACK); lcd.drawString("AURORA MAY BE VISIBLE", 240, 272); lcd.setTextSize(1); lcd.drawString(south ? "look south from a dark place; VHF aurora likely too" : "look north from a dark place; VHF aurora likely too", 240, 294); }
  else if (lvl == 1) { lcd.setTextColor(TFT_YELLOW, TFT_BLACK); lcd.drawString("VHF AURORA POSSIBLE", 240, 272); lcd.setTextSize(1); lcd.drawString(south ? "6 m and 2 m: beam south, CW or SSB; signals sound rough and hissy" : "6 m and 2 m: beam north, CW or SSB; signals sound rough and hissy", 240, 294); }
  else if (lvl == 0) { lcd.setTextColor(greenBright, TFT_BLACK); lcd.drawString("NO AURORA AT YOUR LATITUDE", 240, 272); }
  else               { lcd.setTextColor(greenDim, TFT_BLACK); lcd.drawString(auroraBusy ? "DOWNLOADING..." : "NO DATA YET", 240, 272); }
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  const float kVhf = (75.0f - m) / 5.0f, kSee = (85.0f - m) / 5.0f;
  char a[16], b[16];
  if (kVhf > 9.0f) snprintf(a, sizeof(a), "above 9"); else snprintf(a, sizeof(a), "%.1f", kVhf < 0 ? 0.0f : kVhf);
  if (kSee > 9.0f) snprintf(b, sizeof(b), "above 9"); else snprintf(b, sizeof(b), "%.1f", kSee < 0 ? 0.0f : kSee);
  snprintf(buf, sizeof(buf), "here (geomagnetic %.1f): VHF aurora from Kp %s, visible from Kp %s", m, a, b);
  lcd.drawString(buf, 240, 314);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("oval edge: NOAA G scale (Kp 5: 60, Kp 9: 40 deg) - rough guide only", 240, 330);
  if (auroraAlert) { snprintf(buf, sizeof(buf), "ALERT: sound when %s here (quiet hours apply)", auroraAlert == 1 ? "VHF aurora becomes possible" : "the aurora may be visible"); lcd.setTextColor(TFT_YELLOW, TFT_BLACK); lcd.drawString(buf, 240, 350); }
  const uint32_t unix = (uint32_t)time(nullptr);
  uint16_t color = green;
  if (auroraBusy)                      snprintf(buf, sizeof(buf), "NOAA SWPC: downloading...");
  else if (auroraFetchedUnix == 0)     { if (auroraHttp) { snprintf(buf, sizeof(buf), "NOAA SWPC: no data (error %d)", auroraHttp); color = TFT_YELLOW; } else snprintf(buf, sizeof(buf), WiFi.status() == WL_CONNECTED ? "NOAA SWPC: waiting" : "NOAA SWPC: needs WiFi"); }
  else snprintf(buf, sizeof(buf), "NOAA SWPC Kp of %.16s UTC - %lu min ago%s", auroraTime, (unsigned long)(unix > auroraFetchedUnix ? (unix - auroraFetchedUnix) / 60 : 0), auroraHttp ? ", last try failed" : "");
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 380);
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, AURORA_ALERT_NAME[auroraAlert], auroraAlert != 0);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, "UPDATE", auroraBusy);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, "BACK", false);
}

// Ana döngüden: sayfa açıkken 10 dakikada, uyarı açıkken arka planda 15 dakikada bir yeniler; düzey yükselince çalar
static void auroraService() {
  if (auroraReady) {
    auroraReady = false;
    auroraBusy = false;
    auroraHttp = auroraPendHttp;
    if (auroraPendHttp == 0) {
      auroraKp = auroraPendKp;
      snprintf(auroraTime, sizeof(auroraTime), "%s", auroraPendTime);
      auroraFetchedUnix = (uint32_t)time(nullptr);
      const int lvl = auroraLevelFor(auroraKp, auroraGeomagLat(homeLat, homeLon));
      const uint32_t unix = auroraFetchedUnix;
      const bool cooldownExpired = (auroraRangUnix == 0 || unix - auroraRangUnix > 3UL * 3600UL);
      const bool upgraded = (lvl > auroraRangLevel);
      if (auroraAlert && lvl >= auroraAlert && auroraLevel >= 0 && lvl > auroraLevel && (cooldownExpired || upgraded)) {
        auroraRangUnix = unix;
        auroraRangLevel = lvl;
        Serial.printf("Aurora uyarisi: Kp %.1f, %s%s\n", auroraKp, lvl == 2 ? "gorulebilir" : "VHF aurora olasi", sndQuietNow() ? ", sessiz saat" : "");
        if (sndVol > 0 && !sndQuietNow() && sndBegin()) sndTone(3);
      }
      auroraLevel = lvl;
    }
    if (screen == SCR_HAM_AURORA) drawAurora();
  }
  if (auroraBusy || (screen != SCR_HAM_AURORA && screen != SCR_PROP_ALL && auroraAlert == 0)) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t gap = auroraHttp != 0 ? AURORA_RETRY_S : (screen == SCR_HAM_AURORA || screen == SCR_PROP_ALL) ? AURORA_PAGE_S : AURORA_BG_S;
  if (unix < 1700000000UL || (auroraTriedUnix != 0 && unix - auroraTriedUnix < gap)) return;
  auroraRequest();
  if (auroraBusy && screen == SCR_HAM_AURORA) drawAurora();
}

static void auroraTap(int x, int y) {
  if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) { showScreen(SCR_PROP_MENU); return; }
  if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) {
    const uint32_t unix = (uint32_t)time(nullptr);
    if (auroraTriedUnix == 0 || unix - auroraTriedUnix >= 60) { auroraRequest(); drawAurora(); }      // elle: dakikada en çok bir
    return;
  }
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) {
    auroraAlert = (uint8_t)((auroraAlert + 1) % 3);
    lcd.fillScreen(TFT_BLACK);                          // (kayıt sırasında ekran titrer)
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putUChar("aual", auroraAlert);
    prefs.end();
    drawAurora();
  }
}

// ----- VHF/UHF açılışları sayfası (PROPAGATION > OPENINGS) -----
static const char* const OPEN_ALERT_NAME[4] = {"OFF", "300", "1000", "ANY"};
static const uint16_t    OPEN_ALERT_KM[4] = {0, 300, 1000, 65000};
static uint8_t  openAlert = 1;                          // NVS "opal": açılış uyarısı (uzaklık sınırı)
static uint32_t openBaseId = 0;                         // açılıştan sonraki ilk listede görülen en yeni olay (bunlar için ötülmez)
static bool     openBaseSet = false;
struct OpenSig { char from[10], to[10]; uint32_t unix; };
static OpenSig* openSigs = nullptr;                           // son uyarılan yollar (aynı yol 7 gün içinde tekrar ötmez)
static int      openSigN = 0;

static void openAge(uint32_t t, char* out, size_t cap) {
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint32_t a = unix > t ? unix - t : 0;
  if (a < 3600) snprintf(out, cap, "%lu min ago", (unsigned long)(a / 60));
  else if (a < 48UL * 3600UL) snprintf(out, cap, "%lu h ago", (unsigned long)(a / 3600));
  else snprintf(out, cap, "%lu days ago", (unsigned long)(a / 86400));
}

// Son 3 saatte, uyarı sınırı içinde bir açılış var mı (HAM RADIO kutusu ve sayfa için)
static bool openRecentNear() {
  const uint32_t unix = (uint32_t)time(nullptr);
  const uint16_t lim = OPEN_ALERT_KM[openAlert ? openAlert : 2];
  for (int i = 0; i < openCount; i++) if (unix >= openEvts[i].unix && unix - openEvts[i].unix < OPEN_RECENT_S && openEvts[i].distKm <= lim) return true;
  return false;
}

// (sayfalar 68_acilimlar.ino dosyasında: drawHamOpen, openTap, drawOpenDetail, openDetTap)

static void openRequest() {
  // (röle listesi indirilirken bekle: liste ana döngüde okunana kadar ortak tampondadır)
  if (openBusy || rptBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || wifiSetupActive) return;
  if (openEvts == nullptr) openEvts = (OpenEvt*)ps_malloc(sizeof(OpenEvt) * OPEN_EVT_MAX);
  if (openPend == nullptr) openPend = (OpenEvt*)ps_malloc(sizeof(OpenEvt) * OPEN_EVT_MAX);
  if (openEvts == nullptr || openPend == nullptr) return;
  openGridsFor(homeLat, homeLon, openPendGrids, sizeof(openPendGrids));
  openTriedUnix = (uint32_t)time(nullptr);
  openBusy = true;
  openJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Yeni olaylar: uyarı sınırı içinde, son 3 saatte ve yolu 7 gündür uyarılmamışsa ses
static void openCheckAlert() {
  uint32_t newest = 0;
  for (int i = 0; i < openCount; i++) if (openEvts[i].id > newest) newest = openEvts[i].id;
  if (!openBaseSet) { openBaseSet = true; openBaseId = newest; return; }      // açılıştaki liste: eski haber
  const uint32_t unix = (uint32_t)time(nullptr);
  bool ring = false;
  for (int i = 0; i < openCount; i++) {
    const OpenEvt& ev = openEvts[i];
    if (ev.id <= openBaseId || unix < ev.unix || unix - ev.unix > OPEN_RECENT_S || ev.distKm > OPEN_ALERT_KM[openAlert]) continue;
    bool seen = false;
    for (int k = 0; k < openSigN; k++)
      if (!strcmp(openSigs[k].from, ev.p[0].from) && !strcmp(openSigs[k].to, ev.p[0].to) && unix - openSigs[k].unix < 7UL * 86400UL) seen = true;
    if (seen) continue;
    int slot = openSigN < 16 ? openSigN++ : 0;
    for (int k = 0; k < openSigN; k++) if (openSigs[k].unix < openSigs[slot].unix) slot = k;
    snprintf(openSigs[slot].from, sizeof(openSigs[slot].from), "%s", ev.p[0].from);
    snprintf(openSigs[slot].to, sizeof(openSigs[slot].to), "%s", ev.p[0].to);
    openSigs[slot].unix = unix;
    Serial.printf("Yayilim acilisi: %s, %s > %s %u km (evden %u km)%s\n", ev.sq, ev.p[0].from, ev.p[0].to, (unsigned)ev.p[0].km, (unsigned)ev.distKm, sndQuietNow() ? ", sessiz saat" : "");
    ring = true;
  }
  if (newest > openBaseId) openBaseId = newest;
  if (ring && openAlert && sndVol > 0 && !sndQuietNow() && sndBegin()) sndTone(3);
}

static void openRecomputeDist() {
  if (openEvts == nullptr || openCount <= 0) return;
  for (int i = 0; i < openCount; i++) {
    double la, lo;
    float km = 65000.0f;
    char g[7];
    snprintf(g, sizeof(g), "%s", openEvts[i].sq);
    openEvts[i].prov = -1;
    openEvts[i].bearing = 0;
    if (strlen(g) == 4 && gridToLatLon(g, la, lo)) {
      km = distanceKm(homeLat, homeLon, la, lo);
      openEvts[i].bearing = (uint16_t)((((int)lroundf(bearingDeg(homeLat, homeLon, la, lo))) % 360 + 360) % 360);
      float best = 150.0f;
      for (int p = 0; p < TR_PROVS; p++) {
        float pla, plo;
        rptProvLatLon(p, pla, plo);
        const float d = distanceKm(la, lo, pla, plo);
        if (d < best) { best = d; openEvts[i].prov = (int8_t)p; }
      }
    }
    openEvts[i].distKm = (uint16_t)(km > 65000.0f ? 65000.0f : km);
  }
}

// Ana döngüden: indirilen listeyi alır; sayfa açıkken ya da uyarı açıkken 30 dakikada bir yeniler
static void openService() {
  openPosTick();                                        // ayrıntı sayfası: yeni öğrenilen yer / APRS durumu (68_acilimlar.ino)
  if (openReady) {
    openReady = false;
    openBusy = false;
    openHttp = openPendHttp;
    if (openPendHttp == 0) {
      memcpy(openEvts, openPend, sizeof(OpenEvt) * (size_t)openPendCount);
      openCount = openPendCount;
      snprintf(openGrids, sizeof(openGrids), "%s", openPendGrids);
      openRecomputeDist();
      openFetchedUnix = (uint32_t)time(nullptr);
      openCheckAlert();
      openBudRebuild();                                 // APRS-IS'ten yeri istenecek istasyonlar
    }
    if (screen == SCR_HAM_OPEN) drawHamOpen();
    else if (screen == SCR_HAM_OPEN_DET) openDetRefresh();   // (seçili açılım listeden düştüyse listeye döner)
    else if (screen == SCR_HAM) showScreen(SCR_HAM);   // (kutudaki uyarı yazısı)
  }
  if (openJob && !rptReady && fetchTaskHandle != nullptr) xTaskNotifyGive(fetchTaskHandle);   // (röle listesi yüzünden ertelendiyse)
  if (openBusy || (screen != SCR_HAM_OPEN && screen != SCR_HAM_OPEN_DET && screen != SCR_PROP_ALL && openAlert == 0)) return;
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL || (openTriedUnix != 0 && unix - openTriedUnix < (openHttp != 0 ? OPEN_RETRY_S : OPEN_REFRESH_S))) return;
  openRequest();
  if (openBusy && screen == SCR_HAM_OPEN) drawHamOpen();
}

static void openSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("opal", openAlert);
  prefs.end();
}

// ----- Meydan hava raporu sayfası (RADAR MENU > AIRPORT WEATHER) -----
struct MetarInfo {
  char wind[44], vis[44], wx[64], clouds[64], temp[32], press[32], time[12];
  int  ceilFt;                  // en alçak BKN/OVC/VV tabanı (ft); -1: yok
  float visSm;                  // görüş (statute mile); -1: bilinmiyor
  int  windDirDeg;              // 0..360, -1: VRB, -2: sakin / yok
  int  windKt;                  // knot cinsinden rüzgâr hızı (-1: bilinmiyor)
  bool cavok;
};
static MetarInfo metarInfo;
static int metarRwyDeg = 360;   // seçili pist yönü (10..360 derece, 10° adımlı)

static const char* metarWxWord(const char* code) {      // iki harfli hava olayı kodları
  static const char* const T[][2] = {{"MI", "shallow"}, {"BC", "patches"}, {"PR", "partial"}, {"DR", "drifting"}, {"BL", "blowing"}, {"SH", "showers"}, {"TS", "thunderstorm"}, {"FZ", "freezing"},
    {"DZ", "drizzle"}, {"RA", "rain"}, {"SN", "snow"}, {"SG", "snow grains"}, {"IC", "ice crystals"}, {"PL", "ice pellets"}, {"GR", "hail"}, {"GS", "small hail"}, {"UP", "precipitation"},
    {"BR", "mist"}, {"FG", "fog"}, {"FU", "smoke"}, {"VA", "volcanic ash"}, {"DU", "dust"}, {"SA", "sand"}, {"HZ", "haze"}, {"PY", "spray"},
    {"PO", "dust whirls"}, {"SQ", "squalls"}, {"FC", "funnel cloud"}, {"SS", "sandstorm"}, {"DS", "duststorm"}};
  for (size_t i = 0; i < sizeof(T) / sizeof(T[0]); i++) if (code[0] == T[i][0][0] && code[1] == T[i][0][1]) return T[i][1];
  return nullptr;
}

// Hava olayı grubu mu (ör. -RA, +TSRA, VCSH, BR); öyleyse sözcüklere çevirip out'a ekler
static bool metarWx(const char* t, char* out, size_t cap) {
  const char* p = t;
  char words[48] = "";
  if (*p == '-') { snprintf(words, sizeof(words), "light "); p++; }
  else if (*p == '+') { snprintf(words, sizeof(words), "heavy "); p++; }
  bool vc = false;
  if (p[0] == 'V' && p[1] == 'C') { vc = true; p += 2; }
  if (!*p || strlen(p) % 2) return false;
  bool sh = false, ts = false;
  for (const char* q = p; *q; q += 2) {
    const char* w = metarWxWord(q);
    if (w == nullptr) return false;
    if (q[0] == 'S' && q[1] == 'H') { sh = true; continue; }        // sağanak: sonda ("rain showers")
    if (q[0] == 'T' && q[1] == 'S') { ts = true; continue; }        // oraj: başta ("thunderstorm with rain")
    size_t n = strlen(words);
    snprintf(words + n, sizeof(words) - n, "%s%s", (n && words[n - 1] != ' ') ? " " : "", w);
  }
  if (ts) {
    char tmp[48];
    const bool more = words[0] && strcmp(words, "light ") && strcmp(words, "heavy ");
    const char* lead = !strncmp(words, "light ", 6) ? "light " : !strncmp(words, "heavy ", 6) ? "heavy " : "";
    snprintf(tmp, sizeof(tmp), "%sthunderstorm%s%s", lead, more ? " with " : "", more ? words + strlen(lead) : "");
    snprintf(words, sizeof(words), "%s", tmp);
  }
  if (sh) { size_t n = strlen(words); snprintf(words + n, sizeof(words) - n, "%sshowers", (n && words[n - 1] != ' ') ? " " : ""); }
  if (vc) { size_t n = strlen(words); snprintf(words + n, sizeof(words) - n, " nearby"); }
  size_t n = strlen(out);
  snprintf(out + n, cap - n, "%s%s", n ? ", " : "", words);
  return true;
}

static bool metarVisSuffixOk(const char* s) {
  if (!s[0] || !strcmp(s, "NDV")) return true;
  static const char* const DIRS[] = {"N", "S", "E", "W", "NE", "NW", "SE", "SW"};
  for (const char* d : DIRS) if (!strcmp(s, d)) return true;
  return false;
}

// Ham METAR'ı çözer (RMK ve eğilim gruplarından önceki kısım)
static void metarDecode(const char* raw) {
  MetarInfo& m = metarInfo;
  memset(&m, 0, sizeof(m));
  m.ceilFt = -1;
  m.visSm = -1.0f;
  m.windDirDeg = -2;
  m.windKt = -1;
  char buf[200];
  snprintf(buf, sizeof(buf), "%s", raw);
  int idx = 0;
  float smWhole = 0;
  int wsCollect = 0;
  char* save = nullptr;
  for (char* t = strtok_r(buf, " ", &save); t; t = strtok_r(nullptr, " ", &save), idx++) {
    const size_t n = strlen(t);
    const float prevWhole = smWhole;
    smWhole = 0;                                        // yalnızca hemen sonraki *SM grubunda geçerli
    if (!strcmp(t, "RMK") || !strcmp(t, "NOSIG") || !strcmp(t, "BECMG") || !strcmp(t, "TEMPO")) break;
    if (idx == 0) continue;                             // meydan kodu
    if (wsCollect > 0) {                                // WS ALL RWY / WS R27L rüzgâr kesmesi devamı
      size_t k = strlen(m.wx);
      snprintf(m.wx + k, sizeof(m.wx) - k, " %s", t);
      wsCollect--;
      continue;
    }
    if (!strcmp(t, "WS")) {                             // Rüzgâr kesmesi (Wind Shear)
      size_t k = strlen(m.wx);
      snprintf(m.wx + k, sizeof(m.wx) - k, "%swind shear", k ? ", " : "");
      wsCollect = 2;
      continue;
    }
    if (n == 7 && t[6] == 'Z' && isdigit((unsigned char)t[0])) { snprintf(m.time, sizeof(m.time), "%.2s %.2s:%.2s", t, t + 2, t + 4); continue; }
    int dir = 0, spd = 0, gst = 0;
    char unit[4] = "";
    if ((n >= 7) && (sscanf(t, "%3d%2d%3s", &dir, &spd, unit) >= 2 || !strncmp(t, "VRB", 3)) && (strstr(t, "KT") || strstr(t, "MPS") || strstr(t, "KMH"))) {
      const bool vrb = !strncmp(t, "VRB", 3);
      const char* sp = t + 3;
      spd = atoi(sp);
      const char* g = strchr(sp, 'G');
      gst = g ? atoi(g + 1) : 0;
      const bool isKt = strstr(t, "KT") != nullptr;
      const bool isMps = strstr(t, "MPS") != nullptr;
      const char* u = isKt ? "kt" : isMps ? "m/s" : "km/h";
      if (!vrb) dir = (t[0] - '0') * 100 + (t[1] - '0') * 10 + (t[2] - '0');
      m.windKt = isKt ? spd : isMps ? (int)lroundf(spd * 1.94384f) : (int)lroundf(spd / 1.852f);
      if (spd == 0 && !gst) { m.windDirDeg = -2; snprintf(m.wind, sizeof(m.wind), "calm"); }
      else if (vrb)         { m.windDirDeg = -1; snprintf(m.wind, sizeof(m.wind), "variable %d %s", spd, u); }
      else                  { m.windDirDeg = dir; snprintf(m.wind, sizeof(m.wind), "%03d deg %d %s", dir, spd, u); }
      if (gst) { size_t k = strlen(m.wind); snprintf(m.wind + k, sizeof(m.wind) - k, " G%d", gst); }     // (G: hamle)
      continue;
    }
    if (n == 7 && t[3] == 'V' && isdigit((unsigned char)t[0]) && isdigit((unsigned char)t[4])) {          // 200V260
      size_t k = strlen(m.wind);
      snprintf(m.wind + k, sizeof(m.wind) - k, " (%.3s-%.3s)", t, t + 4);
      continue;
    }
    if (!strcmp(t, "CAVOK")) { m.cavok = true; m.visSm = 10.0f; snprintf(m.vis, sizeof(m.vis), "10 km or more"); snprintf(m.clouds, sizeof(m.clouds), "no cloud below 5000 ft"); continue; }
    // ICAO görüş: 9999, 9999NDV, 2000NE, 0800SW vb.
    if (n >= 4 && n <= 7 && isdigit((unsigned char)t[0]) && isdigit((unsigned char)t[1]) &&
        isdigit((unsigned char)t[2]) && isdigit((unsigned char)t[3]) && metarVisSuffixOk(t + 4) && !m.vis[0]) {
      const int v = (t[0] - '0') * 1000 + (t[1] - '0') * 100 + (t[2] - '0') * 10 + (t[3] - '0');
      if (v >= 9999) snprintf(m.vis, sizeof(m.vis), "10 km or more");
      else if (v >= 5000) snprintf(m.vis, sizeof(m.vis), "%d km", v / 1000);
      else snprintf(m.vis, sizeof(m.vis), "%d m", v);
      if (t[4] && strcmp(t + 4, "NDV") != 0) { size_t k = strlen(m.vis); snprintf(m.vis + k, sizeof(m.vis) - k, " %s", t + 4); }
      m.visSm = v / 1609.0f;
      continue;
    }
    // RVR (Pist Görüş Mesafesi): ör. R27L/0600FT, R09/1200U, R36R/P1500N
    if (n >= 7 && t[0] == 'R' && isdigit((unsigned char)t[1]) && strchr(t, '/')) {
      const char* sl = strchr(t, '/');
      if (sl && sl[1]) {
        size_t k = strlen(m.vis);
        snprintf(m.vis + k, sizeof(m.vis) - k, "%sRVR %.*s %s", k ? ", " : "", (int)(sl - (t + 1)), t + 1, sl + 1);
      }
      continue;
    }
    if (n <= 2 && isdigit((unsigned char)t[0]) && (n == 1 || isdigit((unsigned char)t[1])) && !m.vis[0]) { smWhole = (float)atoi(t); continue; }   // "1 1/2SM" -> 1
    if (n >= 3 && !strcmp(t + n - 2, "SM") && !m.vis[0]) {
      float v = 0;
      const char* q = (t[0] == 'M' || t[0] == 'P') ? t + 1 : t;
      const char* sl = strchr(q, '/');
      if (sl) {
        const int den = atoi(sl + 1);
        if (den <= 0) continue;                         // sıfıra bölmeyi önle
        v = (float)atoi(q) / (float)den;
      } else {
        if (!isdigit((unsigned char)q[0])) continue;
        v = (float)atoi(q);
      }
      v += prevWhole;
      m.visSm = v;
      snprintf(m.vis, sizeof(m.vis), "%s%.4g mi", t[0] == 'P' ? "over " : t[0] == 'M' ? "under " : "", v);
      continue;
    }
    if (!strcmp(t, "NSC") || !strcmp(t, "NCD") || !strcmp(t, "SKC") || !strcmp(t, "CLR")) { snprintf(m.clouds, sizeof(m.clouds), "no significant cloud"); continue; }
    if ((n >= 5 && (!strncmp(t, "FEW", 3) || !strncmp(t, "SCT", 3) || !strncmp(t, "BKN", 3) || !strncmp(t, "OVC", 3))) || (n >= 5 && !strncmp(t, "VV", 2))) {
      const bool vv = t[0] == 'V';
      const char* h = t + (vv ? 2 : 3);
      const int ft = (isdigit((unsigned char)h[0]) && isdigit((unsigned char)h[1]) && isdigit((unsigned char)h[2])) ? atoi(h) * 100 : -1;
      if ((vv || t[0] == 'B' || t[0] == 'O') && ft >= 0 && (m.ceilFt < 0 || ft < m.ceilFt)) m.ceilFt = ft;
      size_t k = strlen(m.clouds);
      char hs[12], cov[4] = {t[0], t[1], vv ? (char)0 : t[2], 0};
      if (ft >= 0) snprintf(hs, sizeof(hs), "%d", ft);
      else if (!strncmp(h, "///", 3)) snprintf(hs, sizeof(hs), "///");
      else snprintf(hs, sizeof(hs), "?");
      snprintf(m.clouds + k, sizeof(m.clouds) - k, "%s%s %s%s", k ? ", " : "", cov, hs, strstr(h, "CB") ? " CB" : strstr(h, "TCU") ? " TCU" : "");
      continue;
    }
    if (strchr(t, '/') && (isdigit((unsigned char)t[0]) || (t[0] == 'M' && isdigit((unsigned char)t[1]))) && n <= 7 && !m.temp[0]) {
      const char* sl = strchr(t, '/');
      const int tc = (t[0] == 'M' ? -1 : 1) * atoi(t[0] == 'M' ? t + 1 : t);
      const bool dewOk = isdigit((unsigned char)sl[1]) || (sl[1] == 'M' && isdigit((unsigned char)sl[2]));
      if (dewOk) {
        const int dc = (sl[1] == 'M' ? -1 : 1) * atoi(sl[1] == 'M' ? sl + 2 : sl + 1);
        snprintf(m.temp, sizeof(m.temp), "%d C / dew point %d C", tc, dc);
      } else {
        snprintf(m.temp, sizeof(m.temp), "%d C", tc);   // "15///" gibi eksik çiy noktasını 0 C diye yazma
      }
      continue;
    }
    if (n == 5 && t[0] == 'Q' && isdigit((unsigned char)t[1])) { const int q = atoi(t + 1); snprintf(m.press, sizeof(m.press), "QNH %d hPa (%.2f inHg)", q, q / 33.8639f); continue; }
    if (n == 5 && t[0] == 'A' && isdigit((unsigned char)t[1])) { const int a = atoi(t + 1); snprintf(m.press, sizeof(m.press), "QNH %.0f hPa (%d.%02d inHg)", a / 100.0f * 33.8639f, a / 100, a % 100); continue; }
    metarWx(t, m.wx, sizeof(m.wx));
  }
  if (m.clouds[0] && !m.cavok && m.ceilFt < 0 && !strstr(m.clouds, "no ")) { /* yalnızca FEW/SCT: tavan yok */ }
}

// VFR / MVFR / IFR / LIFR (ABD sınırları: tavan ft ve görüş mil)
static const char* metarCategory(uint16_t& color) {
  const MetarInfo& m = metarInfo;
  const int c = m.ceilFt;
  const float v = m.visSm;
  if (v < 0 && c < 0 && !m.cavok) { color = greenDim; return ""; }
  if ((c >= 0 && c < 500) || (v >= 0 && v < 1.0f))      { color = uiRgb(255, 80, 255); return "LIFR"; }
  if ((c >= 0 && c < 1000) || (v >= 0 && v < 3.0f))     { color = uiRgb(255, 60, 60); return "IFR"; }
  if ((c >= 0 && c <= 3000) || (v >= 0 && v <= 5.0f))   { color = uiRgb(80, 160, 255); return "MVFR"; }
  color = greenBright;
  return "VFR";
}

// Uzun metni sözcüklerden bölerek yazar; "breakAt" sözcüklerinden önce yeni satır. Son y'yi döner.
static int metarWrap(const char* text, int x, int y, int maxY, int cols, bool tafBreaks) {
  char line[90] = "", word[48];
  const char* p = text;
  while (*p && y <= maxY) {
    while (*p == ' ') p++;
    int k = 0;
    while (*p && *p != ' ' && k < 47) word[k++] = *p++;
    word[k] = 0;
    if (!k) break;
    const bool brk = tafBreaks && line[0] && (!strcmp(word, "BECMG") || !strcmp(word, "TEMPO") || !strncmp(word, "FM", 2) || !strncmp(word, "PROB", 4));
    if (brk || (int)(strlen(line) + 1 + strlen(word)) > cols) {
      lcd.drawString(line, x, y);
      y += 12;
      snprintf(line, sizeof(line), "%s%s", (tafBreaks && brk) ? "  " : "", word);
    } else {
      size_t n = strlen(line);
      snprintf(line + n, sizeof(line) - n, "%s%s", n ? " " : "", word);
    }
  }
  if (line[0] && y <= maxY) { lcd.drawString(line, x, y); y += 12; }
  return y;
}

static void metarRow(int y, const char* label, const char* value) {
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(label, 16, y + 4);
  lcd.setTextSize(strlen(value) > 28 ? 1 : 2);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString(value[0] ? value : "-", 112, strlen(value) > 28 ? y + 4 : y);
}

// Pist yan rüzgâr / baş-kuyruk rüzgâr bileşeni şeridi
const int RWY_Y = 224, RWY_H = 26, RWY_M_X = 16, RWY_P_X = 152, RWY_BW = 34;
static void drawMetarRwyBar() {
  char buf[48];
  lcd.fillRect(14, RWY_Y - 1, 452, RWY_H + 2, TFT_BLACK);
  uiButton(RWY_M_X, RWY_Y, RWY_BW, RWY_H, "-", false);
  uiButton(RWY_P_X, RWY_Y, RWY_BW, RWY_H, "+", false);
  lcd.setTextDatum(middle_center);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "RWY %02d", metarRwyDeg / 10);
  lcd.drawString(buf, (RWY_M_X + RWY_BW + RWY_P_X) / 2, RWY_Y + RWY_H / 2);

  lcd.setTextDatum(middle_left);
  lcd.setTextSize(2);
  if (metarInfo.windDirDeg == -2 && metarInfo.windKt == 0) {
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString("CALM (0 kt)", 198, RWY_Y + RWY_H / 2);
  } else if (metarInfo.windDirDeg == -1 && metarInfo.windKt >= 0) {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "VRB %dkt (max XW)", metarInfo.windKt);
    lcd.drawString(buf, 198, RWY_Y + RWY_H / 2);
  } else if (metarInfo.windDirDeg >= 0 && metarInfo.windKt >= 0) {
    const float diff = (float)(metarInfo.windDirDeg - metarRwyDeg) * DEG_TO_RAD;
    const int hw = (int)lroundf((float)metarInfo.windKt * cosf(diff));
    const int xw = (int)lroundf((float)metarInfo.windKt * sinf(diff));
    const int axw = abs(xw);
    lcd.setTextColor(hw < 0 ? uiRgb(255, 110, 90) : (axw >= 15 ? (uint16_t)TFT_YELLOW : greenBright), TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s %2dkt  XW %2dkt%s",
             hw >= 0 ? "HW" : "TW", abs(hw), axw, xw > 0 ? " R" : xw < 0 ? " L" : "");
    lcd.drawString(buf, 198, RWY_Y + RWY_H / 2);
  } else {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("no wind data", 198, RWY_Y + RWY_H / 2);
  }
}

static void drawMetar() {
  char buf[128], age[24];
  uiTitle("AIRPORT WEATHER");
  lcd.setTextSize(1);
  if (!metarIcao[0]) {
    uiCenterText("TAP STATION AND ENTER", 190, greenBright);
    uiCenterText("THE ICAO CODE (e.g. LTAC)", 220, greenBright);
  } else if (!metarRaw[0] || strcmp(metarFetchedIcao, metarIcao) != 0) {
    if (metarBusy) uiCenterText("DOWNLOADING...", 200, greenBright);
    else if (metarFetchedUnix && !strcmp(metarFetchedIcao, metarIcao)) { snprintf(buf, sizeof(buf), "NO REPORT FOR %s", metarIcao); uiCenterText(buf, 200, TFT_YELLOW); }
    else if (metarHttp != 0) { snprintf(buf, sizeof(buf), "DOWNLOAD FAILED (%d)", metarHttp); uiCenterText(buf, 200, TFT_YELLOW); }
    else uiCenterText(WiFi.status() == WL_CONNECTED ? "WAITING" : "NEEDS WIFI", 200, greenBright);
  } else {
    uint16_t cc;
    const char* cat = metarCategory(cc);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(3);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(metarIcao, 16, 46);
    lcd.setTextSize(2);
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s UTC", metarInfo.time[0] ? metarInfo.time + 3 : "--:--");
    lcd.drawString(buf, 104, 52);
    lcd.setTextDatum(top_right);
    lcd.setTextSize(3);
    lcd.setTextColor(cc, TFT_BLACK);
    lcd.drawString(cat, 464, 46);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    metarWrap(metarRaw, 16, 74, 86, 76, false);
    metarRow(98,  "WIND", metarInfo.wind);
    metarRow(118, "VISIBILITY", metarInfo.vis);
    metarRow(138, "WEATHER", metarInfo.wx[0] ? metarInfo.wx : "nothing reported");
    metarRow(158, "CLOUDS", metarInfo.clouds);
    metarRow(178, "TEMPERATURE", metarInfo.temp);
    metarRow(198, "PRESSURE", metarInfo.press);
    drawMetarRwyBar();
    lcd.drawFastHLine(12, 255, 456, greenDim);
    lcd.setTextDatum(top_left);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("FORECAST (TAF)", 16, 260);
    lcd.setTextColor(green, TFT_BLACK);
    if (tafRaw[0]) metarWrap(tafRaw, 16, 273, 370, 76, true);
    else lcd.drawString("no TAF for this airport", 16, 273);
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (metarFetchedUnix) {
    openAge(metarFetchedUnix, age, sizeof(age));
    snprintf(buf, sizeof(buf), "NOAA AWC - checked %s%s - not for flight planning", age, metarHttp != 0 ? " (last try failed)" : "");
  } else snprintf(buf, sizeof(buf), "NOAA Aviation Weather Center (aviationweather.gov) - not for flight planning");
  lcd.drawString(buf, 240, 386);
  uiButton(SP3_BACK_X, SATB_Y, SP3_W, SATB_H, "BACK", false);
  uiButton(SP3_DOP_X, SATB_Y, SP3_W, SATB_H, "STATION", false);
  uiButton(SP3_ALARM_X, SATB_Y, SP3_W, SATB_H, "UPDATE", metarBusy);
}

static void metarRequest() {
  if (!metarIcao[0] || metarBusy || rptBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || wifiSetupActive) return;
  snprintf(metarPendIcao, (sizeof(char) * (5)), "%s", metarIcao);
  snprintf(metarTriedIcao, sizeof(metarTriedIcao), "%s", metarIcao);
  metarTriedUnix = (uint32_t)time(nullptr);
  metarBusy = true;
  metarJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Ana döngüden: indirilen raporu alır; sayfa açıkken 10 dakikada bir (hata durumunda 120 sn bekleme ile) yeniler
static void metarService() {
  if (metarReady) {
    metarReady = false;
    metarBusy = false;
    metarHttp = metarPendHttp;
    snprintf(metarTriedIcao, sizeof(metarTriedIcao), "%s", metarPendIcao);
    metarTriedUnix = (uint32_t)time(nullptr);
    if (metarPendHttp == 0) {
      snprintf(metarRaw, (sizeof(char) * (200)), "%s", metarPendRaw);
      snprintf(tafRaw, (sizeof(char) * (700)), "%s", tafPendRaw);
      snprintf(metarFetchedIcao, sizeof(metarFetchedIcao), "%s", metarPendIcao);
      metarFetchedUnix = metarTriedUnix;
      metarDecode(metarRaw);
    }
    if (screen == SCR_METAR) drawMetar();
  }
  if (screen != SCR_METAR || metarBusy || !metarIcao[0]) return;
  if (metarJob && !rptReady && fetchTaskHandle != nullptr) xTaskNotifyGive(fetchTaskHandle);
  const uint32_t unix = (uint32_t)time(nullptr);
  const bool sameTried = !strcmp(metarTriedIcao, metarIcao);
  const bool fresh = sameTried && metarTriedUnix != 0 && unix >= metarTriedUnix &&
                     (unix - metarTriedUnix) < (metarHttp != 0 ? 120UL : METAR_REFRESH_S);
  if (unix < 1700000000UL || fresh) return;
  metarRequest();
  if (metarBusy) drawMetar();
}

static void metarTap(int x, int y) {
  if (inRect(x, y, SP3_BACK_X, SATB_Y, SP3_W, SATB_H)) showScreen(SCR_METAR_LIST);
  else if (inRect(x, y, SP3_DOP_X, SATB_Y, SP3_W, SATB_H)) openKeyboard(KB_METAR, "ICAO CODE", "airport, e.g. LTAC, LTFM, EGLL", metarIcao, 4, 0);
  else if (inRect(x, y, SP3_ALARM_X, SATB_Y, SP3_W, SATB_H)) {
    const uint32_t unix = (uint32_t)time(nullptr);
    if (metarTriedUnix == 0 || unix - metarTriedUnix >= METAR_MANUAL_S || strcmp(metarTriedIcao, metarIcao) != 0) { metarRequest(); drawMetar(); }
  } else if (metarRaw[0] && !strcmp(metarFetchedIcao, metarIcao) && y >= RWY_Y - 4 && y < RWY_Y + RWY_H + 4) {
    if (inRect(x, y, RWY_M_X - 4, RWY_Y - 4, RWY_BW + 12, RWY_H + 8)) {
      metarRwyDeg = (metarRwyDeg <= 10) ? 360 : (metarRwyDeg - 10);
      drawMetarRwyBar();
    } else if (inRect(x, y, RWY_P_X - 4, RWY_Y - 4, RWY_BW + 12, RWY_H + 8)) {
      metarRwyDeg = (metarRwyDeg >= 360) ? 10 : (metarRwyDeg + 10);
      drawMetarRwyBar();
    }
  }
}

static bool metarKbFromList = false;                    // klavye listedeki CODE'dan açıldı (CANCEL listeye döner)
static void metarKeyboardDone(bool ok) {
  if (!ok && metarKbFromList) { metarKbFromList = false; showScreen(SCR_METAR_LIST); return; }
  metarKbFromList = false;
  if (ok) {
    char c[5] = "";
    int k = 0;
    for (const char* p = kbText; *p && k < 4; p++) if (*p != ' ') c[k++] = (char)toupper((unsigned char)*p);
    c[k] = 0;
    bool valid = k == 4;
    for (int i = 0; i < k; i++) if (!isalnum((unsigned char)c[i])) valid = false;
    if (!valid) { kbShowError("4 LETTERS, e.g. LTAC"); return; }
    if (strcmp(c, metarIcao) != 0) {
      snprintf(metarIcao, sizeof(metarIcao), "%s", c);
      lcd.fillScreen(TFT_BLACK);                        // (kayıt sırasında ekran titrer)
      Preferences prefs;
      prefs.begin("airradar", false);
      prefs.putString("metar", metarIcao);
      prefs.end();
      metarTriedUnix = 0;
      metarTriedIcao[0] = 0;
    }
  }
  showScreen(SCR_METAR);
}

// ----- AIRPORT WEATHER: çevredeki meydanlar listesi (dokununca ayrıntı; CODE ile elle) -----
const int APT_ROWS = 10, APT_Y0 = 50, APT_DY = 32;
static int  aptPage = 0;
static char aptCat[APT_MAX][5];                         // her meydanın uçuş kategorisi
static uint16_t aptCatColor[APT_MAX];
static char aptTemp[APT_MAX][6], aptWind[APT_MAX][12];

// Listedeki her raporun kısa özeti (ayrıntı sayfasının metarInfo'su sonra geri yüklenir)
static void aptSummaries() {
  for (int i = 0; i < aptCount; i++) {
    aptCat[i][0] = aptTemp[i][0] = aptWind[i][0] = 0;
    aptCatColor[i] = greenDim;
    if (!apts[i].raw[0]) continue;
    metarDecode(apts[i].raw);
    uint16_t c;
    snprintf(aptCat[i], sizeof(aptCat[i]), "%s", metarCategory(c));
    aptCatColor[i] = c;
    if (metarInfo.temp[0]) { const int t = atoi(metarInfo.temp); snprintf(aptTemp[i], sizeof(aptTemp[i]), "%dC", t); }
    const char* w = apts[i].raw;                        // rüzgâr: ham gruptan kısa (240/08, VRB/02, calm)
    char buf[200];
    snprintf(buf, sizeof(buf), "%s", w);
    char* save = nullptr;
    for (char* t = strtok_r(buf, " ", &save); t; t = strtok_r(nullptr, " ", &save)) {
      if (!strcmp(t, "RMK") || !strcmp(t, "NOSIG") || !strcmp(t, "BECMG") || !strcmp(t, "TEMPO")) break;
      const size_t n = strlen(t);
      if (n >= 7 && (strstr(t, "KT") || strstr(t, "MPS") || strstr(t, "KMH")) && (isdigit((unsigned char)t[0]) || !strncmp(t, "VRB", 3))) {
        const int spd = atoi(t + 3);
        const char* g = strchr(t + 3, 'G');
        if (spd == 0 && !g) snprintf(aptWind[i], sizeof(aptWind[i]), "calm");
        else if (g) snprintf(aptWind[i], sizeof(aptWind[i]), "%.3s/%02dG%02d", t, spd, atoi(g + 1));
        else snprintf(aptWind[i], sizeof(aptWind[i]), "%.3s/%02d", t, spd);
        break;
      }
    }
  }
  if (metarRaw[0]) metarDecode(metarRaw); else memset(&metarInfo, 0, sizeof(metarInfo));
}

static void drawMetarList() {
  char buf[96], age[24];
  uiTitle("AIRPORT WEATHER");
  const int pages = aptCount > APT_ROWS ? 2 : 1;
  if (aptPage >= pages) aptPage = 0;
  if (aptCount == 0) {
    if (aptBusy) uiCenterText("FINDING AIRPORTS...", 200, greenBright);
    else if (aptHttp != 0) { snprintf(buf, sizeof(buf), "DOWNLOAD FAILED (%d)", aptHttp); uiCenterText(buf, 200, TFT_YELLOW); }
    else if (aptStnUnix) uiCenterText("NO AIRPORT WITHIN 400 KM", 200, TFT_YELLOW);
    else uiCenterText(WiFi.status() == WL_CONNECTED ? "WAITING" : "NEEDS WIFI", 200, greenBright);
    uiCenterText("CODE: enter an ICAO code by hand", 240, greenDim);
  }
  for (int r = 0; r < APT_ROWS; r++) {
    const int i = aptPage * APT_ROWS + r;
    if (i >= aptCount) break;
    const AptRow& a = apts[i];
    const int y = APT_Y0 + r * APT_DY;
    lcd.drawRect(12, y, 456, APT_DY - 4, greenDim);
    lcd.setTextDatum(middle_left);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(a.icao, 18, y + 14);
    lcd.setTextSize(1);
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.21s", a.name);
    lcd.drawString(buf, 72, y + 9);
    lcd.setTextColor(greenDim, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%u km", (unsigned)a.km);
    lcd.drawString(buf, 72, y + 20);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString(aptWind[i][0] ? aptWind[i] : "", 214, y + 14);
    lcd.drawString(aptTemp[i][0] ? aptTemp[i] : "", 350, y + 14);
    lcd.setTextDatum(middle_right);
    lcd.setTextColor(aptCatColor[i], TFT_BLACK);
    lcd.drawString(a.raw[0] ? aptCat[i] : "--", 462, y + 14);
  }
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  if (aptHttp != 0 && aptCount > 0) {
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "METAR download failed (%d) - tries again in 2 minutes", aptHttp);
  } else if (aptMetarUnix) {
    openAge(aptMetarUnix, age, sizeof(age));
    snprintf(buf, sizeof(buf), "within 400 km - METAR checked %s%s - tap an airport for details", age, aptHttp != 0 ? " (failed)" : "");
  } else snprintf(buf, sizeof(buf), "airports within 400 km of your location - aviationweather.gov");
  lcd.drawString(buf, 240, 374);
  if (pages > 1) { snprintf(buf, sizeof(buf), "page %d / %d", aptPage + 1, pages); lcd.drawString(buf, 240, 388); }
  uiButton(MB_NEW_X, SATB_Y, MB_NEW_W, SATB_H, "BACK", false);
  uiButton(MB_REP_X, SATB_Y, MB_REP_W, SATB_H, "CODE", false);
  if (pages > 1) uiButton(MB_SHOW_X, SATB_Y, MB_SHOW_W, SATB_H, "PAGE", false);
  uiButton(MB_BACK_X, SATB_Y, MB_BACK_W, SATB_H, "UPDATE", aptBusy);
}

static void aptRequest(bool stations) {
  if (aptBusy || rptBusy || fetchTaskHandle == nullptr || WiFi.status() != WL_CONNECTED || wifiSetupActive) return;
  if (apts == nullptr) apts = (AptRow*)ps_malloc(sizeof(AptRow) * APT_MAX);
  if (aptPend == nullptr) aptPend = (AptRow*)ps_malloc(sizeof(AptRow) * APT_MAX);
  if (apts == nullptr || aptPend == nullptr) return;
  aptWantStations = stations;
  if (!stations) { memcpy(aptPend, apts, sizeof(AptRow) * (size_t)aptCount); aptPendCount = aptCount; }
  aptTriedUnix = (uint32_t)time(nullptr);
  aptBusy = true;
  aptJob = true;
  xTaskNotifyGive(fetchTaskHandle);
}

// Ana döngüden: liste sayfası açıkken istasyonlar günde bir (ya da konum değişince), METAR'lar 10 dakikada bir
static void aptService() {
  if (aptReady) {
    aptReady = false;
    aptBusy = false;
    aptHttp = aptPendHttp != 0 ? aptPendHttp : aptPendMetarHttp;      // (METAR hatası: liste kalır, 2 dakika sonra yeniden)
    if (aptPendHttp == 0) {
      memcpy(apts, aptPend, sizeof(AptRow) * (size_t)aptPendCount);
      aptCount = aptPendCount;
      const uint32_t unix = (uint32_t)time(nullptr);
      if (aptWantStations) { aptStnUnix = unix; aptLat = homeLat; aptLon = homeLon; }
      if (aptPendMetarHttp == 0) aptMetarUnix = unix;
      aptSummaries();
    }
    if (screen == SCR_METAR_LIST) drawMetarList();
  }
  if (screen != SCR_METAR_LIST || aptBusy) return;
  if (aptJob && !rptReady && fetchTaskHandle != nullptr) xTaskNotifyGive(fetchTaskHandle);
  const uint32_t unix = (uint32_t)time(nullptr);
  if (unix < 1700000000UL) return;
  const bool moved = aptStnUnix != 0 && distanceKm(aptLat, aptLon, homeLat, homeLon) > 20.0f;
  const bool stations = aptStnUnix == 0 || moved || unix - aptStnUnix > 86400UL;
  const uint32_t wait = aptHttp != 0 ? 120UL : METAR_REFRESH_S;
  if (!stations && aptTriedUnix != 0 && unix - aptTriedUnix < wait) return;
  if (stations && aptTriedUnix != 0 && unix - aptTriedUnix < 120UL) return;
  aptRequest(stations);
  if (aptBusy) drawMetarList();
}

static void metarListTap(int x, int y) {
  if (inRect(x, y, MB_NEW_X, SATB_Y, MB_NEW_W, SATB_H)) { showScreen(SCR_MENU); return; }
  if (inRect(x, y, MB_REP_X, SATB_Y, MB_REP_W, SATB_H)) { metarKbFromList = true; openKeyboard(KB_METAR, "ICAO CODE", "airport, e.g. LTAC, LTFM, EGLL", "", 4, 0); return; }
  if (inRect(x, y, MB_SHOW_X, SATB_Y, MB_SHOW_W, SATB_H)) { if (aptCount > APT_ROWS) { aptPage ^= 1; showScreen(SCR_METAR_LIST); } return; }
  if (inRect(x, y, MB_BACK_X, SATB_Y, MB_BACK_W, SATB_H)) {
    const uint32_t unix = (uint32_t)time(nullptr);
    if (aptTriedUnix == 0 || unix - aptTriedUnix >= METAR_MANUAL_S) { aptRequest(aptCount == 0); drawMetarList(); }
    return;
  }
  for (int r = 0; r < APT_ROWS; r++) {
    const int i = aptPage * APT_ROWS + r;
    if (i >= aptCount || !inRect(x, y, 12, APT_Y0 + r * APT_DY, 456, APT_DY - 4)) continue;
    if (strcmp(metarIcao, apts[i].icao) != 0) {        // seçilen meydan: ayrıntı sayfası (seçim saklanmaz, flaşa yazılmaz)
      snprintf(metarIcao, sizeof(metarIcao), "%s", apts[i].icao);
      metarTriedUnix = 0;
    }
    showScreen(SCR_METAR);
    return;
  }
}

// ----- MESH: paket çözme, düğümler, mesajlar -----
const int MESH_NODES = 80, MESH_MSGS = 40, MESH_SEEN_N = 96;
struct MeshNode {
  uint32_t id, lastUnix, packets;
  char     longName[26], shortName[6], gateway[12];
  float    lat, lon, voltage, tempC, snr;
  int32_t  altM;
  int16_t  battery;             // battery: -1 bilinmiyor
  bool     hasPos, hasTemp, hasSnr;
};
// id: paket numarası; state: bizim gönderdiğimiz doğrudan mesajın durumu (0 yok, 1 onay bekliyor, 2 alıcı onayladı, 3 hata)
struct MeshMsg { uint32_t from, to, unixTime; char text[124]; char chan[14]; uint8_t state; uint32_t id; };
enum { MESH_ACK_NONE = 0, MESH_ACK_WAIT, MESH_ACK_OK, MESH_ACK_FAIL };
const uint32_t MESH_ACK_WAIT_S = 120;                   // bu kadar saniyede onay gelmezse "NO ACK" yazılır
static bool meshPubWantAck = false;                     // sıradaki yayın alındı onayı istesin (doğrudan mesajlar)
struct MeshPkt { uint32_t from, to, unixTime; uint8_t port; bool enc, hasSnr; float snr; };      // paket günlüğü satırı
const int MESH_PKTS = 60;
static MeshPkt*  meshPkts = nullptr;                    // eskiden yeniye; saklanmaz
static int       meshPktCount = 0, meshFeedPage = 0;
// Mesajlar ve düğümler FFat'taki /mesh.dat dosyasında saklanır (NVS bölümü bunun için küçük). Flash'a yazmak
// ekranı titrettiğinden kayıt, ekran zaten yeniden çizilirken (sayfa değişiminde) yapılır.
static uint32_t  meshStoreDirtyMs = 0, meshStoreSavedMs = 0, meshNodeDirtyMs = 0, meshAllocFailMs = 0;
static MeshNode* meshNodes = nullptr;
static MeshMsg*  meshMsgs = nullptr;                    // eskiden yeniye
static uint32_t  meshMsgSentMs[MESH_MSGS] = {0};        // unixTime == 0 iken MESH_ACK_WAIT zaman aşımı için
static int       meshNodeCount = 0, meshMsgCount = 0;
static uint32_t  meshPackets = 0, meshEncrypted = 0, meshLastRxMs = 0, meshNextTryMs = 0, meshLastPingMs = 0;
static int       meshRefused = 0;                       // sunucunun ret kodu (0: yok)
static bool      meshDirty = false;
static uint32_t* meshSeenFrom = nullptr;      // aynı paket birden çok geçitten gelir: tekrarlar ayıklanır
static uint32_t* meshSeenId = nullptr;   // 5.52: PSRAM (memInit)
static int       meshSeenPos = 0;
static int       meshPage = 0, meshNodePage = 0, meshSelNode = 0, meshSelMsg = 0;
static uint32_t  meshMyId = 0;                           // bu cihazın ağdaki düğüm numarası (başlangıçta türetilir)
// Meshtastic cihaz yazılımı (NodeInfoModule) is_licensed değeri kendisininkinden farklı olan düğüm
// bilgisini yok sayar. Bu yüzden ağdaki düğümlerin kullandığı değer sayılır ve aynısı gönderilir.
static uint16_t  meshLicYes = 0, meshLicNo = 0;
static bool      meshInfoLicensed = false;                // son gönderdiğimiz düğüm bilgisindeki değer
static uint32_t  meshAckTo[4] = {0}, meshAckId[4] = {0};  // bize yazılan, onay bekleyen paketler
static uint32_t  meshInfoReqTo = 0, meshInfoReqId = 0;    // adımızı soran düğüm
static uint32_t  meshPosReqTo = 0, meshPosReqId = 0;      // konumumuzu soran düğüm
static bool      meshNodeFromMap = false;                // düğüm sayfasına haritadan gelindi (BACK oraya döner)
static uint16_t  meshOrder[MESH_NODES];                 // düğümler, en son duyulandan başlayarak

static uint32_t meshNodeId();
static void meshStoreLoad();

static bool meshNodesDirty = false;
static void meshMarkNodesDirty() {                      // düğüm/konum/telemetri güncellemelerini uyku/mesaj kaydına bırak (ekranı atlatma)
  meshNodesDirty = true;
}

static bool meshAlloc() {
  if (meshNodes != nullptr) return true;
  const uint32_t now = millis();
  if (meshAllocFailMs != 0 && (uint32_t)(now - meshAllocFailMs) < 10000UL) return false;
  meshNodes = (MeshNode*)ps_malloc(sizeof(MeshNode) * MESH_NODES);
  meshMsgs  = (MeshMsg*)ps_malloc(sizeof(MeshMsg) * MESH_MSGS);
  meshPkts  = (MeshPkt*)ps_malloc(sizeof(MeshPkt) * MESH_PKTS);
  if (!meshNodes || !meshMsgs || !meshPkts) {
    if (meshNodes) { free(meshNodes); meshNodes = nullptr; }
    if (meshMsgs)  { free(meshMsgs);  meshMsgs  = nullptr; }
    if (meshPkts)  { free(meshPkts);  meshPkts  = nullptr; }
    meshAllocFailMs = now ? now : 1;
    return false;
  }
  meshAllocFailMs = 0;
  meshNodeId();
  meshStoreLoad();
  return true;
}

// Protobuf alanı okur. Tel türü 0: sayı (val), 1 / 5: sabit 8 / 4 bayt (val), 2: bayt dizisi (data, len)
static bool pbNext(const uint8_t*& p, const uint8_t* end, PbField& f) {
  if (p >= end) return false;
  uint64_t key = 0;
  int shift = 0;
  bool keyDone = false;
  while (p < end) {
    const uint8_t c = *p++;
    if (shift < 64) key |= (uint64_t)(c & 127) << shift;
    shift += 7;
    if (c < 128) { keyDone = true; break; }
    if (shift >= 70) return false;                      // en çok 10 bayt varint
  }
  if (!keyDone || (key >> 3) == 0) return false;
  f.num = (uint32_t)(key >> 3);
  f.wire = (uint8_t)(key & 7);
  f.val = 0;
  f.data = nullptr;
  f.len = 0;
  if (f.wire == 0) {
    shift = 0;
    for (;;) {
      if (p >= end) return false;
      const uint8_t c = *p++;
      if (shift < 64) f.val |= (uint64_t)(c & 127) << shift;
      shift += 7;
      if (c < 128) break;
      if (shift >= 70) return false;                    // en çok 10 bayt varint
    }
  } else if (f.wire == 1 || f.wire == 5) {
    const int n = f.wire == 1 ? 8 : 4;
    if (end - p < n) return false;
    for (int i = 0; i < n; i++) f.val |= (uint64_t)p[i] << (8 * i);
    p += n;
  } else if (f.wire == 2) {
    uint64_t l = 0;
    shift = 0;
    for (;;) {
      if (p >= end) return false;
      const uint8_t c = *p++;
      l |= (uint64_t)(c & 127) << shift;
      shift += 7;
      if (c < 128) break;
      if (shift >= 35) return false;
    }
    if ((uint64_t)(end - p) < l) return false;
    f.data = p;
    f.len = (size_t)l;
    p += l;
  } else {
    return false;                                       // (kullanılmayan eski tel türleri)
  }
  return true;
}

static float pbFloat(uint64_t v) { const uint32_t u = (uint32_t)v; float f; memcpy(&f, &u, 4); return f; }

// UTF-8 -> ekranın gösterebildiği ASCII. Türkçe harfleri rptFold çevirir; emojiler (ekran yazı tipinde
// yoktur, eskiden her baytı '?' olarak görünüyordu) kısa bir karşılıkla ya da '*' ile gösterilir.
static void meshCopyText(char* dst, size_t n, const uint8_t* src, size_t len) {
  char tmp[256];
  size_t o = 0, i = 0;
  while (i < len && o < sizeof(tmp) - 9) {
    const uint8_t c = src[i];
    if (c < 0x80) { tmp[o++] = c < 32 ? ' ' : (char)c; i++; continue; }
    const int extra = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
    if (extra < 0 || i + extra >= len) { i++; continue; }                // bozuk bayt: atla
    uint32_t cp = c & (0x3F >> extra);
    for (int k = 1; k <= extra; k++) cp = (cp << 6) | (src[i + k] & 0x3F);
    if (cp < 0x2000) { for (int k = 0; k <= extra; k++) tmp[o++] = (char)src[i + k]; i += extra + 1; continue; }
    i += extra + 1;
    if (cp == 0xFE0F || cp == 0x200D || cp == 0x200B || (cp >= 0x1F3FB && cp <= 0x1F3FF)) continue;   // görünmeyen ekler
    const char* t = cp == 0x1F44D ? "(+1)" : cp == 0x1F44E ? "(-1)" : cp == 0x1F44B ? "(wave)" : cp == 0x1F64F ? "(thx)" : cp == 0x1F44C || cp == 0x2705 || cp == 0x2714 ? "(ok)" :
                    cp == 0x2764 || cp == 0x1F499 || cp == 0x1F49A ? "<3" : cp == 0x1F4E1 ? "(ant)" : cp == 0x1F4FB ? "(radio)" : cp == 0x2018 || cp == 0x2019 ? "'" : cp == 0x201C || cp == 0x201D ? "\"" :
                    cp == 0x2013 || cp == 0x2014 ? "-" : cp == 0x2026 ? "..." : cp == 0x1F602 || cp == 0x1F923 ? ":D" : cp == 0x1F622 || cp == 0x1F62D || cp == 0x1F641 || cp == 0x2639 ? ":(" :
                    (cp >= 0x1F600 && cp <= 0x1F64F) || cp == 0x263A ? ":)" : "*";
    while (*t) tmp[o++] = *t++;
  }
  tmp[o] = 0;
  rptFold(dst, n, tmp);
}

static int meshNodeIndex(uint32_t id, bool create) {
  for (int i = 0; i < meshNodeCount; i++) if (meshNodes[i].id == id) return i;
  if (!create) return -1;
  int i = meshNodeCount;
  if (i == MESH_NODES) {                                // dolu: en uzun süredir duyulmayanın yerine
    i = 0;
    for (int k = 1; k < MESH_NODES; k++) if (meshNodes[k].lastUnix < meshNodes[i].lastUnix) i = k;
    if (meshSelNode == i) meshSelNode = -1;             // görüntülenen düğüm yuvası boşaltıldı
  } else {
    meshNodeCount++;
  }
  MeshNode& nd = meshNodes[i];
  memset(&nd, 0, sizeof(nd));
  nd.id = id;
  nd.battery = -1;
  meshMarkNodesDirty();
  return i;
}

struct MeshStoreHead { uint32_t magic; uint16_t version, msgSize, nodeSize, msgCount, nodeCount, reserved; };
const uint32_t MESH_STORE_MAGIC = 0x3148534DUL;         // "MSH1"
const uint32_t MESH_STORE_MIN_GAP_MS = 60000UL, MESH_STORE_IDLE_MS = 600000UL;

// Dosya bölümü daha önce bağlanmadıysa fsMount() üzerinden güvenle bağlar (boş flaşta biçimlendirir)
static bool meshFsReady() {
  FsLockGuard guard;
  if (!guard.locked) return false;
  if (!fsTried) {
    fsTried = true;
    fsReady = fsMount();
  }
  return fsReady;
}

static void meshStoreLoad() {
  meshNodeId();                                         // yüklenen mesajlarda "ME" eşleşmesi için meshMyId hazır olsun
  meshMsgCount = meshNodeCount = 0;
  memset(meshMsgSentMs, 0, sizeof(meshMsgSentMs));
  if (!meshFsReady()) return;
  FsLockGuard guard;
  if (!guard.locked) return;
  File f = FFat.open("/mesh.dat", "r");
  if (!f) return;
  MeshStoreHead h;
  bool ok = false;
  if (f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && h.magic == MESH_STORE_MAGIC &&
      (h.version == 1 || h.version == 2) && h.msgSize == sizeof(MeshMsg) && h.nodeSize == sizeof(MeshNode) &&
      h.msgCount <= MESH_MSGS && h.nodeCount <= MESH_NODES) {
    const size_t mb = sizeof(MeshMsg) * h.msgCount;
    const size_t nb = sizeof(MeshNode) * h.nodeCount;
    if ((mb == 0 || f.read((uint8_t*)meshMsgs, mb) == mb) &&
        (nb == 0 || f.read((uint8_t*)meshNodes, nb) == nb)) {
      if (h.version == 1) {
        ok = true;                                      // eski v1 biçimi (CRC yok)
      } else {
        uint32_t storedCrc = 0;
        if (f.read((uint8_t*)&storedCrc, sizeof(storedCrc)) == sizeof(storedCrc)) {
          uint32_t crc = hamCrc32Init();
          crc = hamCrc32Step(crc, &h, sizeof(h));
          crc = hamCrc32Step(crc, meshMsgs, mb);
          crc = hamCrc32Step(crc, meshNodes, nb);
          ok = (hamCrc32Final(crc) == storedCrc);
        }
      }
    }
  }
  f.close();
  if (!ok) { Serial.println("Mesh kaydi: dosya okunamadi ya da eski surum, yok sayildi"); return; }
  meshMsgCount = h.msgCount;
  meshNodeCount = h.nodeCount;
  const uint32_t bootMs = millis() ? millis() : 1;
  for (int i = 0; i < meshMsgCount; i++) {
    meshMsgs[i].text[sizeof(meshMsgs[i].text) - 1] = 0;
    meshMsgs[i].chan[sizeof(meshMsgs[i].chan) - 1] = 0;
    if (meshMsgs[i].state == MESH_ACK_WAIT && meshMsgs[i].unixTime == 0) meshMsgSentMs[i] = bootMs;
  }
  for (int i = 0; i < meshNodeCount; i++) { MeshNode& nd = meshNodes[i]; nd.longName[sizeof(nd.longName) - 1] = nd.shortName[sizeof(nd.shortName) - 1] = nd.gateway[sizeof(nd.gateway) - 1] = 0; }
  Serial.printf("Mesh kaydi: %d mesaj, %d dugum yuklendi\n", meshMsgCount, meshNodeCount);
}

static bool meshStoreSave() {
  meshStoreDirty = false;                               // başarısızsa da yeniden denemek için yeni mesaj beklenir
  meshStoreDirtyMs = 0;
  meshStoreSavedMs = millis() ? millis() : 1;
  meshNodeDirtyMs  = meshStoreSavedMs;
  if (meshNodes == nullptr || !meshFsReady()) return false;
  MeshStoreHead h = {MESH_STORE_MAGIC, 2, (uint16_t)sizeof(MeshMsg), (uint16_t)sizeof(MeshNode), (uint16_t)meshMsgCount, (uint16_t)meshNodeCount, 0};
  const size_t mb = sizeof(MeshMsg) * (size_t)meshMsgCount;
  const size_t nb = sizeof(MeshNode) * (size_t)meshNodeCount;
  uint32_t crc = hamCrc32Init();
  crc = hamCrc32Step(crc, &h, sizeof(h));
  crc = hamCrc32Step(crc, meshMsgs, mb);
  crc = hamCrc32Step(crc, meshNodes, nb);
  const uint32_t finalCrc = hamCrc32Final(crc);
  const bool ok = fsAtomicWriteChunked(FFat, "/mesh.dat", [&](auto& f) -> bool {
    if (!storage_atomic_detail::writeAllExact(f, &h, sizeof(h))) return false;
    if (mb > 0 && !storage_atomic_detail::writeAllExact(f, meshMsgs, mb)) return false;
    if (nb > 0 && !storage_atomic_detail::writeAllExact(f, meshNodes, nb)) return false;
    return storage_atomic_detail::writeAllExact(f, &finalCrc, sizeof(finalCrc));
  });
  Serial.printf("Mesh kaydi: %d mesaj, %d dugum %s\n", meshMsgCount, meshNodeCount, ok ? "saklandi" : "SAKLANAMADI");
  return ok;
}

// showScreen'den: sayfa değişirken, son kayıttan en az bir dakika geçtiyse sakla
static bool meshStoreDue() {
  return meshStoreDirty && meshNodes != nullptr && (meshStoreSavedMs == 0 || millis() - meshStoreSavedMs >= MESH_STORE_MIN_GAP_MS);
}

// Ana döngüden: on dakikadır saklanamayan yeni mesaj varsa ekranı yeniden çizerek sakla
static void meshStoreService(uint32_t now) {
  static uint32_t lastCheckMs = 0;
  if (now - lastCheckMs < 2000) return;
  lastCheckMs = now;
  if (screen == SCR_SLEEP) {
    if (meshNodesDirty && (meshStoreSavedMs == 0 || now - meshStoreSavedMs >= 60000UL)) {
      meshStoreDirty = true;
      meshNodesDirty = false;
    }
    if (meshStoreDue()) meshStoreSave();                // ekran kapalı: titreme görünmez, hemen sakla
    return;
  }
  if (!meshStoreDirty) { meshStoreDirtyMs = 0; return; }
  if (meshStoreDirtyMs == 0) { meshStoreDirtyMs = now ? now : 1; return; }
  if (now - meshStoreDirtyMs < MESH_STORE_IDLE_MS || screen == SCR_KEYBOARD || wifiSetupActive) return;
  meshStoreSavedMs = 0;                                 // aralık koşulunu atla
  showScreen(screen);
}

static const char* meshPortName(uint8_t port, bool enc) {
  if (enc) return "ENCRYPTED";
  switch (port) {
    case 1: return "TEXT";        case 3: return "POSITION";   case 4: return "NODE INFO";  case 5: return "ROUTING/ACK";
    case 6: return "ADMIN";       case 7: return "TEXT (COMPR)"; case 8: return "WAYPOINT"; case 10: return "SENSOR";
    case 11: return "ALERT";      case 32: return "REPLY";     case 34: return "PAX COUNT";  case 65: return "STORE+FWD";
    case 66: return "RANGE TEST"; case 67: return "TELEMETRY"; case 70: return "TRACEROUTE"; case 71: return "NEIGHBORS";
    case 73: return "MAP REPORT"; default: return nullptr;
  }
}

static void meshNodeLabel(uint32_t id, char* buf, size_t n) {           // kısa ad, yoksa numaranın son dört hanesi
  const int i = meshNodeIndex(id, false);
  if (id == 0xFFFFFFFFUL)                       snprintf(buf, n, "ALL");
  else if (meshMyId != 0 && id == meshMyId)     snprintf(buf, n, "ME");
  else if (i >= 0 && meshNodes[i].shortName[0]) snprintf(buf, n, "%s", meshNodes[i].shortName);
  else                                          snprintf(buf, n, "%04lx", (unsigned long)(id & 0xFFFF));
}

// Çözülen Data protobuf'u gerçekten geçerli bir Meshtastic Data yükü mü? (yanlış PSK çöpünü ele)
static bool meshValidateDataPb(const uint8_t* buf, size_t len) {
  if (buf == nullptr || len == 0) return false;
  const uint8_t* p = buf;
  const uint8_t* end = buf + len;
  PbField f;
  uint32_t port = 0;
  bool hasPort = false;
  while (p < end) {
    if (!pbNext(p, end, f)) return false;
    if (f.num == 1 && f.wire == 0) { port = (uint32_t)f.val; hasPort = true; }
    else if (f.num > 15) return false;                  // Meshtastic Data alanları 1..9 aralığındadır
  }
  return p == end && hasPort && port >= 1 && port <= 512;
}

// Bir MQTT yayınının yükü: ServiceEnvelope { 1: MeshPacket, 2: kanal adı, 3: geçit }
static void meshEnvelope(const uint8_t* data, size_t len) {
  PbField f, g, d;
  const uint8_t* p = data;
  const uint8_t* pkt = nullptr;
  size_t pktLen = 0;
  char chan[14] = "", gateway[12] = "";
  while (pbNext(p, data + len, f)) {
    if (f.num == 1 && f.wire == 2)      { pkt = f.data; pktLen = f.len; }
    else if (f.num == 2 && f.wire == 2) meshCopyText(chan, sizeof(chan), f.data, f.len);
    else if (f.num == 3 && f.wire == 2) meshCopyText(gateway, sizeof(gateway), f.data, f.len);
  }
  if (pkt == nullptr) return;
  uint32_t from = 0, to = 0xFFFFFFFFUL, id = 0;
  const uint8_t* dec = nullptr;
  size_t decLen = 0;
  const uint8_t* encData = nullptr;
  size_t encLen = 0;
  bool encrypted = false, hasSnr = false, wantAck = false, wantResp = false;
  uint32_t reqId = 0;
  float snr = 0;
  p = pkt;
  while (pbNext(p, pkt + pktLen, g)) {                  // MeshPacket
    if (g.num == 1)                      from = (uint32_t)g.val;
    else if (g.num == 2)                 to = (uint32_t)g.val;
    else if (g.num == 4 && g.wire == 2)  { dec = g.data; decLen = g.len; }
    else if (g.num == 5 && g.wire == 2)  { encrypted = true; encData = g.data; encLen = g.len; }
    else if (g.num == 6)                 id = (uint32_t)g.val;
    else if (g.num == 8 && g.wire == 5)  { snr = pbFloat(g.val); hasSnr = true; }
    else if (g.num == 10)                wantAck = g.val != 0;
  }
  if (from == 0) return;
  for (int i = 0; i < MESH_SEEN_N; i++) if (meshSeenFrom[i] == from && meshSeenId[i] == id && id != 0) return;      // başka geçitten gelen kopya
  meshSeenFrom[meshSeenPos] = from;
  meshSeenId[meshSeenPos] = id;
  meshSeenPos = (meshSeenPos + 1) % MESH_SEEN_N;
  meshPackets++;
  const time_t now = time(nullptr);
  if (meshPktCount == MESH_PKTS) { memmove(&meshPkts[0], &meshPkts[1], sizeof(MeshPkt) * (MESH_PKTS - 1)); meshPktCount--; }
  MeshPkt& pk = meshPkts[meshPktCount++];
  pk.from = from; pk.to = to; pk.unixTime = now > 1700000000 ? (uint32_t)now : 0; pk.port = 0; pk.enc = encrypted; pk.hasSnr = hasSnr; pk.snr = snr;
  MeshNode& nd = meshNodes[meshNodeIndex(from, true)];
  nd.lastUnix = now > 1700000000 ? (uint32_t)now : nd.lastUnix + 1;
  nd.packets++;
  if (hasSnr) { nd.snr = snr; nd.hasSnr = true; }
  if (gateway[0]) snprintf(nd.gateway, sizeof(nd.gateway), "%s", gateway);
  meshDirty = true;

  // Şifreli paket (alan 5): yapılandırılan PSK ile (boşsa varsayılan AQ== anahtarıyla) AES-CTR çöz
  uint8_t decBuf[256];
  if (dec == nullptr && encData != nullptr && encLen > 0 && encLen <= sizeof(decBuf)) {
    uint8_t key[32];
    size_t keyLen = meshPsk[0] ? meshExpandPsk(meshPsk, key) : 0;
    if (keyLen == 0) {
      memcpy(key, MESH_DEFAULT_PSK, sizeof(MESH_DEFAULT_PSK));
      keyLen = sizeof(MESH_DEFAULT_PSK);
    }
    if (meshCryptCtr(key, keyLen, id, from, encData, decBuf, encLen) && meshValidateDataPb(decBuf, encLen)) {
      dec = decBuf;
      decLen = encLen;
      encrypted = false;
      pk.enc = false;
    }
    mesh_crypto_detail::secureZero(key, sizeof(key));
  }
  if (encrypted || dec == nullptr) { if (encrypted) meshEncrypted++; return; }       // şifreli: anahtar uymadı

  uint32_t port = 0;
  const uint8_t* pay = nullptr;
  size_t payLen = 0;
  p = dec;
  while (pbNext(p, dec + decLen, d)) {                  // Data { 1: port, 2: yük }
    if (d.num == 1)                     port = (uint32_t)d.val;
    else if (d.num == 2 && d.wire == 2) { pay = d.data; payLen = d.len; }
    else if (d.num == 3)                { if (d.val) wantResp = true; }
    else if (d.num == 6)                reqId = (uint32_t)d.val;
    else if (d.num == 9)                { if (d.val & 2) wantResp = true; }
  }
  pk.port = port > 255 ? 255 : (uint8_t)port;
  if (meshMyId != 0 && to == meshMyId && from != meshMyId) {       // doğrudan bize gelen paket: gerçek bir düğüm gibi yanıtla
    if (wantAck && id != 0) for (int i = 0; i < 4; i++) if (meshAckTo[i] == 0) { meshAckTo[i] = from; meshAckId[i] = id; break; }
    if (wantResp && port == 4) { meshInfoReqTo = from; meshInfoReqId = id; }
    if (wantResp && port == 3) { meshPosReqTo = from; meshPosReqId = id; }
  }
  if (pay == nullptr) return;
  PbField u, m;
  p = pay;
  if (port == 1) {                                      // metin mesajı
    if (meshMsgCount == MESH_MSGS) {
      memmove(&meshMsgs[0], &meshMsgs[1], sizeof(MeshMsg) * (MESH_MSGS - 1));
      memmove(&meshMsgSentMs[0], &meshMsgSentMs[1], sizeof(uint32_t) * (MESH_MSGS - 1));
      meshMsgCount--;
      if (meshSelMsg > 0) meshSelMsg--;
      else if (meshSelMsg == 0) meshSelMsg = -1;
    }
    const int idx = meshMsgCount++;
    MeshMsg& mm = meshMsgs[idx];
    memset(&mm, 0, sizeof(mm));
    mm.from = from;
    mm.to = to;
    mm.unixTime = now > 1700000000 ? (uint32_t)now : 0;
    meshCopyText(mm.text, sizeof(mm.text), pay, payLen);
    snprintf(mm.chan, sizeof(mm.chan), "%s", chan);
    mm.id = id;
    mm.state = (from == meshMyId && to != 0xFFFFFFFFUL && wantAck) ? MESH_ACK_WAIT : MESH_ACK_NONE;
    meshMsgSentMs[idx] = (mm.state == MESH_ACK_WAIT) ? (millis() ? millis() : 1) : 0;
    if (from != meshMyId && (to == 0xFFFFFFFFUL || to == meshMyId) && meshUnread < 999) meshUnread++;
    meshStoreDirty = true;
  } else if (port == 3) {                               // konum { 1: enlem x1e7, 2: boylam x1e7, 3: yükseklik }
    int32_t la = 0, lo = 0, alt = 0;
    while (pbNext(p, pay + payLen, u)) {
      if (u.num == 1)      la = (int32_t)(uint32_t)u.val;
      else if (u.num == 2) lo = (int32_t)(uint32_t)u.val;
      else if (u.num == 3) alt = (int32_t)u.val;
    }
    const float latF = la * 1e-7f, lonF = lo * 1e-7f;
    if ((la != 0 || lo != 0) && latF >= -90.0f && latF <= 90.0f && lonF >= -180.0f && lonF <= 180.0f) {
      if (alt < -10000) alt = -10000;
      else if (alt > 100000) alt = 100000;
      nd.lat = latF;
      nd.lon = lonF;
      nd.altM = alt;
      nd.hasPos = true;
      meshMarkNodesDirty();
    }
  } else if (port == 4) {                               // düğüm bilgisi { 2: uzun ad, 3: kısa ad, 6: lisanslı kip }
    bool licensed = false;
    while (pbNext(p, pay + payLen, u)) {
      if (u.num == 2 && u.wire == 2)      meshCopyText(nd.longName, sizeof(nd.longName), u.data, u.len);
      else if (u.num == 3 && u.wire == 2) meshCopyText(nd.shortName, sizeof(nd.shortName), u.data, u.len);
      else if (u.num == 6)                { licensed = u.val != 0; }
    }
    meshMarkNodesDirty();
    if (from != meshMyId) {
      if (licensed) meshLicYes++; else meshLicNo++;
      if (meshLicYes + meshLicNo > 200) { meshLicYes /= 2; meshLicNo /= 2; }
    }
  } else if (port == 5) {                               // yönlendirme: Routing { 3: hata kodu (0: yok) } - doğrudan mesajımızın onayı
    if (to == meshMyId && meshMyId != 0 && reqId != 0) {
      bool isAck = false;
      uint32_t err = 0;
      while (pbNext(p, pay + payLen, u)) if (u.num == 3) { isAck = true; err = (uint32_t)u.val; }
      // Yalnızca mesajın alıcısından gelen onay "ulaştı" sayılır; başkasından gelen hata bildirimi de gösterilir
      for (int i = meshMsgCount - 1; isAck && i >= 0; i--) {
        MeshMsg& s = meshMsgs[i];
        if (s.from != meshMyId || s.id != reqId || s.state != MESH_ACK_WAIT) continue;
        if (err == 0 && from != s.to) break;
        s.state = err == 0 ? MESH_ACK_OK : MESH_ACK_FAIL;
        meshStoreDirty = true;
        Serial.printf("Mesh onay: %08lx mesaji %s (kod %lu)\n", (unsigned long)reqId, err == 0 ? "aliciya ulasti" : "iletilemedi", (unsigned long)err);
        break;
      }
    }
  } else if (port == 67) {                              // ölçümler { 2: cihaz { 1: pil %, 2: volt }, 3: çevre { 1: sıcaklık } }
    while (pbNext(p, pay + payLen, u)) {
      if (u.wire != 2 || (u.num != 2 && u.num != 3)) continue;
      const uint8_t* q = u.data;
      while (pbNext(q, u.data + u.len, m)) {
        if (u.num == 2 && m.num == 1)                     nd.battery = (int16_t)m.val;
        else if (u.num == 2 && m.num == 2 && m.wire == 5) nd.voltage = pbFloat(m.val);
        else if (u.num == 3 && m.num == 1 && m.wire == 5) { nd.tempC = pbFloat(m.val); nd.hasTemp = true; }
      }
    }
    meshMarkNodesDirty();
  }
}

static void meshSendSubscribe() {
  uint8_t b[64];
  char topic[40];
  size_t n = 0;
  snprintf(topic, sizeof(topic), "%.23s/2/e/#", meshRoot);
  b[n++] = 0x82;
  b[n++] = (uint8_t)(2 + 2 + strlen(topic) + 1);
  b[n++] = 0;
  b[n++] = 1;                                           // paket numarası
  meshPutStr(b, n, topic);
  b[n++] = 0;                                           // QoS 0
  Client* mc = meshNet();
  if (mc != nullptr) mc->write(b, n);
}

// Tamamlanan bir MQTT paketini işler (buf: sabit başlıkla birlikte; meshClientMux tutulu çağrılır)
static void meshHandlePacket(const uint8_t* buf, size_t hdr, size_t total) {
  const uint8_t type = buf[0] >> 4;
  if (type == 2 && total >= 4) {                        // CONNACK
    const int rc = buf[3];
    if (rc == 0) {
      meshRefused = 0;
      meshSendSubscribe();
      meshState = MESH_ONLINE;
      Serial.println("Mesh MQTT: giris kabul edildi, abone olundu");
    } else {
      meshRefused = rc;                                 // 4 / 5: kullanıcı adı ya da şifre
      meshStopLocked();
      meshState = MESH_OFF;
      meshNextTryMs = millis() + 300000UL;
      Serial.printf("Mesh MQTT: giris reddedildi (kod %d)\n", rc);
    }
    meshDirty = true;
  } else if (type == 3 && total >= hdr + 2) {           // PUBLISH
    const uint8_t qos = (buf[0] >> 1) & 0x03;
    const size_t tl = ((size_t)buf[hdr] << 8) | buf[hdr + 1];
    size_t off = hdr + 2 + tl;
    if (qos > 0) {                                      // QoS 1/2: 2 baytlık paket kimliği
      if (off + 2 > total) return;
      const uint8_t pidHi = buf[off], pidLo = buf[off + 1];
      off += 2;
      if (qos == 1) {                                   // MQTT 3.1.1: QoS 1 PUBLISH için PUBACK gönder
        const uint8_t puback[4] = {0x40, 0x02, pidHi, pidLo};
        Client* mc = meshNet();
        if (mc != nullptr) mc->write(puback, 4);
      }
    }
    if (off <= total) {
      static int shown = 0;                             // tanılama: ilk birkaç yayının konusu ve ilk baytları
      if (shown < 6) {
        shown++;
        Serial.printf("Mesh yayin: %.*s (%u bayt):", (int)(tl < 60 ? tl : 60), (const char*)buf + hdr + 2, (unsigned)(total - off));
        for (size_t i = off; i < total && i < off + 40; i++) Serial.printf(" %02x", buf[i]);
        Serial.println();
      }
      const uint32_t before = meshPackets;
      meshEnvelope(buf + off, total - off);
      if (shown <= 6 && meshPackets == before) Serial.println("Mesh yayin: ayni paket baska gecitten de geldi (atlandi) ya da cozulemedi");
    }
  }
}

static void meshDrop(uint32_t now, uint32_t retryMs) {
  MeshClientLock guard(200);
  if (guard.locked) meshStopLocked();
  meshState = MESH_OFF;
  meshNextTryMs = now + retryMs;
  meshDirty = true;
}

static void meshRequestReconnect() {
  if (!meshBusy) {
    MeshClientLock guard(50);
    if (guard.locked) meshStopLocked();
    meshState = MESH_OFF;
    meshReconnectWanted = false;
  } else {
    meshReconnectWanted = true;                         // Core 0 bağlanmayı bitirir bitirmez soketi kapatır
  }
  meshRefused = 0;
  meshNextTryMs = millis();
  meshDirty = true;
}

// Ana döngüden: bağlantıyı kurar, gelen baytları paketlere ayırır
static uint8_t* mt17_buf = nullptr;   // 5.52: aşağıdaki işlevin buf[1100] tamponu, PSRAM'de
static void meshService(uint32_t now) {
  uint8_t* const buf = mt17_buf;   // 5.52: PSRAM (memInit)
  static size_t  len = 0, skip = 0;
  if (!meshActive()) {                                  // kapalı (mod dışı ve arka plan seçili değil): bağlantıyı bırak
    if (meshState != MESH_OFF) {
      if (!meshBusy) {
        MeshClientLock guard(50);
        if (guard.locked) meshStopLocked();
      } else {
        meshReconnectWanted = true;
      }
      meshState = MESH_OFF;
    }
    len = skip = 0;
    return;
  }
  meshNodeId();                                         // yeniden başlatma sonrası meshMyId asla 0 kalmasın
  if (!meshAlloc()) return;
  if (meshState == MESH_OFF) {
    len = skip = 0;
    // TA Mesh sunucusu üyelik ister: hesap yoksa yalnızca kullanıcının kendi seçtiği (varsayılan dışı) sunucuya anonim bağlanılır
    const bool account = meshUser[0] || (meshHost[0] && strcmp(meshHost, MESH_DEFAULT_HOST) != 0);
    if (!meshBusy && meshHost[0] && account && fetchTaskHandle != nullptr && WiFi.status() == WL_CONNECTED && (int32_t)(now - meshNextTryMs) >= 0) {
      meshNextTryMs = now + 20000;
      meshLastRxMs = now;
      meshLastPingMs = now;
      meshReconnectWanted = false;
      meshBusy = true;
      meshJob = true;
      xTaskNotifyGive(fetchTaskHandle);
    }
    return;
  }
  if (meshBusy) return;                                 // Core 0 bağlanıyorken sokete dokunma
  MeshClientLock guard(20);
  if (!guard.locked) return;
  Client* mc = meshNet();
  if (mc == nullptr || !mc->connected() || now - meshLastRxMs > 100000UL) { meshDrop(now, 15000); return; }
  if (meshState == MESH_ONLINE && now - meshLastPingMs > 30000UL) {     // canlı tutma
    const uint8_t ping[2] = {0xC0, 0x00};
    mc->write(ping, 2);
    meshLastPingMs = now;
  }
  int budget = 4000;                                    // bir turda en çok bu kadar bayt
  while (budget-- > 0 && mc->available() > 0) {
    const int c = mc->read();
    if (c < 0) break;
    meshLastRxMs = now;
    if (skip > 0) { skip--; continue; }                 // tampona sığmayan paketin kalanı
    buf[len++] = (uint8_t)c;
    if (len < 2) continue;
    size_t rem = 0, hdr = 1;                            // kalan uzunluk: 1-4 baytlık değişken sayı
    bool complete = false;
    for (int shift = 0; hdr < len && hdr <= 4; shift += 7) {
      const uint8_t d = buf[hdr++];
      rem |= (size_t)(d & 127) << shift;
      if (d < 128) { complete = true; break; }
    }
    if (!complete) { if (hdr > 4) { meshDrop(now, 15000); return; } continue; }
    const size_t total = hdr + rem;
    if (total > (sizeof(uint8_t) * (1100))) { skip = total - len; len = 0; continue; }
    if (len < total) continue;
    meshHandlePacket(buf, hdr, total);
    len = 0;
    if (meshState == MESH_OFF) return;
  }
}

// ----- MESH: mesaj gönderme -----
// Cihaz ağda sanal bir düğüm gibi davranır: numarası WiFi adresinden türetilir, adı çağrı
// işaretidir. Mesaj MQTT'ye yayınlanır; LoRa'ya çıkması, "downlink" açık bir geçit düğümünün onu
// radyoya aktarmasına bağlıdır. Yalnızca kullanıcı yazınca gönderilir; her mesajdan önce (saatte
// en çok bir kez) düğümün adını bildiren kısa bir paket yollanır.
static uint32_t meshLastInfoMs = 0;
static uint32_t meshReplyTo = 0xFFFFFFFFUL;             // yazılmakta olan mesajın alıcısı (hepsi: 0xFFFFFFFF)
static uint32_t meshSent = 0;

static void pbVarint(uint8_t* b, size_t& n, uint64_t v) { do { uint8_t c = v & 127; v >>= 7; if (v) c |= 128; b[n++] = c; } while (v); }
static void pbTagVarint(uint8_t* b, size_t& n, int field, uint64_t v) { pbVarint(b, n, (uint64_t)field << 3); pbVarint(b, n, v); }
static void pbTagFixed32(uint8_t* b, size_t& n, int field, uint32_t v) { pbVarint(b, n, ((uint64_t)field << 3) | 5); memcpy(b + n, &v, 4); n += 4; }
static void pbTagBytes(uint8_t* b, size_t& n, int field, const uint8_t* d, size_t len) { pbVarint(b, n, ((uint64_t)field << 3) | 2); pbVarint(b, n, len); memcpy(b + n, d, len); n += len; }

static uint32_t meshNodeId() {                          // WiFi adresinin son dört baytı (Meshtastic'in yaptığı gibi)
  if (meshMyId == 0) {
    uint8_t mac[6] = {0};
    WiFi.macAddress(mac);
    meshMyId = ((uint32_t)mac[2] << 24) | ((uint32_t)mac[3] << 16) | ((uint32_t)mac[4] << 8) | mac[5];
    if (meshMyId == 0 || meshMyId == 0xFFFFFFFFUL) meshMyId = 0xE5B00001UL;
  }
  return meshMyId;
}

// Bir Data yükünü (port + içerik) MeshPacket ve ServiceEnvelope içine koyup yayınlar.
// meshPsk geçerli bir anahtar üretiyorsa (ve toMap değilse) Data yükü AES-128/256-CTR ile
// şifrelenip MeshPacket alan 5 (encrypted) olarak gönderilir; aksi halde alan 4 (decoded).
static bool meshPublishEx(uint32_t to, int port, const uint8_t* payload, size_t payLen, uint32_t requestId, bool toMap, uint32_t* outPktId) {
  if (meshState != MESH_ONLINE || payLen > 200) return false;
  uint8_t data[240], encBuf[240], pkt[300], env[360], head[5];
  char gw[12], topic[64];
  size_t dn = 0, pn = 0, en = 0, hn = 0;
  const uint32_t me = meshNodeId();
  const uint32_t pktId = (uint32_t)esp_random() | 1UL;
  if (outPktId != nullptr) *outPktId = pktId;
  snprintf(gw, sizeof(gw), "!%08lx", (unsigned long)me);
  pbTagVarint(data, dn, 1, (uint64_t)port);
  pbTagBytes(data, dn, 2, payload, payLen);
  if (requestId != 0) pbTagFixed32(data, dn, 6, requestId);
  pbTagVarint(data, dn, 9, 1);                          // bitfield: MQTT'ye aktarılabilir
  pbTagFixed32(pkt, pn, 1, me);
  pbTagFixed32(pkt, pn, 2, to);
  uint8_t key[32];
  const size_t keyLen = (!toMap && meshPsk[0]) ? meshExpandPsk(meshPsk, key) : 0;
  if (keyLen > 0 && meshCryptCtr(key, keyLen, pktId, me, data, encBuf, dn)) {
    pbTagBytes(pkt, pn, 5, encBuf, dn);                 // alan 5: encrypted (AES-128/256-CTR)
  } else {
    pbTagBytes(pkt, pn, 4, data, dn);                   // alan 4: decoded (şifresiz)
  }
  mesh_crypto_detail::secureZero(key, sizeof(key));
  pbTagFixed32(pkt, pn, 6, pktId);
  pbTagVarint(pkt, pn, 9, 3);                           // atlama sınırı (ağın ayarı: 3)
  if (meshPubWantAck) pbTagVarint(pkt, pn, 10, 1);      // want_ack: alıcı ROUTING onayı gönderir
  meshPubWantAck = false;
  pbTagVarint(pkt, pn, 15, 3);                          // başlangıçtaki atlama sınırı
  pbTagBytes(env, en, 1, pkt, pn);
  pbTagBytes(env, en, 2, (const uint8_t*)meshChan, strlen(meshChan));
  pbTagBytes(env, en, 3, (const uint8_t*)gw, strlen(gw));
  if (toMap) snprintf(topic, sizeof(topic), "%.23s/2/map/", meshRoot);
  else       snprintf(topic, sizeof(topic), "%.23s/2/e/%.13s/%s", meshRoot, meshChan, gw);
  const size_t tl = strlen(topic);
  head[hn++] = 0x30;                                    // PUBLISH, QoS 0
  pbVarint(head, hn, 2 + tl + en);
  const uint8_t tlen[2] = {(uint8_t)(tl >> 8), (uint8_t)(tl & 255)};
  MeshClientLock guard(200);
  if (!guard.locked) return false;
  Client* mc = meshNet();
  if (mc == nullptr || meshState != MESH_ONLINE) return false;
  mc->write(head, hn);
  mc->write(tlen, 2);
  mc->write((const uint8_t*)topic, tl);
  mc->write(env, en);
  return true;
}

static __attribute__((unused)) bool meshPublish(uint32_t to, int port, const uint8_t* payload, size_t payLen) {
  return meshPublishEx(to, port, payload, payLen, 0, false, nullptr);
}

// Ağın lisanslı kipte olup olmadığına karar: en az 10 düğüm bilgisi ve 2'ye 1 çoğunluk gerekir; arada kalan
// (karışık) ağlarda son değer korunur ki ad ikide bir yeniden duyurulmasın.
static bool meshNetLicensed() {
  if (meshLicYes + meshLicNo < 10) return meshInfoLicensed;
  if (meshLicYes >= 2 * meshLicNo) return true;
  if (meshLicNo >= 2 * meshLicYes) return false;
  return meshInfoLicensed;
}

static void meshMyNames(char* longName, size_t ln, char* shortName, size_t sn) {
  if (cfgCall[0]) snprintf(longName, ln, "%.9s EVB", cfgCall); else snprintf(longName, ln, "EVB %04lx", (unsigned long)(meshNodeId() & 0xFFFF));
  const size_t cl = strlen(cfgCall);
  if (cl >= 4) snprintf(shortName, sn, "%.4s", cfgCall + (cl > 4 && strchr(cfgCall, '-') == nullptr ? cl - 4 : 0)); else snprintf(shortName, sn, "EVB");
}

// User { 1: "!numara", 2: uzun ad, 3: kısa ad, 5: donanım (255: özel), 6: lisanslı kip (ağdakiyle aynı) }
static void meshSendNodeInfoTo(uint32_t to, uint32_t requestId) {
  uint8_t u[96];
  char idText[12], longName[24], shortName[6];
  size_t n = 0;
  snprintf(idText, sizeof(idText), "!%08lx", (unsigned long)meshNodeId());
  meshMyNames(longName, sizeof(longName), shortName, sizeof(shortName));
  const bool lic = meshNetLicensed();
  pbTagBytes(u, n, 1, (const uint8_t*)idText, strlen(idText));
  pbTagBytes(u, n, 2, (const uint8_t*)longName, strlen(longName));
  pbTagBytes(u, n, 3, (const uint8_t*)shortName, strlen(shortName));
  pbTagVarint(u, n, 5, 255);
  if (lic) pbTagVarint(u, n, 6, 1);
  if (meshPublishEx(to, 4, u, n, requestId, false)) {
    meshInfoLicensed = lic;
    if (to == 0xFFFFFFFFUL) meshLastInfoMs = millis() ? millis() : 1;
    Serial.printf("Mesh dugum bilgisi: %s, lisansli kip %s (agda evet %u / hayir %u)\n", to == 0xFFFFFFFFUL ? "yayin" : "yanit", lic ? "acik" : "kapali", (unsigned)meshLicYes, (unsigned)meshLicNo);
  }
}

static void meshSendNodeInfo() { meshSendNodeInfoTo(0xFFFFFFFFUL, 0); }

static uint32_t meshLastPosMs = 0;                      // son konum gönderimi (0: bu bağlantıda henüz yok)

static void meshSavePosMode() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("mpos", meshPosMode);
  prefs.end();
  meshLastPosMs = 0;                                    // yeni ayar: bir sonraki turda gönder (ya da gönderme)
}

// Konumu yayınlar: Position { 1: enlem x1e7, 2: boylam x1e7, 4: zaman, 5: kaynak (1: elle), 23: duyarlık }.
// Yaklaşık modda Meshtastic'in yaptığı gibi koordinatın yalnızca üst 13 biti gönderilir (~3 km'lik
// karenin ortası); gerçek konum paketin içinde yer almaz.
static bool meshSendPositionTo(uint32_t to, uint32_t requestId) {
  if (meshPosMode == 0 || meshState != MESH_ONLINE) return false;
  uint8_t b[48];
  size_t n = 0;
  int32_t la = (int32_t)lround(homeLat * 1e7), lo = (int32_t)lround(homeLon * 1e7);
  const int bits = meshPosMode == 1 ? 13 : 32;
  if (bits < 32) {
    const uint32_t mask = 0xFFFFFFFFUL << (32 - bits), half = 1UL << (31 - bits);
    la = (int32_t)(((uint32_t)la & mask) + half);
    lo = (int32_t)(((uint32_t)lo & mask) + half);
  }
  const time_t t = time(nullptr);
  pbTagFixed32(b, n, 1, (uint32_t)la);
  pbTagFixed32(b, n, 2, (uint32_t)lo);
  if (t > 1700000000) pbTagFixed32(b, n, 4, (uint32_t)t);
  pbTagVarint(b, n, 5, 1);
  pbTagVarint(b, n, 23, (uint64_t)bits);
  if (meshLastInfoMs == 0 || millis() - meshLastInfoMs > 3600000UL) meshSendNodeInfo();       // adımız da bilinsin
  const bool ok = meshPublishEx(to, 3, b, n, requestId, false);
  Serial.printf("Mesh konum: %s (%s)\n", ok ? "yayinlandi" : "GONDERILEMEDI", bits < 32 ? "yaklasik" : "tam");
  if (ok && to == 0xFFFFFFFFUL) {
    // Harita raporu: MapReport { 1: uzun ad, 2: kısa ad, 4: donanım, 5: yazılım, 9/10: konum, 12: duyarlık, 14: konum paylaşımına izin }.
    // Cihaz yazılımı haritada yalnızca 12-15 bit duyarlığa izin verir; tam kipte de 15 bit (~700 m) gönderilir.
    uint8_t m[96];
    char longName[24], shortName[6];
    size_t k = 0;
    const int mb = meshPosMode == 1 ? 13 : 15;
    const uint32_t mmask = 0xFFFFFFFFUL << (32 - mb), mhalf = 1UL << (31 - mb);
    const int32_t mla = (int32_t)(((uint32_t)lround(homeLat * 1e7) & mmask) + mhalf), mlo = (int32_t)(((uint32_t)lround(homeLon * 1e7) & mmask) + mhalf);
    meshMyNames(longName, sizeof(longName), shortName, sizeof(shortName));
    pbTagBytes(m, k, 1, (const uint8_t*)longName, strlen(longName));
    pbTagBytes(m, k, 2, (const uint8_t*)shortName, strlen(shortName));
    pbTagVarint(m, k, 4, 255);
    pbTagBytes(m, k, 5, (const uint8_t*)"HamDeck-ESP32 " FW_VERSION, strlen("HamDeck-ESP32 " FW_VERSION));
    pbTagFixed32(m, k, 9, (uint32_t)mla);
    pbTagFixed32(m, k, 10, (uint32_t)mlo);
    pbTagVarint(m, k, 12, (uint64_t)mb);
    pbTagVarint(m, k, 14, 1);
    meshPublishEx(0xFFFFFFFFUL, 73, m, k, 0, true);
  }
  return ok;
}

static bool meshSendPosition() { return meshSendPositionTo(0xFFFFFFFFUL, 0); }

// Bize doğrudan yazan düğümlere gerçek bir cihazın verdiği yanıtlar: alındı onayı (ROUTING, hata yok),
// ad sorusuna düğüm bilgisi, konum sorusuna (paylaşım açıksa) konum.
static void meshReplyService(uint32_t now) {
  static uint32_t lastInfoReplyMs = 0, lastFlipMs = 0;
  if (meshState != MESH_ONLINE) { memset(meshAckTo, 0, sizeof(meshAckTo)); meshInfoReqTo = 0; meshPosReqTo = 0; return; }
  for (int i = 0; i < 4; i++) if (meshAckTo[i] != 0) {
    const uint8_t ack[2] = {0x18, 0x00};                  // Routing { 3: error_reason = NONE }
    meshPublishEx(meshAckTo[i], 5, ack, 2, meshAckId[i], false);
    meshAckTo[i] = 0;
  }
  if (meshInfoReqTo != 0 && (lastInfoReplyMs == 0 || now - lastInfoReplyMs >= 5000UL)) {
    meshSendNodeInfoTo(meshInfoReqTo, meshInfoReqId);
    meshInfoReqTo = 0;
    lastInfoReplyMs = now ? now : 1;
  }
  if (meshPosReqTo != 0) { if (meshPosMode != 0) meshSendPositionTo(meshPosReqTo, meshPosReqId); meshPosReqTo = 0; }
  // Ağın lisanslı kipi ilk düğüm bilgimizden sonra anlaşıldıysa adımızı doğru değerle yeniden duyur
  if (meshLastInfoMs != 0 && meshNetLicensed() != meshInfoLicensed && (lastFlipMs == 0 || now - lastFlipMs >= 1800000UL)) {      // en çok yarım saatte bir
    lastFlipMs = now ? now : 1;
    meshSendNodeInfo();
  }
}

// Ana döngüden: paylaşma açıksa bağlandıktan yarım dakika sonra ve sonra 15 dakikada bir
static void meshPositionService(uint32_t now) {
  static uint32_t onlineSinceMs = 0;
  if (!meshActive() || meshState != MESH_ONLINE) { onlineSinceMs = 0; meshLastPosMs = 0; return; }
  if (onlineSinceMs == 0) onlineSinceMs = now ? now : 1;
  if (meshPosMode == 0) return;
  if (meshLastPosMs == 0 ? now - onlineSinceMs >= 30000UL : now - meshLastPosMs >= MESH_POS_EVERY_MS) {
    meshSendPosition();
    meshLastPosMs = now ? now : 1;
  }
}

static bool meshSendText(const char* text) {
  if (meshState != MESH_ONLINE) return false;
  if (meshLastInfoMs == 0 || millis() - meshLastInfoMs > 3600000UL) meshSendNodeInfo();
  const bool wantAck = meshReplyTo != 0xFFFFFFFFUL;
  meshPubWantAck = wantAck;                             // doğrudan mesaj: alıcıdan onay iste
  uint32_t pktId = 0;
  const bool ok = meshPublishEx(meshReplyTo, 1, (const uint8_t*)text, strlen(text), 0, false, &pktId);
  meshPubWantAck = false;
  if (ok) {
    meshSent++;
    // İyimser yerel ekleme: no_local broker'larda da gönderilen mesaj anında görünür ve ACK bekler;
    // broker geri yansıtırsa dedup halkası aynı (me, pktId) paketini atlar.
    const uint32_t me = meshNodeId();
    if (pktId != 0) {
      meshSeenFrom[meshSeenPos] = me;
      meshSeenId[meshSeenPos]   = pktId;
      meshSeenPos = (meshSeenPos + 1) % MESH_SEEN_N;
    }
    if (meshMsgs != nullptr) {
      if (meshMsgCount == MESH_MSGS) {
        memmove(&meshMsgs[0], &meshMsgs[1], sizeof(MeshMsg) * (MESH_MSGS - 1));
        memmove(&meshMsgSentMs[0], &meshMsgSentMs[1], sizeof(uint32_t) * (MESH_MSGS - 1));
        meshMsgCount--;
        if (meshSelMsg > 0) meshSelMsg--;
        else if (meshSelMsg == 0) meshSelMsg = -1;
      }
      const int idx = meshMsgCount++;
      MeshMsg& mm = meshMsgs[idx];
      memset(&mm, 0, sizeof(mm));
      mm.from = me;
      mm.to = meshReplyTo;
      const time_t now = time(nullptr);
      mm.unixTime = now > 1700000000 ? (uint32_t)now : 0;
      meshCopyText(mm.text, sizeof(mm.text), (const uint8_t*)text, strlen(text));
      snprintf(mm.chan, sizeof(mm.chan), "%s", meshChan);
      mm.id = pktId;
      mm.state = wantAck ? MESH_ACK_WAIT : MESH_ACK_NONE;
      meshMsgSentMs[idx] = millis() ? millis() : 1;
      meshDirty = true;
    }
    meshStoreDirty = true;
  }
  Serial.printf("Mesh mesaj: %s -> %08lx, kanal %s\n", ok ? "yayinlandi" : "GONDERILEMEDI", (unsigned long)meshReplyTo, meshChan);
  return ok;
}

// ----- MESH: ekranlar -----
// SCR_MESH        kanal mesajları (yeniden eskiye, sayfalı); SCR_MESH_MSG bir mesajın tamamı
// SCR_MESH_NODES  duyulan düğümler; SCR_MESH_NODE bir düğümün ayrıntısı
const int MM_ROWS = 5, MM_Y0 = 68, MM_H = 66, MM_MAP_X = 150, MM_MAP_W = 84, MM_NODES_X = 240, MM_NODES_W = 132;
const int MM_PREV_X = 12, MM_PN_W = 96, MM_WRITE_X = 118, MM_WRITE_W = 244, MM_NEXT_X = 372;
const int MN_ROWS = 8, MN_Y0 = 54, MN_H = 42;

static void meshAge(uint32_t unixTime, char* buf, size_t n) {
  const time_t now = time(nullptr);
  if (unixTime < 1700000000UL || now < 1700000000) { snprintf(buf, n, "-"); return; }
  const uint32_t age = (uint32_t)now > unixTime ? (uint32_t)now - unixTime : 0;
  if (age < 60)         snprintf(buf, n, "now");
  else if (age < 7200)  snprintf(buf, n, "%lum", (unsigned long)(age / 60));
  else                  snprintf(buf, n, "%luh", (unsigned long)(age / 3600));
}

static void drawMeshStatus() {
  char buf[96];
  uint16_t color = greenBright;
  if (!meshHost[0])                         { snprintf(buf, sizeof(buf), "SET SERVER: MENU > MESH SETTINGS"); color = TFT_YELLOW; }
  else if (WiFi.status() != WL_CONNECTED)   { snprintf(buf, sizeof(buf), "no WiFi"); color = uiRgb(255, 80, 80); }
  else if (meshRefused)                     { snprintf(buf, sizeof(buf), "login refused (code %d): check user/pass in MESH SETTINGS", meshRefused); color = TFT_YELLOW; }
  else if (meshState == MESH_ONLINE) {
    if (msgUnread() > 0) { snprintf(buf, sizeof(buf), "online - %lu packets - %d nodes - APRS: %d NEW MESSAGE%s", (unsigned long)meshPackets, meshNodeCount, msgUnread(), msgUnread() > 1 ? "S" : ""); color = TFT_YELLOW; }
    else                 snprintf(buf, sizeof(buf), "online%s - %lu pkts - %d nodes - %.24s", meshTls ? " (TLS)" : "", (unsigned long)meshPackets, meshNodeCount, meshHost);
  }
  else                                      { snprintf(buf, sizeof(buf), meshState == MESH_WAIT_ACK ? "logging in to %.36s:%u..." : "connecting to %.36s:%u...", meshHost, (unsigned)meshPort); color = TFT_YELLOW; }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextPadding(460);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.drawString(buf, 240, 52);
  lcd.setTextPadding(0);
}

// Gönderdiğimiz doğrudan mesajın durumu (kanal mesajlarında ve gelenlerde boş)
static const char* meshAckText(int index) {              // (dizin alır: Arduino ön bildirimleri yapı türünü tanımaz)
  if (index < 0 || index >= meshMsgCount) return "";
  const MeshMsg& m = meshMsgs[index];
  if (m.state == MESH_ACK_OK)   return "DELIVERED";
  if (m.state == MESH_ACK_FAIL) return "FAILED";
  if (m.state != MESH_ACK_WAIT) return "";
  const time_t now = time(nullptr);
  if (m.unixTime != 0 && now > 1700000000) {
    return (uint32_t)now > m.unixTime + MESH_ACK_WAIT_S ? "NO ACK" : "waiting";
  }
  // Saat yoksa (unixTime == 0) veya yeniden başlatmadan kalma kayıtsa millis() ile 120 sn zaman aşımı uygula
  const uint32_t sentMs = meshMsgSentMs[index];
  if (sentMs == 0 || (uint32_t)(millis() - sentMs) > MESH_ACK_WAIT_S * 1000UL) return "NO ACK";
  return "waiting";
}

static void drawMeshRows() {
  char buf[64], a[8], b[8], when[12];
  const int pages = meshMsgCount > 0 ? (meshMsgCount + MM_ROWS - 1) / MM_ROWS : 1;
  if (meshPage >= pages) meshPage = pages - 1;
  if (meshPage < 0) meshPage = 0;
  lcd.fillRect(MARGIN + 1, MM_Y0 - 4, 468, MM_ROWS * MM_H + 6, TFT_BLACK);
  if (meshMsgs == nullptr || meshMsgCount == 0) {
    lcd.setTextSize(2);
    lcd.setTextDatum(middle_center);
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString(meshState == MESH_ONLINE ? "No text messages yet" : "Not connected", 240, MM_Y0 + 2 * MM_H - 20);
    if (meshState == MESH_ONLINE) {                     // bağlıyız ama kimse yazmadı: ağın canlı olduğu görülsün
      lcd.setTextColor(greenBright, TFT_BLACK);
      snprintf(buf, sizeof(buf), "%d nodes heard - tap NODES", meshNodeCount);
      lcd.drawString(buf, 240, MM_Y0 + 2 * MM_H + 10);
      lcd.setTextSize(1);
      lcd.setTextColor(greenDim, TFT_BLACK);
      lcd.drawString("this page lists chat messages; positions and telemetry are under NODES", 240, MM_Y0 + 2 * MM_H + 36);
      if (meshEncrypted > 0) {
        snprintf(buf, sizeof(buf), "%lu encrypted packets could not be read", (unsigned long)meshEncrypted);
        lcd.drawString(buf, 240, MM_Y0 + 2 * MM_H + 52);
      }
    }
  }
  for (int r = 0; r < MM_ROWS && meshMsgs != nullptr; r++) {
    const int idx = meshMsgCount - 1 - (meshPage * MM_ROWS + r);        // yeniden eskiye
    if (idx < 0) break;
    const MeshMsg& m = meshMsgs[idx];
    const int y = MM_Y0 + r * MM_H;
    meshNodeLabel(m.from, a, sizeof(a));
    meshNodeLabel(m.to, b, sizeof(b));
    meshAge(m.unixTime, when, sizeof(when));
    const int ni = meshNodeIndex(m.from, false);
    if (m.state != MESH_ACK_NONE) snprintf(buf, sizeof(buf), "%-4.4s > %-4.4s %s", a, b, meshAckText(idx));       // kendi doğrudan mesajımız: ad yerine durumu
    else                          snprintf(buf, sizeof(buf), "%-4.4s > %-4.4s %.18s", a, b, ni >= 0 ? meshNodes[ni].longName : "");
    lcd.drawFastHLine(15, y, 450, greenDark);
    lcd.setTextSize(2);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString(buf, 18, y + 5);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(when, 462, y + 5);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.37s", m.text);
    lcd.drawString(buf, 18, y + 25);
    if (strlen(m.text) > 37) {
      snprintf(buf, sizeof(buf), strlen(m.text) > 74 ? "%.34s..." : "%.37s", m.text + 37);
      lcd.drawString(buf, 18, y + 44);
    }
  }
  snprintf(buf, sizeof(buf), "MESH %d/%d", meshPage + 1, pages);                // sayfa numarası üst çubuktaki adın yanında
  lcd.setTextSize(2);
  lcd.setTextDatum(middle_left);
  lcd.setTextPadding(130);
  lcd.setTextColor(greenBright, TFT_BLACK);
  lcd.drawString(buf, 16, LB_Y + LB_H / 2);
  lcd.setTextPadding(0);
  meshDirty = false;
}

static void drawMeshScreen() {
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(MARGIN, MARGIN, 470, 470, green);
  lcd.setTextDatum(middle_left);
  lcd.setTextSize(2);
  lcd.setTextColor(greenBright, TFT_BLACK);
  uiButton(MM_MAP_X, LB_Y, MM_MAP_W, LB_H, "MAP", false);
  uiButton(MM_NODES_X, LB_Y, MM_NODES_W, LB_H, "NODES", false);
  uiButton(LB_MENU_X, LB_Y, LB_MENU_W, LB_H, "MENU", false);
  drawMeshStatus();
  drawMeshRows();
  uiButton(MM_PREV_X, MSG_BTN_Y, MM_PN_W, MSG_BTN_H, "<", false);
  uiButton(MM_WRITE_X, MSG_BTN_Y, MM_WRITE_W, MSG_BTN_H, "WRITE TO CHANNEL", false);
  uiButton(MM_NEXT_X, MSG_BTN_Y, MM_PN_W, MSG_BTN_H, ">", false);
}

static void drawMeshMsg() {
  char buf[64], a[8], b[8], when[12];
  if (meshMsgs == nullptr || meshSelMsg < 0 || meshSelMsg >= meshMsgCount) { uiTitle("MESSAGE"); uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false); return; }
  const MeshMsg& m = meshMsgs[meshSelMsg];
  meshNodeLabel(m.from, a, sizeof(a));
  meshNodeLabel(m.to, b, sizeof(b));
  snprintf(buf, sizeof(buf), "%s > %s", a, b);
  uiTitle(buf);
  const int ni = meshNodeIndex(m.from, false);
  meshAge(m.unixTime, when, sizeof(when));
  lcd.setTextSize(2);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%.24s", ni >= 0 && meshNodes[ni].longName[0] ? meshNodes[ni].longName : "(name not heard yet)");
  lcd.drawString(buf, 18, 56);
  lcd.setTextDatum(top_right);
  lcd.setTextColor(green, TFT_BLACK);
  lcd.drawString(when, 462, 56);
  lcd.drawFastHLine(15, 82, 450, greenDark);
  lcd.setTextDatum(top_left);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  const char* p = m.text;
  int y = 94;
  while (*p && y < 380) {                               // sözcük sınırından bölerek, satırda 37 harf
    int n = (int)strlen(p);
    if (n > 37) { n = 37; for (int k = 37; k > 20; k--) if (p[k] == ' ') { n = k; break; } }
    snprintf(buf, sizeof(buf), "%.*s", n, p);
    lcd.drawString(buf, 18, y);
    p += n;
    while (*p == ' ') p++;
    y += 24;
  }
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  snprintf(buf, sizeof(buf), "channel %s - node !%08lx", m.chan[0] ? m.chan : "?", (unsigned long)m.from);
  lcd.drawString(buf, 240, 388);
  if (m.state != MESH_ACK_NONE) {                       // doğrudan mesajımız: alıcı onayladı mı
    lcd.setTextSize(2);
    lcd.setTextColor(m.state == MESH_ACK_OK ? greenBright : (uint16_t)TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%s", m.state == MESH_ACK_OK ? "DELIVERED: the node confirmed" : m.state == MESH_ACK_FAIL ? "FAILED: the network reported an error" : !strcmp(meshAckText(meshSelMsg), "NO ACK") ? "NO ACK: no confirmation came" : "waiting for confirmation...");
    lcd.drawString(buf, 240, 360);
  } else if (m.from == meshMyId && m.to == 0xFFFFFFFFUL) {
    lcd.drawString("channel messages are not confirmed by the network", 240, 372);
  }
  uiButton(SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H, "REPLY (DIRECT)", false);
  uiButton(SATP_ALARM_X, SATB_Y, SATP_BTN_W, SATB_H, "BACK", false);
}

static void meshSortNodes() {                           // en son duyulan en üstte
  for (int i = 0; i < meshNodeCount; i++) {
    int j = i;
    while (j > 0 && meshNodes[meshOrder[j - 1]].lastUnix < meshNodes[i].lastUnix) { meshOrder[j] = meshOrder[j - 1]; j--; }
    meshOrder[j] = (uint16_t)i;
  }
}

static void drawMeshNodes() {
  char buf[96], when[12];
  snprintf(buf, sizeof(buf), "MESH NODES (%d)", meshNodeCount);
  uiTitle(buf);
  meshSortNodes();
  const int pages = meshNodeCount > 0 ? (meshNodeCount + MN_ROWS - 1) / MN_ROWS : 1;
  if (meshNodePage >= pages) meshNodePage = pages - 1;
  if (meshNodeCount == 0) uiCenterText("No nodes heard yet.", 200, greenDim);
  for (int r = 0; r < MN_ROWS; r++) {
    const int k = meshNodePage * MN_ROWS + r, y = MN_Y0 + r * MN_H;
    if (k >= meshNodeCount) break;
    const MeshNode& nd = meshNodes[meshOrder[k]];
    meshAge(nd.lastUnix, when, sizeof(when));
    lcd.setTextSize(2);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%-4.4s", nd.shortName[0] ? nd.shortName : "?");
    lcd.drawString(buf, 18, y + 2);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%.24s", nd.longName[0] ? nd.longName : "(name not heard yet)");
    lcd.drawString(buf, 78, y + 2);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString(when, 462, y + 2);
    char where[32] = "no position", bat[20] = "";
    if (nd.hasPos) {
      double km, brg;
      greatCircle(homeLat, homeLon, nd.lat, nd.lon, km, brg);
      snprintf(where, sizeof(where), "%d km %s", (int)lround(km), compass16((float)brg));
    }
    if (nd.battery >= 0) snprintf(bat, sizeof(bat), nd.battery > 100 ? " - powered" : " - battery %d%%", (int)nd.battery);
    snprintf(buf, sizeof(buf), "!%08lx - %s%s - %lu packets", (unsigned long)nd.id, where, bat, (unsigned long)nd.packets);
    lcd.setTextSize(1);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(green, TFT_BLACK);
    lcd.drawString(buf, 18, y + 22);
    lcd.drawFastHLine(18, y + MN_H - 6, 444, greenDark);
  }
  snprintf(buf, sizeof(buf), "page %d/%d - most recently heard first", meshNodePage + 1, pages);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(buf, 240, MN_Y0 + MN_ROWS * MN_H);
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
}

const int MF_ROWS = 10, MF_Y0 = 52, MF_H = 33;

static void drawMeshFeed() {
  char buf[72], a[8], b[8], when[12];
  snprintf(buf, sizeof(buf), "MESH PACKETS (%d)", meshPktCount);
  uiTitle(buf);
  const int pages = meshPktCount > 0 ? (meshPktCount + MF_ROWS - 1) / MF_ROWS : 1;
  if (meshFeedPage >= pages) meshFeedPage = pages - 1;
  if (meshPktCount == 0) uiCenterText(meshState == MESH_ONLINE ? "No packets yet." : "Not connected.", 200, greenDim);
  for (int r = 0; r < MF_ROWS; r++) {
    const int k = meshPktCount - 1 - (meshFeedPage * MF_ROWS + r), y = MF_Y0 + r * MF_H;      // yeniden eskiye
    if (k < 0) break;
    const MeshPkt& pk = meshPkts[k];
    meshNodeLabel(pk.from, a, sizeof(a));
    meshNodeLabel(pk.to, b, sizeof(b));
    meshAge(pk.unixTime, when, sizeof(when));
    lcd.setTextSize(2);
    lcd.setTextDatum(top_left);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%-4.4s", a);
    lcd.drawString(buf, 18, y + 4);
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "> %-4.4s", b);
    lcd.drawString(buf, 74, y + 4);
    const char* name = meshPortName(pk.port, pk.enc);
    if (name) snprintf(buf, sizeof(buf), "%s", name); else snprintf(buf, sizeof(buf), "PORT %d", (int)pk.port);
    lcd.setTextColor(pk.enc ? greenDim : pk.port == 1 ? (uint16_t)TFT_WHITE : greenBright, TFT_BLACK);
    lcd.drawString(buf, 166, y + 4);
    lcd.setTextDatum(top_right);
    lcd.setTextColor(greenBright, TFT_BLACK);
    lcd.drawString(when, 462, y + 4);
    if (pk.hasSnr) {
      snprintf(buf, sizeof(buf), "%+.0f dB", pk.snr);
      lcd.setTextSize(1);
      lcd.setTextColor(green, TFT_BLACK);
      lcd.drawString(buf, 404, y + 8);
    }
    lcd.drawFastHLine(18, y + MF_H - 6, 444, greenDark);
  }
  snprintf(buf, sizeof(buf), "page %d/%d - newest first - dB: signal at the gateway", meshFeedPage + 1, pages);
  lcd.setTextSize(1);
  lcd.setTextDatum(top_center);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString(buf, 240, MF_Y0 + MF_ROWS * MF_H + 2);
  uiButton(SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H, "<", false);
  uiButton(SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H, "BACK", false);
  uiButton(SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H, ">", false);
}

static void drawMeshNode() {
  char buf[96], when[12], loc[8];
  if (meshSelNode < 0 || meshSelNode >= meshNodeCount) { uiTitle("NODE"); uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false); return; }
  const MeshNode& nd = meshNodes[meshSelNode];
  snprintf(buf, sizeof(buf), "%.24s", nd.longName[0] ? nd.longName : "NODE");
  uiTitle(buf);
  int y = 56;
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  snprintf(buf, sizeof(buf), "%s  !%08lx", nd.shortName[0] ? nd.shortName : "?", (unsigned long)nd.id);
  lcd.drawString(buf, 240, y); y += 30;
  meshAge(nd.lastUnix, when, sizeof(when));
  lcd.setTextColor(greenBright, TFT_BLACK);
  snprintf(buf, sizeof(buf), "heard %s - %lu packets", when, (unsigned long)nd.packets);
  lcd.drawString(buf, 240, y); y += 30;
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  if (nd.hasPos) {
    double km, brg;
    greatCircle(homeLat, homeLon, nd.lat, nd.lon, km, brg);
    maidenhead(nd.lat, nd.lon, loc);
    snprintf(buf, sizeof(buf), "%d km  %s (%03d)", (int)lround(km), compass16((float)brg), ((int)lround(brg)) % 360);
    lcd.drawString(buf, 240, y); y += 26;
    snprintf(buf, sizeof(buf), "%.4f %.4f  %s", nd.lat, nd.lon, loc);
    lcd.drawString(buf, 240, y); y += 26;
    snprintf(buf, sizeof(buf), "altitude %ld m", (long)nd.altM);
    lcd.drawString(buf, 240, y); y += 30;
  } else {
    lcd.drawString("no position heard", 240, y); y += 30;
  }
  if (nd.battery >= 0) {
    if (nd.battery > 100) snprintf(buf, sizeof(buf), "powered  %.2f V", nd.voltage);
    else                  snprintf(buf, sizeof(buf), "battery %d%%  %.2f V", (int)nd.battery, nd.voltage);
    lcd.drawString(buf, 240, y); y += 26;
  }
  if (nd.hasTemp) { snprintf(buf, sizeof(buf), "temperature %.1f C", nd.tempC); lcd.drawString(buf, 240, y); y += 26; }
  lcd.setTextColor(green, TFT_BLACK);
  if (nd.hasSnr) { snprintf(buf, sizeof(buf), "SNR %.1f dB at the gateway", nd.snr); lcd.drawString(buf, 240, y); y += 26; }
  if (nd.gateway[0]) { snprintf(buf, sizeof(buf), "via gateway %s", nd.gateway); lcd.drawString(buf, 240, y); y += 26; }
  lcd.setTextSize(1);
  lcd.setTextColor(greenDim, TFT_BLACK);
  lcd.drawString("positions on this network may be made coarse on purpose", 240, 388);
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

// Mesaj yazma: to = 0xFFFFFFFF kanala, değilse o düğüme doğrudan
static void meshCompose(uint32_t to) {
  char title[40], who[8];
  if (meshState != MESH_ONLINE) { showMessage("NOT CONNECTED", "messages can be sent only while online"); delay(2000); showScreen(screen); return; }
  meshReplyTo = to;
  meshNodeLabel(to, who, sizeof(who));
  if (to == 0xFFFFFFFFUL) snprintf(title, sizeof(title), "to channel %s", meshChan); else snprintf(title, sizeof(title), "direct to %s", who);
  openKeyboard(KB_MESH_TEXT, "MESH MESSAGE", title, "", 64, 0);
}

// ----- MESH: düğümler haritada (Türkiye içinde çizgi harita, dışında yerel enlem/boylam ızgarası) -----
static void meshMapBounds(bool& useTr, float& lat0, float& lat1, float& lon0, float& lon1) {
  const bool homeInTr = homeLat >= 35.0 && homeLat <= 43.0 && homeLon >= 25.0 && homeLon <= 46.0;
  int trNodes = 0, outNodes = 0;
  for (int i = 0; i < meshNodeCount; i++) {
    if (!meshNodes[i].hasPos) continue;
    if (meshNodes[i].lat >= 35.0f && meshNodes[i].lat <= 43.0f &&
        meshNodes[i].lon >= 25.0f && meshNodes[i].lon <= 46.0f) trNodes++;
    else outNodes++;
  }
  useTr = homeInTr && !(outNodes > trNodes && (trNodes + outNodes) >= 3);
  if (useTr) {
    lat0 = TR_LAT0; lat1 = TR_LAT1; lon0 = TR_LON0; lon1 = TR_LON1;
    return;
  }
  // Türkiye dışı: kullanıcı konumu merkezli yerel/bölgesel kutu
  const float cLat = (float)homeLat, cLon = (float)homeLon;
  const float cosL = fmaxf(0.2f, cosf(cLat * DEG_TO_RAD));
  float halfLat = 1.5f;
  for (int i = 0; i < meshNodeCount; i++) {
    if (!meshNodes[i].hasPos) continue;
    const float dLat = fabsf(meshNodes[i].lat - cLat);
    float dLon = fabsf(meshNodes[i].lon - cLon);
    if (dLon > 180.0f) dLon = 360.0f - dLon;
    if (dLat > 15.0f || dLon > 25.0f) continue;         // çok uzak/bozuk düğümler kutuyu patlatmasın
    const float needLat = fmaxf(dLat * 1.18f, dLon * cosL * ((float)TR_H / (float)TR_W) * 1.18f);
    if (needLat > halfLat) halfLat = needLat;
  }
  if (halfLat > 12.0f) halfLat = 12.0f;
  float halfLon = halfLat * ((float)TR_W / (float)TR_H) / cosL;
  if (halfLon > 179.0f) halfLon = 179.0f;
  lat0 = cLat - halfLat; lat1 = cLat + halfLat;
  if (lat0 < -85.0f) { lat0 = -85.0f; lat1 = fminf(85.0f, lat0 + 2.0f * halfLat); }
  if (lat1 >  85.0f) { lat1 =  85.0f; lat0 = fmaxf(-85.0f, lat1 - 2.0f * halfLat); }
  lon0 = cLon - halfLon; lon1 = cLon + halfLon;
}

static void meshMapXY(float lat, float lon, float lat0, float lat1, float lon0, float lon1, int& x, int& y) {
  float dLon = lon - lon0;
  const float spanLon = lon1 - lon0;
  if (dLon < -180.0f) dLon += 360.0f;
  else if (dLon > 180.0f + spanLon) dLon -= 360.0f;
  x = RM_X + (int)lroundf(dLon / spanLon * TR_W);
  y = RM_Y + (int)lroundf((lat1 - lat) / (lat1 - lat0) * TR_H);
}

static void drawMeshMap() {
  char buf[80];
  bool useTr = true;
  float lat0, lat1, lon0, lon1;
  meshMapBounds(useTr, lat0, lat1, lon0, lon1);
  const int vh = rptZoom == 1 ? TR_H : RM_VIEW_H;
  uiTitle(rptZoom == 1 ? (useTr ? "MESH - MAP" : "MESH - REGIONAL MAP") : "MESH - MAP (ZOOM)");
  lcd.setClipRect(RM_X, RM_Y, TR_W, vh);
  int x, y;
  if (useTr) {
    int px = -1, py = -1;
    for (size_t i = 0; i + 2 < sizeof(TR_OUTLINE); i += 3) {
      const int bx = pgm_read_byte(&TR_OUTLINE[i]) | (pgm_read_byte(&TR_OUTLINE[i + 1]) << 8), by = pgm_read_byte(&TR_OUTLINE[i + 2]);
      if (by == 255) { px = -1; continue; }
      rptViewXY((float)bx, (float)by, x, y);
      if (px >= 0) lcd.drawLine(px, py, x, y, greenDim);
      px = x;
      py = y;
    }
    lcd.setTextSize(1);
    if (rptZoom > 1) {
      lcd.setTextDatum(middle_center);
      lcd.setTextColor(greenDim);
      for (int p = 0; p < TR_PROVS; p++) {
        rptViewXY((float)pgm_read_word(&TR_PROV_X[p]), (float)pgm_read_byte(&TR_PROV_Y[p]), x, y);
        if (x >= RM_X - 40 && x <= RM_X + TR_W + 40 && y >= RM_Y - 8 && y <= RM_Y + vh + 8) lcd.drawString(TR_PROV_NAME[p], x, y);
      }
    }
  } else {
    // Bölgesel enlem/boylam ızgarası
    int x0, y0, x1, y1;
    rptViewXY(0, 0, x0, y0);
    rptViewXY((float)TR_W, (float)TR_H, x1, y1);
    lcd.drawRect(x0, y0, x1 - x0, y1 - y0, greenDim);
    lcd.setTextSize(1);
    lcd.setTextColor(greenDim, TFT_BLACK);
    for (int g = 1; g <= 3; g++) {
      const float gx = (float)TR_W * g / 4.0f;
      const float gy = (float)TR_H * g / 4.0f;
      int lx, ly;
      rptViewXY(gx, 0, lx, ly);
      lcd.drawFastVLine(lx, y0, y1 - y0, greenDark);
      const float glon = lon0 + (lon1 - lon0) * g / 4.0f;
      snprintf(buf, sizeof(buf), "%.1f%c", fabsf(glon), glon >= 0 ? 'E' : 'W');
      lcd.setTextDatum(top_center);
      if (lx > RM_X + 20 && lx < RM_X + TR_W - 20) lcd.drawString(buf, lx, RM_Y + 2);
      rptViewXY(0, gy, lx, ly);
      lcd.drawFastHLine(x0, ly, x1 - x0, greenDark);
      const float glat = lat1 - (lat1 - lat0) * g / 4.0f;
      snprintf(buf, sizeof(buf), "%.1f%c", fabsf(glat), glat >= 0 ? 'N' : 'S');
      lcd.setTextDatum(middle_left);
      if (ly > RM_Y + 12 && ly < RM_Y + vh - 12) lcd.drawString(buf, RM_X + 3, ly);
    }
  }
  int shown = 0, withPos = 0;
  const time_t now = time(nullptr);
  for (int i = 0; i < meshNodeCount; i++) {
    const MeshNode& nd = meshNodes[i];
    if (!nd.hasPos) continue;
    withPos++;
    int bx, by;
    meshMapXY(nd.lat, nd.lon, lat0, lat1, lon0, lon1, bx, by);
    rptViewXY((float)(bx - RM_X), (float)(by - RM_Y), x, y);
    if (x < RM_X || x >= RM_X + TR_W || y < RM_Y || y >= RM_Y + vh) continue;
    shown++;
    const bool fresh = now > 1700000000 && nd.lastUnix + 3600 > (uint32_t)now;      // son bir saatte duyulanlar parlak
    const int r = rptZoom == 1 ? 3 : 5;
    lcd.fillCircle(x, y, r, fresh ? (uint16_t)TFT_YELLOW : green);
    lcd.drawCircle(x, y, r + 1, TFT_BLACK);
    if (rptZoom > 1 && nd.shortName[0]) {
      lcd.setTextDatum(middle_left);
      lcd.setTextColor(TFT_WHITE);
      lcd.drawString(nd.shortName, x + 8, y);
    }
  }
  int hbx, hby;
  meshMapXY((float)homeLat, (float)homeLon, lat0, lat1, lon0, lon1, hbx, hby);
  rptViewXY((float)(hbx - RM_X), (float)(hby - RM_Y), x, y);
  lcd.drawCircle(x, y, 5, TFT_CYAN);
  lcd.drawFastHLine(x - 8, y, 17, TFT_CYAN);
  lcd.drawFastVLine(x, y - 8, 17, TFT_CYAN);
  lcd.clearClipRect();
  if (rptZoom > 1) lcd.drawRect(RM_X - 1, RM_Y - 1, TR_W + 2, vh + 2, greenDim);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(1);
  if (rptZoom == 1) {
    lcd.setTextSize(2);
    lcd.setTextColor(greenBright, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%d of %d nodes on the map", shown, meshNodeCount);
    lcd.drawString(buf, 240, RM_Y + TR_H + 14);
    lcd.setTextSize(1);
    lcd.setTextColor(green, TFT_BLACK);
    snprintf(buf, sizeof(buf), "%d with a position - yellow: heard in the last hour - cross: you", withPos);
    lcd.drawString(buf, 240, RM_Y + TR_H + 40);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString("tap the map to zoom in, then tap a node for its details", 240, RM_Y + TR_H + 56);
  } else {
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString("tap a node for its details - tap near an edge to move the map", 240, RM_Y + vh + 8);
  }
  uiButton(SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H, rptZoom == 1 ? "NODE LIST" : "ZOOM OUT", false);
  uiButton(SATP_ALARM_X, SATB_Y, SATP_BTN_W, SATB_H, "BACK", false);
}

static void meshMapTap(int x, int y) {
  if (inRect(x, y, SATP_ALARM_X, SATB_Y, SATP_BTN_W, SATB_H)) { rptZoom = 1; rptViewX = rptViewY = 0; showScreen(SCR_MESH); return; }
  if (inRect(x, y, SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H)) {
    if (rptZoom > 1) { rptZoom = 1; rptViewX = rptViewY = 0; drawMeshMap(); }
    else { meshNodePage = 0; showScreen(SCR_MESH_NODES); }
    return;
  }
  const int vh = rptZoom == 1 ? TR_H : RM_VIEW_H;
  if (x < RM_X || x >= RM_X + TR_W || y < RM_Y || y >= RM_Y + vh) return;
  if (rptZoom == 1) { rptZoomTo((float)(x - RM_X), (float)(y - RM_Y)); drawMeshMap(); return; }
  bool useTr = true;
  float lat0, lat1, lon0, lon1;
  meshMapBounds(useTr, lat0, lat1, lon0, lon1);
  int best = -1;                                        // dokunulan yere en yakın düğüm (18 piksel içinde)
  long bestD = 18L * 18L;
  for (int i = 0; i < meshNodeCount; i++) {
    if (!meshNodes[i].hasPos) continue;
    int bx, by, sx, sy;
    meshMapXY(meshNodes[i].lat, meshNodes[i].lon, lat0, lat1, lon0, lon1, bx, by);
    rptViewXY((float)(bx - RM_X), (float)(by - RM_Y), sx, sy);
    const long d = (long)(sx - x) * (sx - x) + (long)(sy - y) * (sy - y);
    if (d < bestD) { bestD = d; best = i; }
  }
  if (best >= 0) { meshSelNode = best; meshNodeFromMap = true; showScreen(SCR_MESH_NODE); return; }
  if (x < RM_X + 36 || x >= RM_X + TR_W - 36 || y < RM_Y + 30 || y >= RM_Y + RM_VIEW_H - 30) {       // kenar: kaydır
    rptZoomTo(rptViewX + (float)(x - RM_X) / rptZoom, rptViewY + (float)(y - RM_Y) / rptZoom);
    drawMeshMap();
  }
}

static void meshTap(int x, int y) {
  switch (screen) {
    case SCR_MESH:
      if (inRect(x, y, LB_MENU_X, LB_Y, LB_MENU_W, LB_H))           showScreen(SCR_MENU);
      else if (inRect(x, y, MM_NODES_X, LB_Y, MM_NODES_W, LB_H))    { meshNodePage = 0; showScreen(SCR_MESH_NODES); }
      else if (inRect(x, y, MM_MAP_X, LB_Y, MM_MAP_W, LB_H))        { rptZoom = 1; rptViewX = rptViewY = 0; showScreen(SCR_MESH_MAP); }
      else if (inRect(x, y, MM_PREV_X, MSG_BTN_Y, MM_PN_W, MSG_BTN_H)) { if (meshPage > 0) { meshPage--; drawMeshRows(); } }
      else if (inRect(x, y, MM_NEXT_X, MSG_BTN_Y, MM_PN_W, MSG_BTN_H)) { if ((meshPage + 1) * MM_ROWS < meshMsgCount) { meshPage++; drawMeshRows(); } }
      else if (inRect(x, y, MM_WRITE_X, MSG_BTN_Y, MM_WRITE_W, MSG_BTN_H)) meshCompose(0xFFFFFFFFUL);
      else if (y >= MM_Y0 && y < MM_Y0 + MM_ROWS * MM_H) {
        const int idx = meshMsgCount - 1 - (meshPage * MM_ROWS + (y - MM_Y0) / MM_H);
        if (idx >= 0) { meshSelMsg = idx; showScreen(SCR_MESH_MSG); }
      }
      break;
    case SCR_MESH_MSG:
      if (inRect(x, y, SATP_BACK_X, SATB_Y, SATP_BTN_W, SATB_H)) { if (meshSelMsg >= 0 && meshSelMsg < meshMsgCount && meshMsgs[meshSelMsg].from != meshNodeId()) meshCompose(meshMsgs[meshSelMsg].from); }
      else if (y >= SATB_Y - 4) showScreen(SCR_MESH);
      break;
    case SCR_MESH_MAP:
      meshMapTap(x, y);
      break;
    case SCR_MESH_FEED:
      if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) showScreen(SCR_MESH);
      else if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) { if (meshFeedPage > 0) { meshFeedPage--; drawMeshFeed(); } }
      else if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) { if ((meshFeedPage + 1) * MF_ROWS < meshPktCount) { meshFeedPage++; drawMeshFeed(); } }
      break;
    case SCR_MESH_NODES:
      if (inRect(x, y, SET_BACK_X, SATB_Y, SET_BACK_W, SATB_H)) showScreen(SCR_MESH);
      else if (inRect(x, y, SATB_PREV_X, SATB_Y, SATB_PN_W, SATB_H)) { if (meshNodePage > 0) { meshNodePage--; drawMeshNodes(); } }
      else if (inRect(x, y, SATB_NEXT_X, SATB_Y, SATB_PN_W, SATB_H)) { if ((meshNodePage + 1) * MN_ROWS < meshNodeCount) { meshNodePage++; drawMeshNodes(); } }
      else if (y >= MN_Y0 && y < MN_Y0 + MN_ROWS * MN_H) {
        const int k = meshNodePage * MN_ROWS + (y - MN_Y0) / MN_H;
        if (k < meshNodeCount) { meshSelNode = meshOrder[k]; showScreen(SCR_MESH_NODE); }
      }
      break;
    default:                                            // SCR_MESH_NODE
      if (y >= SET_BACK_Y - 4) { const bool m = meshNodeFromMap; meshNodeFromMap = false; showScreen(m ? SCR_MESH_MAP : SCR_MESH_NODES); }
      break;
  }
}

static void bgSave() {
  Preferences prefs;
  prefs.begin("airradar", false);
  prefs.putUChar("bga", bgAprs);
  prefs.putUChar("bgm", bgMesh);
  prefs.end();
  sndSave();                                            // (eski "+ SOUND" seçiminden gelen ton kalıcı olsun)
}

// Başka bir moddayken gelen mesajların sayısı. Başlıklı sayfalarda sol üst köşeye, ana menüde ilgili satıra
// yazılır; radar ve harita kendi çizimlerinde gösterir.
static int unreadAprs() { return msgUnread(); }
static int unreadMesh() { return (int)meshUnread; }

static void badgeService(uint32_t now) {
  static uint32_t lastMs = 0;
  if ((screen == SCR_MESH && meshPage == 0) || screen == SCR_MESH_MSG) meshUnread = 0;   // yalnızca MESH mesaj sekmesi açıkken okundu say
  if (now - lastMs < 500) return;
  lastMs = now;
  const int a = unreadAprs(), m = unreadMesh();
  static int lastA = -1, lastM = -1;
  if (lastA >= 0 && appMode != MODE_DMR) {              // yeni mesaj: seçilen ton (SETTINGS > SOUND)
    if (a > lastA) sndMessage(false);
    if (m > lastM) sndMessage(true);                    // aynı 500 ms diliminde APRS + MESH gelirse ikisi de çalar
  }
  lastA = a;
  lastM = m;
  const int key = a * 1000 + m + (aprsState == APRS_ONLINE ? 1000000 : 0) + (meshState == MESH_ONLINE ? 2000000 : 0) + (emgActive ? 4000000 : 0) + friendBadgeKey() + fcBadgeKey() + pxBadgeKey();
  if (key == uiBadgeKey) return;
  if (screen == SCR_HOME) { uiBadgeKey = key; drawHomeCounts(); return; }
  if (uiTitledScreen != screen) return;                 // başlıksız sayfa: köşesi başka işte
  uiBadgeKey = key;
  char t[24];
  // İsteğe bağlı yazılar, sırayla boş satırlara: arkadaş, yaklaşan istasyon, yıldırım (74 / 77 / 76)
  char opt[3][24];
  uint16_t optC[3];
  int optN = 0;
  if (friendBadge(opt[optN], sizeof(opt[0]))) optC[optN++] = TFT_CYAN;
  if (pxBadge(opt[optN], sizeof(opt[0])))     optC[optN++] = TFT_CYAN;
  if (fcBadge(opt[optN], sizeof(opt[0])))     optC[optN++] = TFT_YELLOW;
  int optI = 0;
  lcd.setTextDatum(top_left);
  lcd.setTextSize(1);
  lcd.setTextPadding(100);
  lcd.setTextColor(emgActive ? uiRgb(255, 60, 60) : (uint16_t)TFT_YELLOW, TFT_BLACK);
  if (emgActive) snprintf(t, sizeof(t), "SOS %s", emgCall);             // acil durum, mesaj sayısının yerine
  else if (a > 0) snprintf(t, sizeof(t), "APRS %d", a > 99 ? 99 : a);
  else if (optI < optN) { snprintf(t, sizeof(t), "%s", opt[optI]); lcd.setTextColor(optC[optI], TFT_BLACK); optI++; }
  else t[0] = 0;
  lcd.drawString(t, 12, 12);
  lcd.setTextPadding(100);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  if (m > 0) snprintf(t, sizeof(t), "MESH %d", m > 99 ? 99 : m);
  else if (optI < optN) { snprintf(t, sizeof(t), "%s", opt[optI]); lcd.setTextColor(optC[optI], TFT_BLACK); optI++; }
  else t[0] = 0;
  lcd.drawString(t, 12, 24);
  lcd.setTextPadding(0);
}

// Ayarlar (sunucu, port, TLS, kullanıcı adı, şifre, kök konu, kanal, PSK) ayrı anahtarlarda saklanır
static void meshLoadSettings() {
  Preferences prefs;
  prefs.begin("airradar", true);
  prefs.getString("mhost", meshHost, sizeof(meshHost));
  prefs.getString("muser", meshUser, sizeof(meshUser));
  prefs.getString("mpass", meshPass, sizeof(meshPass));
  prefs.getString("mroot", meshRoot, sizeof(meshRoot));
  prefs.getString("mchan", meshChan, sizeof(meshChan));
  meshPsk[0] = '\0';                                    // varsayılan: boş (şifresiz TA Mesh); kullanıcı AQ== veya özel PSK seçebilir
  if (prefs.isKey("mpsk")) prefs.getString("mpsk", meshPsk, sizeof(meshPsk));
  meshPort = prefs.getUShort("mport", MESH_PORT);
  if (meshPort == 0) meshPort = MESH_PORT;
  meshTls  = prefs.getUChar("mtls", 0) != 0;
  micGainIdx = prefs.getUChar("mgain", 2) % MIC_GAINS;
  meshPosMode = prefs.getUChar("mpos", 0) % 3;
  const uint8_t oldA = prefs.getUChar("bga", 0) % 3, oldM = prefs.getUChar("bgm", 0) % 3;      // (5.0 ve öncesi: 2 = sesli)
  bgAprs = oldA ? 1 : 0;
  bgMesh = oldM ? 1 : 0;
  sndVol   = prefs.getUChar("svol", 4) % 7;
  sndAprs  = prefs.getUChar("sapr", oldA == 1 ? 0 : 1) % 4;                    // eski "sessiz bağlı kal" seçimi sessiz kalır
  sndMesh  = prefs.getUChar("smsh", oldM == 1 ? 0 : oldM == 2 ? 1 : 2) % 4;
  sndSat   = prefs.getUChar("ssat", 1) != 0;
  sndClick = prefs.getUChar("sclk", 0) != 0;
  sndQuiet = prefs.getUChar("sqh", 0) % 4;
  sleepIdx = prefs.getUChar("slp", 0) % 5;
  ledStatus = prefs.getUChar("lds", 1) != 0;
  ledMsg = prefs.getUChar("ldm", 1) != 0;
  ledBright = prefs.getUChar("ldb", 0) % 3;
  { const uint8_t e = prefs.getUChar("emg", 1); emgAlarmOn = e != 0; emgInQuiet = e == 2; }
  openAlert = prefs.getUChar("opal", 1) % 4;
  auroraAlert = prefs.getUChar("aual", 0) % 3;
  if (prefs.isKey("metar")) prefs.getString("metar", metarIcao, sizeof(metarIcao));
  if (prefs.isKey("dxch")) prefs.getString("dxch", dxcHost, sizeof(dxcHost));
  if (!dxcHost[0]) snprintf(dxcHost, sizeof(dxcHost), "%s", DXC_DEFAULT_HOST);
  dxcRbn = prefs.getUChar("dxcr", 0) != 0;
  if (prefs.isKey("watch")) prefs.getString("watch", hamWatch, sizeof(hamWatch));
  losMyIdx = prefs.getUChar("losm", 1) % LOS_MY_N;
  losRptIdx = prefs.getUChar("losr", 2) % LOS_RPT_N;
  prefs.end();
  if (!meshChan[0]) snprintf(meshChan, sizeof(meshChan), MESH_DEFAULT_CHAN);
  if (!meshHost[0]) snprintf(meshHost, sizeof(meshHost), MESH_DEFAULT_HOST);
  if (!meshRoot[0]) snprintf(meshRoot, sizeof(meshRoot), MESH_DEFAULT_ROOT);
}

static void meshKeyboardDone(bool ok) {
  if (ok) {
    bool needReconn = true;
    if (kbPurpose == KB_MESH_PORT) {
      bool digits = true;
      for (const char* c = kbText; *c; c++) if (*c < '0' || *c > '9') digits = false;
      const unsigned long v = kbText[0] ? strtoul(kbText, nullptr, 10) : (unsigned long)(meshTls ? 8883 : MESH_PORT);
      if (!digits || v < 1 || v > 65535UL) {
        kbShowError("INVALID PORT: 1 .. 65535");
        return;
      }
      meshPort = (uint16_t)v;
    } else if (kbPurpose == KB_MESH_PSK) {
      char psk[48] = "";
      copyTrimmed(psk, sizeof(psk), kbText);
      if (psk[0]) {
        uint8_t raw[33];
        const int dn = meshBase64Decode(psk, raw, sizeof(raw));
        mesh_crypto_detail::secureZero(raw, sizeof(raw));
        if (dn < 0 || dn > 32) {
          kbShowError("INVALID BASE64 PSK (MAX 32 B)");
          return;
        }
      }
      snprintf(meshPsk, sizeof(meshPsk), "%s", psk);
      needReconn = false;                               // PSK yalnızca paket şifreleme/çözmede kullanılır
    } else {
      char* dst = kbPurpose == KB_MESH_HOST ? meshHost : kbPurpose == KB_MESH_USER ? meshUser : kbPurpose == KB_MESH_PASS ? meshPass : kbPurpose == KB_MESH_ROOT ? meshRoot : meshChan;
      const size_t cap = kbPurpose == KB_MESH_HOST ? sizeof(meshHost) : kbPurpose == KB_MESH_USER ? sizeof(meshUser) : kbPurpose == KB_MESH_PASS ? sizeof(meshPass) : kbPurpose == KB_MESH_ROOT ? sizeof(meshRoot) : sizeof(meshChan);
      snprintf(dst, cap, "%.*s", (int)cap - 1, kbText);
      if (!meshHost[0]) snprintf(meshHost, sizeof(meshHost), MESH_DEFAULT_HOST);
      if (!meshRoot[0]) snprintf(meshRoot, sizeof(meshRoot), MESH_DEFAULT_ROOT);
      if (!meshChan[0]) snprintf(meshChan, sizeof(meshChan), MESH_DEFAULT_CHAN);
    }
    lcd.fillScreen(TFT_BLACK);                          // (flaşa yazarken ekran düz siyah)
    Preferences prefs;
    prefs.begin("airradar", false);
    prefs.putString("mhost", meshHost);
    prefs.putUShort("mport", meshPort);
    prefs.putUChar("mtls",   meshTls ? 1 : 0);
    prefs.putString("muser", meshUser);
    prefs.putString("mpass", meshPass);
    prefs.putString("mroot", meshRoot);
    prefs.putString("mchan", meshChan);
    prefs.putString("mpsk",  meshPsk);
    prefs.end();
    if (needReconn) meshRequestReconnect();             // Core 0 meshConnect() ile yarışmadan güvenle yeniden bağlan
  }
  showScreen(SCR_SETTINGS);
}

// ---------- Açılış ekranı (HOME) ----------
// Üçer kutuluk üç sıra.
const int HOME_COLS = 3, HOME_TILES = 9, HOME_X0 = 13, HOME_W = 146, HOME_DX = 154, HOME_Y0 = 50, HOME_H = 108, HOME_DY = 114;
enum { HT_RADAR = 0, HT_APRS, HT_DMR, HT_SAT, HT_MESH, HT_HAM, HT_CLOCK, HT_GPS, HT_SETTINGS };
static int homeTileX(int i) { return HOME_X0 + (i % HOME_COLS) * HOME_DX; }
static int homeTileY(int i) { return HOME_Y0 + (i / HOME_COLS) * HOME_DY; }

// Kutuların simgeleri; (cx, cy) simgenin ortası
static void drawHomeIcon(int item, int cx, int cy, uint16_t c) {
  switch (item) {
    case MODE_RADAR:                                    // radar: halkalar, tarama çizgisi, bir hedef
      lcd.drawCircle(cx, cy, 17, c);
      lcd.drawCircle(cx, cy, 9, c);
      lcd.drawLine(cx, cy, cx + 12, cy - 12, c);
      lcd.drawLine(cx + 1, cy, cx + 13, cy - 12, c);
      lcd.fillCircle(cx - 7, cy + 5, 2, c);
      break;
    case MODE_APRS:                                     // harita iğnesi
      lcd.fillCircle(cx, cy - 6, 11, c);
      lcd.fillTriangle(cx - 10, cy - 1, cx + 10, cy - 1, cx, cy + 17, c);
      lcd.fillCircle(cx, cy - 6, 4, TFT_BLACK);
      break;
    case MODE_DMR:                                      // el telsizi
      lcd.fillRoundRect(cx - 9, cy - 8, 18, 26, 3, c);
      lcd.fillRect(cx - 7, cy - 19, 4, 12, c);
      lcd.fillRect(cx - 6, cy - 4, 12, 7, TFT_BLACK);
      lcd.fillRect(cx - 5, cy + 7, 10, 2, TFT_BLACK);
      lcd.fillRect(cx - 5, cy + 11, 10, 2, TFT_BLACK);
      break;
    case MODE_SAT:                                      // uydu: gövde, iki güneş paneli, anten
      lcd.fillRect(cx - 5, cy - 6, 11, 13, c);
      lcd.drawRect(cx - 19, cy - 5, 12, 11, c);
      lcd.drawRect(cx + 8, cy - 5, 12, 11, c);
      lcd.drawFastVLine(cx - 13, cy - 5, 11, c);
      lcd.drawFastVLine(cx + 14, cy - 5, 11, c);
      lcd.drawFastHLine(cx - 7, cy, 2, c);
      lcd.drawFastHLine(cx + 6, cy, 2, c);
      lcd.drawLine(cx, cy + 7, cx, cy + 13, c);
      lcd.fillTriangle(cx - 5, cy + 17, cx + 5, cy + 17, cx, cy + 12, c);
      break;
    case 7:                                             // MESH: birbirine bağlı düğümler
      lcd.drawLine(cx - 14, cy + 10, cx, cy - 12, c);
      lcd.drawLine(cx, cy - 12, cx + 15, cy + 6, c);
      lcd.drawLine(cx - 14, cy + 10, cx + 15, cy + 6, c);
      lcd.drawLine(cx, cy - 12, cx + 2, cy + 2, c);
      lcd.fillCircle(cx - 14, cy + 10, 4, c);
      lcd.fillCircle(cx, cy - 12, 4, c);
      lcd.fillCircle(cx + 15, cy + 6, 4, c);
      lcd.fillCircle(cx + 2, cy + 2, 3, c);
      break;
    case 4:                                             // HAM RADIO: anten direği ve yayılan dalgalar
      lcd.drawLine(cx, cy - 12, cx - 9, cy + 17, c);
      lcd.drawLine(cx, cy - 12, cx + 9, cy + 17, c);
      lcd.drawFastHLine(cx - 4, cy + 2, 9, c);
      lcd.drawFastHLine(cx - 7, cy + 10, 15, c);
      lcd.fillCircle(cx, cy - 13, 3, c);
      lcd.drawArc(cx, cy - 13, 9, 8, 300, 60, c);
      lcd.drawArc(cx, cy - 13, 9, 8, 120, 240, c);
      lcd.drawArc(cx, cy - 13, 15, 14, 310, 50, c);
      lcd.drawArc(cx, cy - 13, 15, 14, 130, 230, c);
      break;
    default:                                            // ayarlar: dişli
      for (int k = 0; k < 8; k++) {
        const float a = k * (float)M_PI / 4.0f;
        lcd.fillCircle(cx + (int)lroundf(cosf(a) * 14), cy + (int)lroundf(sinf(a) * 14), 4, c);
      }
      lcd.fillCircle(cx, cy, 12, c);
      lcd.fillCircle(cx, cy, 5, TFT_BLACK);
      break;
  }
}

// Alttaki durum: WiFi ve sürüm; saniyede bir yenilenir
static void drawHomeStatus() {
  char buf[112];
  lcd.fillRect(15, 398, 450, 70, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setTextSize(2);
  if (WiFi.status() == WL_CONNECTED) {
    snprintf(buf, sizeof(buf), "WiFi: %.24s  %d dBm", WiFi.SSID().c_str(), (int)WiFi.RSSI());
    lcd.setTextColor(greenBright, TFT_BLACK);
  } else {
    snprintf(buf, sizeof(buf), "WiFi: NOT CONNECTED");
    lcd.setTextColor(uiRgb(255, 80, 80), TFT_BLACK);
  }
  lcd.drawString(buf, 240, 404);
  const time_t t = time(nullptr);
  struct tm tmv;
  lcd.setTextSize(1);
  lcd.setTextColor(green, TFT_BLACK);
  if (t > 1700000000 && localtime_r(&t, &tmv)) {
    char wx[40];
    fcHomeText(wx, sizeof(wx));                         // hava durumu (76_hava.ino; yoksa boş)
    snprintf(buf, sizeof(buf), "%02d.%02d.%04d  %02d:%02d:%02d   %s%s%.16s   %s", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900, tmv.tm_hour, tmv.tm_min, tmv.tm_sec,
             fcStormNow(nullptr) ? "" : wx, fcStormNow(nullptr) || !wx[0] ? "" : "   ", homeName, cfgCall[0] ? cfgCall : "no callsign");
    lcd.drawString(buf, 240, 432);
  }
  char bl[64];
  if (fcStormNow(nullptr)) {                            // yıldırım: sürüm yazısının yerine
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);            // 5.51.1: fırtına sırasında anten sökmek önerilmez (kabloya dokunmak tehlikelidir)
    lcd.drawString("THUNDERSTORM FORECAST - do not touch the antenna or its cables in a storm", 240, 452);
  } else if (memLow) {                                  // 5.51: iç bellek az
    lcd.setTextColor(uiRgb(255, 80, 80), TFT_BLACK);
    lcd.drawString("LOW MEMORY - connections may fail (tap here for SYS INFO)", 240, 452);
  } else if (qkHomeLine(buf, sizeof(buf))) {            // son bir saatte uyarılan deprem (61_deprem.ino)
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(buf, 240, 452);
  } else if (stStatusText(bl, sizeof(bl))) {            // izlenen balon (67_balon_takip.ino): sürüm yazısının yerine
    snprintf(buf, sizeof(buf), "BALLOON %s", bl);
    lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
    lcd.drawString(buf, 240, 452);
  } else {
    lcd.setTextColor(greenDim, TFT_BLACK);
    lcd.drawString("HamDeck ESP32  v" FW_VERSION, 240, 452);     // (5.30: eski adı EVBoard AirRadar)
  }
}

// APRS ve MESH kutularının sağ üst köşesi: okunmamış mesaj sayısı, bağlıysa "ON", acil durumda "SOS"
static void drawHomeCounts() {
  char t[12];
  for (int k = 0; k < 2; k++) {
    const int tile = k == 0 ? HT_APRS : HT_MESH, n = k == 0 ? unreadAprs() : unreadMesh();
    const bool on = k == 0 ? (bgAprs && aprsState == APRS_ONLINE) : (bgMesh && meshState == MESH_ONLINE);
    const bool sos = k == 0 && emgActive;                 // APRS acil durum alarmı
    char fr[24];
    const bool friendOn = k == 0 && !sos && n == 0 && friendBadge(fr, sizeof(fr));      // arkadaş uyarısı (74_arkadas.ino)
    if (sos) snprintf(t, sizeof(t), "SOS");
    else if (n > 0) snprintf(t, sizeof(t), "%d NEW", n > 99 ? 99 : n);
    else if (friendOn) snprintf(t, sizeof(t), "FRIEND");
    else snprintf(t, sizeof(t), on ? "ON" : "");
    lcd.setTextDatum(top_right);
    lcd.setTextSize(2);
    lcd.setTextPadding(76);
    lcd.setTextColor(sos ? uiRgb(255, 60, 60) : n > 0 ? (uint16_t)TFT_YELLOW : friendOn ? (uint16_t)TFT_CYAN : green, TFT_BLACK);
    lcd.drawString(t, homeTileX(tile) + HOME_W - 10, homeTileY(tile) + 8);
    lcd.setTextPadding(0);
  }
}

static void drawHome() {
  static const char* const NAMES[HOME_TILES] = {"RADAR", "APRS", "DMR", "SATELLITES", "MESH", "HAM RADIO", "STATION", "", "SETTINGS"};   // 5.49: yedi kutu + sönük SETTINGS; GPS ve hava STATION (saat) sayfasında
  static const int8_t ICON[HOME_TILES] = {MODE_RADAR, MODE_APRS, MODE_DMR, MODE_SAT, 7, 4, 10, -1, 9};      // 7: mesh, 4: HAM RADIO, 10: saat, 11: GPS, 9: ayarlar
  uiTitle("HOME");
  for (int i = 0; i < HOME_TILES; i++) {
    const int x = homeTileX(i), y = homeTileY(i);
    if (ICON[i] < 0) { lcd.drawRoundRect(x, y, HOME_W, HOME_H, 8, greenDim); continue; }      // boş kutu
    const uint16_t c = (i == HT_SETTINGS) ? green : greenBright;        // ayarlar kutusu biraz daha sönük
    lcd.drawRoundRect(x, y, HOME_W, HOME_H, 8, c);
    if (ICON[i] == 11) {                                // GPS: nişangâh
      const int cx = x + HOME_W / 2, cy = y + 46;
      lcd.drawCircle(cx, cy, 13, c);
      lcd.drawCircle(cx, cy, 12, c);
      lcd.fillCircle(cx, cy, 4, c);
      lcd.drawFastHLine(cx - 20, cy, 9, c); lcd.drawFastHLine(cx + 12, cy, 9, c);
      lcd.drawFastVLine(cx, cy - 20, 9, c); lcd.drawFastVLine(cx, cy + 12, 9, c);
    }
    else if (ICON[i] == 10) drawHamIcon(0, x + HOME_W / 2, y + 46, c);
    else               drawHomeIcon(ICON[i], x + HOME_W / 2, y + 46, c);
    lcd.setTextDatum(middle_center);
    lcd.setTextSize(2);
    lcd.setTextColor(c, TFT_BLACK);
    lcd.drawString(NAMES[i], x + HOME_W / 2, y + 88);
  }
  drawHomeCounts();
  drawHomeStatus();
}

static volatile uint32_t tlsPsramCount = 0;             // PSRAM'e düşen TLS tamponu (açılıştan beri)
static volatile uint32_t tlsPsramBlock = 0;             // o anda en büyük iç bellek bloğu

// ---------- Sistem Teşhis Sayfası (HOME > SETTINGS > SYS INFO) ----------
static const char* resetReasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:  return "POWERON";
    case ESP_RST_EXT:      return "EXT";
    case ESP_RST_SW:       return "SW_RESET";
    case ESP_RST_PANIC:    return "PANIC";
    case ESP_RST_INT_WDT:  return "INT_WDT";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_WDT:      return "WDT";
    case ESP_RST_DEEPSLEEP:return "DEEPSLEEP";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_SDIO:     return "SDIO";
    default:               return "OTHER";
  }
}

static void drawSysInfoBody() {
  char buf[80];
  const uint32_t upS = millis() / 1000UL;
  const uint32_t d = upS / 86400UL, h = (upS % 86400UL) / 3600UL, m = (upS % 3600UL) / 60UL, s = upS % 60UL;
  const size_t intFree = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  const size_t intMin  = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
  const size_t dmaBlk  = heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
  const size_t psFree  = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  const size_t psTot   = ESP.getPsramSize();
  const size_t psBlk   = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
  const uint32_t stFetch = fetchTaskHandle ? (uint32_t)uxTaskGetStackHighWaterMark(fetchTaskHandle) : 0;
  const uint32_t stAudio = audioTaskHandle ? (uint32_t)uxTaskGetStackHighWaterMark(audioTaskHandle) : 0;
  const uint32_t stAmbe  = ambeTaskHandle  ? (uint32_t)uxTaskGetStackHighWaterMark(ambeTaskHandle)  : ambeStackFree;
  size_t fsUsed = 0, fsTot = 0;
  if (fsReady) { FsLockGuard g; if (g.locked) { fsUsed = FFat.usedBytes(); fsTot = FFat.totalBytes(); } }

  auto row = [&](int idx, const char* k, const char* val, uint16_t vc) {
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

  snprintf(buf, sizeof(buf), "v%s  HW v1.%d %s", FW_VERSION, boardRev - 10, subBoard == 3 ? "SUB3 800x480" : "SUB2 480x480");
  row(0, "FIRMWARE", buf, greenBright);

  snprintf(buf, sizeof(buf), "%lud %02lu:%02lu:%02lu  RST:%s", (unsigned long)d, (unsigned long)h, (unsigned long)m, (unsigned long)s, resetReasonName(esp_reset_reason()));
  row(1, "UPTIME / RESET", buf, TFT_WHITE);

  if (WiFi.status() == WL_CONNECTED) {
    snprintf(buf, sizeof(buf), "%s  %d dBm  drops:%lu", WiFi.localIP().toString().c_str(), (int)WiFi.RSSI(), (unsigned long)wifiDrops);
    row(2, "WIFI", buf, greenBright);
  } else {
    snprintf(buf, sizeof(buf), "DISCONNECTED  drops:%lu", (unsigned long)wifiDrops);
    row(2, "WIFI", buf, uiRgb(255, 80, 80));
  }

  snprintf(buf, sizeof(buf), "%sfree %uK  min %uK  DMA blk %uK", memLow ? "LOW  " : "", (unsigned)(intFree / 1024), (unsigned)(intMin / 1024), (unsigned)(dmaBlk / 1024));
  row(3, "INT HEAP / DMA", buf, memLow ? uiRgb(255, 80, 80) : (dmaBlk < 24576 || intMin < MEM_LOW_FREE) ? (uint16_t)TFT_YELLOW : (uint16_t)TFT_WHITE);      // sarı: bu açılışta bir ara azalmış

  snprintf(buf, sizeof(buf), "free %uK / %uK  blk %uK", (unsigned)(psFree / 1024), (unsigned)(psTot / 1024), (unsigned)(psBlk / 1024));
  row(4, "PSRAM", buf, TFT_WHITE);

  snprintf(buf, sizeof(buf), "fetch:%lu  audio:%lu  ambe:%lu B", (unsigned long)stFetch, (unsigned long)stAudio, (unsigned long)stAmbe);
  row(5, "STACK HWM", buf, TFT_CYAN);

  if (fsReady && fsTot > 0) {
    snprintf(buf, sizeof(buf), "OK  %u / %u KB (%d%%)", (unsigned)(fsUsed / 1024), (unsigned)(fsTot / 1024), (int)((uint64_t)fsUsed * 100 / fsTot));
    row(6, "FFAT STORAGE", buf, greenBright);
  } else if (fsBroken) {
    row(6, "FFAT STORAGE", "BROKEN (use FACTORY RESET)", uiRgb(255, 80, 80));
  } else {
    row(6, "FFAT STORAGE", "NOT MOUNTED YET", TFT_YELLOW);
  }

  if (gpsOn) {
    snprintf(buf, sizeof(buf), "%lu bd  fix:%s  ok:%lu  err:%lu", (unsigned long)GPS_BAUD[gpsBaudIdx], gpsHasFix() ? "YES" : "NO", (unsigned long)gpsSentences, (unsigned long)gpsBad);
    row(7, "GPS / NMEA", buf, gpsHasFix() ? greenBright : (uint16_t)TFT_YELLOW);
  } else {
    row(7, "GPS / NMEA", "OFF", greenDim);
  }

  snprintf(buf, sizeof(buf), "%.30s", tzInfo);
  row(8, "TIMEZONE", buf, TFT_YELLOW);

  snprintf(buf, sizeof(buf), "TLS->PSRAM:%lu  RPT:%s (%d)", (unsigned long)tlsPsramCount, rptCustom ? "custom" : "default", rptCount);
  row(9, "SUBSYSTEMS", buf, TFT_WHITE);
}

static void drawSysInfo() {
  uiTitle("SYSTEM INFO");
  drawSysInfoBody();
  uiButton(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, "BACK", false);
}

// ---------- Ekranlar arası geçiş ve dokunma olayları ----------
static uint32_t lastFetchReqMs = 0;       // son veri isteğinin zamanı

// (Web paneli ve Web OTA kodu 80_web.ino dosyasındadır)

static void showScreen(int id) {
  if (screen == SCR_SLEEP && id != SCR_SLEEP) lastActivityMs = millis();      // başka bir yoldan uyandı
  if (id == SCR_RADAR) radarCanvasEnsure(); else radarCanvasFree();           // 5.58: radar tuvali yalnızca radar ekranında bellekte
  screen = id;
  const bool quiet = htFlashQuiet();                    // 5.59: bağlantıdan ses akarken flaşa yazma ertelenir (58_yardimci_ses.ino)
  if (settingsDirty && id != SCR_KEYBOARD && !quiet) {  // değişen NVS ayarları: ekran yeniden çizilmeden yaz
    lcd.fillScreen(TFT_BLACK);
    saveSettingsNow();
  }
  if (!quiet && msgNeedsSave()) {                       // mesajlar değişti: ekran zaten yeniden çizilecek, şimdi sakla
    lcd.fillScreen(TFT_BLACK);
    msgSave();
  }
  if (qsoDirty && id != SCR_KEYBOARD && !quiet) {       // defter değişti (dosyaya)
    lcd.fillScreen(TFT_BLACK);
    qsoSave();
  }
  if (meshStoreDue()) {                                 // MESH mesajları ve düğümleri (dosyaya)
    lcd.fillScreen(TFT_BLACK);
    meshStoreSave();
  }
  if (id == SCR_SLEEP) {                                // uyku: siyah ekran (bekleyen kayıtlar yukarıda yapıldı)
    uiTitledScreen = -1;
    lcd.fillScreen(TFT_BLACK);
    return;
  }
  // Ayar sayfalarından çıkıldıysa ve konum/menzil değiştiyse veriyi yenile
  if (dataDirty && (id == SCR_RADAR || id == SCR_LIST || id == SCR_MENU)) {
    dataDirty = false;
    fetchWanted = true;
  }
  if (id == SCR_RADAR) {                                // tuvalin tamamı yeniden kopyalanır
    if (splitScreen) { lcd.fillScreen(TFT_BLACK); drawInfoPanel(); }
    needFullPush = true;
  } else {
    if (splitScreen) lcd.fillRect(480, 0, 320, 480, TFT_BLACK);
    if (id == SCR_APRS)            drawAprsScreen(true);
  else if (id == SCR_STATION)    drawStation();
  else if (id == SCR_BEACON)     drawBeacon();
  else if (id == SCR_MESSAGES)   { msgPage = 0; drawMessages(); }
  else if (id == SCR_MSG_VIEW)   drawMessageView();
  else if (id == SCR_MSG_QUICK)  drawQuick();
  else if (id == SCR_MESH)       drawMeshScreen();
  else if (id == SCR_MESH_MSG)   drawMeshMsg();
  else if (id == SCR_MESH_NODES) drawMeshNodes();
  else if (id == SCR_MESH_FEED)  drawMeshFeed();
  else if (id == SCR_SCREEN_LED) drawScreenLed();
  else if (id == SCR_THEME)      drawTheme();
  else if (id == SCR_PROP_MENU)  drawPropMenu();
  else if (id == SCR_PROP_ALL)   drawPropAll();
  else if (id == SCR_MOON)       drawMoon();
  else if (id == SCR_PROP_INFO)  drawPropInfo();
  else if (id == SCR_SOUND)      drawSound();
  else if (id == SCR_LOG)        drawLog();
  else if (id == SCR_HAM_PREFIX) drawHamPrefix();
  else if (id == SCR_HAM_MORSE)  drawHamMorse();
  else if (id == SCR_HAM_CWRX)   drawHamCwRx();
  else if (id == SCR_APRS_WX)    drawWx();
  else if (id == SCR_SPOTS)      drawSpots();
  else if (id == SCR_SPOT)       drawSpot();
  else if (id == SCR_GPS)        drawGps();
  else if (id == SCR_GPS_SKY)    drawGpsSky();
  else if (id == SCR_HAM_EMG)    drawHamEmg();
  else if (id == SCR_HAM_OPEN)   drawHamOpen();
  else if (id == SCR_HAM_DTMF)   drawHamDtmf();
  else if (id == SCR_APRS_RF)    drawAprsRf();
  else if (id == SCR_METAR)      drawMetar();
  else if (id == SCR_METAR_LIST) drawMetarList();
  else if (id == SCR_HAM_LOS)    drawHamLos();
  else if (id == SCR_DXC)        drawDxc();
  else if (id == SCR_DXC_SPOT)   drawDxcSpot();
  else if (id == SCR_LOG_QSO)    drawLogQso();
  else if (id == SCR_WIFI)       drawWifiPage();
  else if (id == SCR_WIFI_NET)   drawWifiNet();
  else if (id == SCR_WEB)        drawWeb();
  else if (id == SCR_MESH_NODE)  drawMeshNode();
  else if (id == SCR_MESH_MAP)   drawMeshMap();
  else if (id == SCR_STATIONS)   drawStationListPage();
  else if (id == SCR_DMR)        drawDmrScreen();
  else if (id == SCR_DMR_ACCOUNT) drawAccount();
  else if (id == SCR_SAT)        drawSatScreen();
  else if (id == SCR_SAT_INFO)   drawSatInfo();
  else if (id == SCR_SAT_PASS)   drawSatPass();
  else if (id == SCR_SAT_DOPPLER) drawSatDoppler();
  else if (id == SCR_SAT_MAP)    drawSatMap();
  else if (id == SCR_RF_LINKS)   drawRfLinks();
  else if (id == SCR_APRS_NET)   drawAprsNet();
  else if (id == SCR_APRS_FRIENDS) drawFriends();
  else if (id == SCR_FORECAST)   drawForecast();
  else if (id == SCR_APRS_PROX)  drawProx();
  else if (id == SCR_IONO)       drawIono();
  else if (id == SCR_HAM_CONTEST) drawContests();
  else if (id == SCR_QUAKE)      drawQuakes();
  else if (id == SCR_DX_MENU)    drawDxMenu();
  else if (id == SCR_KEYER)      drawKeyer();
  else if (id == SCR_HELPER)     drawHelper();
  else if (id == SCR_ACCOUNTS)   drawAccounts();
  else if (id == SCR_HELPER_TEST) drawHelperTest();
  else if (id == SCR_HAM_OPEN_DET) drawOpenDetail();
  else if (id == SCR_AIR_XTRA)   drawAirXtra();
  else if (id == SCR_SONDE_TRACK) drawSondeTrack();
  else if (id == SCR_HAM_TOOLS)  drawHamTools();
  else if (id == SCR_HAM_GRID)   drawHamGrid();
  else if (id == SCR_HAM_CALC)   drawHamCalc();
  else if (id == SCR_HAM_REF)    drawHamRef();
  else if (id == SCR_SAT_PICK)   drawSatPick();
  else if (id == SCR_HOME)       drawHome();
  else if (id == SCR_COMMON)     drawCommon();
  else if (id == SCR_RESET)      drawResetPage();
  else if (id == SCR_SYSINFO)    drawSysInfo();
  else if (id == SCR_HAM)        drawHam();
  else if (id == SCR_HAM_CLOCK)  drawHamClock();
  else if (id == SCR_HAM_BEACONS) drawHamBeacons();
  else if (id == SCR_HAM_BAND)   drawBandPlan();
  else if (id == SCR_HAM_SEG)    drawBandSeg();
  else if (id == SCR_HAM_RPT)    drawRptList();
  else if (id == SCR_HAM_RPTMAP) drawRptMap();
  else if (id == SCR_HAM_RPTINFO) drawRptInfo();
  else if (id == SCR_HAM_PROP)   drawPropagation();
  else if (id == SCR_HAM_AURORA) drawAurora();
  else if (id == SCR_HAM_VHFDX)  drawVhfDx();
  else if (id == SCR_HAM_SSTV)   drawHamSstv();
  else if (id == SCR_SSTV_GAL)   drawSstvGal();
  else if (id == SCR_SSTV_VIEW)  drawSstvView();
  else if (id == SCR_SSTV_SEND)  drawSstvSend();
  else if (id == SCR_LIST)       drawListPage();
  else if (id == SCR_DETAIL)     drawDetail();
  else if (id == SCR_MENU)       drawMenu();
  else if (id == SCR_WIFI_LIST)  drawWifiList();
  else if (id == SCR_KEYBOARD)   drawKeyboard();
  else if (id == SCR_TOUCH_TEST) drawTouchTest();
  else if (id == SCR_SETTINGS)   drawSettings();
  else if (id == SCR_LOCATION)   drawLocation();
  }
}

// WiFi kurulumunu kapatır; bağlantı yoksa kayıtlı ağı arka planda denemeye devam eder
static void endWifiSetup() {
  if (!wifiSetupActive) return;
  wifiSetupActive = false;
  if (WiFi.status() != WL_CONNECTED && cfgSsid[0]) WiFi.begin(cfgSsid, cfgPass);
  wifiForgetMs = 0;
}

static void leaveWifiSetup() {
  endWifiSetup();
  if (!wifiSetupFromBoot && accReturn()) return;        // ACCOUNTS sayfasından gelindiyse oraya dön
  showScreen(wifiSetupFromBoot ? homeScreen() : SCR_COMMON);
}

// Bir moda girer ya da (MODE_HOME ile) açılış ekranına döner. Mod saklanmaz:
// cihaz her açılışta HOME ile başlar.
static void setMode(int mode) {
  appMode = (uint8_t)mode;
  settingsPage = 0;
  mapPanned = false;
  mapPeek = mapPeekNext && mode == MODE_APRS;           // röle sayfasından gelindiyse harita o röleyi ortalar
  mapPeekNext = false;
  if (mode == MODE_RADAR) invalidateData();             // eski uçak verisi bayat: yenisi istenir
  showScreen(homeScreen());
}

static void kbPress(int k) {
  const int code = kbKeyCode(k);
  if (code == KEY_NONE) return;

  if (code == KEY_OK || code == KEY_CANCEL) {
    const bool ok = (code == KEY_OK);
    if (kbPurpose == KB_RPT_NAME || kbPurpose == KB_RPT_FREQ || kbPurpose == KB_RPT_TONE) { rptKeyboardDone(ok); return; }      // elle röle ekleme
    if (kbPurpose == KB_WIFI_PASS) {
      if (ok) wifiConnectSelected(kbText);
      else    showScreen(wifiKbBack);
      return;
    }
    if (kbPurpose >= KB_GRID && kbPurpose <= KB_CALC_SWR) { toolsKeyboardDone(ok); return; }      // HAM TOOLS girişleri
    if (kbPurpose >= KB_LOG_CALL && kbPurpose <= KB_LOG_FIND) { logKeyboardDone(ok); return; }    // LOGBOOK girişleri
    if (kbPurpose == KB_PREFIX || kbPurpose == KB_MORSE_TEXT) { tools2KeyboardDone(ok); return; }  // PREFIX LOOKUP, MORSE TRAINER
    if (kbPurpose == KB_METAR) { metarKeyboardDone(ok); return; }
    if (kbPurpose == KB_LOC_ALT) { altKeyboardDone(ok); return; }
    if (kbPurpose == KB_SAT_DX) { satDxKeyboardDone(ok); return; }                                  // LOCATION > ALTITUDE
    if (kbPurpose == KB_DXC_HOST || kbPurpose == KB_DXC_WATCH) { dxcKeyboardDone(ok); return; }    // DX CLUSTER / WATCHLIST
    if (kbPurpose == KB_WIFI_SSID) {                    // gizli ağın adı: sonra şifresi sorulur
      if (ok && kbText[0]) {
        snprintf(selSsid, sizeof(selSsid), "%.32s", kbText);
        selOpen = false;
        selHidden = true;
        openKeyboard(KB_WIFI_PASS, "PASSWORD FOR", selSsid, "", 63, 0);
      } else {
        showScreen(SCR_WIFI_LIST);
      }
      return;
    }
    if (kbPurpose == KB_DMR_ID || kbPurpose == KB_DMR_PASS || kbPurpose == KB_DMR_MASTER) {    // sesli dinleme hesabı
      if (ok) {
        bool digits = kbText[0] != '\0';
        for (const char* c = kbText; *c; c++) {
          if (*c < '0' || *c > '9') digits = false;
        }
        if (kbPurpose == KB_DMR_ID) {
          const unsigned long v = strtoul(kbText, nullptr, 10);
          if (kbText[0] && (!digits || v == 0 || v > 16777215UL)) {
            kbShowError("INVALID: DIGITS ONLY");
            return;
          }
          dmrUserId = (uint32_t)v;
        } else if (kbPurpose == KB_DMR_PASS) {
          snprintf(dmrPassword, sizeof(dmrPassword), "%.32s", kbText);
        } else if (digits) {                            // yalnızca numara yazıldıysa adresi tamamla
          snprintf(dmrMaster, sizeof(dmrMaster), "%.8s.master.brandmeister.network", kbText);
        } else {
          size_t n = 0;
          for (const char* c = kbText; *c && n + 1 < sizeof(dmrMaster); c++) {
            if (*c != ' ') dmrMaster[n++] = (char)tolower((unsigned char)*c);
          }
          dmrMaster[n] = '\0';
        }
        saveSettings();
      }
      showScreen(SCR_DMR_ACCOUNT);
      return;
    }
    if (kbPurpose == KB_DMR_TG) {                       // konuşma grubu numarası (boş: satırı temizle)
      if (ok) {
        bool digits = true;
        for (const char* c = kbText; *c; c++) {
          if (*c < '0' || *c > '9') digits = false;
        }
        const unsigned long v = strtoul(kbText, nullptr, 10);
        if (!digits || (kbText[0] && (v == 0 || v > 16777215UL))) {
          kbShowError("INVALID: DIGITS ONLY, 1 .. 16777215");
          return;
        }
        dmrTg[dmrEditIdx] = (uint32_t)v;
        saveSettings();
      }
      showScreen(SCR_SETTINGS);
      return;
    }
    if (kbPurpose == KB_ADSB_URL) {                     // yerel LAN dump1090 / readsb URL'si (boş: kapat)
      if (ok) {
        char u[96] = "";
        copyTrimmed(u, sizeof(u), kbText);
        if (u[0] && strncmp(u, "http://", 7) != 0 && strncmp(u, "https://", 8) != 0) {
          kbShowError("USE http://... OR EMPTY");
          return;
        }
        if (dataMutex != nullptr) xSemaphoreTake(dataMutex, portMAX_DELAY);
        snprintf(adsbLocalUrl, sizeof(adsbLocalUrl), "%s", u);
        sourceRetryMs[SRC_LOCAL] = 0;
        if (dataMutex != nullptr) xSemaphoreGive(dataMutex);
        saveSettings();
        invalidateData();
      }
      showScreen(SCR_SETTINGS);
      return;
    }
    if (kbPurpose == KB_SAT_CATNR) {                    // kullanıcı özel NORAD CATNR yuvası (boş: kapat)
      if (ok) {
        bool digits = true;
        for (const char* c = kbText; *c; c++) if (*c < '0' || *c > '9') digits = false;
        const unsigned long v = strtoul(kbText, nullptr, 10);
        if (!digits || (kbText[0] && (v == 0 || v > 999999UL))) {
          kbShowError("INVALID: 1 .. 999999 OR EMPTY");
          return;
        }
        const int c = satEditCustIdx;
        if (satCustom[c].catnr != (uint32_t)v) {
          satCustom[c].catnr = (uint32_t)v;
          satCustom[c].name[0] = '\0';
          const int slot = SAT_FIXED_COUNT + c;
          satHaveMask &= (uint16_t)~(1u << slot);
          if (v != 0) satEnabled |= (uint16_t)(1u << slot);
          satSyncTable();
          satFetchedUnix = 0;
          satRetryUnix = 0;
          satAttemptMagic = 0;
          satPassesUnix = 0;
        }
        saveSettings();
      }
      showScreen(SCR_SETTINGS);
      return;
    }
    if (kbPurpose == KB_QUICK_CALL || kbPurpose == KB_QUICK_PREFIX || kbPurpose == KB_QUICK_TEXT) { quickKeyboardDone(ok); return; }
    if (kbPurpose == KB_FRIEND) { friendKeyboardDone(ok); return; }                       // 74_arkadas.ino
    if (kbPurpose == KB_KEYER) { keyerKeyboardDone(ok); return; }                         // 56_keyer.ino
    if ((kbPurpose >= KB_MESH_HOST && kbPurpose <= KB_MESH_CHAN) || kbPurpose == KB_MESH_PORT || kbPurpose == KB_MESH_PSK) { meshKeyboardDone(ok); return; }
    if (kbPurpose == KB_APRS_SERVER || kbPurpose == KB_APRS_PORT) {
      if (ok) {
        if (kbPurpose == KB_APRS_SERVER) {
          char s[48] = "";
          copyTrimmed(s, sizeof(s), kbText);
          snprintf(aprsServer, sizeof(aprsServer), "%s", s[0] ? s : APRS_SERVER);
        } else {
          bool digits = true;
          for (const char* c = kbText; *c; c++) if (*c < '0' || *c > '9') digits = false;
          const unsigned long v = kbText[0] ? strtoul(kbText, nullptr, 10) : (unsigned long)APRS_PORT;
          if (!digits || v < 1 || v > 65535UL) {
            kbShowError("INVALID PORT: 1 .. 65535");
            return;
          }
          aprsPort = (uint16_t)v;
        }
        saveSettings();
        if (aprsState == APRS_ONLINE) {
          aprsClient.stop();
          aprsState = APRS_OFF;
          aprsNextTryMs = millis();
        }
      }
      showScreen(SCR_SETTINGS);
      return;
    }
    if (kbPurpose == KB_MESH_TEXT) { if (ok && kbText[0]) meshSendText(kbText); showScreen(SCR_MESH); return; }
    if (kbPurpose == KB_MSG_TO) {                       // alıcı yazıldı: sıra metinde
      if (!ok) { quickMode = 0; showScreen(SCR_MSG_QUICK); return; }
      if (!normalizeCallsign(kbText)) {
        kbShowError("INVALID: e.g. TA1ABC or TA1ABC-7");
        return;
      }
      composeMessage(kbText);
      return;
    }
    if (kbPurpose == KB_MSG_TEXT) {                     // metin yazıldı: gönderilmek üzere sıraya koy
      if (ok && kbText[0]) msgSend(msgTo, kbText);
      showScreen(SCR_MESSAGES);
      return;
    }
    if (kbPurpose == KB_BCN_COMMENT || kbPurpose == KB_BCN_STATUS) {       // bunlar boş bırakılabilir
      if (ok) {
        if (kbPurpose == KB_BCN_COMMENT) aprsCleanText(beaconComment, sizeof(beaconComment), kbText);
        else                             aprsCleanText(beaconStatus, sizeof(beaconStatus), kbText);
        if (!beaconSent) beaconNotBeforeMs = millis() + 30000;
        saveSettings();
      }
      showScreen(SCR_BEACON);
      return;
    }
    // Konum alanları. Boş bırakılıp OK denirse değer değişmez.
    if (ok && kbText[0]) {
      if (kbPurpose == KB_LOC_NAME) {
        snprintf(homeName, sizeof(homeName), "%.16s", kbText);
      } else if (kbPurpose == KB_CALLSIGN) {
        // Çağrı işareti: 3-9 karakter, harf / rakam / tire (ör. TA1ABC ya da TA1ABC-7)
        if (!normalizeCallsign(kbText)) {
          kbShowError("INVALID: e.g. TA1ABC or TA1ABC-7");
          return;
        }
        snprintf(cfgCall, sizeof(cfgCall), "%.9s", kbText);
      } else {
        const bool isLat = (kbPurpose == KB_LOC_LAT);
        double v = 0;
        if (!parseCoordinate(kbText, isLat ? 90.0 : 180.0, v)) {
          kbShowError(isLat ? "INVALID: USE -90 .. 90" : "INVALID: USE -180 .. 180");
          return;                         // klavyede kal, düzeltilsin
        }
        applyLocation(isLat ? v : homeLat, isLat ? homeLon : v);
      }
      saveSettings();
      if (kbPurpose != KB_CALLSIGN) wifiNetLocSync();   // bağlı ağ konumu hatırlıyorsa o da güncellenir
    }
    showScreen(kbPurpose == KB_CALLSIGN ? SCR_ACCOUNTS : SCR_LOCATION);    // açıldığı sayfaya dön (5.56: çağrı işareti ACCOUNTS sayfasından girilir)
    return;
  }
  if (code == KEY_SHIFT) { kbMode ^= 1; drawAllKeys(); return; }               // 0<->1, 2<->3
  if (code == KEY_MODE)  { kbMode = (kbMode < 2) ? 2 : 0; drawAllKeys(); return; }

  const int len = (int)strlen(kbText);
  if (code == KEY_DEL) {
    if (len > 0) kbText[len - 1] = '\0';
  } else if (len < kbMaxLen) {
    kbText[len] = (char)code;
    kbText[len + 1] = '\0';
  }
  kbDrawText();

  if (kbFlashKey >= 0 && kbFlashKey != k) kbDrawKey(kbFlashKey, false);
  kbDrawKey(k, true);                     // basılan tuş kısa süre parlak görünür
  kbFlashKey = k;
  kbFlashUntil = millis() + 120;
}

static void wifiListTap(int x, int y) {
  if (inRect(x, y, 12, WL_BTN_Y, 132, WL_BTN_H)) {              // RESCAN
    wifiScan();
    drawWifiList();
  } else if (inRect(x, y, 152, WL_BTN_Y, 84, WL_BTN_H)) {       // <
    if (scanPage > 0) { scanPage--; drawWifiList(); }
  } else if (inRect(x, y, 244, WL_BTN_Y, 84, WL_BTN_H)) {       // >
    if ((scanPage + 1) * WL_ROWS < scanCount + 1) { scanPage++; drawWifiList(); }
  } else if (inRect(x, y, 336, WL_BTN_Y, 132, WL_BTN_H)) {      // BACK
    if (wifiNetCount > 0 && !wifiSetupFromBoot) showScreen(SCR_WIFI);      // kayıtlı ağlar sayfasına
    else                                        leaveWifiSetup();
  } else {
    for (int r = 0; r < WL_ROWS; r++) {
      const int i = scanPage * WL_ROWS + r;
      if (i > scanCount) break;
      if (!inRect(x, y, 12, WL_ROW_Y0 + r * WL_ROW_H, 456, WL_ROW_H - 6)) continue;
      wifiKbBack = SCR_WIFI_LIST;
      if (i == scanCount) {                             // gizli ağ: önce adı
        openKeyboard(KB_WIFI_SSID, "NETWORK NAME", "exact name of the hidden network", "", 32, 0);
        break;
      }
      snprintf(selSsid, sizeof(selSsid), "%s", scanSsid[i]);
      selOpen = scanOpen[i];
      selHidden = false;
      if (selOpen) {
        wifiConnectSelected("");
      } else {
        // Kayıtlı ağ seçildiyse eski şifre hazır gelir
        const int known = wifiNetFind(selSsid);
        openKeyboard(KB_WIFI_PASS, "PASSWORD FOR", selSsid, known >= 0 ? wifiNets[known].pass : "", 63, 0);
      }
      break;
    }
  }
}

static void settingTap(int row) {
  if (appMode == MODE_MESH) {
    char pbuf[12];
    if (row == MSET_HOST)      openKeyboard(KB_MESH_HOST, "MQTT SERVER", "address, e.g. " MESH_DEFAULT_HOST, meshHost, 39, 0);
    else if (row == MSET_PORT) {
      snprintf(pbuf, sizeof(pbuf), "%u", (unsigned)meshPort);
      openKeyboard(KB_MESH_PORT, "MQTT PORT", "1883 plain, 8883 TLS (1..65535)", pbuf, 5, 2);
    } else if (row == MSET_TLS) {
      meshTls = !meshTls;
      if (meshTls && meshPort == 1883) meshPort = 8883;
      else if (!meshTls && meshPort == 8883) meshPort = 1883;
      lcd.fillScreen(TFT_BLACK);
      Preferences prefs;
      prefs.begin("airradar", false);
      prefs.putUChar("mtls", meshTls ? 1 : 0);
      prefs.putUShort("mport", meshPort);
      prefs.end();
      meshRequestReconnect();
      drawSettings();
    } else if (row == MSET_USER) openKeyboard(KB_MESH_USER, "USER NAME", "empty = anonymous broker", meshUser, 31, 0);
    else if (row == MSET_PASS) openKeyboard(KB_MESH_PASS, "PASSWORD", "empty = none", "", 39, 0);
    else if (row == MSET_ROOT) openKeyboard(KB_MESH_ROOT, "ROOT TOPIC", "usually " MESH_DEFAULT_ROOT, meshRoot, 23, 0);
    else if (row == MSET_CHAN) openKeyboard(KB_MESH_CHAN, "CHANNEL NAME", "e.g. " MESH_DEFAULT_CHAN " or LongFast", meshChan, 13, 0);
    else if (row == MSET_PSK_MODE) {                    // hızlı geçiş: NONE <-> AQ== (varsayılan AES-128)
      if (meshPsk[0] == '\0') snprintf(meshPsk, sizeof(meshPsk), "AQ==");
      else                    meshPsk[0] = '\0';
      lcd.fillScreen(TFT_BLACK);
      Preferences prefs;
      prefs.begin("airradar", false);
      prefs.putString("mpsk", meshPsk);
      prefs.end();
      drawSettings();
    } else if (row == MSET_PSK) {
      openKeyboard(KB_MESH_PSK, "CHANNEL PSK", "empty=none, AQ== default, or Base64", meshPsk, 47, 0);
    } else if (row == MSET_BG) {
      bgMesh = bgMesh ? 0 : 1;
      bgSave();
      drawSettingRow(row);
    } else {                                            // MSET_POS: kapalı -> yaklaşık -> tam -> kapalı
      meshPosMode = (uint8_t)((meshPosMode + 1) % 3);
      meshSavePosMode();
      drawSettingRow(row);
    }
    return;
  }
  if (appMode == MODE_SAT) {                            // uydu modunun satırları
    if (row == SSET_SATS) { satPickPage = 0; showScreen(SCR_SAT_PICK); return; }
    if (row == SSET_CUST1 || row == SSET_CUST2) {
      char prompt[24], now[16] = "";
      satEditCustIdx = row - SSET_CUST1;
      snprintf(prompt, sizeof(prompt), "CUSTOM SAT %d CATNR", satEditCustIdx + 1);
      if (satCustom[satEditCustIdx].catnr) snprintf(now, sizeof(now), "%lu", (unsigned long)satCustom[satEditCustIdx].catnr);
      openKeyboard(KB_SAT_CATNR, prompt, "NORAD ID (e.g. 43700), empty = off", now, 6, 2);
      return;
    }
    if (row == SSET_MINEL)       satMinElIdx = (uint8_t)((satMinElIdx + 1) % SAT_MIN_EL_STEPS);
    else if (row == SSET_ALARM)  satAlarmIdx = (uint8_t)((satAlarmIdx + 1) % SAT_ALARM_STEPS);
    else                         satDopStepIdx = (uint8_t)((satDopStepIdx + 1) % DOP_MODES);
    saveSettings();
    drawSettingRow(row);
    return;
  }
  if (appMode == MODE_DMR) {                            // DMR modunun satırları
    if (row == DSET_ACCOUNT) {
      showScreen(SCR_DMR_ACCOUNT);
    } else if (row == DSET_TURKEY) {
      dmrTurkey = !dmrTurkey;
      saveSettings();
      drawSettingRow(row);
    } else {                                            // grup numarası klavyeden
      char prompt[24], now[24];
      dmrEditIdx = row - DSET_TG1;
      snprintf(prompt, sizeof(prompt), "TALKGROUP %d", dmrEditIdx + 1);
      if (dmrTg[dmrEditIdx]) snprintf(now, sizeof(now), "%lu", (unsigned long)dmrTg[dmrEditIdx]);
      else                   now[0] = '\0';
      openKeyboard(KB_DMR_TG, prompt, "number; empty = none", now, 8, 2);
    }
    return;
  }
  if (appMode == MODE_APRS) {                           // APRS modunun satırları
    char pbuf[12];
    switch (row) {
      case ASET_BEACON:
        showScreen(SCR_BEACON);
        return;
      case ASET_SERVER:
        openKeyboard(KB_APRS_SERVER, "APRS-IS SERVER", "empty = " "rotate.aprs2.net", aprsServer, 47, 0);
        return;
      case ASET_PORT:
        snprintf(pbuf, sizeof(pbuf), "%u", (unsigned)aprsPort);
        openKeyboard(KB_APRS_PORT, "APRS-IS PORT", "default 14580 (1..65535)", pbuf, 5, 2);
        return;
      case ASET_BRIGHT: mapDimIdx = (uint8_t)((mapDimIdx + 1) & 3);     break;
      case ASET_BG:     bgAprs = bgAprs ? 0 : 1; bgSave(); drawSettingRow(row); return;
      case ASET_CLEARMSG:
      case ASET_MAPCACHE: {
        const int k = row == ASET_CLEARMSG ? 0 : 1;
        if (aprsConfirmMs[k] && millis() - aprsConfirmMs[k] < 5000) {   // ikinci dokunuş: sil
          aprsConfirmMs[k] = 0;
          if (k == 0) aprsClearMessages(); else aprsClearMapCache();
          showScreen(SCR_SETTINGS);
        } else {
          aprsConfirmMs[k] = millis() ? millis() : 1;
          drawSettingRow(row);
        }
        return;
      }
      case ASET_LABELS: aprsLabels = !aprsLabels;                       break;
      case ASET_LINKS:  rfLinksMap = !rfLinksMap;                       break;
      default:          aprsKeepIdx = (uint8_t)((aprsKeepIdx + 1) & 3); break;
    }
    saveSettings();
    drawSettingRow(row);
    return;
  }
  switch (row) {                                        // uçak radarının satırları
    case SET_RANGE:     applyRange((rangeIdx + 1) % RANGE_STEPS, unitDist);  break;
    case SET_LABELS:    labelMode = (uint8_t)((labelMode + 1) % 3);          break;
    case SET_TRAILS:    showTrails = !showTrails;                            break;
    case SET_MOTION:    smoothMotion = !smoothMotion;                        break;
    case SET_FILTER:    radarFilter = (uint8_t)((radarFilter + 1) % RFILT_COUNT); needFullPush = true; drawSettingRow(row); return;
    default:            openKeyboard(KB_ADSB_URL, "LOCAL ADS-B URL", "e.g. http://192.168.1.50/data/aircraft.json", adsbLocalUrl, 95, 0); return;
  }
  saveSettings();
  drawSettingRow(row);
}

// Ortak ayarlar sayfasında bir satıra dokunuldu
static void commonTap(int row) {
  char now[40];
  switch (row) {
    case CSET_WIFI:
      enterWifiSetup(false);
      return;
    case CSET_LOCATION:
      showScreen(SCR_LOCATION);
      return;
    case CSET_CALLSIGN:                                   // 5.56: kutu artık ACCOUNTS sayfasını açar (59_hesaplar.ino); çağrı işareti oradaki ilk satır
      showScreen(SCR_ACCOUNTS);
      return;
    case CSET_UNITS: {
      const int next = (unitPreset() + 1) % UNIT_PRESETS;
      // Mesafe birimi değişiyorsa radarın menzili de değişir ve veri yenilenir
      if (UNIT_PRESET[next][0] != unitDist) applyRange(rangeIdx, UNIT_PRESET[next][0]);
      unitAlt = UNIT_PRESET[next][1];
      unitSpd = UNIT_PRESET[next][2];
      saveSettings();
      drawCommonRow(row);
      return;
    }
    case CSET_TZ: {
      const int cur = tzPresetIndex();
      const int next = (cur + 1) % TZ_PRESET_COUNT;
      applyTimezone(TZ_PRESETS[next].posix);
      saveSettings();
      drawCommonRow(row);
      return;
    }
    case CSET_TOUCH:
      showScreen(SCR_SCREEN_LED);
      return;
    default:
      showScreen(SCR_SOUND);
      return;
  }
}

static void handleTap(int x, int y) {
  sndKeyClick();
  switch (screen) {
    case SCR_RADAR: {
      if (splitScreen && x >= 480) {      // SUB3 800x480: sağ panel dokunuşu menüyü açar
        showScreen(SCR_MENU);
        break;
      }
      if (x < 170 && y < 74) {            // sol üst durum alanı: hızlı filtre (ALL/MIL/EMG/LOW/HI)
        radarFilter = (uint8_t)((radarFilter + 1) % RFILT_COUNT);
        needFullPush = true;
        if (splitScreen) drawAircraftList();
        break;
      }
      const int i = planeAt(x, y);        // bir uçağa dokunulduysa ayrıntısı, yoksa liste/menü
      if (i >= 0) openDetail(i, true);
      else        showScreen(splitScreen ? SCR_MENU : SCR_LIST);
      break;
    }

    case SCR_LIST:
      if (y < LIST_ROW_Y0 - 4) {                                  // üst çubuk
        if (x < LB_RADAR_X + LB_RADAR_W + 4)      showScreen(SCR_RADAR);
        else if (x >= LB_MENU_X - 4)              showScreen(SCR_MENU);
        else if (x < LB_PREV_X + LB_PREV_W + 20)  { if (listPage > 0) { listPage--; drawListRows(); } }
        else if (x >= LB_NEXT_X - 20)             { if (listPage + 1 < listPageCount()) { listPage++; drawListRows(); } }
      } else if (y < LIST_ROW_Y0 + LIST_ROWS * LIST_ROW_H) {      // bir satır: ayrıntıyı aç
        const int k = listPage * LIST_ROWS + (y - LIST_ROW_Y0) / LIST_ROW_H;
        if (y >= LIST_ROW_Y0 && k < listCount) openDetail(listOrder[k], false);
      } else {
        showScreen(SCR_RADAR);                                    // alt bölüm: radara dön
      }
      break;

    case SCR_DETAIL:
      if (inRect(x, y, DET_BACK_X, DET_BTN_Y, DET_BACK_W, DET_BTN_H)) {
        showScreen(detailFromRadar ? SCR_RADAR : SCR_LIST);
      } else if (inRect(x, y, DET_TRACK_X, DET_BTN_Y, DET_TRACK_W, DET_BTN_H)) {
        if (strcmp(trackHex, selPlane.hex) == 0) trackHex[0] = '\0';           // izlemeyi bırak
        else snprintf(trackHex, sizeof(trackHex), "%s", selPlane.hex);
        findTrackedPlane();
        drawDetailButtons();
      }
      break;

    case SCR_HOME:
      for (int i = 0; i < HOME_TILES; i++) {
        if (!inRect(x, y, homeTileX(i), homeTileY(i), HOME_W, HOME_H)) continue;
        if (i == HT_SETTINGS)  showScreen(SCR_COMMON);
        else if (i == HT_HAM)  showScreen(SCR_HAM);
        else if (i == HT_CLOCK) showScreen(SCR_HAM_CLOCK);
        else if (i == HT_MESH) setMode(MODE_MESH);
        else if (i <= HT_SAT)  setMode(i);              // (boş kutular bir şey yapmaz)
        break;
      }
      if (y >= 444 && y < 466) {                        // 5.49: alt satırdaki uyarıya dokununca ilgili sayfa açılır
        char hl[96];
        if (fcStormNow(nullptr))               stationWeather(SCR_HOME);      // yıldırım: hava sayfası (76_hava.ino)
        else if (memLow)                       showScreen(SCR_SYSINFO);       // iç bellek az
        else if (qkHomeLine(hl, sizeof(hl)))   showScreen(SCR_QUAKE);         // deprem (61_deprem.ino)
        else if (stTrackedIndex() >= 0)        { setMode(MODE_RADAR); stOpenTracked(); }   // izlenen balon: TRACK sayfası (67_balon_takip.ino)
      }
      break;

    case SCR_HAM:
    case SCR_HAM_TOOLS:
    case SCR_HAM_GRID:
    case SCR_HAM_CALC:
    case SCR_HAM_REF:
    case SCR_HAM_CLOCK:
    case SCR_HAM_BEACONS:
    case SCR_HAM_BAND:
    case SCR_HAM_SEG:
      hamTap(x, y);
      break;

    case SCR_HAM_EMG:
      hamEmgTap(x, y);
      break;

    case SCR_HAM_RPT:
    case SCR_HAM_RPTMAP:
    case SCR_HAM_RPTINFO:
      rptTap(x, y);
      break;

    case SCR_LOG:
    case SCR_LOG_QSO:
      logTap(x, y);
      break;

    case SCR_HAM_PREFIX:
    case SCR_HAM_MORSE:
    case SCR_HAM_CWRX:
      tools2Tap(x, y);
      break;

    case SCR_HAM_PROP:
      propTap(x, y);
      break;

    case SCR_HAM_AURORA:
      auroraTap(x, y);
      break;

    case SCR_HAM_VHFDX:
      vhfTap(x, y);
      break;

    case SCR_HAM_SSTV:
      sstvTap(x, y);
      break;

    case SCR_SSTV_GAL:
      sstvGalTap(x, y);
      break;

    case SCR_SSTV_VIEW:
      sstvViewTap(x, y);
      break;

    case SCR_SSTV_SEND:
      sstvSendTap(x, y);
      break;

    case SCR_HAM_OPEN:
      openTap(x, y);
      break;

    case SCR_HAM_DTMF:
      dtmfTap(x, y);
      break;

    case SCR_APRS_RF:
      aprsRfTap(x, y);
      break;

    case SCR_METAR:
      metarTap(x, y);
      break;

    case SCR_METAR_LIST:
      metarListTap(x, y);
      break;

    case SCR_HAM_LOS:
      losTap(x, y);
      break;

    case SCR_DXC:
    case SCR_DXC_SPOT:
      dxcTap(x, y);
      break;

    case SCR_COMMON:
      if (inRect(x, y, CBTN_BACK_X, CBTN_Y, CBTN_W, CBTN_H)) {
        showScreen(SCR_HOME);
        break;
      }
      if (inRect(x, y, CBTN_INFO_X, CBTN_Y, CBTN_SIDE_W, CBTN_H)) { showScreen(SCR_SYSINFO); break; }
      if (inRect(x, y, CBTN_RST_X, CBTN_Y, CBTN_SIDE_W, CBTN_H)) {
        showScreen(SCR_RESET);
        break;
      }
      commonTilesTap(x, y);
      break;

    case SCR_SYSINFO:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) showScreen(SCR_COMMON);
      break;

    case SCR_THEME:
      themeTap(x, y);
      break;

    case SCR_PROP_MENU:
      propMenuTap(x, y);
      break;

    case SCR_PROP_ALL:
      propAllTap(x, y);
      break;

    case SCR_MOON:
      moonTap(x, y);
      break;

    case SCR_PROP_INFO:
      propInfoTap(x, y);
      break;

    case SCR_SCREEN_LED:
      if (inRect(x, y, XSET_BACK_X, SET_BACK_Y, XSET_BTN_W, SET_BACK_H)) { showScreen(SCR_COMMON); break; }
      if (inRect(x, y, XSET_THEME_X, SET_BACK_Y, XSET_BTN_W, SET_BACK_H)) { showScreen(SCR_THEME); break; }
      for (int i = 0; i < XSET_ROWS; i++) {
        if (inRect(x, y, SET_X, SET_Y0 + i * SET_DY, SET_W, SET_H)) { screenLedTap(i); break; }
      }
      break;

    case SCR_SOUND:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { showScreen(SCR_COMMON); break; }
      for (int i = 0; i < NSET_ROWS; i++) {
        if (inRect(x, y, SET_X, SET_Y0 + i * SET_DY, SET_W, SET_H)) { soundTap(i); break; }
      }
      break;

    case SCR_RESET:
      if (inRect(x, y, RST_CANCEL_X, RST_BTN_Y, RST_BTN_W, RST_BTN_H))      showScreen(SCR_COMMON);
      else if (inRect(x, y, RST_ERASE_X, RST_BTN_Y, RST_BTN_W, RST_BTN_H)) factoryReset();
      break;

    case SCR_MENU: {
      int ids[6];
      const int n = menuItems(ids);
      const int hit = menuTileAt(x, y);
      for (int i = 0; i < n; i++) {
        if (i != hit) continue;
        if (ids[i] == MI_HOME)          setMode(MODE_HOME);
        else if (ids[i] == MI_SETTINGS) { settingsPage = 0; showScreen(SCR_SETTINGS); }
        else if (ids[i] == MI_MESSAGES) showScreen(SCR_MESSAGES);
        else if (ids[i] == MI_PACKETS)  { meshFeedPage = 0; showScreen(SCR_MESH_FEED); }
        else if (ids[i] == MI_METAR)    showScreen(SCR_METAR_LIST);
        else if (ids[i] == MI_XTRA)     showScreen(SCR_AIR_XTRA);
        else if (ids[i] == MI_AFSK)     showScreen(SCR_APRS_RF);
        else if (ids[i] == MI_RFLINKS)  aprsNetOpen();           // NETWORK: RF LINKS ve öteki ağ sayfaları (73_aprs_ag.ino)
        else                            showScreen(homeScreen());
        break;
      }
      break;
    }

    case SCR_APRS:
      if (y < LB_Y + LB_H + 8) {                                  // üst çubuk
        if (x < LB_RADAR_X + LB_RADAR_W + 4) {
          setMode(MODE_HOME);
        } else if (x >= LB_MENU_X - 4) {
          showScreen(SCR_MENU);
        } else if (x < LB_PREV_X + LB_PREV_W + 4) {               // uzaklaş
          if (mapZoom > MAP_ZOOM_MIN) { mapZoom--; lcd.fillScreen(TFT_BLACK); saveSettings(); drawAprsScreen(false); }
        } else if (x >= LB_NEXT_X - 4) {                          // yakınlaş
          if (mapZoom < MAP_ZOOM_MAX) { mapZoom++; lcd.fillScreen(TFT_BLACK); saveSettings(); drawAprsScreen(false); }
        } else {                                                  // ortadaki yazı: parlaklık
          mapDimIdx = (uint8_t)((mapDimIdx + 1) & 3);
          lcd.fillScreen(TFT_BLACK);                              // ayar flaşa yazılırken ekran bozulmasın
          saveSettings();
          drawAprsScreen(false);
        }
      } else if (inRect(x, y, MAPB_LIST_X, MAPB_Y, MAPB_LIST_W, MAPB_H)) {
        showScreen(SCR_STATIONS);                                 // istasyon listesi
      } else if (inRect(x, y, MAPB_MSG_X, MAPB_Y, MAPB_MSG_W, MAPB_H) ||
                 (msgUnread() > 0 && inRect(x, y, MSG_BAN_X, MSG_BAN_Y, MSG_BAN_W, MSG_BAN_H))) {
        showScreen(SCR_MESSAGES);                                 // zarf düğmesi ya da yeni mesaj şeridi
      } else if ((mapPanned || mapPeek) && inRect(x, y, MAPB_CTR_X, MAPB_Y, MAPB_CTR_W, MAPB_H)) {
        mapPanned = false;                                        // kendi konumuna dön (recenter)
        mapPeek = false;
        drawAprsScreen(false);
      } else if (inRect(x, y, 212, 56, 56, 36)) {                 // KUZEY kaydır
        mapPanBy(0, -MAP_PAN_STEP);
        drawAprsScreen(false);
      } else if (inRect(x, y, 212, 336, 56, 36)) {                // GÜNEY kaydır
        mapPanBy(0, MAP_PAN_STEP);
        drawAprsScreen(false);
      } else if (inRect(x, y, 0, 196, 36, 56)) {                  // BATI kaydır
        mapPanBy(-MAP_PAN_STEP, 0);
        drawAprsScreen(false);
      } else if (inRect(x, y, 444, 196, 36, 56)) {                // DOĞU kaydır
        mapPanBy(MAP_PAN_STEP, 0);
        drawAprsScreen(false);
      } else {                                                    // haritada bir istasyon veya kenar kaydırma
        const int i = aprsStationAt(x, y);
        if (i >= 0) {
          selStation = stations[i];
          stationFromList = false;
          showScreen(SCR_STATION);
        } else if (y >= 58 && y < 372) {                          // kenara dokunarak kaydır
          int dx = 0, dy = 0;
          if (y < 86)       dy = -MAP_PAN_STEP;
          else if (y > 342) dy =  MAP_PAN_STEP;
          if (x < 34)       dx = -MAP_PAN_STEP;
          else if (x > 446) dx =  MAP_PAN_STEP;
          if (dx != 0 || dy != 0) {
            mapPanBy(dx, dy);
            drawAprsScreen(false);
          }
        }
      }
      break;

    case SCR_APRS_WX:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) showScreen(SCR_STATION);
      break;

    case SCR_SPOTS:
    case SCR_SPOT:
      potaTap(x, y);
      break;

    case SCR_GPS:
      gpsTap(x, y);
      break;

    case SCR_GPS_SKY:
      gpsSkyTap(x, y);
      break;

    case SCR_STATION:
      if (aprsXStationTap(x, y)) break;                   // TELEMETRY satırı (73_aprs_ag.ino)
      if (selStation.hasWx) {                             // hava istasyonu: MESSAGE (nesne değilse) | GRAPH | BACK
        const int n = selStation.isObject ? 2 : 3;
        for (int k = 0; k < n; k++) {
          if (!inRect(x, y, stnBtnX(k, n), DET_BTN_Y, stnBtnW(n), DET_BTN_H)) continue;
          const char* name = stnBtnName(k, n);
          if (name[0] == 'M')      composeMessage(selStation.name);
          else if (name[0] == 'G') showScreen(SCR_APRS_WX);
          else                     showScreen(stationFromList ? SCR_STATIONS : SCR_APRS);
          break;
        }
        break;
      }
      if (selStation.isObject) {
        if (inRect(x, y, 150, DET_BTN_Y, 180, DET_BTN_H)) showScreen(stationFromList ? SCR_STATIONS : SCR_APRS);
      } else if (inRect(x, y, DET_TRACK_X, DET_BTN_Y, DET_TRACK_W, DET_BTN_H)) {
        showScreen(stationFromList ? SCR_STATIONS : SCR_APRS);
      } else if (inRect(x, y, DET_BACK_X, DET_BTN_Y, DET_BACK_W, DET_BTN_H)) {
        composeMessage(selStation.name);
      }
      break;

    case SCR_SAT:
    case SCR_SAT_INFO:
    case SCR_SAT_PASS:
    case SCR_SAT_PICK:
    case SCR_SAT_DOPPLER:
      satTap(x, y);
      break;

    case SCR_SAT_MAP:
      satMapTap(x, y);
      break;

    case SCR_RF_LINKS:
      rfLinksTap(x, y);
      break;

    case SCR_APRS_NET:
      aprsNetTap(x, y);
      break;

    case SCR_APRS_FRIENDS:
      friendTap(x, y);                                    // 74_arkadas.ino
      break;

    case SCR_FORECAST:
      forecastTap(x, y);                                  // 76_hava.ino
      break;

    case SCR_APRS_PROX:
      proxTap(x, y);                                      // 77_yakinlik.ino
      break;

    case SCR_HAM_OPEN_DET:
      openDetTap(x, y);
      break;

    case SCR_AIR_XTRA:
      airXtraTap(x, y);
      break;

    case SCR_SONDE_TRACK:
      sondeTrackTap(x, y);
      break;

    case SCR_HAM_CONTEST:
      contestTap(x, y);                                   // 63_yarismalar.ino
      break;
    case SCR_DX_MENU:
      dxMenuTap(x, y);
      break;

    case SCR_KEYER:
      keyerTap(x, y);
      break;

    case SCR_HELPER:
      helperTap(x, y);
      break;

    case SCR_ACCOUNTS:
      accountsTap(x, y);
      break;

    case SCR_HELPER_TEST:
      helperTestTap(x, y);
      break;

    case SCR_QUAKE:
      quakeTap(x, y);                                     // 61_deprem.ino
      break;
    case SCR_IONO:
      ionoTap(x, y);                                      // 71_iyonosonda.ino
      break;

    case SCR_DMR_ACCOUNT:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) {
        if (accReturn()) break;                         // ACCOUNTS sayfasından gelindiyse oraya dön
        showScreen(SCR_SETTINGS);
      } else if (inRect(x, y, SET_X, SET_Y0 + ACC_ID * SET_DY, SET_W, SET_H)) {
        char now[16] = "";
        if (dmrUserId) snprintf(now, sizeof(now), "%lu", (unsigned long)dmrUserId);
        openKeyboard(KB_DMR_ID, "DMR ID", "your BrandMeister DMR ID", now, 8, 2);
      } else if (inRect(x, y, SET_X, SET_Y0 + ACC_PASS * SET_DY, SET_W, SET_H)) {
        openKeyboard(KB_DMR_PASS, "HOTSPOT PASSWORD", "from SelfCare; kept on this device", "", 32, 0);
      } else if (inRect(x, y, SET_X, SET_Y0 + ACC_MASTER * SET_DY, SET_W, SET_H)) {
        openKeyboard(KB_DMR_MASTER, "MASTER", "number (4 digits) or full address", dmrMaster, 44, 2);
      }
      break;

    case SCR_DMR:
      if (inRect(x, y, LB_MENU_X, LB_Y, LB_MENU_W, LB_H))                showScreen(SCR_MENU);
      else if (inRect(x, y, DMR_PG_PREV_X - 4, DMR_PG_Y - 6, DMR_PG_W + 8, DMR_PG_H + 10)) { if (dmrPage > 0) { dmrPage--; drawDmrList(); } }
      else if (inRect(x, y, DMR_PG_NEXT_X - 4, DMR_PG_Y - 6, DMR_PG_W + 8, DMR_PG_H + 10)) { if ((dmrPage + 1) * DMR_ROWS < dmrCallCount) { dmrPage++; drawDmrList(); } }
      else if (y >= DMR_LIST_Y && y < DMR_LIST_Y + DMR_ROWS * DMR_ROW_H) {         // satır: o satırın grubu dinlenir
        const int idx = dmrPage * DMR_ROWS + (y - DMR_LIST_Y) / DMR_ROW_H;
        if (idx < dmrCallCount && dmrCalls[idx].tg != 0 && dmrCalls[idx].tg != dmrListenTg) {
          dmrListenTg = dmrCalls[idx].tg;
          Serial.printf("DMR: dinlenen grup TG %lu\n", (unsigned long)dmrListenTg);
          otTalker[0] = '\0';
          otTalkSrc = 0;
          otTalkDst = 0;
          otIgnore = false;
          otCallActive = false;
          ambeTalkEnd();                                // (yarım kalan konuşma)
          lcd.fillScreen(TFT_BLACK);                    // (ayar flaşa yazılırken ekran titrer)
          saveSettings();
          drawDmrScreen();
        }
      }
      else if (inRect(x, y, DMR_GRP_X, DMR_BTN_Y, DMR_GRP_W, DMR_BTN_H)) showScreen(SCR_SETTINGS);
      else if (inRect(x, y, DMR_LIS_X, DMR_BTN_Y, DMR_LIS_W, DMR_BTN_H)) {    // dinlemeyi aç / kapat
        dmrNote[0] = '\0';
        if (dmrListen) {
          dmrListen = false;
        } else if (!dmrUserId || !dmrPassword[0] || !dmrMaster[0]) {
          snprintf(dmrNote, sizeof(dmrNote), "SET ACCOUNT: GROUPS > ACCOUNT");
        } else if (dmrListenTg == 0) {
          snprintf(dmrNote, sizeof(dmrNote), "SET LISTEN TG FIRST");
        } else if (audioStart()) {
          if (dmrReplay.isPlaying()) dmrReplayStop();
          dmrListen = true;
          audioBeep(880, 250);                          // hoparlörün çalıştığı duyulsun
        }
        drawDmrButtons();
        drawDmrNow();
      } else if (inRect(x, y, DMR_REP_X, DMR_BTN_Y, DMR_REP_W, DMR_BTN_H)) {  // son konuşmayı tekrar çal / durdur
        dmrNote[0] = '\0';
        if (dmrReplay.isPlaying()) {
          dmrReplayStop();
        } else if (!dmrReplay.hasAudio()) {
          snprintf(dmrNote, sizeof(dmrNote), "NO RECORDED CALL YET");
        } else if (audioStart()) {
          es8311Write(0x32, DMR_VOL[dmrVolIdx]);
          audioFirReset();
          if (dmrReplayTake(20)) {
            dmrReplayFlushLocked();
            dmrReplay.startPlayback();
            dmrReplayGive();
          }
        }
        drawDmrButtons();
        drawDmrNow();
      } else if (inRect(x, y, DMR_VDN_X, DMR_BTN_Y, DMR_VOL_W, DMR_BTN_H) || inRect(x, y, DMR_VUP_X, DMR_BTN_Y, DMR_VOL_W, DMR_BTN_H)) {
        const int step = (x >= DMR_VUP_X) ? 1 : -1;     // ses düzeyi: 6 kademe
        const int v = (int)dmrVolIdx + step;
        if (v >= 0 && v <= 5) {
          dmrVolIdx = (uint8_t)v;
          saveSettings();
          if (audioReady) {
            es8311Write(0x32, DMR_VOL[dmrVolIdx]);
            if (audioRing) audioBeep(660, 150);
          }
          drawDmrNow();
        }
      }
      break;

    case SCR_STATIONS:
      if (y < LB_Y + LB_H + 6) {                                  // üst çubuk
        if (x < LB_RADAR_X + LB_RADAR_W + 4)      showScreen(SCR_APRS);
        else if (x >= LB_MENU_X - 4)              showScreen(SCR_MENU);
        else if (x < LB_PREV_X + LB_PREV_W + 30)  { if (stnPage > 0) { stnPage--; drawStationList(); } }
        else if (x >= LB_NEXT_X - 30)             { if (stnPage < stnPageCount() - 1) { stnPage++; drawStationList(); } }
      } else if (inRect(x, y, STN_SORT_X, STN_SORT_Y, STN_SORT_W, STN_SORT_H)) {
        stnByAge = !stnByAge;
        stnPage = 0;
        drawStationList();
      } else if (y >= LIST_ROW_Y0 && y < LIST_ROW_Y0 + LIST_ROWS * LIST_ROW_H) {    // bir satır: ayrıntıyı aç
        const int k = stnPage * LIST_ROWS + (y - LIST_ROW_Y0) / LIST_ROW_H;
        if (k < stationCount) {
          selStation = stations[stnOrder[k]];
          stationFromList = true;
          showScreen(SCR_STATION);
        }
      }
      break;

    case SCR_MESSAGES:
      if (inRect(x, y, MSG_BACK_X, MSG_BTN_Y, MSG_BACK_W, MSG_BTN_H)) {
        showScreen(SCR_APRS);
      } else if (inRect(x, y, MSG_NEW_X, MSG_BTN_Y, MSG_NEW_W, MSG_BTN_H)) {
        quickMode = 0;
        showScreen(SCR_MSG_QUICK);
      } else if (inRect(x, y, MSG_PREV_X, MSG_BTN_Y, MSG_PREV_W, MSG_BTN_H)) {
        if (msgPage > 0) { msgPage--; drawMessages(); }
      } else if (inRect(x, y, MSG_NEXT_X, MSG_BTN_Y, MSG_NEXT_W, MSG_BTN_H)) {
        if (msgPage < msgPageCount() - 1) { msgPage++; drawMessages(); }
      } else if (y >= MSG_Y0 && y < MSG_Y0 + MSG_ROWS * MSG_ROW_H) {      // bir mesaja dokunmak: mesajın sayfası
        const int idx = messageCount - 1 - (msgPage * MSG_ROWS + (y - MSG_Y0) / MSG_ROW_H);
        if (idx >= 0) { msgSel = idx; showScreen(SCR_MSG_VIEW); }
      }
      break;

    case SCR_MSG_VIEW:
      if (inRect(x, y, MV_BACK_X, MSG_BTN_Y, MV_BTN_W, MSG_BTN_H)) {
        const int keep = msgPage;
        showScreen(SCR_MESSAGES);
        if (keep > 0 && keep < msgPageCount()) { msgPage = keep; drawMessages(); }
      } else if (inRect(x, y, MV_DEL_X, MSG_BTN_Y, MV_BTN_W, MSG_BTN_H)) {
        msgDelete(msgSel);
        showScreen(SCR_MESSAGES);
      } else if (inRect(x, y, MV_REPLY_X, MSG_BTN_Y, MV_BTN_W, MSG_BTN_H)) {
        if (msgSel >= 0 && msgSel < messageCount) composeMessage(messages[msgSel].peer);
      }
      break;

    case SCR_MSG_QUICK:
      quickTap(x, y);
      break;

    case SCR_MESH:
    case SCR_MESH_MSG:
    case SCR_MESH_NODES:
    case SCR_MESH_NODE:
    case SCR_MESH_MAP:
    case SCR_MESH_FEED:
      meshTap(x, y);
      break;

    case SCR_BEACON:
      if (inRect(x, y, BCN_BACK_X, BCN_BTN_Y, BCN_BACK_W, BCN_BTN_H)) {
        showScreen(SCR_SETTINGS);
      } else if (inRect(x, y, BCN_SEND_X, BCN_BTN_Y, BCN_SEND_W, BCN_BTN_H)) {
        // Elle gönderim: bağlı ve doğrulanmışsa, dakikada en çok bir kez
        if (beaconOn && aprsState == APRS_ONLINE && aprsVerified && (!beaconSent || millis() - beaconLastMs >= 60000)) beaconNow = true;
      } else {
        for (int i = 0; i < BCN_ROWS; i++) {
          if (inRect(x, y, SET_X, SET_Y0 + i * SET_DY, SET_W, SET_H)) { beaconTap(i); break; }
        }
      }
      break;

    case SCR_SETTINGS: {
      const int total = settingRowCount();
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) {
        settingsPage = 0;
        if (accReturn()) break;                         // ACCOUNTS sayfasından gelindiyse oraya dön (mod HOME'a alınır)
        showScreen(SCR_MENU);
        break;
      }
      if (total > SET_ROWS && y >= SET_BACK_Y) {
        if (x < SET_BACK_X - 4 && settingsPage > 0) {
          settingsPage--;
          drawSettings();
          break;
        }
        if (x > SET_BACK_X + SET_BACK_W + 4 && (settingsPage + 1) * SET_ROWS < total) {
          settingsPage++;
          drawSettings();
          break;
        }
      }
      const int base = settingsPage * SET_ROWS;
      for (int s = 0; s < SET_ROWS && base + s < total; s++) {
        if (inRect(x, y, SET_X, SET_Y0 + s * SET_DY, SET_W, SET_H)) { settingTap(base + s); break; }
      }
      break;
    }

    case SCR_LOCATION:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) {
        showScreen(SCR_COMMON);
        break;
      }
      for (int i = 0; i < LOC_ROWS; i++) {
        if (inRect(x, y, SET_X, SET_Y0 + i * SET_DY, SET_W, SET_H)) { locationTap(i); break; }
      }
      break;

    case SCR_TOUCH_TEST:
      if (inRect(x, y, 170, 408, 140, 56)) showScreen(appMode == MODE_HOME ? SCR_COMMON : homeScreen());
      break;

    case SCR_WIFI_LIST:
      wifiListTap(x, y);
      break;

    case SCR_WIFI:
      wifiPageTap(x, y);
      break;

    case SCR_WEB:
      if (inRect(x, y, WEB_BACK_X, SET_BACK_Y, WEB_BACK_W, SET_BACK_H)) {
        webStop();
        showScreen(SCR_WIFI);
      } else if (inRect(x, y, WEB_OTA_X, SET_BACK_Y, WEB_OTA_W, SET_BACK_H)) {
        if (webOtaArmed()) {
          otaArmedUntil = 0;
          webSetNote("OTA disarmed");
        } else {
          otaArmedUntil = millis() + 120000UL;
          if (otaArmedUntil == 0) otaArmedUntil = 1;
          otaLastDrawMs = millis();
          webSetNote("OTA armed for 120 s");
        }
        drawWebOtaButton();
      }
      break;

    case SCR_WIFI_NET:
      if (inRect(x, y, SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H)) { wifiForgetMs = 0; showScreen(SCR_WIFI); break; }
      for (int i = 0; i < WNR_ROWS; i++) {
        if (inRect(x, y, SET_X, SET_Y0 + i * SET_DY, SET_W, SET_H)) { wifiNetTap(i); break; }
      }
      break;

    case SCR_KEYBOARD: {
      const int k = kbKeyAt(x, y);
      if (k >= 0) kbPress(k);
      break;
    }

    case SCR_WIFI_RESULT:
      if (wifiResultOk) {
        if (inRect(x, y, 150, RES_BTN_Y, 180, RES_BTN_H)) {     // OK: radara dön, veriyi hemen iste
          if (!wifiSetupFromBoot) { showScreen(SCR_WIFI); break; }      // ayarlardan gelindi: kayıtlı ağlar sayfası
          wifiSetupActive = false;
          haveResult = false;
          apiOk = false;
          fetchWanted = true;
          showScreen(homeScreen());
        }
      } else if (inRect(x, y, 40, RES_BTN_Y, 180, RES_BTN_H)) { // RETRY: yazılan şifre korunur
        if (selOpen) wifiConnectSelected("");
        else         showScreen(SCR_KEYBOARD);
      } else if (inRect(x, y, 260, RES_BTN_Y, 180, RES_BTN_H)) {
        showScreen(wifiKbBack == SCR_WIFI_NET || (wifiNetCount > 0 && !wifiSetupFromBoot && wifiNetFind(selSsid) >= 0) ? (int)SCR_WIFI : (int)SCR_WIFI_LIST);
      }
      break;
  }
}

// BOOT tuşuna kısa basış: radar <-> liste (SUB3'te menü); diğer ekranlarda "radara dön"
static void handleBack() {
  if (screen == SCR_RADAR)      showScreen(splitScreen ? SCR_MENU : SCR_LIST);
  else if (screen == SCR_LIST)  showScreen(SCR_RADAR);
  else if (screen != homeScreen()) { endWifiSetup(); showScreen(homeScreen()); }
}

// Dokunmatiği ve BOOT tuşunu yoklar. Olay, parmak ekrana değdiği anda üretilir.
static void pollInput(uint32_t now) {
  static uint32_t lastPoll = 0, lastUpMs = 0, bootDownMs = 0;
  static bool wasDown = false, bootWasDown = false, bootLong = false;
  if (now - lastPoll < 15) return;
  lastPoll = now;

  // Basılı gösterilen klavye tuşunu normale döndür (49,7 gün taşmasına dayanıklı)
  if (kbFlashKey >= 0 && (int32_t)(now - kbFlashUntil) >= 0) {
    if (screen == SCR_KEYBOARD) kbDrawKey(kbFlashKey, false);
    kbFlashKey = -1;
  }

  int x = 0, y = 0;
  const bool down = touchRead(x, y);
  if (down) {
    touchToScreen(x, y);
    if (screen == SCR_TOUCH_TEST) touchTestPoint(x, y);
    lastActivityMs = now;
    if (!wasDown && now - lastUpMs > 40) {
      Serial.printf("Dokunma: x=%d y=%d (ekran %d)\n", x, y, screen);
      if (screen == SCR_SLEEP) screenWake();            // ilk dokunuş yalnızca ekranı açar
      else                     handleTap(x, y);
    }
  } else if (wasDown) {
    lastUpMs = now;
  }
  wasDown = down;

  // BOOT tuşu: kısa basış = geri, 1,5 sn basılı tutma = dokunmatik testi
  // (dokunmatik yanlış yere basıyorsa bile bu teste ulaşılabilsin diye)
  const bool boot = (digitalRead(PIN_BOOT_BTN) == LOW);
  if (boot && !bootWasDown) {
    bootDownMs = now;
    bootLong = false;
  }
  if (boot && !bootLong && now - bootDownMs >= 1500) {
    bootLong = true;
    endWifiSetup();
    showScreen(SCR_TOUCH_TEST);
  }
  if (boot) lastActivityMs = now;
  if (!boot && bootWasDown && !bootLong && now - bootDownMs >= 30) { if (screen == SCR_SLEEP) screenWake(); else handleBack(); }
  bootWasDown = boot;
}

// ============================================================================
// [7] SETUP / LOOP
// ============================================================================
static bool radarVisible() { return screen == SCR_RADAR; }

// Yeni uçak verisi uygulandı: açık olan sayfayı güncelle
static void refreshDataViews() {
  if (splitScreen && screen == SCR_RADAR) drawAircraftList();
  else if (screen == SCR_LIST)            drawListRows();
  else if (screen == SCR_DETAIL)          updateDetail();
}


// ---------- Şifreleme (TLS) belleği ----------
// TLS el sıkışması iki adet ~17 kB'lık tampon ister. Çekirdek bunları iç bellekten alır; APRS, MESH ve
// DMR ses çözücüsü açıkken en büyük iç bellek bloğu ~30 kB'a iniyor ve HTTPS indirmeleri -1 ile
// düşüyordu. Tamponlar PSRAM'deyken şifre çözme ekranla aynı bellek yolunu kullanır ve sayfa
// değişirken ekran kayıyordu (v5.8.2). Bu yüzden önce iç bellek denenir; büyük bir tampon iç bellekte
// 6 kB pay bırakarak sığmıyorsa (yalnızca o zaman) PSRAM'den alınır ve seri porta yazılır.
static __attribute__((unused)) void* tlsCalloc(size_t n, size_t size) {
  if (size != 0 && n > SIZE_MAX / size) return nullptr;
  const size_t bytes = n * size;
  void* p = nullptr;
  if (tlsPreferPsram && bytes >= 4096) {
    p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (p != nullptr) return p;
  }
  const size_t block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  if (bytes < 4096 || block >= bytes + 6144)
    p = heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (p == nullptr) {
    p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (p != nullptr) {
      __atomic_store_n(&tlsPsramBlock, (uint32_t)block, __ATOMIC_RELAXED);
      __atomic_fetch_add(&tlsPsramCount, 1u, __ATOMIC_RELAXED);
    }
  }
  return p ? p : heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}

// Ana döngüden: PSRAM'e düşen TLS tamponlarını bildirir (ekran kayması görülürse kayıtla eşleştirmek için)
static void tlsService(uint32_t now) {
  static uint32_t seen = 0, lastMs = 0;
  const uint32_t cur = __atomic_load_n(&tlsPsramCount, __ATOMIC_RELAXED);
  if (cur == seen || now - lastMs < 5000) return;
  lastMs = now;
  const uint32_t blk = __atomic_load_n(&tlsPsramBlock, __ATOMIC_RELAXED);
  Serial.printf("TLS: %lu tampon PSRAM'e kondu (DMA bellek yetmedi: en buyuk blok %lu, bos %u)\n",
                (unsigned long)(cur - seen), (unsigned long)blk, (unsigned)heap_caps_get_free_size(MALLOC_CAP_DMA));
  seen = cur;
}
static __attribute__((unused)) void tlsFree(void* p) { heap_caps_free(p); }

// ---- 5.52: büyük tabloların PSRAM'den ayrılması ----
// İç RAM (yaklaşık 320 KB) Wi-Fi, TLS ve görev yığınlarıyla paylaşılır; sabit diziler orada kalırsa bağlantılara yer kalmaz
// (5.44 - 5.48 hatası; 5.51.1'de boşta 16 KB, en düşük 4 KB ölçüldü). memInit_*() işlevleri setup()'ın başında tabloları
// buradan ayırır. PSRAM'den ayrılamazsa iç bellekten dener; o da olmazsa açılış durur (tablolar olmadan çalışılamaz).
static size_t memTabBytes = 0;
static int    memTabCount = 0;

static void* memTab(size_t n) {
  void* p = ps_malloc(n);
  if (p == nullptr) p = malloc(n);
  if (p == nullptr) {
    for (;;) {
      Serial.printf("HATA: %u baytlik tablo ayrilamadi (PSRAM?)\n", (unsigned)n);
      delay(2000);
    }
  }
  memset(p, 0, n);
  memTabBytes += n;
  memTabCount++;
  return p;
}

// Açılışın aşamalarında iç belleği seri porta yazar: neyin ne kadar yer tuttuğunu tahminle değil ölçümle görmek için
static void memMark(const char* stage) {
  Serial.printf("Bellek[%s]: ic bos %u, en buyuk blok %u, en dusuk %u\n", stage, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
}

// Görev yığınlarında bugüne dek boş kalan en az pay (bayt): kırpmadan önce ölçüm. Ana döngüden çağrılır.
static void memStackLine() {
  Serial.printf("Bellek: yigin payi (bos kalan en az): ana dongu %u / 8192, indirme %u / 16384, ses %u / 4096\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr),
                fetchTaskHandle ? (unsigned)uxTaskGetStackHighWaterMark(fetchTaskHandle) : 0u, audioTaskHandle ? (unsigned)uxTaskGetStackHighWaterMark(audioTaskHandle) : 0u);
}

// Bellek alınamadığında çekirdek bunu çağırır (çoğu zaman çökmeden hemen önce). Her bağlamda çağrılabildiği için
// yalnızca ROM'un yazdırma işlevi kullanılır ve son istek saklanır; ana döngü sonra düzgün bir satır da yazar.
static volatile uint32_t memFailCount = 0, memFailSize = 0, memFailCaps = 0, memFailTold = 0;
static void memAllocFailed(size_t size, uint32_t caps, const char* fn) {
  memFailSize = (uint32_t)size;
  memFailCaps = caps;
  memFailCount = memFailCount + 1;
  esp_rom_printf("BELLEK ALINAMADI: %u bayt, tur 0x%x, isteyen %s, ic bos %u\n", (unsigned)size, (unsigned)caps, fn ? fn : "?", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
}

static void memBootReport() {
  heap_caps_register_failed_alloc_callback(memAllocFailed);
  const esp_reset_reason_t r = esp_reset_reason();
  Serial.printf("Onceki yeniden baslama: %s%s\n", resetReasonName(r), (r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT || r == ESP_RST_BROWNOUT) ? "  <-- BEKLENMEDIK" : "");
}

// Ana döngüden: bellek alınamadıysa bir kez düzgün satır yazar
static void memFailService() {
  const uint32_t n = memFailCount;
  if (n == memFailTold) return;
  memFailTold = n;
  Serial.printf("Bellek: %lu kez alinamadi; son istek %lu bayt (tur 0x%lx). Ic bos %u, en buyuk blok %u\n", (unsigned long)n, (unsigned long)memFailSize, (unsigned long)memFailCaps,
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
}

static void memInitAll() {
  memInit_EVBoard_AirRadar();
  memInit_57_aprs_rf();
  memInit_58_yardimci_kart();
  memInit_60_sstv();
  memInit_65_qr();
  memInit_66_planor_balon();
  memInit_67_balon_takip();
  memInit_68_acilimlar();
  memInit_69_dx_yeni_ulke();
  memInit_70_vhfdx();
  memInit_71_iyonosonda();
  memInit_72_rf_baglanti();
  memInit_74_arkadas();
  memInit_77_yakinlik();
  memInit_80_web();
  Serial.printf("Bellek: %d tablo PSRAM'de, %u bayt\n", memTabCount, (unsigned)memTabBytes);
}

void setup() {
  Serial.begin(115200);
  delay(200);
#if defined(HAS_MBEDTLS_PLATFORM) && defined(MBEDTLS_PLATFORM_MEMORY)
  mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);   // (ilk TLS bağlantısından önce)
#endif

  if (!psramFound()) {
    // Kare tamponu PSRAM'de durur; PSRAM yoksa ekran çalışamaz
    for (;;) {
      Serial.println("HATA: PSRAM bulunamadi. Tools > PSRAM > \"OPI PSRAM\" secin.");
      delay(2000);
    }
  }
  memBootReport();                                      // 5.58: önceki yeniden başlamanın nedeni; bellek alınamazsa kim istedi
  memMark("acilis");
  memInitAll();                                         // 5.52: tablolar (başka her şeyden önce)
  memMark("tablolar");

  detectBoard();
  if (subBoard == 2) {
    initGC9503();
    touchInit();
  } else if (subBoard == 3) {
    expOut = expReadReg(0x01);            // mevcut TCA9554 çıkışlarını koru (audioInit diğer pinleri bozmasın)
    touchInitGt1151();                    // GT1151 (0x14) dokunmatik durum yazmacını temizle
  }

  lcd.configure(boardRev, subBoard);
  if (!lcd.init()) Serial.println("HATA: LCD baslatilamadi.");
  lcd.fillScreen(TFT_BLACK);

  setupLayout(subBoard == 3);
  themeLoad();                                          // (renklerden önce: kayıtlı tema)
  setupColors();
  pinMode(PIN_BOOT_BTN, INPUT_PULLUP);

  memMark("ekran");
  // Radar tuvali: 16 renk. 5.58: açılışta AYRILMAZ; radar ekranına girerken ayrılır (radarCanvasEnsure).
  radarCanvas.setColorDepth(4);
  setupPalette();
  if (splitScreen && !radarCanvasEnsure()) {            // 800x480: radar hep ekranda
    showMessage("SPRITE ALLOC FAILED", nullptr);
    for (;;) delay(1000);
  }

  if (!allocPlaneBuffers()) {
    Serial.println("HATA: Ucak dizileri icin bellek ayrilamadi.");
    showMessage("OUT OF MEMORY", nullptr);
    for (;;) delay(1000);
  }

  dataMutex     = xSemaphoreCreateMutex();
  tileBufMutex  = xSemaphoreCreateMutex();
  meshClientMux = xSemaphoreCreateRecursiveMutex();
  if (dataMutex == nullptr || tileBufMutex == nullptr || meshClientMux == nullptr) {
    Serial.println("HATA: Mutex olusturulamadi.");
    showMessage("OUT OF MEMORY", "mutex init failed");
    for (;;) delay(1000);
  }

  memMark("diziler");
  loadSettings();
  msgLoad();                                            // saklanan APRS mesajları
  meshLoadSettings();
  if (splitScreen) displayRotation = 0;   // 800x480: döndürme yok
  applyRotation();
  memMark("ayarlar");
  WiFi.mode(WIFI_STA);
  meshNodeId();                           // MESH düğüm kimliği başlangıçta türetilsin (meshMyId == 0 kalmasın)
  wifiNetsLoad();
  gpsLoad();                              // GPS alıcısı açıksa seri girişi başlatır
  wifiBootConnect();                      // kayıtlı ağlardan menzildekine bağlanır

  wifiOk = (WiFi.status() == WL_CONNECTED);
  memMark(wifiOk ? "wifi bagli" : "wifi yok");
  if (wifiOk) {
    Serial.printf("WiFi baglandi: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("WiFi bagli degil.");
    if (splitScreen) {
      showMessage("WiFi FAILED", "tap right panel for MENU");
      delay(2000);
    }
  }
  configTzTime(tzInfo, "pool.ntp.org", "time.google.com");

  xTaskCreatePinnedToCore(fetchTask, "fetchTask", 16384, nullptr, 1, &fetchTaskHandle, 0);
  memMark("indirme gorevi");
  lastFetchReqMs = millis();
  if (!splitScreen) appMode = MODE_HOME;                // dokunmatikli ekran: açılış ekranıyla başla
  if (wifiOk && appMode == MODE_RADAR) {
    dataDirty = false;
    requestFetch();
  }

  lcd.fillScreen(TFT_BLACK);
  if (splitScreen) {
    drawInfoPanel();
  } else if (!wifiOk && wifiNetCount == 0) {
    enterWifiSetup(true);                 // kayıtlı ağ yok: ekrandan kur
  } else if (appMode != MODE_RADAR) {
    showScreen(homeScreen());
  }
  memMark("setup bitti");
}

void loop() {
  static uint32_t lastFrameMs = 0, lastSecondMs = 0, lastFpsMs = 0, frameCount = 0;
  const uint32_t now = millis();
  if (audDiagOn) { if (audLoopLastMs != 0 && now - audLoopLastMs > 40) audEvAdd(3, audLoopLastMs, now - audLoopLastMs); audLoopLastMs = now; }

  pollInput(now);
  settingsService(now);
  audioService(now);
  sleepService(now);
  ledService(now);
  emgService(now);
  friendService(now);
  fcService(now);                                       // hava durumu, yıldırım uyarısı (76_hava.ino)
  pxService(now);                                       // yaklaşma alarmı (77_yakinlik.ino)
  ionoService(now);                                     // iyonosonda / NVIS (71_iyonosonda.ino)
  ctService(now);                                       // yarışma takvimi (63_yarismalar.ino)
  qkService(now);                                       // depremler (61_deprem.ino)
  acEmgService(now);
  webService();
  morseService();
  kyService(now);                                       // hafızalı keyer (56_keyer.ino)
  hkService(now);                                       // yardımcı kart bağlantısı (58_yardimci_kart.ino)
  memFailService();                                     // bellek alınamadıysa kim, kaç bayt istedi
  htService(now);                                       // hat ses sınaması (58_yardimci_ses.ino)
  accService(now);                                      // ACCOUNTS sayfası açıkken durumları yeniler (59_hesaplar.ino)
  cwService(now);
  wxService(now);
  potaService(now);
  openService();
  metarService();
  aptService();
  losService();
  dxcService(now);
  vhfService(now);
  dtmfService(now);
  aprsRfService(now);
  themeService(now);
  propExtraService(now);
  xtService(now);                                       // planörler (OGN) ve balonlar (SondeHub): 66_planor_balon.ino
  altService(now);
  sstvService(now);
  sstvTxService(now);
  bgMemService(now);
  memWatchService(now);
  tlsService(now);
  gpsService(now);
  wifiRoamService(now);

  aprsService(now);
  dmrService(now);
  otService(now);
  dmrReplayService();
  satService(now);
  rptService();
  propService();
  auroraService();
  msgPersistService(now);
  meshService(now);
  meshPositionService(now);
  meshReplyService(now);
  meshStoreService(now);
  badgeService(now);

  // Güzergâh sorgusunun cevabı geldi: ayrıntı sayfası açıksa üst bölümü yenile
  if (routeReady) {
    routeReady = false;
    if (screen == SCR_DETAIL) drawDetailHeader();
  }

  // GPS otomatik konumu veya WiFi WN_LOC nedeniyle konum değiştiyse radar ekranında takılı kalmasın
  if (dataDirty && (screen == SCR_RADAR || screen == SCR_LIST || screen == SCR_MENU)) {
    dataDirty = false;
    fetchWanted = true;
  }

  // Ayar değişikliği ya da yeni WiFi bağlantısı sonrası: veriyi beklemeden iste
  if (fetchWanted && appMode == MODE_RADAR && screen != SCR_SLEEP && !fetchInProgress && !wifiSetupActive) {
    fetchWanted = false;
    lastFetchReqMs = now;
    requestFetch();
  }

  if (now - lastFrameMs < 30) {         // ~33 kare/sn üst sınırı
    delay(1);
    return;
  }
  float dt = (now - lastFrameMs) / 1000.0f;
  if (dt > 0.25f) dt = 0.25f;           // uzun duraklamada çizgi sıçramasın
  lastFrameMs = now;

  // Gelen veri hemen uygulanır (konumlar arada zaten tahminle ilerletiliyor)
  if (applyPendingData()) {
    needFullPush = true;                // uçaklar değişti: tuvalin tamamını kopyala
    refreshDataViews();
  }

  sweepAngle += dt * (360.0f / SWEEP_PERIOD_S);
  if (sweepAngle >= 360.0f) {
    sweepAngle -= 360.0f;
    // Yeni istek: normalde FETCH_INTERVAL_S'de bir, hata varsa daha seyrek
    // (reddedilen istekleri üst üste yollamak IP'nin engellenmesine yol açabilir)
    const float gapS = (apiOk ? FETCH_INTERVAL_S : FAIL_RETRY_S) * (wifiMetered ? 3.0f : 1.0f);      // veri tasarrufu: üç kat seyrek
    if (appMode == MODE_RADAR && screen != SCR_SLEEP && !wifiSetupActive && !dataDirty && now - lastFetchReqMs >= (uint32_t)(gapS * 1000.0f)) {
      lastFetchReqMs = now;
      requestFetch();
    }
  }

  if (radarVisible() && radarCanvasEnsure()) {
    frameMs = now;
    drawRadarFrame();
    presentRadar();
    frameCount++;
  }

  if (now - lastSecondMs >= 1000) {
    lastSecondMs = now;
    wifiOk = (WiFi.status() == WL_CONNECTED);
    if (splitScreen && screen == SCR_RADAR) drawTimePanel();
    else if (screen == SCR_LIST)            drawListFooter();
    if (screen == SCR_MENU) drawMenuStatus();
    if (screen == SCR_SYSINFO) drawSysInfoBody();
    if (screen == SCR_STATION && (now / 1000) % 5 == 0) updateStation();    // 5 saniyede bir tazele
    if (screen == SCR_BEACON) drawBeaconInfo();
    if (screen == SCR_SAT)           satListTick();
    else if (screen == SCR_SAT_INFO) drawSatInfoNow();
    else if (screen == SCR_SAT_PASS) drawSatPassLive();
    else if (screen == SCR_SAT_DOPPLER) drawSatDopplerLive();
    else if (screen == SCR_SAT_MAP) satMapTick();
    else if (screen == SCR_RF_LINKS) rfLinksTick();
    else if (screen == SCR_APRS_NET) aprsNetTick();
    else if (screen == SCR_APRS_FRIENDS) friendTick();
    else if (screen == SCR_APRS_PROX) pxTick();
    if (screen == SCR_FORECAST || screen == SCR_HAM_CLOCK) fcTick();
    if (screen == SCR_IONO) ionoTick();
    if (screen == SCR_HOME) drawHomeStatus();
    if (screen == SCR_MESH) { drawMeshStatus(); if (meshDirty) drawMeshRows(); }
    else if (screen == SCR_MESH_NODES && meshDirty) { meshDirty = false; drawMeshNodes(); }
    else if (screen == SCR_MESH_FEED && meshDirty && meshFeedPage == 0) { meshDirty = false; drawMeshFeed(); }
    if (screen == SCR_HAM_CLOCK)        drawHamClockTick();
    else if (screen == SCR_HAM_BEACONS) drawHamBeaconTick();
    if (screen == SCR_DMR) {                            // konuşan varken süre her saniye ilerler
      bool talking = false;
      for (int i = 0; i < dmrCallCount; i++) talking = talking || dmrCalls[i].active;
      if (dmrButtonsDirty) { dmrButtonsDirty = false; drawDmrButtons(); }
      if (dmrDirty || talking || dmrReplay.isPlaying()) drawDmrNow();
      if (dmrDirty) drawDmrList();
    }
    if (screen == SCR_MESSAGES && msgDirty) drawMessages();              // durum değişti (ulaştı, yeni mesaj)
    // İstasyon listesi: tablo değiştiyse en çok 3 saniyede bir, değişmediyse 20 saniyede bir (süreler ilerlesin)
    if (screen == SCR_STATIONS && ((stnSignature() != stnShownSig && now - stnDrawnMs > 3000) || now - stnDrawnMs > 20000)) drawStationList();
  }

  if (now - lastFpsMs >= 10000) {       // teşhis için: saniyedeki kare sayısı
    if (frameCount > 0) {
      Serial.printf("Kare hizi: %.1f fps | bos dahili RAM: %u KB (en dusuk %u KB)\n",
                    frameCount * 1000.0f / (now - lastFpsMs), (unsigned)(ESP.getFreeHeap() / 1024),
                    (unsigned)(ESP.getMinFreeHeap() / 1024));
    }
    lastFpsMs = now;
    frameCount = 0;
  }
}


// ---- 5.52: bu dosyanın büyük tabloları PSRAM'de durur (iç RAM Wi-Fi ve TLS'e kalsın). setup()'ın başında çağrılır;
// sizeof(tablo) işaretçi boyu verir: boy için sizeof(Tip) * ADET yazın.
static void memInit_EVBoard_AirRadar() {
  static_assert(std::is_trivially_copyable<AprsMessage>::value, "AprsMessage PSRAM'e sifirlanarak konur");
  messages = (AprsMessage*)memTab((sizeof(AprsMessage) * (MAX_MESSAGES)));
  static_assert(std::is_trivially_copyable<DmrCall>::value, "DmrCall PSRAM'e sifirlanarak konur");
  dmrCalls = (DmrCall*)memTab((sizeof(DmrCall) * (MAX_DMR_CALLS)));
  qsoFiltIdx = (uint16_t*)memTab((sizeof(uint16_t) * (QSO_MAX)));
  static_assert(std::is_trivially_copyable<SstvItem>::value, "SstvItem PSRAM'e sifirlanarak konur");
  sstvItems = (SstvItem*)memTab((sizeof(SstvItem) * (SSTV_ITEMS)));
  stnDist = (float*)memTab((sizeof(float) * (MAX_STATIONS)));
  scanSsid = (char (*)[33])memTab((sizeof(char) * (WL_MAX) * (33)));
  dxcShown = (int*)memTab((sizeof(int) * (DXC_MAX)));
  static_assert(std::is_trivially_copyable<WifiNet>::value, "WifiNet PSRAM'e sifirlanarak konur");
  wifiNets = (WifiNet*)memTab((sizeof(WifiNet) * (WIFI_NETS)));
  static_assert(std::is_trivially_copyable<RptUser>::value, "RptUser PSRAM'e sifirlanarak konur");
  rptUser = (RptUser*)memTab((sizeof(RptUser) * (RPT_USER_MAX)));
  aprsLogin = (char*)memTab((sizeof(char) * (420)));
  staX = (int16_t*)memTab((sizeof(int16_t) * (MAX_STATIONS)));
  staY = (int16_t*)memTab((sizeof(int16_t) * (MAX_STATIONS)));
  losElev = (float*)memTab((sizeof(float) * (LOS_N)));
  losPendElev = (float*)memTab((sizeof(float) * (LOS_N)));
  static_assert(std::is_trivially_copyable<WatchHit>::value, "WatchHit PSRAM'e sifirlanarak konur");
  watchHits = (WatchHit*)memTab((sizeof(WatchHit) * (16)));
  static_assert(std::is_trivially_copyable<OpenSig>::value, "OpenSig PSRAM'e sifirlanarak konur");
  openSigs = (OpenSig*)memTab((sizeof(OpenSig) * (16)));
  meshSeenFrom = (uint32_t*)memTab((sizeof(uint32_t) * (MESH_SEEN_N)));
  meshSeenId = (uint32_t*)memTab((sizeof(uint32_t) * (MESH_SEEN_N)));
  metarRaw = (char*)memTab((sizeof(char) * (200)));
  tafRaw = (char*)memTab((sizeof(char) * (700)));
  metarPendRaw = (char*)memTab((sizeof(char) * (200)));
  tafPendRaw = (char*)memTab((sizeof(char) * (700)));
  metarPendIcao = (char*)memTab((sizeof(char) * (5)));
  mt13_sum = (char*)memTab((sizeof(char) * (640)));
  mt14_line = (char*)memTab((sizeof(char) * (600)));
  mt15_pkt = (uint8_t*)memTab((sizeof(uint8_t) * (1200)));
  mt16_buf = (uint8_t*)memTab((sizeof(uint8_t) * (3072)));
  mt17_buf = (uint8_t*)memTab((sizeof(uint8_t) * (1100)));
}