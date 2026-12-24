# Air Quality firmware

Use Arduino CLI 1.6.1 and PowerShell from the repository root.
Run `./scripts/build.ps1 -Example` and `./scripts/build.ps1 -Example -Development`.
The first build downloads pinned packages. Inspect the selected paths with -Verbose.
Keep the esp32c6 profile in sketch_air_quality/sketch.yaml pinned to the tested ESP32-C6 N4 configuration.
Use the exact registry version, including PubSubClient 2.8.0. Never substitute
Si7021 1.0.3 (missing return from Weather::begin). Avoid global installs.

The .ino schedules measurements and publication. sensors.cpp owns I2C, DHT and PMS.
board_pins.h maps GPIO. sensor_data.h carries readings to filtering.cpp.
connectivity.cpp handles Wi-Fi. mqtt_manager.cpp publishes via PubSubClient.
device_identity.cpp, config.h and ha_discovery.cpp define HA identity and discovery.
Preserve 0023E504, all 11 unique IDs, state topics and availability.
Use -Development for a second device. Never connect two production clients at once.

Do not print or commit secrets.h, build caches, firmware, or verbose logs.
Only use secrets.example.h in CI. Never upload to hardware or change GPIO,
dependency pins or device identity without an explicit request.
Check git diff --check and report flash/RAM and any untested hardware behavior.
