#pragma once
#include "network_task.h"
void beginMqtt();
void maintainMqtt(bool wifi);
void cacheMeasurement(const Measurement& data);
