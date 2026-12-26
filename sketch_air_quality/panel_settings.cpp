#include "panel_settings.h"
#include "config.h"
#include <Arduino.h>
#include <Preferences.h>

namespace Panel {
static constexpr auto storage = AIR_QUALITY_TEST ? "aq-ui-test" : "aq-ui";

Settings loadSettings() {
  Preferences prefs;
  Settings data;
  if (!prefs.begin(storage, true)) return {};
  const bool ok = prefs.getBytesLength("options") == sizeof(data) &&
                  prefs.getBytes("options", &data, sizeof(data)) == sizeof(data);
  prefs.end();
  if (ok && data.valid()) return data;
  Serial.println("Invalid panel settings, using defaults");
  return {};
}

bool saveSettings(const Settings& data) {
  Preferences prefs;
  if (!data.valid() || !prefs.begin(storage, false)) return false;
  const auto written = prefs.putBytes("options", &data, sizeof(data));
  prefs.end();
  return written == sizeof(data);
}
}
