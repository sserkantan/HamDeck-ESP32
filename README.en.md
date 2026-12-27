# HamDeck ESP32

*(formerly EVBoard AirRadar)*

A multi-mode ham radio and aviation display for the [ESP32-S3-LCD-EV-Board](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-lcd-ev-board/index.html). It shows aircraft, APRS stations, DMR calls, satellite passes and the Meshtastic network on one touch screen; no PC or extra server needed.

<p align="center">
  <a href="https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-lcd-ev-board/index.html"><img src="docs/img/board.png" width="220" alt="ESP32-S3-LCD-EV-Board"></a><br>
  <sub><a href="https://www.e-komponent.com/esp32-s3-lcd-ev-board">Available in Turkey: e-komponent</a></sub>
</p>

**v5.78.0** · [Türkçe](README.md) · [User manual](docs/MANUAL.md) · [Changelog](CHANGELOG.md) · [Download](https://github.com/sserkantan/HamDeck-ESP32/releases)

**▶ [Try it in your browser, no board needed](https://hamdeck.serkantan.com.tr/)** (sample data, no sound; the EN button switches it to English)

## Screenshots

<table>
  <tr>
    <td align="center"><img src="docs/img/manual/home.png" width="250" alt="Home screen"><br>Home screen</td>
    <td align="center"><img src="docs/img/radar.png" width="250" alt="Aircraft radar"><br>Aircraft radar</td>
    <td align="center"><img src="docs/img/aprs-station-list.png" width="250" alt="APRS stations"><br>APRS stations</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/dmr-monitor.png" width="250" alt="DMR monitor"><br>DMR monitor</td>
    <td align="center"><img src="docs/img/sat-pass.png" width="250" alt="Satellite pass"><br>Satellite pass</td>
    <td align="center"><img src="docs/img/manual/mesh-messages.png" width="250" alt="MESH messages"><br>MESH messages</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/img/ham-clock.png" width="250" alt="Station clock"><br>Station clock</td>
    <td align="center"><img src="docs/img/manual/kiwi-listen.png" width="250" alt="HF listening with KiwiSDR"><br>HF listening with KiwiSDR</td>
    <td align="center"><img src="docs/img/manual/radio.png" width="250" alt="Talking through a radio"><br>Talking through a radio</td>
  </tr>
</table>

The pictures come from a PC simulation with sample data. [All screenshots](docs/FEATURES.md#screenshots)

## What it does

- **Aircraft radar:** aircraft, gliders and balloons around you; aircraft details, emergency alarm, airport weather (METAR / TAF)
- **APRS:** map, station list, messaging, weather station graphs, optional position beacon
- **DMR:** who is talking on BrandMeister talkgroups, live listening and replay of the last call
- **Satellites:** 48-hour pass list, track across the sky, Doppler-corrected frequencies, pass alarm
- **MESH:** follow a Meshtastic network over MQTT and send messages, without extra hardware
- **HAM RADIO:** repeaters, band plan, propagation, DX Cluster, POTA, logbook, SSTV, Morse, DTMF, memory keyer
- **HF listening and internet radio:** public KiwiSDR receivers around the world, radio stations by country and genre
- **Radio:** talk from the screen through a handheld radio wired to a companion board (ESP32-C6), and record what it receives
- **Ease of use:** English or Turkish interface, web panel, firmware updates from a browser, GPS support

Details: [All features](docs/FEATURES.md) · [User manual](docs/MANUAL.md)

## Hardware

| Part | Status |
|---|---|
| ESP32-S3-LCD-EV-Board, main board v1.4 or v1.5 | Required |
| SUB2 display (480×480) | All features |
| SUB3 display (800×480) | Compiled only, never tried on a board |
| Speaker | Optional; for DMR audio, alerts, Morse and DTMF |
| GPS module (NEO-6M / NEO-7M / NEO-M8N) | Optional; header J5, the module's TX to IO19 |

Talking through a radio also needs an ESP32-C6 companion board: [wiring diagram](docs/MANUAL.md#wiring-diagram-of-the-radio).

## Installation

1. In the Arduino IDE, install the ESP32 board package and the **LovyanGFX** (1.3.1) and **ArduinoJson** (7.4.3) libraries.
2. Download this repository and open `EVBoard_AirRadar/EVBoard_AirRadar.ino`.
3. In the Tools menu choose `ESP32S3 Dev Module`, `OPI PSRAM`, `QIO 80MHz`, `16MB`, `16M Flash (3MB APP/9.9MB FATFS)`, `USB CDC On Boot: Disabled`.
4. Connect the board through its UART port and upload. On first start, pick your WiFi network on the screen.

Details, PlatformIO and command-line builds: [Installation and building](docs/INSTALL.md)

## Good to know

- Use only your own callsign; the licence holder is responsible for what is transmitted.
- Beaconing is public and archived. It is off by default.
- Passwords are stored on the device unencrypted.
- The data comes from volunteer networks: it can be incomplete or wrong, and is not for flight planning.

In full: [Security, known limits and testing](docs/LIMITS.md)

## Documents

| Document | What is in it |
|---|---|
| [User manual](docs/MANUAL.md) | Every screen and setting, troubleshooting |
| [Features](docs/FEATURES.md) | Detailed feature list and all screenshots |
| [Installation and building](docs/INSTALL.md) | Arduino IDE, PlatformIO, folder layout, first steps |
| [Security, limits and testing](docs/LIMITS.md) | Privacy, known limits, what was tried on the board |
| [Data sources and acknowledgements](docs/DATA_SOURCES.md) | Services used, their terms, credits |
| [Planned work](docs/ROADMAP.md) | Software and hardware ideas |
| [Changelog](CHANGELOG.md) | Changes version by version |

## License

[GNU GPL v3.0](LICENSE) (`GPL-3.0-or-later`); the DMR voice decoder is `GPL-2.0-or-later`. The AMBE+2 method may be covered by patents in some countries; check the rules where you live before using it. [License details](docs/DATA_SOURCES.md#license)

73
