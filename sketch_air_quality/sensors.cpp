#include "sensors.h"
#include "board_pins.h"
#include "health_monitor.h"
#include "sensor_validation.h"
#include <Wire.h>
#include "i2c_bus.h"
#include <HardwareSerial.h>
#include "SparkFunCCS811.h"
#include "SparkFun_Si7021_Breakout_Library.h"
#include "Adafruit_BMP280.h"
#include "PMS.h"
#include <DHT.h>

namespace {
constexpr uint8_t addresses[] = {0x5A, 0x40, 0x76};
bool detected[BMP + 1] = {};
CCS811 gas(addresses[CCS]);
Weather climate;
Adafruit_BMP280 bmp;
DHT dht(DHT_PIN, DHT21);
PMS pms(Serial1);
PMS::DATA frame;
SensorData current;
bool busFault = false, pending = false, waiting = false;
uint64_t nextBusCheck = 0, deadline = 0, gasReadyAt = 0;
uint64_t pmsReadyAt = 0, gasDeadline = 0, gasNextPoll = 0;
bool gasPending = false;
uint64_t gasStartedAt = 0;
bool gasAwaitingFirst = false;

bool readGasBytes(uint8_t reg, uint8_t* bytes, size_t count);

bool probe(unsigned id) {
  if (!I2cBus::ready()) return false;
  if (id == CCS) {
    uint8_t chip;
    return readGasBytes(CSS811_HW_ID, &chip, 1) && chip == 0x81;
  }
  Wire.beginTransmission(addresses[id]);
  return Wire.endTransmission() == 0;
}

// SparkFun 2.0.1 multiReadRegister can report success on a short read.
bool readGasBytes(uint8_t reg, uint8_t* bytes, size_t count) {
  Wire.beginTransmission(addresses[CCS]);
  Wire.write(reg);
  if (Wire.endTransmission() != 0 || Wire.requestFrom(addresses[CCS], count) != count)
    return false;
  for (size_t i = 0; i < count; ++i) {
    int value = Wire.read();
    if (value < 0) return false;
    bytes[i] = value;
  }
  return true;
}

void pollGas() {
  auto& h = health[CCS];
  const auto now = uptimeMs();
  if (!gasPending || now < gasNextPoll) return;
  gasPending = false;
  uint8_t status;
  if (!readGasBytes(CSS811_STATUS, &status, 1)) {
    h.fail("CCS811 status I2C read failed");
    return;
  }
  if (status & 1) {
    uint8_t code = 0;
    const bool readOk = readGasBytes(CSS811_ERROR_ID, &code, 1);
    Serial.printf("CCS811 STATUS=0x%02X ERROR_ID=0x%02X read=%d\n", status, code, readOk);
    h.fail("CCS811 device error");
    return;
  }
  if (!(status & 0x08)) {
    if (now < gasDeadline) {
      gasPending = true;
      gasNextPoll = now + 500;
    } else {
      Serial.printf("CCS811 DATA_READY timeout STATUS=0x%02X\n", status);
      h.fail("CCS811 not ready");
    }
    return;
  }
  uint8_t data[4];
  if (!readGasBytes(CSS811_ALG_RESULT_DATA, data, sizeof(data))) {
    h.fail("CCS811 short read");
    return;
  }
  const int co2 = (data[0] << 8) | data[1];
  const int tvoc = (data[2] << 8) | data[3];
  if (gasStartupZero(co2, tvoc, gasAwaitingFirst, now - gasStartedAt)) {
    Serial.printf("CCS811 warming: eCO2=0 TVOC=0, elapsed=%us STATUS=0x%02X\n",
                  unsigned((now - gasStartedAt) / 1000), status);
    return; // Keep both fields NaN, without resetting the sensor or its timer.
  }
  if (!validGas(co2, tvoc)) {
    Serial.printf("CCS811 rejected eCO2=%d TVOC=%d\n", co2, tvoc);
    h.fail("CCS811 invalid result");
    return;
  }
  if (gasAwaitingFirst) {
    Serial.printf("CCS811 first valid reading after %us: eCO2=%d TVOC=%d\n",
                  unsigned((now - gasStartedAt) / 1000), co2, tvoc);
    gasAwaitingFirst = false;
  }
  current.co2 = co2;
  current.tvoc = tvoc;
  h.success();
}

void initSensor(unsigned id) {
  auto& h = health[id];
  h.phase = Phase::Recovering;
  h.lastAttempt = uptimeMs();
  bool ok = id > BMP || probe(id);
  if (ok) switch (id) {
    case CCS: {
      auto rc = gas.beginWithStatus();
      if (rc == CCS811Core::CCS811_Stat_SUCCESS) rc = gas.setDriveMode(3);
      ok = rc == CCS811Core::CCS811_Stat_SUCCESS;
      Serial.printf("CCS811 init: %s\n", gas.statusString(rc));
      gasStartedAt = uptimeMs();
      gasAwaitingFirst = ok;
      gasReadyAt = gasStartedAt + SAMPLE_INTERVAL_MS;
      break;
    }
    case SI: ok = climate.begin(); break;
    case BMP:
      ok = bmp.begin(addresses[BMP]);
      if (ok) bmp.setSampling(Adafruit_BMP280::MODE_NORMAL, Adafruit_BMP280::SAMPLING_X2,
          Adafruit_BMP280::SAMPLING_X16, Adafruit_BMP280::FILTER_X16, Adafruit_BMP280::STANDBY_MS_500);
      break;
    case DHT_SENSOR: dht.begin(); break;
    case PARTICLES:
      if (h.failures) Serial1.end();
      Serial1.begin(9600, SERIAL_8N1, PMS_RX_PIN, PMS_TX_PIN);
      pms.passiveMode();
      pms.wakeUp();
      pmsReadyAt = uptimeMs() + 30000;
      break;
  }
  if (ok) h.phase = Phase::Warming;
  else h.fail("init", true);
}

void checkBus() {
  unsigned missing = 0;
  for (unsigned i = CCS; i <= BMP; ++i) {
    detected[i] = probe(i);
    if (!detected[i]) ++missing;
  }
  const bool wasFault = busFault;
  busFault = !I2cBus::ready() || missing >= 2;
  nextBusCheck = uptimeMs() + SENSOR_RETRY_MIN_MS;
  if (!busFault || (wasFault && missing < 3)) return;
  // Restart the shared controller only on a bus-wide failure.
  I2cBus::restart();
  missing = 0;
  for (unsigned i = CCS; i <= BMP; ++i) {
    detected[i] = probe(i);
    if (!detected[i]) {
      ++missing;
      continue;
    }
    if (!health[i].ready() && uptimeMs() >= health[i].retryAt) initSensor(i);
  }
  busFault = missing >= 2;
}
} // namespace

BusDevice busDevice(unsigned id) {
  if (id > BMP) return {};
  return {addresses[id], detected[id]};
}

void beginSensors() {
  I2cBus::restart();
  for (unsigned i = 0; i < SENSOR_COUNT; ++i) initSensor(i);
  checkBus();
  updateProblems(busFault);
}

void maintainSensors() {
  if (pending) return;
  const auto now = uptimeMs();
  if (now >= nextBusCheck) {
    checkBus();
    updateProblems(busFault);
  }
  for (auto& h : health) {
    if (h.phase == Phase::Offline && now >= h.retryAt) {
      initSensor(&h - health);
      updateProblems(busFault);
    }
  }
}

void startSample() {
  pending = true;
  current = SensorData{};
  for (auto& h : health) if (h.ready()) h.lastAttempt = uptimeMs();
  if (health[SI].ready()) {
    if (probe(SI)) {
      current.hum = climate.getRH();
      current.tempSi = climate.getTemp();
    }
    if (validClimate(current.tempSi, current.hum)) health[SI].success();
    else {
      current.tempSi = current.hum = NAN;
      health[SI].fail("invalid Si7021");
    }
  }
  if (health[DHT_SENSOR].ready()) {
    const float rh = dht.readHumidity(), t = dht.readTemperature();
    if (validClimate(t, rh)) {
      current.dhtTemp = t;
      current.dhtHum = rh;
      health[DHT_SENSOR].success();
    } else health[DHT_SENSOR].fail("invalid DHT21");
  }
  // Drive mode 3 has an independent 60 s clock. Allow for phase drift.
  if (health[CCS].ready()) {
    if (isfinite(current.hum)) gas.setEnvironmentalData(current.hum, current.tempSi);
    else if (isfinite(current.dhtHum)) gas.setEnvironmentalData(current.dhtHum, current.dhtTemp);
    gasPending = uptimeMs() >= gasReadyAt;
    gasNextPoll = uptimeMs();
    gasDeadline = gasNextPoll + 10000;
    pollGas();
  }
  if (health[BMP].ready()) {
    if (probe(BMP)) {
      current.bmpTemp = bmp.readTemperature();
      current.pressure = bmp.readPressure() / 100.0f;
    }
    if (validPressure(current.bmpTemp, current.pressure)) health[BMP].success();
    else {
      current.bmpTemp = current.pressure = NAN;
      health[BMP].fail("invalid BMP280");
    }
  }
  waiting = health[PARTICLES].ready() && uptimeMs() >= pmsReadyAt;
  if (waiting) {
    for (int i = 0; i < 256 && Serial1.available(); ++i) Serial1.read();
    pms.requestRead();
    deadline = uptimeMs() + PMS_TIMEOUT_MS;
  }
}

bool finishSample(SensorData& result) {
  if (!pending) return false;
  pollGas();
  if (waiting) {
    for (int i = 0; i < 64 && Serial1.available(); ++i) {
      if (!pms.read(frame)) continue;
      current.pm1 = frame.PM_AE_UG_1_0;
      current.pm25 = frame.PM_AE_UG_2_5;
      current.pm10 = frame.PM_AE_UG_10_0;
      health[PARTICLES].success();
      waiting = false;
      break;
    }
    if (waiting && uptimeMs() < deadline) return false;
    if (waiting) {
      health[PARTICLES].fail("PMS timeout");
      waiting = false;
    }
  }
  if (gasPending) return false;
  Serial.printf("Sample: Si=%.1f DHT=%.1f BMP=%.1f hPa=%.1f eCO2=%.0f TVOC=%.0f PM25=%.0f\n",
                current.tempSi, current.dhtTemp, current.bmpTemp, current.pressure,
                current.co2, current.tvoc, current.pm25);
  pending = false;
  result = current;
  updateProblems(busFault);
  return true;
}
