#include "status_led.h"
#include "config.h"
#include "health_monitor.h"
#include <Arduino.h>
#include <atomic>

namespace StatusLed {
namespace {
// Both tasks report events. Only the renderer writes RGB.
std::atomic<State> state{State::Boot};
std::atomic<Event> pending{Event::None};
std::atomic<uint32_t> options{100};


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
    const uint32_t errors = problems.load() & 0x3e;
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
    } else {
      event = Event::None;
    }
    const auto settings = options.load();
    const auto policy = settings >> 8;
    const bool fault = mode == State::Halted || mode == State::WifiLost ||
                       mode == State::MqttLost || (mode == State::Running &&
                       (mask || event == Event::PublishFailed));
    if (policy == 2 || (policy == 1 && !fault)) color = 0;
    const auto scale = [settings](uint8_t channel) {
      return (channel * (settings & 255) + 50) / 100;
    };
    color = rgb(scale(color >> 16), scale(color >> 8), scale(color));
    if (color != previous) {
      rgbLedWrite(RGB_BUILTIN, color >> 16, (color >> 8) & 255, color & 255);
      previous = color;
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
} // namespace

void configure(uint8_t mode, uint8_t percent) {
  options.store((uint32_t(mode) << 8) | percent);
}

void begin() {
  if (!STATUS_LED_ENABLED) {
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
    return;
  }
  if (xTaskCreate(render, "status_led", 4096, nullptr, 1, nullptr) != pdPASS)
    Serial.println("Status LED task unavailable");
}

void setState(State value) { state.store(value); }
void notify(Event value) {
  Event current = pending.load();
  while (current < value && !pending.compare_exchange_weak(current, value)) {}
}

} // namespace StatusLed
