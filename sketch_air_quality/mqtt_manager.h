#pragma once
#include "network_task.h"
void beginMqtt();
void maintainMqtt(bool wifi);
bool mqttSessionActive();
void cacheMeasurement(const Measurement& data);
