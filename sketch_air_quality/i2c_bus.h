#pragma once
#include <stdint.h>

namespace I2cBus {
void restart();
bool ready();
uint32_t generation();
}
