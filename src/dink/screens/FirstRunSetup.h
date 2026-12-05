#pragma once

#include <cstdint>

#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Toolkit.h"

namespace dink {

// In the order the steps are taken; there are tokens::kSetupSteps of them.
enum class SetupStep : uint8_t { Language, Font, TapZones };

// What the device asks before the first book is opened. The view lays out no
// text: whoever owns the fonts sets the sample into setupSampleBlock() and
// passes its lines in.
struct FirstRunSetupState {
  SetupStep step = SetupStep::Language;

  // The language chosen so far.
  ui::Lang language = ui::Lang::En;

  // The reading font chosen so far, and a sample set in it.
  const char* fontName = nullptr;
  const ui::ReadingLine* sample = nullptr;
  uint16_t sampleLineCount = 0;
  uint16_t sampleSizePx = tokens::kReaderTextDefault;

  // The hand that holds the device: the tap zones are mirrored for the left.
  bool leftHanded = false;
};

// Where the font step's sample goes.
fui::Rect setupSampleBlock(ui::Canvas& canvas);

// A choice raises Action::SetupChoose with its place: the two languages, the
// font's row, the two hands. Back raises Action::SetupBack and is not offered
// on the first step; Next raises Action::SetupNext, and on the last step
// Start reading raises Action::SetupFinish.
void drawFirstRunSetup(ui::Canvas& canvas, ui::UiFrame& frame, const FirstRunSetupState& state);

}  // namespace dink
