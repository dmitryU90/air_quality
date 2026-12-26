#include "panel.h"
#include "board_pins.h"
#include "button.h"
#include "health_monitor.h"
#include "i2c_bus.h"
#include "panel_state.h"
#include "status_led.h"
#include "network_task.h"
#include "diagnostics.h"
#include "sensors.h"
#include <esp_arduino_version.h>
#include <U8g2lib.h>
#include <Wire.h>

namespace {
constexpr int pins[] = {BUTTON_UP_PIN, BUTTON_DOWN_PIN, BUTTON_OK_PIN, BUTTON_BACK_PIN};
constexpr const char* labels[] = {"K1", "K2", "K3", "K4"};
constexpr const char* driver = OLED_USE_SSD1306 ? "SSD1306" : "SH1106";
Button buttons[4];
U8G2 screen;
uint8_t address;
uint32_t generation;
uint64_t nextCheck;
bool failed, shortWrite;

// Wire already belongs to the sensor loop. Never reconfigure it from U8g2.
// Finish an open transaction even on buffer overflow, then skip the rest.
uint8_t transfer(u8x8_t*, uint8_t msg, uint8_t count, void* data) {
  if (failed) return 0;
  switch (msg) {
    case U8X8_MSG_BYTE_START_TRANSFER:
      Wire.beginTransmission(address);
      shortWrite = false;
      break;
    case U8X8_MSG_BYTE_SEND:
      if (Wire.write(static_cast<uint8_t*>(data), count) != count) shortWrite = true;
      break;
    case U8X8_MSG_BYTE_END_TRANSFER:
      failed = Wire.endTransmission() != 0 || shortWrite;
      break;
  }
  return !failed;
}

bool present(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

using namespace Panel;
State ui;
NetworkSnapshot net;
Reading values[2][11];
enum Field { DhtT, DhtH, SiT, SiH, BmpT, Hpa, Gas, Voc, Pm1, Pm25, Pm10 };
const char* const titles[] = {"Overview", "Gas", "Particles", "Climate", "Pressure", "Network"};
const char* phaseName(Phase phase) {
  switch (phase) {
    case Phase::Online: return "Online";
    case Phase::Warming: return "Warming";
    case Phase::Offline: return "Offline";
    case Phase::Degraded: return "Error";
    case Phase::Recovering: return "Retry";
    default: return "Starting";
  }
}

void header() {
  screen.setFont(u8g2_font_6x10_tf);
  screen.drawStr(1, 9, titles[int(ui.page)]);
  screen.setFont(u8g2_font_5x8_tf);
  if (ui.page != Page::Network) screen.drawStr(60, 8, ui.filtered ? "FILTERED" : "LIVE");
  if (problems.load()) screen.drawStr(101, 8, "!");
  const int bars = !net.wifi ? 0 : net.rssi >= -60 ? 3 : net.rssi >= -75 ? 2 : 1;
  for (int i = 0; i < 3; ++i) {
    int h = i < bars ? 3 + i * 2 : 1;
    screen.drawBox(108 + 3*i, 10-h, 2, h);
  }
  screen.drawFrame(120, 2, 7, 8);
  if (net.mqtt) screen.drawBox(122, 4, 3, 4);
  screen.drawHLine(0, 12, 128);
}

void number(char* out, size_t size, float v, int decimals) {
  if (isfinite(v)) snprintf(out, size, "%.*f", decimals, v);
  else strcpy(out, "--");
}

void tile(int x, int y, const char* title, float v, int decimals) {
  screen.setFont(u8g2_font_5x8_tf);
  screen.drawStr(x, y, title);
  char text[12];
  number(text, sizeof(text), v, decimals);
  screen.setFont(u8g2_font_9x15B_tf);
  screen.drawStr(x, y+15, text);
}

void row(int y, const char* name, const char* text) {
  screen.setFont(u8g2_font_6x10_tf);
  screen.drawStr(1, y, name);
  screen.drawStr(127-screen.getStrWidth(text), y, text);
}

void metric(int y, const char* name, float value, const char* unit, int decimals = 0) {
  char n[12], text[22];
  number(n, sizeof(n), value, decimals);
  snprintf(text, sizeof(text), "%s %s", n, unit);
  row(y, name, text);
}

void climate(int y, const char* name, float temp, float hum) {
  char t[10], h[10], text[24];
  number(t, sizeof(t), temp, 1);
  number(h, sizeof(h), hum, 1);
  snprintf(text, sizeof(text), "%sC %s%%", t, h);
  row(y, name, text);
}

constexpr const char* sections[] = {"Sensors", "System", "Network", "Firmware", "I2C"};
constexpr const char* names[] = {"CCS811", "Si7021", "BMP280", "DHT21", "PMS"};
static_assert(sensorPages == SENSOR_COUNT && sizeof(names)/sizeof(*names) == SENSOR_COUNT);
static_assert(sizeof(sections)/sizeof(*sections) == int(Section::Count));

void counter(int y, const char* label, uint32_t n, const char* suffix = "") {
  char text[18];
  snprintf(text, sizeof(text), "%lu%s", (unsigned long)n, suffix);
  row(y, label, text);
}

void duration(int y, const char* label, uint64_t ms) {
  const auto sec = ms / 1000;
  char text[24];
  snprintf(text, sizeof(text), "%lud %02u:%02u:%02u", (unsigned long)(sec/86400),
           unsigned(sec/3600%24), unsigned(sec/60%60), unsigned(sec%60));
  row(y, label, text);
}

void diagnosticView(uint64_t now) {
  const auto mask = problems.load();
  const int selected = int(ui.section);
  if (ui.view == View::Menu) {
    row(9, "Diagnostics", "# open");
    screen.drawHLine(0, 11, 128);
    for (int i = 0; i < int(Section::Count); ++i) {
      const int y = 13 + i*10;
      if (selected == i) {
        screen.drawBox(0, y, 128, 10);
        screen.setDrawColor(0);
      }
      screen.drawStr(4, y+8, sections[i]);
      if ((i == int(Section::Sensors) && (mask & 0x3e)) ||
          (i == int(Section::Bus) && (mask & BUS_FAULT)))
        screen.drawStr(117, y+8, "!");
      screen.setDrawColor(1);
    }
    return;
  }
  char text[32];
  if (ui.section == Section::Sensors) {
    snprintf(text, sizeof(text), "%d/5 %s", ui.sensor+1, names[ui.sensor]);
    row(9, text, mask & (2U << ui.sensor) ? "! Fault" : "# menu");
  } else if (ui.section == Section::Bus) {
    row(9, mask & BUS_FAULT ? "I2C ! Fault" : "I2C OK", "# menu");
  } else {
    row(9, sections[selected], "# menu");
  }
  screen.drawHLine(0, 12, 128);
  switch (ui.section) {
    case Section::Sensors: {
      const auto& h = health[ui.sensor];
      row(24, "State", phaseName(h.phase));
      counter(36, "Errors", h.totalErrors);
      if (h.lastSuccess) duration(48, "OK ago", now - h.lastSuccess);
      else row(48, "Last OK", "Never");
      if (h.error) {
        // The sensor name is already in the heading.
        row(60, "", strncmp(h.error, "CCS811 ", 7) == 0 ? h.error+7 : h.error);
      } else counter(60, "Recoveries", h.recoveries);
      break;
    }
    case Section::System:
      duration(24, "Up", now);
      counter(36, "Free heap", ESP.getFreeHeap()/1024, " KiB");
      counter(48, "Min heap", ESP.getMinFreeHeap()/1024, " KiB");
      row(60, "Reset", strcmp(resetName(), "interrupt_watchdog") == 0 ? "IRQ watchdog" : resetName());
      break;
    case Section::Network:
      metric(24, "RSSI", net.wifi ? float(net.rssi) : NAN, "dBm");
      counter(36, "WiFi recon", net.counters.wifiReconnects);
      counter(48, "MQTT recon", net.counters.mqttReconnects);
      counter(60, "Pub errors", net.counters.publishErrors);
      break;
    case Section::Firmware:
      row(24, "Firmware", FIRMWARE_VERSION);
      row(36, "ID", DEVICE_ID);
      row(48, "Core", ESP_ARDUINO_VERSION_STR);
      row(60, "Build", AIR_QUALITY_TEST ? "Development" : "Production");
      break;
    case Section::Bus:
      for (unsigned i = CCS; i <= BMP; ++i) {
        const auto dev = busDevice(i);
        snprintf(text, sizeof(text), "0x%02X %s", unsigned(dev.address), dev.present ? "OK" : "Missing");
        row(24 + i*12, names[i], text);
      }
      snprintf(text, sizeof(text), "0x%02X OK", unsigned(address));
      row(60, "OLED", text);
      break;
    case Section::Count: break;
  }
}

void optionText(char* out, size_t size, int item, const Settings& options) {
  const auto v = options.value[item];
  const char* label = nullptr;
  if (item == LedMode) label = v == 0 ? "All" : v == 1 ? "Alerts" : "Off";
  if (item == StartMode) label = v ? "FILTERED" : "LIVE";
  if (item == Scroll && !v) label = "Off";
  if (label) snprintf(out, size, "%s", label);
  else snprintf(out, size, "%u%s", unsigned(v), choices[item].unit);
}

void settingsView() {
  char text[24];
  const int item = ui.item;
  if (ui.view == View::Edit) {
    row(9, item == Reset ? "Reset UI?" : choices[item].name, "");
    screen.drawHLine(0, 12, 128);
    if (item == Reset) snprintf(text, sizeof(text), "%s", ui.confirm ? "Yes" : "No");
    else optionText(text, sizeof(text), item, ui.draft);
    screen.setFont(u8g2_font_9x15B_tf);
    screen.drawStr((128-screen.getStrWidth(text))/2, 34, text);
    row(47, "", ui.saveError ? "NVS write failed" : "Up / Down");
    row(60, "# save", "* cancel");
    return;
  }
  snprintf(text, sizeof(text), "%d/%d", item+1, int(Reset)+1);
  row(9, "Settings", text);
  screen.drawHLine(0, 12, 128);
  const int first = (item/4)*4;
  for (int i = first; i <= Reset && i < first+4; ++i) {
    const int y = 14+(i-first)*12;
    if (item == i) {
      screen.drawBox(0, y, 128, 12);
      screen.setDrawColor(0);
    }
    if (i == Reset) row(y+9, "Reset UI", "...");
    else {
      optionText(text, sizeof(text), i, ui.settings);
      row(y+9, choices[i].name, text);
    }
    screen.setDrawColor(1);
  }
}

void render(uint64_t now) {
  auto v = [now](Field f) { return values[ui.filtered][f].get(now); };
  screen.clearBuffer();
  if (ui.view == View::Options || ui.view == View::Edit) {
    settingsView();
    return;
  }
  if (ui.view != View::Pages) {
    diagnosticView(now);
    return;
  }
  header();
  switch (ui.page) {
    case Page::Overview:
      screen.drawVLine(63, 15, 48);
      tile(2, 21, "Temp C", v(DhtT), 1);
      tile(67, 21, "Humidity %", v(SiH), 1);
      tile(2, 47, "eCO2 ppm", v(Gas), 0);
      tile(67, 47, "PM2.5 ug/m3", v(Pm25), 0);
      break;
    case Page::Gas:
      metric(27, "eCO2", v(Gas), "ppm");
      metric(43, "TVOC", v(Voc), "ppb");
      row(59, "CCS811", phaseName(health[CCS].phase));
      break;
    case Page::Particles:
      metric(27, "PM1.0", v(Pm1), "ug/m3");
      metric(43, "PM2.5", v(Pm25), "ug/m3");
      metric(59, "PM10", v(Pm10), "ug/m3");
      break;
    case Page::Climate:
      climate(27, "DHT21", v(DhtT), v(DhtH));
      climate(43, "Si7021", v(SiT), v(SiH));
      metric(59, "BMP280", v(BmpT), "C", 1);
      break;
    case Page::Pressure:
      metric(27, "Pressure", v(Hpa), "hPa", 1);
      metric(43, "", v(Hpa)*0.75006168f, "mmHg", 1);
      metric(59, "BMP280", v(BmpT), "C", 1);
      break;
    case Page::Network:
      row(24, "Wi-Fi", net.wifi ? "Connected" : "Offline");
      metric(36, "RSSI", net.wifi ? float(net.rssi) : NAN, "dBm");
      row(48, "IP", net.wifi ? net.ip : "--");
      row(60, "MQTT", net.mqtt ? "Connected" : "Offline");
      break;
    case Page::Count: break;
  }
}

// Limit each normal loop iteration to one changed eight-pixel strip.
uint8_t sent[1024];
uint64_t nextRender;
Light light = Light::Sleep;
int lastContrast = -1, lastRotation = -1;
bool dirty = true;
void refreshScreen(uint64_t now) {
  const auto target = ui.light(now);
  if (target == Light::Sleep) {
    if (light != target) screen.setPowerSave(1);
    light = target;
    return;
  }
  const int contrast = (ui.settings.value[target == Light::Dim ? DimLevel : Contrast]*255 + 50)/100;
  const int rotation = ui.settings.value[Rotation];
  if (rotation != lastRotation) {
    screen.setFlipMode(rotation != 0);
    lastRotation = rotation;
  }
  if (contrast != lastContrast) {
    screen.setContrast(contrast);
    lastContrast = contrast;
  }
  if (dirty || now >= nextRender || light == Light::Sleep) {
    render(now);
    dirty = false;
    nextRender = now + 1000;
  }
  auto* pixels = screen.getBufferPtr();
  if (light == Light::Sleep) {
    screen.sendBuffer();
    memcpy(sent, pixels, sizeof(sent));
    screen.setPowerSave(0);
  } else {
    for (int y = 0; y < 8; ++y) {
      auto* dst = sent + 128*y;
      auto* src = pixels + 128*y;
      if (memcmp(dst, src, 128) == 0) continue;
      screen.updateDisplayArea(0, y, 16, 1);
      memcpy(dst, src, 128);
      break;
    }
  }
  light = target;
}

void initialize() {
  failed = false;
  screen.setI2CAddress(address << 1);
  screen.initDisplay();
  lastContrast = lastRotation = -1;
  screen.setPowerSave(1);
  light = Light::Sleep;
  if (!failed) Serial.printf("OLED: %s 0x%02X 128x64\n", driver, unsigned(address));
}
}

void Panel::record(const SensorData& d, bool filtered) {
  auto* data = values[filtered];
  data[DhtT].save(d.dhtTemp, health[DHT_SENSOR].lastSuccess);
  data[DhtH].save(d.dhtHum, health[DHT_SENSOR].lastSuccess);
  data[SiT].save(d.tempSi, health[SI].lastSuccess);
  data[SiH].save(d.hum, health[SI].lastSuccess);
  data[BmpT].save(d.bmpTemp, health[BMP].lastSuccess);
  data[Hpa].save(d.pressure, health[BMP].lastSuccess);
  data[Gas].save(d.co2, health[CCS].lastSuccess);
  data[Voc].save(d.tvoc, health[CCS].lastSuccess);
  data[Pm1].save(d.pm1, health[PARTICLES].lastSuccess);
  data[Pm25].save(d.pm25, health[PARTICLES].lastSuccess);
  data[Pm10].save(d.pm10, health[PARTICLES].lastSuccess);
  dirty = true;
}

void Panel::loadPreferences() {
  ui.settings = loadSettings();
  ui.filtered = ui.settings.value[StartMode];
  StatusLed::configure(ui.settings.value[LedMode], ui.settings.value[LedLevel]);
}

void Panel::begin() {
  ui.lastScroll = ui.activity = uptimeMs();
  for (int pin : pins) pinMode(pin, INPUT_PULLUP);
  Serial.printf("Raw K1..K4: %d %d %d %d (LOW=pressed)\n",
                digitalRead(pins[0]), digitalRead(pins[1]),
                digitalRead(pins[2]), digitalRead(pins[3]));
  auto setupDriver = OLED_USE_SSD1306 ? u8g2_Setup_ssd1306_i2c_128x64_noname_f
                                      : u8g2_Setup_sh1106_i2c_128x64_noname_f;
  setupDriver(screen.getU8g2(), U8G2_R0, transfer, u8x8_gpio_and_delay_arduino);
  u8x8_SetPin_HW_I2C(screen.getU8x8(), U8X8_PIN_NONE, U8X8_PIN_NONE, U8X8_PIN_NONE);
}

void Panel::tick() {
  const auto now = uptimeMs();
  if (takeNetworkSnapshot(net)) dirty = true;
  int key = 0;
  for (int i = 0; i < 4; ++i) {
    int level = digitalRead(pins[i]);
    if (buttons[i].update(level == LOW, now)) {
      Serial.printf("%s raw=%d %s\n", labels[i], level,
                    buttons[i].pressed ? "DOWN" : "UP");
      if (buttons[i].pressed && !key) key = i+1;
    }
  }
  // Do not allow blind settings changes when the display is unavailable.
  if (!address || !I2cBus::ready() || generation != I2cBus::generation()) {
    key = 0;
    ui.pendingBack = ui.pendingOk = false;
    ui.view = View::Pages;
  }
  if (key) {
    ui.press(key, now);
    dirty = true;
  }
  if (ui.pollOk(buttons[2].pressed, now)) dirty = true;
  if (ui.pollBack(buttons[3].pressed, now)) dirty = true;
  if (ui.saveRequested) {
    ui.saveRequested = false;
    const bool changed = memcmp(&ui.settings, &ui.draft, sizeof(Settings)) != 0;
    if (!changed || saveSettings(ui.draft)) {
      ui.settings = ui.draft;
      StatusLed::configure(ui.settings.value[LedMode], ui.settings.value[LedLevel]);
      if (ui.item == StartMode || ui.item == Reset) ui.filtered = ui.settings.value[StartMode];
      ui.view = View::Options;
      ui.saveError = false;
    } else ui.saveError = true;
  }
  if (ui.scroll(now)) dirty = true;
  if (!I2cBus::ready()) return;
  if (generation != I2cBus::generation()) {
    generation = I2cBus::generation();
    address = 0;
    nextCheck = 0;
  }
  if (now >= nextCheck) {
    nextCheck = now + OLED_CHECK_MS;
    if (address && !present(address)) address = 0;
    if (!address) {
      if (present(0x3C)) address = 0x3C;
      else if (present(0x3D)) address = 0x3D;
      else {
        Serial.println("OLED absent at 0x3C/0x3D");
        return;
      }
      initialize();
    }
  }
  if (!address) return;
  refreshScreen(now);
  if (failed) {
    Serial.println("OLED transfer failed");
    address = 0;
    nextCheck = now + OLED_CHECK_MS;
  }
}
