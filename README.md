# 🌫 Air Quality Sensor

DIY **ESP32-C6 air quality monitoring station** with **MQTT** and automatic **Home Assistant discovery**.

[![Platform](https://img.shields.io/badge/platform-ESP32C6-blue.svg)]()
[![Framework](https://img.shields.io/badge/framework-Arduino-orange.svg)]()
[![MQTT](https://img.shields.io/badge/MQTT-Home%20Assistant-green.svg)]()
[![License](https://img.shields.io/badge/license-MIT-lightgrey.svg)]()

---

# ✨ Features

* 📡 **MQTT integration**
* 🏠 **Automatic Home Assistant discovery**
* 🌡 Multi-sensor environmental monitoring
* 🔬 Air quality monitoring (CO₂, VOC, PM particles)
* ⚡ ESP32-C6 N4 with hardware UART for PMS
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
Controller["ESP32-C6"]
MQTT["MQTT Broker"]
HomeAssistant["Home Assistant"]
```

---

# 🔌 Hardware

| Controller signal | ESP32-C6 N4 | Peripheral connection |
| --- | --- | --- |
| SDA | GPIO23 | CCS811, Si7021, BMP280 SDA |
| SCL | GPIO22 | CCS811, Si7021, BMP280 SCL |
| UART RX | GPIO20 | PMS TX |
| UART TX | GPIO21 | PMS RX |
| DHT data | GPIO3 | DHT21 DATA |

Use common ground and 3.3 V logic. Check each module's supply voltage separately.
PMS uses 9600 baud, 8N1 over Serial1 on ESP32-C6.
The C6 keeps UART0 for diagnostics via the CH343 USB-C port at 115200 baud.

The dual USB-C C6 board was tested with all five sensors.
The planned OLED shares SDA/SCL. GPIO6, GPIO7, GPIO0 and GPIO1 are reserved
for Up, Down, OK and Back respectively. Display and button support is pending.

---
## Built-in RGB status LED

The ESP32C6 Dev Module variant maps `RGB_BUILTIN` to GPIO8. The Arduino
driver uses GRB order by default. Verify colors on your board revision.
In `config.h` set `STATUS_LED_ENABLED` to false to turn the LED off.
Brightness levels range from 0 to 255. The onboard power LED is separate.

| Signal | Meaning |
| --- | --- |
| White | Boot |
| Purple, slow | Sensor initialization |
| Blue, slow / fast | First Wi-Fi connection / reconnect |
| Yellow, slow / fast | MQTT connection / failed attempt or reconnect |
| Green, 100 ms every 10 s | Main loop heartbeat |
| Cyan, 200 ms | Sampling started |
| Two green flashes | All attempted measurement writes succeeded locally (MQTT QoS 0, no broker acknowledgement) |
| Orange bursts | Missing sensor readings, see codes below |
| Red, fast for 2 s | At least one measurement write failed |
| Solid red | Startup halted on CCS811 or BMP280 initialization failure |

Slow means 1 Hz and fast means 4 Hz. Brief startup stages can pass too
quickly to see. A separate FreeRTOS task drives the LED every 20 ms, even
when connection calls block. Only the main loop requests heartbeats.
Connection states override measurement signals. Orange codes suppress
normal activity until valid readings return.

Count orange flashes between five-second pauses. Multiple codes rotate.
1 = CCS811 (two consecutive missing readings), 2 = Si7021, 3 = BMP280,
4 = DHT21, 5 = PMS. These codes reflect missing samples. They cannot detect
a sensor returning plausible but incorrect values.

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

2. Start the ESP32-C6

3. Sensors appear automatically.

---

## Build from a fresh clone

Install [Arduino CLI 1.6.1](https://github.com/arduino/arduino-cli/releases/tag/v1.6.1) on PATH.
From the repository root in Windows PowerShell run one command.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

On Linux or macOS use `pwsh -File ./scripts/build.ps1`. No IDE or manual library
installation is needed. The first run needs Internet access and several GB of
free space. The script creates a private CLI configuration, downloads packages
and caches builds under git-ignored `.arduino/`. It clears inherited Arduino
environment overrides for the child process and restores them afterwards.
On Windows it temporarily maps the cache to a free drive letter with
`subst.exe` so GCC can resolve long header paths. The mapping is released
in a finally block. Run one build per checkout at a time.
The [Arduino CLI profile](https://docs.arduino.cc/arduino-cli/sketch-project-file/)
in [sketch.yaml](sketch_air_quality/sketch.yaml) selects the board and dependencies.

Without local credentials the script stages a temporary sketch under `.arduino/`
and gives it a copy of `secrets.example.h` named `secrets.h`.
The checkout stays unchanged. With a configured local header the default build
uses it. Force placeholders with `-Example`. Both cases compile only unless
an upload is explicitly requested.

```powershell
./scripts/build.ps1 -Example -Verbose
./scripts/build.ps1 -Development
```

### Hardware profile and dependencies

* `esp32c6` selects ESP32C6 Dev Module N4, esp32:esp32 4.0.0,
  160 MHz, 4 MB QIO at 80 MHz, default partition layout, CDC on boot disabled.
  The profile records all 11 board options. WiFi, Networking, Wire and SPI
  ship with this core at 4.0.0. Networking is pulled in by WiFi, SPI by BMP280.

ESP32 core package.json declares LGPL-2.1-or-later. Bundled components retain their own notices.

| Registry library | Pin | License evidence in package |
| --- | --- | --- |
| PubSubClient | 2.8.0 (metadata 2.8) | MIT, LICENSE.txt |
| PMS Library | 1.1.0 | MIT, LICENSE |
| SparkFun CCS811 Arduino Library | 2.0.1 | MIT for code, LICENSE.md |
| SparkFun Si7021 Humidity and Temperature Sensor | 1.0.5 | MIT for code, LICENSE.md |
| Adafruit BMP280 Library | 2.1.0 | BSD notice in Adafruit_BMP280.h |
| DHT sensor library | 1.4.0 | MIT, license.txt |
| Adafruit Unified Sensor | 1.1.4 | Apache 2.0, LICENSE.txt |

BMP280 and DHT both depend on Adafruit Unified Sensor. All seven releases
are indexed. No third-party source is bundled. If a release disappears,
verify the original archive and checksum, retain its license notices and
pin the reviewed local copy using a profile library directory.

### Local provisioning and upload

Only if the local file is absent, copy `sketch_air_quality/secrets.example.h`
to `sketch_air_quality/secrets.h` and replace the six placeholders privately.
Do not publish firmware or cache directories. Firmware can contain credentials.
The workflow builds ESP32-C6 with `-Example` on push and pull requests
and does not publish artifacts.

The following commands **flash hardware**. Choose the actual port.
Use the CH343 connector on the dual USB-C board.

```powershell
./scripts/upload.ps1 -Port COM7 -Development
```

Development uses `0023E504_TEST` and `air_quality_test`. Omit `-Development`
only for the existing Production identity `0023E504`. The example switch
controls credentials independently of the MQTT identity.

### Troubleshooting

* A missing `bits/c++allocator.h` or `bits/c++config.h` on Windows can mean a
  path exceeded MAX_PATH. Use the wrapper with a free drive letter and a
  local checkout. The generated CLI config uses that drive only during a build.
* For a version error check `arduino-cli version` and PATH. For download failures
  check Internet access to Arduino, Espressif and GitHub, free space and retry.
  Use a short checkout path on Windows if tool extraction fails.
* For unexpected dependencies run with `-Example -Verbose` and inspect the
  library paths under `.arduino/data/internal`. To retest from scratch rename
  the ignored `.arduino` directory while no build is running.
* SparkFun Si7021 1.0.3 declares `bool Weather::begin()` but can reach the end
  without returning a value. This is undefined behavior even when the caller
  ignores the result. Version 1.0.5 explicitly returns a result. Keep this pin.
* For serial connection errors close Serial Monitor and check the CH343 port.
  A build with placeholders cannot connect to your network.

### Home Assistant cutover

1. Test the new board in Development while the existing station stays online.
2. Verify all 11 measurements and availability. Back up Home Assistant.
3. Power down the old board before connecting its replacement in Production.
   All Production devices share the MQTT client ID and device identifier `air_quality_0023E504`.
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
  sketch.yaml                pinned ESP32-C6 profile
  sketch_air_quality.ino     setup and loop
  config.h, board_pins.h     identity, timing and GPIO
  device_identity.*          MQTT and HA identity
  sensor_data.h, sensors.*   readings and sensor drivers
  status_led.*               onboard RGB patterns and sensor fault codes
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
