#include <cstddef>
#include <cstdint>

#include "Catalogue.h"
#include "StandInText.h"
#include "dink/screens/Models.h"
#include "dink/screens/ReadingPage.h"
#include "dink/ui/DinkTokens.h"

// The Reading page (UI-5) in the states of spec 3.8, each shown upright and
// on its side. The text is a stand-in: public-domain prose typed in from
// memory (the opening of Lewis Carroll's "Alice's Adventures in Wonderland",
// 1865, and of Phạm Duy Tốn's "Sống chết mặc bay", 1918), set by the
// simulator's justifier and not by the reading engine.

namespace dink::boards {

namespace {

constexpr char kContract[] = "UI-5";

constexpr char kChapterEnglish[] = "Down the Rabbit-Hole";
constexpr char kChapterVietnamese[] = "Sống chết mặc bay";
constexpr uint16_t kMinutesLeft = 12;
constexpr uint16_t kProgress = 140;
constexpr uint16_t kOpened = 350;
constexpr int16_t kCoverShown = 0;

// Whose language the page's text is in.
enum class Prose : uint8_t { Interface, English, Vietnamese };

void plain(ReadingPageState&, const Fixtures&) {}

void footerPercent(ReadingPageState& state, const Fixtures&) { state.footer = ReadingFooter::Percent; }

void footerHidden(ReadingPageState& state, const Fixtures&) { state.footer = ReadingFooter::Hidden; }

void textSmallest(ReadingPageState& state, const Fixtures&) { state.textSizePx = tokens::kReaderTextMin; }

void textLargest(ReadingPageState& state, const Fixtures&) { state.textSizePx = tokens::kReaderTextMax; }

void marginNarrowest(ReadingPageState& state, const Fixtures&) { state.marginPx = tokens::kReaderMarginMin; }

void marginWidest(ReadingPageState& state, const Fixtures&) { state.marginPx = tokens::kReaderMarginMax; }

void chapterStart(ReadingPageState& state, const Fixtures&) { state.chapterStart = true; }

void picture(ReadingPageState& state, const Fixtures& fixtures) {
  state.image = fixtures.cover(kCoverShown, CoverSize::Hero);
}

void bookmarked(ReadingPageState& state, const Fixtures&) { state.bookmarked = true; }

// The largest text between the widest margins: the fewest words to a line.
void worstCase(ReadingPageState& state, const Fixtures&) {
  state.textSizePx = tokens::kReaderTextMax;
  state.marginPx = tokens::kReaderMarginMax;
}

// The three-mebibyte book of one chapter, which takes the longest to open.
void loading(ReadingPageState& state, const Fixtures& fixtures) {
  state.loading = true;
  state.openedPermille = kOpened;
  if (fixtures.books.size() > kBookSingleChapter) state.bookTitle = displayTitle(fixtures.books[kBookSingleChapter]);
}

void error(ReadingPageState& state, const Fixtures&) { state.error = true; }

template <void (*adjust)(ReadingPageState&, const Fixtures&), Prose prose>
void draw(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  ui::Lang lang = canvas.lang();
  if (prose == Prose::English) lang = ui::Lang::En;
  if (prose == Prose::Vietnamese) lang = ui::Lang::Vi;

  ReadingPageState state;
  state.chapterTitle = lang == ui::Lang::Vi ? kChapterVietnamese : kChapterEnglish;
  state.minutesLeft = kMinutesLeft;
  state.progressPermille = kProgress;
  adjust(state, fixtures);

  // Set for the screen in hand: upright and on its side break differently.
  sim::LaidOutPage page;
  if (!state.loading && !state.error &&
      sim::layOut(canvas.fonts().serif, sim::standInProse(lang).c_str(), state.textSizePx,
                  readingTextBlock(canvas, state), &page)) {
    state.lines = page.lines.data();
    state.lineCount = static_cast<uint16_t>(page.lines.size());
  }
  drawReadingPage(canvas, frame, state);
}

#define DINK_PAGE(name, matrix, adjust, prose) \
  {name, kContract, matrix, kStandInText, true, nullptr, 0, draw<adjust, prose>}

// Key focus and pressed have no state: the page holds nothing to focus, and
// a page turn replaces the page.
constexpr StateDef kStates[] = {
    DINK_PAGE("reading", kPopulated, plain, Prose::Interface),
    DINK_PAGE("footer-percent", 0, footerPercent, Prose::Interface),
    DINK_PAGE("footer-hidden", 0, footerHidden, Prose::Interface),
    DINK_PAGE("text-28", 0, textSmallest, Prose::Interface),
    DINK_PAGE("text-44", 0, plain, Prose::Interface),
    DINK_PAGE("text-72", 0, textLargest, Prose::Interface),
    DINK_PAGE("margin-24", 0, marginNarrowest, Prose::Interface),
    DINK_PAGE("margin-96", 0, marginWidest, Prose::Interface),
    DINK_PAGE("lang-en", 0, plain, Prose::English),
    DINK_PAGE("lang-vi", 0, plain, Prose::Vietnamese),
    DINK_PAGE("chapter-start", 0, chapterStart, Prose::Interface),
    DINK_PAGE("image", 0, picture, Prose::Interface),
    DINK_PAGE("bookmarked", 0, bookmarked, Prose::Interface),
    DINK_PAGE("worst-case", kWorstCase, worstCase, Prose::Vietnamese),
    DINK_PAGE("loading", kLoading, loading, Prose::Interface),
    DINK_PAGE("error", kError, error, Prose::Interface),
};

#undef DINK_PAGE

constexpr MatrixNote kNotes[] = {
    {kEmpty, true, "E6", "a book with no text is boarded with the reading engine"},
    {kIndexing, false, nullptr, "indexing pauses while a book is open (UX-7)"},
};

constexpr BoardDef kReadingPage{"reading-page", "Reading page",
                                kStates,        sizeof(kStates) / sizeof(kStates[0]),
                                kNotes,         sizeof(kNotes) / sizeof(kNotes[0])};

}  // namespace

const BoardDef& readingPageBoard() { return kReadingPage; }

}  // namespace dink::boards
