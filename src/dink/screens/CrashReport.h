#pragma once

#include <cstdint>

#include "dink/ui/Canvas.h"
#include "dink/ui/Toolkit.h"

namespace dink {

// What the reader sees after the device restarted itself over a fault.
struct CrashReportState {
  // The book open at the fault failed again, so Home was opened in its place.
  bool bootLoop = false;
};

// Continue raises Action::ContinueReading and Home Action::GoHome; after a
// boot loop there is only Home.
void drawCrashReport(ui::Canvas& canvas, ui::UiFrame& frame, const CrashReportState& state);

}  // namespace dink
