# Data sources, acknowledgements and license

[← Home](../README.en.md) · [User manual](MANUAL.md) · [Türkçe](VERI_KAYNAKLARI.md)

## Data sources

This project uses data from the services below. Each has its own terms; following them while using the device is your responsibility.

| Source | Used for | Note |
|---|---|---|
| [adsb.fi](https://adsb.fi) | Aircraft positions | Personal, non-commercial use; attribution required |
| [adsb.lol](https://adsb.lol) | Aircraft positions | |
| [VRS standing data](https://github.com/vradarserver/standing-data) (served by [adsb.lol](https://github.com/adsblol/vrs-standing-data)) | Flight routes; one request, only when the details of an aircraft are opened | CC0 |
| [EUMETSAT](https://view.eumetsat.int) EUMETView, H SAF H40B | Satellite rain layer on the aircraft radar (off by default); only while the radar screen is open, every 10 minutes (30 with the data saver) the time of the newest picture, then the picture if it is new; one picture after a change of range or location | CC BY 4.0 (EUMETSAT Data Policy, "Core" product): "Contains modified EUMETSAT data [year]", shown on the screen |
| [OurAirports](https://ourairports.com/data/) | Airports and runways on the radar map (built in, not downloaded) | Public domain |
| [adsbdb.com](https://www.adsbdb.com) | Routes (when not in the VRS list) and aircraft types | Volunteer-maintained database; not always correct |
| [OpenStreetMap](https://www.openstreetmap.org/copyright) | Map tiles | © OpenStreetMap contributors. Tiles are downloaded once and cached on the device |
| [Open Glider Network](https://www.glidernet.org) | Positions of gliders, paragliders and light aircraft (only with OGN switched on and in RADAR mode; area at most 150 km) | ODbL. The privacy choices in the device database are followed; data is not stored or passed on |
| OGN device database (ddb.glidernet.org) | Privacy choice and registration of the devices seen (only the ids seen; at most every 20 seconds, at most 12 ids; each device once) | Same rules as OGN |
| [SondeHub](https://sondehub.org) | Weather radiosondes and amateur balloons nearby; the live stream of the one balloon followed while TRACK is on | CC BY-SA 2.0. Regular polling is not wanted: the list is asked only when UPDATE is pressed, at most every 10 minutes; live following uses the WebSocket / MQTT stream they recommend, subscribed to one topic. The landing prediction (`/predictions`) is asked only on the user's action: once when TRACK is pressed and when the estimate area of the page is tapped, at most every 5 minutes for the same balloon; never by itself. Flight history is not requested |
| APRS-IS | APRS stations and messages; position beacons of the stations named in VHF / UHF openings (at most 20 call signs added to the filter); balloons among the packets that arrive also join the BALLOONS list (no connection or filter is added for that) | For licensed amateurs |
| The project's site (hamdeck.serkantan.com.tr) | With SITE DATA on: APRS stations around you, the trail of a station, who heard you (the site listens to APRS-IS read-only) | **Off by default.** Sent: position rounded to two decimals and the radius; for TRAIL the station's name; for MY PACKETS your call sign. The map once on entering APRS (again when the area grows or after more than 10 minutes away), who heard you at most every 5 minutes; after an error it waits 1, 5, 30 minutes |
| The same site, device log (ACCOUNTS > SITE > SEND LOGS) | The serial console lines of the device, to look for errors | **Off by default.** Sent: console lines, the name of the device on the site and the firmware version; Wi-Fi names, message texts, passwords and OGN data are not sent, positions are cut to one decimal. Every 5 minutes, within a minute for an error; without an answer the gap grows up to 30 minutes. The site keeps them for 14 days |
| BrandMeister | DMR activity and voice (Open Terminal) | Undocumented interface; this mode stops working if it changes |
| [CelesTrak](https://celestrak.org) | Satellite orbit data | The same data must not be requested often; the device asks every 12 hours and waits 6 hours after an error |
| [TA3UFS band plan](https://github.com/firatsoygul/TurkiyeAmatorRadyoBandiPlani) | Turkey VHF/UHF band plan | v2024.02.28, GPLv3; only the frequency information is typed into the code. The regulations in force are what counts |
| [IARU Region 1](https://www.iaru-r1.org) | HF (2020) and 50 MHz (VHF Handbook v10.03) band plans | Only the frequency information is typed into the code. Recommendations; BTK allocations are binding |
| [Open-Meteo](https://open-meteo.com) | Terrain elevation for the repeater line of sight and for the station altitude (Copernicus DEM GLO-90); pressure-level forecast for the VHF DX tropo index; weather forecast for the WEATHER page, the HOME / clock weather line and the storm alert | Free for non-commercial use, CC BY 4.0 ("Open-Meteo.com" is shown on the page); one request per profile, one per location for the altitude, every 3 hours for tropo, every 30 minutes for the forecast and only while WEATHER / HOME / the clock is open or the storm alert is on |
| [PSK Reporter](https://pskreporter.info) (Philip Gladstone N1DQ), [MQTT feed](https://mqtt.pskreporter.info) by Tom Fanning M0LTE | VHF DX: 6 m and 2 m reception reports | Own locator square and its 8 neighbours only, one connection; on a drop it retries with a delay growing to 2 minutes |
| [DXMAPS DX cluster](https://dxmaps.com/dxcluster.html) | DX CLUSTER spots and RBN skimmer spots | Telnet, read-only without registration; the device sends no spots. Another cluster can be chosen |
| [rx.linkfanel.net](http://rx.linkfanel.net) (Pierre Ynard) and [KiwiSDR](http://kiwisdr.com) receivers | HF listening: receiver list and sound (only while the KIWISDR page is open) | List: on opening the page if older than 24 hours, by hand at most once an hour. Sound: one receiver at a time, closed on leaving the page or after 30 minutes without a touch. `*.proxy.kiwisdr.com` receivers are not used; the limit an owner sets for apps is respected |
| [radio-browser.info](https://www.radio-browser.info) and the stations' own servers | Internet radio: station search and sound (WEB RADIO page) | Search: only when you ask, 100 stations at most; country and genre lists come first from a daily copy on the project site (only the country and genre are sent). A station you start is reported to the service once (as it asks). Sound: one station at a time |
| [Natural Earth](https://www.naturalearthdata.com) | Radar map (coasts, lakes, borders), land outlines of the world map, province borders of Turkey, rough country positions of callsign prefixes | Public domain |
| [NOAA SWPC](https://www.swpc.noaa.gov) | Solar flux, Kp, solar wind; GOES X-ray class and latest flare (`xray-flares-latest.json`) | Public data; the file format changed in March 2026, the device reads both; the X-ray file is fetched with the others, every 30 minutes while the page is open |
| [WA7BNM Contest Calendar](https://www.contestcalendar.com) RSS feed | Contest names and times for the CONTESTS page | The terms make automated access, beyond the uses they list, subject to written permission; the listed use of RSS is club and non-profit websites (with label and link). Use by a device is not expressly covered: **on by the project owner's decision**, asking for permission is recommended. One file, only while the page is open and the list is older than 12 hours; by hand at most once an hour. Switched off with `CONTEST_RSS_ALLOWED 0` |
| [TA73](https://ta73.com.tr/telsiz-cevrimleri) nets guide | Nets in Turkey for the NETS view | The device never contacts this site: the list was compiled by hand on 2026-12-15 into `Code/cevrimler.csv` in the repository (the site says its content is compiled from public sources and offered free; it publishes no reuse terms). The device downloads the file from the project's own repository, only while NETS is open and once in 24 hours |
| [AFAD](https://deprem.afad.gov.tr) earthquake event service | M3+ earthquakes of the last 24 hours for the QUAKES page and the alert | Official service without a key; AFAD asks to be contacted for commercial use (the project is not commercial). With ALERT on, every 5 minutes in the background (15 with data saver), otherwise only while the page is open; by hand at most once a minute; not in DMR mode |
| [Kandilli Observatory](http://www.koeri.boun.edu.tr/scripts/lst0.asp) (Bogazici University KOERI) | Optional second source for the QUAKES page | Free to use with the source named; commercial use needs written permission of the Bogazici University Rectorate ([terms](http://www.koeri.boun.edu.tr/sismo/2/copyright/)) |
| [TRT](https://radyo.trt.net.tr/frekanslar) Voice of Türkiye frequency table | Turkish broadcasts on shortwave for the SWL view | The device never contacts TRT: the table was compiled by hand into `Code/yayinlar.csv` in the repository (season 25 Oct 2026 - 28 Mar 2027; to be updated every season). The device downloads the file from the project's own repository, only while SWL is open and once in 24 hours |
| [BackToSSTV](https://backtosstv.org) | Event list for SSTV > EVENTS | Data under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/); names are shortened, and events that are over or cancelled are left out. The device never contacts this service: the project's site asks it every 6 hours, and the device downloads the site's file only while EVENTS is open and once in 12 hours |
| [ARISS](https://www.ariss.org/upcoming-sstv-events.html) and [AMSAT-F](https://site.amsat-f.org) announcements | Event dates for SSTV > EVENTS | The device never contacts these sites: dates, frequency and mode are compiled by hand into `Code/sstv_etkinlik.csv` in the repository. If the site does not answer, the device downloads this file from the project's repository |
| [GIRO](https://giro.uml.edu) ionosondes, through [prop.kc2g.com](https://prop.kc2g.com) | foF2, MUF(3000), hmF2 for the IONOSONDE page | GIRO data is CC BY-NC-SA 4.0: educational and non-commercial use, with attribution (shown on the page). KC2G states no separate terms for the file; enabled because the project is non-commercial. One file, every 30 minutes and only while the page is open. For commercial use switch it off with `KC2G_API_ALLOWED 0` |
| Repeater list (`Code/repeaters.csv`) | Repeaters in Turkey | Compiled from the Telsizcilik.com, TA73, Amatör Telsizcilik, AKRAD and TRAC pages; validated with `scripts/validate_repeaters.py` (637 entries), not verified on the air |
| [AMSAT](https://www.amsat.org/fm-satellite-frequency-summary/) | Satellite frequencies | Typed into the code (November 2026); frequencies and operating schedules change |
| [POTA](https://pota.app) | Stations on the air from parks | Every 3 minutes (10 with data saver), only while the page is open |
| [SOTA](https://www.sota.org.uk) | Stations on the air from summits (`api2.sota.org.uk`) | **Off:** never contacted until SOTA gives permission (`SOTA_API_ALLOWED 0`) |
| [APRS-Agent](https://aprsagent.com) (TA3HX) | VHF/UHF propagation openings | Used with TA3HX's permission; every 30 minutes |
| [NOAA Aviation Weather Center](https://aviationweather.gov) | METAR / TAF | Public data; every 10 minutes while the page is open. Not for flight planning |
| Turkish Ministry of Health frequency table | Emergency frequencies page | With standard decimal CTCSS tones; a listening reference only |

## Acknowledgements

- [LovyanGFX](https://github.com/lovyan03/LovyanGFX) and [ArduinoJson](https://arduinojson.org)
- Espressif: board support package and display and audio codec drivers (pin assignments and set-up sequences come from there)
- The volunteers behind adsb.fi, adsb.lol, adsbdb and OpenStreetMap
- CelesTrak (T.S. Kelso) and AMSAT; the SGP4 method as published by Vallado et al.
- APRS-IS server operators
- The BrandMeister team; the `callrec` and `pyspot_rx` projects (the Open Terminal protocol was learned from them)
- [OpenDMR](https://github.com/MW0MWZ/OpenDMR) (MW0MWZ) and the `mbelib-neo` / `mbelib` and PFFFT developers: the DMR voice decoder (uses `mbelib-neo`'s built-in `ecc.c` Golay C0+C1; duplicate G4KLX `cgolay24128` tables removed)
- [Inter](https://github.com/rsms/inter) (The Inter Project Authors, SIL OFL 1.1) and [DejaVu Sans Mono](https://dejavu-fonts.github.io) (Bitstream Vera licence): screen fonts; the licence texts are in `EVBoard_AirRadar/src/arayuz/`
- [micro-mp3](https://github.com/esphome-libs/micro-mp3) (ESPHome; the OpenCORE MP3 decoder, Apache-2.0), OpenCORE aacdec (PacketVideo / Android, Apache-2.0) and the [radio-browser.info](https://www.radio-browser.info) volunteers: internet radio
- [APRS-Agent](https://aprsagent.com) (TA3HX): VHF/UHF propagation opening data and permission to use it
- POTA, NOAA SWPC and NOAA Aviation Weather Center: open data services
- TA3OPS: the idea of the memory keyer (from the manual of his ESP32-S3 memory keyer; no code was taken)

## License

**GNU GPL v3.0 (`GPL-3.0-or-later`, [LICENSE](../LICENSE)).** Since `v5.20.0`, the project is distributed under **GNU GPL v3.0 (`GPL-3.0-or-later`)** for full compatibility with GPLv3+ upstream adaptations (`mircemk`), GPLv3 band-plan data (`TA3UFS`), and the `GPL-2.0-or-later` DMR voice decoder (`EVBoard_AirRadar/src/ambe`, [OpenDMR](https://github.com/MW0MWZ/OpenDMR) / `mbelib-neo`, using its built-in `ecc.c` Golay C0+C1). Versions 5.8–5.19.1 were distributed under GPL v2.0, and earlier versions under the MIT license.

The decoder source is provided for educational purposes; the AMBE+2 method may be covered by patents in some countries. Check the rules where you live before using it.
