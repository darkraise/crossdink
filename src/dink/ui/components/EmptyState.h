#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

struct EmptyStateProps {
  StringId title = StringId::NoBooksYet;
  // Action::None leaves the button out.
  Action action = Action::None;
  StringId actionLabel = StringId::AddBooks;
  int16_t value = 0;
  uint8_t layer = 0;
};

void emptyState(Canvas& canvas, UiFrame& frame, fui::Rect rect, const EmptyStateProps& props);

}  // namespace dink::ui
