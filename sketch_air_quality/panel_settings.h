#pragma once
#include <stdint.h>

namespace Panel {
enum Option { Contrast, DimLevel, DimAfter, SleepAfter, Rotation, Scroll,
              StartMode, LedMode, LedLevel, Reset };
struct Choice {
  const char* name;
  const char* unit;
  uint8_t count;
  uint8_t values[6];
};
constexpr Choice choices[] = {
  {"Contrast", "%", 6, {15, 25, 35, 50, 75, 100}},
  {"Dim level", "%", 4, {1, 3, 5, 10}},
  {"Dim after", "s", 4, {10, 15, 30, 60}},
  {"Sleep after", "s", 5, {30, 60, 90, 120, 240}},
  {"Rotation", " deg", 2, {0, 180}},
  {"Auto scroll", "s", 5, {0, 5, 10, 15, 30}},
  {"Start mode", "", 2, {0, 1}},
  {"RGB mode", "", 3, {0, 1, 2}},
  {"RGB level", "%", 4, {25, 50, 75, 100}}
};
static_assert(sizeof(choices)/sizeof(*choices) == Reset);

// Versioned byte record. Values (not menu positions) survive reordering.
struct Settings {
  uint8_t version = 1;
  uint8_t value[Reset] = {35, 5, 30, 60, 0, 0, 0, 0, 100};
  constexpr bool valid() const {
    if (version != 1 || value[DimAfter] >= value[SleepAfter]) return false;
    for (int i = 0; i < Reset; ++i) {
      bool found = false;
      for (int j = 0; j < choices[i].count; ++j)
        if (value[i] == choices[i].values[j]) found = true;
      if (!found) return false;
    }
    return true;
  }
  constexpr void adjust(int item, int step) {
    const auto& c = choices[item];
    int pos = 0;
    while (pos < c.count && c.values[pos] != value[item]) ++pos;
    do {
      pos = (pos + c.count + step) % c.count;
      value[item] = c.values[pos];
    } while (value[DimAfter] >= value[SleepAfter]);
  }
};
static_assert(Settings{}.valid());
Settings loadSettings();
bool saveSettings(const Settings& settings);
}
