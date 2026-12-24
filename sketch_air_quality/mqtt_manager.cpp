#include "status_led.h"
#include "mqtt_manager.h"
#include "device_identity.h"
#include "ha_discovery.h"
#include "connectivity.h"
#include "config.h"
#include "secrets.h"

namespace {
// Topics
String baseTopic;
String availTopic;

// MQTT client
WiFiClient espClient;
PubSubClient mqtt(espClient);

bool mqttConnect() {
  if (mqtt.connected()) return true;

  String clientId = deviceIdentifier();
  Serial.print("MQTT connecting as ");
  Serial.println(clientId);

  bool ok = mqtt.connect(
    clientId.c_str(),
    MQTT_USER,
    MQTT_PASS,
    availTopic.c_str(),
    0,
    true,
    "offline"
  );

  if (!ok) {
    StatusLed::setState(StatusLed::State::MqttLost);
    Serial.print("MQTT connect failed, rc=");
    Serial.println(mqtt.state());
    return false;
  }

  mqtt.publish(availTopic.c_str(), "online", true);
  publishAllDiscovery(mqtt, baseTopic, availTopic);
  return true;
}

bool publishFloat(const String& topic, float val, uint8_t decimals = 2) {
  char buf[32];
  dtostrf(val, 0, decimals, buf);
  return mqtt.publish(topic.c_str(), buf, false);
}

bool publishInt(const String& topic, int val) {
  char buf[16];
  snprintf(buf, sizeof(buf), "%d", val);
  return mqtt.publish(topic.c_str(), buf, false);
}
} // namespace

void beginMqtt() {
  StatusLed::setState(StatusLed::State::MqttConnecting);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(MQTT_BUFFER_SIZE);

  baseTopic = mqttBaseTopic();
  availTopic = baseTopic + "/availability";
  mqttConnect();
}

void maintainMqtt() {
  if (!mqtt.connected()) {
    StatusLed::setState(StatusLed::State::MqttLost);
    mqttConnect();
  }
  if (mqtt.loop()) StatusLed::setState(StatusLed::State::Running);
  else StatusLed::setState(StatusLed::State::MqttLost);
}

void publishFilteredData(const SensorData& data) {
  if (!mqtt.connected()) {
    Serial.println("MQTT not connected, publish skipped");
    return;
  }

  bool attempted = false;
  bool success = true;
  auto record = [&](bool ok) {
    attempted = true;
    success &= ok;
  };

  if (!isnan(data.co2)) record(publishInt(baseTopic + "/co2", (int)roundf(data.co2)));
  if (!isnan(data.tvoc)) record(publishInt(baseTopic + "/tvoc", (int)roundf(data.tvoc)));

  if (!isnan(data.hum)) record(publishFloat(baseTopic + "/humidity", data.hum, 1));
  if (!isnan(data.tempSi)) record(publishFloat(baseTopic + "/temperature", data.tempSi, 2));

  if (!isnan(data.dhtHum)) record(publishFloat(baseTopic + "/dht_humidity", data.dhtHum, 1));
  if (!isnan(data.dhtTemp)) record(publishFloat(baseTopic + "/dht_temperature", data.dhtTemp, 2));

  if (!isnan(data.bmpTemp)) record(publishFloat(baseTopic + "/bmp_temperature", data.bmpTemp, 2));
  if (!isnan(data.pressure)) record(publishFloat(baseTopic + "/pressure", data.pressure, 1));

  if (!isnan(data.pm1)) record(publishInt(baseTopic + "/pm1_0", (int)roundf(data.pm1)));
  if (!isnan(data.pm25)) record(publishInt(baseTopic + "/pm2_5", (int)roundf(data.pm25)));
  if (!isnan(data.pm10)) record(publishInt(baseTopic + "/pm10", (int)roundf(data.pm10)));

  if (!attempted) return;
  StatusLed::notify(success ? StatusLed::Event::Published : StatusLed::Event::PublishFailed);
  if (!success) {
    Serial.println("MQTT measurement publish failed");
    return;
  }

  Serial.printf("PUBLISHED: CO2=%.0f, TVOC=%.0f, Si_T=%.2f, Si_RH=%.1f, DHT_T=%.2f, DHT_RH=%.1f, BMP_T=%.2f, P=%.1f, PM1=%.0f, PM2.5=%.0f, PM10=%.0f\n",
                data.co2, data.tvoc, data.tempSi, data.hum, data.dhtTemp, data.dhtHum, data.bmpTemp, data.pressure, data.pm1, data.pm25, data.pm10);

  Serial.println("===== FILTER + PUBLISH END =====");
}
