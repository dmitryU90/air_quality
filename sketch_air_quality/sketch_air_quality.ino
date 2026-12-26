#include "config.h"
#include "filtering.h"
#include "sensors.h"
#include "status_led.h"
#include "network_task.h"
#include "health_monitor.h"
#include "watchdog.h"
#include "panel.h"

uint64_t nextSample, nextPublish;
SensorData latestSample;

void setup() {
  Serial.begin(115200);
  if (PANEL_ENABLED) Panel::loadPreferences();
  StatusLed::begin();
  delay(200);
  beginWatchdog();
  StatusLed::setState(StatusLed::State::Sensors);
  if (!diagnosticBoot()) {
    beginSensors();
    if (PANEL_ENABLED) Panel::begin();
  } else {
    problems.store(0x7e);
    Serial.println("Diagnostic boot: sensors suspended until manual reset");
  }
  beginNetwork();
  nextSample = uptimeMs();
  nextPublish = nextSample + PUBLISH_INTERVAL_MS;
}

void loop() {
  feedWatchdog();
  if (!diagnosticBoot()) {
    if (finishSample(latestSample)) {
      addSample(latestSample);
      if (PANEL_ENABLED) Panel::record(latestSample, false);
    }
    maintainSensors();
    const auto now = uptimeMs();
    // Close the old window before taking the first reading of the next one.
    if (now >= nextPublish) {
      const auto window = filteredData();
      enqueueMeasurement(window);
      if (PANEL_ENABLED) Panel::record(window, true);
      Serial.printf("Loop stack min=%u\n", unsigned(uxTaskGetStackHighWaterMark(nullptr)));
      clearAllBuffers();
      nextPublish = nextDeadline(nextPublish, now, PUBLISH_INTERVAL_MS);
    }
    if (now >= nextSample) {
      nextSample = nextDeadline(nextSample, now, SAMPLE_INTERVAL_MS);
      StatusLed::notify(StatusLed::Event::Sampling);
      startSample();
    }
    if (PANEL_ENABLED) Panel::tick();
  }
  delay(5);
}
