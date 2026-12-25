#pragma once
#include <atomic>
#include <esp_timer.h>
#include "timing.h"
#include "config.h"

inline uint64_t uptimeMs() { return esp_timer_get_time() / 1000; }
enum SensorId { CCS, SI, BMP, DHT_SENSOR, PARTICLES, SENSOR_COUNT };
enum class Phase { Initializing, Warming, Online, Degraded, Offline, Recovering };
struct SensorHealth {
  Phase phase = Phase::Initializing;
  uint64_t lastSuccess = 0, lastAttempt = 0, retryAt = 0;
  uint32_t failures = 0, totalErrors = 0, recoveries = 0, retryMs = SENSOR_RETRY_MIN_MS;
  const char* error = nullptr;
  bool ready() const { return phase == Phase::Online || phase == Phase::Degraded || phase == Phase::Warming; }
  void fail(const char* reason, bool init = false);
  void success();
};

// Only the sampling task mutates sensor records. Other tasks read the atomic snapshot.
extern SensorHealth health[SENSOR_COUNT];
extern std::atomic<uint32_t> problems;
constexpr uint32_t BUS_FAULT = 1U << 6;
void updateProblems(bool busFault);

struct NetworkStats {
  uint32_t wifiReconnects = 0, mqttReconnects = 0, publishErrors = 0;
};
extern NetworkStats stats; // network task only
struct Retry {
  uint64_t at = 0;
  uint32_t interval = RETRY_MIN_MS;
  void defer() {
    at = uptimeMs() + interval;
    interval = backoff(interval, RETRY_MAX_MS);
  }
  void reset() { at = 0; interval = RETRY_MIN_MS; }
};
