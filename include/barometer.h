#pragma once

#include <Arduino.h>

class PtrBarometer {
 public:
  enum class Type : uint8_t { kNone, kBmp280, kBmp180 };

  bool begin();
  void service(bool gpsFix, float gpsAltitudeM);
  bool available() const;
  float altitudeM() const;
  float maxAltitudeM() const;
  Type type() const;
  const char* typeName() const;
  bool calibratedToGps() const;

 private:
  float readPressurePa();

  Type type_ = Type::kNone;
  uint32_t lastReadAt_ = 0;
  uint32_t lastValidAt_ = 0;
  float seaLevelPressurePa_ = 101325.0F;
  float altitudeM_ = 0.0F;
  float maxAltitudeM_ = 0.0F;
  bool altitudeInitialized_ = false;
  bool calibrated_ = false;
  uint8_t calibrationSamples_ = 0;
  double calibrationPressureSum_ = 0.0;
};

