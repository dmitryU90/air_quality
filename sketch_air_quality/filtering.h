#pragma once

#include "sensor_data.h"

void addSample(const SensorData& sample);
SensorData filteredData();
void clearAllBuffers();
