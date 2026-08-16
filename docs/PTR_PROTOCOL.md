# PTR tracker protocol compatibility

[Polski](PTR_PROTOCOL_PL.md) | **English**

This document describes the tracker packet emitted by this project. It is an
independent description derived from the public PTR tracker and GroundStation
source code listed under [References](#references).

## On-air frame

The complete application payload is exactly **29 bytes (232 bits)**. All
multi-byte integers are sent **little-endian**. There is no C-structure padding
and no leading length byte.

| Offset | Size | Field | Encoding and meaning |
|---:|---:|---|---|
| 0 | 1 byte | `msg_type` | `0x03` = `PACKET_TRACKER` |
| 1 | 1 byte | `flags` | Normally `0x04`; bit layout below |
| 2 | 2 bytes | `sender_id` | Unsigned 16-bit tracker ID |
| 4 | 2 bytes | `dest_id` | Unsigned 16-bit destination; tracker sends `0` |
| 6 | 2 bytes | `packet_no` | Unsigned sequence number; increments and wraps after 65535 |
| 8 | 4 bytes | `timestamp_ms` | Unsigned milliseconds since tracker boot |
| 12 | 2 bytes | `CRC16` / `redu` | Present for upstream compatibility, but set to `0` and not validated by the GroundStation parser examined here |
| 14 | 1 byte | `retransmission_cnt` | `0` for the original transmission; a relay may increment it |
| 15 | 1 byte | `vbat_10` | Battery voltage in decivolts: transmitted value = volts × 10 |
| 16 | 4 bytes | `latitude` | Signed latitude in degrees × 10,000,000 |
| 20 | 4 bytes | `longitude` | Signed longitude in degrees × 10,000,000 |
| 24 | 2 bytes | `altitude` | Unsigned value; altitude in metres = value − 1000 |
| 26 | 2 bytes | `max_altitude` | Unsigned value; maximum altitude in metres = value − 1000 |
| 28 | 1 byte | `sats_fix` | Fix and satellite count packed as described below |

The logical split used by upstream source is a **14-byte header** followed by a
**15-byte tracker payload**. A `packet_len` member exists in the original
in-memory container, but transmission starts at the header. Consequently that
member is **not transmitted** and must not be added to the 29-byte radio frame.

## Bit layout

Bits are numbered from the least significant bit (`b0`) to the most significant
bit (`b7`).

### Flags at offset 1

| Bits | Meaning | Normal value |
|---|---|---:|
| `b1..b0` | Protocol version | `0` |
| `b2` | Retransmission supported/enabled flag | `1` |
| `b3` | Encoded payload flag | `0` |
| `b7..b4` | Reserved | `0` |

This produces the normal flags byte `0b00000100`, or `0x04`.

### GNSS status at offset 28

| Bits | Meaning | Range |
|---|---|---:|
| `b5..b0` | Satellite count | 0..63 |
| `b7..b6` | Fix value | 0..3 |

This implementation sends fix `1` for a fresh valid GNSS position and `0`
otherwise. It preserves the full two-bit field for wire compatibility.

## Tracker ID and collisions

`sender_id` is an unsigned 16-bit wire field, so its technical range is
0..65535. The GroundStation code examined uses filter ID `0` as a wildcard
meaning **accept every tracker**. This project therefore reserves `0` and only
allows tracker IDs **1..65535**.

There is no negotiation, central lookup, random allocation or collision
detection in the radio protocol. If two transmitters use the same ID on the
same receiving system, their frames can be presented as one interleaved
telemetry stream. Packet numbers do not solve this ambiguity because each
transmitter maintains its own counter.

Set the ID at build time in `platformio.ini`:

```ini
-DPTR_TRACKER_ID=1234
```

The repository default is `65535`. It is only an unassigned development value,
not a claim that this ID is free. For a private test, choose any non-zero ID
that is unique within your own receiver setup. For an official PTR event or
shared PTR infrastructure, contact the PTR project or the maintainers/authors
of the PTR tracker firmware for an assigned ID or a confirmed free range. No
public ID allocation registry is documented by this project.

## Checksums

The 16-bit application field at offsets 12..13 is sent as zero, matching the
upstream behavior examined. Integrity is instead protected by the **physical
LoRa packet CRC**, which is enabled. Do not calculate an application CRC and
write it into this field unless every receiver is updated to expect it.

## Radio profile

| Setting | Value |
|---|---|
| Frequencies | Channel 0: 434.250 MHz; 1: 434.375 MHz; 2: 434.500 MHz; 3: 434.625 MHz |
| Bandwidth | 125 kHz |
| Spreading factor | SF8 |
| Coding rate | 4/5 |
| Header mode | Explicit |
| IQ | Normal, not inverted |
| Physical CRC | Enabled |
| TX preamble | 8 symbols |
| Default interval | 2000 ms |
| Default power in this port | 10 dBm |
| Sync word in this port | `0x12` |

The original SX1262 tracker leaves the private LoRa sync word at the SX126x
default `0x1424`, conventionally corresponding to the SX127x one-byte sync word
`0x12`. Some public GroundStation revisions explicitly configure `0x14`.
Therefore byte-level frame compatibility does not guarantee reception if the
receiver uses a different sync word. This port was successfully tested over
the air with SX1262 TX and SX1278 RX both configured for the compatible
`0x12`/private sync-word family.

## Serialization rule

Do not transmit a native C/C++ structure directly. Enum width, bit-field order,
alignment and padding differ between the original ARM compiler and ESP32
toolchains. This project writes every field at an explicit byte offset using
fixed-width integer types. `TrackerFrame` is guarded by a compile-time
assertion that its size is exactly 29 bytes.

## References

The description was checked against these fixed upstream revisions:

- [PTR tracker packet definition](https://github.com/PTR-projects/PTR_tracker_firmware/blob/3c4c441db894018c0251255850aa0330d54b2b50/Inc/dataPacket.h)
- [PTR tracker packet construction and transmission](https://github.com/PTR-projects/PTR_tracker_firmware/blob/3c4c441db894018c0251255850aa0330d54b2b50/Src/kplora.c)
- [PTR GroundStation packet definitions](https://github.com/PTR-projects/PTR_GroundStation_firmware/blob/1100093d126dd3b26f1b3e80e650bd4a6a10e011/include/LORA_typedefs.h)
- [PTR GroundStation telemetry parser](https://github.com/PTR-projects/PTR_GroundStation_firmware/blob/1100093d126dd3b26f1b3e80e650bd4a6a10e011/src/TeleMetry.cpp)
