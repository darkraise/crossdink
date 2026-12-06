#pragma once

#include <cstdint>

#include "dink/ui/Canvas.h"
#include "dink/ui/Toolkit.h"

namespace dink {

// What stands in place of Home, the Library and the reader while there is no
// card to read books from.
struct NoSdCardState {
  // A card is in the slot and cannot be read.
  bool unreadable = false;
};

// Try again raises Action::RetryCard and Power off Action::PowerOff.
void drawNoSdCard(ui::Canvas& canvas, ui::UiFrame& frame, const NoSdCardState& state);

}  // namespace dink
