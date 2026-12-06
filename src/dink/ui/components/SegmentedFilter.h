#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

// A choice of one among a few, drawn as one track. A tap raises the action
// with the segment's place as its value.
struct SegmentedFilterProps {
  // `count` labels, at most tokens::kFilterSegments.
  const StringId* labels = nullptr;
  uint8_t count = 0;
  uint8_t selected = 0;
  Action action = Action::SetFilter;
  uint8_t layer = 0;
};

void segmentedFilter(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SegmentedFilterProps& props);

}  // namespace dink::ui
