#include "connectivity.h"
#include "health_monitor.h"
#include "status_led.h"
#include <WiFi.h>
#include "secrets.h"

namespace {
Retry retry;
bool online = false, everOnline = false, connecting = false;
uint64_t deadline = 0;
std::atomic<int> reason{-1};
}

void beginWifi() {
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    reason.store(info.wifi_sta_disconnected.reason);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
}

bool maintainWifi() {
  const int last = reason.exchange(-1);
  if (last >= 0) Serial.printf("WiFi disconnect reason=%d\n", last);
  if (WiFi.status() == WL_CONNECTED && uint32_t(WiFi.localIP()) != 0) {
    if (!online) {
      if (everOnline) ++stats.wifiReconnects;
      online = everOnline = true;
      connecting = false;
      retry.reset();
      Serial.println("WiFi connected");
      StatusLed::setState(StatusLed::State::MqttConnecting);
    }
    return true;
  }
  online = false;
  StatusLed::setState(everOnline ? StatusLed::State::WifiLost : StatusLed::State::WifiConnecting);
  const auto now = uptimeMs();
  if (connecting && now >= deadline) {
    WiFi.disconnect();
    connecting = false;
    retry.defer();
  }
  if (!connecting && now >= retry.at) {
    Serial.println("WiFi connecting");
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    connecting = true;
    deadline = now + WIFI_CONNECT_MS;
  }
  return false;
}
