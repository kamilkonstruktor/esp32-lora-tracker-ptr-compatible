# Release notes

## 0.1.0 — initial release

- independent ESP32 implementation of the 29-byte PTR tracker frame;
- hardware-tested Heltec Wireless Stick Lite V3 + SX1262 + ATGM336H target;
- build target for ESP32-C3 Super Mini Plus + Ra-01/SX1278;
- receive-only 9600-baud NMEA input;
- optional BMP280/BMP180 altitude source;
- English and Polish hardware and protocol documentation;
- real build, soldering and 22 g mass photographs;
- compile-time protection against tracker ID `0`, with `65535` used as an
  explicitly unassigned development default;
- host golden-vector protocol test and GitHub Actions builds.

Known limitations:

- ESP32-C3 transmitter target has not yet been range-tested in this project;
- battery voltage reports zero on the ESP32-C3 target;
- receiver sync word must match; see `docs/PTR_PROTOCOL.md`;
- this is not an official PTR-projects release.
