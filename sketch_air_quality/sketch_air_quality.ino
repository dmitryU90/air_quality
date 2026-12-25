#include "config.h"
#include "filtering.h"
#include "sensors.h"
#include "status_led.h"
#include "network_task.h"
#include "health_monitor.h"
#include "watchdog.h"

uint64_t nextSample, nextPublish;
SensorData latestSample;

void setup() {
  Serial.begin(115200);
  StatusLed::begin();
  delay(200);
  beginWatchdog();
  StatusLed::setState(StatusLed::State::Sensors);
  if (!diagnosticBoot()) beginSensors();
  else {
    problems.store(0x7e);
    Serial.println("Diagnostic boot: sensors suspended until manual reset");
  }
  beginNetwork();
  nextSample = uptimeMs();
  nextPublish = nextSample + PUBLISH_INTERVAL_MS;
}

void loop() {
  feedWatchdog();
  StatusLed::heartbeat();
  if (!diagnosticBoot()) {
    if (finishSample(latestSample)) addSample(latestSample);
    maintainSensors();
    const auto now = uptimeMs();
    // Close the old window before taking the first reading of the next one.
    if (now >= nextPublish) {
      enqueueMeasurement(filteredData());
      Serial.printf("Loop stack min=%u\n", unsigned(uxTaskGetStackHighWaterMark(nullptr)));
      clearAllBuffers();
      nextPublish = nextDeadline(nextPublish, now, PUBLISH_INTERVAL_MS);
    }
    if (now >= nextSample) {
      nextSample = nextDeadline(nextSample, now, SAMPLE_INTERVAL_MS);
      StatusLed::notify(StatusLed::Event::Sampling);
      startSample();
    }
  }
  delay(5);
}
