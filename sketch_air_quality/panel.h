#pragma once
#include "sensor_data.h"

namespace Panel {
void loadPreferences();
void begin();
void record(const SensorData& data, bool filtered);
void tick();
}
