# Hardware and wiring

[Polski](HARDWARE_PL.md) | **English**

All logic and power connections described here are **3.3 V**. Attach a suitable
433 MHz antenna before powering either LoRa radio.

## Heltec Wireless Stick Lite V3 — tested target

Use the 433 MHz Heltec variant with its onboard SX1262. No external SPI radio
wiring is required.

| GNSS module | Heltec | Notes |
|---|---:|---|
| TX | GPIO47 | NMEA data from GNSS to ESP32-S3 |
| RX | Not connected | This firmware does not configure the GNSS |
| VCC | 3.3 V | Check the exact GNSS carrier before use |
| GND | GND | Common ground |
| PPS | Not connected | Not used |

The firmware expects NMEA at **9600 baud, 8N1**. ATGM336H was hardware tested;
other NMEA modules, including many u-blox carriers, can work if configured for
the same speed. A receive-only connection is sufficient: the module's **TX goes
to the ESP's RX pin, GPIO47**.

![ATGM336H mounted above the Heltec on four pin-header posts](images/soldering.jpg)

The photograph documents one compact mechanical arrangement. Four short
pin-header posts support the GNSS carrier above the Heltec. Always verify the
printed labels on the exact GNSS carrier before soldering.

### Optional BMP280 or BMP180

| Barometer | Heltec |
|---|---:|
| SDA | GPIO41 |
| SCL | GPIO42 |
| VCC | 3.3 V |
| GND | GND |

Normal I²C pull-ups are required; most breakout boards already include them.
The firmware detects BMP280 at address `0x76` or `0x77`, then tries BMP180.
When detected, pressure altitude is automatically calibrated against valid GPS
altitude samples. Its altitude and maximum altitude replace the corresponding
GPS values without changing the PTR frame.

## ESP32-C3 Super Mini Plus + Ra-01 — experimental target

This target compiles, but the transmitter arrangement still deserves a full
range and power test before flight. The Ra-01 board exposes no DIO1 in the
user's version; DIO1 is therefore not required by this firmware.

| Ra-01 / SX1278 | ESP32-C3 GPIO | Function |
|---|---:|---|
| SCK | 4 | SPI clock |
| MISO | 5 | SPI radio → ESP |
| MOSI | 6 | SPI ESP → radio |
| NSS / CS | 7 | Radio chip select |
| DIO0 | 3 | Radio interrupt |
| RESET | 10 | Radio reset |
| DIO1 | Not connected | Not used by this TX firmware |
| VCC | 3.3 V | Never connect the Ra-01 to 5 V |
| GND | GND | Common ground; connect all available radio grounds |
| ANT | 433 MHz antenna | Attach before power-up |

| GNSS module | ESP32-C3 GPIO |
|---|---:|
| TX | 20 |
| RX | Not connected |
| VCC | 3.3 V |
| GND | GND |

| Optional barometer | ESP32-C3 GPIO |
|---|---:|
| SDA | 0 |
| SCL | 2 |
| VCC | 3.3 V |
| GND | GND |

GPIO2 is a boot-strapping pin. Standard I²C pull-ups keep it high, but verify
reliable booting with the exact breakout used. Native USB CDC is enabled for
diagnostics, leaving the UART input on GPIO20 for GNSS. Battery measurement is
not implemented for this target, so `vbat_10` currently reports zero.

## Power and hardware checks

- Do not power a bare Ra-01 or 3.3 V GNSS module from 5 V.
- A radio transmission creates short current peaks. If resets occur, improve
  the 3.3 V supply and place local decoupling near the radio.
- Keep SPI wiring short and use a common ground.
- Test GNSS outdoors with a clear sky view; a cold fix can take several minutes.
- Confirm `fix`, satellite count, packet length and received position before a
  range test.
