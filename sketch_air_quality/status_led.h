#pragma once

#include <stdint.h>

namespace StatusLed {
enum class State { Boot, Sensors, WifiConnecting, WifiLost, MqttConnecting, MqttLost, Running, Halted };
enum class Event { None, Heartbeat, Sampling, Published, PublishFailed };

void begin();
void setState(State state);
void notify(Event event);
void heartbeat();

}
