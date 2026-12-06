#pragma once

#include <cstdint>

#include "dink/screens/Models.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/Toolkit.h"

namespace dink {

// What the panel keeps showing while the device sleeps.
struct SleepScreenState {
  // The book last open. Null for none.
  const BookSummary* book = nullptr;
  // Its cover at the Sleep size; of no size for a book without one, and
  // until a cover is decoded.
  ui::GrayImage cover{0, 0, nullptr};
  // An image the owner chose: shown alone, in place of the book.
  ui::GrayImage image{0, 0, nullptr};
  bool batteryLow = false;
};

// The screen declares no target: only the power key ends sleep.
void drawSleepScreen(ui::Canvas& canvas, ui::UiFrame& frame, const SleepScreenState& state);

}  // namespace dink
