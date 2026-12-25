#include <Arduino.h>
#include <esp_task_wdt.h>
#include "watchdog.h"
#include "health_monitor.h"

namespace {
RTC_NOINIT_ATTR uint32_t marker;
RTC_NOINIT_ATTR uint32_t crashes;
constexpr uint32_t magic = 0x41515744;
bool safe = false;
bool active = false;
TaskHandle_t mainTask;
}

bool diagnosticBoot() { return safe; }

void beginWatchdog() {
  mainTask = xTaskGetCurrentTaskHandle();
  const auto reason = esp_reset_reason();
  const bool crash = reason == ESP_RST_TASK_WDT || reason == ESP_RST_INT_WDT ||
                     reason == ESP_RST_WDT || reason == ESP_RST_PANIC;
  if (!crash || marker != magic) crashes = 0;
  marker = magic;
  if (crash) ++crashes;
  safe = crashes >= 3;
  Serial.printf("Reset=%d, crash streak=%u, diagnostic=%d\n", int(reason), unsigned(crashes), safe);
  if (!WATCHDOG_ENABLED) return;
  esp_task_wdt_config_t cfg = {};
  cfg.timeout_ms = WATCHDOG_TIMEOUT_SEC * 1000;
  cfg.trigger_panic = true;
  cfg.idle_core_mask = 1;
  esp_err_t result = esp_task_wdt_reconfigure(&cfg);
  if (result == ESP_ERR_INVALID_STATE) result = esp_task_wdt_init(&cfg);
  active = result == ESP_OK;
  if (!active) Serial.printf("WDT setup: %s\n", esp_err_to_name(result));
  monitorTask();
}

void monitorTask() {
  if (active && esp_task_wdt_status(nullptr) != ESP_OK && esp_task_wdt_add(nullptr) != ESP_OK)
    Serial.println("WDT subscription failed");
}

void feedWatchdog() {
  if (xTaskGetCurrentTaskHandle() == mainTask && uptimeMs() >= 300000 && crashes) crashes = 0;
  if (active) esp_task_wdt_reset();
}
