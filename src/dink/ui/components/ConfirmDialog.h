#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"

namespace dink::ui {

// A question that must be answered before anything else, over the screen.
struct ConfirmDialogProps {
  // Composed by the view, such as the question that names a book.
  const char* message = nullptr;
  StringId confirmLabel = StringId::DeleteBook;
  StringId cancelLabel = StringId::KeepBook;
  Action confirm = Action::Confirm;
  Action cancel = Action::Cancel;
  int16_t value = 0;
  uint8_t layer = tokens::kDialogLayer;
};

void confirmDialog(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ConfirmDialogProps& props);

}  // namespace dink::ui
