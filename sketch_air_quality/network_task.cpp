#include <Arduino.h>
#include "network_task.h"
#include "mqtt_manager.h"
#include "connectivity.h"
#include "watchdog.h"
#include "status_led.h"

namespace {
QueueHandle_t latest;
void runNetwork(void*) {
  monitorTask();
  beginWifi();
  beginMqtt();
  for (;;) {
    Measurement update;
    if (xQueueReceive(latest, &update, 0) == pdTRUE) cacheMeasurement(update);
    maintainMqtt(maintainWifi());
    feedWatchdog();
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}
}

void beginNetwork() {
  latest = xQueueCreate(1, sizeof(Measurement));
  if (!latest || xTaskCreate(runNetwork, "network", 8192, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("Network task allocation failed");
    StatusLed::setState(StatusLed::State::Halted);
  }
}

void enqueueMeasurement(const SensorData& values) {
  Measurement update{values, {}};
  for (unsigned i = 0; i < SENSOR_COUNT; ++i) update.captured[i] = health[i].lastSuccess;
  if (latest) xQueueOverwrite(latest, &update);
}
