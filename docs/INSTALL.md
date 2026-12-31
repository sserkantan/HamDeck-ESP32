# Installation and building

[← Home](../README.en.md) · [User manual](MANUAL.md) · [Türkçe](KURULUM.md)

## Hardware

| Part | Status |
|---|---|
| ESP32-S3-LCD-EV-Board, main board v1.4 or v1.5 | Required |
| SUB2 display (480×480, FT5x06 touch) | All features |
| SUB3 display (800×480, GT1151 touch) | GT1151 touch and full menu/mode navigation (5.20, 14 MHz PCLK); compiled only, never tried on a board |
| Speaker (on the board's speaker output) | Optional; DMR audio, alert and message sounds, Morse and DTMF |
| GPS module (NEO-6M / NEO-7M / NEO-M8N) | Optional; header J5, the module's TX to IO19 |

Board revision and display type are detected at start-up.

## 1. Arduino IDE

- **ESP32 board package** (Espressif). Compiled with 4.0.0; `sketch.yaml` / CI use 3.3.13.
- **Libraries** (from the Library Manager):
  - LovyanGFX (lovyan03, `1.3.1`)
  - ArduinoJson (Benoit Blanchon, `7.4.3`)

## 2. Folder layout

Arduino needs the sketch in a folder with the same name:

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

Copy the entire `src/` folder and the other `.ino` files in the folder together with the sketch; the Arduino IDE compiles them automatically.

## 3. Tools menu

| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| PSRAM | OPI PSRAM |
| Flash Mode | QIO 80MHz |
| Flash Size | 16MB (128Mb) |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| USB CDC On Boot | Disabled |

If "ESP32 Dev Module" is selected the build stops with a `Bus_RGB` error; pick the S3 board. The partition scheme matters because map tiles, logbook and the SSTV gallery are stored in the FATFS partition.

## 4. Reproducible builds & validation (CLI / PlatformIO / CI)

- **Arduino CLI (`sketch.yaml`):** compile with pinned core (`esp32:esp32 3.3.13`) and library versions:
  ```bash
  cp sketch.yaml EVBoard_AirRadar/sketch.yaml
  arduino-cli compile --profile sub2 EVBoard_AirRadar   # or --profile sub3
  ```
- **PlatformIO (`platformio.ini`):** uses `pioarduino/platform-espressif32` (Arduino-ESP32 `3.3.13` / ESP-IDF `5.5`):
  ```bash
  pio run -e sub2   # or -e sub3
  ```
- **GitHub Actions CI (`.github/workflows/build.yml`):** compiles both `sub2` and `sub3` profiles and validates `Code/repeaters.csv` on every code push to `main` and on pull requests. When a new version reaches `main`, it puts the compiled files on the [Releases](https://github.com/sserkantan/HamDeck-ESP32/releases) page.
- **Internal RAM budget (`scripts/check_ram_budget.py`):** the automatic build compares the total of the static variables (`Global variables use`) with the limit in `scripts/bellek_butcesi.txt` and fails above it. Large tables are kept in PSRAM (version 5.52).
- **Repeater list validator (`scripts/validate_repeaters.py`):**
  ```bash
  python3 scripts/validate_repeaters.py
  ```

## 5. Upload

Connect the board through its UART port and upload (after initial flashing, subsequent updates can also be uploaded over WiFi via Web OTA after tapping **ARM OTA** under `HOME > SETTINGS > WIFI > WEB`). On first start the screen lists WiFi networks; pick yours and type the password on the on-screen keyboard.

## First steps

| Action | How |
|---|---|
| Pick a mode | On the HOME screen at start-up |
| Change mode | MENU > HOME, then the other mode |
| Common settings (WiFi, location, callsign, units, rotation) | HOME > SETTINGS |
| Settings of the current mode | MENU > ... SETTINGS |
| Back to the mode's main screen | Short press on BOOT |
| Touch test | Hold BOOT for 1.5 seconds |

**Radar:** tap an aircraft for details, tap an empty spot for the list. Range, label persistence, trails and motion are under MENU > RADAR SETTINGS; the airport weather report is under MENU > AIRPORT WEATHER.

**APRS:** enter your callsign under HOME > SETTINGS > CALLSIGN; the device then connects to APRS-IS. Stations appear as they transmit, so the map starts empty. `-` and `+` change the zoom. At the bottom right, LIST opens the station list and the envelope opens the messages. The beacon is under MENU > APRS SETTINGS > BEACON.

**DMR:** use GROUPS to choose what to follow: talkgroups starting with 286 (Turkey) and up to five talkgroup numbers. To listen, enter your DMR ID and BrandMeister hotspot password under GROUPS > ACCOUNT and tap LISTEN.

**Satellites:** tap a row in the list for that satellite's page, then tap one of its passes for the pass page. Passes shown in yellow are high ones (above 40°). ALARM on the pass page arms an audible alarm for that pass. Which satellites to follow, the lowest pass to show and the alarm lead time are under MENU > SATELLITE SETTINGS.
