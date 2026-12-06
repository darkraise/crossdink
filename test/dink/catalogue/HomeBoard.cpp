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

constexpr uint32_t kIndexed = 1240;
constexpr uint32_t kIndexTotal = 5012;
constexpr uint8_t kBatteryLow = 9;
constexpr uint8_t kBatteryCharging = 46;

HomeBook bookAt(const Fixtures& fixtures, uint16_t index, CoverSize size) {
  const BookSummary& book = fixtures.books[index];
  return HomeBook{&book, fixtures.cover(book.coverIndex, size)};
}

// The record Continue reading opens in ordinary use: the first generated one
// that has a cover.
uint16_t heroIndex(const Fixtures& fixtures) {
  for (uint16_t index = kFirstGenerated; index <= kLastGenerated; ++index) {
    if (fixtures.books[index].coverIndex >= 0) return index;
  }
  return kFirstGenerated;
}

// A shelf in ordinary use: the records that have a cover come first, in their
// own order, and the ones without fill what is left.
HomeState populated(const Fixtures& fixtures) {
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
HomeState worstCase(const Fixtures& fixtures) {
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

// A card with no book on it.
HomeState firstUse(const Fixtures& fixtures) {
  const HomeState shown = populated(fixtures);
  HomeState state;
  state.firstUse = true;
  state.battery = shown.battery;
  state.clockMinute = shown.clockMinute;
  return state;
}

// Books on the card, none of them opened yet.
HomeState nothingInProgress(const Fixtures& fixtures) {
  HomeState state = populated(fixtures);
  state.hero = HomeBook{};
  state.hasHero = false;
  state.heroMinutesLeft = 0;
  state.readingCount = 0;
  return state;
}

// The one book on the card is being read: it is the hero, the whole Reading
// shelf and the whole Recently added shelf.
HomeState oneBook(const Fixtures& fixtures) {
  HomeState state = populated(fixtures);
  const HomeBook only = bookAt(fixtures, heroIndex(fixtures), CoverSize::Tile);
  for (uint8_t i = 0; i < tokens::kShelfTiles; ++i) {
    state.reading[i] = HomeBook{};
    state.recent[i] = HomeBook{};
  }
  state.reading[0] = only;
  state.readingCount = 1;
  state.recent[0] = only;
  state.recentCount = 1;
  return state;
}

// The populated screen before a cover is decoded.
HomeState loading(const Fixtures& fixtures) {
  HomeState state = populated(fixtures);
  state.hero.cover = HomeBook{}.cover;
  for (uint8_t i = 0; i < tokens::kShelfTiles; ++i) {
    state.reading[i].cover = HomeBook{}.cover;
    state.recent[i].cover = HomeBook{}.cover;
  }
  return state;
}

HomeState indexing(const Fixtures& fixtures) {
  HomeState state = populated(fixtures);
  state.indexing = true;
  state.indexed = kIndexed;
  state.indexTotal = kIndexTotal;
  return state;
}

// The hero's file is gone from the card.
HomeState error(const Fixtures& fixtures) {
  HomeState state = populated(fixtures);
  state.toast = HomeToast::MissingFile;
  state.toastTitle = displayTitle(*state.hero.book);
  return state;
}

HomeState undo(const Fixtures& fixtures) {
  HomeState state = populated(fixtures);
  state.toast = HomeToast::MarkedFinished;
  return state;
}

HomeState batteryLow(const Fixtures& fixtures) {
  HomeState state = populated(fixtures);
  state.battery = kBatteryLow;
  state.batteryLow = true;
  return state;
}

HomeState batteryCharging(const Fixtures& fixtures) {
  HomeState state = populated(fixtures);
  state.battery = kBatteryCharging;
  state.charging = true;
  return state;
}

template <HomeState (*make)(const Fixtures&)>
void draw(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  drawHome(canvas, frame, make(fixtures));
}

// Focus moves in reading order: Continue reading, All, the eight tiles, then
// the tabs, of which Home comes first.
constexpr InputStep kNext{InputStep::Key, 0, 0, kKeyFocusNext};
constexpr InputStep kFocusContinue[] = {kNext};
constexpr InputStep kFocusTile[] = {kNext, kNext, kNext};
constexpr InputStep kFocusTab[] = {kNext, kNext, kNext, kNext, kNext, kNext, kNext, kNext, kNext, kNext, kNext, kNext};

// The middle of the first cover on the Reading shelf.
constexpr int16_t kFirstTileX = tokens::kScreenMargin + tokens::kCoverTileWidth / 2;
constexpr int16_t kFirstTileY = tokens::kScreenMargin + tokens::kStatusStripHeight + tokens::kSpace2 +
                                tokens::kCoverHeroHeight + tokens::kTargetGap + tokens::kTouchTarget +
                                tokens::kTargetGap + tokens::kCoverTileHeight / 2;
constexpr InputStep kPressTile[] = {{InputStep::TouchDown, kFirstTileX, kFirstTileY, 0}};

#define DINK_PLAIN(name, matrix, make) {name, kContract, matrix, 0, false, nullptr, 0, draw<make>}
#define DINK_STATE(name, script) \
  {name, kContract, 0, 0, false, script, sizeof(script) / sizeof(script[0]), draw<populated>}

constexpr StateDef kStates[] = {
    DINK_PLAIN("populated", kPopulated, populated),
    DINK_PLAIN("first-use", kEmpty, firstUse),
    DINK_PLAIN("nothing-in-progress", kEmpty, nothingInProgress),
    DINK_PLAIN("one-book", 0, oneBook),
    DINK_PLAIN("worst-case", kWorstCase, worstCase),
    DINK_PLAIN("loading", kLoading, loading),
    DINK_PLAIN("indexing", kIndexing, indexing),
    DINK_PLAIN("error", kError, error),
    DINK_PLAIN("undo", 0, undo),
    DINK_PLAIN("battery-low", 0, batteryLow),
    DINK_PLAIN("battery-charging", 0, batteryCharging),
    DINK_STATE("focus-continue", kFocusContinue),
    DINK_STATE("focus-tile", kFocusTile),
    DINK_STATE("focus-tab", kFocusTab),
    DINK_STATE("pressed-tile", kPressTile),
};

#undef DINK_STATE
#undef DINK_PLAIN

constexpr BoardDef kHome{"home", "Home", kStates, sizeof(kStates) / sizeof(kStates[0]), nullptr, 0};

}  // namespace

HomeState homeInUse(const Fixtures& fixtures) { return populated(fixtures); }

const BoardDef& homeBoard() { return kHome; }

}  // namespace dink::boards
