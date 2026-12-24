#pragma once

#include "sensor_data.h"

void beginMqtt();
void maintainMqtt();
void publishFilteredData(const SensorData& data);
