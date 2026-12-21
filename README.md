# 🌫 Air Quality Sensor

DIY **ESP8266 / ESP32-C6 air quality monitoring station** with **MQTT** and automatic **Home Assistant discovery**.

[![Platform](https://img.shields.io/badge/platform-ESP8266%20%2F%20ESP32C6-blue.svg)]()
[![Framework](https://img.shields.io/badge/framework-Arduino-orange.svg)]()
[![MQTT](https://img.shields.io/badge/MQTT-Home%20Assistant-green.svg)]()
[![License](https://img.shields.io/badge/license-MIT-lightgrey.svg)]()

---

# 📸 Device

<p align="center">
<img src="docs/device.jpg" width="500">
</p>

*(Add your device photo to `docs/device.jpg`)*

---

# ✨ Features

* 📡 **MQTT integration**
* 🏠 **Automatic Home Assistant discovery**
* 🌡 Multi-sensor environmental monitoring
* 🔬 Air quality monitoring (CO₂, VOC, PM particles)
* ⚡ Shared firmware for ESP8266 and ESP32-C6
* 🔒 Credentials stored outside the repository

---

# 📊 Measured Parameters

| Sensor      | Parameter                        |
| ----------- | -------------------------------- |
| **CCS811**  | CO₂ (ppm), TVOC (ppb)            |
| **Si7021, DHT21** | Temperature (°C), Humidity (%)   |
| **BMP280**  | Temperature (°C), Pressure (hPa) |
| **PMSx003** | PM1.0, PM2.5, PM10 (µg/m³)       |

---

# 🧠 System Architecture

```mermaid
flowchart LR

Sensors --> Controller
Controller --> MQTT
MQTT --> HomeAssistant

Sensors["CCS811<br>Si7021<br>DHT21<br>BMP280<br>PMSx003"]
Controller["ESP8266 / ESP32-C6"]
MQTT["MQTT Broker"]
HomeAssistant["Home Assistant"]
```

---

# 🔌 Hardware

| Controller signal | NodeMCU 0.9 | ESP32-C6 N4 | Peripheral connection |
| --- | --- | --- | --- |
| SDA | GPIO2 | GPIO23 | CCS811, Si7021, BMP280 SDA |
| SCL | GPIO14 | GPIO22 | CCS811, Si7021, BMP280 SCL |
| UART RX | GPIO12 | GPIO20 | PMS TX |
| UART TX | GPIO13 | GPIO21 | PMS RX |
| DHT data | GPIO5 | GPIO3 | DHT21 DATA |

Use common ground and 3.3 V logic. Check each module's supply voltage separately.
PMS uses 9600 baud, 8N1 over SoftwareSerial on ESP8266 and Serial1 on ESP32-C6.
The C6 keeps UART0 for diagnostics via the CH343 USB-C port at 115200 baud.

The C6 pinout is based on the dual USB-C board photo and awaits hardware testing.
The planned OLED shares SDA/SCL. GPIO6, GPIO7, GPIO0 and GPIO1 are reserved
for Up, Down, OK and Back respectively. Display and button support is pending.

---
# 📡 MQTT Topics

Base topic:

```
air_quality/<device_id>/
```

Examples:

```
air_quality/0023E504/co2
air_quality/0023E504/tvoc
air_quality/0023E504/temperature
air_quality/0023E504/humidity
air_quality/0023E504/dht_temperature
air_quality/0023E504/dht_humidity
air_quality/0023E504/bmp_temperature
air_quality/0023E504/pressure
air_quality/0023E504/pm1_0
air_quality/0023E504/pm2_5
air_quality/0023E504/pm10
```

Device availability:

```
air_quality/<device_id>/availability
```

---

# 🏠 Home Assistant Integration

The device uses **MQTT Discovery**, so sensors are automatically created.

Steps:

1. Install MQTT integration in Home Assistant

```
Settings → Devices & Services → MQTT
```

2. Start the selected board

3. Sensors appear automatically.

---

# 🔐 Configuration

Credentials are stored in:

```
secrets.h
```

This file is **excluded from Git**.

Create it from the template:

```
secrets.example.h
```

Example:

```cpp
#pragma once

#define WIFI_SSID "YOUR_WIFI"
#define WIFI_PASS "YOUR_PASSWORD"

#define MQTT_HOST "192.168.1.10"
#define MQTT_PORT 1883

#define MQTT_USER "mqtt_user"
#define MQTT_PASS "mqtt_password"
```

---

# 📦 Installation

### 1️⃣ Clone repository

```
git clone https://github.com/YOUR_USERNAME/esp8266-air-quality.git
```

---

### 2️⃣ Create credentials file

```
cp secrets.example.h secrets.h
```

Edit credentials.

---

### 3️⃣ Install Arduino libraries

Required libraries:

* PubSubClient
* SparkFun CCS811
* SparkFun Si7021
* Adafruit BMP280
* PMS Library
* DHT sensor library (Adafruit)
* Adafruit Unified Sensor

### Compile from the repository root

Use Arduino CLI with ESP8266 core 2.7.4 or ESP32 core 4.0.0.
These commands build the isolated Development profile without uploading.

```powershell
arduino-cli compile -b esp8266:esp8266:nodemcu --build-property "compiler.cpp.extra_flags=-DAIR_QUALITY_TEST=1" sketch_air_quality
arduino-cli compile -b esp32:esp32:esp32c6:FlashSize=4M,PartitionScheme=default,CDCOnBoot=default --build-property "compiler.cpp.extra_flags=-DAIR_QUALITY_TEST=1" sketch_air_quality
```

Development uses `0023E504_TEST` and the HA name `air_quality_test`.
For Production omit the entire `--build-property` option and its value.
The default build uses `0023E504` on both boards.

### Home Assistant cutover

1. Test the new board in Development while the existing station stays online.
2. Verify all 11 measurements and availability. Back up Home Assistant.
3. Power down the old board before connecting its replacement in Production.
   Both Production builds share the MQTT client ID and device identifier `air_quality_0023E504`.
4. Keep the existing HA device. Check all 11 entity IDs and history after the first publish.
   For rollback power down the replacement before restarting the old board.

# ⏱ Measurement Interval

Sampling starts immediately and repeats every 60 seconds.
Filtered data is published every 300 seconds (five samples per window).

---
# 📟 Example Serial Output

```
WiFi connected, IP: 192.168.88.27
MQTT connecting as air_quality_0023E504

CCS811: CO2=430 ppm, TVOC=5 ppb
Si7021: T=23.4 C, RH=32.7 %
BMP280: T=23.2 C, P=1002.6 hPa
PMS: PM1=23, PM2.5=30, PM10=30
```

---

# 📁 Project Structure

```
sketch_air_quality/
  sketch_air_quality.ino     setup and loop
  config.h, board_pins.h     profiles, timing and GPIO
  device_identity.*          MQTT and HA identity
  sensor_data.h, sensors.*   readings and sensor drivers
  filtering.*                median filtering
  connectivity.*             Wi-Fi
  mqtt_manager.*             MQTT connection and measurements
  ha_discovery.*             discovery payloads
```

---
# 🚀 Future Improvements

* OTA firmware update
* Web configuration interface
* Deep sleep power mode
* Sensor calibration
* OLED and four-button navigation

---

# 📜 License

MIT License

---

# 👨‍💻 Author

DIY air quality monitoring project for **Home Assistant** and **MQTT based smart home systems**.
