#include <cstdint>

#include "Catalogue.h"
#include "dink/screens/Home.h"
#include "dink/ui/DinkTokens.h"

// Home (UI-3) in the states of spec 3.8.

namespace dink::boards {

namespace {

constexpr char kContract[] = "UI-3";

// The generated records the populated state draws from, after the special
// ones: the hero, then the two shelves.
constexpr uint16_t kFirstGenerated = 8;
constexpr uint16_t kLastGenerated = 20;
constexpr uint8_t kPopulatedBooks = 1 + 2 * tokens::kShelfTiles;
constexpr uint16_t kWorstCaseReading = 37;
constexpr uint16_t kWorstCaseRecent = 212;

HomeBook bookAt(const Fixtures& fixtures, uint16_t index, CoverSize size) {
  const BookSummary& book = fixtures.books[index];
  return HomeBook{&book, fixtures.cover(book.coverIndex, size)};
}

}  // namespace

// A shelf in ordinary use: the records that have a cover come first, in their
// own order, and the ones without fill what is left.
HomeState homePopulated(const Fixtures& fixtures) {
  uint16_t picked[kPopulatedBooks] = {};
  uint8_t count = 0;
  for (const bool covered : {true, false}) {
    for (uint16_t index = kFirstGenerated; index <= kLastGenerated && count < kPopulatedBooks; ++index) {
      if ((fixtures.books[index].coverIndex >= 0) == covered) picked[count++] = index;
    }
  }

  HomeState state;
  state.hero = bookAt(fixtures, picked[0], CoverSize::Hero);
  state.hasHero = true;
  state.heroMinutesLeft = 12;
  for (uint8_t i = 0; i < tokens::kShelfTiles; ++i) {
    state.reading[i] = bookAt(fixtures, picked[1 + i], CoverSize::Tile);
    state.recent[i] = bookAt(fixtures, picked[1 + tokens::kShelfTiles + i], CoverSize::Tile);
  }
  state.readingCount = tokens::kShelfTiles;
  state.recentCount = tokens::kShelfTiles;
  state.battery = 82;
  state.clockMinute = 21 * 60 + 4;
  return state;
}

// The longest title with no author and no cover, a shelf of 37, a book named
// by its file, progress at both ends, and the widest clock and battery text.
HomeState homeWorstCase(const Fixtures& fixtures) {
  constexpr uint16_t kReading[tokens::kShelfTiles] = {kBookFileNameOnly, kBookFinished, kBookDecomposed,
                                                      kBookMissingGlyph};
  constexpr uint16_t kRecent[tokens::kShelfTiles] = {kBookEnglish, kBookVietnamese, kBookSingleChapter,
                                                     kBookLongVietnamese};
  HomeState state;
  state.hero = bookAt(fixtures, kBookLongVietnamese, CoverSize::Hero);
  state.hasHero = true;
  state.heroMinutesLeft = 599;
  for (uint8_t i = 0; i < tokens::kShelfTiles; ++i) {
    state.reading[i] = bookAt(fixtures, kReading[i], CoverSize::Tile);
    state.recent[i] = bookAt(fixtures, kRecent[i], CoverSize::Tile);
  }
  state.readingCount = kWorstCaseReading;
  state.recentCount = kWorstCaseRecent;
  state.battery = 100;
  state.clockMinute = 23 * 60 + 59;
  return state;
}

namespace {

void drawPopulated(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  drawHome(canvas, frame, homePopulated(fixtures));
}

void drawWorstCase(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  drawHome(canvas, frame, homeWorstCase(fixtures));
}

constexpr StateDef kStates[] = {
    {"populated", kContract, kPopulated, 0, false, nullptr, 0, drawPopulated},
    {"worst-case", kContract, kWorstCase, 0, false, nullptr, 0, drawWorstCase},
};

constexpr BoardDef kHome{"home", "Home", kStates, sizeof(kStates) / sizeof(kStates[0]), nullptr, 0};

}  // namespace

const BoardDef& homeBoard() { return kHome; }

}  // namespace dink::boards
