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
constexpr uint32_t LED_HEARTBEAT_INTERVAL_MS = 10000;
constexpr uint32_t LED_HEARTBEAT_DURATION_MS = 100;
