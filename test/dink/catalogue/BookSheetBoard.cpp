#include <cstddef>
#include <cstdint>

#include "Catalogue.h"
#include "dink/screens/BookSheet.h"
#include "dink/screens/Library.h"
#include "dink/ui/DinkTokens.h"

// The Book sheet (UI-8) in the states of spec 3.8, over the Library as its
// board shows it populated.

namespace dink::boards {

namespace {

constexpr char kContract[] = "UI-8";

constexpr uint16_t kFirstGenerated = kSpecialBookCount;

constexpr char kLastReadEnglish[] = "2 Dec";
constexpr char kLastReadVietnamese[] = "2 thg 12";
constexpr char kAddedEnglish[] = "28 Nov 2026";
constexpr char kAddedVietnamese[] = "28 thg 11, 2026";
constexpr char kFormat[] = "EPUB";
constexpr char kSize[] = "1.4 MB";
constexpr char kFolder[] = "/Books/Fiction";

void show(BookSheetState& state, const Fixtures& fixtures, const BookSummary& book) {
  state.book = &book;
  state.cover = fixtures.cover(book.coverIndex, CoverSize::Tile);
}

void inProgress(BookSheetState&, const Fixtures&) {}

// The first generated book nobody has opened, with a cover when one has.
void unread(BookSheetState& state, const Fixtures& fixtures) {
  for (const bool covered : {true, false}) {
    for (size_t index = kFirstGenerated; index < fixtures.books.size(); ++index) {
      const BookSummary& book = fixtures.books[index];
      if (book.progressPermille != 0 || book.finished || (book.coverIndex >= 0) != covered) continue;
      show(state, fixtures, book);
      state.lastRead = nullptr;
      return;
    }
  }
}

void finished(BookSheetState& state, const Fixtures& fixtures) { show(state, fixtures, fixtures.books[kBookFinished]); }

void details(BookSheetState& state, const Fixtures&) { state.mode = BookSheetMode::Details; }

void asking(BookSheetState& state, const Fixtures&) { state.mode = BookSheetMode::ConfirmDelete; }

// A file the index has not read yet: its 120-character name stands in for
// the title, with no author, no cover and nothing read.
void worstCase(BookSheetState& state, const Fixtures& fixtures) {
  state.book = &fixtures.books[kBookFileNameOnly];
  state.cover = ui::GrayImage{0, 0, nullptr};
  state.lastRead = nullptr;
}

template <void (*adjust)(BookSheetState&, const Fixtures&)>
void draw(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  const LibraryState library = libraryInUse(fixtures);
  const bool vietnamese = canvas.lang() == ui::Lang::Vi;

  BookSheetState state;
  state.library = &library;
  // The sheet of a book on the page behind it: the first with a cover.
  const BookSummary* book = library.itemCount > 0 ? library.items[0].book : &fixtures.books[kBookEnglish];
  for (uint8_t i = 0; i < library.itemCount; ++i) {
    if (library.items[i].book->coverIndex < 0) continue;
    book = library.items[i].book;
    break;
  }
  show(state, fixtures, *book);
  state.lastRead = vietnamese ? kLastReadVietnamese : kLastReadEnglish;
  state.format = kFormat;
  state.size = kSize;
  state.added = vietnamese ? kAddedVietnamese : kAddedEnglish;
  state.folder = kFolder;
  adjust(state, fixtures);
  drawBookSheet(canvas, frame, state);
}

// Key focus walks the library's sixteen controls before it reaches the
// sheet's first action (BookSheet.ScriptedStatesReachTheirAction counts them).
constexpr InputStep kNext{InputStep::Key, 0, 0, kKeyFocusNext};
constexpr InputStep kFocusFirst[] = {kNext, kNext, kNext, kNext, kNext, kNext, kNext, kNext, kNext,
                                     kNext, kNext, kNext, kNext, kNext, kNext, kNext, kNext};

// The sheet's actions end a screen margin above the foot of the upright
// screen; a book in progress has five, and Mark finished is the second.
constexpr int16_t kScreenWidth = 684;
constexpr int16_t kScreenHeight = 1216;
constexpr int16_t kActionsShown = 5;
constexpr int16_t kPressedAction = 1;
constexpr int16_t kPressedY =
    kScreenHeight - tokens::kScreenMargin - (kActionsShown - kPressedAction) * tokens::kRowHeight;
constexpr InputStep kPressAction[] = {{InputStep::TouchDown, kScreenWidth / 2, kPressedY + tokens::kRowHeight / 2, 0}};

#define DINK_PLAIN(name, matrix, adjust) {name, kContract, matrix, kPagedList, false, nullptr, 0, draw<adjust>}
#define DINK_STATE(name, script) \
  {name, kContract, 0, kPagedList, false, script, sizeof(script) / sizeof(script[0]), draw<inProgress>}

constexpr StateDef kStates[] = {
    DINK_PLAIN("in-progress", kPopulated, inProgress),
    DINK_PLAIN("unread", 0, unread),
    DINK_PLAIN("finished", 0, finished),
    DINK_PLAIN("details", 0, details),
    DINK_PLAIN("delete", 0, asking),
    DINK_PLAIN("worst-case", kWorstCase | kLoading | kIndexing, worstCase),
    DINK_STATE("focus-first", kFocusFirst),
    DINK_STATE("pressed-action", kPressAction),
};

#undef DINK_STATE
#undef DINK_PLAIN

constexpr MatrixNote kNotes[] = {
    {kEmpty, false, nullptr, "a sheet always belongs to one book"},
    {kError, true, "E5", "an action that fails is boarded with the library's own actions"},
};

constexpr BoardDef kBookSheet{"book-sheet", "Book sheet",
                              kStates,      sizeof(kStates) / sizeof(kStates[0]),
                              kNotes,       sizeof(kNotes) / sizeof(kNotes[0])};

}  // namespace

const BoardDef& bookSheetBoard() { return kBookSheet; }

}  // namespace dink::boards
