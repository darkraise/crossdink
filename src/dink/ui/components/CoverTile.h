#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

struct CoverTileProps {
  const char* title = "";
  // A cover of no size shows the placeholder, in the same place.
  GrayImage cover{0, 0, nullptr};
  // Text under the cover, formatted by the caller; null leaves it out.
  const char* caption = nullptr;
  bool isNew = false;
  Action action = Action::OpenBook;
  int16_t value = 0;
  uint8_t layer = 0;
};

// The cover at the top of `rect`, the caption under it. The whole rectangle
// is the target.
void coverTile(Canvas& canvas, UiFrame& frame, fui::Rect rect, const CoverTileProps& props);

// A cover at its own size from the corner of `rect`, cut to `rect` when it is
// larger, or, for a cover of no size, a frame the size of `rect` holding the
// title. `ground` is what the cover stands on.
void coverArt(Canvas& canvas, fui::Rect rect, const GrayImage& cover, const char* title, Tone ground = Tone::Paper);

// The look's outline round a cover, or round a card: returns the rectangle
// its outer edge fills, which is `around` when the look has no outline.
fui::Rect coverFrame(Canvas& canvas, fui::Rect around);

// How tall a tile is, with or without the line under its cover.
int16_t coverTileHeight(Canvas& canvas, bool withCaption);

}  // namespace dink::ui
