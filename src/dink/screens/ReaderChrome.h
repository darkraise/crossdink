#pragma once

#include <cstdint>

#include "dink/screens/ReadingPage.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/Toolkit.h"

namespace dink {

// The two bars a reader brings up over a page.
struct ReaderChromeState {
  // The page behind the bars. Its bookmark is the one the top bar shows as
  // set, and its progress the place the bottom bar names.
  ReadingPageState page;
  const char* bookTitle = nullptr;
  // The number of the chapter the page is in; none for a book without
  // chapters, whose scrubber takes the chapter label's room.
  uint16_t chapter = 0;

  // A finger is on the scrubber: where lifting it would land.
  bool scrubbing = false;
  uint16_t scrubChapter = 0;
  uint16_t scrubPermille = 0;
};

// The top bar raises Action::Back, ToggleBookmark and FindInBook; the bottom
// bar raises Scrub from its scrubber and OpenContents, OpenTextSheet,
// OpenLight and OpenMore from its buttons.
void drawReaderChrome(ui::Canvas& canvas, ui::UiFrame& frame, const ReaderChromeState& state);

}  // namespace dink
