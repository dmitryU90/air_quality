#pragma once

#include <Arduino.h>

#if defined(ESP8266)
// ESP8266 NodeMCU 0.9 GPIO numbers
constexpr int I2C_SDA_PIN = 2;
constexpr int I2C_SCL_PIN = 14;
constexpr int PMS_RX_PIN = 12;
constexpr int PMS_TX_PIN = 13;
constexpr int DHT_PIN = 5;
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
// ESP32-C6 N4, dual USB-C board with CH343. Leave UART0 for Serial.
constexpr int I2C_SDA_PIN = 23;
constexpr int I2C_SCL_PIN = 22;
constexpr int PMS_RX_PIN = 20;
constexpr int PMS_TX_PIN = 21;
constexpr int DHT_PIN = 3;

// Reserved only. No button handling yet.
constexpr int BUTTON_UP_PIN = 6;
constexpr int BUTTON_DOWN_PIN = 7;
constexpr int BUTTON_OK_PIN = 0;
constexpr int BUTTON_BACK_PIN = 1;
#else
#error "Select ESP8266 NodeMCU 0.9 or ESP32C6 Dev Module"
#endif
