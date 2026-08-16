# Attribution and project status

This repository contains an independent ESP32/Arduino implementation of the
publicly documented PTR tracker radio frame format. It was created after
studying the publicly available source repositories maintained by
[PTR-projects](https://github.com/PTR-projects):

- [PTR tracker firmware](https://github.com/PTR-projects/PTR_tracker_firmware)
- [PTR GroundStation firmware](https://github.com/PTR-projects/PTR_GroundStation_firmware)

The project is not an official PTR-projects product, is not endorsed by
PTR-projects, and does not include the original STM32 firmware source tree.
The PTR name is used only to describe protocol interoperability. All credit
for the original tracker, packet format and ecosystem belongs to their
respective authors and contributors.

As of 2026-08-17, the upstream tracker repository did not contain a top-level
`LICENSE` file. Public source access by
itself does not grant a general right to copy or redistribute upstream code.
For this reason, this repository is presented as a separate implementation,
not as a source-code fork. The MIT license in this repository applies only to
the original ESP32 implementation contained here and does not grant rights to
third-party code, names, trademarks or upstream PTR source files.

Third-party Arduino libraries are downloaded by PlatformIO and remain under
their own licenses:

- RadioLib — MIT
- TinyGPSPlus — LGPL-2.1-or-later, as stated in its source headers
- Adafruit BMP280, BusIO and Unified Sensor libraries — MIT
- Adafruit BMP085/BMP180 library — BSD notice in its upstream README/source

This notice is informational and is not legal advice.
