#pragma once

#include <stddef.h>
#include <stdint.h>

namespace ptr {

constexpr uint8_t kPacketTracker = 0x03;
constexpr uint8_t kTrackerFlags = 0x04;  // version=0, retransmit enabled
constexpr size_t kTrackerFrameSize = 29;

struct TrackerFields {
  uint16_t senderId;
  uint16_t destinationId;
  uint16_t packetNumber;
  uint32_t timestampMs;
  uint8_t retransmissionCount;
  uint8_t batteryDecivolts;
  int32_t latitudeE7;
  int32_t longitudeE7;
  uint16_t altitudePlus1000;
  uint16_t maxAltitudePlus1000;
  uint8_t fix;
  uint8_t satellites;
};

struct TrackerFrame {
  uint8_t bytes[kTrackerFrameSize];
};

inline void writeLe16(uint8_t* target, uint16_t value) {
  target[0] = static_cast<uint8_t>(value & 0xFFU);
  target[1] = static_cast<uint8_t>((value >> 8U) & 0xFFU);
}

inline void writeLe32(uint8_t* target, uint32_t value) {
  target[0] = static_cast<uint8_t>(value & 0xFFUL);
  target[1] = static_cast<uint8_t>((value >> 8U) & 0xFFUL);
  target[2] = static_cast<uint8_t>((value >> 16U) & 0xFFUL);
  target[3] = static_cast<uint8_t>((value >> 24U) & 0xFFUL);
}

inline TrackerFrame encodeTrackerFrame(const TrackerFields& fields) {
  TrackerFrame frame{};
  frame.bytes[0] = kPacketTracker;
  frame.bytes[1] = kTrackerFlags;
  writeLe16(frame.bytes + 2, fields.senderId);
  writeLe16(frame.bytes + 4, fields.destinationId);
  writeLe16(frame.bytes + 6, fields.packetNumber);
  writeLe32(frame.bytes + 8, fields.timestampMs);
  writeLe16(frame.bytes + 12, 0U);  // upstream CRC16/redu field is unused
  frame.bytes[14] = fields.retransmissionCount;
  frame.bytes[15] = fields.batteryDecivolts;
  writeLe32(frame.bytes + 16, static_cast<uint32_t>(fields.latitudeE7));
  writeLe32(frame.bytes + 20, static_cast<uint32_t>(fields.longitudeE7));
  writeLe16(frame.bytes + 24, fields.altitudePlus1000);
  writeLe16(frame.bytes + 26, fields.maxAltitudePlus1000);
  frame.bytes[28] = static_cast<uint8_t>(((fields.fix & 0x03U) << 6U) |
                                         (fields.satellites & 0x3FU));
  return frame;
}

static_assert(sizeof(TrackerFrame) == kTrackerFrameSize,
              "PTR tracker frame must be exactly 29 bytes");

}  // namespace ptr

