#pragma once

#include <cstdint>

#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Toolkit.h"

namespace dink {

enum class ReadingFooter : uint8_t {
  // Chapter, time left in the chapter and percentage.
  Full,
  Percent,
  Hidden,
};

// One page of a book. The view lays out no text: whoever owns the book sets
// the lines into readingTextBlock() and passes them in.
struct ReadingPageState {
  const ui::ReadingLine* lines = nullptr;
  uint16_t lineCount = 0;
  uint16_t textSizePx = tokens::kReaderTextDefault;
  int16_t marginPx = tokens::kReaderMarginDefault;

  ReadingFooter footer = ReadingFooter::Full;
  // The chapter the page belongs to, named in the footer.
  const char* chapterTitle = nullptr;
  // The page opens the chapter: its title stands over the text as a heading.
  bool chapterStart = false;
  uint16_t minutesLeft = 0;
  uint16_t progressPermille = 0;

  bool bookmarked = false;
  // A picture on the page, over the text; of no size for none.
  ui::GrayImage image{0, 0, nullptr};

  // The book is still being opened: its title and how far the work is.
  bool loading = false;
  const char* bookTitle = nullptr;
  uint16_t openedPermille = 0;
  // The book could not be opened.
  bool error = false;
};

// Where the page's text goes: inside the margins, under the chapter heading
// and the picture when the page has them, over the footer.
fui::Rect readingTextBlock(ui::Canvas& canvas, const ReadingPageState& state);

// The page declares no target: a tap or a key on it is the reader's, not a
// control's. Loading raises Action::CancelOpen and the error
// Action::OpenLibrary.
void drawReadingPage(ui::Canvas& canvas, ui::UiFrame& frame, const ReadingPageState& state);

}  // namespace dink
