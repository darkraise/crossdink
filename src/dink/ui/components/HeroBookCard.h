#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

struct HeroBookCardProps {
  const char* title = "";
  // Null or empty leaves no gap.
  const char* author = nullptr;
  // A cover of no size shows the placeholder, in the same place.
  GrayImage cover{0, 0, nullptr};
  uint16_t progressPermille = 0;
  // Text the caller has formatted; null leaves the line out.
  const char* progressText = nullptr;
  const char* timeLeft = nullptr;
  Action action = Action::ContinueReading;
  int16_t value = 0;
  uint8_t layer = 0;
};

// The whole card is one target; its Continue reading button shows the focus
// ring and the press.
void heroBookCard(Canvas& canvas, UiFrame& frame, fui::Rect rect, const HeroBookCardProps& props);

}  // namespace dink::ui
