# Kurulum ve derleme

[← Ana sayfa](../README.md) · [Kullanım kılavuzu](KULLANIM.md) · [English](INSTALL.md)

## Donanım

| Parça | Durum |
|---|---|
| ESP32-S3-LCD-EV-Board, ana kart v1.4 ya da v1.5 | Gerekli |
| SUB2 ekran (480×480, FT5x06 dokunmatik) | Bütün özellikler |
| SUB3 ekran (800×480, GT1151 dokunmatik) | GT1151 dokunmatik ve tam menü/mod desteği (5.20, 14 MHz PCLK); yalnızca derlendi, kartta hiç denenmedi |
| Hoparlör (kartın hoparlör çıkışına) | İsteğe bağlı; DMR sesi, uyarı ve mesaj sesleri, Mors ve DTMF için |
| GPS modülü (NEO-6M / NEO-7M / NEO-M8N) | İsteğe bağlı; J5 bağlantısı, modülün TX ucu IO19'a |

Kart sürümü ve ekran türü açılışta kendiliğinden algılanır.

## 1. Arduino IDE

- **ESP32 kart paketi** (Espressif). 4.0.0 ile derlendi; `sketch.yaml` / CI 3.3.13 kullanır.
- **Kütüphaneler** (Library Manager'dan):
  - LovyanGFX (lovyan03, `1.3.1`)
  - ArduinoJson (Benoit Blanchon, `7.4.3`)

## 2. Dosya düzeni

Arduino, dosyanın kendi adını taşıyan bir klasörde durmasını ister:

```
EVBoard_AirRadar/
├── EVBoard_AirRadar.ino
├── 40_uydu_ekran.ino     (satellite screens: pass list, pass page, live view, alarms)
├── 42_uydu_harita.ino    (satellite map: footprint, ground track, common window with another station)
├── 45_radar_harita.ino   (map under the aircraft radar; data in src/radar_harita.h)
├── 46_radar_yagis.ino    (satellite rain layer on the aircraft radar)
├── 48_konum.ino          (LOCATION page and station altitude: GPS / terrain model / manual)
├── 50_gps.ino            (GPS page, sky map, NMEA reader)
├── 55_mors_dtmf.ino      (Morse trainer and decoder, DTMF keypad and decoder)
├── 56_keyer.ino          (memory keyer: five CW texts and five voice recordings through the speaker output; HAM RADIO > TOOLS > KEYER)
├── 58_yardimci_kart.ino  (link to the helper board (ESP32-C6): handshake, pulse, C6 log; SETTINGS > C6 BOARD)
├── 58_yardimci_ses.ino   (audio over the link: LINK AUDIO TEST page; SETTINGS > C6 BOARD > TEST)
├── 58_yardimci_telsiz.ino (radio on the helper board: channel list, push to talk, speaker threshold, keyer; HOME > RADIO)
├── 58_yardimci_telsiz_kayit.ino (recording and log of what the radio receives; HOME > RADIO > LOG)
├── 59_hesaplar.ino       (SETTINGS > ACCOUNTS: every login on one page, each row opens its own page)
├── 57_aprs_rf.ino        (APRS RF decoder: 1200 baud AFSK / AX.25 from the microphone)
├── 60_sstv.ino           (SSTV module: receiver, gallery, transmit, screens)
├── 61_deprem.ino         (recent earthquakes from AFAD or Kandilli and the earthquake alert, HAM RADIO > EMERGENCY > QUAKES)
├── 62_gunun_bilgisi.ino  (tip-of-the-hour strip and the ISS on the STATION CLOCK map)
├── 63_yarismalar.ino     (contest calendar from the WA7BNM RSS feed, Turkish nets from Code/cevrimler.csv, Turkish shortwave broadcasts from Code/yayinlar.csv; HAM RADIO > ON AIR)
├── 64_gzip.ino           (opens gzip answers: inflate with CRC-32 check; SondeHub's predictions always come compressed)
├── 64_sstv_etkinlik.ino (announced SSTV events from the project site or Code/sstv_etkinlik.csv; TOOLS > SSTV > EVENTS)
├── 65_qr.ino             (small QR code generator: version 3-L, up to 53 characters)
├── 66_planor_balon.ino   (gliders from the Open Glider Network and balloons from SondeHub and APRS on the aircraft radar)
├── 67_balon_takip.ino    (following one balloon live: SondeHub MQTT over WebSocket, flight record, wind profile, landing estimate, SondeHub's own prediction, air profile and ducting hint, status line, radar track, graph, alerts, map QR)
├── 68_acilimlar.ino      (VHF / UHF OPENINGS pages: paged list and opening details)
├── 69_dx_yeni_ulke.ino   (DX CLUSTER: new country / new band marks from the device's own logbook)
├── 70_vhfdx.ino          (VHF DX module: PSK Reporter MQTT, tropo index, APRS direct)
├── 70_vhfdx_es.ino       (VHF DX > ES CLOUDS: sporadic E clouds, foEs and MUF from the same reports)
├── 71_iyonosonda.ino     (ionosonde / NVIS page: foF2, MUF, NVIS band)
├── 72_rf_baglanti.ino    (APRS RF links: who hears whom directly, list and map layer)
├── 73_aprs_ag.ino        (APRS network: digipeaters, my packets, frequencies, bulletins, telemetry, PHG)
├── 74_arkadas.ino        (friend alert: a sound when a chosen call sign is heard on APRS)
├── 76_hava.ino           (weather forecast and storm alert, Open-Meteo)
├── 76_hava_uyari.ino     (wind, rain and frost warning worked out from the forecast)
├── 77_yakinlik.ino       (APRS proximity alert)
├── 75_tema_dongu.ino     (colour themes and auto page cycle)
├── 78_kutu_menuler.ino   (tile menus: PROPAGATION, DX & LOG, SETTINGS, mode menus)
├── 79_yayilim_ozet.ino   (propagation ALL VIEW, Moon / EME, index cards)
├── 80_web.ino            (web panel and web OTA)
├── 81_site.ino           (optional data from the project site: map fill, station trail, who heard me)
├── 83_site_gunluk.ino    (SETTINGS > ACCOUNTS > SITE: site address and account, sending the console log)
├── 85_kiwisdr.ino       (HF listening through public KiwiSDR receivers: receiver list, connection, sound)
├── 86_radyo.ino         (internet radio: station search, favourites, MP3 / AAC streaming)
├── 87_site_yedek.ino   (SITE > MORE: version notice, settings backup and radio favorites through the site)
└── src/
    ├── ambe/              (DMR voice decoder, mbelib-neo, GPL-2.0-or-later)
    ├── opencore_aac/      (AAC decoder core, OpenCORE aacdec from Android 2.3.7, Apache-2.0; aac_radyo.* wraps it)
    ├── micro_mp3/         (MP3 decoder, micro-mp3 0.6.2 / OpenCORE, Apache-2.0)
    ├── audio_dsp.h        (11-tap FIR upsampler & DMR replay buffer)
    ├── ham_extras.h       (HF band matrix, FSPL, Koch/Farnsworth, prefix/watchlist)
    ├── mesh_crypto.h      (Meshtastic AES-128/256-CTR PSK)
    ├── storage_atomic.h   (atomic .tmp + rename & CRC32 helpers)
    ├── link_proto.h       (S3 - C6 link protocol: COBS frames, CRC16, TLV fields, SHA-256; identical copy in HamDeckC6/src/)
    ├── link_audio.h       (audio over the link: test tone and stream meter; identical copy in HamDeckC6/src/)
    └── c6_fw.h            (the C6 firmware embedded in this firmware; generated by scripts/c6_embed.py)
```

`src/` klasörünün tamamını ve klasördeki öteki `.ino` dosyalarını sketch ile birlikte kopyalayın; Arduino IDE onları kendiliğinden derler.

## 3. Tools menüsü

| Ayar | Değer |
|---|---|
| Board | ESP32S3 Dev Module |
| PSRAM | OPI PSRAM |
| Flash Mode | QIO 80MHz |
| Flash Size | 16MB (128Mb) |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| USB CDC On Boot | Disabled |

Board olarak "ESP32 Dev Module" seçilirse derleme `Bus_RGB` hatasıyla durur; S3 olanı seçin. Harita karoları, defter ve SSTV galerisi FATFS bölümünde saklandığı için bölüm şeması önemlidir.

## 4. Tekrarlanabilir derleme ve doğrulama (CLI / PlatformIO / CI)

- **Arduino CLI (`sketch.yaml`):** sabitlenmiş çekirdek (`esp32:esp32 3.3.13`) ve kütüphane sürümleriyle derlemek için:
  ```bash
  cp sketch.yaml EVBoard_AirRadar/sketch.yaml
  arduino-cli compile --profile sub2 EVBoard_AirRadar   # ya da --profile sub3
  ```
- **PlatformIO (`platformio.ini`):** `pioarduino/platform-espressif32` (Arduino-ESP32 `3.3.13` / ESP-IDF `5.5`) kullanır:
  ```bash
  pio run -e sub2   # ya da -e sub3
  ```
- **GitHub Actions CI (`.github/workflows/build.yml`):** `main`e her kod gönderiminde ve PR'larda `sub2` ve `sub3` profillerini derler ve `Code/repeaters.csv` doğrulamasını çalıştırır. Yeni bir sürüm `main`e gelince derlenmiş dosyaları [Releases](https://github.com/sserkantan/HamDeck-ESP32/releases) sayfasına koyar.
- **İç RAM bütçesi (`scripts/check_ram_budget.py`):** otomatik derleme, sabit değişkenlerin toplamını (`Global variables use`) `scripts/bellek_butcesi.txt` içindeki sınırla karşılaştırır; aşılırsa derleme başarısız olur. Büyük tablolar PSRAM'de tutulur (sürüm 5.52).
- **Röle listesi doğrulama (`scripts/validate_repeaters.py`):**
  ```bash
  python3 scripts/validate_repeaters.py
  ```

## 5. Yükleme

Kartı UART portundan bağlayıp yükleyin (ilk kurulumdan sonra sonraki güncellemeleri `HOME > SETTINGS > WIFI > WEB` içindeki **ARM OTA** üzerinden tarayıcıyla da yükleyebilirsiniz). İlk açılışta ekranda WiFi ağ listesi çıkar; ağınızı seçip şifreyi ekran klavyesinden girin.

## İlk kullanım

| İşlem | Nasıl |
|---|---|
| Mod seçme | Açılıştaki HOME ekranından |
| Mod değiştirme | MENU > HOME, sonra öbür mod |
| Ortak ayarlar (WiFi, konum, çağrı işareti, birimler, ekran yönü) | HOME > SETTINGS |
| Modun kendi ayarları | MENU > ... SETTINGS |
| Modun ana ekranına dönme | BOOT tuşuna kısa basış |
| Dokunmatik testi | BOOT tuşunu 1,5 saniye basılı tutma |

**Radar:** uçağa dokunmak ayrıntıyı, boş yere dokunmak listeyi açar. Menzil, etiket süresi, izler ve hareket ayarları MENU > RADAR SETTINGS'tedir; meydan hava raporu MENU > AIRPORT WEATHER'dadır.

**APRS:** HOME > SETTINGS > CALLSIGN ile çağrı işaretinizi girin; cihaz APRS-IS'e bağlanır. İstasyonlar yayın yaptıkça belirir, yani harita başta boştur. `-` ve `+` yakınlığı değiştirir. Sağ alttaki LIST istasyon listesini, zarf simgesi mesajları açar. Konum bildirme MENU > APRS SETTINGS > BEACON altındadır.

**DMR:** GROUPS ile izlenecek grupları seçin: 286 ile başlayanlar (Türkiye) ve beş grup numarası. Sesli dinlemek için GROUPS > ACCOUNT'a DMR numaranızı ve BrandMeister hotspot şifrenizi girip LISTEN'e basın.

**Uydular:** listede bir satıra dokunmak o uydunun sayfasını, oradaki bir geçişe dokunmak geçiş sayfasını açar. Sarı yazılan geçişler yüksek (40° üstü) geçişlerdir. Geçiş sayfasındaki ALARM o geçiş için sesli uyarı kurar. İzlenecek uydular, gösterilecek en alçak geçiş ve uyarı süresi MENU > SATELLITE SETTINGS'tedir.
