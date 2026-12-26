#include "i2c_bus.h"
#include "board_pins.h"
#include "config.h"
#include <Wire.h>

namespace I2cBus {
static bool active;
static uint32_t epoch;

void restart() {
  if (active) Wire.end();
  active = Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  if (active) Wire.setTimeOut(I2C_TIMEOUT_MS);
  ++epoch;
}

bool ready() { return active; }
uint32_t generation() { return epoch; }
}
