#include <cstddef>
#include <cstdint>

#include "Catalogue.h"
#include "dink/screens/Library.h"
#include "dink/ui/DinkTokens.h"

// The Library (UI-4) in the states of spec 3.8.

namespace dink::boards {

namespace {

constexpr char kContract[] = "UI-4";

// Ordinary states draw from the generated records, after the special ones.
constexpr size_t kFirstGenerated = kSpecialBookCount;

constexpr uint32_t kIndexed = 1240;
constexpr uint32_t kIndexTotal = 5012;

// What a search for "so do" finds: the marks of the first are folded away.
constexpr BookSummary kSoDo{"Số Đỏ", "Vũ Trọng Phụng", "so-do.epub", -1, 140, 412 * 1024, 20, false, false};
constexpr BookSummary kSoDoEnglish{
    "So Do You Believe in Ghosts", "Ada Lindqvist", "so-do-you-believe.epub", -1, 0, 655 * 1024, 12, true, false};
// Found on the card and not read yet: only the file's name is known.
constexpr BookSummary kUnreadFiles[] = {
    {"", "", "dune-frank-herbert.epub", -1, 0, 0, 0, false, false},
    {"", "", "tat-den-ngo-tat-to.epub", -1, 0, 0, 0, false, false},
};
constexpr char kFolderName[] = "Văn học Việt Nam";
constexpr LibraryItem kFolders[] = {
    {nullptr, {0, 0, nullptr}, "Vũ Trọng Phụng", 6},
    {nullptr, {0, 0, nullptr}, "Nam Cao", 14},
    {nullptr, {0, 0, nullptr}, "Truyện ngắn", 1240},
};

bool keeps(const BookSummary& book, LibraryFilter filter) {
  switch (filter) {
    case LibraryFilter::Reading:
      return !book.finished && book.progressPermille > 0;
    case LibraryFilter::Unread:
      return !book.finished && book.progressPermille == 0;
    case LibraryFilter::Finished:
      return book.finished;
    case LibraryFilter::All:
      break;
  }
  return true;
}

uint8_t pageSize(LibraryView view) {
  return view == LibraryView::Grid ? tokens::kLibraryGridItems : tokens::kLibraryRows;
}

uint32_t pagesFor(size_t books, uint8_t perPage) {
  const size_t pages = (books + perPage - 1) / perPage;
  return pages == 0 ? 1 : static_cast<uint32_t>(pages);
}

LibraryItem itemOf(const Fixtures& fixtures, const BookSummary& book, LibraryView view) {
  LibraryItem item;
  item.book = &book;
  if (view == LibraryView::Grid) item.cover = fixtures.cover(book.coverIndex, CoverSize::Tile);
  return item;
}

// The first page of the generated books `filter` keeps, in their own order.
LibraryState browse(const Fixtures& fixtures, LibraryFilter filter, LibraryView view) {
  LibraryState state;
  state.filter = filter;
  state.view = view;
  const uint8_t perPage = pageSize(view);
  size_t kept = 0;
  for (size_t index = kFirstGenerated; index < fixtures.books.size(); ++index) {
    const BookSummary& book = fixtures.books[index];
    if (!keeps(book, filter)) continue;
    if (state.itemCount < perPage) state.items[state.itemCount++] = itemOf(fixtures, book, view);
    ++kept;
  }
  state.pageCount = pagesFor(kept, perPage);
  return state;
}

LibraryState populatedList(const Fixtures& fixtures) {
  return browse(fixtures, LibraryFilter::Reading, LibraryView::List);
}

LibraryState populatedGrid(const Fixtures& fixtures) {
  return browse(fixtures, LibraryFilter::Reading, LibraryView::Grid);
}

LibraryState filterUnread(const Fixtures& fixtures) {
  return browse(fixtures, LibraryFilter::Unread, LibraryView::List);
}

LibraryState filterFinished(const Fixtures& fixtures) {
  return browse(fixtures, LibraryFilter::Finished, LibraryView::List);
}

LibraryState filterAll(const Fixtures& fixtures) { return browse(fixtures, LibraryFilter::All, LibraryView::List); }

LibraryState sortSheet(const Fixtures& fixtures) {
  LibraryState state = populatedList(fixtures);
  state.sortSheet = true;
  return state;
}

// Inside a folder: the folders it holds come first, then its own books.
LibraryState folders(const Fixtures& fixtures) {
  LibraryState state;
  state.filter = LibraryFilter::All;
  state.view = LibraryView::Folders;
  state.folder = kFolderName;
  for (const LibraryItem& folder : kFolders) state.items[state.itemCount++] = folder;
  if (fixtures.books.size() > kBookVietnamese) {
    state.items[state.itemCount++] = itemOf(fixtures, fixtures.books[kBookVietnamese], LibraryView::List);
  }
  return state;
}

LibraryState searchResults(const Fixtures&) {
  LibraryState state;
  state.mode = LibraryMode::Search;
  state.query = "so do";
  state.items[state.itemCount++].book = &kSoDo;
  state.items[state.itemCount++].book = &kSoDoEnglish;
  return state;
}

LibraryState searchNone(const Fixtures&) {
  LibraryState state;
  state.mode = LibraryMode::Search;
  state.query = "xyzzy";
  return state;
}

LibraryState emptyFirstUse(const Fixtures&) {
  LibraryState state;
  state.mode = LibraryMode::FirstUse;
  return state;
}

// Books on the card, none of them finished.
LibraryState emptyFiltered(const Fixtures&) {
  LibraryState state;
  state.filter = LibraryFilter::Finished;
  return state;
}

// The index is still being built: what it has reached is listed, and a file
// it has not opened yet goes by its name.
LibraryState indexing(const Fixtures& fixtures) {
  LibraryState state = browse(fixtures, LibraryFilter::All, LibraryView::List);
  uint8_t place = tokens::kLibraryRows;
  for (const BookSummary& file : kUnreadFiles) {
    if (place == 0) break;
    state.items[--place].book = &file;
  }
  state.indexing = true;
  state.indexed = kIndexed;
  state.indexTotal = kIndexTotal;
  state.pageCount = pagesFor(kIndexed, tokens::kLibraryRows);
  return state;
}

// The grid before a cover is decoded.
LibraryState loading(const Fixtures& fixtures) {
  LibraryState state = populatedGrid(fixtures);
  for (LibraryItem& item : state.items) item.cover = LibraryItem{}.cover;
  return state;
}

// All 5,000 books: the longest title, a book named by its file, a title with
// a character no bundled face holds, and Vietnamese written both ways.
LibraryState worstCase(const Fixtures& fixtures) {
  constexpr uint16_t kRows[tokens::kLibraryRows] = {kBookLongVietnamese, kBookFileNameOnly, kBookMissingGlyph,
                                                    kBookDecomposed};
  LibraryState state;
  state.filter = LibraryFilter::All;
  if (fixtures.books.size() < kSpecialBookCount) return state;
  for (const uint16_t index : kRows) {
    state.items[state.itemCount++] = itemOf(fixtures, fixtures.books[index], LibraryView::List);
  }
  state.pageCount = pagesFor(fixtures.books.size(), tokens::kLibraryRows);
  return state;
}

LibraryState error(const Fixtures&) {
  LibraryState state;
  state.mode = LibraryMode::Error;
  return state;
}

template <LibraryState (*make)(const Fixtures&)>
void draw(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  drawLibrary(canvas, frame, make(fixtures));
}

// Focus moves in reading order: Search, the four filters, the sort and the
// view, then the rows.
constexpr InputStep kNext{InputStep::Key, 0, 0, kKeyFocusNext};
constexpr InputStep kFocusFilter[] = {kNext, kNext};
constexpr InputStep kFocusRow[] = {kNext, kNext, kNext, kNext, kNext, kNext, kNext, kNext};

// The middle of the first row.
constexpr int16_t kFirstRowX = tokens::kScreenMargin + tokens::kTouchTarget;
constexpr int16_t kFirstRowY = tokens::kScreenMargin + tokens::kHeaderHeight + tokens::kTargetGap +
                               tokens::kTouchTarget + tokens::kTargetGap + tokens::kTouchTarget + tokens::kSpace1 +
                               tokens::kRowHeight / 2;
constexpr InputStep kPressRow[] = {{InputStep::TouchDown, kFirstRowX, kFirstRowY, 0}};

#define DINK_PLAIN(name, matrix, flags, make) {name, kContract, matrix, flags, false, nullptr, 0, draw<make>}
#define DINK_STATE(name, script) \
  {name, kContract, 0, kPagedList, false, script, sizeof(script) / sizeof(script[0]), draw<populatedList>}

constexpr StateDef kStates[] = {
    DINK_PLAIN("populated-list", kPopulated, kPagedList, populatedList),
    DINK_PLAIN("populated-grid", kPopulated, kPagedList, populatedGrid),
    DINK_PLAIN("filter-unread", 0, kPagedList, filterUnread),
    DINK_PLAIN("filter-finished", 0, kPagedList, filterFinished),
    DINK_PLAIN("filter-all", 0, kPagedList, filterAll),
    DINK_PLAIN("sort", 0, kPagedList, sortSheet),
    DINK_PLAIN("folders", 0, 0, folders),
    DINK_PLAIN("search-results", 0, 0, searchResults),
    DINK_PLAIN("search-none", 0, 0, searchNone),
    DINK_PLAIN("empty-first-use", kEmpty, 0, emptyFirstUse),
    DINK_PLAIN("empty-filtered", kEmpty, 0, emptyFiltered),
    DINK_PLAIN("indexing", kIndexing, kPagedList, indexing),
    DINK_PLAIN("loading", kLoading, kPagedList, loading),
    DINK_PLAIN("worst-case", kWorstCase, kPagedList, worstCase),
    DINK_PLAIN("error", kError, 0, error),
    DINK_STATE("focus-row", kFocusRow),
    DINK_STATE("focus-filter", kFocusFilter),
    DINK_STATE("pressed-row", kPressRow),
};

#undef DINK_STATE
#undef DINK_PLAIN

constexpr BoardDef kLibrary{"library", "Library", kStates, sizeof(kStates) / sizeof(kStates[0]), nullptr, 0};

}  // namespace

LibraryState libraryInUse(const Fixtures& fixtures) { return populatedList(fixtures); }

const BoardDef& libraryBoard() { return kLibrary; }

}  // namespace dink::boards
