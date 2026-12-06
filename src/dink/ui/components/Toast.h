#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

struct ToastProps {
  // The fixed message, shown when `text` is null.
  StringId message = StringId::MarkedFinished;
  // A message the caller has composed, such as one naming a book.
  const char* text = nullptr;
  // Action::None leaves the button out.
  Action action = Action::None;
  StringId actionLabel = StringId::Undo;
  int16_t value = 0;
  uint8_t layer = 0;
};

void toast(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ToastProps& props);

}  // namespace dink::ui
