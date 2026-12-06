#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

// A panel that rises from the bottom of the screen over what is shown there.
struct SheetProps {
  // StringId::Count leaves the title out.
  StringId title = StringId::Count;
};

void sheet(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SheetProps& props);

// Where the sheet's own content goes: under its grabber and title, inside
// the screen margin.
fui::Rect sheetContent(Canvas& canvas, fui::Rect rect, const SheetProps& props);

// The bare ground of a bar that stands over a page: paper over what the page
// drew there, with no panel, grabber or outline.
void overlayBand(Canvas& canvas, fui::Rect rect);

}  // namespace dink::ui
