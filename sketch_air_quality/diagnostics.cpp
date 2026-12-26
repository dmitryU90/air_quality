#include "diagnostics.h"
#include "health_monitor.h"
#include "device_identity.h"
#include "watchdog.h"
#include <WiFi.h>
#include <esp_system.h>

namespace {
struct Metric { const char* key; const char* name; const char* unit; };
constexpr Metric metrics[] = {
  {"uptime","Uptime","h"}, {"rssi","Wi-Fi RSSI","dBm"},
  {"heap_free","Free Heap","KiB"}, {"heap_min","Minimum Free Heap","KiB"},
  {"heap_largest","Largest Free Block","KiB"}, {"reset_reason","Reset Reason",""},
  {"wifi_reconnects","Wi-Fi Reconnect Count",""}, {"mqtt_reconnects","MQTT Reconnect Count",""},
  {"publish_errors","MQTT Publish Errors",""}, {"firmware","Firmware Version",""},
  {"ccs811_problem","CCS811 Problem",nullptr}, {"si7021_problem","Si7021 Problem",nullptr},
  {"bmp280_problem","BMP280 Problem",nullptr}, {"dht21_problem","DHT21 Problem",nullptr},
  {"pms_problem","PMS Problem",nullptr}, {"i2c_problem","I2C Bus Problem",nullptr}
};

}

const char* resetName() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power_on";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "panic";
    case ESP_RST_TASK_WDT: return "task_watchdog";
    case ESP_RST_INT_WDT: return "interrupt_watchdog";
    case ESP_RST_WDT: return "watchdog";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_EXT: return "external";
    default: return "other";
  }
}

bool publishDiagnosticDiscovery(PubSubClient& mqtt, const String& base, const String& availability) {
  const String device = deviceIdentifier();
  for (const auto& m : metrics) {
    const bool binary = !m.unit;
    const String id = device + "_diag_" + m.key;
    const String topic = String(HA_DISCOVERY_PREFIX) + (binary ? "/binary_sensor/" : "/sensor/") + id + "/config";
    char body[768];
    const int len = snprintf(body, sizeof(body),
      "{\"name\":\"%s\",\"unique_id\":\"%s\",\"entity_category\":\"diagnostic\","
      "\"state_topic\":\"%s/diagnostics\",\"availability_topic\":\"%s\","
      "\"value_template\":\"{{ value_json.%s }}\",\"expire_after\":%u,"
      "%s%s%s\"device\":{\"identifiers\":[\"%s\"],\"name\":\"%s\"}}",
      m.name, id.c_str(), base.c_str(), availability.c_str(), m.key, unsigned(SENSOR_EXPIRE_AFTER_SEC),
      binary ? "\"device_class\":\"problem\"," : (*m.unit ? "\"unit_of_measurement\":\"" : ""),
      binary ? "" : m.unit, !binary && *m.unit ? "\"," : "", device.c_str(), HA_DEVICE_NAME);
    if (len < 0 || size_t(len) >= sizeof(body) || !mqtt.publish(topic.c_str(), body, true)) return false;
    feedWatchdog();
  }
  return true;
}

bool publishDiagnostics(PubSubClient& mqtt, const String& base) {
  const uint32_t mask = problems.load();
  auto flag = [mask](unsigned bit) { return mask & (1U << bit) ? "ON" : "OFF"; };
  char body[768];
  const int len = snprintf(body, sizeof(body),
    "{\"uptime\":%.3f,\"rssi\":%d,\"heap_free\":%u,\"heap_min\":%u,\"heap_largest\":%u,"
    "\"reset_reason\":\"%s\",\"wifi_reconnects\":%u,\"mqtt_reconnects\":%u,"
    "\"publish_errors\":%u,\"firmware\":\"%s\",\"diagnostic_boot\":%s,"
    "\"ccs811_problem\":\"%s\",\"si7021_problem\":\"%s\",\"bmp280_problem\":\"%s\","
    "\"dht21_problem\":\"%s\",\"pms_problem\":\"%s\",\"i2c_problem\":\"%s\"}",
    uptimeMs()/3600000.0, int(WiFi.RSSI()), unsigned(ESP.getFreeHeap()/1024),
    unsigned(ESP.getMinFreeHeap()/1024), unsigned(ESP.getMaxAllocHeap()/1024),
    resetName(), unsigned(stats.wifiReconnects), unsigned(stats.mqttReconnects),
    unsigned(stats.publishErrors), FIRMWARE_VERSION, diagnosticBoot() ? "true" : "false",
    flag(1),flag(2),flag(3),flag(4),flag(5),flag(6));
  Serial.printf("Diagnostics: heap=%u, network stack min=%u\n", unsigned(ESP.getFreeHeap()),
                unsigned(uxTaskGetStackHighWaterMark(nullptr)));
  return len > 0 && size_t(len) < sizeof(body) && mqtt.publish((base + "/diagnostics").c_str(), body, false);
}
