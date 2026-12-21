#include "ha_discovery.h"
#include "config.h"
#include "device_identity.h"

namespace {
void publishDiscoverySensor(
  PubSubClient& mqtt,
  const String& availTopic,
  const String& sensorKey,
  const String& name,
  const String& stateTopic,
  const String& unit,
  const String& deviceClass,
  const String& stateClass,
  const String& icon
) {
  String uniq = deviceIdentifier() + "_" + sensorKey;
  String configTopic = String(HA_DISCOVERY_PREFIX) + "/sensor/" + uniq + "/config";

  String payload = "{";
  payload += "\"name\":\"" + name + "\",";
  payload += "\"unique_id\":\"" + uniq + "\",";
  payload += "\"state_topic\":\"" + stateTopic + "\",";
  payload += "\"availability_topic\":\"" + availTopic + "\",";
  payload += "\"payload_available\":\"online\",";
  payload += "\"payload_not_available\":\"offline\",";

  if (unit.length()) payload += "\"unit_of_measurement\":\"" + unit + "\",";
  if (deviceClass.length()) payload += "\"device_class\":\"" + deviceClass + "\",";
  if (stateClass.length()) payload += "\"state_class\":\"" + stateClass + "\",";
  if (icon.length()) payload += "\"icon\":\"" + icon + "\",";

  payload += "\"device\":{";
  payload += "\"identifiers\":[\"" + deviceIdentifier() + "\"],";
  payload += "\"name\":\"" + String(HA_DEVICE_NAME) + "\",";
#if defined(CONFIG_IDF_TARGET_ESP32C6)
  payload += "\"model\":\"ESP32-C6 Air Quality\",";
#else
  payload += "\"model\":\"ESP8266 Air Quality\",";
#endif
  payload += "\"manufacturer\":\"DIY\"";
  payload += "}";
  payload += "}";

  bool ok = mqtt.publish(configTopic.c_str(), payload.c_str(), true);
  Serial.print("DISCOVERY ");
  Serial.print(sensorKey);
  Serial.print(" bytes=");
  Serial.print(payload.length());
  Serial.print(" ok=");
  Serial.println(ok ? "true" : "false");
}
} // namespace

void publishAllDiscovery(PubSubClient& mqtt, const String& baseTopic, const String& availTopic) {
  publishDiscoverySensor(mqtt, availTopic, "co2", "CO2", baseTopic + "/co2", "ppm", "carbon_dioxide", "measurement", "mdi:molecule-co2");
  publishDiscoverySensor(mqtt, availTopic, "tvoc", "TVOC", baseTopic + "/tvoc", "ppb", "volatile_organic_compounds_parts", "measurement", "mdi:air-filter");

  publishDiscoverySensor(mqtt, availTopic, "temp", "Temperature (Si7021)", baseTopic + "/temperature", "°C", "temperature", "measurement", "");
  publishDiscoverySensor(mqtt, availTopic, "hum", "Humidity (Si7021)", baseTopic + "/humidity", "%", "humidity", "measurement", "");

  publishDiscoverySensor(mqtt, availTopic, "dht_temp", "Temperature (DHT21)", baseTopic + "/dht_temperature", "°C", "temperature", "measurement", "");
  publishDiscoverySensor(mqtt, availTopic, "dht_hum", "Humidity (DHT21)", baseTopic + "/dht_humidity", "%", "humidity", "measurement", "");

  publishDiscoverySensor(mqtt, availTopic, "bmp_temp", "Temperature (BMP280)", baseTopic + "/bmp_temperature", "°C", "temperature", "measurement", "");
  publishDiscoverySensor(mqtt, availTopic, "pressure", "Pressure", baseTopic + "/pressure", "hPa", "pressure", "measurement", "mdi:gauge");

  publishDiscoverySensor(mqtt, availTopic, "pm1", "PM1.0", baseTopic + "/pm1_0", "µg/m³", "pm1", "measurement", "mdi:blur");
  publishDiscoverySensor(mqtt, availTopic, "pm25", "PM2.5", baseTopic + "/pm2_5", "µg/m³", "pm25", "measurement", "mdi:blur");
  publishDiscoverySensor(mqtt, availTopic, "pm10", "PM10", baseTopic + "/pm10", "µg/m³", "pm10", "measurement", "mdi:blur");
}
