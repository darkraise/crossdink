#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/screens/Library.h"
#include "dink/ui/Actions.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/SearchKeyboard.h"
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

const StateDef* libraryState(const char* name) {
  const dink::boards::BoardDef* board = dink::test::findBoard("library");
  return board == nullptr ? nullptr : dink::test::findState(*board, name);
}

// One frame of the state over the scene's interaction buffer, left open so a
// test can read what it raises.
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

std::vector<fui::Rect> hitsOf(const dink::ui::Record& record, Action action) {
  std::vector<fui::Rect> hits;
  for (const auto& target : record.targets) {
    if (target.action == static_cast<uint16_t>(action)) hits.push_back(target.hit);
  }
  return hits;
}

bool holds(fui::Rect outer, fui::Rect inner) {
  return inner.x >= outer.x && inner.y >= outer.y && inner.right() <= outer.right() && inner.bottom() <= outer.bottom();
}

// The label that shows `text` inside one of `within`.
const dink::ui::RecordedLabel* labelWithin(const dink::ui::Record& record, const std::string& text,
                                           const std::vector<fui::Rect>& within) {
  for (const dink::ui::RecordedLabel& label : record.labels) {
    if (label.text != text) continue;
    for (const fui::Rect& outer : within) {
      if (holds(outer, label.rect)) return &label;
    }
  }
  return nullptr;
}

std::string formatted(StringId pattern, Lang lang, uint32_t first, uint32_t second = 0) {
  char text[tokens::kTextBytes];
  dink::ui::formatText(text, sizeof(text), pattern, lang, first, second);
  return text;
}

struct WantedState {
  const char* name;
  uint8_t matrix;
};

}  // namespace

TEST(Library, BoardHoldsEveryState) {
  using namespace dink::boards;
  const BoardDef* board = dink::test::findBoard("library");
  ASSERT_NE(board, nullptr);
  const WantedState wanted[] = {
      {"populated-list", kPopulated},
      {"populated-grid", kPopulated},
      {"filter-unread", 0},
      {"filter-finished", 0},
      {"filter-all", 0},
      {"sort", 0},
      {"folders", 0},
      {"search-results", 0},
      {"search-none", 0},
      {"empty-first-use", kEmpty},
      {"empty-filtered", kEmpty},
      {"indexing", kIndexing},
      {"loading", kLoading},
      {"worst-case", kWorstCase},
      {"error", kError},
      {"focus-row", 0},
      {"focus-filter", 0},
      {"pressed-row", 0},
  };
  const size_t count = sizeof(wanted) / sizeof(wanted[0]);
  ASSERT_EQ(board->stateCount, count);
  for (size_t i = 0; i < count; ++i) {
    EXPECT_STREQ(board->states[i].name, wanted[i].name);
    EXPECT_EQ(board->states[i].matrix, wanted[i].matrix) << wanted[i].name;
  }
}

TEST(Library, WorstCasePagesFiveThousandBooks) {
  const StateDef* worst = libraryState("worst-case");
  ASSERT_NE(worst, nullptr);
  Scene scene;
  openFrame(scene, *worst, fui::InputSnapshot{});
  scene.frame->finish();

  EXPECT_TRUE(scene.record.pager);
  EXPECT_FALSE(scene.record.scrollIndicator);
  const std::vector<fui::Rect> rows = hitsOf(scene.record, Action::OpenBook);
  ASSERT_FALSE(rows.empty());
  for (const fui::Rect& row : rows) EXPECT_GE(row.height, tokens::kTouchTarget);

  const size_t books = dink::boards::fixtures().books.size();
  ASSERT_EQ(books, 5000u);
  const uint32_t pages = static_cast<uint32_t>((books + rows.size() - 1) / rows.size());
  EXPECT_NE(
      labelWithin(scene.record, formatted(StringId::PageOf, Lang::En, 1, pages), {dink::ui::screenBody(*scene.canvas)}),
      nullptr);
  // Page 1: there is a next page and no page before it.
  EXPECT_TRUE(hitsOf(scene.record, Action::PagePrev).empty());
  EXPECT_EQ(hitsOf(scene.record, Action::PageNext).size(), 1u);
}

TEST(Library, RowRaisesOpenBookAndLongPressRaisesSheet) {
  const StateDef* populated = libraryState("populated-list");
  ASSERT_NE(populated, nullptr);
  Scene scene;
  openFrame(scene, *populated, fui::InputSnapshot{});
  scene.frame->finish();
  const std::vector<fui::Rect> rows = hitsOf(scene.record, Action::OpenBook);
  ASSERT_FALSE(rows.empty());

  openFrame(scene, *populated, releasedAt(rows[0]));
  const fui::ActionEvent tapped = scene.frame->finish();
  EXPECT_EQ(tapped.action, static_cast<fui::ActionId>(Action::OpenBook));
  EXPECT_EQ(tapped.value, 0);
  EXPECT_FALSE(tapped.longPress);

  fui::InputSnapshot held = releasedAt(rows[0]);
  held.longPress = true;
  openFrame(scene, *populated, held);
  const fui::ActionEvent pressed = scene.frame->finish();
  EXPECT_EQ(pressed.action, static_cast<fui::ActionId>(Action::OpenBook));
  EXPECT_EQ(pressed.value, 0);
  EXPECT_TRUE(pressed.longPress);

  // One target to a row: the long press is not a second one.
  size_t onFirstRow = 0;
  for (const auto& target : scene.record.targets) {
    if (target.hit.y == rows[0].y && target.hit.x == rows[0].x) ++onFirstRow;
  }
  EXPECT_EQ(onFirstRow, 1u);
}

TEST(Library, SearchResultsShowTheFoldedMatch) {
  const StateDef* results = libraryState("search-results");
  ASSERT_NE(results, nullptr);
  Scene scene;
  openFrame(scene, *results, fui::InputSnapshot{});
  scene.frame->finish();

  const std::vector<fui::Rect> rows = hitsOf(scene.record, Action::OpenBook);
  ASSERT_FALSE(rows.empty());
  EXPECT_NE(labelWithin(scene.record, "Số Đỏ", rows), nullptr);

  const fui::Rect body = dink::ui::screenBody(*scene.canvas);
  const fui::Rect field{body.x, static_cast<int16_t>(body.bottom() - dink::ui::searchKeyboardHeight()), body.width,
                        tokens::kFieldHeight};
  EXPECT_NE(labelWithin(scene.record, "so do", {field}), nullptr);
}

TEST(Library, FilterRaisesItsIndex) {
  const StateDef* populated = libraryState("populated-list");
  ASSERT_NE(populated, nullptr);
  Scene scene;
  openFrame(scene, *populated, fui::InputSnapshot{});
  scene.frame->finish();
  const std::vector<fui::Rect> segments = hitsOf(scene.record, Action::SetFilter);
  ASSERT_EQ(segments.size(), static_cast<size_t>(tokens::kFilterSegments));

  openFrame(scene, *populated, releasedAt(segments[2]));
  const fui::ActionEvent raised = scene.frame->finish();
  EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::SetFilter));
  EXPECT_EQ(raised.value, 2);
}

TEST(Library, EveryBranchRaisesItsAction) {
  struct Expected {
    const char* state;
    Action action;
    // The last target of the action, where a state declares several.
    bool last;
    int16_t value;
  };
  const Expected expected[] = {
      {"populated-list", Action::OpenSearch, false, 0},
      {"populated-list", Action::OpenSort, false, 0},
      {"populated-list", Action::NextView, false, 0},
      {"populated-grid", Action::OpenBook, false, 0},
      {"folders", Action::OpenFolder, false, 0},
      {"sort", Action::SetSort, true, static_cast<int16_t>(dink::LibrarySort::Author)},
      {"search-none", Action::ClearSearch, false, 0},
      {"empty-first-use", Action::AddBooks, false, 0},
      {"empty-filtered", Action::SetFilter, true, static_cast<int16_t>(dink::LibraryFilter::All)},
      {"error", Action::RebuildIndex, false, 0},
  };
  for (const Expected& wanted : expected) {
    const std::string name = std::string(wanted.state) + " " + std::to_string(static_cast<int>(wanted.action));
    const StateDef* state = libraryState(wanted.state);
    ASSERT_NE(state, nullptr) << name;
    Scene scene;
    openFrame(scene, *state, fui::InputSnapshot{});
    scene.frame->finish();
    const std::vector<fui::Rect> hits = hitsOf(scene.record, wanted.action);
    ASSERT_FALSE(hits.empty()) << name;

    openFrame(scene, *state, releasedAt(wanted.last ? hits.back() : hits.front()));
    const fui::ActionEvent raised = scene.frame->finish();
    EXPECT_EQ(raised.action, static_cast<fui::ActionId>(wanted.action)) << name;
    EXPECT_EQ(raised.value, wanted.value) << name;
  }
}
