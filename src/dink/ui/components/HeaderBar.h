#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

struct HeaderAction {
  IconId icon = IconId::Count;
  Action action = Action::None;
  int16_t value = 0;
  // Shown as set, such as a bookmark on this page.
  bool on = false;
};

// The bar at the top of a screen: Back, a title and up to two actions.
struct HeaderBarProps {
  // A fixed title; StringId::Count shows `title` instead.
  StringId titleId = StringId::Count;
  // Data text such as a book's title, cut with an ellipsis.
  const char* title = nullptr;
  // Back raises Action::Back.
  bool back = true;
  // In reading order; the last one stands at the end of the bar.
  HeaderAction actions[2];
  uint8_t actionCount = 0;
  uint8_t layer = 0;
};

void headerBar(Canvas& canvas, UiFrame& frame, fui::Rect rect, const HeaderBarProps& props);

}  // namespace dink::ui
