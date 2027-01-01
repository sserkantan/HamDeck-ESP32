# User manual

For HamDeck ESP32 (formerly EVBoard AirRadar) v5.84.0. The screen texts can be English or Turkish: the **ENGLISH / TÜRKÇE** button on the [SETTINGS > DISPLAY](#display-screen--led) page switches the language. Button and row names in this manual are written as they appear in the English interface.

[Home](../README.en.md) · [Türkçe kılavuz](KULLANIM.md) · [Changelog](../CHANGELOG.md)

> Apart from the APRS map, the screenshots come from a PC simulation: the same drawing code as on the device, run with sample data. The callsigns, messages, conversations and satellite times shown are test data. The APRS map was photographed on the board's screen (the simulation does not download real map tiles).

## Contents

1. [First start](#1-first-start)
2. [Start screen (HOME)](#2-start-screen-home)
    - [Quick panel](#quick-panel-version-578)
    - [Menu tree](#menu-tree-version-549)
3. [Common settings](#3-common-settings)
    - [WIFI](#wifi)
    - [WEB SETUP (web panel)](#web-setup-web-panel)
    - [ACCOUNTS](#accounts-version-556)
    - [SITE (the project's site)](#site-the-projects-site-version-574)
        - [SITE > MORE: version notice, backup, favorites](#site--more-version-notice-backup-favorites-version-575)
    - [C6 BOARD (helper board)](#c6-board-helper-board-version-553)
        - [The GPS receiver is on the C6](#the-gps-receiver-is-on-the-c6-version-555-c6-030)
        - [Audio test over the link](#audio-test-over-the-link-version-557-c6-040)
        - [RADIO: talking through the radio](#radio-talking-through-the-radio-version-565-c6-060)
        - [Wiring diagram of the radio](#wiring-diagram-of-the-radio)
        - [RADIO CHANNELS: the channel list](#radio-channels-the-channel-list-version-568)
        - [RADIO KEYER: the memory keyer through the radio](#radio-keyer-the-memory-keyer-through-the-radio-version-568-c6-070)
        - [RADIO LOG: received conversations](#radio-log-received-conversations-version-566)
        - [Updating the C6 through HamDeck](#updating-the-c6-through-hamdeck-version-554)
    - [DISPLAY (SCREEN & LED)](#display-screen--led)
        - [THEME & CYCLE](#theme--cycle-version-523)
        - [LOOK](#look-version-578)
    - [SOUND](#sound)
4. [Aircraft radar](#4-aircraft-radar)
    - [GLIDERS and BALLOONS](#gliders-and-balloons-version-539)
5. [APRS map](#5-aprs-map)
    - [Emergency alarm](#emergency-alarm)
    - [APRS settings](#aprs-settings)
    - [SITE DATA: data from the site](#site-data-data-from-the-site-version-562)
    - [Position reporting (BEACON)](#position-reporting-beacon)
    - [RF DECODER: APRS without the internet](#rf-decoder-aprs-without-the-internet-version-522)
    - [NETWORK: the APRS network](#network-the-aprs-network-version-529)
    - [RF LINKS: who hears whom directly](#rf-links-who-hears-whom-directly-version-528)
    - [FRIENDS: friend alert](#friends-friend-alert-version-531)
    - [PROXIMITY: proximity alert](#proximity-proximity-alert-version-533)
6. [APRS messages](#6-aprs-messages)
    - [New message](#new-message)
7. [DMR monitor](#7-dmr-monitor)
8. [Satellites](#8-satellites)
    - [Satellite settings](#satellite-settings)
    - [MESH (Meshtastic)](#8b-mesh-meshtastic)
9. [HAM RADIO](#9-ham-radio)
    - [CLOCK](#clock)
    - [WEATHER: forecast and warnings](#weather-forecast-and-warnings-version-532)
    - [BEACONS](#beacons)
    - [BAND PLAN](#band-plan)
    - [REPEATERS](#repeaters)
    - [PROPAGATION](#propagation)
    - [TOOLS](#tools)
        - [KEYER (memory keyer)](#keyer-memory-keyer-version-550)
    - [LOGBOOK](#logbook)
    - [EMERGENCY](#emergency)
    - [QUAKES (earthquakes)](#quakes-earthquakes)
    - [ON AIR: CONTESTS, NETS, SWL](#on-air-contests-nets-swl)
    - [PREFIX LOOKUP](#prefix-lookup)
    - [DX CLUSTER](#dx-cluster)
    - [KIWISDR](#kiwisdr)
    - [WEB RADIO: internet radio](#9a-web-radio-internet-radio)
    - [POTA](#9b-pota)
    - [GPS](#9c-gps)
10. [BOOT button](#10-boot-button)
11. [Troubleshooting](#11-troubleshooting)

## 1. First start

On first start the device lists the WiFi networks around it. Tap your network, type the password on the on-screen keyboard and press OK. The setting is stored on the device and survives a firmware update.

<table><tr>
<td align="center"><img src="img/manual/wifi-list.png" width="240" alt="WiFi network list"><br>WiFi network list</td>
<td align="center"><img src="img/wifi-keyboard.png" width="240" alt="On-screen keyboard"><br>On-screen keyboard</td>
</tr></table>

Then set these two (both under HOME > SETTINGS):

- **LOCATION:** the name, latitude, longitude and altitude of your location. The radar centre, the APRS map, satellite passes and repeater distances are all calculated from it.
  - **ALTITUDE** (metres above sea level) is found by itself and used in the satellite calculations. When the GPS receiver is at this location its altitude is averaged and the row says **(GPS)**. Without a GPS, or when you typed the position, it is asked once from a terrain model (Open-Meteo, Copernicus DEM) and the row says **(terrain)**; that is ground level, without buildings or masts. If your antenna is on a tall building, tap the row and type your own value (**MANUAL**); tapping a manual value returns to automatic. Changing the location looks the altitude up again.

  <img src="img/manual/location.png" width="240" alt="LOCATION page">

- **CALLSIGN:** your callsign. It is needed for APRS and messaging. Enter only your own callsign.

## 2. Start screen (HOME)

The device always starts on the HOME screen. Tapping a tile opens that section. To move from one mode to another, first return here with that mode's MENU > HOME button.

### Quick panel (version 5.78)

Put your finger on the **very top edge** of the screen and pull down. The panel comes over the open page; the page does not change and what you are listening to goes on.

- **- / +** and the six steps between them: the volume. **MUTE** silences, a second tap brings the previous volume back.
- **SOUND** and **LOOK** open their settings pages, **HOME** the start screen; **SCREEN OFF** turns the screen off.
- To close it, swipe up or tap below the panel. It closes by itself after 15 seconds without a touch.
- The radar and the APRS map are not refreshed while the panel is open. It does not open on the keyboard, while transmitting (radio or SSTV) or during the Wi-Fi setup.

<img src="img/manual/quick-panel.png" width="240" alt="Quick panel">

### Menu tree (version 5.49)

HOME has nine tiles, no other menu has more than eight; related pages share a tile. Square brackets are tabs or buttons inside a page. The MENU page of every mode has three buttons at the bottom: BACK, HOME and that mode's SETTINGS (version 5.72; HOME and SETTINGS used to be tiles).

```
HOME
├─ RADAR ......... MENU: AIRPORT WX · GLIDERS · BALLOONS
├─ APRS .......... MENU: MESSAGES · RF DECODER · NETWORK
│                  NETWORK: RF LINKS · DIGIPEATERS · MY PACKETS · FREQUENCIES ·
│                           BULLETINS · TELEMETRY · ALERTS [FRIENDS | PROXIMITY]
├─ DMR
├─ SATELLITES
├─ MESH .......... MENU: PACKET LOG
├─ HAM RADIO
│   ├─ BAND PLAN
│   ├─ REPEATERS
│   ├─ PROPAGATION: ALL VIEW · HF INDICES [IONOSONDE] · BEACONS · OPENINGS ·
│   │               VHF DX [ES CLOUDS] · AURORA · MOON / EME
│   ├─ DX & LOG: DX CLUSTER · POTA · LOGBOOK · PREFIX · KIWISDR
│   ├─ ON AIR: [NETS | CONTESTS | SWL]
│   ├─ TOOLS: GRID · ANTENNA/RF · REFERENCE · MORSE · DTMF · SSTV · KEYER
│   ├─ EMERGENCY: [TR AFAD | IARU / INTL | QUAKES]
│   └─ WEB RADIO: [FAVORITES | STATIONS] · SEARCH
├─ STATION ....... the clock; [WEATHER] and [GPS] at the bottom
├─ RADIO ......... the radio connected to the C6; at the bottom [KEYER] and [LOG]; tap the channel for the channel list
└─ SETTINGS: WIFI · LOCATION · ACCOUNTS · UNITS · TIME ZONE · DISPLAY · SOUND · C6 BOARD
             [SYS INFO] and [RESET] at the bottom
```

What moved since 5.48:

| Page | Was | Now |
|---|---|---|
| BEACONS | HAM RADIO | HAM RADIO > PROPAGATION |
| DX CLUSTER, POTA, LOGBOOK | HAM RADIO | HAM RADIO > DX & LOG |
| PREFIX | HAM RADIO > TOOLS | HAM RADIO > DX & LOG |
| CONTESTS, NETS, SWL | a button in HAM RADIO, one view after another | HAM RADIO > ON AIR, three tabs |
| QUAKES | a button in HAM RADIO | HAM RADIO > EMERGENCY > QUAKES tab |
| IONOSONDE | a PROPAGATION tile | PROPAGATION > HF INDICES > IONOSONDE button |
| WEATHER | a PROPAGATION tile | HOME > STATION > WEATHER (the weather line on the clock opens it too) |
| RF LINKS | PROPAGATION and APRS > NETWORK | APRS > MENU > NETWORK only |
| GPS | a HOME tile | HOME > STATION > GPS |
| PHONETIC, Q CODES, RST | three TOOLS tiles | TOOLS > REFERENCE (turn pages with `<` and `>`) |
| FRIENDS, PROXIMITY | two NETWORK tiles | NETWORK > ALERTS (opens FRIENDS; PROXIMITY is a button) |
| THEME & CYCLE | a SETTINGS tile | SETTINGS > DISPLAY > THEME & CYCLE |
| SYS INFO | a SETTINGS tile | a button at the bottom of SETTINGS |
| HOME and SETTINGS (in the mode menus, version 5.72) | tiles | buttons at the bottom |
| Balloons (version 5.72) | RADAR MENU > GLIDERS | RADAR MENU > BALLOONS |

When the bottom line of HOME reports a thunderstorm, an earthquake or the tracked balloon, a tap on the line opens that page.

<table><tr>
<td align="center"><img src="img/manual/home.png" width="240" alt="HOME"><br>HOME</td>
</tr></table>

| Tile | Opens |
|---|---|
| RADAR | Aircraft around you |
| APRS | APRS stations on a map, messages |
| DMR | Who is talking on which group on BrandMeister |
| SATELLITES | Amateur satellite passes |
| MESH | Messages and nodes on the Meshtastic network |
| HAM RADIO | Band plan, repeaters, propagation (with the beacons), DX CLUSTER / POTA / logbook, nets / contests / shortwave broadcasts, tools, emergency frequencies and earthquakes |
| STATION | Station clock: UTC and local time, locator, sunrise and sunset, day/night map (described in the [HAM RADIO section](#clock)). The WEATHER and GPS buttons at the bottom open the [forecast](#weather-forecast-and-warnings-version-532) and the [GPS](#9c-gps) page (version 5.49: the former CLOCK and GPS tiles) |
| RADIO | The radio connected to the helper board (C6): listening, talking, channel, recordings of what was received ([described here](#radio-talking-through-the-radio-version-565-c6-060)) |
| SETTINGS | Settings shared by all modes |

The top right corner of the APRS and MESH tiles shows the number of unread messages ("2 NEW"), "ON" while connected in the background, or "SOS" during an emergency alarm.

The bottom lines show WiFi status, date and time, location name, callsign and firmware version.

## 3. Common settings

HOME > SETTINGS. The page is eight tiles (the eighth, [C6 BOARD](#c6-board-helper-board-version-553), was added in version 5.53); under each tile is the current value of that setting. The theme and page cycle open with the THEME & CYCLE button on the DISPLAY page. SYS INFO, BACK and RESET are the buttons at the bottom.

<table><tr>
<td align="center"><img src="img/manual/common-settings.png" width="240" alt="Common settings"><br>Common settings</td>
<td align="center"><img src="img/manual/factory-reset.png" width="240" alt="Factory reset"><br>FACTORY RESET</td>
</tr><tr>
<td align="center"><img src="img/manual/settings-units.png" width="240" alt="Units"><br>UNITS</td>
<td align="center"><img src="img/manual/settings-timezone.png" width="240" alt="Time zone"><br>TIME ZONE</td>
</tr></table>

| Row | Description |
|---|---|
| WIFI | Saved networks, adding a network, network options (below) |
| LOCATION | Location name, latitude, longitude, altitude |
| ACCOUNTS | Callsign (e.g. TA1ABC or TA1ABC-7) and the other accounts that need a login; [ACCOUNTS](#accounts-version-556) |
| UNITS | Distance, altitude and speed units. The tile opens a page of choices; the current one is filled, and BACK changes nothing |
| TIME ZONE | Local timezone and DST rule. The tile opens a page with ten presets (default `UTC+3 (TR)`); a custom TZ string is entered in the web panel, and then no preset is filled |
| DISPLAY | (The page title is SCREEN & LED.) Automatic screen-off, status LED, screen rotation, touch test (below) |
| SOUND | Volume, message tones, key click, quiet hours (below) |
| SYS INFO | (Version 5.51: when internal memory runs low the memory row of this page turns red and says `LOW`; the bottom line of HOME shows a red `LOW MEMORY` warning, and a tap on it opens this page. If you see it, report the `Bellek:` lines of the serial port.) Live system diagnostics page: firmware/hardware revision, uptime and reset reason, WiFi/RSSI/drops, internal heap/DMA, PSRAM, task stack headroom, FFat usage, GPS/NMEA, timezone and subsystem status (also available at `/api/diag` in the web panel) |
| FACTORY RESET | Erases all settings, WiFi details, APRS messages and satellite alarms stored in NVS, plus MESH messages/nodes, the logbook, weather history, the 24-picture SSTV gallery and map storage in FFat; asks for confirmation. Back up the logbook (DOWNLOAD ADIF), settings backup and SSTV pictures from the web panel first |

### WIFI

The device stores up to three networks with their passwords. At start-up and whenever the connection drops it scans and joins the saved network that is in range, so there is no password to type when you move between home and work. Adding a fourth network replaces the one that has gone unused the longest.

<table><tr>
<td align="center"><img src="img/manual/wifi-saved.png" width="240" alt="Saved networks"><br>WIFI</td>
<td align="center"><img src="img/manual/wifi-network.png" width="240" alt="Network options"><br>Network options</td>
</tr></table>

- **Top lines:** connected network, signal, channel, IP address, MAC address and the number of drops since start-up.
- **ADD:** lists the networks nearby. The last row, **HIDDEN NETWORK**, is for typing the name of a network that does not broadcast it.
- **RECONNECT:** scans again and joins the best saved network in range.
- **WEB:** opens the web panel (below).
- **Tapping a saved network** opens its options:

| Row | Description |
|---|---|
| CONNECT NOW | Joins this network now |
| PRIORITY | FIRST: chosen when several saved networks are in range, even if weaker. Only one network can be FIRST |
| DATA SAVER | For metered networks such as a phone hotspot: no new map tiles, DMR paused, radar refreshed three times less often |
| LOCATION HERE | Turning it on ties the current LOCATION setting to this network; each time you join it that location is selected. If you change LOCATION while connected, the network's location follows |
| PASSWORD | Changes the password |
| FORGET NETWORK | Removes the network; a second tap confirms |

- If none of the saved networks is in range, the device keeps looking every 30 seconds.
- Passwords are kept unencrypted in the device's settings storage; someone with the board in hand could read them. FACTORY RESET erases them all.

### WEB SETUP (web panel)

For typing long texts from a phone or computer instead of the on-screen keyboard, backing up settings, uploading custom repeater lists and updating firmware. It is opened with the **WEB** button on the WIFI page.

<table><tr>
<td align="center"><img src="img/manual/web-setup.png" width="240" alt="WEB SETUP page"><br>The page on the device</td>
<td align="center"><img src="img/manual/web-panel.png" width="200" alt="The panel in a browser"><br>The panel in a browser</td>
<td align="center"><img src="img/manual/web-panel-tr.png" width="200" alt="The panel in Turkish"><br>In Turkish (version 5.73)</td>
</tr></table>

1. On the device tap HOME > SETTINGS > WIFI > WEB. An address and a 6-digit PIN appear.
2. On a phone or computer on the same WiFi network, type that address into a browser and enter the PIN.
3. Make your changes and press **SAVE TO DEVICE**. If one field is invalid nothing is saved and the page says why.

- **Editable:** location, timezone/DST, callsign, local ADS-B URL, APRS server/port and beacon texts, quick recipients and quick texts, DMR talkgroups, custom satellites and Doppler step, your own repeaters, MESH server / port / TLS / user name / root topic / channel (the channel key, PSK, is entered on the device only; the panel never shows it and the backup leaves it out), DX/POTA watchlist and the sound settings.
- **LOGBOOK:** add a contact, see the newest ones, **DOWNLOAD ADIF** (all contacts as `evboard-log.adi`), **LAST SSTV PICTURE** (the newest received SSTV picture, BMP) and **CLEAR LOGBOOK**. These act at once, without SAVE. See the [LOGBOOK section](#logbook).
- **RADIO RECORDINGS** (version 5.70): the log of the conversations received by the radio; those that still have sound can be played or downloaded as WAV.
- **CUSTOM REPEATER CSV:** uploads a custom or non-Turkey repeater CSV file (up to 256 KB, header starting with `city,...` and containing a `,rx,` column) to the device; **RESET DEFAULT** reverts to the default list.
- **FIRMWARE UPDATE (OTA):** flashes a compiled `.bin` firmware file from a browser. For safety you must first tap the physical **ARM OTA** button on the device's `WEB SETUP` screen; it auto-disarms after 120 seconds if no upload starts.
- **DOWNLOAD BACKUP / RESTORE BACKUP (`schema: 2`):** downloads the settings as `evboard-backup.json` and restores them from the same file (older `schema: 1` backups remain supported). Since version 5.70 the CW texts and speed of the keyer and your own KiwiSDR receivers are included; the voice recordings of the keyer are not.
- **Passwords** (WiFi, MQTT, DMR) are never shown in the panel, cannot be changed there and are not in the backup; they are entered only on the device's keyboard.
- **Security:** the panel runs only while this page is open and stops when you leave it. The PIN changes every time, five wrong attempts lock the panel (leave the page and open it again), and `Host`/`Origin` CSRF checks are enforced. The connection is plain HTTP; use it only on your own trusted network, not on shared ones.
- While the page is open the other modes are paused and the screen does not turn off.

### ACCOUNTS (version 5.56)

SETTINGS > **ACCOUNTS**. Everything that needs a login is on one page; when the settings are wiped (new install, RESET) this is where you see what has to be entered again.

| Row | What it shows | Tap |
|---|---|---|
| CALLSIGN | The callsign; `APRS-IS ok` once the APRS-IS login is verified | Callsign keyboard. The APRS-IS passcode is calculated from the callsign and is not entered separately |
| WIFI | The connected network, or how many are saved | The Wi-Fi pages |
| DMR | DMR ID; if something is missing, which (`DMR ID missing`, `password missing`) | DMR ACCOUNT page |
| MESH | MQTT user; if something is missing, which | MESH settings (server, user, password, channel key) |
| DX CLUSTER | Server address | DX CLUSTER page (the HOST button is there) |
| SITE | `OFF` while logs are not sent, otherwise the last result (version 5.74) | [SITE page](#site-the-projects-site-version-574). Optional, never counted as missing |

- Yellow text means not set, green set, bright green connected.
- The BACK button of the page that opens returns to ACCOUNTS. The same pages are still reachable the old way; then BACK goes where it always did.
- The tile on SETTINGS says how many are missing (`TA1ABC, 2 not set`).
- Passwords are not shown on this page and are not in the web backup; they are entered again after a reset. For the other settings use DOWNLOAD BACKUP / RESTORE BACKUP of the web panel.

<table><tr>
<td align="center"><img src="img/manual/accounts.png" width="240" alt="Accounts"><br>ACCOUNTS</td>
</tr></table>

### SITE (the project's site, version 5.74)

SETTINGS > ACCOUNTS > **SITE**. Settings about the project's site. None of them is required; without touching this page the device works as before.

| Row | What it does |
|---|---|
| ADDRESS | The address of the site (without `https://`). Empty means the project's own site. SITE DATA, the ready-made lists of WEB RADIO and the repeater list use it too |
| USER / PASSWORD | The account of this device on the site. Made on the admin page of the site and entered only here |
| SEND LOGS | **OFF** (default), **ERRORS** (error lines only) or **ALL** (every line) |
| REPEATER LIST | Where the repeater list comes from: **GITHUB** (default) or **SITE**. If the site does not answer, GitHub is used |

- **TEST** tries the account: `account OK`, or `wrong user or password`. With a wrong account the device does not try again until you change a setting.
- Lines go every 5 minutes, errors within a minute. After a crash the last lines before it are sent on the next start.
- **What is sent:** the lines the device writes to the serial console (connection states, download results, memory, errors). **What is not:** Wi-Fi names, message texts, passwords, GPS sentences, glider data. Positions are cut to about 10 km. While OFF, no copy of the lines is kept either.
- The password never crosses the network; uploads are signed with it. It is not in the web backup.

<table><tr>
<td align="center"><img src="img/manual/site.png" width="240" alt="Site settings"><br>SITE</td>
<td align="center"><img src="img/manual/site_more.png" width="240" alt="Site: backup"><br>SITE > MORE</td>
</tr></table>

#### SITE > MORE: version notice, backup, favorites (version 5.75)

Uses the device account on the site (USER / PASSWORD); works while SEND LOGS is off too.

| Row | What it does |
|---|---|
| NEW VERSION NOTICE | **OFF** (default) / **ON**. When on, the device asks once a day; if the site names a newer version, the bottom line of HOME says so in yellow. Installing stays manual |
| SEND SETTINGS BACKUP | Sends the settings to the site. They include the position, callsign and Wi-Fi names, but no passwords. The site keeps the last 5 |
| RESTORE SETTINGS | Takes the last backup on the site; needs two taps. It replaces the settings here |
| SEND RADIO FAVORITES | Sends the WEB RADIO favorites to the site |
| GET RADIO FAVORITES | Takes the list ordered or extended on the site; needs two taps. It replaces the favorites here |

Everything starts on the device; the site cannot change anything on it by itself. A backup or list is used only if it carries the right signature of the site. Passwords are not in the backup, so enter them again when you restore to another device.

### C6 BOARD (helper board, version 5.53)

SETTINGS > **C6 BOARD**. The [radio](#wiring-diagram-of-the-radio) and the [GPS receiver](#the-gps-receiver-is-on-the-c6-version-555-c6-030) are connected to a second processor (ESP32-C6-DevKitC-1); this page turns the link between the two boards on, watches it, and updates the C6 over it.

The link is three wires (both boards are 3.3 V):

| HamDeck (ESP32-S3) | | Helper board (ESP32-C6-DevKitC-1) |
|---|---|---|
| GPIO19 (RX) | ← | GPIO22 (TX) |
| GPIO20 (TX) | → | GPIO23 (RX) |
| GND | — | GND |

1. **Put the base firmware on the C6** (once, through the C6's own USB): open the `HamDeckC6` folder of the repository in the Arduino IDE, choose the board "ESP32C6 Dev Module" and upload. A blinking blue LED on the C6 means it is looking for HamDeck. If the upload stops with "No serial data received", check the J5 jumper on the C6: without it the port shows up but the module has no power.
2. **Connect the wires** (with both boards off).
3. **Turn the link on:** SETTINGS > C6 BOARD > tap **LINK OFF**. Within a few seconds it should say `ONLINE` and the LED of the C6 should turn green.

- The page shows the board of the C6, its firmware and protocol version, its uptime, the counts of received / sent / bad frames and the last log line of the C6.
- `SEARCHING`: no answer from the C6 (wires, power, is there firmware on the C6). `PROTOCOL MISMATCH`: the two firmwares speak different protocol versions; the C6 has to be updated.
- **GPS input:** GPIO19 is also the GPS input. While the link is on, the GPS input of HamDeck is closed; the GPS receiver then connects to the C6 ([The GPS receiver is on the C6](#the-gps-receiver-is-on-the-c6-version-555-c6-030)). Turning the link off gives the GPS input back.
- The link is off by default; while it is off nothing changes.

<table><tr>
<td align="center"><img src="img/manual/c6-board.png" width="240" alt="C6 board link"><br>C6 BOARD</td>
</tr></table>

#### The GPS receiver is on the C6 (version 5.55, C6 0.3.0)

While the link is on, the GPS receiver connects to the C6, not to HamDeck:

| GPS receiver | | C6-DevKitC-1 |
|---|---|---|
| TX | → | GPIO10 |
| VCC (3.3 V) | — | 3V3 |
| GND | — | GND |

- The C6 finds the speed of the receiver by itself (9600, 38400, 115200, 4800, 19200, 57600 are tried in turn) and passes the NMEA sentences whose checksum is right to HamDeck. Position, time, satellite count and the sky map are on STATION > GPS as before; the RECEIVER row says `ON  C6 IO10  9600 baud`.
- GPS is still switched on and off with the RECEIVER row of STATION > GPS. While it is off, sentences from the C6 are ignored.
- The `GPS` row of the C6 BOARD page shows what the C6 reads from the receiver: speed and sentence count, or `no sentences yet`.
- If you turn the link off, HamDeck listens on its own IO19 input again.
- **Console of the C6:** the C6 has two full serial ports; one carries the link, the other listens to the GPS. So the USB console of the C6 writes at the speed of the GPS (9600 for most receivers). The log lines of the C6 also appear on the console of HamDeck as `C6: ...`.

<table><tr>
<td align="center"><img src="img/manual/gps-via-c6.png" width="240" alt="GPS through the C6"><br>GPS through the C6</td>
</tr></table>

#### Audio test over the link (version 5.57, C6 0.4.0)

SETTINGS > C6 BOARD > **TEST**. Measures the audio path between the two boards before any radio is connected. Audio travels as 16 kHz, 16 bit, in parts of 5 ms.

- **C6 > S3:** the C6 sends a 1000 Hz test tone for ten seconds; HamDeck plays it on the speaker (not with SOUND at 0, but it still measures) and measures the incoming stream.
- **S3 > C6:** HamDeck sends the tone for ten seconds; the C6 measures and reports once a second. The transmitter is never requested in this test.
- **LISTEN** (version 5.61, C6 0.5.0): the sound of a radio connected to the IO0 input of the C6 is played live on the speaker of HamDeck. There is no time limit; STOP, BACK or leaving the page ends it. Receive only: the transmitter is never requested. The sound is about 0.2 seconds behind. The `LEVEL` row shows the audio voltage at the input: `good level` is right, `quiet` is silence, `TOO LOUD` is clipping (turn the radio down). Since version 5.64 the speaker is silent while the input is below 20 mV and the row says `speaker muted`: a weak steady tone at the input is not heard between calls. Speech opens it by itself; if it does not, turn the radio up.
- While running, the same button is **STOP**.

> Do not connect the speaker output of a radio straight to IO0: it needs an isolating transformer, a 1.65 V bias, a 1 kΩ series resistor and two protection diodes ([diagram](#wiring-diagram-of-the-radio)).

| On the row | Meaning |
|---|---|
| `parts` | Parts received (about 2000 in ten seconds) |
| `lost` | Parts lost on the way |
| `dropouts` | How often a player with a 60 ms buffer would have gone silent (parts came late) |
| `S3 SERIAL` | Serial counters of HamDeck: `fifo overflow` (hardware buffer overran), `buffer full` (reading was late), `queue drops` (main loop was late). All should be 0 |
| `longest gap` | Longest time between two parts |
| `buffer low` | The tightest moment of the buffer (negative: it ran dry) |
| `tone` | Measured tone frequency; should be 1000 Hz |

`lost 0`, `dropouts 0` and `tone 1000 Hz` mean the link carries audio. Since 5.59.0 the link is read apart from the main loop and settings are not written to flash while audio flows; if you still see lost parts or dropouts, note the three numbers in the `S3 SERIAL` row: they tell where the loss happens.

<table><tr>
<td align="center"><img src="img/manual/audio-test.png" width="240" alt="Link audio test"><br>LINK AUDIO TEST</td>
</tr></table>

#### RADIO: talking through the radio (version 5.65, C6 0.6.0)

HOME > **RADIO** (inside SETTINGS > C6 BOARD until version 5.66). Selects the channel of the radio connected to the C6 and transmits from the microphone of the board. While the page is open the radio is heard by itself.

- **< / >:** channel 1-16. Yellow text means that the C6 has not confirmed the channel yet; nothing is transmitted then. The channel knob of the radio must stay at position 1. The device knows only the channel number; the frequency is what the radio is programmed with.
- **Tapping the channel text** opens the channel list (version 5.68, below).
- **HOLD TO TALK:** transmits while held, stops when released. It also stops if the finger slides off or the page changes. One transmission lasts 10 seconds at most; then the page says `10 s limit reached`: release and press again.
- **- / + (THRESHOLD, version 5.68):** speaker threshold, 2-150 mV; 20 mV by default. The speaker opens when the received audio exceeds it and closes after half a second below three quarters of it. The text under it shows the present level, the yellow mark on the bar the threshold. Raise it if you hear background noise, lower it if weak speech is cut. Recording (LOG) follows the same threshold: set below the background noise, the speaker and the recording never close.
- **- / + (MIC LEVEL):** level of the outgoing audio, 1-10; the KEYER uses it too. The microphone gets a little more treble and less bass, and quiet syllables are raised (5.83.1). Raise it if the other side hears you weakly, lower it if you sound distorted. On the PCM5102 output the level doubled in 5.83.2 (C6 0.8.1): 5 is now about what 10 used to be. The GPIO18 output did not change.
- **TONE** (TEST TONE until 5.67): when on, the button sends a tone that warbles between 800 and 1300 Hz instead of speech, for setting the level. Leaving the page switches it off.
- After release the top line says what was sent: the test tone, or the microphone and its loudest level.
- **LISTEN:** turns the automatic listening on or off.
- **KEYER:** sends the memory keyer straight through the radio (version 5.68, below).
- **LOG:** the list of received conversations (below).
- The LED of the C6 is red while transmitting.

The C6 releases the transmitter if the audio stops for half a second or HamDeck is silent for 2 seconds. The 10 kΩ resistor between the OE pin of the 74HC595 and 3V3 is required: it keeps the transmitter off while the C6 starts or restarts. For the connections and how the circuit works see [Wiring diagram of the radio](#wiring-diagram-of-the-radio).

> The button really puts the radio on the air. The transmission is your responsibility: give your callsign, and test with a dummy load or at low power.

<table><tr>
<td align="center"><img src="img/manual/radio.png" width="240" alt="Radio page"><br>RADIO</td>
<td align="center"><img src="img/manual/radio-tx.png" width="240" alt="Transmitting"><br>Transmitting</td>
<td align="center"><img src="img/manual/radio-log.png" width="240" alt="Radio log"><br>RADIO LOG</td>
</tr><tr>
<td align="center"><img src="img/manual/radio-channels.png" width="240" alt="Channel list"><br>RADIO CHANNELS</td>
<td align="center"><img src="img/manual/radio-keyer.png" width="240" alt="Radio keyer"><br>RADIO KEYER</td>
</tr></table>

#### Wiring diagram of the radio

The radio is not connected straight to the C6 but through a small interface circuit. The circuit is made for the TYT-5000 handheld. Audio passes through two transformers, channel and PTT through five optocouplers; there is no copper connection between the C6 and the radio. The idea is the same for another radio, but the order of its wires, the microphone level and the channel table may differ.

| C6 pin | Direction | Goes to | Purpose |
|---|---|---|---|
| GPIO0 | ← | Transformer T1, speaker output of the radio | Received audio |
| GPIO18 | → | Filter, transformer T2, microphone input of the radio | Transmitted audio |
| GPIO19 | → | 74HC595 pin 14 (SER) | Channel and PTT data |
| GPIO20 | → | 74HC595 pin 11 (SRCLK) | Data clock |
| GPIO21 | → | 74HC595 pin 12 (RCLK) | Moves the data to the outputs |
| GPIO11 | → | 74HC595 pin 13 (OE), and 3V3 through 10 kΩ | Enables the outputs; keeps them off at start-up |
| 3V3 | — | 74HC595 pins 16 and 10, R5, R11, D1 | Supply (not 5V) |
| GND | — | 74HC595 pin 8 and every GND on the C6 side | **Not** connected to the ground of the radio |

The three wires between HamDeck and the C6 are under [C6 BOARD](#c6-board-helper-board-version-553), those of the GPS under [The GPS receiver is on the C6](#the-gps-receiver-is-on-the-c6-version-555-c6-030).

**1. Listening: speaker of the radio > GPIO0**

![Listening circuit](img/manual/radio-schematic-listen-en.png)

The sound of the radio is reduced by R13 and passes through transformer T1. The C6 cannot read a negative voltage; R11 and R12 place the audio at the middle of 3.3 V, at 1.65 V. C15 and C8 keep this middle voltage steady and reduce background noise; the positive leg of C15 is on the 1.65 V side. R14, D1 and D2 protect the input of the C6 when the voltage is too high; C9 and C16 filter out high-frequency interference. The C6 sends the audio to HamDeck at 16,000 samples a second, and HamDeck plays it on its speaker.

**2. Microphone: GPIO18 > microphone input of the radio**

![Microphone circuit](img/manual/radio-schematic-mic-en.png)

Your speech is picked up by the microphone of HamDeck and sent to the C6. GPIO18 gives the audio as very fast pulses; R1, C1, R2 and C2 turn them back into sound. After T2, R3 and R4 bring it down to microphone level, to about one twentieth. C4 keeps the voltage on the microphone wire of the radio out of the circuit; its positive leg is on the radio side. GPIO18 is active only while transmitting.

**If you hear interference: PCM5102 (version 5.83, C6 0.8.0, optional)**

The audio of GPIO18 also carries the noise of the board's 3.3 V line. A PCM5102 module makes the audio from its own clean supply. Remove R2 and connect the module; C3, T2 and everything after them stay the same.

| PCM5102 | Goes to |
|---|---|
| VIN | C6 5V |
| GND and SCK | C6 GND |
| BCK | GPIO6 |
| LCK | GPIO7 |
| DIN | GPIO2 |
| R | through 470 Ω to the point where C2 and C3 meet (the lower hole of the removed R2) |
| G (audio ground) | the GND leg of C2 |

The C6 sends the same audio to both channels, but on the module that was tested only R gave sound, L did not. If R is silent, check the jumpers first, then try L. The jumpers on the back of most modules come open and have to be soldered: 1 = L, 2 = L, 3 = H, 4 = L. Keep the BCK, LCK and DIN wires shorter than 10 cm. Do not connect G to the MIC − pin of the radio.

Then update the C6 with **UPDATE C6** on the SETTINGS > C6 BOARD page (the present audio level of the PCM5102 needs C6 0.8.1) and press **RADIO MIC OUTPUT** to select the PCM5102. With R2 removed and GPIO18 selected, no audio reaches the radio.

**3. Channel and PTT: 74HC595 and optocouplers**

![Channel and PTT circuit](img/manual/radio-schematic-channel-en.png)

Over three wires the C6 tells the 74HC595 which outputs to switch on. An output that is on lights the LED of an optocoupler (PC817 or EL817), and the optocoupler joins two wires on the radio side. O5 takes the place of the PTT button. O1 - O4 pull the four lines of the radio's channel knob (K1 - K4) to the common wire; this is the table the C6 uses:

| Channel | Joined to common | Channel | Joined to common |
|---|---|---|---|
| 1 | none | 9 | K1 + K3 |
| 2 | K2 | 10 | K1 + K2 + K3 |
| 3 | K2 + K4 | 11 | K1 + K2 + K3 + K4 |
| 4 | K4 | 12 | K1 + K3 + K4 |
| 5 | K3 + K4 | 13 | K1 + K4 |
| 6 | K2 + K3 + K4 | 14 | K1 + K2 + K4 |
| 7 | K2 + K3 | 15 | K1 + K2 |
| 8 | K3 | 16 | K1 |

The table is right only while the knob of the radio itself is at position 1, where all four lines are open. For a radio with a different knob, change the `CH_TO_MASK` table in `HamDeckC6.ino`.

**What happens when you transmit**

1. When you press HOLD TO TALK HamDeck sends the microphone audio to the C6 in parts of 5 ms. Each part carries a "transmit" flag.
2. The C6 checks that the link is alive, starts GPIO18, presses the PTT with output Q4 of the 74HC595 and turns its LED red.
3. When you lift your finger the remaining audio is played, the PTT is released and GPIO18 stops.
4. If the audio stops for half a second, the link for 2 seconds, or the time runs out (10 seconds for speech, 30 for the KEYER), the C6 releases the PTT by itself. If the software of the C6 hangs, the board restarts and R5 switches the outputs off.

**Before you connect the radio**

- **Do not leave out R5 (10 kΩ between OE and 3V3).** Without it the radio may start transmitting by itself while the C6 starts.
- Power up without the radio: you should measure about 1.6 V at GPIO0.
- There must be no short between PTT + and PTT −; with one the radio transmits all the time.
- Pin 4 of the optocoupler (PTT +, K1 - K4) goes to the wire with the higher voltage. Find the wires of the radio by measuring, not by colour.
- Do not join the GND of the C6 to the speaker, microphone or channel ground of the radio; that defeats the isolation of the transformers and optocouplers.
- Try listening first with C6 BOARD > TEST > LISTEN, then transmitting with a dummy load or at low power.

#### RADIO CHANNELS: the channel list (version 5.68)

HOME > RADIO > the channel text. Sixteen channels on two pages. A tap on a row selects that channel and returns to RADIO. **EDIT** asks for the name (14 characters at most), then for the frequency (MHz); a field left empty is cleared. The entries are stored on the device and shown on the RADIO page.

> The frequency is only your note. The device turns the channel switch of the radio; the real frequency of a channel is programmed in the radio.

#### RADIO KEYER: the memory keyer through the radio (version 5.68, C6 0.7.0)

HOME > RADIO > **KEYER**. The same five CW texts and five voice recordings as TOOLS > KEYER; a change made in one shows in the other. The difference is the output: the sound goes through the C6 straight into the radio, not to the speaker, and the device presses the PTT.

- **A tap on a memory starts the transmission** (no need to hold). The PTT is released by itself when the message ends. Another tap, BACK or opening another page stops it at once.
- One transmission lasts **30 seconds** at most; the C6 enforces the limit too. A message that does not fit is not sent at all and its length is shown: shorten the text or raise the WPM.
- On FM, CW is sent as an audio tone. The sound starts 0.3 s after the PTT so that the squelch of the other radio can open.
- Afterwards the radio is heard on the same page. It also sends when SOUND is off.
- It does not send with a C6 firmware older than 0.7.0: SETTINGS > C6 BOARD > UPDATE C6.

#### RADIO LOG: received conversations (version 5.66)

HOME > RADIO > **LOG**. Every conversation received by the radio is one row: date and time of its start, channel, duration. The newest is on top.

- **Recording is automatic** while the radio is being listened to: with RADIO, RADIO LOG or C6 BOARD > TEST > LISTEN open. On other pages nothing is heard or recorded.
- **Tap a row to play it**, tap again to stop. Rows with a triangle still have their sound: the last 10 conversations. There is room for 4 minutes 22 seconds in total; fewer remain if they are long.
- A new conversation that arrives during playback is not heard, but it is recorded.
- A conversation ends after 2.5 seconds without sound; people who answer faster stay in the same row. Sounds shorter than 0.3 seconds (clicks) are not listed. A conversation longer than 2 minutes continues in a new row.
- **The sound is lost when the device is switched off.** The rows (last 200) stay; they are stored when you leave the radio pages, or every 10 minutes if a page stays open.
- **Listening from a computer or phone** (version 5.70): the **RADIO RECORDINGS** section of the web panel has the same list. **PLAY** plays a conversation in the browser, **WAV** downloads it as a file; use it for those you want to keep. The radio is not heard while the panel is open.
- Your own transmissions are not recorded. Recordings leave the device only when you take them through the web panel.

#### Updating the C6 through HamDeck (version 5.54)

The C6 firmware travels inside the firmware of HamDeck. After you load new firmware onto HamDeck, if the version on the C6 differs from the one inside, the SETTINGS tile says `update ready` and the **UPDATE C6** button on the C6 BOARD page lights up.

1. Tap **UPDATE C6**; the button turns into **CONFIRM?**. Tap once more within six seconds. The update never starts by itself.
2. The `C6 UPDATE` row shows the percentage and a progress bar fills below it; the LED of the C6 is purple. For a firmware of about 300 KB expect roughly 10 seconds (calculated, not measured).
3. The C6 verifies the checksum (SHA-256) of the file, restarts with the new firmware and shakes hands again. The row becomes `DONE: C6 now runs ...`.

- **If it is interrupted** (CANCEL, a loose wire, power) the old firmware stays on the C6; you can try again.
- **If the checksum does not match** the C6 throws the file away and does not restart; the row says `FAILED: checksum wrong at the C6`.
- **Fallback:** if the new firmware cannot shake hands with HamDeck within 90 seconds of starting, or starts three times in a row without a handshake, the C6 returns to the previous firmware by itself. So do not turn the link off right after an update.
- `NEEDS USB`: the C6 has the first firmware (0.1.0), which does not know this path. Load 0.2.0 once through the C6's own USB; later ones go from here.
- `NO C6 FW`: there is no C6 firmware inside this build.
- `REINSTALL`: the versions are the same; sends the same firmware again if you wish.

**For developers:** after changing the C6 source, compile the `HamDeckC6` folder (Arduino IDE: Sketch > Export Compiled Binary) and run `python3 scripts/c6_embed.py HamDeckC6/build/esp32.esp32.esp32c6/HamDeckC6.ino.bin` in the repository root; this regenerates `EVBoard_AirRadar/src/c6_fw.h`. Then compile and upload the HamDeck firmware.

<table><tr>
<td align="center"><img src="img/manual/c6-update-ready.png" width="240" alt="C6 update ready"><br>Update ready</td>
<td align="center"><img src="img/manual/c6-updating.png" width="240" alt="C6 updating"><br>Sending</td>
<td align="center"><img src="img/manual/c6-update-done.png" width="240" alt="C6 updated"><br>Done</td>
</tr></table>

### DISPLAY (SCREEN & LED)

The SETTINGS > **DISPLAY** tile opens this page; its title is SCREEN & LED.

**Interface language (version 5.60):** the **ENGLISH / TÜRKÇE** button in the top right corner switches the screen language; the choice is kept. In Turkish the screen texts and the web panel are translated (version 5.73). Country names, callsigns, units, service names and data from the network stay as they are. A Turkish Q keyboard opens for MESH messages and the internet radio station search; callsign, APRS message, location name and password fields keep the English keyboard.

<table><tr>
<td align="center"><img src="img/manual/screen-led.png" width="240" alt="Screen and LED settings"><br>SCREEN & LED</td>
<td align="center"><img src="img/manual/keyboard-tr.png" width="240" alt="Turkish Q keyboard (version 5.73)"><br>Turkish Q keyboard (version 5.73)</td>
</tr></table>

| Row | Description |
|---|---|
| SCREEN OFF AFTER | The screen turns off after this long without a touch: NEVER / 1 / 5 / 15 / 30 min |
| STATUS LED | The on-board LED flashes briefly every 5 seconds: green = running, red = no WiFi |
| MESSAGE LED | The LED blinks while there are unread messages: yellow = APRS, blue = MESH |
| LED BRIGHTNESS | LOW / MEDIUM / HIGH |
| ROTATION | Screen orientation; every tap turns the picture 90 degrees |
| TOUCH TEST | Touch screen test |

- **While the screen is off** the picture is black and drawing stops. Radar and DMR stop fetching data; the APRS and MESH connections (in their own modes, or with STAY CONNECTED on) keep running and messages are collected.
- **To wake it** touch the screen or press BOOT. The screen comes back on the page it left; that first touch does not count as a button press. An armed satellite alarm also wakes the screen.
- The screen does not turn off while the keyboard or the touch test is open.
- The LED works with the screen on too. The blinking stops once you read the message.
- **The backlight of this board cannot be switched off by software.** A turned-off screen glows faintly in the dark and the power saving is limited.

#### THEME & CYCLE (version 5.23)

Opened with the **THEME & CYCLE** button at the bottom of the SETTINGS > DISPLAY page (a tile of its own on the SETTINGS page until version 5.49).

- **COLOUR THEME:** GREEN (the original), AMBER, RED (NIGHT) or AUTO NIGHT. RED uses red tones that do not dazzle in the dark: text, the radar and the APRS map all turn red; warning and alarm colours are told apart by lighter tones. AUTO NIGHT switches to RED at sunset and back to GREEN at sunrise at your location (it stays GREEN while the clock is unknown). SSTV pictures keep their own colours.
- **AUTO CYCLE:** OFF / 15 / 30 / 60 seconds. When on, the device walks by itself through the pages you pick with the buttons below: CLOCK, PROP, VHF DX, DXC, RADAR, APRS, SAT, MESH.
  - The cycle starts from HOME or from a page that is in it. It never takes you away from another page such as settings, the keyboard or the logbook.
  - Touching the screen or pressing BOOT pauses the cycle for 2 minutes.
  - The RADAR, APRS, SAT and MESH steps change the mode: that mode's connection opens and the previous one's closes (APRS and MESH stay connected if their BACKGROUND setting is on). With only the HAM pages (the first four) the mode never changes.
  - The cycle does not run while the screen is asleep, in DMR mode or during SSTV transmission.

<table><tr>
<td align="center"><img src="img/manual/theme-cycle.png" width="240" alt="Theme and cycle"><br>THEME & CYCLE</td>
<td align="center"><img src="img/manual/theme-red.png" width="240" alt="Red theme"><br>RED (NIGHT)</td>
<td align="center"><img src="img/manual/theme-radar-red.png" width="240" alt="Red radar"><br>Radar, red theme</td>
</tr></table>

#### LOOK (version 5.78)

Opened with the **LOOK** button at the bottom right of THEME & CYCLE, or from the quick panel. Every tap on a row moves to the next choice and the sample below changes at once. The choice is stored.

| Row | Choices |
|---|---|
| STYLE | FILLED (filled boxes and buttons) / OUTLINE (frames only) |
| CORNERS | ROUND / SQUARE |
| FONT | MODERN / MONO (fixed width) / CLASSIC (the old pixel font) |
| COLOUR THEME | the same choice as on THEME & CYCLE |

For the old look set STYLE to OUTLINE and FONT to CLASSIC. The text inside the radar picture does not follow this setting.

<table><tr>
<td align="center"><img src="img/manual/look.png" width="240" alt="Look settings"><br>LOOK</td>
<td align="center"><img src="img/manual/look-classic.png" width="240" alt="The old look"><br>OUTLINE and CLASSIC</td>
</tr></table>

### SOUND

HOME > SETTINGS > SOUND. Needs a speaker on the board's speaker connector. Tapping a row changes the value and plays the new sound once.

<table><tr>
<td align="center"><img src="img/manual/sound.png" width="240" alt="Sound settings"><br>SOUND</td>
</tr></table>

| Row | Description |
|---|---|
| VOLUME | 1 to 6, then MUTED. Applies to all alert sounds on this page. DMR listening keeps its own volume (the - / + buttons on the DMR page) |
| APRS MESSAGE | Tone for a new APRS message: OFF / DOUBLE / SINGLE / TRIPLE |
| MESH MESSAGE | Tone for a new MESH message, chosen separately so the two can be told apart by ear |
| SATELLITE ALARM | Sound of an armed pass alarm: ON / OFF. When off the alarm still wakes the screen |
| EMERGENCY ALARM | APRS and radar (7500/7600/7700) emergency alarm (see the [APRS section](#emergency-alarm)): OFF / ON / ON + QUIET HRS |
| KEY CLICK | A short click on every touch: OFF / ON |
| QUIET HOURS | OFF / 22:00 - 07:00 / 23:00 - 07:00 / 00:00 - 08:00 (local time) |

- **During quiet hours** message tones and the key click are silent; the LED and the counts on the screen keep working. An armed satellite alarm still sounds, because you set it yourself.
- **Emergency alarm at night:** with **ON** it is silent during quiet hours (the screen still turns on, the LED flashes red, SOS is shown); with **ON + QUIET HRS** it sounds at any hour.
- **MUTED** silences everything on this page, the emergency alarm included.
- Message tones are not played in DMR mode. Quiet hours need the clock, so they apply only after the device has got the time from the internet.
- Upgrading from 5.0: a connection set to "ALL MODES + SOUND" keeps its sound (DOUBLE); one set to plain "IN ALL MODES" stays silent (OFF).

## 4. Aircraft radar

Shows the aircraft around the location you chose. The data comes from two volunteer ADS-B networks (adsb.fi and adsb.lol; adsb.lol has a daily request limit, so it is asked every 3 minutes, or every time while adsb.fi does not answer) and optionally a local LAN `dump1090` / `readsb` receiver (`LOCAL ADS-B`) via a streaming JSON parser.

<table><tr>
<td align="center"><img src="img/radar.png" width="240" alt="Radar"><br>Radar</td>
<td align="center"><img src="img/aircraft-detail.png" width="240" alt="Aircraft details"><br>Aircraft details</td>
<td align="center"><img src="img/aircraft-list.png" width="240" alt="Aircraft list"><br>Aircraft list</td>
</tr></table>

- **Tapping an aircraft** opens its detail page (type, registration, altitude, speed, track, squawk, route).
- **Tapping an empty spot** opens the aircraft list, sorted by distance.
- **An aircraft that drops out of the data** is shown at its estimated position for 90 seconds.
- **Map (version 5.79):** coasts and lakes (blue), country borders and the province borders of Turkey (green), airports and runways are drawn under the radar. The map is stored in the device, nothing is downloaded. RADAR SETTINGS > MAP turns off the airports or the whole map. The lines are simplified (off by a few hundred metres, a few kilometres in distant countries); not for navigation.
- **Rain (from a weather model since version 5.81.1, off by default):** with RAIN (FORECAST) on the second page of RADAR SETTINGS, the rain forecast for the current hour from the ICON-EU model of the German weather service (DWD) is drawn with dots under the map: sparse blue is less than 2 mm per hour, dense blue 2 - 5 mm, yellow 5 - 10 mm, red 10 mm and more. `RAIN 10-11` at the bottom left is the hour of the forecast; `---` means that it could not be fetched, `N/A` that your location is outside the area of the model (Europe and its surroundings). It is downloaded once an hour and after a change of range or location, only while the radar screen is open, about 2 - 5 kB. **It is a forecast, not a weather radar measurement:** it shows the total of the hour in cells of about 7 km; the rain may not have started yet or may be over, and a single shower can be in another place. Do not use it in place of warnings.
- **Lightning (version 5.81, off by default):** with LIGHTNING (SATELLITE) on the second page of RADAR SETTINGS, the flashes seen by the Meteosat-12 satellite in the last 30 minutes are drawn as small lightning signs: yellow for the last 15 minutes, green for older ones. `LIGHTNING 22:15` at the bottom is the time of the newest picture, usually 10 - 15 minutes ago; `---` means that it could not be fetched, `N/A` that the satellite does not see your location. It is downloaded every 5 minutes while the radar is open (15 with the data saver). The satellite sees the light in the cloud: a sign is not the point where lightning struck the ground, and some flashes may not be seen at all. For a sound when it is near: WEATHER > STORM.
- **The route** comes from a volunteer-maintained database and can be wrong; a route that does not fit the aircraft's position and heading is not shown. Since version 5.79 the VRS list is asked first and adsbdb only for flights it does not have; a flight with stops shows all its airports (e.g. `DXB > IST > CGN`).

- **Emergency squawk (version 5.11):** if an aircraft in range transmits 7500 (hijack), 7600 (radio failure) or 7700 (general emergency), the radar draws it in red, writes the code and callsign in the top left corner, sounds an alarm and the LED flashes red. The same aircraft rings once in 30 minutes; the alarm stops when you open the aircraft's page, when it leaves the list, or after 10 minutes. The setting is shared with the APRS emergency alarm: SETTINGS > SOUND > EMERGENCY ALARM.
- **AIRPORT WEATHER (MENU, version 5.11):** first a list of the airports with METAR within 400 km of your location (version 5.12): ICAO code, name, distance, wind, temperature and flight category; the nearest 20, two pages of 10 (**PAGE**). The airport list is refreshed once a day (at once when your location changes), the reports every 10 minutes while the page is open. Tap a row for that airport's details; for an airport not on the list enter its four-letter ICAO code with **CODE** (e.g. EGLL). The details page shows the METAR and TAF (NOAA Aviation Weather Center, aviationweather.gov); there **STATION** enters another code and **BACK** returns to the list. The report is decoded: wind (G = gusts), visibility, RVR and wind shear (WS), weather, clouds, temperature and dew point, QNH, and the flight category at the top right (VFR / MVFR / IFR / LIFR, US limits). Use the `-` / `+` buttons on the **RWY** row to step the runway heading (in 10° increments) and read the headwind/tailwind and crosswind components. The raw TAF is shown below, split at its change groups. Refreshed every 10 minutes while the page is open; **UPDATE** at most once a minute. Not for flight planning.

<table><tr>
<td align="center"><img src="img/manual/radar-menu.png" width="240" alt="Radar menu"><br>MENU</td>
<td align="center"><img src="img/manual/radar-metar-list.png" width="240" alt="Nearby airports"><br>AIRPORT WEATHER</td>
<td align="center"><img src="img/manual/radar-metar.png" width="240" alt="Airport weather"><br>Airport details</td>
<td align="center"><img src="img/manual/radar-settings.png" width="240" alt="Radar settings"><br>RADAR SETTINGS</td>
</tr></table>

| Setting | Description |
|---|---|
| RANGE | Radar range |
| LABELS | How long aircraft labels stay visible |
| TRAILS | Trails behind the aircraft |
| MAP | Map under the radar: MAP + AIRPORTS (default) / ON (no airports) / OFF |
| MOTION | Smooth movement between updates |
| RAIN (FORECAST) | On the second page; rain forecast for the current hour: ON / OFF (default) |
| LIGHTNING (SATELLITE) | On the second page; flashes seen by satellite (version 5.81): ON / OFF (default) |
| FILTER | Quick aircraft filter: ALL / MIL (military) / EMG (emergency) / LOW<10k / HI>10k |
| LOCAL ADS-B | Local LAN `dump1090` / `readsb` JSON URL (e.g. `http://192.168.1.50/data/aircraft.json`); empty uses online feeds only |

### GLIDERS and BALLOONS (version 5.39)

RADAR MENU > **GLIDERS** and RADAR MENU > **BALLOONS** (one page until version 5.72). They add two more kinds of targets to the aircraft radar. Each has its own list (at most 12 rows), and a button at the bottom goes from one to the other; inside the radar range they also appear on the aircraft radar with their own symbol (glider: a diamond, balloon: a ring with its basket), and tapping one opens the same details page as for aircraft.

**Gliders** come from the [Open Glider Network](https://www.glidernet.org) (ODbL data): gliders, tow planes, paragliders, helicopters and other aircraft carrying a FLARM or OGN device. A row gives the name, height, climb rate (m/s), distance and direction.

- **Off by default.** The **OGN ON / OFF** button at the bottom switches it. It connects only in RADAR mode and while the GLIDERS page is open; the area is the radar range, at most 150 km.
- **Privacy:** an aircraft is shown only after the OGN device database has been asked. If its owner does not want to be tracked, it is never shown. If it is not registered, or the owner does not want to be identified, it is shown by its type only (`GLIDER`, `PARA`, `TOW`...) without a registration. If the database cannot be reached, everything stays hidden. The line at the top says how many are shown, how many are hidden by their owner's choice and how many are being checked.
- An aircraft that ADS-B already shows is not drawn twice. The details page of a glider makes no route lookup.
- OGN data is only displayed; it is not stored or passed on. A target not heard for two minutes is removed.

**Balloons** come from [SondeHub](https://sondehub.org) (CC BY-SA 2.0 data): weather radiosondes and amateur balloons heard within 300 km in the last 3 hours. A row gives the serial number, height, ascent (+) or descent (−) rate (m/s), distance, direction and how long ago it was heard.

- SondeHub asks applications not to poll. So it is **asked only when you press UPDATE, at most every 10 minutes**; never when the page opens and never by itself.
- The place shown is the last known one. A balloon stays on the radar, with a hollow symbol, for 15 minutes after it was heard; older ones remain in the list (for hunting a landed sonde).
- The places in the list are those of the last UPDATE; tap a balloon for live following and a landing estimate.
- **APRS balloons** (version 5.43): balloons heard while the APRS-IS link is up (in APRS mode, or with APRS SETTINGS > STAY CONNECTED on) join the list and the radar too: stations with the balloon symbol, and stations whose name ends in `-11` and that report a height at least 300 m above the ground. No new connection is made for this and the filter is not changed; after UPDATE the APRS balloons of the last 3 hours stay in the list. The status line says how many came by APRS.

**Following one balloon** (version 5.40): tapping a balloon in the list opens its page. With **TRACK** on, the device follows only that balloon on SondeHub's live stream (the way SondeHub recommends; the list is not asked again): height, ascent or descent rate, drift, distance and direction from you, position, locator and when it was last heard are refreshed within seconds. The followed balloon is live in the list and on the radar too.

- **Landing estimate:** once the balloon is coming down, the estimated landing point, its distance from you and the time left are shown. The sink rate is slowed down towards the ground, and your home altitude is used as the ground level.
  - **For the followed balloon** (version 5.41) the wind is what the balloon itself measured: the device records the drift in every 500 m layer and, on the way down, crosses each layer with that layer's wind. The heading says for how much of the way down the wind is known (`its own winds known for 86% of the way down`). The earlier you switch TRACK on, the more layers are measured; where a layer is missing, the nearest measured one is used.
  - In the layers the balloon did not measure, the **model wind** from SondeHub's prediction is used once that has been fetched (version 5.42); the heading gives both shares (`winds: own 6%, model 94% of the way down`). This is what repairs the estimate when TRACK was switched on late.
  - **For a balloon that is not followed**, and while no wind has been recorded, the estimate is rough (`ROUGH`): the wind is taken as steady.
  - Either way it is an estimate: the wind changes with time and the height of the terrain is not known. It improves as the balloon comes lower.
- **SondeHub's prediction** (version 5.42): SondeHub computes a flight path for every balloon with a real wind model. **It is asked only when you ask:** once when you press TRACK, and when you tap the estimate area of the page (below the position rows); at most every 5 minutes for the same balloon. It is not refreshed by itself; the page says how old the prediction is.
  - While the balloon is rising, the estimate area shows SondeHub's prediction: landing place, distance from you, landing time, and the expected burst height and time.
  - While it is coming down, the device's own estimate (renewed with every reading) is on top and SondeHub's is one line below it. If they differ, the device's is the newer one; SondeHub's is as it was when asked.
  - On the radar, white dots are SondeHub's predicted path and a white square with `SH` its landing place. GRAPH draws the same path as white dots.
  - The hint line at the bottom gives the state: asking, when it can be asked again, an error number, or "no prediction for this balloon".
- **Readings and the air profile** (version 5.43): the **AIR** row shows the sonde's temperature, humidity, pressure and battery (not every sonde sends all of them). With GRAPH open, a tap on the graph opens **AIR PROFILE**: temperature and dew point measured below 6000 m (left) and the M curve (right). A layer where M falls with height is a **duct** for VHF/UHF; the page gives its base, top and strength (dM) and draws it in red. Without a duct it gives the steepest gradient (standard air is -40 N/km, a duct is below -157). For 6 hours the result is also a note on the [OPENINGS](#9-ham-radio) page.
  - It is a single sounding at the place the balloon flew through. For the low layers you must be following the balloon while it is near the ground. Which bands a duct would carry is not worked out.
- **Status line** (version 5.43): while a balloon is followed, one line stays at the bottom of the HOME screen and along the lower edge of the radar, such as `W4200001 DOWN 49298ft, lands 47km ENE 26min`, so you can keep an eye on it from another page.
- **Sound:** once when a balloon followed on its way up bursts; once when the estimated landing is within 100 km; once when its signal stops for two minutes on the way down (taken as landed). After that the page shows the last heard position and where it probably came down.
- **When the signal stops** (version 5.51.1): after two minutes without a position on the way down the status line says `SIGNAL LOST at <height>`. `DOWN?` (taken as landed, with a sound) comes only while the stream is connected and once enough time has passed to reach the ground from the last height at that speed; a lost connection does not count as a landing.
- **Track on the radar** (version 5.41): while TRACK is on, the aircraft radar draws the balloon's track: blue on the way up, yellow on the way down; a white cross and `BURST` where it burst; a yellow sight and `LANDING` at the estimated landing place (`DOWN?` once the signal has stopped), with a dashed line from the last position.
- **GRAPH** (version 5.41): height against time (blue up, yellow down, dashed the estimate to the ground, a cross at the burst). Below it: the highest point and its time, the average climb and sink rates, the strongest wind it met and the range of heights the wind record covers. The record starts when you switch TRACK on; it stays in the graph after TRACK is switched off and is cleared when another balloon is followed or the device restarts.
- **MAP QR:** a QR code of the last heard position; scanned with a phone camera it opens the map at that point. Tapping the code switches to the device's landing estimate, then (if fetched) to SondeHub's prediction, then back to the last position.
- If the stream drops it reconnects after a minute; after five failures in a row TRACK switches itself off. The stream is paused in DMR mode. One balloon at a time, for at most 6 hours.

<table><tr>
<td align="center"><img src="img/manual/sonde-track.png" width="240" alt="Following a balloon"><br>following a balloon</td>
<td align="center"><img src="img/manual/sonde-qr.png" width="240" alt="Map QR code"><br>MAP QR</td>
</tr><tr>
<td align="center"><img src="img/manual/sonde-graph.png" width="240" alt="Flight graph of a balloon"><br>GRAPH</td>
<td align="center"><img src="img/manual/radar-balloon-track.png" width="240" alt="Balloon track on the radar"><br>track, burst and estimated landing on the radar</td>
</tr><tr>
<td align="center"><img src="img/manual/sonde-sh-prediction.png" width="240" alt="SondeHub's prediction"><br>SondeHub's prediction for a rising balloon</td>
<td align="center"><img src="img/manual/sonde-graph-sh.png" width="240" alt="SondeHub's predicted path in the graph"><br>GRAPH: the white dots are SondeHub's prediction</td>
</tr><tr>
<td align="center"><img src="img/manual/sonde-air-profile.png" width="240" alt="Air profile with a duct"><br>AIR PROFILE: the red layer is a duct</td>
<td align="center"><img src="img/manual/air-xtra-aprs.png" width="240" alt="APRS balloons in the list"><br>balloons heard by APRS in the list</td>
</tr></table>

<table><tr>
<td align="center"><img src="img/manual/air-xtra.png" width="240" alt="Gliders"><br>GLIDERS</td>
<td align="center"><img src="img/manual/balloons.png" width="240" alt="Balloons"><br>BALLOONS</td>
</tr><tr>
<td align="center"><img src="img/manual/radar-gliders.png" width="240" alt="Gliders on the radar"><br>gliders on the radar</td>
<td align="center"><img src="img/manual/glider-detail.png" width="240" alt="Glider details"><br>details</td>
</tr></table>

## 5. APRS map

Shows the APRS stations around you on an OpenStreetMap map. If a callsign is set, the device connects to the APRS-IS network. Stations appear as they transmit; the map starts empty.

| Button | Function |
|---|---|
| HOME | Back to the start screen |
| `-` / `+` | Zoom out / zoom in |
| `^ v < >` / `CENTER` | Touch map pan (edge arrows); when panned away, the yellow `CENTER` button recentres on your location |
| MENU | APRS menu |
| LIST | Station list |
| Envelope | Messages; turns yellow when there are unread messages |

<img src="img/manual/aprs-map.png" width="240" alt="Map view"><br>Map view. Map: © OpenStreetMap contributors.

- **Tapping a station** opens its details (last heard, distance, speed, comment; for weather stations temperature, wind, humidity, pressure, 1h / 24h / midnight rain). Positionless `_` weather packets are also applied to known stations.
- **Weather graph:** a weather station's page has a **GRAPH** button. It shows temperature, pressure and wind (gusts as dots) over the time the device has been listening, up to 24 hours. One point is kept every 10 minutes for up to 8 weather stations, only while APRS is connected (STAY CONNECTED keeps it going in the other modes). The history is stored atomically (`.tmp` + `rename`) in FFat (`/wx.dat`) and survives power-off; the last 24 hours are kept. Points are added only while the clock is set (internet or GPS time). The file is written while the screen sleeps, or at least every two hours; up to the last two hours before a power cut can be lost. With fewer than two points the page says "Collecting data".

<img src="img/manual/aprs-wx-graph.png" width="240" alt="Weather graph"><br>Weather graph
- **Map tiles** are downloaded once and stored on the device. When storage fills up, the device makes room by deleting tiles outside your own location and the area you are currently viewing. Under DATA SAVER or an OSM rate limit (HTTP 429) a clear yellow banner is shown on the map.

<table><tr>
<td align="center"><img src="img/aprs-station-list.png" width="240" alt="Station list"><br>Station list</td>
<td align="center"><img src="img/aprs-weather-station.png" width="240" alt="Weather station"><br>Weather station</td>
<td align="center"><img src="img/manual/aprs-menu.png" width="240" alt="APRS menu"><br>MENU</td>
</tr></table>

### Emergency alarm

If an APRS station sends its position with the Mic-E "Emergency" status (the emergency option on handheld radios), the device raises an alarm: the screen turns on if it was off, the LED flashes red quickly, the speaker plays four tones; **SOS** and the callsign appear on the APRS tile of the home screen and in the top left corner of pages, and the map's status line turns red. Opening that station's page, or 10 minutes passing, silences it; it does not sound again for the same station within half an hour.

<img src="img/manual/aprs-emergency.png" width="240" alt="Station reporting an emergency">

- Only stations in the area covered by the map are heard.
- Packets sent as a test trigger the alarm too. To turn it off, or to choose whether it sounds during quiet hours: HOME > SETTINGS > SOUND > EMERGENCY ALARM.
- This is information only; in a real emergency, notify the proper authorities.

### APRS settings

MENU > APRS SETTINGS (two pages; switch with `<` and `>`).

<table><tr>
<td align="center"><img src="img/manual/aprs-settings.png" width="240" alt="APRS settings"><br>APRS SETTINGS</td>
<td align="center"><img src="img/aprs-beacon.png" width="240" alt="Beacon"><br>BEACON</td>
</tr></table>

| Row | Description |
|---|---|
| BEACON | Position reporting settings (below) |
| MAP BRIGHTNESS | Brightness of the map |
| CALLSIGN LABELS | Callsign next to each station |
| RF LINKS ON MAP | Coloured lines for direct radio links on the map (see [NETWORK > RF LINKS](#rf-links-who-hears-whom-directly-version-528)) |
| SITE DATA | Data from the project's site (version 5.62; **OFF** by default, on page 2 of the settings). See [SITE DATA](#site-data-data-from-the-site-version-562) |
| KEEP STATIONS | How long a station that is no longer heard stays on the map |
| STAY CONNECTED | Keeps the APRS connection open in other modes (OFF / IN ALL MODES); details in the [MESH section](#8b-mesh-meshtastic) |
| APRS SERVER | APRS-IS server host (default `rotate.aprs2.net`; reconnects on change) |
| PORT | APRS-IS port number (default `14580`) |
| CLEAR MESSAGES | Deletes APRS messages stored in NVS; a second tap confirms |
| CLEAR MAP CACHE | Deletes only the map tiles stored in FFat; APRS messages (in NVS) as well as the logbook, MESH messages/nodes, weather history and the 24-picture SSTV gallery (stored atomically in FFat via `.tmp` + `rename`) are kept. If storage cannot be opened it shows "STORAGE ERROR" and erases nothing; only FACTORY RESET formats it. Shows how full the storage is; a second tap confirms |

### SITE DATA: data from the site (version 5.62)

The project's site (hamdeck.serkantan.com.tr) listens to the APRS traffic of Türkiye all the time. With `APRS SETTINGS > SITE DATA` on, the device takes three things from it:

- **The map fills at once.** On entering APRS the nearest 100 stations appear on the map and in the list with their real age. When a station is heard live, the live packet takes over. LAST HEARD says `(site)` for a station known only from the site. Records from the site never raise an alert (FRIENDS, PROXIMITY, emergency).
- **TRAIL.** A new button on the station page: the map centres on the station and draws where it went in the last 24 hours as a pink line. The text below it gives the number of points and the time span (`TA6SST-9 45 pts 6h`). CENTER ends it.
- **MY PACKETS** starts with who heard you by radio in the last 7 days and **FARTHEST**, the most distant station that heard you without a digipeater. White rows are direct, green ones came through a relay. Your call sign and your other SSIDs seen on the map are asked for (three names at most).

**What is sent:** nothing while the setting is off. When on: your position rounded to about 1 km and the radius for the map, the name of the station for TRAIL, your call sign for MY PACKETS. No password is sent.

**When the site does not answer** the device works from live APRS-IS as before; the setting row says `ON, no answer` and it tries again at growing intervals.

### Position reporting (BEACON)

**Off** by default. If you turn it on, your position is sent to the APRS network; this information is public and archived. By default the position is sent with 1–2 km of ambiguity. The page sets the symbol, interval, comment and status text; SEND NOW sends once by hand.

### RF DECODER: APRS without the internet (version 5.22)

On the APRS map, MENU > the **RF DECODER** tile. Tune your radio to 144.800 MHz FM and hold its speaker near the board's microphone; the board decodes the 1200 baud AFSK packet sound and lists the APRS packets it hears. No internet is needed.

- Each row shows the sender, the path (a used digipeater is marked `*`), the distance to you if it reports a position, its age and the packet text. The last six packets are shown.
- Stations that report a position also join the APRS map and station list.
- The bar at the top is the sound level. If it turns yellow the sound is too loud: lower the radio's volume or reduce the microphone gain with **GAIN**. If it never moves, turn the volume up.
- The **damaged** counter counts packets that were heard but failed the checksum; if it keeps rising, try another volume and keep the radio's squelch open.
- Receive only: the board transmits nothing, does not pass what it hears to APRS-IS and does not acknowledge messages.
- Feeding the sound by cable from the radio's headphone output gives a cleaner result than the speaker; setting a level that suits the board's microphone input is up to you.

<table><tr>
<td align="center"><img src="img/manual/aprs-rf.png" width="240" alt="APRS RF decoder"><br>RF DECODER</td>
</tr></table>

### NETWORK: the APRS network (version 5.29)

On the APRS map, the MENU > **NETWORK** tile collects what can be learnt about the network from APRS packets. While the page is open the device connects to APRS-IS.

| Tile | What it shows |
|---|---|
| RF LINKS | Who heard whom directly (described [below](#rf-links-who-hears-whom-directly-version-528)) |
| DIGIPEATERS | Digipeaters and gates: packets carried in the last hour, stations heard directly, longest link, last heard. One that has been quiet for over an hour is written `SILENT` in yellow. On top, how many relays the packets went through. Tap a row for that station's links |
| MY PACKETS | The path of packets sent by radio under your call sign (any SSID): sender > relays > gate. What the device sends over the internet is not shown |
| FREQUENCIES | Repeaters and stations that announce a frequency in their APRS packet (frequency, shift, tone), nearest first. Tap a row for the station page |
| BULLETINS | Announcements addressed to everyone (BLN...), newest first. Shown: those whose sender is on your map or in your own country |
| TELEMETRY | Stations sending telemetry (battery voltage, temperature...). Tap a row for the five channels and a graph of the last measurements |
| ALERTS | Two alerts: [FRIENDS](#friends-friend-alert-version-531) (one of your chosen call signs is heard) and, with the button on that page, [PROXIMITY](#proximity-proximity-alert-version-533) (any station comes near your location) |

The station page has new rows too: **PHG** (power, antenna height, gain and expected range; a rough flat-terrain estimate), **FREQUENCY** and **TELEMETRY** (tap for the graph page). On the map the white line and ring ahead of a moving station is its estimated present position from speed and course; with the RF LINKS layer on, a coverage circle is drawn for stations that report PHG; with callsign labels on, weather stations show their temperature. The `xPHG` column in RF LINKS tells how many times the expected range of the two ends a link is.

<table><tr>
<td align="center"><img src="img/manual/aprs-network.png" width="220" alt="NETWORK"><br>NETWORK</td>
<td align="center"><img src="img/manual/aprs-digipeaters.png" width="220" alt="Digipeaters"><br>DIGIPEATERS</td>
<td align="center"><img src="img/manual/aprs-telemetry.png" width="220" alt="Telemetry"><br>TELEMETRY</td>
</tr></table>

### RF LINKS: who hears whom directly (version 5.28)

On the APRS map, the MENU > NETWORK > **RF LINKS** tile works out from the path of APRS packets **who heard whom directly by radio** and lists the links of the last 60 minutes, longest first: sender, hearing station, the sender's locator, bearing (from the hearing station), distance, minutes ago and number of packets. The distance cell goes from green (near) through yellow and orange to red (over 400 km). The normal digipeater network around you looks green and yellow; when the lines grow and turn orange or red there is a VHF opening (tropo).

- Tap a call sign to see only that station: `hears` are the stations it hears, `is heard by` those that hear it; the bearing is from that station. **ALL** returns to every link.
- When you tap a station on the APRS map and its call sign is in the repeater list (e.g. `YM6KTK-3` → `YM6KTK`), the top of the page also shows the repeater's frequency, shift and tone (`RPT 145.7875 -0.6 T88.5`).
- **ON MAP** draws the links as coloured lines on the APRS map and opens the map. Switch the layer off in `APRS SETTINGS > RF LINKS ON MAP`.
- While the page is open the device connects to APRS-IS. The area covered is the surroundings of the APRS map; zoom the map out to watch a wider area. A station's link can be drawn only after its position packet has been heard.
- Limits: hops through relays that do not write their call into the path (such as WIDE1) cannot be known and are skipped. HF APRS gates can look like long links.

<table><tr>
<td align="center"><img src="img/manual/rf-links.png" width="240" alt="RF links"><br>RF LINKS</td>
<td align="center"><img src="img/manual/rf-links-map.png" width="240" alt="RF links on the map"><br>ON MAP</td>
</tr></table>

### FRIENDS: friend alert (version 5.31)

MENU > NETWORK > ALERTS opens **FRIENDS** (version 5.49; a tile of its own before), which watches up to 8 call signs. When one is heard on APRS (for the first time, or after 30 minutes of silence) the device plays a short sound, wakes the screen if it is off and shows who was heard.

- Tap an empty row and type the call sign. `TA1ABC` covers every SSID (TA1ABC-7, TA1ABC-9...); `TA1ABC-9` only that SSID. `X` on the right removes a row.
- Each row shows when it was last heard, distance and bearing, how it was heard (`radio, gate ...`: a gate heard it by radio; `internet`; `heard by this device (RF DECODER)`) and under which SSID. Rows heard in the last 30 minutes are blue. Tap a row for the station page.
- Where the alert shows: `FRIEND TA1ABC-7` in the top left corner of titled pages, `FRIEND` on the APRS tile of HOME, distance and bearing in the status line of the APRS map; on the map, a blue double ring around the stations in the list. The note goes away when you open FRIENDS or that station's page, or after 10 minutes.
- **ALERT:** `SOUND` (sound and wake the screen), `SILENT` (screen only), `OFF`. Volume and quiet hours follow SETTINGS > SOUND.
- Outside APRS mode it works only with **APRS SETTINGS > STAY CONNECTED** on. With the RF DECODER open, packets decoded from the microphone count too. Packets sent by this device under its own call sign never alert.
- The list can also be edited in the web panel (APRS FRIEND ALERT) and is part of the backup. The last-heard information is lost at power-off.

<table><tr>
<td align="center"><img src="img/manual/aprs-friends.png" width="220" alt="Friend alert"><br>FRIENDS</td>
<td align="center"><img src="img/manual/aprs-friend-badge.png" width="220" alt="Corner note"><br>corner note</td>
</tr></table>

### PROXIMITY: proximity alert (version 5.33)

MENU > NETWORK > ALERTS > **PROXIMITY** (the button on the FRIENDS page since version 5.49) warns when any station, in a list or not, **comes** closer to your location than the distance you set.

- **RADIUS:** 1, 2, 5 (default), 10, 20 or 50 km. **REPEAT AFTER:** the same station does not warn again before this time has passed (10, 30, 60, 120 minutes), for positions that hop back and forth over the edge. **MOVING ONLY:** when on, only stations that report a speed of 5 km/h or more count. **ALERT:** OFF (default), SOUND (sound + wakes the screen), SILENT (on screen only). Tap a row to change it; it is stored.
- "Comes closer" means its last known position was outside and the new one is inside. A station seen for the first time already inside warns only if it is moving, so the fixed digipeaters, gates and home stations around you do not set off a flood of warnings when the device starts.
- Your own call sign (any SSID), objects and items never count.
- Where it shows: `NEAR TA1ABC-9` in the top left corner of titled pages, distance, bearing and speed in the status line of the APRS map. The note goes away when you open PROXIMITY or that station's page, or after 10 minutes. The last five warnings are listed at the bottom of the page; tap a row for the station page.
- Outside APRS mode it needs APRS SETTINGS > STAY CONNECTED on. Packets from the RF DECODER count too. Volume and quiet hours follow SETTINGS > SOUND. With the alert off no station is watched.

<table><tr>
<td align="center"><img src="img/manual/aprs-proximity.png" width="220" alt="Proximity alert"><br>PROXIMITY</td>
</tr></table>

## 6. APRS messages

The envelope icon on the map, or MENU > MESSAGES. The last 35 messages are stored in NVS and survive power-off.

<table><tr>
<td align="center"><img src="img/manual/aprs-messages.png" width="240" alt="Message list"><br>Message list</td>
<td align="center"><img src="img/manual/aprs-message-view.png" width="240" alt="Message page"><br>Message page</td>
</tr></table>

- **Tapping a message** opens the full text in large type. REPLY writes to that station, DELETE removes the message.
- **Status of an outgoing message:**

| Text | Meaning |
|---|---|
| queued | Waiting, not sent yet |
| sent 2/4, no ack | Sent, waiting for an acknowledgement (four attempts) |
| delivered | The other station confirmed receipt |
| NO ACK | No reply after four attempts |
| REJECTED | The other station rejected it |

"delivered" only appears if the other station is connected to the network at that moment and can receive messages. You cannot send a message to your own callsign.

### New message

After pressing NEW you choose the recipient first, then the text.

<table><tr>
<td align="center"><img src="img/manual/aprs-quick-stations.png" width="240" alt="Quick recipients"><br>1. Recipient</td>
<td align="center"><img src="img/manual/aprs-quick-texts.png" width="240" alt="Quick texts"><br>2. Text</td>
</tr></table>

- **Tapping a saved recipient** selects it. TYPE CALLSIGN lets you type one.
- **Tapping a saved text** opens the keyboard with that text; OK sends it, or edit it first. TYPE TEXT opens an empty keyboard.
- **Tapping an empty row** adds a new recipient or text. **X** deletes the row.
- **Prefix:** a recipient can have a text that is put at the start of every message. For the APRS–WhatsApp gateway (WTSAPP) this has the form `@nickname ` (the trailing space is preserved). See [wtsapp.org](https://wtsapp.org) for how the gateway works.
- A message is at most 64 characters (prefix included) and ASCII only.

## 7. DMR monitor

Shows who is talking right now on the talkgroups you selected on the BrandMeister network, and the most recent calls. With LISTEN the calls are played through the speaker (see below).

<table><tr>
<td align="center"><img src="img/manual/dmr.png" width="240" alt="DMR monitor"><br>DMR monitor</td>
<td align="center"><img src="img/manual/dmr-settings.png" width="240" alt="DMR settings"><br>GROUPS</td>
</tr></table>

- **Top box (version 5.13):** the talkgroup you listen to (e.g. TG 28642) and only who is talking in it: callsign, name, country, how long. If no one is talking, the last talker in that group and the time.
- **List:** the last 35 calls in all watched groups; rows of the listened group are white (yellow while talking), the others green. The CC column is the country, from the country code at the start of the DMR ID.
- **Choosing a group:** tap a row to listen to that row's talkgroup (the choice is stored). Audio always comes from one group, so two groups never mix.
- **Paging:** the **<** and **>** buttons above the list.
- **GROUPS:** which groups appear in the list. With TURKEY (286…) on, every group starting with 286 is watched; up to five more group numbers can be entered.
- **LISTEN** plays the audio of the listened talkgroup through the speaker. The device logs in to BrandMeister with your DMR ID and hotspot password (GROUPS > ACCOUNT); the voice arrives in DMR's own codec (AMBE+2) and is decoded on the device in software (`mbelib-neo` full Golay C0+C1 error concealment and 8 → 16 kHz **11-tap half-band FIR** upsampling). **VOL- / VOL+** set the volume.
- **REPLAY / STOP:** the last 12 seconds of the most recent heard call are buffered in PSRAM; tap **REPLAY** to play it back, or **STOP** to stop playback.
- The decoder is open source (OpenDMR / `mbelib-neo`) and sounds a little more metallic than a radio. The device only listens; it does not transmit.
- At the end of every call the serial monitor shows how long decoding took (`DMR ses: konusma cozuldu ...`); it must stay under 60 ms per packet. If the board is too slow the page says "decoding too slow".

This mode downloads data continuously (about 25 MB per hour).

## 8. Satellites

Shows the passes of eight built-in amateur satellites (ISS, SO-50, AO-91, PO-101, AO-123, CAS-3H, RS-44, FO-29) plus up to 2 custom NORAD `CATNR` satellites over your location for the next 48 hours. Orbit data is fetched from CelesTrak every 12 hours (or manually via the **REF TLE** button on the pass list) and stored on the device; the calculation runs on the device. On first start it can take from a few seconds to half a minute.

<table><tr>
<td align="center"><img src="img/manual/sat-passes.png" width="240" alt="Pass list"><br>Pass list</td>
<td align="center"><img src="img/manual/sat-satellite.png" width="240" alt="Satellite page"><br>Satellite page</td>
<td align="center"><img src="img/manual/sat-pass.png" width="240" alt="Pass page"><br>Pass page</td>
</tr></table>

- **Pass list:** the passes of all satellites in one list, by time. Columns: satellite, day, rise time, maximum elevation, duration, time left (`IN PROGRESS` during an active pass) and Sunlit/Eclipse (`SUN` / `ECL`) badge. High passes (above 40°) are yellow; these are the easiest with a handheld radio. The **REF TLE** button at the bottom refreshes orbit data on demand.
- **Tapping a row** opens that satellite's page: listen and send frequencies, tone, where the satellite is now and its next passes.
- **Tapping a pass** opens the pass page.
  - Sky plot: the centre is straight overhead, the outer ring is the horizon, north is up. The filled dot is the rise, the hollow ring the set; during a pass the yellow dot is where the satellite is now.
  - Rise, highest point and set, with times, directions and Sunlit/Eclipse (`SUN` / `ECL`) status.
  - Frequencies: before the pass, the Doppler-shifted values at rise and at set; during the pass, the frequency to tune right now.
  - **ALARM:** arms an audible alert on the speaker for that pass (before the rise and at the rise). Up to 6 alarms are saved persistently in NVS and survive power-off (shows "ALARMS FULL (6/6)" when full).

**MAP (satellite map):** tap the box that shows where the satellite is now on the satellite page (`MAP >`), or the sky drawing on the pass page. The world map shows the satellite (yellow in sunlight, blue in shadow), its **footprint** (yellow line: the area where the satellite is above the horizon at that moment; stations inside it can hear each other through the satellite), the ground track for about one orbit (white) and the part of the selected pass (thick yellow). Opened from a pass it shows the peak of that pass; **SHOW NOW / SHOW PEAK** switches between the present and that moment.

- **DX LOC (the other station):** type the locator of the station you want to work (e.g. `IO91`). It is marked with a blue diamond. **BOTH 22:16:28-22:19:08 2:40** is the time in that pass when both of you have the satellite in view; the line below tells how high the other station will see it. **NEXT ...** is the first pass in the list with a common window; tap it to open that pass. **TOO FAR** means the two places are too far apart for this satellite. The calculation assumes a flat horizon (0°); hills, buildings and the other station's altitude are not counted, so the real window can be a little shorter at both ends. Leave the field empty and press OK to remove the other station.
- On the sky drawing of the pass page the orange ring is the **Sun** when it is above the horizon. The **CTCSS** tone is written next to the transmit frequency.

<img src="img/manual/sat-map.png" width="240" alt="Satellite map">

**The DOPPLER button** (on the pass page) opens the step table. Depending on the configured step (`5 / 2.5 / 1 kHz` or 100 Hz `LINEAR` mode for linear transponders like RS-44 and FO-29), the table lists at what time during the pass the listen and send frequencies move to which step; while the pass is under way the current row is yellow. At the top, the satellite's current direction (AZ, with compass point) and height above the horizon (EL) are shown large; that is where to point the antenna.

<img src="img/manual/sat-doppler.png" width="240" alt="Doppler step table">

The device does not know whether a satellite is switched on at the moment; it only calculates where it is in the sky and whether it is sunlit or in eclipse. Some satellites run on a schedule or only in sunlight; such notes are on the satellite page.

### Satellite settings

MENU > SATELLITE SETTINGS.

<table><tr>
<td align="center"><img src="img/manual/sat-settings.png" width="240" alt="Satellite settings"><br>SATELLITE SETTINGS</td>
<td align="center"><img src="img/manual/sat-pick.png" width="240" alt="Satellite selection"><br>SATELLITES</td>
</tr></table>

| Row | Description |
|---|---|
| LOWEST PASS SHOWN | Passes whose highest point stays below this elevation are not listed (5, 10, 20, 30°) |
| ALARM | How many minutes before the rise the alert sounds (1, 2, 5) |
| DOPPLER STEP | Doppler table step: `5 kHz` / `2.5 kHz` / `1 kHz` / `LINEAR` (100 Hz for SSB/CW linear transponders) |
| SATELLITES | Which satellites to follow. RS-44 and FO-29 need an SSB/CW radio; turn them off if you use an FM handheld |
| CUSTOM SAT 1 / 2 | NORAD catalogue number (`CATNR`) for up to 2 custom satellites (also editable in the web panel). Name, frequencies and CTCSS tone are set in the web panel |
| PASS CALCULATION | How the pass list is calculated. `FAST` (default): the short calculation. `PRECISE`: the earlier method with the full calculation at every step; takes about 30 seconds on the board. Times differ by a second or two at most and the highest elevation by about 0.1°. Tapping the row recalculates the list |

## 8b. MESH (Meshtastic)

Shows the traffic that Meshtastic nodes forward to an MQTT server and sends messages the same way; no extra hardware is needed. The default server is the TA Mesh community server (`mqtt.tamesh.org`), and standard encrypted Meshtastic brokers (e.g. `mqtt.meshtastic.org`) are also supported.

**Setup:** under MENU > MESH SETTINGS (two pages), enter the details from the network's membership page in the USER NAME and PASSWORD rows (the TA Mesh server needs membership; a connection without an account is tried only on another server that you enter in the SERVER row yourself). SERVER, PORT (`1883`), TLS (`8883`), ROOT TOPIC, CHANNEL and PSK are configured here.

<table><tr>
<td align="center"><img src="img/manual/mesh-messages.png" width="240" alt="Mesh messages"><br>Messages</td>
<td align="center"><img src="img/manual/mesh-nodes.png" width="240" alt="Nodes"><br>NODES</td>
<td align="center"><img src="img/manual/mesh-node.png" width="240" alt="Node details"><br>Node details</td>
</tr><tr>
<td align="center"><img src="img/manual/mesh-map.png" width="240" alt="Node map"><br>MAP (zoomed in)</td>
<td align="center"><img src="img/manual/mesh-settings.png" width="240" alt="Mesh settings"><br>MESH SETTINGS</td>
</tr></table>

- **Main screen:** channel messages, newest first. Each row starts with the short names of the sender and the recipient (ALL: everyone). Tapping a message opens the full text. A message written as a reply starts with `[re NAME]`, and its page shows which message it answers. Emoji reactions do not open a row of their own; they stand next to the name on the message they belong to (`(+1) x2`: two reactions, the last one a like). The bottom of the message page shows how many hops the message took to the MQTT gateway (when reported).
- **NODES:** the nodes heard, most recent first. Tapping one opens its details: position, distance from you, locator, battery, temperature, signal at the gateway.
- **Status line at the top:** connection state, packet and node counts. If you see "login refused", check the user name and password.
- **MAP:** nodes that report a position, on a map of Turkey (when your location is outside Turkey, automatically switches to a centred regional lat/lon grid map). Tapping the map zooms into that area; tapping a node opens its details, tapping an edge scrolls the map.
- **Encryption (AES-CTR PSK), TLS and port:** under MESH SETTINGS, **PSK PRESET** toggles in one tap between unencrypted (`NONE`, TA Mesh) and the default Meshtastic key (`AQ==`); **PSK** accepts a custom 128-bit or 256-bit Base64 channel key. Turning **TLS** on switches to encrypted MQTT (auto-switching port 1883 ↔ 8883; customisable under **PORT**).
- **WRITE TO CHANNEL:** writes a message to the channel (at most 64 characters). **REPLY (DIRECT)** on the message page writes to that node only. Your own messages appear as "ME" in the list.
- **Did it arrive:** a message sent with REPLY (DIRECT) asks the recipient node for an acknowledgement. In the list its status replaces the name: **waiting**, **DELIVERED** (the recipient node confirmed), **NO ACK** (nothing within two minutes), **FAILED** (the network reported an error). The network sends no acknowledgement for messages to the channel (ALL); whether those reached the radio side cannot be seen from the device.

<img src="img/manual/mesh-delivered.png" width="240" alt="Status of a direct message">

- **SHARE POSITION:** under MESH SETTINGS, **OFF** by default. Each tap steps through OFF > APPROX. 3 km > EXACT. When on, the position from the common LOCATION setting is published to the network 30 seconds after connecting and then every 15 minutes. With APPROX. the position is rounded to a grid point about 3 km across. A published position is visible to everyone on the network and to map sites that listen to MQTT; use APPROX. if you do not want to show your home address.
- **Behaviour on the network:** the device acknowledges messages sent directly to you and answers nodes that ask for your name or position (position only while sharing is on). While position sharing is on it also publishes a map report for network maps; on the map the precision is at most about 700 m.
- **STAY CONNECTED:** found separately under MESH SETTINGS and APRS SETTINGS, **OFF** by default. When off, the connection closes as you leave the mode and messages arriving meanwhile are missed. A tap switches between OFF and IN ALL MODES. With **IN ALL MODES** the connection stays open in every mode, DMR included, and while the screen is off; messages are collected, and the APRS beacon and MESH position keep being sent. Only if internal memory runs low in DMR mode is it held back until you leave DMR mode (the serial monitor says so). The sound of a new message is chosen under HOME > SETTINGS > SOUND. When a message arrives, the home screen shows a count such as "2 NEW" on the relevant tile, and other pages show "APRS 2" / "MESH 2" in the top left corner. While connected with no new messages, the home screen shows "ON".

<img src="img/manual/home-new-messages.png" width="240" alt="New message count on the home screen">

- **PACKET LOG:** MENU > PACKET LOG lists the last 60 packets from the network, newest first: sender, recipient, packet type (TEXT, POSITION, NODE INFO, TELEMETRY, ENCRYPTED...) and, where known, the signal at the gateway that heard it (dB) and the hops up to that gateway. Handy for seeing whether the network is alive.

<img src="img/manual/mesh-packets.png" width="240" alt="Packet log">

- **Messages and nodes are kept:** the last 40 messages (`/meshmsg.dat`) and 80 nodes (`/mesh.dat`) are written to FFat and come back after a power cycle. New messages are appended to their file at a page change; nodes are written at most every 15 minutes. FACTORY RESET erases this record too; CLEAR MAP CACHE does not.
- **How sending works:** the device appears on the network as a virtual node with your callsign. A message goes to the MQTT server; whether it reaches the radio side depends on a gateway node forwarding it. To send, the channel name (MESH SETTINGS > CHANNEL) and, on encrypted networks, the PSK key must match the network's.
- Only traffic forwarded to MQTT is visible; encrypted channels cannot be read without the matching PSK key.

## 9. HAM RADIO

HOME > HAM RADIO. Eight tiles: BAND PLAN, REPEATERS, PROPAGATION, DX & LOG (DX CLUSTER, POTA, LOGBOOK, PREFIX, KIWISDR), ON AIR (nets, contests, shortwave broadcasts), TOOLS, EMERGENCY (frequencies and earthquakes) and WEB RADIO (internet radio, version 5.69). The ON AIR tile is yellow while a contest or a net is running, the EMERGENCY tile for an hour after an earthquake alert. The station clock is the STATION tile on the HOME screen. The headings below describe the pages; where each one lives is in the [menu tree](#menu-tree-version-549).

<table><tr>
<td align="center"><img src="img/manual/ham-menu.png" width="240" alt="HAM RADIO menu"><br>HAM RADIO</td>
<td align="center"><img src="img/manual/dx-menu.png" width="240" alt="DX & LOG menu"><br>DX &amp; LOG</td>
</tr></table>

### CLOCK

Opened with HOME > STATION; BACK returns to HOME. At the bottom **WEATHER** (the [forecast](#weather-forecast-and-warnings-version-532)) is to the left of BACK and **GPS** to the right (version 5.49).

UTC and local time, callsign, Maidenhead locator, sunrise and sunset, and a world map with the day/night line. The yellow dot on the map is where the sun is directly overhead; the plus sign is your location.

The line under the map shows the weather (version 5.32; needs WiFi); tap it for the WEATHER page, BACK returns to the clock. The line turns yellow when a thunderstorm is forecast.

<table><tr>
<td align="center"><img src="img/manual/ham-clock.png" width="240" alt="Station clock"><br>STATION CLOCK</td>
</tr></table>

- **ISS and the tip of the hour** (version 5.46): the map shows where the ISS is and the ground track of its next orbit (if orbit data came from the SATELLITES pages); the symbol is yellow while the ISS is above your horizon. The strip below the sun line shows a short tip that changes every hour; in odd minutes it reminds you of a running or coming net or contest, if there is one (from the lists downloaded on the CONTESTS page).

### WEATHER: forecast and warnings (version 5.32)

Opened with the **WEATHER** button on the HOME > STATION page, or by tapping the weather line under the clock map (it was under PROPAGATION before version 5.49). The page shows the [Open-Meteo](https://open-meteo.com) forecast for your home location.

- **Top:** current temperature and conditions, feels-like temperature, humidity, sea-level pressure, wind (with direction) and gusts.
- **NEXT HOURS:** the next 24 hours in 3-hour steps: local time, icon, temperature and chance of rain (blue).
- **DAYS:** today and the next three days: conditions, strongest wind, lowest / highest temperature, chance of rain.
- Wind uses the speed unit in SETTINGS > UNITS (km/h with `km / m / km/h`, knots with the others).
- The forecast is refreshed every 30 minutes while this page, HOME or STATION CLOCK is open, or while the storm alert is on (every 90 minutes on a DATA SAVER network); after an error it tries again 10 minutes later and the last forecast stays on screen. The HOME screen's bottom line shows a short weather note too (e.g. `12 C overcast`).

**Storm alert:** when the forecast has a thunderstorm now or within the next hour (weather code 95, with hail 96 / 99) a yellow strip appears at the top of the page (`THUNDERSTORM IN ~36 MIN`, `STORM + HAIL` with hail), the weather line on the clock page turns yellow, and HOME's bottom line and the STATION page say `THUNDERSTORM FORECAST - do not touch the antenna or its cables`. (Until version 5.51.1 they said "disconnect antennas"; once a storm has started, unplugging an antenna or its cable is dangerous, because lightning can come in along the cable.)

- **STORM** button: **OFF** (default), **SOUND** (sound + wakes the screen, `STORM` in the corner of titled pages), **SILENT** (no sound, `STORM` in the corner). Volume and quiet hours follow SETTINGS > SOUND.
- While the alert is on, the forecast is fetched every 30 minutes even with the page closed. It sounds once per storm and is set again once the forecast no longer shows one. A forecast older than three hours gives no warning.
- This is a **forecast**, not a lightning measurement: it is based on the weather model's hourly data and may show a local storm late or not at all. Do not leave the decision to disconnect your antenna to it alone; disconnect before a storm arrives, and do not touch the antenna or its cables during one.

**Wind, rain and frost warning** (version 5.77): the **WARN** button is **OFF** (default), **SOUND** or **SILENT**. When on, this page and the bottom line of HOME say what the forecast has for the next 24 hours, with the hour it starts:

| Warning | Limit |
|---|---|
| WIND | gusts of 60 km/h or more |
| RAIN / SNOW | 10 mm in an hour or 30 mm in 24 hours (for snow the water equivalent) |
| FROST | the temperature falls to 0 °C (while it is above zero now) |

Each kind sounds once and not again within 12 hours. **It is not an official warning:** the limits are this project's own and are applied to the Open-Meteo forecast. For official warnings see the national weather service.

**Lightning seen** (version 5.81): with STORM on, the device also looks at the lightning pictures of the Meteosat-12 satellite (every 10 minutes in the background, 15 with the data saver; not in DMR mode). When a flash was seen within 50 km it sounds (SOUND), and WEATHER shows `LIGHTNING 27km NW, 16 min ago` at the top, HOME's bottom line and the clock page `LIGHTNING SEEN ...`. It sounds once per storm and is set again when no flash is left within 50 km (about 45 minutes after the last one). The pictures are 10 - 15 minutes old, so **this is not an early warning**; the 50 km are this project's own choice.

**MORE** (version 5.81): the button at the top right opens the details, BACK returns to the forecast.

| Row | Meaning |
|---|---|
| LIGHTNING (SATELLITE) | flash seen in the last 30 minutes: distance, direction, minutes ago (within 500 km) |
| DEW POINT, CLOUD COVER, VISIBILITY | dew point, cloud and visibility now |
| LOWEST VISIBILITY, SNOWFALL, STORM ENERGY | lowest visibility, total snow and highest storm energy (CAPE) of the next 24 hours |
| AIR QUALITY, PM2.5 / PM10, DESERT DUST | European air quality index (0 good, above 100 extremely poor), fine dust and desert dust |

Values to watch are orange (visibility below 1 km, snow of 1 cm or more, CAPE of 1000 J/kg or more, index above 60). They are fetched only while this page is open, every 30 minutes; the air quality is the Copernicus CAMS forecast through [Open-Meteo](https://open-meteo.com), not a measurement.

<table><tr>
<td align="center"><img src="img/manual/weather.png" width="240" alt="Weather"><br>WEATHER</td>
<td align="center"><img src="img/manual/weather-storm.png" width="240" alt="Storm alert"><br>Storm alert</td>
<td align="center"><img src="img/manual/weather-warn.png" width="240" alt="Warning from the forecast"><br>Weather warning</td>
</tr><tr>
<td align="center"><img src="img/manual/weather-more.png" width="240" alt="MORE"><br>WEATHER > MORE</td>
<td align="center"><img src="img/manual/radar-lightning.png" width="240" alt="LIGHTNING"><br>Lightning on the radar</td>
<td align="center"><img src="img/manual/ham-clock.png" width="240" alt="Station clock"><br>Weather line on STATION CLOCK</td>
</tr></table>

### BEACONS

HAM RADIO > PROPAGATION > BEACONS (since version 5.49).

The 18 NCDXF/IARU beacons, each with its distance and bearing from you. Every beacon transmits for 10 seconds in turn on five bands (14.100, 18.110, 21.150, 24.930, 28.200 MHz); those on the air right now are shown on yellow rows with their band. The schedule follows UTC; the device cannot know whether a beacon is actually transmitting.

<table><tr>
<td align="center"><img src="img/manual/ham-beacons.png" width="240" alt="Beacons"><br>BEACONS</td>
</tr></table>


### BAND PLAN

Plans for 15 bands:

- **2200 m – 10 m and 6 m:** the IARU Region 1 plan. Sources: IARU R1 HF Band Plan (2020) and IARU R1 VHF Handbook v10.03 (50 MHz). These are recommendations; BTK allocations and your licence class decide what you may use.
- **2 m and 70 cm:** the Turkish VHF (144–146 MHz) and UHF (430–440 MHz) plan, with channels. Source: [Türkiye Amatör Radyo Bandı Planı](https://github.com/firatsoygul/TurkiyeAmatorRadyoBandiPlani) by TA3UFS Fırat Soygül (v2024.02.28). The regulations in force are what is binding.

Use:

- < > at the top go to the previous or next band. Tapping the band name in the middle opens buttons for all 15 bands; tap one to go straight to it.
- HF segments show CW, narrow digital modes, SSB and beacons in different colours. The details list the known frequencies in that range: QRP centres, FT8, digital voice, SSTV, emergency centres (for example 3.760 and 7.110 MHz Region 1, 14.300 MHz global).
- Tapping the coloured bar or a row in the list opens that segment's details: usage, modes, maximum bandwidth, power limits.
- On 2 m and 70 cm, repeater segments list channels with listen and send frequencies; simplex segments list channels and calling frequencies.

<table><tr>
<td align="center"><img src="img/manual/ham-band-plan.png" width="240" alt="Band plan"><br>BAND PLAN</td>
<td align="center"><img src="img/manual/ham-band-segment.png" width="240" alt="Segment details"><br>Repeater output channels</td>
</tr><tr>
<td align="center"><img src="img/manual/ham-band-pick.png" width="240" alt="Band picker"><br>Band picker</td>
<td align="center"><img src="img/manual/ham-band-80m.png" width="240" alt="80 m"><br>80 m (IARU Region 1)</td>
</tr></table>

### REPEATERS

Repeater list, nearest to your location first. The default Turkey list is downloaded from [`Code/repeaters.csv`](../Code/repeaters.csv) in this repository (637 validated entries), stored on the device and refreshed automatically once a week. It can also come from the project's site ([SITE](#site-the-projects-site-version-574) > REPEATER LIST, version 5.74). You can also upload a custom or non-Turkey regional repeater CSV via the **CUSTOM REPEATER CSV** section in the web panel (up to 256 KB; **RESET DEFAULT** reverts to the default list).

<table><tr>
<td align="center"><img src="img/manual/rpt-list.png" width="240" alt="Repeater list"><br>List</td>
<td align="center"><img src="img/manual/rpt-detail.png" width="240" alt="Repeater details"><br>Details</td>
<td align="center"><img src="img/manual/rpt-own.png" width="240" alt="Manually added repeater"><br>Manually added repeater (blue)</td>
</tr></table>

| Button | Function |
|---|---|
| MAP | Map of Turkey |
| BAND | Filter: all / VHF / UHF |
| MODE | Filter: all / FM / digital (incl. D-STAR) / APRS / EchoLink / CROSS |
| UPDATE | Download the list now |
| ADD | Add your own repeater (`MY LIST`, up to 12 entries) |

- **Tapping a row** opens the details: listen and send frequencies (as set on a handheld), shift (up to 3 decimals), tone and tone direction, mode, DMR colour code / time slot / ID, repeater altitude (`alt`) when present, status, operator, distance and bearing.
- **ON MAP** (on the detail page) opens the APRS map centred on that repeater.
- **PATH** (on the detail page): the terrain profile, line of sight and link budget between you and the repeater. See below.
- **A distance marked `~`:** the list has no position for that repeater; the distance is to the provincial centre.
- **ADD (`MY LIST`):** asks for a name, the listen frequency and the tone. The send frequency is calculated from the standard shift (VHF −0.6 MHz, UHF −7.6 MHz). You can store up to **12** custom repeaters (shows "MY LIST FULL (12 / 12)" when full). A repeater you add is shown in blue and stays when the list is updated; DELETE on its detail page removes it.

**Map:** tapping the map zooms into that area and shows province names. In the zoomed view, tapping a province lists only its repeaters; tapping an edge scrolls the map, and ZOOM OUT returns to the whole country. While a province filter is active in the list, BACK first removes the filter.

<table><tr>
<td align="center"><img src="img/manual/rpt-map.png" width="240" alt="Repeater map"><br>Map</td>
<td align="center"><img src="img/manual/rpt-map-zoom.png" width="240" alt="Zoomed view"><br>Zoomed view</td>
</tr></table>

The repeater data is compiled from volunteer-maintained lists and has not been verified in the field; try it on the air before relying on it.

**PATH (line of sight):** the elevation of 100 points between the place in your location setting and the repeater is downloaded and drawn as a profile.

- The yellow line is the line of sight between the two antennas. The blue dashes are the lower edge of 60% of the first Fresnel zone. Earth curvature is added with standard refraction (k = 4/3).
- There are three results: **CLEAR LINE OF SIGHT**, **LINE OF SIGHT, FRESNEL ZONE CUT** (in sight, but the signal may be weaker) and **BLOCKED BY TERRAIN** (a red line marks the worst point).
- The readout also displays the repeater altitude (from the CSV `alt` column or DEM terrain elevation), **free-space path loss (FSPL, dB)** and **estimated RX level (dBm)** assuming a 5 W / 0 dBi link budget.
- **MY ANT** and **RPT ANT** change the antenna heights above ground: yours 1.5 / 2 / 5 / 10 / 20 m, the repeater's 5 / 10 / 15 / 30 / 50 m. The list has no mast heights, so the repeater value is an assumption. The choices are stored.
- Terrain data: Copernicus DEM GLO-90 (90 m) through the [Open-Meteo](https://open-meteo.com) elevation service (CC BY 4.0). Trees and buildings are not in the model; treat the result as a rough guide, even more so for repeaters whose position may be a town centre.
- The profile is downloaded once; looking at the same repeater from the same place again does not download it again.

<table><tr>
<td align="center"><img src="img/manual/rpt-path.png" width="240" alt="Clear line of sight"><br>Clear line of sight</td>
<td align="center"><img src="img/manual/rpt-path-blocked.png" width="240" alt="Blocked by terrain"><br>Blocked by terrain (simulation)</td>
</tr></table>

### PROPAGATION

The PROPAGATION tile first opens a page of tiles: **ALL VIEW** (a summary of everything), **HF INDICES** (solar and geomagnetic indicators, the HF band table; the **IONOSONDE** button is on this page), **BEACONS**, **OPENINGS**, **VHF DX**, **AURORA** and **MOON / EME** (version 5.49: seven tiles). [RF LINKS](#rf-links-who-hears-whom-directly-version-528) moved from here to APRS > MENU > NETWORK, and [WEATHER](#weather-forecast-and-warnings-version-532) to the HOME > STATION page. The small text under each tile shows the current state (for example `SFI 148  Kp 5.3`, `6 m OPEN`); the OPENINGS tile turns yellow when there is an opening near you.

<table><tr>
<td align="center"><img src="img/manual/prop-menu.png" width="240" alt="Propagation tiles"><br>PROPAGATION</td>
</tr></table>

**ALL VIEW** (version 5.25) sums up all propagation pages in six panels: the solar indicators (SFI, Kp, solar wind), the state of the eight HF bands for day or night as it is now, VHF DX (6 m / 2 m and the tropo index), openings, aurora and the Moon. Tapping a panel opens that page. While the page is open the data of the sub-pages refreshes at its usual intervals; it suits being left on as a station display (the PROP step of the auto cycle shows this page too). The last line of the first panel gives the X-ray class and the last flare (version 5.38); for a fresh M-class or stronger measurement it turns into a yellow or red warning.

<table><tr>
<td align="center"><img src="img/manual/prop-all.png" width="240" alt="Propagation overview"><br>ALL VIEW</td>
<td align="center"><img src="img/manual/moon.png" width="240" alt="Moon and EME"><br>MOON / EME</td>
<td align="center"><img src="img/manual/prop-info.png" width="240" alt="Index card"><br>Index card</td>
</tr></table>

**MOON / EME** (version 5.25): the Moon's phase and disc, the lit percentage, its age, days to full and new moon, its distance; its direction (AZ) and height (EL) from your location, the next rise and set (local time); the EME (moonbounce) path loss for 144 and 432 MHz. It is calculated on the device with no internet, from the time and your location only. Accuracy is about 0.3 degrees: it answers "is the Moon up, when does it rise", not where to aim a dish.

**Index cards** (version 5.25): on the INDICES page tap the SFI or Kp box, or the WIND / Bz / Bt text. The card says what that indicator is and what its five ranges mean; the row the current value falls in is yellow.

**INDICES:** Solar flux (10.7 cm), the planetary K index with a three-day chart, solar wind speed and the magnetic field (Bz, Bt). The data comes from NOAA SWPC and is refreshed every 30 minutes while the page is open. Directly below the Kp chart is an **80m–10m Day/Night HF Band Condition Matrix** (colour-coded `POOR` / `FAIR` / `GOOD` badges derived from SFI, Kp and Bz). The bottom buttons are UPDATE, OPENINGS, AURORA, BACK. The band matrix and comments are rules of thumb based on these indicators, not a forecast.

**X-ray flares** (version 5.34): the line under the band table shows the solar X-ray class measured by the GOES satellite and the latest flare (e.g. `X-RAY B4.6 04:49 UTC - last flare C9.7 19:53 UTC`). The class letters run A, B, C, M, X from weak to strong, each ten times the one before.

- **M5 and above** (R2 and above on the NOAA scale): the line turns red, reads `HF fade-out likely, sunlit side` and adds whether it is day or night where you are; the INDICES tile on the PROPAGATION page turns yellow. A flare weakens or cuts HF on the **daylit side** of the Earth for minutes, up to about an hour for a strong one; the night side is not affected.
- **M1–M4** (R1): yellow, a milder note.
- The warning is given only while the measurement is less than an hour old. The data is refreshed with the other indicators every 30 minutes, so short flares can be missed; tap UPDATE for the current state.
- When the data on the page is more than 90 minutes old the bottom line `downloaded ... min ago` turns yellow.

The **OPENINGS** tile shows VHF/UHF openings (version 5.10). The source is TA3HX's [APRS-Agent](https://aprsagent.com) service, which reports paths where an igate hears a station on 144.800 directly from unusually far away compared with its own history (tropo, sporadic E). Each row gives when it happened, the service's automated reading (e.g. tropo/medium), its distance and direction from you (e.g. 637 km SSE), the longest path (sending station > igate that heard it, distance) with the two countries (e.g. Turkey > Cyprus), and below it the nearest province and the Maidenhead square and how many more paths there are. A path reported again and again is shown once, with the number of earlier reports beside it. There are five openings per page; **PAGE** goes to the other pages (version 5.36; before that only the first three were visible). The device does not read the world feed: it reads your home square and, if you are near its edge, the neighbouring square, and merges them (keeping the newest 12 events); the status line says so, e.g. `grid KM KN only`. If you followed a sonde in the last 6 hours (RADAR MENU > GLIDERS), the note from its air profile is shown below the list as well: `sonde W4300001 16:45 UTC, 8km NE: DUCT 925m-1075m (dM 13)`, or that no duct was found (version 5.43).

**Opening details** (version 5.36): tapping a row opens all paths of that opening (at most four). Each path gives the country and the place of the sender and of the igate: the Maidenhead locator, the province if within 80 km, distance and direction from you (e.g. `FROM YM4SRC (Turkey): KM56iv near Antalya, 388 km SSW of you`). **PREV / NEXT** step through the openings, **BACK** returns to the list.

**Where the places come from** (version 5.37): the feed carries no station positions. The device asks APRS-IS separately for the call signs named in the openings (at most 20) and learns a station's place when that station sends its own position beacon. Until then the line says `waiting for its APRS beacon`; a fixed digipeater or igate beacons every 10 to 30 minutes, so the places fill in over time. Nothing is guessed.
- Places are learnt only while APRS-IS is connected. The connection is opened by itself while the OPENINGS pages are shown (if your callsign is set); to learn them in the background as well, turn on APRS SETTINGS > **STAY CONNECTED**. The bottom of the page shows the connection state and how many stations are being listened for.
- Such stations outside the map area are listened to only to learn their place: they do not appear on the APRS map, in the station list, in the NETWORK lists or RF LINKS, and they raise no alerts. (If a call sign on your friends list is heard this way, the friend alert still fires.)
- The places learnt (at most 32 stations) are stored on the device (version 5.38) and survive a restart. A place older than a day says how old it is (e.g. `3 d ago`).

 **ALERT** (OFF / 300 / 1000 / ANY): a sound when a new opening is reported within that distance (quiet hours apply; the same path does not ring again within 7 days). With the alert on the feed is read every 30 minutes, with it off only while the page is open. If there was a nearby opening in the last three hours, the PROPAGATION tile under HAM RADIO says "VHF OPENING NOW" in yellow. The feed is used with TA3HX's permission.

<table><tr>
<td align="center"><img src="img/manual/ham-propagation.png" width="240" alt="Propagation indices"><br>INDICES</td>
<td align="center"><img src="img/manual/ham-openings.png" width="240" alt="Openings"><br>OPENINGS</td>
<td align="center"><img src="img/manual/ham-opening-detail.png" width="240" alt="Opening details"><br>Opening details</td>
</tr></table>

The **AURORA** tile (version 5.17) shows the aurora situation. The data is NOAA SWPC's 1-minute Kp estimate, refreshed every 10 minutes while the page is open.

- **OVAL REACHES:** the equatorward edge of the auroral oval, as a geomagnetic latitude. It follows the NOAA G scale: about 60° at Kp 5, 50° at Kp 7, 40° at Kp 9.
- In the strip, green is the oval and yellow the VHF aurora zone (up to about 1100 km equatorward of the oval); the white triangle is your geomagnetic latitude. Turkey is at about 35–39° geomagnetic.
- The result: **NO AURORA AT YOUR LATITUDE**, **VHF AURORA POSSIBLE** (6 m and 2 m, beam poleward — north in the Northern Hemisphere, south in the Southern Hemisphere — CW or SSB; signals sound rough and hissy) or **AURORA MAY BE VISIBLE** (look north from a dark place, or south in the Southern Hemisphere).
- Below it, the Kp needed for VHF aurora and for a visible aurora where you are. In Turkey VHF aurora needs Kp 7–8 and seeing it needs Kp 9 or more, which happens only in very large storms.
- **ALERT** (OFF / VHF / SEEN): a sound when the level reaches that point (quiet hours apply, at most every three hours; however, an upgrade from `VHF` to `SEEN` alerts immediately even within the cooldown). With the alert on, Kp is read in the background every 15 minutes.
- A rough guide, not a forecast.

<table><tr>
<td align="center"><img src="img/manual/ham-aurora.png" width="240" alt="Aurora"><br>AURORA</td>
</tr></table>

The **VHF DX** tile (version 5.21) watches for unusual propagation on 6 m and 2 m (sporadic E, tropo) through three separate signs:

- **Band boxes (live signals):** from the FT8/FT4 and similar reports sent to [PSK Reporter](https://pskreporter.info), those transmitted from or heard in your locator square and its 8 neighbours. With no far report in the last 15 minutes (over 500 km on 6 m, 300 km on 2 m) a band is **QUIET**, with some it is **ACTIVE**, and with at least four reports from three different distant stations it is **OPEN**. Below is the longest path and its likely kind (`tropo?`, `Es?`); that is a guess from the distance alone. Meteor scatter (MSK144) and paths over 3000 km on 2 m (moonbounce) are not counted.
- **TROPO INDEX:** from the Open-Meteo weather forecast, how strongly the air above your location bends radio waves (the change of the refractive index with height). 0–2 **NORMAL**, 2–4 **SLIGHT LIFT**, 4–7 **ENHANCED**, 7 and above **DUCTING**. The bars show the next 72 hours in 3-hour steps; the white frame is now. This is not a forecast map: it covers your point only, and because the weather model is coarse in height it shows thin, sharp inversions weaker than they are. For a regional map see [Hepburn's tropo forecast](https://dxinfocentre.com/tropo.html) (its maps may not be republished, so they are not on the device).
- **APRS direct:** while APRS is connected, a station's packet that reaches a gate more than 200 km away without any digipeater is counted; it is a sign of tropo on 144.800. Balloons and aircraft are left out.
- **List:** the last six reports longer than 150 km into or out of your area: band, mode, sender and locator, receiver and locator, signal (dB), distance, likely kind, age.
- **ALERT ON:** plays a sound when a band becomes OPEN (at most every 30 minutes per band, quiet hours apply). While on, the device stays connected to PSK Reporter on other pages too; on a DATA SAVER network it connects only while the page is open. **UPDATE** refreshes the tropo forecast (by itself every 3 hours).
- The **ES CLOUDS** button opens the page of sporadic E clouds. A single-hop signal is reflected halfway along its path; reports of the last 30 minutes whose midpoints lie within 150 km of each other count as one cloud (450–2300 km on 6 m, 900–2300 km on 2 m).
  - **foEs:** how strong the cloud must at least be for that reflection. **MUF:** the frequency the same cloud carries on a 2200 km hop. **FROM YOU:** the highest frequency you can reflect from that cloud, and how far away the signal lands. The trailing `+` means "at least": the values come from the shortest hop heard, the real ones may be higher; they are not measurements.
  - **Trend:** `NEW` appeared in the last 10 minutes, `RISING` getting stronger, `STEADY` unchanged, `FADING` getting weaker. `1 REPORT` is a single report and not certain to be a cloud (an empty circle on the map).
  - **2 m:** with a short 6 m hop of 450–500 km the cloud may carry 2 m as well (IC8TEM's rule); if a 2 m signal was heard through the cloud the page says so. In both cases the cloud is red; orange means a MUF of 70 MHz or more, yellow less.
  - Only signals of your own area are used; clouds elsewhere are not shown.
- If nobody near you monitors 6 m / 2 m digital modes the boxes stay empty; that does not prove the band is closed. Needs WiFi and the clock.

<table><tr>
<td align="center"><img src="img/manual/ham-vhfdx.png" width="240" alt="VHF DX"><br>VHF DX: 6 m open</td>
<td align="center"><img src="img/manual/ham-vhfdx-duct.png" width="240" alt="Tropo"><br>High tropo index</td>
<td align="center"><img src="img/manual/ham-es-clouds.png" width="240" alt="Es clouds"><br>ES CLOUDS: two clouds</td>
</tr></table>

**IONOSONDE** (version 5.34; a button on the HF INDICES page since 5.49) shows, from the values measured by ionosondes near you, the best band for short range (NVIS) and a rough state of the HF bands.

> **Data source:** the measurements belong to GIRO (Lowell Global Ionospheric Radio Observatory) and are offered under CC BY-NC-SA 4.0 for educational and non-commercial use; prop.kc2g.com publishes them in one file. HamDeck is a non-commercial, educational project; the source is named at the bottom of the page. If you use the device commercially, turn this page off: built with `KC2G_API_ALLOWED` set to 0 in the source, the device never connects to that service.

- **foF2:** the critical frequency of the F2 layer; the highest frequency that comes back when sent straight up. **MUF:** the highest usable frequency for a 3000 km path.
- The values are the distance-weighted mean of the ionosondes within 1500 km; measurements older than 3 hours or with an unreliable automatic reading are not used. If nothing fresh is within 1500 km the nearest fresh station is shown and the line turns yellow ("rough guide only").
- **NVIS:** the highest band below 85 % of foF2 and above the LUF estimate (e.g. `NVIS: 60 m (ALSO 80 m)`). NVIS means keeping the antenna low and sending the signal straight up to reach stations within 0–400 km, even with mountains in between.
- **Band boxes** (160 m–10 m): `NVIS` open for short range; `DX` long paths only (between foF2 and the MUF: nearby stations are in the skip zone); `--` above the MUF, closed; `abs` below the LUF estimate (daytime absorption); those with a question mark are marginal.
- **LUF est.** is a rough **estimate** from the sun's height, SFI and Kp, not a measurement. SFI and Kp are the values fetched when the INDICES page was last open.
- The list at the bottom gives the six nearest fresh ionosondes with distance, bearing, foF2, MUF, layer height (hmF2) and the age of the measurement. Data is fetched only while this page is open, every 30 minutes; UPDATE at most once a minute.

<table><tr>
<td align="center"><img src="img/manual/iono.png" width="240" alt="Ionosonde and NVIS"><br>IONOSONDE</td>
<td align="center"><img src="img/manual/prop-xray.png" width="240" alt="X-ray warning"><br>INDICES: X-ray warning</td>
</tr></table>

### TOOLS

Offline calculators and reference cards. Seven tiles: GRID, ANTENNA/RF, REFERENCE (phonetic alphabet, Q codes, RST: turn pages with `<` and `>`), MORSE, DTMF, SSTV and KEYER (version 5.50). PREFIX is under HAM RADIO > DX & LOG.

<table><tr>
<td align="center"><img src="img/manual/ham-tools.png" width="240" alt="Tools"><br>TOOLS</td>
<td align="center"><img src="img/manual/ham-grid.png" width="240" alt="Grid and bearing"><br>GRID & BEARING</td>
<td align="center"><img src="img/manual/ham-calc.png" width="240" alt="Calculator"><br>ANTENNA & RF CALCULATOR</td>
</tr></table>

- **GRID & BEARING:** shows your own locator. Enter a 4 or 6 character locator (e.g. JO62, KM68ab) in the TARGET LOCATOR row to get the short-path and long-path distance and bearing to the centre of that square, and the bearing from there back to you. Bearings are true, not magnetic.
- **ANTENNA & RF CALCULATOR:** three inputs. FREQUENCY gives the wavelength and the lengths of a half-wave dipole, quarter-wave and 5/8-wave verticals (shortened by 5 % for end effect; cut long and trim for best SWR). POWER gives dBm and dBW. SWR gives return loss, the percentage of power reflected and the mismatch loss.
- **PHONETIC ALPHABET, Q CODES, RST REPORT:** the ITU/NATO spelling alphabet, the common Q codes and the RST table. `<` and `>` move between the cards.
- **MORSE:** trainer, encoder and decoder on one page; the sounds need a speaker. SPEED (10 - 25 WPM), **FARNSWORTH** (effective speed that widens character/word gaps while keeping crisp character speed) and TONE (500 - 800 Hz) apply to everything that is played. The volume is the one under HOME > SETTINGS > SOUND; with MUTED nothing plays.
  - **Trainer:** choose PRACTICE (letters, digits, both, callsigns, words and Q codes, or **KOCH METHOD**). In KOCH METHOD, **KOCH LEVEL (`L1..L40`)** sets how many Koch characters are included. **NEW** plays a new random text and shows question marks; write down what you hear, then tap **SHOW** to see the text with its dots and dashes. **REPEAT** plays the same text again.
  - **ENCODER: PLAY A TEXT:** type up to 60 characters (letters, digits and / ? . , =); the text is played as Morse code and shown with its dots and dashes. REPEAT plays it again.
  - **DECODER: MICROPHONE:** listens with the microphone on the board and writes what it hears. Hold the board near the radio's speaker. It follows tones across 9 Goertzel bins spanning **450 – 1650 Hz** at 8 to 40 WPM and learns mark and gap timings separately, so the first letters may be wrong. A live **pitch/tuning bar** and **peak SNR (dB)** meter help tune the radio into the sweet spot; the number on the right is the estimated speed. **GAIN** steps the microphone gain (18 / 24 / 30 / 36 dB): raise it if the bar hardly moves, lower it if it stays yellow in a quiet room. **TEST** plays CQ TEST through the speaker so you can check the whole chain. **CLEAR** empties the text. `*` marks a character that was not recognised. Hand-sent Morse with uneven timing, speech and noise on the same frequency reduce the accuracy.
- **DTMF (version 5.11):** a 16-key DTMF pad (0-9, * #, A-D). Tapping a key plays its two tones on the speaker for 150 ms and writes it on the SENT line (the microphone is briefly muted during playback to prevent self-loopback); hold the board to the radio's microphone to send repeater or EchoLink commands. While listening, keys heard by the microphone are written on the HEARD line (tones of at least 50 ms). The bar is the row tone level. **GAIN** is the microphone gain (shared with the Morse decoder), **CLEAR** empties both lines.

<table><tr>
<td align="center"><img src="img/manual/ham-dtmf.png" width="240" alt="DTMF"><br>DTMF</td>
<td align="center"><img src="img/manual/ham-tools.png" width="240" alt="Tools"><br>TOOLS</td>
</tr></table>

**SSTV (version 5.18, sending and gallery 5.19, 10 modes + manual RX 5.20.0):** four tabs: RECEIVE, GALLERY, SEND, EVENTS.

*RECEIVE* — decodes slow-scan TV pictures from the board's microphone. Hold the radio's speaker close to the board's microphone.

- The mode is taken automatically (`AUTO`) from the VIS code at the start of the picture: Martin M1/M2, Scottie S1/S2/DX, Robot 36/72, PD 90/120/180. Pictures from the ISS are usually PD 120, PD 180 or Robot 36.
- **MODE** and **FORCE START (left strip):** if the VIS code is buried in noise or QSB, pick the mode manually and tap **FORCE START** to begin decoding immediately.
- The picture is drawn line by line as it arrives. Each line's sync pulse is tracked and intra-line timing is scaled to remove slant automatically; if needed, use **SL+ / SL-** on the right strip for manual ±0.2% slant trim (tap the readout to reset).
- **AUTO SLANT** (on by default; tap to switch off, the setting is stored): when the picture is complete or the signal is lost, one smooth timing curve is fitted to the sync pulses of all lines and the picture is redrawn from it; the corrected picture goes to the gallery. This removes slant (clock difference between the two stations), the slight bend caused by the changing distance of a satellite, and rows that jitter in noise. The button shows the measured difference in ppm. **NO FIX**: the sync was too weak or the sound was interrupted; the picture stays as received. With AUTO SLANT on, SL+ / SL- only affect the live drawing. Switched on in the middle of a picture, it starts with the next one.
- AUTO SLANT does not change colours. On FM (such as the ISS) Doppler does not shift the audio tone; on SSB it does, so correct that with the radio's frequency.
- The gauge at the bottom is the current audio frequency (1100–2300 Hz; 1200 sync, 1500 black, 2300 white).
- A finished picture (or one cut short when the signal stops) is added to the gallery as received.
- **GAIN** is the microphone gain (shared with Morse and DTMF), **RESTART** drops a picture in progress and waits for a new one.
- The receiver listens only while the RECEIVE tab is open.

*GALLERY* — received (green frame) and to-send (yellow frame) pictures, newest first, 12 per page. Up to 12 received and 12 to-send (24 total) pictures are stored in FFat; when full, the oldest of that kind goes. Tap one to see it large with its mode, time and how often it was sent. **SEND** takes it to the SEND tab, **DELETE** (two taps) erases it.

*SEND* — plays the chosen picture as SSTV on the board's audio output; the radio goes on air with VOX (or you hold PTT; the board cannot press PTT).

- **MODE:** all 10 modes are supported — Robot 36, **Robot 72**, Martin M1, Martin M2, Scottie S1, Scottie S2, **Scottie DX**, **PD 90**, PD 120, PD 180. Its length is shown below.
- **SPEAKER / CABLE:** SPEAKER is for holding the board's speaker to the radio's microphone. CABLE is for a cable from the board's audio output to the radio's microphone input: the output is very low and background alerts are locked out during countdown and TX. **Safety note:** because the board drives a Class-D BTL speaker amplifier, do not connect it directly to a transceiver mic input — use an audio isolation transformer and attenuator.
- **LEVEL 1–5:** output level. Find the lowest level that opens VOX without over-deviating.
- **ID ON / OFF:** your callsign and locator are written at the bottom of the picture. Keep it on for identification.
- **CW ID ON / OFF:** when on, sends your callsign in Morse code (~18 WPM, 800 Hz) right after the picture finishes.
- **PICTURE:** switches between CQ CARD (callsign, locator, date), TEST BARS and the picture chosen in the gallery.
- **START:** a 3-second countdown (for the radio's VOX and for you), then short tones that open VOX, the VIS code, the picture and optionally the CW ID. The top line shows the time left. **STOP** ends it. Leaving the SSTV pages also stops sending.
- A gallery picture that was sent is marked "sent N".

*EVENTS* (version 5.80) — SSTV transmissions announced from satellites and the ISS.

- A row gives the name, frequency, mode, the satellite's short name, the dates (UTC) and the source. A running event is yellow and on top; an event that is over leaves the list.
- `hours not known`: the dates are announced but the hours are not known. On those days the row says `THESE DAYS`, without a countdown.
- You hear it only while the satellite passes over you; see the SATELLITES mode for pass times. Plans can change.
- The list updates itself: every 6 hours the project's site merges the [BackToSSTV](https://backtosstv.org) list (CC BY 4.0) with the file `Code/sstv_etkinlik.csv` in the repository. If the site does not answer, the device reads the file in the repository. It is downloaded only while this tab is open, every 12 hours; UPDATE works at most once an hour.

*Web panel* — with HOME > SETTINGS > WIFI > WEB open, the browser has an **SSTV PICTURES** section:

- Received and to-send pictures are listed with thumbnails. **BMP** downloads, **DEL** deletes.
- **UPLOAD PICTURE:** choose a picture on the phone or computer. The browser crops and scales it to 320×256 and uploads it; it appears in the gallery as to-send.
- **SEND** (or SEND CQ CARD / SEND TEST BARS) leaves a send request and sets the chosen mode. Nothing is sent by itself: on the device, HAM TOOLS > SSTV > SEND shows "REQUEST FROM THE WEB PANEL" above the picture and **START** begins. This keeps a remote click from putting a VOX radio on air.
- **LAST SSTV PICTURE** in the LOGBOOK section downloads the newest received picture.

<table><tr>
<td align="center"><img src="img/manual/ham-sstv.png" width="240" alt="SSTV"><br>RECEIVE (simulation: Martin M1)</td>
<td align="center"><img src="img/manual/ham-sstv-gallery.png" width="240" alt="Gallery"><br>GALLERY</td>
<td align="center"><img src="img/manual/ham-sstv-send.png" width="240" alt="Sending"><br>SEND</td>
</tr><tr>
<td align="center"><img src="img/manual/ham-sstv-events.png" width="240" alt="SSTV events"><br>EVENTS</td>
</tr></table>

<table><tr>
<td align="center"><img src="img/manual/ham-morse.png" width="240" alt="Morse"><br>MORSE</td>
<td align="center"><img src="img/manual/ham-cw-decoder.png" width="240" alt="Morse decoder"><br>MORSE DECODER</td>
</tr></table>

<table><tr>
<td align="center"><img src="img/manual/ham-phonetic.png" width="240" alt="Phonetic alphabet"><br>PHONETIC ALPHABET</td>
<td align="center"><img src="img/manual/ham-qcodes.png" width="240" alt="Q codes"><br>Q CODES</td>
<td align="center"><img src="img/manual/ham-rst.png" width="240" alt="RST"><br>RST REPORT</td>
</tr></table>

#### KEYER (memory keyer, version 5.50)

HAM RADIO > TOOLS > **KEYER**. Sends the calls you repeat (POTA, contests, CQ) with one tap: five **CW** texts and five **voice** recordings. The idea comes from TA3OPS's ESP32-S3 memory keyer.

> **The output of this page is the speaker / audio output** (to send through the radio on the helper board use HOME > RADIO > KEYER); the radio sends on VOX. The device does not key the radio and does not press PTT: CW goes out as an audio tone (in SSB or FM), not through the radio's CW mode. The KEY and PTT lines and the paddle input will come with the helper board (ESP32-C6).

- **CW tab:** a tap on a memory (M1 - M5) plays its text as Morse. While sending, a tap on any memory stops it. **WPM -** / **WPM +** set the speed from 5 to 40; the tone is the one of the MORSE page.
- **EDIT** changes the text on the keyboard (60 characters at most): letters, digits, `/ ? . , =` and prosigns in square brackets (`[AR]`, `[SK]`, `[KN]`, `[BK]`; sent without a gap between the letters). An empty text brings the default back.
- Memories you have not written are defaults built from your call sign (such as `CQ CQ CQ DE TA1ABC TA1ABC K`); they follow a changed call sign.
- **VOICE tab:** a tap on a recording plays it. Recordings are uploaded from the web panel (below); **DEL** deletes on the second tap.
- One sending lasts at most 2 minutes in CW and 30 seconds in voice. Leaving the page stops it. Nothing is sent while the sound is off (SETTINGS > SOUND).
- **Web panel > KEYER MEMORIES:** the CW texts and the speed can be written there too. For voice choose a file recorded on your phone (any format the browser can play); the browser converts it to 16 kHz, mono, 8 bit, sets the level by its peak and cuts it at 12 seconds. Recordings stay in the device's storage; they are not part of the backup file.
- The right to transmit and the frequency are your responsibility; a radio with VOX on sends every sound of the device.

<table><tr>
<td align="center"><img src="img/manual/keyer-cw.png" width="240" alt="Keyer, CW memories"><br>CW memories</td>
<td align="center"><img src="img/manual/keyer-voice.png" width="240" alt="Keyer, voice memories"><br>Voice memories</td>
</tr></table>

### LOGBOOK

A small logbook for your contacts (QSOs): up to 500, stored atomically (`.tmp` + `rename`) in FFat (`/qso.dat`).

<table><tr>
<td align="center"><img src="img/manual/log-list.png" width="240" alt="Logbook"><br>LOGBOOK</td>
<td align="center"><img src="img/manual/log-contact.png" width="240" alt="A contact"><br>CONTACT</td>
</tr></table>

1. After a contact tap **NEW** and type the other station's callsign.
2. The contact is saved at once with the current time (UTC). Frequency and mode are taken from the previous contact, reports start as 59 (599 for CW and RTTY).
3. On the CONTACT page correct what differs: **TIME** (UTC date/time, editable in `YYYYMMDD HHMM` format), FREQUENCY, MODE (each tap steps through FM, SSB, CW, AM, DMR, C4FM, DSTAR, FT8, FT4, RTTY), REPORT SENT, REPORT RECEIVED, NOTE. Every edit (including MODE) is saved atomically right away.

- **FIND / CLR:** **FIND** on the top bar filters contacts by callsign substring; **CLR** clears the search.
- **DUPE:** if the same callsign was already worked on the same band and mode, it is highlighted in yellow in the list and flagged with a **DUPE** badge on the CONTACT page.
- **STATS / LIST:** shows total QSOs, unique callsigns, unique countries/prefixes, plus band and mode breakdown bars.
- The CONTACT page shows the country of the callsign under the rows (from the PREFIX LOOKUP table).
- The list shows the newest contact first; **<** and **>** turn the pages, tapping a row opens the contact.
- **DELETE** asks for a second tap within 4 seconds.
- If the device had no clock yet (no internet/GPS since power-on) the contact is stored without a time; you can enter the UTC date/time later on the CONTACT page via **TIME**.
- **Getting the log out (ADIF 3.1.4):** HOME > SETTINGS > WIFI > WEB, then **DOWNLOAD ADIF** in the browser. The file can be imported into ADIF 3.1.4 logging programs and services (LoTW, QRZ, Club Log, etc.). It contains callsign, date, time, band (incl. `2190m`, `630m`, `33cm`, `9cm`), frequency, mode (with `D-STAR` submode), reports, the note as comment, `SIG` and `SIG_INFO` tags for POTA/SOTA contacts, your full `STATION_CALLSIGN`, and your position at the time of the contact (`MY_GRIDSQUARE`, `MY_LAT`, `MY_LON`). The position comes from the GPS when it has a fix, otherwise from the location setting; the contact page shows it at the bottom, e.g. "from KN70vp (GPS)". Contacts logged before 5.16 did not store a position, so only today's locator is written for them.
- When the logbook is full (500) new contacts are refused; download the ADIF file and use CLEAR LOGBOOK on the web page.
- ADIF files cannot be imported into the device, and the logbook is not part of the settings backup.

### EMERGENCY

HOME > HAM RADIO > EMERGENCY. Emergency and disaster radio frequency reference in two tabs; the third tab, **QUAKES**, opens the earthquake page (version 5.49):

<table><tr>
<td align="center"><img src="img/manual/ham-emergency.png" width="240" alt="Emergency frequencies"><br>EMERGENCY</td>
</tr></table>

- **TR HEALTH (Turkish Ministry of Health):**
  - Wide area coverage system, link: 435.125 / 440.125 and 435.150 / 440.150 MHz.
  - Disaster, VHF for all agencies: TX 147.875, RX 147.375, simplex 147.875 MHz.
  - Emergency health system, VHF: five channels between 168.000 and 168.850 MHz with standard decimal CTCSS tones (`103.5, 107.2, 110.9, 100.0, 94.8 Hz`).
  - Source: Republic of Turkey Ministry of Health. TX and RX are as seen by the agency radio. These are not amateur frequencies; use them for listening reference only.
- **IARU / INTL:** IARU Region 1 HF Centres of Activity (`3760 / 7110 / 14300 / 18160 / 21360 kHz`), amateur VHF/UHF calling frequencies (`145.500 / 433.500 MHz`), Marine Ch 16 (`156.800 MHz`) and Aviation Distress (`121.500 MHz`).
- Check current regulations and official sources for changes before relying on them.

### QUAKES (earthquakes)

The **QUAKES** tab on the HAM RADIO > EMERGENCY page opens the recent earthquakes (version 5.47; a button in the HAM RADIO menu until 5.49): M3.0 and above of the last 24 hours, newest on top.

- A row gives the magnitude and the place; below it the time (UTC), distance and direction from you, and the depth. M4 and above are yellow, M5 and above red.
- **When the list is not current** (version 5.51.1): for a list older than 30 minutes the bottom line says `NOT CURRENT: last updated ... ago` in yellow; an empty old list says `the list is out of date`, not "no earthquake". Press UPDATE.
- **ALERT ON** (default): the device refreshes the list in the background every 5 minutes. For an earthquake of the last 30 minutes that is M4.0 or above, or M3.0 or above and within 100 km of you, it sounds, wakes the screen and (from HOME or the clock) opens this page. For an hour the bottom line of HOME says so. **ALERT OFF** also stops the background requests.
- **EMERGENCY** goes to the [emergency frequencies](#emergency) page with one tap. **UPDATE** refreshes the list (at most once a minute).
- **This is not an early warning:** the data arrives minutes after the earthquake. Source: [AFAD](https://deprem.afad.gov.tr) or the [Kandilli Observatory of Bogazici University](http://www.koeri.boun.edu.tr/scripts/lst0.asp).
- **AFAD / KANDILLI** (top right, version 5.77): the source of the list; a tap changes to the other one, AFAD is the default. Time, place and magnitude can differ a little between the two. An entry that Kandilli has just revised does not alert twice.

<img src="img/manual/ham-quakes.png" width="240" alt="Recent earthquakes">

### ON AIR: CONTESTS, NETS, SWL

HAM RADIO > **ON AIR** is one page with three tabs (version 5.49): **NETS**, **CONTESTS** and **SWL**. It opens on the tab you looked at last, NETS the first time. The CONTESTS tab is the contest calendar (version 5.44): the running and coming contests of about a week.

- Running contests are yellow and on top, with the time left on the right (`NOW, 3h 20m left`). Coming contests follow by start time (`in 1d 5h`).
- Each row gives the start and the end; **times are UTC**. For a contest with several sessions the next session and the number of sessions are shown.
- **PAGE** turns the page. **UPDATE** refreshes the list (at most once an hour).
- With a list loaded, the ON AIR tile in the HAM RADIO menu is yellow while a contest or a net is running.
- Source: [WA7BNM Contest Calendar](https://www.contestcalendar.com). The list is downloaded only while this page is open and the list is older than 12 hours; it is lost when the device restarts. See the source's site for rules and details.

- **NETS** (version 5.45): the weekly nets in Turkey. Nets are ordered by their next session; a running net is yellow. A row gives the day, the time (**Turkey time**), the length, the frequency or repeater, the tone and the callsign.
  - The list is the file `Code/cevrimler.csv` in the project's repository, compiled from [ta73.com.tr](https://ta73.com.tr/telsiz-cevrimleri). If a net is wrong or missing, correct the file on GitHub or report it.
  - Times and repeaters change; check the organiser's announcement before you call.
- **SWL** (version 5.48): the daily schedule of Turkish-language broadcasts on shortwave. Those on the air now are yellow (`ON AIR`); a row gives the frequency, the times (UTC and Turkey time), the metre band and the target area. The list is `Code/yayinlar.csv` in the repository; its first content is TRT's [Voice of Türkiye table](https://radyo.trt.net.tr/frekanslar). Schedules change at the end of March and October; once a season is over its rows are marked "old season".

<img src="img/manual/ham-swl.png" width="240" alt="Turkish broadcasts on shortwave">

<table><tr>
<td align="center"><img src="img/manual/ham-contests.png" width="240" alt="Contest calendar"><br>CONTESTS</td>
<td align="center"><img src="img/manual/ham-nets.png" width="240" alt="Nets in Turkey"><br>NETS</td>
</tr></table>

### PREFIX LOOKUP

HAM RADIO > DX & LOG > **PREFIX** (in the TOOLS menu until version 5.49).

- **PREFIX LOOKUP:** type a callsign or just a prefix to see which country it belongs to and the prefix block (e.g. TA1ABC: Turkey, block TA - TC). An SSID and endings such as /P, /MM, /LH, /POTA, /SOTA or /YL are ignored; DL/TA1ABC is read as DL. The table is built from the ITU call sign series plus some regions amateurs count separately (Scotland, Canary Islands, Hawaii, Asiatic Russia and others). It is a guide: special event calls and DXCC exceptions are not covered.

<table><tr>
<td align="center"><img src="img/manual/ham-prefix.png" width="240" alt="Prefix lookup"><br>PREFIX LOOKUP</td>
</tr></table>

### DX CLUSTER

HOME > HAM RADIO > DX & LOG > DX CLUSTER. Live spots from a DX cluster: who, on which frequency (up to 10.5 GHz, incl. 23 cm / 13 cm / QO-100), heard by whom. Newest on top.

- Your callsign must be set in SETTINGS; the cluster login uses it. The page only reads; it never sends spots.
- The default cluster is `dxmaps.com:7300`, readable without registration. **HOST** sets another cluster (`host:port`); empty returns to the default.
- **RBN:** Reverse Beacon Network skimmer spots (heard automatically by CW, RTTY and FT8 decoders); the button is filled while it is on. The cluster sends them after `set/skimmer`; the device does not connect to the RBN servers directly. RBN rows are dimmer and marked "RBN". A station heard again within 1 kHz updates its row instead of adding a new one.
- **WATCH:** edits the alert list stored on the device; entries are separated by commas (e.g. `TA,3Y0,W1AW,?IOTA`). Empty turns it off.
  - **Callsign or prefix** (`TA`, `3Y0`, `W1AW`): matching stations are highlighted in gold on both DX CLUSTER and POTA / SOTA, get a **WATCH** badge on the details page and play a short chime.
  - **Comment word** (starts with `?`: `?IOTA`, `?SES`, `?SPECIAL_EVENT`): the same highlight and chime when the word is in the spot comment. Upper and lower case are the same; whole words only (`?SES` does not match "SESSION"). An underscore stands for a space. DX CLUSTER only.
  - The same station on the same frequency does not chime again within 10 minutes. Spots from the history (`sh/dx`) never chime.
- **NEW:** spots that are new according to the device's own LOGBOOK.
  - A country that is not in the logbook at all: the row turns **magenta** with `NEW` before the country name. A country that is in the logbook but not on that band: the row turns **light blue** with `NEW BAND`. The marks show without pressing the button; the **NEW** button reduces the list to these spots (it works together with BANDS and MODES).
  - With an empty logbook nothing is marked. The count is rebuilt by itself when a contact is added, deleted or corrected.
  - The country comes from the prefix table on the device (the same table as HAM RADIO > DX & LOG > PREFIX, the same count as "countries" in LOGBOOK > STATS). It is not the full DXCC list: regions without a row of their own count with their parent country, and special callsigns can be wrong. Confirmations (QSL, LoTW) are not known. Nothing is asked over the internet and no account is needed.
- **BANDS:** band filter (2200 m … 6 m, 2 m, 70 cm). **MODES:** CW / PHONE / DIGI. The mode comes from a word in the comment (FT8, CW, SSB, FM, DMR…), otherwise from the band plan segment.
- The colour at the left of a row is the frequency's band plan segment (same colours as BAND PLAN). Frequencies in kHz, times in UTC.
- **Tapping a row:** details. Country (from the prefix table), frequency, band and mode, band plan segment, comment, the spotter and their country, how many times it was heard. At the bottom the state against your logbook: `NEW COUNTRY`, `NEW BAND`, or that the country / the station is already in it. **LOG QSO** logs a snapshot of the selected spot into the logbook (unaffected by new incoming spots). Below 30 MHz **LISTEN** opens the frequency on a [KiwiSDR receiver](#kiwisdr) (version 5.67).
- The connection is open only while these pages are shown. If it drops or fails, it is retried after 30 seconds.

<table><tr>
<td align="center"><img src="img/manual/dxc-list.png" width="240" alt="DX CLUSTER"><br>Spot list: WATCH (yellow), NEW (magenta), NEW BAND (blue)</td>
<td align="center"><img src="img/manual/dxc-spot.png" width="240" alt="Spot details"><br>Details: new country</td>
<td align="center"><img src="img/manual/dxc-new-only.png" width="240" alt="NEW filter"><br>NEW filter on</td>
</tr></table>

### KIWISDR

HOME > HAM RADIO > DX & LOG > **KIWISDR** (version 5.67). Listen to shortwave (10 kHz - 30 MHz) through KiwiSDR receivers that volunteers around the world have opened to the internet. No antenna or radio is needed; WiFi is.

1. The list is downloaded the first time and then kept on the device (renewed on opening the page if older than 24 hours). The nearest receiver is on top. A row gives the name, distance, frequency range and number of listeners; a full receiver is **yellow**. Distances are from your position in SETTINGS > LOCATION.
2. Touch a receiver: it connects and the sound starts within a few seconds.
3. **AM / LSB / USB / CW** set the mode, **-** and **+** the frequency, **STEP** the step. The band buttons go to a usual voice or CW frequency on the band. Touch the frequency to type one: `7100` (kHz) or `7.1` (MHz).
4. **STOP** closes the connection, **PLAY** opens it again. **VOLUME** changes the volume.

- **From DX CLUSTER:** touch **LISTEN** on the details page of a spot below 30 MHz, then choose a receiver; the frequency and mode of the spot are already set. The page of a POTA spot has the same button (version 5.70).
- **Which receiver?** (version 5.70) Opened from a spot, the list is not sorted by the distance to you but by which receivers are likely to hear that station. For a DX spot receivers near the spotter come first (they heard it); for POTA those at a distance that can be heard on that band at that time of day. Distances are from that station; the noise score (SNR) of the receiver and whether it is full count too. **It is a rough estimate:** it uses the middle of countries and does not know today's propagation. If you hear nothing, try the next one.
- **Your own receiver** (version 5.70): touch **ADD** on the list and type the address: `name:port`, 8073 if no port is given (e.g. `kiwi.example.org:8073` or `192.168.1.77` at home). Four at most; they stay on top of the list and are in the backup. **DEL** deletes at the second touch.
- **The connection stays open only while needed.** Most receivers have room for 4 or 8 listeners. It closes when you leave the page or after 30 minutes without a touch; if the receiver has a time limit of its own, the page shows it. A lost connection is not reopened by itself.
- The list holds only receivers with a direct address that leave room for apps. `*.proxy.kiwisdr.com` receivers are not shown: the owner of KiwiSDR blocks the address of apps without permission for 24 hours.
- "the receiver is full": no room, choose another. "the receiver does not accept apps now": its owner does not allow apps. "needs a password": the receiver is not public.
- The owner of the receiver you connect to sees your IP address and the name "HamDeck"; your callsign and position are not sent.
- It does not run together with DMR, radio listening (LISTEN) or the MORSE / DTMF / SSTV decoders; key clicks are silent while it plays.
- **SNR** on a row is the signal-to-noise score of the receiver on shortwave; a higher one hears better.
- **Reading Morse** (version 5.71): in CW, tap **CW TEXT** (the CW button again). The decoded text takes the place of the band buttons, with the speed (WPM) below it; **CW BANDS** brings the band buttons back. Set STEP to 10 Hz and tune to where the tone is clearest. The first letters may be wrong; weak, fading or overlapping stations and uneven hand keying may not be readable. An unknown letter is shown as `*`.
- UPDATE downloads the list again at most once an hour (10 minutes after an error).

<table><tr>
<td align="center"><img src="img/manual/kiwi-list.png" width="240" alt="KIWISDR receiver list"><br>Receiver list (sample names)</td>
<td align="center"><img src="img/manual/kiwi-listen.png" width="240" alt="KIWISDR listening"><br>Listening</td>
<td align="center"><img src="img/manual/kiwi-cw.png" width="240" alt="KIWISDR reading Morse"><br>Reading Morse</td>
</tr></table>

## 9a. WEB RADIO: internet radio

HOME > HAM RADIO > **WEB RADIO** (version 5.69). Plays radio stations that broadcast over the internet; WiFi is needed.

1. The page opens with your favourites; if there are none, the stations of Turkey are downloaded (by votes, 100 at most). Switch between the **FAVORITES** and **STATIONS** tabs; **<** and **>** turn the page.
2. For other stations use **SEARCH**: tap the name to type it, choose a country and a genre, then **SEARCH**.
3. Tap a station: it plays within a few seconds. The page shows its name, the current track (if the station sends it) and how full the buffer is.
4. **FAVORITE** adds the station to the favourites, a second tap removes it (24 at most). **<** and **>** go to the previous and next station of the list. **STOP** stops, **PLAY** starts again, **VOLUME** changes the volume.

- **It plays in the background:** it goes on when you open another page or the screen sleeps. The WEB RADIO tile in the HAM RADIO menu turns yellow; tap it for the player and stop it there.
- When an alert sounds the radio pauses for that moment. Key clicks are silent while it plays.
- **It stops by itself for:** DMR listening, the RADIO pages, KIWISDR, SSTV, the MORSE / DTMF decoders, KEYER and APRS RF. They use the same speaker or microphone. It does not start again by itself afterwards.
- If the stream breaks it connects again five times at growing intervals. A station it could never reach is not retried.
- MP3 and AAC / AAC+ (version 5.71) streams play; HLS, OGG and Opus stations are left out of the list. The sound is 16 kHz mono; the highest sounds of low-bitrate AAC+ streams are not heard.
- The station list comes from [radio-browser.info](https://www.radio-browser.info), kept by volunteers; some stations may be closed. Country and genre lists come first from a daily copy on the project site, or straight from the service if that is missing; a search by name always goes to the service. A station you start is reported to that service once (its ranking is made this way). The station, the service and the site see your IP address; your callsign and position are not sent.
- A 128 kbit/s station uses about 58 MB an hour.

<table><tr>
<td align="center"><img src="img/manual/webradio-list.png" width="240" alt="Station list"><br>Stations (sample names)</td>
<td align="center"><img src="img/manual/webradio-play.png" width="240" alt="Player"><br>Player</td>
<td align="center"><img src="img/manual/webradio-search.png" width="240" alt="Station search"><br>SEARCH</td>
</tr></table>

## 9b. POTA

HOME > HAM RADIO > DX & LOG > POTA. Shows who is on the air right now from parks (**POTA**, Parks on the Air), newest spot first. The **SOTA** (Summits on the Air) tab is ready but stays off until SOTA gives permission to use its data: the button reads `SOTA (OFF)`, a tap shows why, and sota.org.uk is never contacted.

<table><tr>
<td align="center"><img src="img/manual/pota-list.png" width="240" alt="POTA spots"><br>POTA SPOTS</td>
<td align="center"><img src="img/manual/pota-spot.png" width="240" alt="A spot"><br>A spot</td>
</tr></table>

- **POTA / SOTA tabs:** park spots come from `pota.app`. The SOTA tab is off until permission is given.
- Each row: frequency, mode, activator and region; below it the park/summit reference and name, the age of the spot and the distance from your location. Spots matching your DX Cluster **WATCH** list are highlighted.
- **FILTER** steps through ALL, NEAR (within 3000 km), CW, SSB (all phone modes) and DIGI; the button shows the current choice. `<` and `>` turn the pages.
- Tapping a row opens the spot: country of the callsign, park/summit, locator, distance and bearing, who spotted it and the comment.
- **LOG IT** writes the contact into the logbook with the activator's callsign, frequency, mode and `POTA <ref>` or `SOTA <ref>` as note (automatically exported as ADIF `<SIG>` and `<SIG_INFO>` tags); correct the reports there.
- Spots whose comment has QRT as a word (the activator has stopped: "QRT", "qrt 2-fer") are not shown; those followed by a time or minutes ("QRT in 15 min", "QRT 1800z") are kept.
- Lists are downloaded only while this page is open, every 3 minutes (every 10 minutes on a DATA SAVER network). Needs WiFi and the clock.
- Park and summit names are shown in plain Latin letters; other letters are dropped.

## 9c. GPS

HOME > STATION > GPS. A GPS module can be connected directly to the board and its position used as the device location.

<table><tr>
<td align="center"><img src="img/manual/gps-fix.png" width="240" alt="GPS"><br>GPS</td>
</tr></table>

**Wiring** (header J5 next to the BOOT button; a module with 3.3 V serial output such as NEO-6M / NEO-7M / NEO-M8N; boards with a regulator, like the common NEO-6M board, are fed from 5V):

| GPS module | J5 pin |
|---|---|
| VCC | 5V (or 3V3 if the module has no regulator) |
| GND | GND |
| TX | IO19 |
| RX | not connected |

- IO19 is the only free pin of the board: it is the data line of the second USB socket (marked **USB**). Power and program the board through the socket marked **UART** and leave the USB socket empty while the receiver is on.
- **RECEIVER** turns the serial input on IO19 on or off (off by default; the setting is stored).
- **Speed:** found automatically. The device starts with the speed that worked last time and, if the data cannot be read, tries 9600, 38400, 115200, 4800, 19200 and 57600 baud in turn (FINDING THE SPEED). The RECEIVER row shows the speed in use.
- **Checking the module:** only events are written to the serial monitor (115200): the receiver opening, the speed being found, the clock and the location being set. When looking for a wiring fault, set `GPS_SERIAL_LOG` to `true` in the code: with the GPS page open every sentence is then printed starting with `NMEA` (unreadable ones with `NMEA ??`), and the raw bytes seen while searching for the speed are printed in hex.
- **STATUS:** NO DATA (nothing arrives: check the wiring, TX of the module goes to IO19), SEARCHING with the number of satellites, or FIX. A cold start outdoors can take a few minutes; indoors there may be no fix at all.
- With a fix the page shows position, locator, altitude, speed, course and the GPS time.
- **MY LOCATION FROM GPS** (OFF / AUTO):
  - Switching to **AUTO** copies the current fix into the device location at once (named "GPS") and stores it. Radar, distances, satellite passes, the repeater line of sight and the locator use it.
  - While AUTO is on, the location setting follows the GPS when the fix is more than 500 m from it (at most every 30 seconds). These updates are not written to flash, because writing makes the screen flicker; after a restart the GPS finds the position again.
  - With **OFF** the location stays as entered. For a single copy, switch to AUTO and back to OFF.
- **Clock:** without WiFi, or when internet time cannot be had, the clock is set from the GPS: when it was never set or is more than 2 seconds off (at most once a minute). The end of the UTC TIME row says who set the clock: GPS or NTP (internet). The station clock, the logbook and satellite passes use it.
- **SKY:** a sky map. The outer circle is the horizon, the inner ones 30° and 60° elevation, north is up. Green satellites are used for the fix, yellow ones are heard, rings are in view but not heard. On the right the signal strength (SNR, dB-Hz; 35 and above is good). Useful when choosing where to put the antenna. The NEO-6M reports GPS satellites only; modules that report GLONASS or Galileo show them too, marked R and E.

<table><tr>
<td align="center"><img src="img/manual/gps-sky.png" width="240" alt="GPS SKY"><br>SKY (simulated data)</td>
</tr></table>

## 10. BOOT button

| Press | Function |
|---|---|
| Short | Returns to the main screen of the current mode (to HOME from the HAM RADIO pages and common settings) |
| Hold 1.5 seconds | Touch test |

## 11. Troubleshooting

| Symptom | Likely cause and fix |
|---|---|
| Compilation stops with a `Bus_RGB` error | Select "ESP32S3 Dev Module" as the board |
| Screen blank or garbled | Tools > PSRAM must be "OPI PSRAM" |
| The map downloads again at every start | Partition Scheme must be "16M Flash (3MB APP/9.9MB FATFS)" |
| "unverified" in APRS | Check the callsign under HOME > SETTINGS > ACCOUNTS > CALLSIGN |
| Outgoing message shows "NO ACK" | The other station is not connected right now or does not accept messages |
| "CELESTRAK: ERROR 403" in satellites | The data was requested too often; it clears by itself after a few hours. Do not restart the device repeatedly |
| Pass list empty, "Calculating passes..." | The first calculation can take up to half a minute |
| Repeater list empty | Check the WiFi connection and press UPDATE |
| Times show `--:--` | The clock is set from the internet; check the WiFi connection |
| MESH shows "login refused" | Check USER NAME and PASSWORD under MESH SETTINGS |
| The screen goes dark for a moment | The device is writing to storage (a message, a map tile, a setting); this is normal |

73
