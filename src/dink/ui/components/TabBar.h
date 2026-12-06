#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

// The four tabs are always the same; a tap raises Action::OpenTab with the
// tab's place as its value.
struct TabBarProps {
  uint8_t current = 0;
  uint8_t layer = 0;
};

void tabBar(Canvas& canvas, UiFrame& frame, fui::Rect rect, const TabBarProps& props);

}  // namespace dink::ui
