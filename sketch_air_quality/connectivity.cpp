#include "connectivity.h"
#include <ESP8266WiFi.h>
#include "secrets.h"

void wifiConnect() {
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
}

void maintainWiFi() {
  if (WiFi.status() != WL_CONNECTED) {
    wifiConnect();
  }
}
