#include "connectivity.h"
#include "status_led.h"
#include "secrets.h"

void wifiConnect() {
  static bool connectedBefore = false;
  StatusLed::setState(connectedBefore ? StatusLed::State::WifiLost : StatusLed::State::WifiConnecting);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi connected, IP: ");
  Serial.println(WiFi.localIP());
  connectedBefore = true;
  StatusLed::setState(StatusLed::State::MqttConnecting);
}

void maintainWiFi() {
  if (WiFi.status() != WL_CONNECTED) {
    wifiConnect();
  }
}
