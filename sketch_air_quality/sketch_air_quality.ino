#include "config.h"
#include "connectivity.h"
#include "filtering.h"
#include "mqtt_manager.h"
#include "sensors.h"

// ====== Timing ======
unsigned long lastSampleMs = 0;
unsigned long lastPublishMs = 0;
SensorData latestSample;

void setup() {
  Serial.begin(115200);
  delay(200);

  beginSensors();
  wifiConnect();
  beginMqtt();

  lastSampleMs = millis() - SAMPLE_INTERVAL_MS;    // first sample immediately
  lastPublishMs = millis();                        // publish after 5 full minutes
}

void loop() {
  maintainWiFi();
  maintainMqtt();

  unsigned long now = millis();

  if (now - lastSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSampleMs = now;
    latestSample = sampleSensorsOnce();
    addSample(latestSample);
  }

  if (now - lastPublishMs >= PUBLISH_INTERVAL_MS) {
    lastPublishMs = now;
    Serial.println("===== FILTER + PUBLISH START =====");
    const SensorData filtered = filteredData();
    publishFilteredData(filtered);
    clearAllBuffers();
  }
}
