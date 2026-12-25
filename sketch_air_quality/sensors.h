#pragma once
#include "sensor_data.h"

void beginSensors();
void startSample();
bool finishSample(SensorData& result);
void maintainSensors();
