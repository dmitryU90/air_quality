#include "../sketch_air_quality/timing.h"
#include "../sketch_air_quality/sensor_validation.h"

constexpr uint64_t rollover = 1ULL << 32;
static_assert(nextDeadline(0, 0, 60000) == 60000);
static_assert(nextDeadline(60000, 59999, 60000) == 60000);
static_assert(nextDeadline(60000, 180005, 60000) == 240000);
static_assert(nextDeadline(rollover - 10, rollover + 20, 60000) == rollover + 59990);
static_assert(freshMeasurement(rollover + 1, rollover - 1));
static_assert(!freshMeasurement(rollover + 360001, rollover));
static_assert(!freshMeasurement(0, 1));
static_assert(backoff(5000, 60000) == 10000);
static_assert(backoff(40000, 60000) == 60000);
static_assert(backoff(240000, 300000) == 300000);
static_assert(validClimate(20, 55));
static_assert(!validClimate(-46.58f, 55));
static_assert(!validClimate(20, -5.81f));
static_assert(!validClimate(NAN, 55));
static_assert(!validClimate(20, INFINITY));
static_assert(validPressure(23, 1013));
static_assert(!validPressure(23, 0));
static_assert(validGas(400, 0));
static_assert(!validGas(0, 0));
static_assert(gasStartupZero(0, 0, true, 60000));
static_assert(gasStartupZero(0, 0, true, 180000));
static_assert(gasStartupZero(0, 0, true, CCS811_STARTUP_GRACE_MS - 1));
static_assert(!gasStartupZero(0, 0, true, CCS811_STARTUP_GRACE_MS));
static_assert(!gasStartupZero(0, 0, false, 120000));
static_assert(!gasStartupZero(0, 1, true, 60000));
static_assert(!gasStartupZero(400, 0, true, 60000));
static_assert(!validGas(65535, 65535));
