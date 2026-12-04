#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

// A value set by dragging along a track. A finger held on the row raises the
// action on every frame, the event carrying its place in permille.
struct SliderRowProps {
  // Left out for the scrubber.
  StringId label = StringId::Count;
  // Formatted by the view: the value beside the label, or over the scrubber
  // the place a drag would land on. Null for none.
  const char* valueText = nullptr;
  uint16_t permille = 0;
  Action action = Action::Scrub;
  int16_t value = 0;
  uint8_t layer = 0;
  // Not enabled, the track is an empty outline and the row declares no target.
  bool enabled = true;
  // The chapter scrubber: the track alone, with what a drag aims at above it.
  bool scrubber = false;
};

void sliderRow(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SliderRowProps& props);

}  // namespace dink::ui
