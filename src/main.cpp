#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>
#include <TinyGPS++.h>
#include <Wire.h>

#include <cmath>
#include <limits>

#include "board_config.h"
#include "barometer.h"
#include "ptr_protocol.h"

#ifndef PTR_TRACKER_ID
#define PTR_TRACKER_ID 65535
#endif

#ifndef PTR_CHANNEL
#define PTR_CHANNEL 0
#endif

#ifndef PTR_TX_POWER_DBM
#define PTR_TX_POWER_DBM 10
#endif

#ifndef PTR_SYNC_WORD
#define PTR_SYNC_WORD 0x12
#endif

#ifndef PTR_TX_INTERVAL_MS
#define PTR_TX_INTERVAL_MS 2000UL
#endif

static_assert(PTR_TRACKER_ID >= 1 && PTR_TRACKER_ID <= 65535,
              "PTR_TRACKER_ID must be a non-zero 16-bit ID (1..65535)");
static_assert(PTR_TX_POWER_DBM >= -9 && PTR_TX_POWER_DBM <= 22,
              "PTR_TX_POWER_DBM is outside the supported build range");

namespace {

constexpr float kFrequenciesMHz[] = {434.250F, 434.375F, 434.500F,
                                     434.625F};
static_assert(PTR_CHANNEL >= 0 && PTR_CHANNEL < 4,
              "PTR_CHANNEL must be in range 0..3");

constexpr float kBandwidthKHz = 125.0F;
constexpr uint8_t kSpreadingFactor = 8;
constexpr uint8_t kCodingRateDenominator = 5;
constexpr uint16_t kPreambleSymbols = 8;
constexpr uint32_t kGpsFreshnessMs = 3500;
constexpr uint32_t kListenBeforeTalkTimeoutMs = 5000;

SPISettings radioSpiSettings(2000000, MSBFIRST, SPI_MODE0);

#if defined(PTR_BOARD_HELTEC_WSL_V3)
Module radioModule(PTR_RADIO_CS_PIN, PTR_RADIO_IRQ_PIN, PTR_RADIO_RST_PIN,
                   PTR_RADIO_BUSY_PIN, SPI, radioSpiSettings);
SX1262 radio(&radioModule);
#elif defined(PTR_BOARD_ESP32C3_RA01)
Module radioModule(PTR_RADIO_CS_PIN, PTR_RADIO_IRQ_PIN, PTR_RADIO_RST_PIN,
                   RADIOLIB_NC, SPI, radioSpiSettings);
SX1278 radio(&radioModule);
#endif

TinyGPSPlus gps;
PtrBarometer barometer;
uint16_t packetNumber = 0;
uint32_t nextTransmitMs = 0;
int32_t lastLatitudeE7 = 0;
int32_t lastLongitudeE7 = 0;
int32_t lastGpsAltitudeM = 0;
int32_t maxAltitudeM = 0;

template <typename T>
T clampValue(T value, T minimum, T maximum) {
  if (value < minimum) {
    return minimum;
  }
  if (value > maximum) {
    return maximum;
  }
  return value;
}

void setStatusLed(bool enabled) {
  if (PTR_STATUS_LED_PIN < 0) {
    return;
  }
  const bool level = PTR_STATUS_LED_ACTIVE_HIGH ? enabled : !enabled;
  digitalWrite(PTR_STATUS_LED_PIN, level ? HIGH : LOW);
}

void serviceGps() {
  while (Serial1.available() > 0) {
    const char character = static_cast<char>(Serial1.read());
#if defined(PTR_ECHO_NMEA)
    Serial.write(character);
#endif
    gps.encode(character);
  }

  if (gps.location.isUpdated() && gps.location.isValid()) {
    const double latE7 = gps.location.lat() * 10000000.0;
    const double lonE7 = gps.location.lng() * 10000000.0;
    lastLatitudeE7 = static_cast<int32_t>(llround(latE7));
    lastLongitudeE7 = static_cast<int32_t>(llround(lonE7));
  }

  if (gps.altitude.isUpdated() && gps.altitude.isValid()) {
    lastGpsAltitudeM = clampValue<int32_t>(
        static_cast<int32_t>(lround(gps.altitude.meters())), -1000, 64535);
    if (gps.location.isValid() && gps.location.age() <= kGpsFreshnessMs &&
        lastGpsAltitudeM > maxAltitudeM) {
      maxAltitudeM = lastGpsAltitudeM;
    }
  }
}

uint8_t currentFix() {
  return (gps.location.isValid() && gps.location.age() <= kGpsFreshnessMs)
             ? 1U
             : 0U;
}

uint8_t currentSatellites() {
  if (!gps.satellites.isValid() || gps.satellites.age() > kGpsFreshnessMs) {
    return 0U;
  }
  return static_cast<uint8_t>(
      clampValue<uint32_t>(gps.satellites.value(), 0U, 63U));
}

uint16_t encodeAltitude(int32_t altitudeM) {
  const int32_t bounded = clampValue<int32_t>(altitudeM, -1000, 64535);
  return static_cast<uint16_t>(bounded + 1000);
}

int32_t transmittedAltitudeM() {
  if (barometer.available()) {
    return clampValue<int32_t>(static_cast<int32_t>(lroundf(barometer.altitudeM())),
                               -1000, 64535);
  }
  return lastGpsAltitudeM;
}

int32_t transmittedMaxAltitudeM() {
  if (barometer.available()) {
    return clampValue<int32_t>(
        static_cast<int32_t>(lroundf(barometer.maxAltitudeM())), -1000,
        64535);
  }
  return maxAltitudeM;
}

uint8_t readBatteryDecivolts() {
#if defined(PTR_BOARD_HELTEC_WSL_V3)
  pinMode(PTR_VBAT_ENABLE_PIN, OUTPUT);
  digitalWrite(PTR_VBAT_ENABLE_PIN,
               PTR_VBAT_ENABLE_ACTIVE_LOW ? LOW : HIGH);
  delay(3);

  uint32_t millivoltsSum = 0;
  constexpr uint8_t kSamples = 16;
  for (uint8_t i = 0; i < kSamples; ++i) {
    millivoltsSum += analogReadMilliVolts(PTR_VBAT_ADC_PIN);
    delayMicroseconds(200);
  }

  pinMode(PTR_VBAT_ENABLE_PIN, INPUT);
  const float batteryVolts =
      (static_cast<float>(millivoltsSum) / kSamples) * 4.9F / 1000.0F;
  const long decivolts = lroundf(batteryVolts * 10.0F);
  return static_cast<uint8_t>(clampValue<long>(decivolts, 0L, 255L));
#else
  return 0U;
#endif
}

void printFrameHex(const ptr::TrackerFrame& frame) {
  for (size_t i = 0; i < ptr::kTrackerFrameSize; ++i) {
    if (frame.bytes[i] < 0x10U) {
      Serial.print('0');
    }
    Serial.print(frame.bytes[i], HEX);
  }
}

bool waitForClearChannel() {
#if defined(PTR_BOARD_ESP32C3_RA01)
  // The user's Ra-01 carrier does not expose DIO1. SX127x CAD in RadioLib
  // consults DIO1 for preamble detection, so skip CAD on this hardware.
  return true;
#else
  const uint32_t startedAt = millis();
  while (millis() - startedAt < kListenBeforeTalkTimeoutMs) {
    serviceGps();
    const int16_t state = radio.scanChannel();
    if (state == RADIOLIB_CHANNEL_FREE) {
      return true;
    }
    if (state != RADIOLIB_PREAMBLE_DETECTED) {
      // A CAD error must not permanently silence a recovery tracker.
      Serial.printf("[LBT] CAD code %d; transmitting anyway\n", state);
      return false;
    }
    delay(static_cast<uint32_t>(random(5, 40)));
  }
  Serial.println("[LBT] channel busy for 5 s; upstream behavior sends anyway");
  return false;
#endif
}

ptr::TrackerFrame makeTrackerFrame(uint32_t timestampMs) {
  const ptr::TrackerFields fields{
      .senderId = static_cast<uint16_t>(PTR_TRACKER_ID),
      .destinationId = 0U,
      .packetNumber = packetNumber++,
      .timestampMs = timestampMs,
      .retransmissionCount = 0U,
      .batteryDecivolts = readBatteryDecivolts(),
      .latitudeE7 = lastLatitudeE7,
      .longitudeE7 = lastLongitudeE7,
      .altitudePlus1000 = encodeAltitude(transmittedAltitudeM()),
      .maxAltitudePlus1000 = encodeAltitude(transmittedMaxAltitudeM()),
      .fix = currentFix(),
      .satellites = currentSatellites(),
  };
  return ptr::encodeTrackerFrame(fields);
}

bool initializeRadio() {
  pinMode(PTR_RADIO_CS_PIN, OUTPUT);
  digitalWrite(PTR_RADIO_CS_PIN, HIGH);
  SPI.begin(PTR_RADIO_SCK_PIN, PTR_RADIO_MISO_PIN, PTR_RADIO_MOSI_PIN,
            PTR_RADIO_CS_PIN);

#if defined(PTR_BOARD_HELTEC_WSL_V3)
  int16_t state = radio.begin(
      kFrequenciesMHz[PTR_CHANNEL], kBandwidthKHz, kSpreadingFactor,
      kCodingRateDenominator, PTR_SYNC_WORD, PTR_TX_POWER_DBM,
      kPreambleSymbols, 1.8F, false);
  if (state == RADIOLIB_ERR_NONE && PTR_TX_POWER_DBM > 10) {
    state = radio.setCurrentLimit(140.0F);
  }
#elif defined(PTR_BOARD_ESP32C3_RA01)
  const int16_t state = radio.begin(
      kFrequenciesMHz[PTR_CHANNEL], kBandwidthKHz, kSpreadingFactor,
      kCodingRateDenominator, PTR_SYNC_WORD, PTR_TX_POWER_DBM,
      kPreambleSymbols, 0U);
#endif

  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("[RADIO] initialization failed: %d\n", state);
    return false;
  }

  Serial.printf(
      "[RADIO] %.3f MHz, BW125, SF8, CR4/5, sync=0x%02X, preamble=8, "
      "power=%d dBm\n",
      kFrequenciesMHz[PTR_CHANNEL], PTR_SYNC_WORD, PTR_TX_POWER_DBM);
  return true;
}

void transmitTrackerFrame() {
  serviceGps();
  const uint32_t timestampMs = millis();
  // RadioLib 6.6.0 takes a mutable pointer even though it does not alter the
  // payload, so keep this local frame non-const.
  ptr::TrackerFrame frame = makeTrackerFrame(timestampMs);

  waitForClearChannel();
  setStatusLed(true);
  const int16_t state = radio.transmit(frame.bytes, ptr::kTrackerFrameSize);
  setStatusLed(false);

  Serial.printf(
      "[TX] result=%d len=%u gpsChars=%lu gpsCksum=%lu/%lu fix=%u "
      "sats=%u alt=%ldm source=%s frame=",
                state, static_cast<unsigned>(ptr::kTrackerFrameSize),
                static_cast<unsigned long>(gps.charsProcessed()),
                static_cast<unsigned long>(gps.passedChecksum()),
                static_cast<unsigned long>(gps.failedChecksum()),
                currentFix(), currentSatellites(),
                static_cast<long>(transmittedAltitudeM()),
                barometer.available() ? barometer.typeName() : "GPS");
  printFrameHex(frame);
  Serial.println();
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(250);
  Serial.println("\nPTR ESP32 tracker starting");

#if PTR_TRACKER_ID == 65535
  Serial.println(
      "[CONFIG] WARNING: tracker ID 65535 is the unassigned default; "
      "choose a unique ID before shared or event use");
#endif

  if (PTR_STATUS_LED_PIN >= 0) {
    pinMode(PTR_STATUS_LED_PIN, OUTPUT);
    setStatusLed(false);
  }

  Serial1.begin(PTR_GPS_BAUD, SERIAL_8N1, PTR_GPS_RX_PIN, PTR_GPS_TX_PIN);
  Serial.printf("[GPS] NMEA 9600 8N1, ESP RX=%d (GPS TX), ESP TX disabled\n",
                PTR_GPS_RX_PIN);

  Wire.begin(PTR_I2C_SDA_PIN, PTR_I2C_SCL_PIN);
  if (!barometer.begin()) {
    Serial.printf("[BARO] no BMP280/BMP180 on SDA=%d SCL=%d; using GPS\n",
                  PTR_I2C_SDA_PIN, PTR_I2C_SCL_PIN);
  }

  randomSeed(static_cast<uint32_t>(esp_random()));
  if (!initializeRadio()) {
    while (true) {
      setStatusLed(true);
      delay(100);
      setStatusLed(false);
      delay(900);
    }
  }

  nextTransmitMs = millis() + 500U;
}

void loop() {
  serviceGps();
  barometer.service(currentFix() != 0U,
                    static_cast<float>(lastGpsAltitudeM));
  const uint32_t now = millis();
  if (static_cast<int32_t>(now - nextTransmitMs) >= 0) {
    transmitTrackerFrame();
    do {
      nextTransmitMs += PTR_TX_INTERVAL_MS;
    } while (static_cast<int32_t>(millis() - nextTransmitMs) >= 0);
  }
  delay(1);
}
