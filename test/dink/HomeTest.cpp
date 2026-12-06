#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/screens/Home.h"
#include "dink/ui/Actions.h"
#include "dink/ui/Compose.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "support/Boards.h"
#include "support/Scene.h"

namespace {

namespace fui = dink::fui;
namespace tokens = dink::tokens;
using dink::Action;
using dink::boards::StateDef;
using dink::test::Scene;
using dink::ui::Lang;
using dink::ui::StringId;

const StateDef* homeState(const char* name) {
  const dink::boards::BoardDef* board = dink::test::findBoard("home");
  return board == nullptr ? nullptr : dink::test::findState(*board, name);
}

// One frame of the state over the scene's interaction buffer, left open so a
// test can ask it for a target's state.
void openFrame(Scene& scene, const StateDef& state, const fui::InputSnapshot& input) {
  scene.input = input;
  scene.frame =
      std::make_unique<dink::ui::UiFrame>(scene.canvas->target(), scene.device, scene.input, scene.interactions);
  scene.record = dink::ui::Record{};
  state.draw(*scene.canvas, *scene.frame, dink::boards::fixtures());
}

fui::InputSnapshot releasedAt(fui::Rect rect) {
  fui::InputSnapshot input{};
  input.touchReleased = true;
  input.touchX = static_cast<int16_t>(rect.x + rect.width / 2);
  input.touchY = static_cast<int16_t>(rect.y + rect.height / 2);
  return input;
}

struct Wanted {
  Action action;
  int16_t value;
};

std::vector<fui::Rect> hitsOf(const dink::ui::Record& record, Action action) {
  std::vector<fui::Rect> hits;
  for (const auto& target : record.targets) {
    if (target.action == static_cast<uint16_t>(action)) hits.push_back(target.hit);
  }
  return hits;
}

const dink::ui::RecordedLabel* labelOf(const dink::ui::Record& record, const std::string& text) {
  for (const dink::ui::RecordedLabel& label : record.labels) {
    if (label.text == text) return &label;
  }
  return nullptr;
}

std::string formatted(StringId pattern, Lang lang, uint32_t first, uint32_t second = 0) {
  char text[tokens::kTextBytes];
  dink::ui::formatText(text, sizeof(text), pattern, lang, first, second);
  return text;
}

}  // namespace

TEST(Format, NumbersAndPatterns) {
  char text[tokens::kTextBytes];
  dink::ui::formatProgress(text, sizeof(text), 480);
  EXPECT_STREQ(text, "48%");
  dink::ui::formatProgress(text, sizeof(text), 999);
  EXPECT_STREQ(text, "99%");
  dink::ui::formatProgress(text, sizeof(text), 1000);
  EXPECT_STREQ(text, "100%");
  dink::ui::formatPercent(text, sizeof(text), 9);
  EXPECT_STREQ(text, "9%");
  dink::ui::formatClock(text, sizeof(text), 21 * 60 + 4);
  EXPECT_STREQ(text, "21:04");
  dink::ui::formatClock(text, sizeof(text), 5);
  EXPECT_STREQ(text, "00:05");

  EXPECT_EQ(formatted(StringId::ReadingCount, Lang::En, 37), "Reading (37)");
  EXPECT_EQ(formatted(StringId::ReadingCount, Lang::En, 5012), "Reading (5,012)");
  EXPECT_EQ(formatted(StringId::ReadingCount, Lang::Vi, 1234567),
            "\xC4\x90"
            "ang \xC4\x91\xE1\xBB\x8D"
            "c (1.234.567)");
  EXPECT_EQ(formatted(StringId::MinutesLeftInChapter, Lang::En, 12), "12 min left in chapter");

  // A buffer too small keeps what fits and stays terminated.
  char small[4];
  dink::ui::formatClock(small, sizeof(small), 21 * 60 + 4);
  EXPECT_STREQ(small, "21:");
}

TEST(Home, ContinueReadingRaisesItsAction) {
  const StateDef* populated = homeState("populated");
  ASSERT_NE(populated, nullptr);
  Scene scene;
  openFrame(scene, *populated, fui::InputSnapshot{});
  scene.frame->finish();
  const std::vector<fui::Rect> hits = hitsOf(scene.record, Action::ContinueReading);
  ASSERT_EQ(hits.size(), 1u);

  openFrame(scene, *populated, releasedAt(hits[0]));
  const fui::ActionEvent raised = scene.frame->finish();
  EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::ContinueReading));
}

TEST(Home, ShelfTileRaisesOpenBookWithIndex) {
  const StateDef* populated = homeState("populated");
  ASSERT_NE(populated, nullptr);
  Scene scene;
  openFrame(scene, *populated, fui::InputSnapshot{});
  scene.frame->finish();
  const std::vector<fui::Rect> tiles = hitsOf(scene.record, Action::OpenBook);
  ASSERT_EQ(tiles.size(), 2u * tokens::kShelfTiles);
  // The Reading shelf comes first and runs left to right.
  EXPECT_GT(tiles[1].x, tiles[0].x);
  EXPECT_EQ(tiles[1].y, tiles[0].y);

  openFrame(scene, *populated, releasedAt(tiles[1]));
  const fui::ActionEvent raised = scene.frame->finish();
  EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::OpenBook));
  EXPECT_EQ(raised.value, 1);
}

TEST(Home, FocusOrderIsReadingOrder) {
  const StateDef* populated = homeState("populated");
  ASSERT_NE(populated, nullptr);
  std::vector<Wanted> order = {{Action::ContinueReading, 0}, {Action::OpenReadingShelf, 0}};
  for (int16_t tile = 0; tile < 2 * tokens::kShelfTiles; ++tile) order.push_back({Action::OpenBook, tile});
  for (int16_t tab = 0; tab < tokens::kTabCount; ++tab) order.push_back({Action::OpenTab, tab});
  ASSERT_EQ(order.size(), 14u);

  Scene scene;
  openFrame(scene, *populated, fui::InputSnapshot{});
  scene.frame->finish();
  for (size_t key = 0; key < order.size(); ++key) {
    fui::InputSnapshot next{};
    next.focusNext = true;
    openFrame(scene, *populated, next);
    scene.frame->finish();

    openFrame(scene, *populated, fui::InputSnapshot{});
    ASSERT_EQ(scene.record.targets.size(), order.size());
    size_t focused = 0;
    for (const auto& target : scene.record.targets) {
      const fui::State state = scene.frame->stateFor(static_cast<fui::ActionId>(target.action), target.value);
      if (!fui::hasState(state, fui::StateFocused)) continue;
      ++focused;
      EXPECT_EQ(target.action, static_cast<uint16_t>(order[key].action)) << "key " << key;
      EXPECT_EQ(target.value, order[key].value) << "key " << key;
    }
    EXPECT_EQ(focused, 1u) << "key " << key;
    scene.frame->finish();
  }
}

TEST(Home, WorstCaseWrapsAndEllipsises) {
  const StateDef* worst = homeState("worst-case");
  ASSERT_NE(worst, nullptr);
  EXPECT_NE(worst->matrix & dink::boards::kWorstCase, 0);
  const dink::BookSummary& longest = dink::boards::fixtures().books[dink::boards::kBookLongVietnamese];

  for (const Lang lang : {Lang::En, Lang::Vi}) {
    Scene scene(dink::ui::Theme::Light, lang);
    openFrame(scene, *worst, fui::InputSnapshot{});
    scene.frame->finish();

    // The title stands beside the hero's cover; the placeholder in the
    // cover's place and a shelf tile show the same text.
    const int16_t besideCover = static_cast<int16_t>(tokens::kScreenMargin + tokens::kCoverHeroWidth);
    const int16_t heroBottom = static_cast<int16_t>(tokens::kScreenMargin + tokens::kStatusStripHeight +
                                                    tokens::kSpace1 + tokens::kCoverHeroHeight);
    size_t titles = 0;
    for (const dink::ui::RecordedLabel& label : scene.record.labels) {
      if (label.text != longest.title || label.rect.x < besideCover || label.rect.y > heroBottom) continue;
      ++titles;
      EXPECT_EQ(label.lines, tokens::kTitleLines);
      EXPECT_TRUE(label.ellipsised);
    }
    EXPECT_EQ(titles, 1u);

    // Reading holds 37 books: four tiles and All.
    EXPECT_NE(labelOf(scene.record, formatted(StringId::ReadingCount, lang, 37)), nullptr);
    EXPECT_EQ(hitsOf(scene.record, Action::OpenReadingShelf).size(), 1u);
    size_t readingTiles = 0;
    for (const auto& target : scene.record.targets) {
      if (target.action == static_cast<uint16_t>(Action::OpenBook) && target.value < tokens::kShelfTiles) {
        ++readingTiles;
      }
    }
    EXPECT_EQ(readingTiles, static_cast<size_t>(tokens::kShelfTiles));
    EXPECT_NE(labelOf(scene.record, "0%"), nullptr);
    EXPECT_NE(labelOf(scene.record, "100%"), nullptr);
    // A book with no title is named by its file.
    EXPECT_NE(labelOf(scene.record, dink::boards::fixtures().books[dink::boards::kBookFileNameOnly].fileName), nullptr);
    EXPECT_TRUE(scene.record.truncatedLabels.empty());
    EXPECT_TRUE(scene.record.imageRects.size() > 0u);
  }
}

TEST(Home, EverythingStaysInsideTheBody) {
  const dink::boards::BoardDef* board = dink::test::findBoard("home");
  ASSERT_NE(board, nullptr);
  for (uint16_t s = 0; s < board->stateCount; ++s) {
    const StateDef* state = &board->states[s];
    const char* name = state->name;
    Scene scene(dink::ui::Theme::Light, Lang::Vi);
    openFrame(scene, *state, fui::InputSnapshot{});
    scene.frame->finish();
    const fui::Rect body = dink::ui::screenBody(*scene.canvas);
    for (const dink::ui::RecordedLabel& label : scene.record.labels) {
      EXPECT_GE(label.rect.y, body.y) << name << " " << label.text;
      EXPECT_LE(label.rect.bottom(), body.bottom()) << name << " " << label.text;
    }
    // The tab bar is the last thing on the screen and nothing reaches into it.
    const std::vector<fui::Rect> tabs = hitsOf(scene.record, Action::OpenTab);
    ASSERT_EQ(tabs.size(), static_cast<size_t>(tokens::kTabCount));
    for (const fui::Rect& tile : hitsOf(scene.record, Action::OpenBook)) {
      EXPECT_LE(tile.bottom() + tokens::kTargetGap, tabs[0].y) << name;
    }
  }
}

TEST(Home, BoardHoldsEveryState) {
  struct Expected {
    const char* name;
    uint8_t matrix;
  };
  const Expected expected[] = {
      {"populated", dink::boards::kPopulated},
      {"first-use", dink::boards::kEmpty},
      {"nothing-in-progress", dink::boards::kEmpty},
      {"one-book", 0},
      {"worst-case", dink::boards::kWorstCase},
      {"loading", dink::boards::kLoading},
      {"indexing", dink::boards::kIndexing},
      {"error", dink::boards::kError},
      {"undo", 0},
      {"battery-low", 0},
      {"battery-charging", 0},
      {"focus-continue", 0},
      {"focus-tile", 0},
      {"focus-tab", 0},
      {"pressed-tile", 0},
  };
  const dink::boards::BoardDef* board = dink::test::findBoard("home");
  ASSERT_NE(board, nullptr);
  ASSERT_EQ(board->stateCount, sizeof(expected) / sizeof(expected[0]));
  for (uint16_t s = 0; s < board->stateCount; ++s) {
    EXPECT_STREQ(board->states[s].name, expected[s].name);
    EXPECT_EQ(board->states[s].matrix, expected[s].matrix) << expected[s].name;
  }
}

TEST(Home, LoadingHasNoLayoutShift) {
  const StateDef* populated = homeState("populated");
  const StateDef* loading = homeState("loading");
  ASSERT_NE(populated, nullptr);
  ASSERT_NE(loading, nullptr);
  Scene shown;
  openFrame(shown, *populated, fui::InputSnapshot{});
  shown.frame->finish();
  Scene waiting;
  openFrame(waiting, *loading, fui::InputSnapshot{});
  waiting.frame->finish();

  ASSERT_EQ(waiting.record.targets.size(), shown.record.targets.size());
  for (size_t i = 0; i < shown.record.targets.size(); ++i) {
    const auto& was = shown.record.targets[i];
    const auto& now = waiting.record.targets[i];
    EXPECT_EQ(now.action, was.action) << i;
    EXPECT_EQ(now.value, was.value) << i;
    EXPECT_EQ(now.hit.x, was.hit.x) << i;
    EXPECT_EQ(now.hit.y, was.hit.y) << i;
    EXPECT_EQ(now.hit.width, was.hit.width) << i;
    EXPECT_EQ(now.hit.height, was.hit.height) << i;
  }
  // No cover is decoded yet, and every text of the populated screen is there.
  EXPECT_GT(shown.record.imageRects.size(), 0u);
  EXPECT_TRUE(waiting.record.imageRects.empty());
  for (const dink::ui::RecordedLabel& label : shown.record.labels) {
    EXPECT_NE(labelOf(waiting.record, label.text), nullptr) << label.text;
  }
}

TEST(Home, OneBookHidesTheReadingShelf) {
  const StateDef* oneBook = homeState("one-book");
  ASSERT_NE(oneBook, nullptr);
  Scene scene;
  openFrame(scene, *oneBook, fui::InputSnapshot{});
  scene.frame->finish();
  EXPECT_EQ(hitsOf(scene.record, Action::ContinueReading).size(), 1u);
  EXPECT_TRUE(hitsOf(scene.record, Action::OpenReadingShelf).empty());
  EXPECT_EQ(labelOf(scene.record, formatted(StringId::ReadingCount, Lang::En, 1)), nullptr);
  for (const auto& target : scene.record.targets) {
    if (target.action != static_cast<uint16_t>(Action::OpenBook)) continue;
    EXPECT_GE(target.value, tokens::kShelfTiles);
  }
  // The book is still the newest one added.
  EXPECT_EQ(hitsOf(scene.record, Action::OpenBook).size(), 1u);
}

TEST(Home, EmptyStatesOfferTheirAction) {
  struct Expected {
    const char* state;
    StringId title;
    Action action;
    size_t tiles;
  };
  const Expected expected[] = {
      {"first-use", StringId::NoBooksYet, Action::AddBooks, 0},
      {"nothing-in-progress", StringId::NothingInProgress, Action::OpenLibrary, tokens::kShelfTiles},
  };
  for (const Expected& wanted : expected) {
    const StateDef* state = homeState(wanted.state);
    ASSERT_NE(state, nullptr) << wanted.state;
    EXPECT_NE(state->matrix & dink::boards::kEmpty, 0);
    Scene scene;
    openFrame(scene, *state, fui::InputSnapshot{});
    scene.frame->finish();
    EXPECT_NE(labelOf(scene.record, dink::ui::tr(wanted.title, Lang::En)), nullptr) << wanted.state;
    EXPECT_TRUE(hitsOf(scene.record, Action::ContinueReading).empty()) << wanted.state;
    EXPECT_EQ(hitsOf(scene.record, Action::OpenBook).size(), wanted.tiles) << wanted.state;
    const std::vector<fui::Rect> hits = hitsOf(scene.record, wanted.action);
    ASSERT_EQ(hits.size(), 1u) << wanted.state;

    openFrame(scene, *state, releasedAt(hits[0]));
    EXPECT_EQ(scene.frame->finish().action, static_cast<fui::ActionId>(wanted.action)) << wanted.state;
  }
}

TEST(Home, IndexingLineStandsAboveTheTabBar) {
  const StateDef* indexing = homeState("indexing");
  ASSERT_NE(indexing, nullptr);
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    Scene scene(dink::ui::Theme::Light, lang);
    openFrame(scene, *indexing, fui::InputSnapshot{});
    scene.frame->finish();
    const dink::ui::RecordedLabel* line =
        labelOf(scene.record, formatted(StringId::IndexingProgress, lang, 1240, 5012));
    ASSERT_NE(line, nullptr);
    EXPECT_FALSE(line->ellipsised);
    const std::vector<fui::Rect> tabs = hitsOf(scene.record, Action::OpenTab);
    ASSERT_EQ(tabs.size(), static_cast<size_t>(tokens::kTabCount));
    EXPECT_LE(line->rect.bottom(), tabs[0].y);
    for (const fui::Rect& tile : hitsOf(scene.record, Action::OpenBook)) EXPECT_LE(tile.bottom(), line->rect.y);
    EXPECT_TRUE(scene.record.truncatedLabels.empty());
  }
  EXPECT_EQ(formatted(StringId::IndexingProgress, Lang::En, 1240, 5012), "Indexing 1,240 of 5,012");
}

TEST(Home, UndoToastRaisesUndo) {
  const StateDef* undo = homeState("undo");
  ASSERT_NE(undo, nullptr);
  Scene scene;
  openFrame(scene, *undo, fui::InputSnapshot{});
  scene.frame->finish();
  EXPECT_NE(labelOf(scene.record, dink::ui::tr(StringId::MarkedFinished, Lang::En)), nullptr);
  const std::vector<fui::Rect> hits = hitsOf(scene.record, Action::Undo);
  ASSERT_EQ(hits.size(), 1u);
  // The toast stands on the shelf: no cover is recorded under its action.
  const int16_t x = static_cast<int16_t>(hits[0].x + hits[0].width / 2);
  const int16_t y = static_cast<int16_t>(hits[0].y + hits[0].height / 2);
  for (const fui::Rect& image : scene.record.imageRects) EXPECT_FALSE(image.contains(x, y));

  openFrame(scene, *undo, releasedAt(hits[0]));
  EXPECT_EQ(scene.frame->finish().action, static_cast<fui::ActionId>(Action::Undo));
}

TEST(Home, ErrorToastNamesTheBook) {
  const StateDef* error = homeState("error");
  ASSERT_NE(error, nullptr);
  Scene scene;
  openFrame(scene, *error, fui::InputSnapshot{});
  scene.frame->finish();
  size_t messages = 0;
  for (const dink::ui::RecordedLabel& label : scene.record.labels) {
    if (label.text.rfind("Couldn't open ", 0) != 0) continue;
    ++messages;
    const std::string ending = ". The file is missing.";
    ASSERT_GT(label.text.size(), ending.size());
    EXPECT_EQ(label.text.substr(label.text.size() - ending.size()), ending);
    EXPECT_FALSE(label.ellipsised);
    EXPECT_LE(label.lines, tokens::kMessageLines);
  }
  EXPECT_EQ(messages, 1u);
  EXPECT_TRUE(hitsOf(scene.record, Action::Undo).empty());
}

TEST(Format, QuotedTextIsCutToItsBudget) {
  char text[tokens::kMessageBytes];
  dink::ui::formatQuoting(text, sizeof(text), StringId::CouldntOpenMissing, Lang::En, "Dune", 24);
  EXPECT_STREQ(text, "Couldn't open Dune. The file is missing.");
  // Characters are counted, not bytes, and a cut title says so.
  dink::ui::formatQuoting(text, sizeof(text), StringId::CouldntOpenMissing, Lang::En,
                          "S\xE1\xBB\x91 \xC4\x90\xE1\xBB\x8F", 4);
  EXPECT_STREQ(text, "Couldn't open S\xE1\xBB\x91 \xC4\x90.... The file is missing.");
  dink::ui::formatQuoting(text, sizeof(text), StringId::CouldntOpenMissing, Lang::En, nullptr, 4);
  EXPECT_STREQ(text, "Couldn't open . The file is missing.");
}

TEST(Format, QuotingCountsALetterWithItsMarksOnce) {
  // The dataset's decomposed title is 24 letters once each is joined with its marks.
  const char* decomposed = dink::boards::fixtures().books[dink::boards::kBookDecomposed].title;
  const std::string joined = dink::ui::composed(decomposed);
  ASSERT_NE(joined, decomposed);

  char fromParts[tokens::kMessageBytes];
  char fromLetters[tokens::kMessageBytes];
  for (const uint8_t budget : {uint8_t{24}, uint8_t{19}, uint8_t{4}}) {
    dink::ui::formatQuoting(fromParts, sizeof(fromParts), StringId::CouldntOpenMissing, Lang::En, decomposed, budget);
    dink::ui::formatQuoting(fromLetters, sizeof(fromLetters), StringId::CouldntOpenMissing, Lang::En, joined.c_str(),
                            budget);
    EXPECT_STREQ(fromParts, fromLetters) << static_cast<int>(budget);
  }
  dink::ui::formatQuoting(fromParts, sizeof(fromParts), StringId::CouldntOpenMissing, Lang::En, decomposed, 24);
  EXPECT_EQ(std::string(fromParts).find("..."), std::string::npos) << fromParts;
}

TEST(Format, ProgressStopsAtTheEnd) {
  char text[tokens::kTextBytes];
  dink::ui::formatProgress(text, sizeof(text), tokens::kPermilleMax);
  EXPECT_STREQ(text, "100%");
  dink::ui::formatProgress(text, sizeof(text), 2600);
  EXPECT_STREQ(text, "100%");
}
