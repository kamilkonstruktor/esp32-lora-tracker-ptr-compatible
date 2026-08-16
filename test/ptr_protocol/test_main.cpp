#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "ptr_protocol.h"

int main() {
  const ptr::TrackerFields fields{
      .senderId = 0x1234,
      .destinationId = 0x5678,
      .packetNumber = 0x9ABC,
      .timestampMs = 0x12345678UL,
      .retransmissionCount = 1,
      .batteryDecivolts = 42,
      .latitudeE7 = static_cast<int32_t>(0x89ABCDEFUL),
      .longitudeE7 = static_cast<int32_t>(0x10203040UL),
      .altitudePlus1000 = 0x1357,
      .maxAltitudePlus1000 = 0x2468,
      .fix = 2,
      .satellites = 17,
  };

  const ptr::TrackerFrame frame = ptr::encodeTrackerFrame(fields);
  const uint8_t expected[ptr::kTrackerFrameSize] = {
      0x03, 0x04, 0x34, 0x12, 0x78, 0x56, 0xBC, 0x9A, 0x78, 0x56,
      0x34, 0x12, 0x00, 0x00, 0x01, 0x2A, 0xEF, 0xCD, 0xAB, 0x89,
      0x40, 0x30, 0x20, 0x10, 0x57, 0x13, 0x68, 0x24, 0x91,
  };

  for (size_t i = 0; i < ptr::kTrackerFrameSize; ++i) {
    assert(frame.bytes[i] == expected[i]);
  }
  puts("PTR 29-byte golden vector: OK");
  return 0;
}

