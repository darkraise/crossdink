#pragma once

#include <cstdint>

#include "dink/screens/ReadingPage.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Toolkit.h"

namespace dink {

// How a book's text is set, changed in a sheet over the page it changes.
struct TextSheetState {
  // The page behind the sheet. Its text size and margins are the ones the
  // sheet shows.
  ReadingPageState page;

  // The font in use, which of the fonts it is, counted from one, and how
  // many there are. With more than one the sheet pages through them.
  const char* fontName = nullptr;
  uint16_t font = 1;
  uint16_t fontCount = 1;

  uint8_t lineSpacingPercent = tokens::kLineSpacingDefault;
  bool justified = true;
  bool thisBookOnly = false;

  // The page is being laid out again after a change, and how far that is.
  bool applying = false;
  uint16_t appliedPermille = 0;
};

// The font row raises Action::ChooseFont and its pager PagePrev and PageNext;
// the steppers raise TextSizeDown and TextSizeUp, LineSpacingDown and
// LineSpacingUp, MarginDown and MarginUp; the two switches raise
// ToggleJustified and ToggleThisBookOnly; the progress raises Cancel.
void drawTextSheet(ui::Canvas& canvas, ui::UiFrame& frame, const TextSheetState& state);

}  // namespace dink
