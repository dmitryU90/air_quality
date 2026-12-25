#pragma once
#include <math.h>
#include "config.h"

// Only a complete zero pair before the first valid result can be a startup sample.
constexpr bool gasStartupZero(int co2, int tvoc, bool awaitingFirst, uint64_t elapsedMs) {
  return awaitingFirst && co2 == 0 && tvoc == 0 && elapsedMs < CCS811_STARTUP_GRACE_MS;
}

constexpr bool validClimate(float t, float rh) {
  return t >= -40 && t <= 85 && rh >= 0 && rh <= 100;
}
constexpr bool validPressure(float t, float hPa) {
  return t >= -40 && t <= 85 && hPa >= 300 && hPa <= 1100;
}
constexpr bool validGas(int co2, int tvoc) {
  return co2 >= 400 && co2 <= 32768 && tvoc >= 0 && tvoc <= 32768;
}
