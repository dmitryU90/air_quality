#pragma once
#include "sensor_data.h"
#include <stdint.h>

struct BusDevice {
  uint8_t address;
  bool present;
};
BusDevice busDevice(unsigned id);

void beginSensors();
void startSample();
bool finishSample(SensorData& result);
void maintainSensors();
