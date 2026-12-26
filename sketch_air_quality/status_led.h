#pragma once

#include <stdint.h>

namespace StatusLed {
enum class State { Boot, Sensors, WifiConnecting, WifiLost, MqttConnecting, MqttLost, Running, Halted };
enum class Event { None, Sampling, Published, PublishFailed };

void begin();
void configure(uint8_t mode, uint8_t percent);
void setState(State state);
void notify(Event event);

}
