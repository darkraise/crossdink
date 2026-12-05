#include <cstddef>
#include <cstdint>

#include "Catalogue.h"
#include "StandInText.h"
#include "dink/screens/TextSheet.h"
#include "dink/ui/DinkTokens.h"

// The Text sheet (UI-8) in the states of spec 3.8, over the page the Reading
// page board shows as `reading`, built the same way so the page above the
// sheet is that page. Upright only; a sheet over a page on its side is not
// boarded in E1.

namespace dink::boards {

namespace {

constexpr char kContract[] = "UI-8";

constexpr char kChapterEnglish[] = "Down the Rabbit-Hole";
constexpr char kChapterVietnamese[] = "Sống chết mặc bay";
constexpr uint16_t kMinutesLeft = 12;
constexpr uint16_t kProgress = 140;
constexpr char kBundledFont[] = "Literata";
constexpr uint16_t kApplied = 350;

// What a card full of fonts with long names holds; the sheet shows one at a
// time.
constexpr const char* kCardFonts[] = {
    "Literata",
    "Bitter",
    "Noto Serif Display ExtraCondensed SemiBold Italic",
    "Source Serif 4 Variable Optical Size Caption",
    "Be Vietnam Pro ExtraLight Italic",
    "IBM Plex Serif Condensed Medium Italic",
    "Libre Baskerville Old Style Figures Regular",
    "Crimson Pro Variable Weight Roman Display",
    "EB Garamond Twelve Point Small Capitals",
    "Merriweather Ultra Black Condensed Oblique",
    "Playfair Display SemiCondensed ExtraBold Italic",
    "Atkinson Hyperlegible Next Mono Variable",
};
constexpr uint16_t kCardFontCount = sizeof(kCardFonts) / sizeof(kCardFonts[0]);
constexpr uint16_t kCardFontShown = 3;

void plain(TextSheetState&, const Fixtures&) {}

void smallest(TextSheetState& state, const Fixtures&) { state.page.textSizePx = tokens::kReaderTextMin; }

void largest(TextSheetState& state, const Fixtures&) { state.page.textSizePx = tokens::kReaderTextMax; }

// Every value at its end and a card font with a long name in use.
void worstCase(TextSheetState& state, const Fixtures&) {
  state.fontName = kCardFonts[kCardFontShown - 1];
  state.font = kCardFontShown;
  state.fontCount = kCardFontCount;
  state.page.textSizePx = tokens::kReaderTextMax;
  state.page.marginPx = tokens::kReaderMarginMax;
  state.lineSpacingPercent = tokens::kLineSpacingMax;
  state.thisBookOnly = true;
}

void applying(TextSheetState& state, const Fixtures&) {
  state.applying = true;
  state.appliedPermille = kApplied;
}

template <void (*adjust)(TextSheetState&, const Fixtures&)>
void draw(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  TextSheetState state;
  state.fontName = kBundledFont;
  state.page.chapterTitle = canvas.lang() == ui::Lang::Vi ? kChapterVietnamese : kChapterEnglish;
  state.page.minutesLeft = kMinutesLeft;
  state.page.progressPermille = kProgress;
  adjust(state, fixtures);

  sim::LaidOutPage page;
  if (sim::layOut(canvas.fonts().serif, sim::standInProse(canvas.lang()).c_str(), state.page.textSizePx,
                  readingTextBlock(canvas, state.page), &page)) {
    state.page.lines = page.lines.data();
    state.page.lineCount = static_cast<uint16_t>(page.lines.size());
  }
  drawTextSheet(canvas, frame, state);
}

// With one font the sheet's targets are, in order: the font row, then the
// two buttons of the size stepper.
constexpr InputStep kNext{InputStep::Key, 0, 0, kKeyFocusNext};
constexpr InputStep kFocusSize[] = {kNext, kNext};

// The sheet's rows end a screen margin above the foot of the upright screen;
// with one font and nothing being applied there are six, the font's first.
constexpr int16_t kScreenWidth = 684;
constexpr int16_t kScreenHeight = 1216;
constexpr int16_t kRowsShown = 6;
constexpr int16_t kFontRowY = kScreenHeight - tokens::kScreenMargin - kRowsShown * tokens::kRowHeight;
constexpr InputStep kPressFont[] = {{InputStep::TouchDown, kScreenWidth / 2, kFontRowY + tokens::kRowHeight / 2, 0}};

#define DINK_PLAIN(name, matrix, flags, adjust) \
  {name, kContract, matrix, kStandInText | (flags), false, nullptr, 0, draw<adjust>}
#define DINK_STATE(name, script) \
  {name, kContract, 0, kStandInText, false, script, sizeof(script) / sizeof(script[0]), draw<plain>}

constexpr StateDef kStates[] = {
    DINK_PLAIN("open", kPopulated, 0, plain),      DINK_PLAIN("limit-min", 0, 0, smallest),
    DINK_PLAIN("limit-max", 0, 0, largest),        DINK_PLAIN("worst-case", kWorstCase, kPagedList, worstCase),
    DINK_PLAIN("applying", kLoading, 0, applying), DINK_STATE("focus-size", kFocusSize),
    DINK_STATE("pressed-font", kPressFont),
};

#undef DINK_STATE
#undef DINK_PLAIN

constexpr MatrixNote kNotes[] = {
    {kEmpty, false, nullptr, "the bundled fonts are always listed"},
    {kError, true, "E6", "a card font that cannot be loaded is boarded with the reading engine"},
    {kIndexing, false, nullptr, "indexing pauses while a book is open (UX-7)"},
};

constexpr BoardDef kTextSheet{"text-sheet", "Text sheet",
                              kStates,      sizeof(kStates) / sizeof(kStates[0]),
                              kNotes,       sizeof(kNotes) / sizeof(kNotes[0])};

}  // namespace

const BoardDef& textSheetBoard() { return kTextSheet; }

}  // namespace dink::boards
