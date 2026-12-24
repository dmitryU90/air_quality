#include "health_monitor.h"
#include <Arduino.h>

SensorHealth health[SENSOR_COUNT];
std::atomic<uint32_t> problems{0};
NetworkStats stats;

void SensorHealth::fail(const char* reason, bool init) {
  error = reason;
  ++totalErrors;
  ++failures;
  phase = Phase::Degraded;
  if (init || failures >= SENSOR_MAX_ERRORS) {
    phase = Phase::Offline;
    retryAt = uptimeMs() + retryMs;
    retryMs = backoff(retryMs, SENSOR_RETRY_MAX_MS);
  }
  Serial.printf("Sensor %d: %s, failures=%lu\n", int(this - health), reason, (unsigned long)failures);
}

void SensorHealth::success() {
  if (failures) ++recoveries;
  phase = Phase::Online;
  lastSuccess = uptimeMs();
  failures = 0;
  error = nullptr;
  retryMs = SENSOR_RETRY_MIN_MS;
}

void updateProblems(bool busFault) {
  uint32_t flags = busFault ? BUS_FAULT : 0;
  for (unsigned i = 0; i < SENSOR_COUNT; ++i) {
    const auto& h = health[i];
    if (h.phase == Phase::Offline || (h.phase == Phase::Warming && h.failures) ||
        h.failures >= (i == CCS ? 2U : 1U))
      flags |= 2U << i;
  }
  problems.store(flags);
}
