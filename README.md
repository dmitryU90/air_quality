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

### Optional OLED and four-key interface (5.4)

With power off, connect the 1.3-inch 128×64 I²C module by the printed
labels. Leave JUMP unchanged. The eight pins in header order are

| Module | ESP32-C6 | Function |
|---|---|---|
| GND | GND | Common ground |
| VCC | 3V3 | Keep logic at 3.3 V |
| SCL | GPIO22 | Shared sensor clock |
| SDA | GPIO23 | Shared sensor data |
| K4 | GPIO1 | * Back |
| K3 | GPIO0 | # OK |
| K2 | GPIO7 | Down |
| K1 | GPIO6 | Up |

The installed panel worked with SH1106 at 0x3C in the 5.1 hardware test.
The first responder at 0x3C or 0x3D is assumed to be the display. An ACK
cannot identify the controller. For SSD1306 set `OLED_USE_SSD1306 = true`.

| Page | Contents |
|---|---|
| Overview | DHT21 temperature, Si7021 humidity, eCO2 and PM2.5 |
| Gas | eCO2 (ppm), TVOC (ppb) and current CCS811 state |
| Particles | PM1.0, PM2.5 and PM10 in micrograms per cubic metre |
| Climate | DHT21 and Si7021 temperatures and humidity, BMP280 temperature |
| Pressure | hPa, mmHg and BMP280 temperature |
| Network | Wi-Fi, RSSI, IPv4 address and MQTT connection |

K1/K2 cycle backwards/forwards. A short K3 (#) toggles LIVE and FILTERED on release across
pages. A short K4 (*) returns to Overview on release and keeps the selected mode. The bars show
Wi-Fi strength, a filled square means MQTT is connected and ! indicates a
sensor or bus fault. Network and health always reflect current status.

LIVE shows the latest valid minute samples. FILTERED uses the five-minute
windows queued for MQTT, regardless of delivery. Each mode retains valid
channels independently. Missing values show -- until available, and again
15 minutes after the last successful reading. Display rounding may differ
from HA. No filtered values are available before the first window closes.

By default contrast starts at 35%, drops to 5% after 30 seconds of inactivity and the
display sleeps at 60 seconds. The first press only wakes it. Measurements
and network activity continue in sleep without turning the display on.
Check Serial at 115200 for the driver, address and debounced key events.
Verify navigation, sleep, wake and normal five-minute MQTT updates together.
The OLED is checked every minute and reinitialized after a shared bus
restart. Its absence alone never triggers a bus reset. Diagnostic boot
skips the panel. Set `PANEL_ENABLED = false` to disable keys and display.

### On-device diagnostics

Hold # for two seconds on any awake measurement or network page. Use
the arrows to select a section and tap # to open it. Inside Sensors the
arrows cycle through the five sensors. In other detail views the arrows
switch sections. Tap # in a detail view to return to the list. Press *
anywhere in diagnostics to restore the previous page and LIVE/FILTERED mode.
Normal dim and sleep timers apply. A wake press is consumed even when held.

| Section | What to check |
|---|---|
| Sensors | Match LED flashes to 1 CCS811, 2 Si7021, 3 BMP280, 4 DHT21 or 5 PMS. Check current state, total errors, time since last successful reading and active error or recovery count. |
| System | Uptime, free and minimum free heap in KiB, and reset reason. Durations use days and HH:MM:SS. |
| Network | RSSI in dBm, Wi-Fi and MQTT reconnect counts and MQTT publish errors. |
| Firmware | Firmware version, device ID, ESP32 Arduino Core version and build mode. |
| I2C | Bus fault flag, last sensor probe results and active OLED address. A single missing sensor can appear while the bus remains OK. |

Counters cover the current boot. A ! marks an active diagnostic flag.
Sensor probe results come from the regular minute check. Opening I2C
does not scan the bus. The OLED cannot report its own disconnection
while offline. Network counters are sampled by the network task every
two seconds. This menu is read-only and does not change HA discovery.

### Local settings

Hold * for two seconds on any awake regular page. Use the arrows to select
an option, # to edit, arrows to change it and # to apply and save.
Press * to discard the edit or leave the list. A sleeping display consumes
the entire first press. Holding # on a regular page still opens diagnostics.

| Setting | Choices | Default |
|---|---|---|
| Contrast | 15, 25, 35, 50, 75, 100% | 35% |
| Dim level | 1, 3, 5, 10% | 5% |
| Dim after | 10, 15, 30, 60 seconds | 30 |
| Sleep after | 30, 60, 90, 120, 240 seconds | 60 |
| Rotation | 0 or 180 degrees, display only | 0 |
| Auto scroll | Off or every 5, 10, 15, 30 seconds | Off |
| Start mode | LIVE or FILTERED | LIVE |
| RGB mode | All, Alerts, Off | All |
| RGB level | 25, 50, 75, 100% of configured pattern brightness | 100% |
| Reset UI | Select Yes and confirm with # to restore these defaults | No |

Dim time must precede sleep time. Invalid choices are skipped. Increase
sleep time first to enable a longer dim delay. Auto scroll advances regular
pages only and never extends the sleep deadline. Start mode also applies
immediately. A short # changes the current session without writing flash.
Alerts keeps sensor faults, connection failures, failed publications and
halted status visible. Off suppresses all RGB signals, including faults.

Arduino Preferences stores one versioned record in NVS under `aq-ui`
(Production) or `aq-ui-test` (Development). Only confirmed changes write.
Missing or invalid records use defaults. If a save fails, the previous
settings remain active. Reset UI affects only the current build's UI record.
Verify persistence after a power cycle, then check cancel and reset.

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
| Cyan, 200 ms | Sampling started |
| Two green flashes | All attempted measurement writes succeeded locally (MQTT QoS 0, no broker acknowledgement) |
| Orange bursts | Missing sensor readings, see codes below |
| Red, fast for 2 s | MQTT publish or discovery setup failed |
| Solid red | Could not allocate the network task or queue |

Slow means 1 Hz and fast means 4 Hz. Brief startup stages can pass too
quickly to see. A separate FreeRTOS task drives the LED every 20 ms, even
when connection calls block. During normal operation the LED stays off
between sampling and publication signals.
Connection states override measurement signals. Orange codes suppress
normal activity until valid readings return.

Count orange flashes between five-second pauses. Multiple codes rotate.
1 = CCS811 (failed initialization or two missed readings), 2 = Si7021, 3 = BMP280,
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

### Health and recovery

The Arduino loop owns all sensors. It closes the previous five-minute window
before sampling on a shared deadline. The first CCS811 reading waits one
minute for drive mode 3. If DATA_READY is late, the loop checks it every
500 ms for up to 10 seconds. During the first 20 minutes after initialization,
an initial eCO2/TVOC pair of 0/0 is skipped without incrementing the failure
counter. This avoids repeatedly resetting the sensor during the
[CCS811 conditioning interval](https://www.mouser.com/datasheet/2/588/CCS811_DS000459_7-00-1594304.pdf#page=12).
The first valid reading ends this grace period immediately. TVOC alone can
be zero. I2C failures, device error flags and short reads still count.
If zeros persist past the deadline, normal fault handling resumes.
PMS skips the first 30 seconds after wake-up
and reads frames in chunks with a one-second deadline on subsequent samples.
Invalid readings are omitted. An initialization failure or three
consecutive read failures take an individual sensor offline. Reinitialization
backs off from one to five minutes. Two or more missing I2C addresses
trigger a bus check and controller restart. The bus problem flag is heuristic.

A separate task owns Wi-Fi and PubSubClient. Connection retries back off
from 5 to 60 seconds. The one-slot queue keeps the newest filtered window.
Each channel caches its last valid reading in RAM. Failed writes retry until
superseded or older than six minutes from the last contributing sample.
Reconnection and an online message on `homeassistant/status` trigger discovery
and replay of fresh values. There is no history backfill or persistence across
resets. Home Assistant expires each entity 900 seconds after its last message.

The non-retained `air_quality/<device_id>/diagnostics` JSON is sent at connection,
on HA startup, when fault flags change and every five minutes. Discovery adds
ten sensors and six problem indicators to the existing device.

| JSON fields | Meaning |
| --- | --- |
| uptime, rssi | Hours since boot and Wi-Fi signal in dBm |
| heap_free, heap_min, heap_largest | Current free, minimum free and largest allocatable block in KiB |
| reset_reason, firmware | Reset cause and firmware version |
| wifi_reconnects, mqtt_reconnects, publish_errors | Reconnects and failed publication batches since boot |
| ccs811_problem, si7021_problem, bmp280_problem, dht21_problem, pms_problem, i2c_problem | ON for fault, OFF for normal |

The JSON also includes `diagnostic_boot`. The 30-second task watchdog monitors
the main loop and network task. Three consecutive early watchdog or panic
resets with retained RTC state suspend sensor startup. Networking remains
active for diagnosis. Check Serial and wiring, then power cycle to resume.
Five minutes of operation clear the crash counter. This mode cannot prevent
a reset loop caused by a failure in the network task itself.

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
| U8g2 | 2.36.19 | BSD-2-Clause, LICENSE (see individual font licenses) |

BMP280 and DHT both depend on Adafruit Unified Sensor. All eight releases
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
* Diagnostics appear before the first five-minute measurement window closes.
  At 115200 baud look for `Sample:` each minute and `MQTT measurements sent:`
  after five minutes. A missing value prints as `nan` and is omitted from MQTT.
  One orange flash every 5.2 seconds is CCS811. MQTT reconnect flashes at 4 Hz.
  Check `CCS811 STATUS`, `ERROR_ID` or `DATA_READY timeout` before changing wiring.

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
## Reliability checks on a development device

1. Build with `-Development`. Monitor Serial at 115200 and the test MQTT namespace.
2. Start without Wi-Fi. After two windows restore Wi-Fi and verify recent data,
   reconnect counts, uptime and continued five-minute loop stack reports.
3. Stop the broker for 15 minutes. Restore it and restart Home Assistant separately.
   Check discovery, online status and absence of a backlog burst.
4. With power off disconnect one sensor and boot. Check its fault code,
   other channels and expiration. Use a controlled sensor simulator to test
   recovery without cycling power. Check that invalid values stay out of HA.
5. Record heap, largest block, task stack low-water marks and reset reasons
   over 24 hours, 72 hours and seven days. Validate watchdog fault injection
   separately on a bench build.

---

# 📁 Project Structure

```
sketch_air_quality/
  sketch.yaml                pinned ESP32-C6 profile
  sketch_air_quality.ino     setup and loop
  config.h, board_pins.h     identity, timing and GPIO
  device_identity.*          MQTT and HA identity
  sensor_data.h, sensors.*   readings and sensor drivers
  i2c_bus.*                  shared Wire lifecycle
  panel.*, panel_state.h     OLED pages, reading caches and idle timers
  panel_settings.*           validated UI options and NVS storage
  button.h                   debounced key events
  sensor_validation.h        input bounds
  timing.h, health_monitor.* deadlines, retry policy and health
  network_task.*             network ownership and one-slot queue
  diagnostics.*              diagnostic discovery and telemetry
  watchdog.*                 task watchdog and crash streak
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

---

# 📜 License

MIT License

---

# 👨‍💻 Author

DIY air quality monitoring project for **Home Assistant** and **MQTT based smart home systems**.
