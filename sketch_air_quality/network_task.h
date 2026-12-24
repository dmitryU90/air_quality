#pragma once
#include "sensor_data.h"
#include "health_monitor.h"
struct Measurement {
  SensorData values;
  uint64_t captured[SENSOR_COUNT];
};
void beginNetwork();
void enqueueMeasurement(const SensorData& values);
