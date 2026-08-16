#include "barometer.h"

#include <Adafruit_BMP085.h>
#include <Adafruit_BMP280.h>
#include <Wire.h>

#include <cmath>

namespace {

Adafruit_BMP280 bmp280(&Wire);
Adafruit_BMP085 bmp180;

constexpr uint32_t kReadIntervalMs = 100;
constexpr uint32_t kFreshReadingMs = 1500;
constexpr uint8_t kCalibrationSampleCount = 24;
constexpr float kFilterAlpha = 0.25F;

}  // namespace

bool PtrBarometer::begin() {
  if (bmp280.begin(0x76) || bmp280.begin(0x77)) {
    type_ = Type::kBmp280;
    bmp280.setSampling(Adafruit_BMP280::MODE_NORMAL,
                       Adafruit_BMP280::SAMPLING_X2,
                       Adafruit_BMP280::SAMPLING_X16,
                       Adafruit_BMP280::FILTER_X4,
                       Adafruit_BMP280::STANDBY_MS_63);
  } else if (bmp180.begin(BMP085_ULTRAHIGHRES, &Wire)) {
    type_ = Type::kBmp180;
  } else {
    type_ = Type::kNone;
    return false;
  }

  Serial.printf("[BARO] detected %s; GPS altitude will calibrate MSL offset\n",
                typeName());
  return true;
}

float PtrBarometer::readPressurePa() {
  if (type_ == Type::kBmp280) {
    return bmp280.readPressure();
  }
  if (type_ == Type::kBmp180) {
    return static_cast<float>(bmp180.readPressure());
  }
  return NAN;
}

void PtrBarometer::service(bool gpsFix, float gpsAltitudeM) {
  const uint32_t now = millis();
  if (type_ == Type::kNone || now - lastReadAt_ < kReadIntervalMs) {
    return;
  }
  lastReadAt_ = now;

  const float pressurePa = readPressurePa();
  if (!isfinite(pressurePa) || pressurePa < 5000.0F ||
      pressurePa > 120000.0F) {
    return;
  }
  lastValidAt_ = now;

  if (!calibrated_ && gpsFix && gpsAltitudeM > -500.0F &&
      gpsAltitudeM < 20000.0F) {
    const float base = 1.0F - gpsAltitudeM / 44330.0F;
    if (base > 0.1F) {
      const double estimatedSeaLevel =
          pressurePa / pow(static_cast<double>(base), 5.255);
      if (estimatedSeaLevel > 80000.0 && estimatedSeaLevel < 120000.0) {
        calibrationPressureSum_ += estimatedSeaLevel;
        ++calibrationSamples_;
        if (calibrationSamples_ >= kCalibrationSampleCount) {
          seaLevelPressurePa_ = static_cast<float>(
              calibrationPressureSum_ / calibrationSamples_);
          calibrated_ = true;
          altitudeInitialized_ = false;
          Serial.printf("[BARO] GPS-calibrated sea-level pressure: %.1f Pa\n",
                        seaLevelPressurePa_);
        }
      }
    }
  }

  const float rawAltitude =
      44330.0F *
      (1.0F - powf(pressurePa / seaLevelPressurePa_, 0.19029495F));
  if (!isfinite(rawAltitude) || rawAltitude < -1000.0F ||
      rawAltitude > 64535.0F) {
    return;
  }

  if (!altitudeInitialized_) {
    altitudeM_ = rawAltitude;
    maxAltitudeM_ = rawAltitude;
    altitudeInitialized_ = true;
  } else {
    altitudeM_ += kFilterAlpha * (rawAltitude - altitudeM_);
    if (altitudeM_ > maxAltitudeM_) {
      maxAltitudeM_ = altitudeM_;
    }
  }
}

bool PtrBarometer::available() const {
  return type_ != Type::kNone && altitudeInitialized_ &&
         millis() - lastValidAt_ <= kFreshReadingMs;
}

float PtrBarometer::altitudeM() const { return altitudeM_; }

float PtrBarometer::maxAltitudeM() const { return maxAltitudeM_; }

PtrBarometer::Type PtrBarometer::type() const { return type_; }

const char* PtrBarometer::typeName() const {
  switch (type_) {
    case Type::kBmp280:
      return "BMP280";
    case Type::kBmp180:
      return "BMP180";
    default:
      return "none";
  }
}

bool PtrBarometer::calibratedToGps() const { return calibrated_; }

