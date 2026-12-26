#pragma once

#include <stdint.h>

// Keep the original MQTT namespace and HA identifiers across board swaps.
constexpr char DEVICE_NAME[] = "air_quality";
constexpr char HA_DISCOVERY_PREFIX[] = "homeassistant";

// Build with -DAIR_QUALITY_TEST=1 for a separate MQTT and HA device.
#ifndef AIR_QUALITY_TEST
#define AIR_QUALITY_TEST 0
#endif

#if AIR_QUALITY_TEST
constexpr char DEVICE_ID[] = "0023E504_TEST";
constexpr char HA_DEVICE_NAME[] = "air_quality_test";
#else
constexpr char DEVICE_ID[] = "0023E504";
static constexpr auto& HA_DEVICE_NAME = DEVICE_NAME;
#endif

constexpr unsigned long SAMPLE_INTERVAL_MS  = 60000UL;   // 1 min
constexpr unsigned long PUBLISH_INTERVAL_MS = 300000UL;  // 5 min
constexpr uint16_t MQTT_BUFFER_SIZE = 1024;

constexpr bool STATUS_LED_ENABLED = true;
constexpr uint8_t LED_BRIGHTNESS_NORMAL = 12;
constexpr uint8_t LED_BRIGHTNESS_STARTUP = 25;
constexpr uint8_t LED_BRIGHTNESS_WARNING = 38;
constexpr uint8_t LED_BRIGHTNESS_ERROR = 64;

constexpr uint32_t RETRY_MIN_MS = 5000;
constexpr uint32_t RETRY_MAX_MS = 60000;
constexpr uint32_t WIFI_CONNECT_MS = 15000;
constexpr uint16_t MQTT_SOCKET_TIMEOUT_SEC = 3;
constexpr uint32_t TCP_CONNECT_MS = 3000;
constexpr uint16_t MQTT_KEEPALIVE_SEC = 30;
constexpr uint8_t SENSOR_MAX_ERRORS = 3;
constexpr uint32_t SENSOR_RETRY_MIN_MS = 60000;
constexpr uint32_t SENSOR_RETRY_MAX_MS = 300000;
constexpr uint32_t PMS_TIMEOUT_MS = 1000;
constexpr uint32_t CCS811_STARTUP_GRACE_MS = 20UL * 60 * 1000;
constexpr uint16_t I2C_TIMEOUT_MS = 50;
constexpr uint32_t SENSOR_EXPIRE_AFTER_SEC = 900;
constexpr bool DIAGNOSTICS_ENABLED = true;
constexpr uint32_t DIAGNOSTICS_INTERVAL_MS = 300000;
constexpr bool WATCHDOG_ENABLED = true;
constexpr uint32_t WATCHDOG_TIMEOUT_SEC = 30;
constexpr char FIRMWARE_VERSION[] = "2.4.0";
constexpr bool PANEL_ENABLED = true;
constexpr bool OLED_USE_SSD1306 = false; // Default test driver: SH1106
constexpr uint32_t OLED_CHECK_MS = 60000;
