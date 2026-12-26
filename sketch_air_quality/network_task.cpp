#include <Arduino.h>
#include <WiFi.h>
#include "network_task.h"
#include "mqtt_manager.h"
#include "connectivity.h"
#include "watchdog.h"
#include "status_led.h"

namespace {
QueueHandle_t latest;
QueueHandle_t snapshots;
void runNetwork(void*) {
  monitorTask();
  beginWifi();
  beginMqtt();
  uint64_t nextSnapshot = 0;
  for (;;) {
    Measurement update;
    if (xQueueReceive(latest, &update, 0) == pdTRUE) cacheMeasurement(update);
    const bool wifi = maintainWifi();
    maintainMqtt(wifi);
    if (snapshots && uptimeMs() >= nextSnapshot) {
      NetworkSnapshot s;
      s.counters = stats;
      s.wifi = wifi;
      s.mqtt = mqttSessionActive();
      if (wifi) {
        s.rssi = WiFi.RSSI();
        const auto ip = WiFi.localIP();
        snprintf(s.ip, sizeof(s.ip), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
      }
      xQueueOverwrite(snapshots, &s);
      nextSnapshot = uptimeMs() + 2000;
    }
    feedWatchdog();
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}
}

void beginNetwork() {
  if (PANEL_ENABLED) snapshots = xQueueCreate(1, sizeof(NetworkSnapshot));
  latest = xQueueCreate(1, sizeof(Measurement));
  if (!latest || xTaskCreate(runNetwork, "network", 8192, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("Network task allocation failed");
    StatusLed::setState(StatusLed::State::Halted);
  }
}

bool takeNetworkSnapshot(NetworkSnapshot& snapshot) {
  return snapshots && xQueueReceive(snapshots, &snapshot, 0) == pdTRUE;
}

void enqueueMeasurement(const SensorData& values) {
  Measurement update{values, {}};
  for (unsigned i = 0; i < SENSOR_COUNT; ++i) update.captured[i] = health[i].lastSuccess;
  if (latest) xQueueOverwrite(latest, &update);
}
