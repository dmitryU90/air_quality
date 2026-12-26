#include "mqtt_manager.h"
#include "health_monitor.h"
#include "diagnostics.h"
#include "status_led.h"
#include "device_identity.h"
#include "ha_discovery.h"
#include "watchdog.h"
#include <WiFi.h>
#include "secrets.h"

namespace {
WiFiClient transport;
PubSubClient mqtt(transport);
String base, availability, clientId;
Retry connectRetry, publishRetry;
bool configured = false, connectedBefore = false, session = false, discovery = false;
bool subscribed = false;
uint64_t nextDiagnostics = 0;
uint32_t reportedMask = UINT32_MAX;

struct Channel {
  const char* suffix;
  float SensorData::*field;
  unsigned precision;
  SensorId sensor;
  String topic;
  float value = NAN;
  uint64_t timestamp = 0;
  bool dirty = false;
};
Channel channels[] = {
  {"co2",&SensorData::co2,0,CCS}, {"tvoc",&SensorData::tvoc,0,CCS},
  {"humidity",&SensorData::hum,1,SI}, {"temperature",&SensorData::tempSi,2,SI},
  {"dht_humidity",&SensorData::dhtHum,1,DHT_SENSOR}, {"dht_temperature",&SensorData::dhtTemp,2,DHT_SENSOR},
  {"bmp_temperature",&SensorData::bmpTemp,2,BMP}, {"pressure",&SensorData::pressure,1,BMP},
  {"pm1_0",&SensorData::pm1,0,PARTICLES}, {"pm2_5",&SensorData::pm25,0,PARTICLES},
  {"pm10",&SensorData::pm10,0,PARTICLES}
};

void refresh() {
  discovery = true;
  nextDiagnostics = 0;
  for (auto& c : channels) c.dirty = isfinite(c.value);
}

void onMessage(char* topic, byte* data, unsigned length) {
  if (!strcmp(topic,"homeassistant/status") && length == 6 && !memcmp(data,"online",6))
    refresh(); // Publish after mqtt.loop() releases the shared packet buffer.
}

bool connectBroker() {
  if (!configured) configured = mqtt.setBufferSize(MQTT_BUFFER_SIZE);
  if (!configured || !mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASS,
                                  availability.c_str(), 0, true, "offline")) {
    Serial.printf("MQTT connection failed: %d\n", mqtt.state());
    return false;
  }
  if (connectedBefore) ++stats.mqttReconnects;
  connectedBefore = true;
  subscribed = false;
  refresh();
  publishRetry.reset();
  return true;
}

bool announce() {
  if (!subscribed) subscribed = mqtt.subscribe("homeassistant/status");
  if (!subscribed ||
      !mqtt.publish(availability.c_str(), "online", true) ||
      !publishAllDiscovery(mqtt, base, availability)) return false;
  return !DIAGNOSTICS_ENABLED || publishDiagnosticDiscovery(mqtt, base, availability);
}

bool sendReadings() {
  unsigned sent = 0;
  for (auto& c : channels) {
    if (!c.dirty) continue;
    // Never replay a previous window as a fresh measurement after a long outage.
    if (!freshMeasurement(uptimeMs(), c.timestamp)) {
      c.dirty = false;
      continue;
    }
    char text[32];
    if (c.precision) dtostrf(c.value, 0, c.precision, text);
    else snprintf(text, sizeof(text), "%d", int(roundf(c.value)));
    if (!mqtt.publish(c.topic.c_str(), text, false)) {
      Serial.printf("MQTT measurement failed: %s, rc=%d\n", c.suffix, mqtt.state());
      return false;
    }
    c.dirty = false;
    ++sent;
    feedWatchdog();
  }
  if (sent) {
    Serial.printf("MQTT measurements sent: %u/11\n", sent);
    StatusLed::notify(StatusLed::Event::Published);
  }
  return true;
}
}

void beginMqtt() {
  transport.setConnectionTimeout(TCP_CONNECT_MS);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setSocketTimeout(MQTT_SOCKET_TIMEOUT_SEC);
  mqtt.setKeepAlive(MQTT_KEEPALIVE_SEC);
  mqtt.setCallback(onMessage);
  base = mqttBaseTopic();
  availability = base + "/availability";
  clientId = deviceIdentifier();
  for (auto& c : channels) c.topic = base + "/" + c.suffix;
}

void cacheMeasurement(const Measurement& update) {
  for (auto& c : channels) {
    const float v = update.values.*(c.field);
    if (!isfinite(v)) continue;
    c.value = v;
    c.timestamp = update.captured[c.sensor];
    c.dirty = true;
  }
}

bool mqttSessionActive() { return session; }

void maintainMqtt(bool wifi) {
  if (!wifi) {
    if (session) transport.stop();
    session = false;
    connectRetry.reset();
    return;
  }
  if (!session) {
    if (uptimeMs() < connectRetry.at) return;
    if (!connectBroker()) {
      StatusLed::setState(StatusLed::State::MqttLost);
      connectRetry.defer();
      return;
    }
    session = true;
    connectRetry.reset();
  }
  if (!mqtt.loop()) {
    session = false;
    StatusLed::setState(StatusLed::State::MqttLost);
    connectRetry.defer();
    return;
  }
  StatusLed::setState(StatusLed::State::Running);
  const auto now = uptimeMs();
  if (now < publishRetry.at) return;
  if (discovery) discovery = !announce();
  bool ok = sendReadings();
  const uint32_t mask = problems.load();
  if (DIAGNOSTICS_ENABLED && (now >= nextDiagnostics || mask != reportedMask)) {
    if (publishDiagnostics(mqtt, base)) {
      reportedMask = mask;
      nextDiagnostics = now + DIAGNOSTICS_INTERVAL_MS;
    } else ok = false;
  }
  if (discovery || !ok) {
    ++stats.publishErrors;
    publishRetry.defer();
    StatusLed::notify(StatusLed::Event::PublishFailed);
  } else publishRetry.reset();
}
