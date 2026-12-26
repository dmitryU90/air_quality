#include "../sketch_air_quality/timing.h"
#include "../sketch_air_quality/sensor_validation.h"
#include "../sketch_air_quality/button.h"
#include "../sketch_air_quality/panel_state.h"

constexpr uint64_t rollover = 1ULL << 32;
constexpr bool buttonEdges() {
  Button key;
  return !key.update(true, rollover - 20) &&
         !key.update(false, rollover - 15) &&
         !key.update(true, rollover - 10) &&
         !key.update(true, rollover + 19) &&
         key.update(true, rollover + 20) && key.pressed &&
         !key.update(true, rollover + 1000) &&
         !key.update(false, rollover + 1001) &&
         !key.update(true, rollover + 1003) &&
         !key.update(false, rollover + 1004) &&
         key.update(false, rollover + 1034) && !key.pressed;
}
static_assert(buttonEdges());

constexpr bool panelNavigation() {
  using namespace Panel;
  State ui;
  ui.activity = rollover - 100;
  const auto t = ui.activity;
  if (ui.light(t+29999) != Light::Normal || ui.light(t+30000) != Light::Dim ||
      ui.light(t+59999) != Light::Dim || ui.light(t+60000) != Light::Sleep) return false;
  ui.press(2, t+60001);
  if (ui.page != Page::Overview || ui.light(t+60001) != Light::Normal) return false;
  ui.press(1, t+61000);
  if (ui.page != Page::Network) return false;
  ui.press(2, t+62000);
  if (ui.page != Page::Overview) return false;
  ui.press(2, t+92000);
  if (ui.page != Page::Gas || ui.light(t+92000) != Light::Normal) return false;
  ui.press(3, t+93000);
  if (!ui.pollOk(false, t+93100)) return false;
  ui.press(4, t+153100);
  if (ui.page != Page::Gas || !ui.filtered) return false;
  ui.press(4, t+154000);
  if (!ui.pollBack(false, t+154100)) return false;
  return ui.page == Page::Overview && ui.filtered;
}
static_assert(panelNavigation());

constexpr bool diagnosticNavigation() {
  using namespace Panel;
  State ui;
  const auto t = rollover - 1000;
  ui.activity = t;
  ui.press(2, t);
  ui.press(3, t+100);
  if (ui.pollOk(true, t+2099) || ui.filtered) return false;
  if (!ui.pollOk(true, t+2100) || ui.view != View::Menu) return false;
  if (ui.pollOk(false, t+2200) || ui.filtered) return false;
  ui.press(1, t+2300);
  if (ui.section != Section::Bus) return false;
  ui.press(2, t+2400);
  ui.press(3, t+2500);
  ui.pollOk(false, t+2600);
  if (ui.section != Section::Sensors || ui.view != View::Detail) return false;
  ui.press(1, t+2700);
  if (ui.sensor != 4) return false;
  ui.press(2, t+2800);
  if (ui.sensor != 0) return false;
  ui.press(3, t+2900);
  ui.pollOk(false, t+3000);
  if (ui.view != View::Menu) return false;
  ui.press(4, t+3100);
  if (ui.view != View::Pages || ui.page != Page::Gas || ui.filtered) return false;
  ui.press(3, t+63100);
  if (ui.pollOk(true, t+65100) || ui.pollOk(false, t+65200)) return false;
  ui.press(3, t+66000);
  return ui.pollOk(false, t+67999) && ui.filtered && ui.view == View::Pages;
}
static_assert(diagnosticNavigation());

constexpr bool optionsNavigation() {
  using namespace Panel;
  State ui;
  const auto t = rollover - 1000;
  ui.activity = t;
  ui.page = Page::Climate;
  ui.press(4, t);
  if (ui.pollBack(true, t+1999) || !ui.pollBack(true, t+2000) ||
      ui.pollBack(false, t+2100) || ui.view != View::Options) return false;
  ui.press(3, t+2200);
  ui.pollOk(false, t+2300);
  ui.press(2, t+2400);
  if (ui.draft.value[Contrast] != 50 || ui.settings.value[Contrast] != 35) return false;
  ui.press(4, t+2500);
  if (ui.view != View::Options || ui.saveRequested) return false;
  ui.press(1, t+2600);
  if (ui.item != Reset) return false;
  ui.press(3, t+2700);
  ui.pollOk(false, t+2800);
  ui.press(3, t+2900);
  ui.pollOk(false, t+3000);
  if (ui.saveRequested || ui.view != View::Options) return false;
  ui.settings.value[Contrast] = 75;
  ui.press(3, t+3100);
  ui.pollOk(false, t+3200);
  ui.press(2, t+3300);
  ui.press(3, t+3400);
  ui.pollOk(false, t+3500);
  return ui.saveRequested && ui.draft.value[Contrast] == 35 &&
         ui.settings.value[Contrast] == 75 && ui.page == Page::Climate;
}
static_assert(optionsNavigation());

constexpr bool validOptions() {
  using namespace Panel;
  Settings data;
  for (int i = 0; i < Reset; ++i) {
    for (int j = 0; j < 12; ++j) {
      data.adjust(i, j < 6 ? 1 : -1);
      if (!data.valid()) return false;
    }
  }
  data.value[SleepAfter] = data.value[DimAfter];
  if (data.valid()) return false;
  data = Settings{};
  data.value[LedMode] = 99;
  if (data.valid()) return false;
  data = Settings{};
  data.version = 2;
  return !data.valid();
}
static_assert(validOptions());

constexpr bool scrollAndSleep() {
  using namespace Panel;
  State ui;
  if (ui.scroll(10000)) return false;
  ui.settings.value[Scroll] = 5;
  if (ui.scroll(4999) || !ui.scroll(5000) || ui.page != Page::Gas) return false;
  if (ui.scroll(60000) || ui.light(60000) != Light::Sleep) return false;
  ui.press(4, 61000);
  if (ui.pollBack(true, 63000) || ui.view != View::Pages) return false;
  ui.press(4, 64000);
  ui.pollBack(true, 66000);
  return !ui.scroll(72000) && ui.view == View::Options;
}
static_assert(scrollAndSleep());

constexpr bool panelExpiry() {
  Panel::Reading live, filtered;
  if (!isnan(live.get(1))) return false;
  live.save(0, rollover);
  live.save(NAN, rollover+60000);
  filtered.save(42, rollover+300000);
  return live.get(rollover+899999) == 0 && isnan(live.get(rollover+900000)) &&
         filtered.get(rollover+900000) == 42;
}
static_assert(panelExpiry());
static_assert(nextDeadline(0, 0, 60000) == 60000);
static_assert(nextDeadline(60000, 59999, 60000) == 60000);
static_assert(nextDeadline(60000, 180005, 60000) == 240000);
static_assert(nextDeadline(rollover - 10, rollover + 20, 60000) == rollover + 59990);
static_assert(freshMeasurement(rollover + 1, rollover - 1));
static_assert(!freshMeasurement(rollover + 360001, rollover));
static_assert(!freshMeasurement(0, 1));
static_assert(backoff(5000, 60000) == 10000);
static_assert(backoff(40000, 60000) == 60000);
static_assert(backoff(240000, 300000) == 300000);
static_assert(validClimate(20, 55));
static_assert(!validClimate(-46.58f, 55));
static_assert(!validClimate(20, -5.81f));
static_assert(!validClimate(NAN, 55));
static_assert(!validClimate(20, INFINITY));
static_assert(validPressure(23, 1013));
static_assert(!validPressure(23, 0));
static_assert(validGas(400, 0));
static_assert(!validGas(0, 0));
static_assert(gasStartupZero(0, 0, true, 60000));
static_assert(gasStartupZero(0, 0, true, 180000));
static_assert(gasStartupZero(0, 0, true, CCS811_STARTUP_GRACE_MS - 1));
static_assert(!gasStartupZero(0, 0, true, CCS811_STARTUP_GRACE_MS));
static_assert(!gasStartupZero(0, 0, false, 120000));
static_assert(!gasStartupZero(0, 1, true, 60000));
static_assert(!gasStartupZero(400, 0, true, 60000));
static_assert(!validGas(65535, 65535));
