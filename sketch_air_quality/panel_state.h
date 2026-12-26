#pragma once
#include "config.h"
#include "panel_settings.h"
#include <math.h>

namespace Panel {
enum class Page { Overview, Gas, Particles, Climate, Pressure, Network, Count };
enum class Light { Normal, Dim, Sleep };
enum class Section { Sensors, System, Network, Firmware, Bus, Count };
enum class View { Pages, Menu, Detail, Options, Edit };
constexpr int sensorPages = 5;
struct State {
  Page page = Page::Overview;
  View view = View::Pages;
  Section section = Section::Sensors;
  int sensor = 0;
  bool pendingOk = false;
  bool pendingBack = false, saveRequested = false, saveError = false;
  Settings settings, draft;
  int item = 0;
  bool confirm = false;
  uint64_t lastScroll = 0;
  bool filtered = false;
  uint64_t activity = 0;

  constexpr Light light(uint64_t now) const {
    const auto idle = now - activity;
    return idle >= settings.value[SleepAfter]*1000UL ? Light::Sleep :
           idle >= settings.value[DimAfter]*1000UL ? Light::Dim : Light::Normal;
  }
  constexpr void press(int key, uint64_t now) {
    const bool wake = light(now) == Light::Sleep;
    lastScroll = activity = now;
    pendingOk = pendingBack = false;
    if (wake) return;
    if (key == 3) {
      pendingOk = true;
      return;
    }
    if (view == View::Options || view == View::Edit) {
      saveError = false;
      const int step = key == 1 ? -1 : 1;
      if (key == 4) view = view == View::Edit ? View::Options : View::Pages;
      else if (view == View::Options) item = (item + Reset+1 + step) % (Reset+1);
      else if (item == Reset) confirm = !confirm;
      else draft.adjust(item, step);
      return;
    }
    if (view != View::Pages) {
      if (key == 4) {
        view = View::Pages;
        return;
      }
      const int step = key == 1 ? -1 : 1;
      if (view == View::Detail && section == Section::Sensors) {
        sensor = (sensor + sensorPages + step) % sensorPages;
      } else {
        constexpr int sections = int(Section::Count);
        section = Section((int(section) + sections + step) % sections);
      }
      return;
    }
    constexpr int count = int(Page::Count);
    switch (key) {
      case 1: page = Page((int(page) + count - 1) % count); break;
      case 2: page = Page((int(page) + 1) % count); break;
      case 4: pendingBack = true; break;
    }
  }
  constexpr bool pollBack(bool down, uint64_t now) {
    if (!pendingBack) return false;
    if (now - activity >= 2000) {
      view = View::Options;
      item = 0;
    } else if (down) return false;
    else page = Page::Overview;
    pendingBack = false;
    lastScroll = activity = now;
    return true;
  }
  constexpr bool scroll(uint64_t now) {
    const auto interval = settings.value[Scroll]*1000UL;
    if (!interval || view != View::Pages || pendingOk || pendingBack ||
        light(now) == Light::Sleep || now-lastScroll < interval) return false;
    page = Page((int(page)+1) % int(Page::Count));
    lastScroll = now;
    return true;
  }
  // Resolve # only once. A press consumed by wake never arms a hold.
  constexpr bool pollOk(bool down, uint64_t now) {
    if (!pendingOk) return false;
    if (view == View::Pages && now - activity >= 2000) {
      view = View::Menu;
      section = Section::Sensors;
      sensor = 0;
    } else if (down) return false;
    else if (view == View::Pages) filtered = !filtered;
    else if (view == View::Options) {
      draft = settings;
      confirm = saveError = false;
      view = View::Edit;
    } else if (view == View::Edit) {
      if (item == Reset && !confirm) view = View::Options;
      else {
        if (item == Reset) draft = Settings{};
        saveRequested = true;
      }
    } else view = view == View::Menu ? View::Detail : View::Menu;
    pendingOk = false;
    lastScroll = activity = now;
    return true;
  }
};

struct Reading {
  float value = NAN;
  uint64_t captured = 0;
  constexpr void save(float v, uint64_t at) {
    if (isfinite(v)) {
      value = v;
      captured = at;
    }
  }
  constexpr float get(uint64_t now) const {
    return now - captured < 1000ULL * SENSOR_EXPIRE_AFTER_SEC ? value : NAN;
  }
};
}
