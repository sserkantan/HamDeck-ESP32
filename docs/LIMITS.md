# Security, known limits and testing

[← Home](../README.en.md) · [User manual](MANUAL.md) · [Türkçe](SINIRLAR.md)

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
- **DMR audio is decoded in software.** LISTEN plays the AMBE+2 voice from BrandMeister with an open-source decoder on the device (OpenDMR / `mbelib-neo`, Golay C0+C1 error concealment + 11-tap FIR upsampling); it sounds a little more metallic than a radio. On DMR the device only listens; talking needs extra hardware (see [Planned work](ROADMAP.md)).
- **The APRS station list is lost at power-off.** APRS messages (the last 35) and armed satellite alarms (up to 6) are stored in NVS; MESH messages (the last 40) and nodes (80), the logbook (500 QSOs), weather station graphs (the last 24 hours) and the 24-picture SSTV gallery are stored atomically (`.tmp` + `rename`) in FFat.
- **The device does not know whether a satellite is switched on;** it only computes where it is in the sky and whether it is sunlit or in eclipse. Some satellites work on a schedule or only in sunlight.
- **The built-in satellite list has eight satellites** (frequencies written into the code), plus 2 custom NORAD `CATNR` slots.
- **Message text** is limited to 64 characters, ASCII only.
- **DMR mode downloads continuously** (roughly 25 MB per hour).
- **The board cannot press PTT when sending SSTV:** the radio's VOX or a manual PTT is needed. Because the board drives a Class-D BTL speaker amplifier, use an audio isolation transformer and attenuator when connecting via `CABLE`.
- **Map storage, the logbook, MESH records, weather history and the 24-picture SSTV gallery share the FFat partition** (APRS messages live in NVS). Since 5.18.1 CLEAR MAP CACHE deletes only the map tiles; if the storage cannot be opened nothing is erased (5.19.1). Only FACTORY RESET formats it. Back up important records from the web panel.

## How it was tested

The code runs in a PC simulation that stands in for the hardware and the network services: in 5.84.0 all 3025 checks pass (touch flows, storage files and recovery after a power cut, the CW / DTMF / SSTV decoders, the AMBE+2 decoder against a reference decode made on the PC, the web panel). Up to 5.30.0 it was also compiled locally without errors with the ESP32-S3 toolchain (board package 4.0.0, with the Arduino IDE's automatic prototype rule); since 5.31.0 the code is compiled only by GitHub Actions. The 5.31 friend alert, the 5.32 weather page, the 5.33 proximity alert, the 5.34 X-ray / ionosonde pages and the 5.35 DX CLUSTER additions (new-country marks, comment words) were tried on the board on 2026-12-14 and worked. **The 5.35.1 ALL VIEW fix, the 5.36 openings list / details page, the 5.37–5.38 station places in openings (APRS-IS filter) and the 5.39–5.40 gliders / balloons / balloon following (OGN, SondeHub; not tried against the real servers) were tested only in simulation; the APRS RF decoder has not yet been tried with audio from a real radio.** The APRS packet parser was compared with `aprslib`, satellite orbits with `sgp4` and `skyfield`; the repeater list is checked with `scripts/validate_repeaters.py`. Features up to 5.19.1 were confirmed on an ESP32-S3 EV Board v1.5. Version 5.22.0 was tried on the SUB2 (480×480) board (2026-12-09): opening of older stored files, the split modules, VHF DX, the APRS RF decoder and the 5.20.1 fixes. **The 5.23 themes and page cycle the 5.24 tile menus and the 5.25 propagation overview / Moon page were tested only in simulation. SUB3 (800×480) touch support has only been compiled; it has not been tried on any board.** GitHub Actions compiles the code with `arduino-cli` for SUB2 and SUB3 on every push.
