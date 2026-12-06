#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

// What a list with more items than fit shows in place of scrolling.
struct PagerProps {
  // The page shown, counted from one, and how many there are.
  uint32_t page = 1;
  uint32_t pageCount = 1;
  // StringId::PageOf as the view formatted it; null for none.
  const char* label = nullptr;
  uint8_t layer = 0;
  // Not enabled, neither button can be used, whatever the page.
  bool enabled = true;
};

void pager(Canvas& canvas, UiFrame& frame, fui::Rect rect, const PagerProps& props);

}  // namespace dink::ui
