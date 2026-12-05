#pragma once

#include <cstdint>

#include "dink/ui/Canvas.h"
#include "dink/ui/Toolkit.h"

namespace dink {

// What takes the screen over at the critical battery level.
struct LowBatteryState {
  // Plugged in: the level is shown while it rises.
  bool charging = false;
  uint8_t percent = 0;
};

// The screen offers nothing to tap: it ends when there is charge to read by.
void drawLowBattery(ui::Canvas& canvas, ui::UiFrame& frame, const LowBatteryState& state);

}  // namespace dink
