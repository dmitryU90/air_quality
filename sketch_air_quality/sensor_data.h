#pragma once

#include <math.h>

// Missing readings are excluded independently from each channel's window.
struct SensorData {
  float tempSi = NAN;
  float hum = NAN;
  float dhtTemp = NAN;
  float dhtHum = NAN;
  float bmpTemp = NAN;
  float pressure = NAN;
  float co2 = NAN;
  float tvoc = NAN;
  float pm1 = NAN;
  float pm25 = NAN;
  float pm10 = NAN;
};
