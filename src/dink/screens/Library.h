#pragma once

#include <cstdint>

#include "dink/screens/Models.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Toolkit.h"

namespace dink {

// In the order the filter shows them.
enum class LibraryFilter : uint8_t { Reading, Unread, Finished, All };
enum class LibrarySort : uint8_t { Recent, Title, Author };
enum class LibraryView : uint8_t { List, Grid, Folders };
enum class LibraryMode : uint8_t {
  Browse,
  // The search field and its keyboard in place of the filter and the tabs.
  Search,
  // The card holds no book.
  FirstUse,
  // The index could not be read.
  Error,
};

// One place on the page: a book, or a folder when `folder` names one.
struct LibraryItem {
  const BookSummary* book = nullptr;
  // Shown by the grid. Of no size for a book without a cover, and until a
  // cover is decoded.
  ui::GrayImage cover{0, 0, nullptr};
  const char* folder = nullptr;
  uint32_t folderBooks = 0;
};

// The view shows the page it is given: it filters, sorts and searches
// nothing itself.
struct LibraryState {
  LibraryMode mode = LibraryMode::Browse;
  LibraryFilter filter = LibraryFilter::Reading;
  LibrarySort sort = LibrarySort::Recent;
  LibraryView view = LibraryView::List;

  // The page's items: up to tokens::kLibraryRows in a list,
  // tokens::kLibraryGridItems in the grid, tokens::kSearchRows in a search.
  LibraryItem items[tokens::kLibraryGridItems];
  uint8_t itemCount = 0;
  // Counted from one. The pager is left out when there is one page.
  uint32_t page = 1;
  uint32_t pageCount = 1;

  // The sort sheet stands over the page.
  bool sortSheet = false;
  // The folder shown, by name; null at the top of the card.
  const char* folder = nullptr;
  // What has been typed into the search field.
  const char* query = nullptr;

  // Books indexed so far of those found, shown while `indexing`.
  bool indexing = false;
  uint32_t indexed = 0;
  uint32_t indexTotal = 0;
};

// A tap on a book raises Action::OpenBook and a tap on a folder
// Action::OpenFolder, each with the item's place on the page as its value. A
// long press on a book raises Action::OpenBook with the event's longPress set.
void drawLibrary(ui::Canvas& canvas, ui::UiFrame& frame, const LibraryState& state);

}  // namespace dink
