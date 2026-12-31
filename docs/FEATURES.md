# Features

[← Home](../README.en.md) · [User manual](MANUAL.md) · [Türkçe](OZELLIKLER.md)

## All features

**Aircraft radar**
- Shows aircraft around a location of your choice on a radar screen with a rotating sweep.
- Merges data from volunteer ADS-B networks (adsb.fi and adsb.lol) or a local LAN `dump1090` / `readsb` receiver (`LOCAL ADS-B`) using a streaming JSON parser.
- Map under the radar: coasts, lakes, country and Turkish province borders, airports and runways (built in, not downloaded).
- Rain forecast layer (off by default): the rain of the current hour from the ICON-EU model of DWD is drawn with dots on the radar; it is not a weather radar measurement.
- Satellite lightning layer (off by default): flashes of the last 30 minutes on the radar; with the STORM alert on, a sound for a flash within 50 km. WEATHER > MORE: dew point, cloud, visibility, snow, storm energy, air quality, desert dust.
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
- Look settings (5.78): filled or outline style, three fonts, round or square corners. A quick panel pulled down from the top edge changes the volume on any page.
- Colour themes and auto page cycle (5.23): GREEN / AMBER / RED (night) / AUTO NIGHT (turns red by itself at sunset); a station display that walks through the chosen pages every 15–60 seconds.
- APRS RF decoder (5.22): decodes 1200 baud AFSK sound from the radio's speaker through the microphone; lists APRS packets and adds them to the map without the internet. Receive only.
- VHF DX (5.21): sporadic E / tropo watch on 6 m and 2 m. Live reports for your area from PSK Reporter (QUIET / ACTIVE / OPEN), a tropo index and 72-hour chart from the Open-Meteo forecast, APRS packets heard far away without a digipeater; sound alert when a band opens. The ES CLOUDS page maps sporadic E clouds with estimated foEs and MUF.
- Tools: distance and bearing to a locator, antenna and RF calculator, phonetic alphabet, Q codes, RST, prefix-to-country lookup; Morse trainer with **Farnsworth** spacing and **Koch method (`L1..L40`)**, encoder (speaker) and 450–1650 Hz decoder with live pitch/SNR tuning bar (microphone); DTMF keypad and decoder; **10-mode SSTV** receiver and transmitter (Martin M1/M2, Scottie S1/S2/DX, Robot 36/72, PD 90/120/180; manual RX mode/`FORCE START`/slant trim, `AUTO SLANT` correction when the picture is complete, optional `CW ID` tail, 24-picture gallery, picture upload and send requests from the web panel).
- SSTV events (5.80): dates, frequency and mode of SSTV transmissions announced from satellites and the ISS (TOOLS > SSTV > EVENTS).
- **Memory keyer** (TOOLS > KEYER): five CW texts and five voice recordings at one tap; the output is the speaker and the radio sends on VOX. With a radio on the companion board the same memories go straight to the radio from RADIO > KEYER (5.68). Texts and audio files are loaded from the web panel.
- DX CLUSTER: live spots from a telnet DX cluster (up to 10.5 GHz), optional RBN skimmer spots; band and mode filters, **WATCH** alert list (callsign, prefix and a word in the spot comment such as `?IOTA`), **new country / new band** marks from the device's own logbook with a **NEW** filter (no account, nothing asked over the internet), country, band plan segment, one tap to log the contact.
- KIWISDR (5.67): listen to HF over the internet through public KiwiSDR receivers around the world (AM, LSB, USB, CW); the list is sorted by distance and shows the number of listeners. LISTEN on a DX CLUSTER or POTA spot opens it on the receiver you choose; receivers likely to hear that station come first, and you can add your own (5.70). In CW, Morse is turned into text (5.71).
- **WEB RADIO (5.69):** internet radio. Search stations by country, genre and name (radio-browser.info), keep up to 24 favourites, see the title of the current track. It keeps playing while you use other pages. MP3 and AAC / AAC+ (5.71) streams; the sound is 16 kHz mono.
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
- Optional: sending the device log to the project's site (off by default) and taking the repeater list from the site (SETTINGS > ACCOUNTS > SITE, 5.74).
- Optional: new version notice, settings backup and radio favorites through the site (SITE > MORE, 5.75).
- Interface language English or Turkish (SETTINGS > DISPLAY); the web panel follows it, and a Turkish Q keyboard opens for MESH messages and the radio station search (5.73).
- Web panel: for typing long texts from a phone or computer, backing up settings (`schema: 2`), uploading custom repeater CSVs, downloading the logbook, and updating firmware from a browser (**Web OTA**, gated by physical **ARM OTA** confirmation on the board); opened with the on-screen PIN, never shows passwords.
- Automatic screen-off, automatic speaker PA muting, and status and message indication with the on-board RGB LED.
- Sound settings: volume, separate message tones for APRS and MESH, satellite and emergency alarms, key click, quiet hours.
- GPS: position, locator and time from a GPS module wired to the board (header J5, IO19). Location can follow GPS automatically, clock syncs from GPS when offline, sky map (satellites and SNR), and per-QSO location in the logbook.
- Settings are stored on the device; HOME > SETTINGS > FACTORY RESET erases them all.

## Screenshots

<table>
  <tr>
    <td align="center"><img src="img/radar.png" width="250" alt="Radar"><br>Radar</td>
    <td align="center"><img src="img/aircraft-detail.png" width="250" alt="Aircraft details"><br>Aircraft details</td>
    <td align="center"><img src="img/aircraft-list.png" width="250" alt="Aircraft list"><br>Aircraft list</td>
  </tr>
  <tr>
    <td align="center"><img src="img/aprs-station-list.png" width="250" alt="APRS station list"><br>APRS station list</td>
    <td align="center"><img src="img/aprs-weather-station.png" width="250" alt="Weather station"><br>Weather station</td>
    <td align="center"><img src="img/aprs-messages.png" width="250" alt="APRS messages"><br>APRS messages</td>
  </tr>
  <tr>
    <td align="center"><img src="img/dmr-monitor.png" width="250" alt="DMR monitor"><br>DMR monitor</td>
    <td align="center"><img src="img/aprs-beacon.png" width="250" alt="Beacon settings"><br>Beacon settings</td>
    <td align="center"><img src="img/manual/home.png" width="250" alt="Home screen"><br>Home screen</td>
  </tr>
  <tr>
    <td align="center"><img src="img/radar-settings.png" width="250" alt="Radar settings"><br>Radar settings</td>
    <td align="center"><img src="img/aprs-settings.png" width="250" alt="APRS settings"><br>APRS settings</td>
    <td align="center"><img src="img/wifi-keyboard.png" width="250" alt="On-screen keyboard"><br>On-screen keyboard</td>
  </tr>
  <tr>
    <td align="center"><img src="img/sat-passes.png" width="250" alt="Satellite passes"><br>Satellite passes</td>
    <td align="center"><img src="img/sat-satellite.png" width="250" alt="Satellite page"><br>Satellite page</td>
    <td align="center"><img src="img/sat-pass.png" width="250" alt="Pass page"><br>Pass page</td>
  </tr>
  <tr>
    <td align="center"><img src="img/ham-clock.png" width="250" alt="Station clock"><br>Station clock</td>
    <td align="center"><img src="img/ham-beacons.png" width="250" alt="Beacons"><br>Beacons</td>
    <td align="center"><img src="img/ham-band-plan.png" width="250" alt="Band plan"><br>Band plan</td>
  </tr>
  <tr>
    <td align="center"><img src="img/ham-repeaters.png" width="250" alt="Repeater list"><br>Repeater list</td>
    <td align="center"><img src="img/ham-repeater-detail.png" width="250" alt="Repeater details"><br>Repeater details</td>
    <td align="center"><img src="img/ham-repeater-map.png" width="250" alt="Repeater map"><br>Repeater map</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/ham-menu.png" width="250" alt="HAM RADIO menu"><br>HAM RADIO</td>
    <td align="center"><img src="img/manual/pota-list.png" width="250" alt="POTA spots"><br>POTA spots</td>
    <td align="center"><img src="img/manual/log-list.png" width="250" alt="Logbook"><br>Logbook</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/ham-openings.png" width="250" alt="VHF/UHF openings"><br>VHF/UHF openings</td>
    <td align="center"><img src="img/manual/radar-metar-list.png" width="250" alt="Nearby airports"><br>Nearby airports</td>
    <td align="center"><img src="img/manual/ham-cw-decoder.png" width="250" alt="Morse decoder"><br>Morse decoder</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/ham-dtmf.png" width="250" alt="DTMF"><br>DTMF</td>
    <td align="center"><img src="img/manual/gps-fix.png" width="250" alt="GPS"><br>GPS</td>
    <td align="center"><img src="img/manual/aprs-map.png" width="250" alt="APRS map (on the board)"><br>APRS map (taken on the board)</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/dxc-list.png" width="250" alt="DX CLUSTER"><br>DX CLUSTER</td>
    <td align="center"><img src="img/manual/rpt-path.png" width="250" alt="Line of sight to a repeater"><br>Line of sight to a repeater</td>
    <td align="center"><img src="img/manual/ham-aurora.png" width="250" alt="Aurora"><br>Aurora</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/ham-sstv.png" width="250" alt="SSTV receiver"><br>SSTV receiver</td>
    <td align="center"><img src="img/manual/ham-sstv-gallery.png" width="250" alt="SSTV gallery"><br>SSTV gallery</td>
    <td align="center"><img src="img/manual/ham-sstv-send.png" width="250" alt="SSTV sending"><br>SSTV sending</td>
  </tr>
  <tr>
    <td align="center"><img src="img/manual/radio.png" width="250" alt="Talking on the radio (RADIO)"><br>Talking on the radio (RADIO)</td>
    <td align="center"><img src="img/manual/radio-log.png" width="250" alt="Radio log"><br>Radio log</td>
    <td align="center"><img src="img/manual/kiwi-listen.png" width="250" alt="HF listening with KiwiSDR"><br>HF listening with KiwiSDR</td>
  </tr>
</table>

Apart from the APRS map, these images come from the host simulation: the same drawing code as on the device, run with sample data. The callsigns, messages and satellite pass times shown are test data. The APRS map was photographed on the board's screen (the simulation does not download real map tiles).
