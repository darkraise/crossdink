#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

// Work that takes a while, shown where it happens: what is being done, how
// far it is, and a way to stop it.
struct InlineProgressProps {
  StringId label = StringId::Opening;
  uint16_t permille = 0;
  // Action::None leaves the Cancel button out.
  Action cancel = Action::Cancel;
  int16_t value = 0;
  uint8_t layer = 0;
};

void inlineProgress(Canvas& canvas, UiFrame& frame, fui::Rect rect, const InlineProgressProps& props);

}  // namespace dink::ui
