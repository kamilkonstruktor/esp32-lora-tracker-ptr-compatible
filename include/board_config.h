#pragma once

#include <Arduino.h>

#if defined(PTR_BOARD_HELTEC_WSL_V3)

// Wireless Stick Lite V3 onboard SX1262. These are the radio nets from the
// Heltec schematic, not the generic Arduino SPI aliases in pins_arduino.h.
constexpr int PTR_RADIO_SCK_PIN = 9;
constexpr int PTR_RADIO_MISO_PIN = 11;
constexpr int PTR_RADIO_MOSI_PIN = 10;
constexpr int PTR_RADIO_CS_PIN = 8;
constexpr int PTR_RADIO_IRQ_PIN = 14;   // SX1262 DIO1
constexpr int PTR_RADIO_RST_PIN = 12;
constexpr int PTR_RADIO_BUSY_PIN = 13;

// Receive-only NMEA wiring: GPS TX -> GPIO47. GPS RX is not required.
constexpr int PTR_GPS_RX_PIN = 47;
constexpr int PTR_GPS_TX_PIN = -1;

// Free header pins reserved for an optional BMP180/BMP280.
constexpr int PTR_I2C_SDA_PIN = 41;
constexpr int PTR_I2C_SCL_PIN = 42;

constexpr int PTR_STATUS_LED_PIN = 35;
constexpr bool PTR_STATUS_LED_ACTIVE_HIGH = true;

constexpr int PTR_VBAT_ADC_PIN = 1;
constexpr int PTR_VBAT_ENABLE_PIN = 37;
constexpr bool PTR_VBAT_ENABLE_ACTIVE_LOW = true;

#elif defined(PTR_BOARD_ESP32C3_RA01)

// Pin map given to the user for ESP32-C3 Super Mini Plus + Ra-01.
constexpr int PTR_RADIO_SCK_PIN = 4;
constexpr int PTR_RADIO_MISO_PIN = 5;
constexpr int PTR_RADIO_MOSI_PIN = 6;
constexpr int PTR_RADIO_CS_PIN = 7;
constexpr int PTR_RADIO_IRQ_PIN = 3;    // SX1278 DIO0
constexpr int PTR_RADIO_RST_PIN = 10;

constexpr int PTR_GPS_RX_PIN = 20;
constexpr int PTR_GPS_TX_PIN = -1;

// GPIO2 is a strapping pin; normal I2C pull-ups keep it in the safe state.
constexpr int PTR_I2C_SDA_PIN = 0;
constexpr int PTR_I2C_SCL_PIN = 2;

constexpr int PTR_STATUS_LED_PIN = -1;
constexpr bool PTR_STATUS_LED_ACTIVE_HIGH = true;

#else
#error "Select PTR_BOARD_HELTEC_WSL_V3 or PTR_BOARD_ESP32C3_RA01"
#endif

constexpr uint32_t PTR_GPS_BAUD = 9600;
