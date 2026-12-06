#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

// One book in a list: its title over its author, and what stands at the end
// of the row.
struct BookRowProps {
  const char* title = nullptr;
  // Null or empty for a book that has none; the title then stands alone.
  const char* author = nullptr;
  // Formatted by the view, such as "62%"; null for none.
  const char* trailing = nullptr;
  // The New mark in place of `trailing`.
  bool isNew = false;
  Action action = Action::OpenBook;
  int16_t value = 0;
  uint8_t layer = 0;
  // A long press raises the action too, flagged in the event.
  bool hold = false;
};

void bookRow(Canvas& canvas, UiFrame& frame, fui::Rect rect, const BookRowProps& props);

}  // namespace dink::ui
