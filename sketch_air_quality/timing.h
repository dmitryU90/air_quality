#pragma once
#include "config.h"

// All deadlines use the monotonic 64-bit clock, including after day 49.
constexpr uint64_t nextDeadline(uint64_t deadline, uint64_t now, uint32_t step) {
  return now < deadline ? deadline : deadline + ((now - deadline) / step + 1) * step;
}

constexpr bool freshMeasurement(uint64_t now, uint64_t captured) {
  return now >= captured && now - captured <= PUBLISH_INTERVAL_MS + SAMPLE_INTERVAL_MS;
}

constexpr uint32_t backoff(uint32_t delayMs, uint32_t limit) {
  return delayMs >= limit / 2 ? limit : delayMs * 2;
}
