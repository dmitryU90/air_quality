#include "filtering.h"
#include <Arduino.h>

namespace {
// ====== Filter settings ======
const int SAMPLE_COUNT = 5;
const float REL_THRESHOLD = 0.30f;

// Minimum absolute thresholds
const float TEMP_MIN_THRESHOLD       = 0.5f;   // °C
const float HUM_MIN_THRESHOLD        = 2.0f;   // %
const float PRESSURE_MIN_THRESHOLD   = 1.0f;   // hPa
const float CO2_MIN_THRESHOLD        = 50.0f;  // ppm
const float TVOC_MIN_THRESHOLD       = 10.0f;  // ppb
const float PM_MIN_THRESHOLD         = 3.0f;   // µg/m³

// ====== Buffers ======
struct SensorBuffer {
  float values[SAMPLE_COUNT];
  uint8_t count = 0;

  void clear() {
    count = 0;
  }

  void add(float v) {
    if (count < SAMPLE_COUNT) {
      values[count++] = v;
    }
  }
};

SensorBuffer bufTempSi;
SensorBuffer bufHum;
SensorBuffer bufDhtTemp;
SensorBuffer bufDhtHum;
SensorBuffer bufBmpTemp;
SensorBuffer bufPressure;
SensorBuffer bufCO2;
SensorBuffer bufTVOC;
SensorBuffer bufPM1;
SensorBuffer bufPM25;
SensorBuffer bufPM10;

// ====== Math helpers ======
void copyArray(const float* src, float* dst, uint8_t count) {
  for (uint8_t i = 0; i < count; i++) {
    dst[i] = src[i];
  }
}

void sortArray(float* arr, uint8_t count) {
  for (uint8_t i = 0; i < count; i++) {
    for (uint8_t j = i + 1; j < count; j++) {
      if (arr[j] < arr[i]) {
        float t = arr[i];
        arr[i] = arr[j];
        arr[j] = t;
      }
    }
  }
}

float medianOfArray(const float* arr, uint8_t count) {
  if (count == 0) return NAN;

  float tmp[SAMPLE_COUNT];
  copyArray(arr, tmp, count);
  sortArray(tmp, count);

  if (count % 2 == 1) {
    return tmp[count / 2];
  } else {
    uint8_t idx = count / 2;
    return (tmp[idx - 1] + tmp[idx]) / 2.0f;
  }
}

float filterAndGetMedian(const SensorBuffer& buf, float minThreshold, const char* label) {
  if (buf.count == 0) return NAN;

  float baseMedian = medianOfArray(buf.values, buf.count);
  if (isnan(baseMedian)) return NAN;

  float threshold = max((float)(fabs(baseMedian) * REL_THRESHOLD), minThreshold);

  float filtered[SAMPLE_COUNT];
  uint8_t filteredCount = 0;

  for (uint8_t i = 0; i < buf.count; i++) {
    float v = buf.values[i];
    if (fabs(v - baseMedian) <= threshold) {
      filtered[filteredCount++] = v;
    }
  }

  Serial.printf("%s: raw_count=%d, base_median=%.2f, threshold=%.2f, filtered_count=%d\n",
                label, buf.count, baseMedian, threshold, filteredCount);

  if (filteredCount >= 3) {
    return medianOfArray(filtered, filteredCount);
  }

  return baseMedian;
}
} // namespace

void addSample(const SensorData& sample) {
  if (!isnan(sample.tempSi)) bufTempSi.add(sample.tempSi);
  if (!isnan(sample.hum)) bufHum.add(sample.hum);
  if (!isnan(sample.dhtTemp)) bufDhtTemp.add(sample.dhtTemp);
  if (!isnan(sample.dhtHum)) bufDhtHum.add(sample.dhtHum);
  if (!isnan(sample.bmpTemp)) bufBmpTemp.add(sample.bmpTemp);
  if (!isnan(sample.pressure)) bufPressure.add(sample.pressure);
  if (!isnan(sample.co2)) bufCO2.add(sample.co2);
  if (!isnan(sample.tvoc)) bufTVOC.add(sample.tvoc);
  if (!isnan(sample.pm1)) bufPM1.add(sample.pm1);
  if (!isnan(sample.pm25)) bufPM25.add(sample.pm25);
  if (!isnan(sample.pm10)) bufPM10.add(sample.pm10);
}

SensorData filteredData() {
  SensorData result;
  result.tempSi    = filterAndGetMedian(bufTempSi,   TEMP_MIN_THRESHOLD,     "Temperature (Si7021)");
  result.hum       = filterAndGetMedian(bufHum,      HUM_MIN_THRESHOLD,      "Humidity (Si7021)");
  result.dhtTemp   = filterAndGetMedian(bufDhtTemp,  TEMP_MIN_THRESHOLD,     "Temperature (DHT21)");
  result.dhtHum    = filterAndGetMedian(bufDhtHum,   HUM_MIN_THRESHOLD,      "Humidity (DHT21)");
  result.bmpTemp   = filterAndGetMedian(bufBmpTemp,  TEMP_MIN_THRESHOLD,     "Temperature (BMP280)");
  result.pressure  = filterAndGetMedian(bufPressure, PRESSURE_MIN_THRESHOLD, "Pressure");
  result.co2       = filterAndGetMedian(bufCO2,      CO2_MIN_THRESHOLD,      "CO2");
  result.tvoc      = filterAndGetMedian(bufTVOC,     TVOC_MIN_THRESHOLD,     "TVOC");
  result.pm1       = filterAndGetMedian(bufPM1,      PM_MIN_THRESHOLD,       "PM1.0");
  result.pm25      = filterAndGetMedian(bufPM25,     PM_MIN_THRESHOLD,       "PM2.5");
  result.pm10      = filterAndGetMedian(bufPM10,     PM_MIN_THRESHOLD,       "PM10");
  return result;
}

void clearAllBuffers() {
  bufTempSi.clear();
  bufHum.clear();
  bufDhtTemp.clear();
  bufDhtHum.clear();
  bufBmpTemp.clear();
  bufPressure.clear();
  bufCO2.clear();
  bufTVOC.clear();
  bufPM1.clear();
  bufPM25.clear();
  bufPM10.clear();
}
