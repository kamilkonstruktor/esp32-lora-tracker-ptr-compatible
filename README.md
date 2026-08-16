# PTR-compatible LoRa tracker

[Polski](README_PL.md) | **English**

![Complete Heltec-based LoRa GPS tracker](docs/images/tracker.jpg)

An unofficial, independent implementation of a LoRa GPS telemetry tracker
compatible with the public [PTR tracker firmware](https://github.com/PTR-projects/PTR_tracker_firmware)
and [PTR GroundStation firmware](https://github.com/PTR-projects/PTR_GroundStation_firmware).
It transmits the same 29-byte tracker frame over 433 MHz LoRa and currently
supports selected ESP32 boards, with room for more hardware targets.

This is not an official PTR-projects product. See [NOTICE.md](NOTICE.md) for
attribution and licensing context.

## PTR compatibility target

The protocol and radio settings were derived from the public repositories
maintained under the [PTR-projects organization](https://github.com/PTR-projects).
Credit for the original tracker, GroundStation, packet format and ecosystem
belongs to their respective authors and contributors. This repository provides
a separate implementation for different hardware and does not claim official
PTR status.

## Supported hardware

| Target | Radio | GNSS | Status |
|---|---|---|---|
| Heltec Wireless Stick Lite V3 | onboard SX1262, 433 MHz version | ATGM336H or another 9600-baud NMEA GNSS | Hardware tested |
| ESP32-C3 Super Mini Plus | external Ai-Thinker Ra-01/SX1278, 433 MHz | ATGM336H, u-blox or another 9600-baud NMEA GNSS | Build tested; transmitter hardware test still recommended |

The Heltec/SX1262 transmitter was tested over the air against an ESP32-C3 +
SX1278 receiver implementing the PTR GroundStation frame parser. Consecutive
29-byte packets, GPS position, satellite count, altitude and battery voltage
were decoded successfully. Compatibility with every upstream GroundStation
hardware/firmware revision has not yet been verified.

## Features

- byte-for-byte serialization of the 29-byte PTR `PACKET_TRACKER` frame;
- four PTR channels from 434.250 to 434.625 MHz;
- SF8, 125 kHz bandwidth, coding rate 4/5 and physical LoRa CRC;
- 2-second default transmission interval;
- receive-only NMEA GNSS input at 9600 baud;
- optional BMP280 or BMP180 altitude, automatically calibrated to GPS;
- fixed-width manual serialization independent of compiler structure layout;
- compile-time tracker ID, channel, power and interval configuration.

## Heltec quick wiring

The onboard SX1262 needs no external radio wiring.

| GNSS pin | Heltec Wireless Stick Lite V3 |
|---|---:|
| TX | GPIO47 |
| RX | Not connected |
| VCC | 3.3 V |
| GND | GND |

![ATGM336H mounted on the Heltec using pin headers](docs/images/soldering.jpg)

The photograph shows the GNSS carrier mechanically mounted above the Heltec on
four short pin-header posts. Follow the electrical table and the labels on your
exact module; the firmware only needs the GNSS TX data output. Full wiring,
the optional barometer and the experimental ESP32-C3 target are described in
[docs/HARDWARE.md](docs/HARDWARE.md).

## Choose a unique tracker ID

The tracker ID is a 16-bit `sender_id` embedded in every frame. There is no
automatic allocation or collision detection. Two active trackers using the
same ID can appear as one mixed telemetry stream.

The source ships with `65535`, the highest possible ID, as an obvious
**unassigned development default**. It is not a PTR allocation and does not
guarantee uniqueness. Change this line in `platformio.ini` before shared use:

```ini
-DPTR_TRACKER_ID=1234
```

Use a non-zero ID unique within your receiver setup. GroundStation uses filter
ID `0` to mean **receive all**, so this project reserves ID 0. For an official
PTR event or shared PTR infrastructure, contact the PTR project or the
maintainers/authors of the PTR tracker firmware for an assigned ID or a
confirmed free range. No public allocation registry was found while preparing
this documentation.

See [docs/PTR_PROTOCOL.md](docs/PTR_PROTOCOL.md) for the complete frame, bit
layout, ID behavior and radio profile.

## Build and upload

1. Install [Visual Studio Code](https://code.visualstudio.com/) and the
   [PlatformIO extension](https://platformio.org/install/ide?install=vscode).
2. Open the entire repository folder in Visual Studio Code.
3. Set `PTR_TRACKER_ID`, and if needed `PTR_CHANNEL` and `PTR_TX_POWER_DBM`, in
   `platformio.ini`.
4. Connect the board using a data-capable USB cable.
5. Select the correct PlatformIO environment and click **Upload**.

```bash
# Heltec Wireless Stick Lite V3
pio run -e heltec_wsl_v3_tracker -t upload

# ESP32-C3 Super Mini Plus + Ra-01
pio run -e esp32c3_ra01_tracker -t upload
```

Serial diagnostics use 115200 baud. A successful transmission resembles:

```text
[TX] result=0 len=29 ... fix=1 sats=6 ...
```

## Radio configuration

The default build uses channel 0 at 434.250 MHz, sync word `0x12`, 10 dBm and a
2-second interval. Check local radio regulations before transmitting. Never
power a LoRa transmitter without a suitable 433 MHz antenna attached.

## Optional barometer

BMP280 and BMP180 are detected automatically over I²C. When present,
barometric altitude replaces GPS altitude in the existing PTR altitude fields;
the frame does not change. GPS fix and satellite information remain from GNSS.

## Prototype photographs

![ATGM336H soldering and pin-header mounting details](docs/images/soldering.jpg)

The GNSS board is mounted above the Heltec using four short pin-header posts.

![Tracker mass shown as 22 grams](docs/images/weight.jpg)

The assembled Heltec board, GNSS module and antennas shown here weigh
approximately **22 g without the battery**. Exact mass depends on the
connectors, wiring, antennas and GNSS carrier.

## Field testing status

The current firmware version has not yet been tested under real flight and
field conditions. Results will be published in this repository after practical
field tests are completed.

## License

Original code in this repository is provided under the MIT License. Third-party
libraries retain their own licenses. As of 2026-08-17, the upstream PTR tracker
repository did not contain a top-level license; see [NOTICE.md](NOTICE.md)
before redistributing upstream material.
