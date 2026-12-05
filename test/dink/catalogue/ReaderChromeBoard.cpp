#include <cstddef>
#include <cstdint>

#include "Catalogue.h"
#include "StandInText.h"
#include "dink/screens/Models.h"
#include "dink/screens/ReaderChrome.h"
#include "dink/ui/DinkTokens.h"

// The Reader chrome (UI-6) in the states of spec 3.8: the two bars over the
// page the Reading page board shows as `reading`, built the same way so the
// page between the bars is that page. Upright only; the chrome over a page on
// its side is not boarded in E1.

namespace dink::boards {

namespace {

constexpr char kContract[] = "UI-6";

constexpr char kTitleEnglish[] = "Wonderland";
constexpr char kTitleVietnamese[] = "Sống chết mặc bay";
constexpr char kChapterEnglish[] = "Down the Rabbit-Hole";
constexpr char kChapterVietnamese[] = "Sống chết mặc bay";
constexpr uint16_t kMinutesLeft = 12;
constexpr uint16_t kProgress = 140;
constexpr uint16_t kChapter = 1;
constexpr uint16_t kAimedChapter = 9;
constexpr uint16_t kAimedAt = 710;

void plain(ReaderChromeState&, const Fixtures&) {}

void longTitle(ReaderChromeState& state, const Fixtures& fixtures) {
  if (fixtures.books.size() > kBookLongVietnamese) state.bookTitle = displayTitle(fixtures.books[kBookLongVietnamese]);
}

void bookmarked(ReaderChromeState& state, const Fixtures&) { state.page.bookmarked = true; }

void scrubbing(ReaderChromeState& state, const Fixtures&) {
  state.scrubbing = true;
  state.scrubChapter = kAimedChapter;
  state.scrubPermille = kAimedAt;
}

// A book that is one run of text: no chapter to name on the bar or the page.
void noChapters(ReaderChromeState& state, const Fixtures&) {
  state.chapter = 0;
  state.page.chapterTitle = nullptr;
}

template <void (*adjust)(ReaderChromeState&, const Fixtures&)>
void draw(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  const bool vietnamese = canvas.lang() == ui::Lang::Vi;
  ReaderChromeState state;
  state.bookTitle = vietnamese ? kTitleVietnamese : kTitleEnglish;
  state.chapter = kChapter;
  state.page.chapterTitle = vietnamese ? kChapterVietnamese : kChapterEnglish;
  state.page.minutesLeft = kMinutesLeft;
  state.page.progressPermille = kProgress;
  adjust(state, fixtures);

  sim::LaidOutPage page;
  if (sim::layOut(canvas.fonts().serif, sim::standInProse(canvas.lang()).c_str(), state.page.textSizePx,
                  readingTextBlock(canvas, state.page), &page)) {
    state.page.lines = page.lines.data();
    state.page.lineCount = static_cast<uint16_t>(page.lines.size());
  }
  drawReaderChrome(canvas, frame, state);
}

// Focus moves in the order the bars declare their targets: Back, Bookmark,
// Find, the scrubber, then Contents, Text, Light and More.
constexpr InputStep kNext{InputStep::Key, 0, 0, kKeyFocusNext};
constexpr InputStep kFocusBack[] = {kNext};
constexpr InputStep kFocusScrubber[] = {kNext, kNext, kNext, kNext};
constexpr InputStep kFocusText[] = {kNext, kNext, kNext, kNext, kNext, kNext};

// Where the bottom bar's two rows stand on the upright screen.
constexpr int16_t kScreenWidth = 684;
constexpr int16_t kScreenHeight = 1216;
constexpr int16_t kButtonRowY = kScreenHeight - tokens::kSpace2 - tokens::kTouchTarget;
constexpr int16_t kScrubberRowY = kButtonRowY - tokens::kTargetGap - tokens::kTouchTarget;
constexpr int16_t kSideStep = tokens::kTouchTarget + tokens::kTargetGap;
constexpr int16_t kTrackX = tokens::kScreenMargin + kSideStep;
constexpr int16_t kTrackWidth = kScreenWidth - 2 * tokens::kScreenMargin - 2 * kSideStep;

// Contents is the first button, and at least a touch target wide.
constexpr InputStep kPressContents[] = {{InputStep::TouchDown, tokens::kScreenMargin + tokens::kTouchTarget / 2,
                                         kButtonRowY + tokens::kTouchTarget / 2, 0}};
constexpr InputStep kDragScrubber[] = {{InputStep::TouchDown, kTrackX + kTrackWidth* kAimedAt / tokens::kPermilleMax,
                                        kScrubberRowY + tokens::kTouchTarget / 2, 0}};

#define DINK_PLAIN(name, matrix, adjust) {name, kContract, matrix, kStandInText, false, nullptr, 0, draw<adjust>}
#define DINK_STATE(name, script, adjust) \
  {name, kContract, 0, kStandInText, false, script, sizeof(script) / sizeof(script[0]), draw<adjust>}

constexpr StateDef kStates[] = {
    DINK_PLAIN("shown", kPopulated, plain),
    DINK_PLAIN("long-title", kWorstCase, longTitle),
    DINK_PLAIN("bookmarked", 0, bookmarked),
    DINK_STATE("scrubbing", kDragScrubber, scrubbing),
    DINK_PLAIN("no-chapters", kEmpty, noChapters),
    DINK_STATE("focus-back", kFocusBack, plain),
    DINK_STATE("focus-scrubber", kFocusScrubber, plain),
    DINK_STATE("focus-text", kFocusText, plain),
    DINK_STATE("pressed-contents", kPressContents, plain),
};

#undef DINK_STATE
#undef DINK_PLAIN

constexpr MatrixNote kNotes[] = {
    {kLoading, false, nullptr, "the chrome opens only over a page already shown"},
    {kError, false, nullptr, "the chrome raises actions and shows no result of its own"},
    {kIndexing, false, nullptr, "indexing pauses while a book is open (UX-7)"},
};

constexpr BoardDef kReaderChrome{"reader-chrome", "Reader chrome",
                                 kStates,         sizeof(kStates) / sizeof(kStates[0]),
                                 kNotes,          sizeof(kNotes) / sizeof(kNotes[0])};

}  // namespace

const BoardDef& readerChromeBoard() { return kReaderChrome; }

}  // namespace dink::boards
