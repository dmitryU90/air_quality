#include "sensors.h"
#include "board_pins.h"
#include <Arduino.h>
#include <Wire.h>
#if defined(ESP8266)
#include <SoftwareSerial.h>
#else
#include <HardwareSerial.h>
#endif
#include "SparkFunCCS811.h"
#include "SparkFun_Si7021_Breakout_Library.h"
#include "Adafruit_BMP280.h"
#include "PMS.h"
#include <DHT.h>

namespace {
#define CCS811_ADDR 0x5A
#define DHT_TYPE  DHT21  // For AM2301A / DHT21

CCS811 mySensor(CCS811_ADDR);
Weather sensor;              // Si7021 lib calls it Weather
Adafruit_BMP280 bmp;
DHT dht(DHT_PIN, DHT_TYPE);

#if defined(ESP8266)
SoftwareSerial pmsSerial(PMS_RX_PIN, PMS_TX_PIN, false);
#else
HardwareSerial& pmsSerial = Serial1;
#endif
PMS pms(pmsSerial);
PMS::DATA pmsData;
} // namespace

void beginSensors() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  Serial.println("Init CCS811...");
  if (!mySensor.begin()) {
    Serial.println("CCS811 error. Check wiring.");
    while (1) delay(1000);
  }
  mySensor.setDriveMode(3);

  Serial.println("Init Si7021...");
  sensor.begin();

  Serial.println("Init DHT21...");
  dht.begin();

  Serial.println("Init BMP280...");
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not found at 0x76");
    while (1) delay(1000);
  }
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                  Adafruit_BMP280::SAMPLING_X2,
                  Adafruit_BMP280::SAMPLING_X16,
                  Adafruit_BMP280::FILTER_X16,
                  Adafruit_BMP280::STANDBY_MS_500);

  Serial.println("Init PMS...");
#if defined(ESP8266)
  pmsSerial.begin(9600);
#else
  pmsSerial.begin(9600, SERIAL_8N1, PMS_RX_PIN, PMS_TX_PIN);
#endif
  pms.passiveMode();
  pms.wakeUp();
}

SensorData sampleSensorsOnce() {
  SensorData sample;
  Serial.println("----- SAMPLE START -----");

  // Si7021
  float humidity = sensor.getRH();
  float temp = sensor.getTemp();
  bool envCompSet = false;

  if (!isnan(humidity) && !isnan(temp)) {
    sample.hum = humidity;
    sample.tempSi = temp;
    Serial.printf("Si7021 sample: T=%.2f C, RH=%.1f %%\n", temp, humidity);

    // compensation for CCS811
    mySensor.setEnvironmentalData(humidity, temp);
    envCompSet = true;
  } else {
    Serial.println("Si7021 sample invalid");
  }

  // DHT21 / AM2301A
  float dhtHumidity = dht.readHumidity();
  float dhtTemp = dht.readTemperature();

  if (!isnan(dhtHumidity) && !isnan(dhtTemp)) {
    sample.dhtHum = dhtHumidity;
    sample.dhtTemp = dhtTemp;
    Serial.printf("DHT21 sample: T=%.2f C, RH=%.1f %%\n", dhtTemp, dhtHumidity);

    // Optional fallback compensation for CCS811 if Si7021 failed
    if (!envCompSet) {
      mySensor.setEnvironmentalData(dhtHumidity, dhtTemp);
      envCompSet = true;
    }
  } else {
    Serial.println("DHT21 sample invalid");
  }

  // CCS811
  if (mySensor.dataAvailable()) {
    mySensor.readAlgorithmResults();
    int co2 = mySensor.getCO2();
    int tvoc = mySensor.getTVOC();

    sample.co2 = (float)co2;
    sample.tvoc = (float)tvoc;

    Serial.printf("CCS811 sample: CO2=%d ppm, TVOC=%d ppb\n", co2, tvoc);
  } else {
    Serial.println("CCS811: no new data");
  }

  // BMP280
  float bmpTemp = bmp.readTemperature();
  float pressure_hPa = bmp.readPressure() / 100.0f;

  if (!isnan(bmpTemp) && !isnan(pressure_hPa)) {
    sample.bmpTemp = bmpTemp;
    sample.pressure = pressure_hPa;
    Serial.printf("BMP280 sample: T=%.2f C, P=%.1f hPa\n", bmpTemp, pressure_hPa);
  } else {
    Serial.println("BMP280 sample invalid");
  }

  // PMS
  Serial.println("PMS: request read...");
  pms.requestRead();
  if (pms.readUntil(pmsData, 1000)) {
    sample.pm1 = (float)pmsData.PM_AE_UG_1_0;
    sample.pm25 = (float)pmsData.PM_AE_UG_2_5;
    sample.pm10 = (float)pmsData.PM_AE_UG_10_0;

    Serial.printf("PMS sample: PM1=%d, PM2.5=%d, PM10=%d (ug/m3)\n",
                  pmsData.PM_AE_UG_1_0, pmsData.PM_AE_UG_2_5, pmsData.PM_AE_UG_10_0);
  } else {
    Serial.println("PMS: no data");
  }

  Serial.println("----- SAMPLE END -----");
  return sample;
}
