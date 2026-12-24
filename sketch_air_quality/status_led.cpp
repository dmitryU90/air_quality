#include "status_led.h"
#include "config.h"
#include "sensor_data.h"
#include <Arduino.h>
#include <atomic>

namespace StatusLed {
namespace {
// One producer (Arduino loop), one consumer (LED task). Only the task writes RGB.
std::atomic<State> state{State::Boot};
std::atomic<Event> pending{Event::None};
std::atomic<uint32_t> faults{0};

constexpr uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint32_t(r) << 16) | (uint32_t(g) << 8) | b;
}
constexpr auto n = LED_BRIGHTNESS_NORMAL;
constexpr auto s = LED_BRIGHTNESS_STARTUP;
constexpr auto w = LED_BRIGHTNESS_WARNING;
constexpr auto red = rgb(LED_BRIGHTNESS_ERROR, 0, 0);
constexpr auto green = rgb(0, n, 0);

uint32_t stateColor(State mode, uint32_t ms) {
  const bool slow = ms % 1000 < 500;
  const bool fast = ms % 250 < 125;
  switch (mode) {
    case State::Boot: return rgb(s,s,s);
    case State::Sensors: return slow ? rgb(s,0,s) : 0;
    case State::WifiConnecting: return slow ? rgb(0,0,s) : 0;
    case State::WifiLost: return fast ? rgb(0,0,w) : 0;
    case State::MqttConnecting: return slow ? rgb(s,s,0) : 0;
    case State::MqttLost: return fast ? rgb(w,w,0) : 0;
    case State::Halted: return red;
    case State::Running: return 0;
  }
  return 0;
}

uint32_t faultColor(uint32_t mask, uint32_t ms) {
  // Each active code gets a burst of 200 ms flashes followed by 5 s off.
  uint32_t cycle = 0;
  for (unsigned i = 1; i <= 5; ++i)
    if (mask & (1U << i)) cycle += i * 400 + 4800;
  if (!cycle) return 0;
  ms %= cycle;
  for (unsigned i = 1; i <= 5; ++i) {
    if (!(mask & (1U << i))) continue;
    if (ms < i * 400) return ms % 400 < 200 ? rgb(w,w/3,0) : 0;
    if (ms < i * 400 + 4800) return 0;
    ms -= i * 400 + 4800;
  }
  return 0;
}

void render(void*) {
  State mode = State::Boot;
  Event event = Event::None;
  uint32_t since = millis(), eventStart = since, mask = 0, previous = UINT32_MAX;
  for (;;) {
    const uint32_t now = millis();
    const State next = state.load();
    const uint32_t errors = faults.load();
    if (mode != next || mask != errors) {
      mode = next;
      mask = errors;
      since = now;
      event = Event::None;
    }
    const Event request = pending.exchange(Event::None);
    if (request > event) {
      event = request;
      eventStart = now;
    }
    const uint32_t age = now - eventStart;
    uint32_t color = stateColor(mode, now - since);
    if (mode != State::Running) {
      event = Event::None;
    } else if (event == Event::PublishFailed && age < 2000) {
      color = age % 250 < 125 ? red : 0;
    } else if (mask) {
      event = Event::None;
      color = faultColor(mask, now - since);
    } else if (event == Event::Published && age < 300) {
      color = age < 100 || age >= 200 ? green : 0;
    } else if (event == Event::Sampling && age < 200) {
      color = rgb(0,n,n);
    } else if (event == Event::Heartbeat && age < LED_HEARTBEAT_DURATION_MS) {
      color = green;
    } else {
      event = Event::None;
    }
    if (color != previous) {
      rgbLedWrite(RGB_BUILTIN, color >> 16, (color >> 8) & 255, color & 255);
      previous = color;
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
} // namespace

void begin() {
  if (!STATUS_LED_ENABLED) {
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
    return;
  }
  if (xTaskCreate(render, "status_led", 4096, nullptr, 1, nullptr) != pdPASS)
    Serial.println("Status LED task unavailable");
}

void setState(State value) { state.store(value); }
void notify(Event value) { pending.store(value); }

void heartbeat() {
  static uint32_t last = 0;
  const uint32_t now = millis();
  if (now - last >= LED_HEARTBEAT_INTERVAL_MS) {
    last = now;
    Event idle = Event::None;
    pending.compare_exchange_strong(idle, Event::Heartbeat);
  }
}

void checkSensors(const SensorData& sample) {
  // CCS811 may have no data on the immediate first sample.
  static bool missedCcs = false;
  const bool missing = isnan(sample.co2) || isnan(sample.tvoc);
  uint32_t mask = 0;
  if (missing && missedCcs) mask |= 1U << 1;
  missedCcs = missing;
  if (isnan(sample.tempSi) || isnan(sample.hum)) mask |= 1U << 2;
  if (isnan(sample.bmpTemp) || isnan(sample.pressure)) mask |= 1U << 3;
  if (isnan(sample.dhtTemp) || isnan(sample.dhtHum)) mask |= 1U << 4;
  if (isnan(sample.pm25)) mask |= 1U << 5;
  faults.store(mask);
}
} // namespace StatusLed
