# HamDeck ESP32

*(formerly EVBoard AirRadar)*

A multi-mode ham radio and aviation display for the [ESP32-S3-LCD-EV-Board](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-lcd-ev-board/index.html): live aircraft radar, APRS map, BrandMeister DMR monitor, amateur satellite passes, the Meshtastic (MESH) network and HAM RADIO tools (station clock, beacons, band plan, repeaters, propagation). A single Arduino sketch; no PC or extra server needed.

<p align="center">
  <a href="https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-lcd-ev-board/index.html"><img src="docs/img/board.png" width="220" alt="ESP32-S3-LCD-EV-Board"></a><br>
  <sub><a href="https://www.e-komponent.com/esp32-s3-lcd-ev-board">Available in Turkey: e-komponent</a></sub>
</p>

**v5.68.0** · [Türkçe](README.md) · [User manual](docs/MANUAL.md) · [Changelog](CHANGELOG.md)

## Try it in your browser

**▶ [HamDeck ESP32 web simulator](https://hamdeck.serkantan.com.tr/)**. Use the touch interface without a board: aircraft radar, APRS map, DMR, satellites, MESH, the HAM RADIO tools, KiwiSDR listening and the radio page. It runs on sample data, without sound; the BOOT button switches between the radar and the aircraft list. The EN button at the top of the page switches it to English.

## Screenshots

<table>
  <tr>
    <td align="center"><img src="docs/img/radar.png" width="250" alt="Radar"><br>Radar</td>
    <td align="center"><img src="docs/img/aircraft-detail.png" width="250" alt="Aircraft details"><br>Aircraft details</td>
    <td align="center"><img src="docs/img/aircraft-list.png" width="250" alt="Aircraft list"><br>Aircraft list</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/aprs-station-list.png" width="250" alt="APRS station list"><br>APRS station list</td>
    <td align="center"><img src="docs/img/aprs-weather-station.png" width="250" alt="Weather station"><br>Weather station</td>
    <td align="center"><img src="docs/img/aprs-messages.png" width="250" alt="APRS messages"><br>APRS messages</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/dmr-monitor.png" width="250" alt="DMR monitor"><br>DMR monitor</td>
    <td align="center"><img src="docs/img/aprs-beacon.png" width="250" alt="Beacon settings"><br>Beacon settings</td>
    <td align="center"><img src="docs/img/manual/home.png" width="250" alt="Home screen"><br>Home screen</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/radar-settings.png" width="250" alt="Radar settings"><br>Radar settings</td>
    <td align="center"><img src="docs/img/aprs-settings.png" width="250" alt="APRS settings"><br>APRS settings</td>
    <td align="center"><img src="docs/img/wifi-keyboard.png" width="250" alt="On-screen keyboard"><br>On-screen keyboard</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/sat-passes.png" width="250" alt="Satellite passes"><br>Satellite passes</td>
    <td align="center"><img src="docs/img/sat-satellite.png" width="250" alt="Satellite page"><br>Satellite page</td>
    <td align="center"><img src="docs/img/sat-pass.png" width="250" alt="Pass page"><br>Pass page</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/ham-clock.png" width="250" alt="Station clock"><br>Station clock</td>
    <td align="center"><img src="docs/img/ham-beacons.png" width="250" alt="Beacons"><br>Beacons</td>
    <td align="center"><img src="docs/img/ham-band-plan.png" width="250" alt="Band plan"><br>Band plan</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/ham-repeaters.png" width="250" alt="Repeater list"><br>Repeater list</td>
    <td align="center"><img src="docs/img/ham-repeater-detail.png" width="250" alt="Repeater details"><br>Repeater details</td>
    <td align="center"><img src="docs/img/ham-repeater-map.png" width="250" alt="Repeater map"><br>Repeater map</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/ham-menu.png" width="250" alt="HAM RADIO menu"><br>HAM RADIO</td>
    <td align="center"><img src="docs/img/manual/pota-list.png" width="250" alt="POTA spots"><br>POTA spots</td>
    <td align="center"><img src="docs/img/manual/log-list.png" width="250" alt="Logbook"><br>Logbook</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/ham-openings.png" width="250" alt="VHF/UHF openings"><br>VHF/UHF openings</td>
    <td align="center"><img src="docs/img/manual/radar-metar-list.png" width="250" alt="Nearby airports"><br>Nearby airports</td>
    <td align="center"><img src="docs/img/manual/ham-cw-decoder.png" width="250" alt="Morse decoder"><br>Morse decoder</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/ham-dtmf.png" width="250" alt="DTMF"><br>DTMF</td>
    <td align="center"><img src="docs/img/manual/gps-fix.png" width="250" alt="GPS"><br>GPS</td>
    <td align="center"><img src="docs/img/manual/aprs-map.png" width="250" alt="APRS map (on the board)"><br>APRS map (taken on the board)</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/dxc-list.png" width="250" alt="DX CLUSTER"><br>DX CLUSTER</td>
    <td align="center"><img src="docs/img/manual/rpt-path.png" width="250" alt="Line of sight to a repeater"><br>Line of sight to a repeater</td>
    <td align="center"><img src="docs/img/manual/ham-aurora.png" width="250" alt="Aurora"><br>Aurora</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/ham-sstv.png" width="250" alt="SSTV receiver"><br>SSTV receiver</td>
    <td align="center"><img src="docs/img/manual/ham-sstv-gallery.png" width="250" alt="SSTV gallery"><br>SSTV gallery</td>
    <td align="center"><img src="docs/img/manual/ham-sstv-send.png" width="250" alt="SSTV sending"><br>SSTV sending</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/manual/radio.png" width="250" alt="Talking on the radio (RADIO)"><br>Talking on the radio (RADIO)</td>
    <td align="center"><img src="docs/img/manual/radio-log.png" width="250" alt="Radio log"><br>Radio log</td>
    <td align="center"><img src="docs/img/manual/kiwi-listen.png" width="250" alt="HF listening with KiwiSDR"><br>HF listening with KiwiSDR</td>
  </tr>
</table>

Apart from the APRS map, these images come from the host simulation: the same drawing code as on the device, run with sample data. The callsigns, messages and satellite pass times shown are test data. The APRS map was photographed on the board's screen (the simulation does not download real map tiles).

## What it does

**Aircraft radar**
- Shows aircraft around a location of your choice on a radar screen with a rotating sweep.
- Merges data from volunteer ADS-B networks (adsb.fi and adsb.lol) or a local LAN `dump1090` / `readsb` receiver (`LOCAL ADS-B`) using a streaming JSON parser.
- Quick filters (`ALL / MIL / EMG / LOW<10k / HI>10k`) and aircraft list sorted by distance.
- Tap an aircraft for details: type, registration, altitude, speed, track, squawk, wind and route.
- Sound and LED alarm for aircraft squawking 7500 / 7600 / 7700.
- **Gliders and balloons:** gliders, paragliders and light aircraft from the Open Glider Network (off by default; the privacy choices of device owners are followed) and nearby weather / amateur balloons from SondeHub (asked only when UPDATE is pressed); in a list and on the aircraft radar. One chosen balloon can be followed live: its track on the radar, a height graph, a landing estimate made with the winds the balloon itself measured, SondeHub's own prediction on request, burst and landing alerts, and a QR code that opens the map on a phone; an air profile from the sonde's readings with a VHF/UHF ducting note; a status line on the home screen and the radar. Balloons heard by APRS join the same list.
- Airport weather: list of nearby airports (400 km), decoded METAR / TAF, runway crosswind/headwind readout (`RWY`) and flight category (NOAA Aviation Weather Center).
- Trails, smooth motion between updates, and aircraft that drop out of the data are kept for 90 seconds at an estimated position.

**APRS**
- Nearby APRS stations on an OpenStreetMap map (live, via a configurable APRS-IS server/port) with touch map pan (`^ v < >`, `CENTER`).
- Station details: last heard, distance, speed, comment; for weather stations temperature, wind, humidity, pressure, 1h / 24h / midnight rain and positionless `_` WX packets.
- Station list sorted by distance or by last heard.
- Optional position beacon and status text. Off by default.
- Messaging: send, receive, acknowledgements and retries; quick stations (preserving trailing space for WTSAPP prefixes) and quick texts; the last 35 messages are stored in NVS.
- Temperature, pressure and wind graph for weather stations (up to 24 hours, persisted atomically on the device).
- Emergency alarm: a packet with the Mic-E "Emergency" status turns the screen on, flashes the LED red and sounds the speaker.

**DMR monitor**
- Shows who is talking right now, and who talked recently, on the BrandMeister talkgroups you choose.
- You can listen to the calls (LISTEN; needs your DMR ID and hotspot password, decoded on the device with `mbelib-neo` Golay C0+C1 error concealment and 11-tap half-band FIR upsampling).
- 12-second **REPLAY** buffer to play back the last heard call.

**Satellites**
- Passes of eight built-in amateur satellites (ISS, SO-50, AO-91, PO-101, AO-123, CAS-3H, RS-44, FO-29) plus 2 custom NORAD `CATNR` slots over your location for the next 48 hours, in one list ordered by time.
- Satellite page: listen and transmit frequencies, tone, where the satellite is right now and its upcoming passes.
- Pass page: track across the sky, rise / peak / set times and directions, Sunlit/Eclipse (`SUN` / `ECL`) status, and frequencies corrected for Doppler.
- Optional alarm on the speaker before a pass (up to 6 alarms persisted in NVS).
- Doppler table: selectable `5 / 2.5 / 1 kHz` steps plus 100 Hz `LINEAR` mode for linear transponders such as RS-44 and FO-29.
- Orbit propagation (SGP4) runs on the device; orbit data is refreshed every 12 hours (or on demand via `REF TLE`) and stored on the device.

**MESH (Meshtastic)**
- Follows a Meshtastic network through its MQTT server: channel messages, nodes (list and map), position, battery and signal information; replies, emoji reactions and hop count (5.63). Sends messages the same way. No extra hardware needed.
- AES-128/256-CTR channel PSK encryption/decryption (`NONE`, default `AQ==`, or custom Base64 key), optional TLS (`8883`), custom port; connecting without an account (anonymous) to a server you choose yourself (the TA Mesh server needs membership). The channel key (PSK) is entered on the device only; the web panel never shows it and the backup leaves it out.
- The default server is the Turkish TA Mesh community server; also works with standard encrypted Meshtastic brokers (e.g. `mqtt.meshtastic.org`). Automatically switches to a regional coordinate grid map outside Turkey.
- Optional position sharing (approximate or exact), a packet log; messages and nodes are stored atomically on the device.
- Delivery state for direct messages (DELIVERED / NO ACK).
- With STAY CONNECTED, APRS and MESH remain connected in other modes; new messages are announced on screen, by the LED and with the chosen tone.

**HAM RADIO**
- Station clock: UTC and local time, locator, sunrise and sunset, day/night world map.
- NCDXF/IARU beacons: which one is on the air on which band right now, with distance and bearing.
- Band plan: the IARU Region 1 plan for 2200 m – 10 m and 6 m (QRP, FT8, emergency centres); the Turkish VHF and UHF plan with segments, repeater and simplex channels and calling frequencies.
- Repeaters: nearest-first list (`Code/repeaters.csv`, 637 validated entries) or a custom regional CSV uploaded via the web panel; band and mode filters (incl. `CROSS`), province map, frequency / shift / tone details, up to 12 user repeaters (`MY LIST`), line of sight to a repeater (terrain profile, Fresnel zone, repeater altitude, FSPL dB and estimated RX dBm).
- Propagation indicators: solar flux, Kp, solar wind (NOAA SWPC) and an **80m–10m Day/Night HF Band Condition Matrix**; merged 2-grid VHF/UHF openings with alerts (APRS-Agent by TA3HX); auroral oval with Southern Hemisphere support, VHF aurora and `VHF -> SEEN` visible aurora alerts.
- Site data (5.62; off by default): the APRS map fills at once from the collector on the project's site, the last 24 hours of a station are drawn on the map, and MY PACKETS shows who heard you by radio and the farthest direct reception. When the site does not answer the device works as before.
- Friend alert (5.31): a sound, distance and bearing when one of up to 8 chosen call signs is heard on APRS; marked on the map. Any SSID or one SSID.
- X-ray flares (5.34): the GOES X-ray class and the latest flare on the INDICES page; from M5 up a "HF fade-out on the daylit side" warning.
- Ionosonde and NVIS (5.34): foF2 and MUF from nearby ionosondes, the best NVIS band, a rough state of the 160 m–10 m bands.
- Proximity alert (5.33): a sound and a note when any APRS station comes within the distance you set (1-50 km); a moving-only option, your own call and objects never count.
- Weather and storm alert (5.32): current weather, 24 hours and 4 days of forecast for the home location (Open-Meteo); a short weather line on HOME and STATION CLOCK. When the forecast shows a thunderstorm within the hour, an on-screen "disconnect antennas" warning with an optional sound.
- APRS network (5.29): digipeater and gate statistics (silent ones flagged), the path of your own packets, frequencies announced on APRS, bulletins, telemetry graphs, range from PHG and a coverage circle on the map.
- APRS RF links (5.28): works out from the path of APRS packets who heard whom directly by radio; a list coloured by distance and lines on the APRS map. A VHF opening shows at a glance.
- Satellite map (5.27): the satellite on a world map with its footprint and ground track; type another station's locator to see how long you both have the satellite in view and the first common pass.
- Station altitude (5.26): the height of your location above sea level is found by itself from the averaged GPS altitude or, without a GPS, from a terrain model (Open-Meteo / Copernicus DEM), or typed in by hand; it is used in the satellite calculations.
- Propagation overview and the Moon (5.25): ALL VIEW gathers every propagation page on one screen; Moon phase, direction, rise / set and EME path loss (calculated offline); cards that explain what SFI, Kp, Bz and the other indicators mean.
- Colour themes and auto page cycle (5.23): GREEN / AMBER / RED (night) / AUTO NIGHT (turns red by itself at sunset); a station display that walks through the chosen pages every 15–60 seconds.
- APRS RF decoder (5.22): decodes 1200 baud AFSK sound from the radio's speaker through the microphone; lists APRS packets and adds them to the map without the internet. Receive only.
- VHF DX (5.21): sporadic E / tropo watch on 6 m and 2 m. Live reports for your area from PSK Reporter (QUIET / ACTIVE / OPEN), a tropo index and 72-hour chart from the Open-Meteo forecast, APRS packets heard far away without a digipeater; sound alert when a band opens.
- Tools: distance and bearing to a locator, antenna and RF calculator, phonetic alphabet, Q codes, RST, prefix-to-country lookup; Morse trainer with **Farnsworth** spacing and **Koch method (`L1..L40`)**, encoder (speaker) and 450–1650 Hz decoder with live pitch/SNR tuning bar (microphone); DTMF keypad and decoder; **10-mode SSTV** receiver and transmitter (Martin M1/M2, Scottie S1/S2/DX, Robot 36/72, PD 90/120/180; manual RX mode/`FORCE START`/slant trim, optional `CW ID` tail, 24-picture gallery, picture upload and send requests from the web panel).
- **Memory keyer** (TOOLS > KEYER): five CW texts and five voice recordings at one tap; the output is the speaker and the radio sends on VOX. With a radio on the companion board the same memories go straight to the radio from RADIO > KEYER (5.68). Texts and audio files are loaded from the web panel.
- DX CLUSTER: live spots from a telnet DX cluster (up to 10.5 GHz), optional RBN skimmer spots; band and mode filters, **WATCH** alert list (callsign, prefix and a word in the spot comment such as `?IOTA`), **new country / new band** marks from the device's own logbook with a **NEW** filter (no account, nothing asked over the internet), country, band plan segment, one tap to log the contact.
- KIWISDR (5.67): listen to HF over the internet through public KiwiSDR receivers around the world (AM, LSB, USB, CW); the list is sorted by distance and shows the number of listeners. LISTEN on a DX CLUSTER spot opens it on the receiver you choose.
- POTA spots: operators on the air from parks; filter, distance, `WATCH` highlight, and one tap to log the contact. The SOTA tab is ready but stays off until SOTA gives permission to use its data (`SOTA (OFF)`, no connection to sota.org.uk).
- Logbook: up to 500 contacts (QSOs); immediate atomic saves, UTC date/time edit, `FIND` search, `DUPE` warning, `STATS` summary, and ADIF 3.1.4 export (`D-STAR`, `2190m`/`630m`, POTA/SOTA `SIG`/`SIG_INFO`) from the web panel.
- Emergency frequencies (EMERGENCY): Turkish Ministry of Health disaster and health radio frequencies (standard decimal CTCSS tones) plus a new **IARU / INTL** tab (IARU R1 HF CoA, VHF/UHF calling, Marine Ch 16, Aviation 121.5 MHz — listening reference only).

**Radio (RADIO, with the companion board)**
- Talking from the screen through a handheld radio wired to the companion board (ESP32-C6) (5.65): push to talk (HOLD TO TALK), 16 channels, microphone level, test tone. One transmission lasts at most 10 seconds; the companion board stops transmitting when the button is released or the link drops. Tried with a TYT-5000: push to talk, channel selection and the test tone work, transmitted speech has interference.
- Memory keyer straight through the radio (5.68): one tap in RADIO > KEYER, 30 seconds at most. Channel list (a name and a frequency note for 16 channels) and an adjustable speaker threshold.
- Radio log (5.66): every received transmission is listed with date, time, channel and length (last 200 lines); the last 10 can be played back on the speaker, and the sound is erased at power-off.

**General**
- Starts on a tiled HOME screen: five modes, HAM RADIO, the radio, the station clock, GPS and the common settings.
- Everything is set up on the touch screen: WiFi network and password, location, callsign, units, **timezone / DST (`TIMEZONE`)**, screen rotation.
- Live system diagnostics page (`HOME > SETTINGS`, the `SYS INFO` button and `/api/diag`): heap/DMA, PSRAM, task stack headroom, FFat usage, WiFi and GPS/NMEA status.
- WiFi: three networks are stored with their passwords and the one in range is joined automatically; per-network location and data saver options.
- Web panel: for typing long texts from a phone or computer, backing up settings (`schema: 2`), uploading custom repeater CSVs, downloading the logbook, and updating firmware from a browser (**Web OTA**, gated by physical **ARM OTA** confirmation on the board); opened with the on-screen PIN, never shows passwords.
- Automatic screen-off, automatic speaker PA muting, and status and message indication with the on-board RGB LED.
- Sound settings: volume, separate message tones for APRS and MESH, satellite and emergency alarms, key click, quiet hours.
- GPS: position, locator and time from a GPS module wired to the board (header J5, IO19). Location can follow GPS automatically, clock syncs from GPS when offline, sky map (satellites and SNR), and per-QSO location in the logbook.
- Settings are stored on the device; HOME > SETTINGS > FACTORY RESET erases them all.

## Hardware

| Part | Status |
|---|---|
| ESP32-S3-LCD-EV-Board, main board v1.4 or v1.5 | Required |
| SUB2 display board (480×480, FT5x06 touch) | All features |
| SUB3 display board (800×480, GT1151 touch) | GT1151 touch and full menu/mode navigation (5.20, 14 MHz PCLK); compiled only, never tried on a board |
| Speaker (on the board's speaker output) | Optional; DMR audio, alert and message sounds, Morse and DTMF |
| GPS module (NEO-6M / NEO-7M / NEO-M8N) | Optional; header J5, the module's TX to IO19 |

Board revision and display type are detected at start-up.

## Installation

### 1. Arduino IDE

- **ESP32 board package** (Espressif). Compiled with 4.0.0; `sketch.yaml` / CI use 3.3.13.
- **Libraries** (from the Library Manager):
  - LovyanGFX (lovyan03, `1.3.1`)
  - ArduinoJson (Benoit Blanchon, `7.4.3`)

### 2. Folder layout

Arduino needs the sketch in a folder with the same name:

```
EVBoard_AirRadar/
├── EVBoard_AirRadar.ino
├── 40_uydu_ekran.ino     (satellite screens: pass list, pass page, live view, alarms)
├── 42_uydu_harita.ino    (satellite map: footprint, ground track, common window with another station)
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
├── 61_deprem.ino         (recent earthquakes from AFAD and the earthquake alert, HAM RADIO > EMERGENCY > QUAKES)
├── 62_gunun_bilgisi.ino  (tip-of-the-hour strip and the ISS on the STATION CLOCK map)
├── 63_yarismalar.ino     (contest calendar from the WA7BNM RSS feed, Turkish nets from Code/cevrimler.csv, Turkish shortwave broadcasts from Code/yayinlar.csv; HAM RADIO > ON AIR)
├── 64_gzip.ino           (opens gzip answers: inflate with CRC-32 check; SondeHub's predictions always come compressed)
├── 65_qr.ino             (small QR code generator: version 3-L, up to 53 characters)
├── 66_planor_balon.ino   (gliders from the Open Glider Network and balloons from SondeHub and APRS on the aircraft radar)
├── 67_balon_takip.ino    (following one balloon live: SondeHub MQTT over WebSocket, flight record, wind profile, landing estimate, SondeHub's own prediction, air profile and ducting hint, status line, radar track, graph, alerts, map QR)
├── 68_acilimlar.ino      (VHF / UHF OPENINGS pages: paged list and opening details)
├── 69_dx_yeni_ulke.ino   (DX CLUSTER: new country / new band marks from the device's own logbook)
├── 70_vhfdx.ino          (VHF DX module: PSK Reporter MQTT, tropo index, APRS direct)
├── 71_iyonosonda.ino     (ionosonde / NVIS page: foF2, MUF, NVIS band)
├── 72_rf_baglanti.ino    (APRS RF links: who hears whom directly, list and map layer)
├── 73_aprs_ag.ino        (APRS network: digipeaters, my packets, frequencies, bulletins, telemetry, PHG)
├── 74_arkadas.ino        (friend alert: a sound when a chosen call sign is heard on APRS)
├── 76_hava.ino           (weather forecast and storm alert, Open-Meteo)
├── 77_yakinlik.ino       (APRS proximity alert)
├── 75_tema_dongu.ino     (colour themes and auto page cycle)
├── 78_kutu_menuler.ino   (tile menus: PROPAGATION, DX & LOG, SETTINGS, mode menus)
├── 79_yayilim_ozet.ino   (propagation ALL VIEW, Moon / EME, index cards)
├── 80_web.ino            (web panel and web OTA)
├── 81_site.ino           (optional data from the project site: map fill, station trail, who heard me)
├── 85_kiwisdr.ino       (HF listening through public KiwiSDR receivers: receiver list, connection, sound)
└── src/
    ├── ambe/              (DMR voice decoder, mbelib-neo, GPL-2.0-or-later)
    ├── audio_dsp.h        (11-tap FIR upsampler & DMR replay buffer)
    ├── ham_extras.h       (HF band matrix, FSPL, Koch/Farnsworth, prefix/watchlist)
    ├── mesh_crypto.h      (Meshtastic AES-128/256-CTR PSK)
    ├── storage_atomic.h   (atomic .tmp + rename & CRC32 helpers)
    ├── link_proto.h       (S3 - C6 link protocol: COBS frames, CRC16, TLV fields, SHA-256; identical copy in HamDeckC6/src/)
    ├── link_audio.h       (audio over the link: test tone and stream meter; identical copy in HamDeckC6/src/)
    └── c6_fw.h            (the C6 firmware embedded in this firmware; generated by scripts/c6_embed.py)
```

Copy the entire `src/` folder and the other `.ino` files in the folder together with the sketch; the Arduino IDE compiles them automatically.

### 3. Tools menu

| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| PSRAM | OPI PSRAM |
| Flash Mode | QIO 80MHz |
| Flash Size | 16MB (128Mb) |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| USB CDC On Boot | Disabled |

If "ESP32 Dev Module" is selected the build stops with a `Bus_RGB` error; pick the S3 board. The partition scheme matters because map tiles, logbook and the SSTV gallery are stored in the FATFS partition.

### 4. Reproducible builds & validation (CLI / PlatformIO / CI)

- **Arduino CLI (`sketch.yaml`):** compile with pinned core (`esp32:esp32 3.3.13`) and library versions:
  ```bash
  cp sketch.yaml EVBoard_AirRadar/sketch.yaml
  arduino-cli compile --profile sub2 EVBoard_AirRadar   # or --profile sub3
  ```
- **PlatformIO (`platformio.ini`):** uses `pioarduino/platform-espressif32` (Arduino-ESP32 `3.3.13` / ESP-IDF `5.5`):
  ```bash
  pio run -e sub2   # or -e sub3
  ```
- **GitHub Actions CI (`.github/workflows/build.yml`):** compiles both `sub2` and `sub3` profiles and validates `Code/repeaters.csv` on every push/PR. When a new version reaches `main`, it puts the compiled files on the [Releases](https://github.com/sserkantan/HamDeck-ESP32/releases) page.
- **Internal RAM budget (`scripts/check_ram_budget.py`):** the automatic build compares the total of the static variables (`Global variables use`) with the limit in `scripts/bellek_butcesi.txt` and fails above it. Large tables are kept in PSRAM (version 5.52).
- **Repeater list validator (`scripts/validate_repeaters.py`):**
  ```bash
  python3 scripts/validate_repeaters.py
  ```

### 5. Upload

Connect the board through its UART port and upload (after initial flashing, subsequent updates can also be uploaded over WiFi via Web OTA after tapping **ARM OTA** under `HOME > SETTINGS > WIFI > WEB`). On first start the screen lists WiFi networks; pick yours and type the password on the on-screen keyboard.

## Usage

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

## Data sources

This project uses data from the services below. Each has its own terms; following them while using the device is your responsibility.

| Source | Used for | Note |
|---|---|---|
| [adsb.fi](https://adsb.fi) | Aircraft positions | Personal, non-commercial use; attribution required |
| [adsb.lol](https://adsb.lol) | Aircraft positions | |
| [adsbdb.com](https://www.adsbdb.com) | Routes and aircraft types | Volunteer-maintained database; not always correct |
| [OpenStreetMap](https://www.openstreetmap.org/copyright) | Map tiles | © OpenStreetMap contributors. Tiles are downloaded once and cached on the device |
| [Open Glider Network](https://www.glidernet.org) | Positions of gliders, paragliders and light aircraft (only with OGN switched on and in RADAR mode; area at most 150 km) | ODbL. The privacy choices in the device database are followed; data is not stored or passed on |
| OGN device database (ddb.glidernet.org) | Privacy choice and registration of the devices seen (only the ids seen; at most every 20 seconds, at most 12 ids; each device once) | Same rules as OGN |
| [SondeHub](https://sondehub.org) | Weather radiosondes and amateur balloons nearby; the live stream of the one balloon followed while TRACK is on | CC BY-SA 2.0. Regular polling is not wanted: the list is asked only when UPDATE is pressed, at most every 10 minutes; live following uses the WebSocket / MQTT stream they recommend, subscribed to one topic. The landing prediction (`/predictions`) is asked only on the user's action: once when TRACK is pressed and when the estimate area of the page is tapped, at most every 5 minutes for the same balloon; never by itself. Flight history is not requested |
| APRS-IS | APRS stations and messages; position beacons of the stations named in VHF / UHF openings (at most 20 call signs added to the filter); balloons among the packets that arrive also join the GLIDERS list (no connection or filter is added for that) | For licensed amateurs |
| The project's site (hamdeck.serkantan.com.tr) | With SITE DATA on: APRS stations around you, the trail of a station, who heard you (the site listens to APRS-IS read-only) | **Off by default.** Sent: position rounded to two decimals and the radius; for TRAIL the station's name; for MY PACKETS your call sign. The map once on entering APRS (again when the area grows or after more than 10 minutes away), who heard you at most every 5 minutes; after an error it waits 1, 5, 30 minutes |
| BrandMeister | DMR activity and voice (Open Terminal) | Undocumented interface; this mode stops working if it changes |
| [CelesTrak](https://celestrak.org) | Satellite orbit data | The same data must not be requested often; the device asks every 12 hours and waits 6 hours after an error |
| [TA3UFS band plan](https://github.com/firatsoygul/TurkiyeAmatorRadyoBandiPlani) | Turkey VHF/UHF band plan | v2024.02.28, GPLv3; only the frequency information is typed into the code. The regulations in force are what counts |
| [IARU Region 1](https://www.iaru-r1.org) | HF (2020) and 50 MHz (VHF Handbook v10.03) band plans | Only the frequency information is typed into the code. Recommendations; BTK allocations are binding |
| [Open-Meteo](https://open-meteo.com) | Terrain elevation for the repeater line of sight and for the station altitude (Copernicus DEM GLO-90); pressure-level forecast for the VHF DX tropo index; weather forecast for the WEATHER page, the HOME / clock weather line and the storm alert | Free for non-commercial use, CC BY 4.0 ("Open-Meteo.com" is shown on the page); one request per profile, one per location for the altitude, every 3 hours for tropo, every 30 minutes for the forecast and only while WEATHER / HOME / the clock is open or the storm alert is on |
| [PSK Reporter](https://pskreporter.info) (Philip Gladstone N1DQ), [MQTT feed](https://mqtt.pskreporter.info) by Tom Fanning M0LTE | VHF DX: 6 m and 2 m reception reports | Own locator square and its 8 neighbours only, one connection; on a drop it retries with a delay growing to 2 minutes |
| [DXMAPS DX cluster](https://dxmaps.com/dxcluster.html) | DX CLUSTER spots and RBN skimmer spots | Telnet, read-only without registration; the device sends no spots. Another cluster can be chosen |
| [rx.linkfanel.net](http://rx.linkfanel.net) (Pierre Ynard) and [KiwiSDR](http://kiwisdr.com) receivers | HF listening: receiver list and sound (only while the KIWISDR page is open) | List: on opening the page if older than 24 hours, by hand at most once an hour. Sound: one receiver at a time, closed on leaving the page or after 30 minutes without a touch. `*.proxy.kiwisdr.com` receivers are not used; the limit an owner sets for apps is respected |
| [Natural Earth](https://www.naturalearthdata.com) | Land outlines of the world map, province borders of Turkey | Public domain |
| [NOAA SWPC](https://www.swpc.noaa.gov) | Solar flux, Kp, solar wind; GOES X-ray class and latest flare (`xray-flares-latest.json`) | Public data; the file format changed in March 2026, the device reads both; the X-ray file is fetched with the others, every 30 minutes while the page is open |
| [WA7BNM Contest Calendar](https://www.contestcalendar.com) RSS feed | Contest names and times for the CONTESTS page | The terms make automated access, beyond the uses they list, subject to written permission; the listed use of RSS is club and non-profit websites (with label and link). Use by a device is not expressly covered: **on by the project owner's decision**, asking for permission is recommended. One file, only while the page is open and the list is older than 12 hours; by hand at most once an hour. Switched off with `CONTEST_RSS_ALLOWED 0` |
| [TA73](https://ta73.com.tr/telsiz-cevrimleri) nets guide | Nets in Turkey for the NETS view | The device never contacts this site: the list was compiled by hand on 2026-12-15 into `Code/cevrimler.csv` in the repository (the site says its content is compiled from public sources and offered free; it publishes no reuse terms). The device downloads the file from the project's own repository, only while NETS is open and once in 24 hours |
| [AFAD](https://deprem.afad.gov.tr) earthquake event service | M3+ earthquakes of the last 24 hours for the QUAKES page and the alert | Official service without a key; AFAD asks to be contacted for commercial use (the project is not commercial). With ALERT on, every 5 minutes in the background (15 with data saver), otherwise only while the page is open; by hand at most once a minute; not in DMR mode |
| [TRT](https://radyo.trt.net.tr/frekanslar) Voice of Türkiye frequency table | Turkish broadcasts on shortwave for the SWL view | The device never contacts TRT: the table was compiled by hand into `Code/yayinlar.csv` in the repository (season 25 Oct 2026 - 28 Mar 2027; to be updated every season). The device downloads the file from the project's own repository, only while SWL is open and once in 24 hours |
| [GIRO](https://giro.uml.edu) ionosondes, through [prop.kc2g.com](https://prop.kc2g.com) | foF2, MUF(3000), hmF2 for the IONOSONDE page | GIRO data is CC BY-NC-SA 4.0: educational and non-commercial use, with attribution (shown on the page). KC2G states no separate terms for the file; enabled because the project is non-commercial. One file, every 30 minutes and only while the page is open. For commercial use switch it off with `KC2G_API_ALLOWED 0` |
| Repeater list (`Code/repeaters.csv`) | Repeaters in Turkey | Compiled from the Telsizcilik.com, TA73, Amatör Telsizcilik, AKRAD and TRAC pages; validated with `scripts/validate_repeaters.py` (637 entries), not verified on the air |
| [AMSAT](https://www.amsat.org/fm-satellite-frequency-summary/) | Satellite frequencies | Typed into the code (November 2026); frequencies and operating schedules change |
| [POTA](https://pota.app) | Stations on the air from parks | Every 3 minutes (10 with data saver), only while the page is open |
| [SOTA](https://www.sota.org.uk) | Stations on the air from summits (`api2.sota.org.uk`) | **Off:** never contacted until SOTA gives permission (`SOTA_API_ALLOWED 0`) |
| [APRS-Agent](https://aprsagent.com) (TA3HX) | VHF/UHF propagation openings | Used with TA3HX's permission; every 30 minutes |
| [NOAA Aviation Weather Center](https://aviationweather.gov) | METAR / TAF | Public data; every 10 minutes while the page is open. Not for flight planning |
| Turkish Ministry of Health frequency table | Emergency frequencies page | With standard decimal CTCSS tones; a listening reference only |

## Security and privacy

- **Use only your own callsign.** The APRS-IS passcode is computed from the callsign, so the device can transmit under any callsign typed into it. The licence holder is responsible.
- **Beaconing is public and archived.** It is off by default; when on, the position is sent with 1–2 km of ambiguity.
- **Passwords are stored on the device unencrypted** (the WiFi password and, if entered, the BrandMeister hotspot / MQTT password).
- **Server certificates are not verified** on encrypted connections.
- **Web OTA and web panel:** the panel is protected by `Host`/`Origin` CSRF checks and a one-time 6-digit PIN; Web OTA firmware upload is refused unless physically confirmed with **ARM OTA** on the device screen (auto-disarms after 120 s).
- **When sending SSTV, the transmission is your responsibility.** The board plays the audio; the radio goes on air with VOX or your PTT. Keep `ID ON` and optionally `CW ID ON` for identification; background alerts are locked out during countdown and TX. A send request left from the web panel does not start by itself; it is confirmed with START on the device.

## Known limits

- **Coverage depends on volunteer receivers.** An aircraft or station visible on commercial services may not appear here (you can add a local `dump1090`/`readsb` receiver).
- **Route information can be wrong.** Records that contradict the aircraft's position and heading are hidden, but a wrong record that looks plausible can still be shown.
- **DMR audio is decoded in software.** LISTEN plays the AMBE+2 voice from BrandMeister with an open-source decoder on the device (OpenDMR / `mbelib-neo`, Golay C0+C1 error concealment + 11-tap FIR upsampling); it sounds a little more metallic than a radio. On DMR the device only listens; talking needs extra hardware (see Planned).
- **The APRS station list is lost at power-off.** APRS messages (the last 35) and armed satellite alarms (up to 6) are stored in NVS; MESH messages (the last 40) and nodes (80), the logbook (500 QSOs), weather station graphs (the last 24 hours) and the 24-picture SSTV gallery are stored atomically (`.tmp` + `rename`) in FFat.
- **The device does not know whether a satellite is switched on;** it only computes where it is in the sky and whether it is sunlit or in eclipse. Some satellites work on a schedule or only in sunlight.
- **The built-in satellite list has eight satellites** (frequencies written into the code), plus 2 custom NORAD `CATNR` slots.
- **Message text** is limited to 64 characters, ASCII only.
- **DMR mode downloads continuously** (roughly 25 MB per hour).
- **The board cannot press PTT when sending SSTV:** the radio's VOX or a manual PTT is needed. Because the board drives a Class-D BTL speaker amplifier, use an audio isolation transformer and attenuator when connecting via `CABLE`.
- **Map storage, the logbook, MESH records, weather history and the 24-picture SSTV gallery share the FFat partition** (APRS messages live in NVS). Since 5.18.1 CLEAR MAP CACHE deletes only the map tiles; if the storage cannot be opened nothing is erased (5.19.1). Only FACTORY RESET formats it. Back up important records from the web panel.

## How it was tested

The code runs in a PC simulation that stands in for the hardware and the network services (the [`sim/`](sim/README.md) folder; GitHub Actions runs it on every push): in 5.68.0 all 2517 checks pass (touch flows, storage files and recovery after a power cut, the CW / DTMF / SSTV decoders, the AMBE+2 decoder against a reference decode made on the PC, the web panel). Up to 5.30.0 it was also compiled locally without errors with the ESP32-S3 toolchain (board package 4.0.0, with the Arduino IDE's automatic prototype rule); since 5.31.0 the code is compiled only by GitHub Actions. The 5.31 friend alert, the 5.32 weather page, the 5.33 proximity alert, the 5.34 X-ray / ionosonde pages and the 5.35 DX CLUSTER additions (new-country marks, comment words) were tried on the board on 2026-12-14 and worked. **The 5.35.1 ALL VIEW fix, the 5.36 openings list / details page, the 5.37–5.38 station places in openings (APRS-IS filter) and the 5.39–5.40 gliders / balloons / balloon following (OGN, SondeHub; not tried against the real servers) were tested only in simulation; the APRS RF decoder has not yet been tried with audio from a real radio.** The APRS packet parser was compared with `aprslib`, satellite orbits with `sgp4` and `skyfield`; the repeater list is checked with `scripts/validate_repeaters.py`. Features up to 5.19.1 were confirmed on an ESP32-S3 EV Board v1.5. Version 5.22.0 was tried on the SUB2 (480×480) board (2026-12-09): opening of older stored files, the split modules, VHF DX, the APRS RF decoder and the 5.20.1 fixes. **The 5.23 themes and page cycle the 5.24 tile menus and the 5.25 propagation overview / Moon page were tested only in simulation. SUB3 (800×480) touch support has only been compiled; it has not been tried on any board.** GitHub Actions compiles the code with `arduino-cli` for SUB2 and SUB3 on every push.

## Planned

Software comes first; extra hardware is left for last. The order may change; this is intent, not a promise.

**Software**
- Completing the repeater list (remaining TRAC records) and reviewing flagged rows.
- Faster satellite pass calculation.
- **DMR improvements** (on the BrandMeister Last Heard feed; ideas from bm_monitor, VoxDMR, BrandMeister Dashboard and DMRHub, no code taken):
  - Followed stations: a sound when a callsign or DMR ID on the list talks on any talkgroup; tap to listen to that group.
  - Private call alert: calls addressed to your own DMR ID.
  - Active talkgroups board: tiles for watched and 286 groups with the current talker and last activity; tap to listen.
  - Keeping the call log, downloading it as CSV from the web panel; today's busiest stations and groups.
  - Talker Alias: showing the name sent by the talker's radio, when the feed carries it.
- **Installation and upkeep:**
  - A one-click install page in the browser (over USB, no Arduino IDE), without erasing the user's stored data. Example: microHAMCLOCK (install with esp-web-tools, then set Wi-Fi, call sign and locator on the same page over Web Serial); Micro Radar APRS (rodrigoux; four-part manifest, leaves NVS untouched, "Erase device" left unticked).
  - Taking a screenshot with the BOOT button and downloading it from the web panel.
  - Experimental: a bounce buffer in the display driver to reduce picture shift during flash writes and heavy network traffic (behind a compile flag, off by default). Example: YT3CT AmateurRadioClock (ESP32-S3, 1024×600 RGB panel, ESP-IDF): a 10-line bounce buffer; running code from PSRAM turned off; TLS buffers in PSRAM (internal RAM is fragmented between WiFi, the panel's DMA and the UI).
- **Code layout:** continuing to split the main file into modules (LOGBOOK, DX CLUSTER, HAM tools, METAR; then repeaters, propagation, the satellite maths core, MESH, APRS, DMR, WiFi).
- **Web panel:** editing and deleting contacts in the logbook, ADIF import.
- **QR code on screen:** a code to scan with a phone, to join the device's Wi-Fi network during first setup and to open the panel's address on the WEB page (ricmoo/QRCode, MIT, or ESP-IDF's `qrcode` component). Idea from HamClock-CYD (abruster).
- **Companion board (ESP32-C6), in progress:** the first stage of the link arrived in 5.53 (three wires, handshake, pulse; base firmware for the C6 in the `HamDeckC6/` folder; SETTINGS > C6 BOARD). 5.54 added updating the C6 through this board (the C6 firmware is embedded in this firmware, SHA-256 check, fallback). 5.55 moved the GPS receiver to the C6 (C6 IO10; sentences flow over the link). 5.57 to 5.59 brought audio over the link (16 kHz, lossless on the board). 5.65 added talking through a handheld radio, 5.66 the log of received transmissions and 5.68 the keyer sending straight through the radio (HOME > RADIO). Next: removing the interference in transmitted speech (with the new circuit board), recovery lines (EN / BOOT). The whole design: the modules (radio, GPS, sensors, measurement) will hang on an ESP32-C6; the C6 computes, this board displays. Between them a binary frame protocol on one UART (COBS + CRC16, tagged fields), safety rules enforced on the C6 itself (it stops transmitting if the S3 goes silent) and programming the C6 through this board. With the box closed only this board's USB is reachable from outside. Design draft (in Turkish): [docs/BAGLANTI_PROTOKOLU.md](docs/BAGLANTI_PROTOKOLU.md).
- **Next steps for the radio recordings (discussed, 2026-12-23):** speech to text (a recognition service through the project site; paid, off by default), listening and recording in the background, playing / downloading recordings in the web panel, SSTV reception from the radio audio.
- **Listening to HF / FM without the internet with an SI4732 receiver module:** LW, MW, SW and FM; SSB with a patch. Control over I2C, analogue audio. A ready module with its crystal on board instead of the bare chip. Library candidate: PU2CLR SI4735; its licence will be read before it is added.
- **Decoding weather radiosondes off the air:** RS41 and similar, 400-406 MHz. Depends on the RTL-SDR work; for now sondes are shown only through SondeHub.
- **Ideas from ESP32-HAM-CLOCK 1.3:** a screen that dims by itself at night; HamAlert (needs an account: if added, a row comes to the ACCOUNTS page).
- **APRS over radio (including transmit):** an AFSK transmitter (we have a decoder, no encoder yet), digipeater and iGate functions (SSID / packet type filters, several beacons, automatic digipeating when the internet is down), support for an external KISS TNC, and an audio + PTT interface for a handheld or mobile radio. Source notes (in Turkish): [docs/BAGLANTI_PROTOKOLU.md](docs/BAGLANTI_PROTOKOLU.md) section 12 (Esp32AprsAIO, BravoDIGI, the classic interface schematic, HAM Operator Toolbox, ESP32APRS Audio / vp-digi, PA2RDK APRS Transceiver).
- **KISS TNC over the network:** HamDeck's AFSK modem (with the SA868 or an external radio) offered as a TCP KISS TNC over Wi-Fi and announced over mDNS (phone apps find it by themselves, as with the CA2RXU iGate), so programs such as APRSdroid, Xastir or YAAC can use HamDeck as their modem. Transmitting still goes through HamDeck's safety rules. Idea from esp32-tnc (W0SIG).
- **Measuring the AFSK decoder:** counting how many packets we decode from a known test recording (after checking its terms).
- **APRS device type:** the software / device that sent a packet (from its destination address, e.g. `APBK20` = BravoDIGI) on the station page. The code has no such table yet; to decide: a short list of our own, or the aprs-deviceid database (its licence must be checked against GPLv3).
- **FT8 / FT4 nearby:** stations and bands heard on HF by receivers in your own grid square, from the PSK Reporter query service (at most one query every 5 minutes). Idea from cyd-dashboard.
- **Official weather warnings:** warnings for your province from the Turkish State Meteorological Service (MGM) or MeteoAlarm (yellow / orange / red), shown together with the lightning alert. Source and terms of use to be checked. Idea from HamDash and DX Live Panel (YO2CR).
- **Home weather station:** receive the readings a home Wi-Fi weather station sends (Ecowitt / Wunderground "customized server" format; WS View Plus models such as Sainlogic, Froggit, Misol); temperature, pressure, humidity, wind and rain on screen and as an APRS weather packet. No extra sensors needed. Idea from MeteoFrame (YO2CR).
- **Who hears me (HF):** reception reports for your own call sign (including `/P` and `/M`) from the PSK Reporter MQTT feed; a list (band, SNR, distance) and dots on the day/night map. The MQTT connection already exists for VHF DX. Idea from microHAMCLOCK.
- **HF listening (KiwiSDR), what is left:** listening arrived in 5.67.0. Next: a board test with real receivers, listening from a POTA spot, suggesting the receiver likely to hear a spot, waterfall, a receiver the user adds, Morse read by the existing CW decoder; FT8 decoding later (ft8_lib, MIT). Ideas: Esp32-KiwiSDR-client (Edunts5962, MIT), ESP32_KiwiSDR (radiolab81), ESPica32 (rbnpou); no code taken.
- **Internet radio (RADIO STREAM page):** station list, play / stop, volume, name of the current track. Idea: yoRadio (e2002, GPL-3.0); no code taken (its old I2S driver conflicts with the new one, and the licence of its Helix MP3 / AAC decoders is not GPL-compatible). Decoder candidate minimp3 (CC0): MP3 streams only at first. The audio path is 16 kHz mono; it cannot run together with DMR, radio listening or SSTV.
- **APRS via satellite:** packets digipeated by RS0ISS (ISS) and other APRS satellites (e.g. DP0SNX, YB0X-1) seen on APRS-IS; who is active during a pass, shown together with the satellite pass alarm. Idea from ESP32-satellite-aprs-bot (rberaldo).
- **Unattended alerts for balloons:** a "a balloon is landing nearby" alert needs regular polling; SondeHub is to be asked first (they do not want regular polling). In 5.42.0 the prediction of the chosen balloon is fetched only when the user asks.
- **Which bands a duct carries:** 5.43.0 finds a duct's base, top and strength but does not work out which bands it would carry; that follows once the cut-off wavelength formula is confirmed from a reliable source.
- **"Heard near me" filter in DX CLUSTER:** 500 / 1000 km, by the spotter's country. It needs country coordinates, which the prefix table on the device does not have (they come with the `cty.dat` item below). The new country / new band marks were done in 5.35.0. Idea from DX Live Panel (YO2CR).
- **Geostationary dish angles:** azimuth, elevation and LNB skew from your location for QO-100 (Es'hail-2, 25.9° E) and the Türksat satellites, on the satellite page. Idea from TA1KE's Station Dashboard.
- **Weather and Turkish satellites:** weather satellites that are still transmitting (Meteor-M2 series, 137 MHz LRPT) plus İMECE and Göktürk-1 in the satellite list. Satellites are grouped (amateur, weather, Turkish), each with its own "show in list" and "remind me at pass" setting. Idea: TA1KE's ham station dashboard.
- **Completing the interface language (English / Turkish):** the language choice arrived in 5.60.0 (SETTINGS > DISPLAY; a font with Turkish letters, 1423 texts). Left: the detail lines not translated yet, the web panel, a Turkish Q keyboard and the fit check at 800 width (SUB3); done page by page. Fields such as callsign and locator keep the English keyboard. Idea: TA1KE's ham station dashboard.
- **HamAlert (optional):** alerts the user sets up with their own hamalert.org account (DX cluster, RBN, POTA, SOTA), received over telnet and shown next to the WATCH list in DX CLUSTER. The account details are stored on the device and are not part of the web backup. Idea from ESP32-HAM-CLOCK (SP3KON / Tom50505050).
- **DXCC lookup with `cty.dat` and HamQTH:** first the offline AD1C `cty.dat` prefix database (as TA1KE's Station Dashboard does): it brings the DXCC entities and their coordinates; the new-country marks of 5.35.0 use the prefix table on the device for now. The file's terms of use could not be read on 2026-12-14 (country-files.com is closed to automated access); the page has to be read by hand or AD1C asked, and until then the file is not added to the project. If that is not enough, ask HamQTH for the country of special call signs and DXCC exceptions where the prefix table is wrong (results kept on the device, the same call sign is not asked again). The service's terms of use will be checked first. Idea from ESP32-HAM-CLOCK.
- **Phone notifications (optional, ntfy):** events such as friend alert, APRS emergency, new country or a satellite pass sent to the free ntfy app; the topic name must be hard to guess (on the public server anyone who knows the topic can read it). Idea from DX Live Panel (YO2CR).
- **NanoVNA connection:** plug a NanoVNA into the board over USB for antenna measurements (SWR curve, frequency of lowest SWR, R + jX, band buttons, spoken SWR; later coax length / loss, Smith chart, recording and viewing in the web panel). The board becomes the USB host.
  - Open questions: the NanoVNA model (H / H4 use text commands, V2 / LiteVNA a binary protocol); the USB lines (GPIO19/20) share a pin with the GPS, so the two cannot run at the same time: either they take turns or the GPS moves to another pin; whether the board can supply 5 V to the NanoVNA.
  - The USB side cannot be tested in the simulator; it will be done step by step at the board with the device in hand.
- **GPS for a fixed station:** fixing the home position by averaging (altitude was done in 5.26).
- **What is left of the memory keyer:** CW texts and speed in the backup file; KEY, PTT and paddle lines for an external HF radio (voice memories and tone CW in FM arrived in 5.68). Design: [docs/BAGLANTI_PROTOKOLU.md](docs/BAGLANTI_PROTOKOLU.md) section 5.2.
- **Balloon logbook:** a kept list of the tracked balloons (serial, date, burst altitude, estimated and real landing place).
- **Kandilli earthquakes:** a second source beside AFAD, once the terms of the page can be read.
- **Turkish shortwave broadcasts of other stations:** the SWL list is TRT only for now; when a reliable schedule source that may be used is found.
- **What is left of the menu work:** HOME and SETTINGS of the mode menus as bottom buttons; GLIDERS split into gliders and balloons.
- **Project web site:** introduction, manual and install page; then tools that run in the browser and need no service permission (repeater list and map, band plan, calculators, Moon / EME, logbook). Live-data pages only after each data service's terms for use on a public site are clear. A copy of the firmware running unchanged in the browser will be tried as well.

**Extra hardware**
- **GPS (NEO-6M / NEO-7M / NEO-M8N):** position, locator, speed, time, following the position automatically, clock from GPS, sky map (5.7, 5.16). Still to come: mobile APRS and MESH position, nearest repeater alert, track log.
- **433 MHz LoRa (Ra-01):** LoRa-APRS (433.775 MHz) and Meshtastic 433 MHz without internet. Instead of the Ra-01 (SX1278) an SX1268 module (e.g. EBYTE E22-400M22S / M30S) may be used: less frequency drift with temperature, steadier on narrow bandwidths (recommended by esp32_loraprs and LightGateway). RadioLib as the driver (jgromes, MIT; SX126x / SX127x, plus AFSK, AX.25, APRS, Morse, RTTY, SSTV and SSDV layers). Reference: CA2RXU LoRa APRS iGate (richonguzman, GPLv3; channel activity detection + DIFS for channel access, transmit over-temperature protection, TNC2 / KISS; the common software of the LoRa APRS network, the yardstick for compatibility). Sources: esp32_loraprs (sh123; KISS over BLE / TCP, iGate, digipeater; GPLv3), LightGateway (lightaprs). With an SX1268 E22-400M30S also digital voice over LoRa or FSK (Codec2 / OPUS): it could talk to esp32_loradv (sh123, GPL-2) devices in the same mode; legal status and band plan first. With the same SX1278 / SX1268 also: RS41 radiosonde reception (channel scan, bearing to the landing spot) and 433.92 MHz OOK wireless thermometers (Temp433 protocols, Apache 2.0); example: OK5TVR LoRa APRS & Radiosonde Terminal.
- **Heltec V3 (868 MHz):** bridge to the Meshtastic 868 MHz network; a setup where 433 and 868 work together.
- **Sensors (BMP280, DHT22):** temperature, pressure and humidity; sent as APRS weather. DHT read with the RMT unit (not affected by WiFi timing jitter; YT3CT AmateurRadioClock found CPU polling unreliable).
- **Station power relays:** switch the supply of station equipment (radio, router, Raspberry Pi) with relays; named buttons, a schedule and a "ping watchdog" (if a device stops answering, cut and restore its power). The web panel stays PIN-protected; a relay that feeds a transmitter follows the safety rules of the link protocol. Idea from RelayController (LC1973).
- **Controlling an HF radio by CAT:** over a serial link (RS232 / TTL) with Kenwood TS-480 commands; read frequency and mode, confirmed QSY when you tap a DX or POTA spot, out-of-band warning. Only commands on an allow list are sent (no transmit, power, antenna or menu commands). Ideas from TA1KE's Station Dashboard and DX Live Panel (YO2CR).
- **Antenna rotator:** turn the antenna by tapping the map, a DX spot or a satellite pass; follow a satellite through its pass. Through a GS-232 interface (Yaesu G-450 / G-1000 / G-5500 and similar) or a Hamlib `rotctld` on the network. Idea from Rotor Panel (YO2CR).
- **Battery and INA219:** portable use, battery voltage and consumption display.
- **Really switching the backlight off:** on this board the backlight cannot be switched off in software, so screen sleep is a black screen for now (the light stays on and keeps drawing current). If the board schematic shows the backlight driver's enable pin and it can be wired to a free pin or an IO expander, sleep will turn the light off; with a PWM-capable pin brightness can be set too. TA1KE's dashboard does this on its own board (Waveshare 4.3) through an IO expander output.
- **Talking on DMR:** there is no open, legal AMBE+2 encoder, so it needs one of two routes: an MMDVM_HS / JumboSPOT board on a UART (connects to BrandMeister as a registered hotspot; the handheld does the voice coding) or an AMBE hardware chip (e.g. ThumbDV).
- **SA868S and SA818:** UHF and VHF modules for analogue radio contacts through the device.
  - The board will have a low-pass filter (harmonic suppression) at the module output and a 50 Ω matched RF path.
  - One LED each for PTT and COS (so a stuck transmitter shows even if the screen freezes) and a resettable fuse on the supply.
  - Transmit permission check: by licence class and band plan; not only the centre frequency but the whole occupied range (centre ± half the bandwidth) must lie in a permitted segment. Plus a "bench mode": transmit only into a dummy load by cable, switched on after a confirmed warning, switched off by itself at power-off. Idea from HAM Operator Toolbox (DO6SJR).
  - Radio functions: channel scan, memories, frequency + shift + CTCSS from the repeater list with one tap, a position beacon after each transmission, an SWR meter (with a bridge); sending SSTV pictures by radio (PD120 and similar). Ideas from PA2RDK ESP32 144 MHz APRS Transceiver (MIT, DRA818) and SSTV-and-Beyond (Tysonpower, ESP32-CAM + SA818). SSTV needs no DAC: DDS with a sine table on a PWM output is enough (Portable ESP32-S3 SSTV generator, ZS6EG); shielded audio and PTT cables and ferrites keep the radio's RF out of the board.
  - Parrot (simplex) repeater and audio check: when the squelch opens (COS line, not VOX), record the incoming audio and play it back with PTT; call sign in Morse, recording and transmit time limited, audio handled on the EV-Board as in the link protocol. Whether unattended operation needs a licence will be checked. Idea from esprepeater (phmougin).
  - Transmit safety: push-to-talk is released when the link drops, when no audio arrives, and after 120 seconds at most; only one source may transmit at a time. The module's power select pin (H/L) is only driven open drain, never pulled to 3.3 V. Receive audio goes to the ADC through a coupling capacitor and a 1.65 V bias, transmit audio through an attenuator of about 1/100. Example: rdio (loopmasta; SA818S / DRA818 carrier board and 7th-order Chebyshev low-pass filters for 2 m / 70 cm, KiCad, generated by scripts; the filters are not yet built or measured; its software is unpublished, ideas only).
- **RTL-SDR receiver (USB):** a trial of reading samples from an RTL2832U receiver on the board's USB port (a separate test sketch exists; it waits for a powered OTG Y cable because the port supplies no 5 V).
- First step: finding free pins from the board schematic; an I/O expander or a companion ESP32 if pins run short.

## Acknowledgements

- [LovyanGFX](https://github.com/lovyan03/LovyanGFX) and [ArduinoJson](https://arduinojson.org)
- Espressif: board support package and display and audio codec drivers (pin assignments and set-up sequences come from there)
- The volunteers behind adsb.fi, adsb.lol, adsbdb and OpenStreetMap
- CelesTrak (T.S. Kelso) and AMSAT; the SGP4 method as published by Vallado et al.
- APRS-IS server operators
- The BrandMeister team; the `callrec` and `pyspot_rx` projects (the Open Terminal protocol was learned from them)
- [OpenDMR](https://github.com/MW0MWZ/OpenDMR) (MW0MWZ) and the `mbelib-neo` / `mbelib` and PFFFT developers: the DMR voice decoder (uses `mbelib-neo`'s built-in `ecc.c` Golay C0+C1; duplicate G4KLX `cgolay24128` tables removed)
- [APRS-Agent](https://aprsagent.com) (TA3HX): VHF/UHF propagation opening data and permission to use it
- POTA, NOAA SWPC and NOAA Aviation Weather Center: open data services
- TA3OPS: the idea of the memory keyer (from the manual of his ESP32-S3 memory keyer; no code was taken)

## License

**GNU GPL v3.0 (`GPL-3.0-or-later`, `LICENSE`).** Since `v5.20.0`, the project is distributed under **GNU GPL v3.0 (`GPL-3.0-or-later`)** for full compatibility with GPLv3+ upstream adaptations (`mircemk`), GPLv3 band-plan data (`TA3UFS`), and the `GPL-2.0-or-later` DMR voice decoder (`EVBoard_AirRadar/src/ambe`, [OpenDMR](https://github.com/MW0MWZ/OpenDMR) / `mbelib-neo`, using its built-in `ecc.c` Golay C0+C1). Versions 5.8–5.19.1 were distributed under GPL v2.0, and earlier versions under the MIT license.

The decoder source is provided for educational purposes; the AMBE+2 method may be covered by patents in some countries. Check the rules where you live before using it.

73
