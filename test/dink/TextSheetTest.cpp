#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/screens/TextSheet.h"
#include "dink/ui/Actions.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Strings.h"
#include "support/Boards.h"
#include "support/Scene.h"

namespace {

namespace fui = dink::fui;
namespace tokens = dink::tokens;
using dink::Action;
using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::sim::RenderResult;
using dink::test::Scene;
using dink::ui::Lang;
using dink::ui::StringId;
using dink::ui::Theme;

const BoardDef* sheetBoard() { return dink::test::findBoard("text-sheet"); }

const StateDef* sheetState(const char* name) {
  const BoardDef* board = sheetBoard();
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

const dink::ui::RecordedLabel* labelOf(const dink::ui::Record& record, StringId id) {
  for (const dink::ui::RecordedLabel& label : record.labels) {
    if (label.stringId == static_cast<int16_t>(id)) return &label;
  }
  return nullptr;
}

const dink::ui::RecordedLabel* labelWith(const dink::ui::Record& record, const std::string& text) {
  for (const dink::ui::RecordedLabel& label : record.labels) {
    if (label.text == text) return &label;
  }
  return nullptr;
}

// The record of the state at rest.
dink::ui::Record recordOf(const StateDef& state) {
  Scene scene;
  openFrame(scene, state, fui::InputSnapshot{});
  scene.frame->finish();
  return scene.record;
}

// What a tap in the middle of `hit` makes the state raise.
fui::ActionId raisedAt(const StateDef& state, fui::Rect hit) {
  Scene scene;
  openFrame(scene, state, fui::InputSnapshot{});
  scene.frame->finish();
  openFrame(scene, state, releasedAt(hit));
  return scene.frame->finish().action;
}

RenderResult shotOf(const char* board, const char* state) {
  const BoardDef* found = dink::test::findBoard(board);
  const StateDef* shown = found == nullptr ? nullptr : dink::test::findState(*found, state);
  if (shown == nullptr) return RenderResult{};
  return dink::sim::render(*found, *shown, Theme::Light, Lang::En, false);
}

struct WantedState {
  const char* name;
  uint8_t matrix;
};

}  // namespace

TEST(TextSheet, BoardHoldsEveryState) {
  using namespace dink::boards;
  const BoardDef* board = sheetBoard();
  ASSERT_NE(board, nullptr);
  const WantedState wanted[] = {
      {"open", kPopulated},   {"limit-min", 0},  {"limit-max", 0},    {"worst-case", kWorstCase},
      {"applying", kLoading}, {"focus-size", 0}, {"pressed-font", 0},
  };
  const size_t count = sizeof(wanted) / sizeof(wanted[0]);
  ASSERT_EQ(board->stateCount, count);
  for (size_t i = 0; i < count; ++i) {
    const StateDef& state = board->states[i];
    EXPECT_STREQ(state.name, wanted[i].name);
    EXPECT_EQ(state.matrix, wanted[i].matrix) << wanted[i].name;
    // A sheet over a page on its side is not boarded in E1.
    EXPECT_FALSE(state.landscape) << wanted[i].name;
    EXPECT_NE(state.flags & kStandInText, 0) << wanted[i].name;
  }

  // The three cells of the matrix the board has no state for.
  ASSERT_EQ(board->noteCount, 3);
  EXPECT_EQ(board->notes[0].state, kEmpty);
  EXPECT_FALSE(board->notes[0].deferred);
  EXPECT_NE(std::string(board->notes[0].reason).find("always listed"), std::string::npos);
  EXPECT_EQ(board->notes[1].state, kError);
  EXPECT_TRUE(board->notes[1].deferred);
  EXPECT_STREQ(board->notes[1].epic, "E6");
  EXPECT_EQ(board->notes[2].state, kIndexing);
  EXPECT_FALSE(board->notes[2].deferred);
  EXPECT_NE(std::string(board->notes[2].reason).find("UX-7"), std::string::npos);
}

TEST(TextSheet, OpenShowsEverySetting) {
  const StateDef* open = sheetState("open");
  ASSERT_NE(open, nullptr);
  const dink::ui::Record record = recordOf(*open);

  for (const StringId id : {StringId::Text, StringId::Font, StringId::TextSize, StringId::LineSpacing,
                            StringId::Margins, StringId::Justified, StringId::OnlyThisBook}) {
    EXPECT_NE(labelOf(record, id), nullptr) << dink::ui::tr(id, Lang::En);
  }
  EXPECT_NE(labelWith(record, "Literata"), nullptr);
  EXPECT_NE(labelWith(record, "44 px"), nullptr);
  EXPECT_NE(labelWith(record, "130%"), nullptr);
  EXPECT_NE(labelWith(record, "48 px"), nullptr);
  EXPECT_TRUE(record.truncatedLabels.empty());
  // One bundled font: nothing to page through.
  EXPECT_FALSE(record.pager);

  // Every control is on the sheet's layer and raises its own action.
  for (const auto& target : record.targets) EXPECT_EQ(target.layer, tokens::kOverlayLayer);
  for (const Action action :
       {Action::ChooseFont, Action::TextSizeDown, Action::TextSizeUp, Action::LineSpacingDown, Action::LineSpacingUp,
        Action::MarginDown, Action::MarginUp, Action::ToggleJustified, Action::ToggleThisBookOnly}) {
    const std::vector<fui::Rect> hits = hitsOf(record, action);
    ASSERT_EQ(hits.size(), 1u) << static_cast<int>(action);
    EXPECT_EQ(raisedAt(*open, hits[0]), static_cast<fui::ActionId>(action));
  }
}

TEST(TextSheet, SizeStepperStopsAtTheLimits) {
  const StateDef* open = sheetState("open");
  const StateDef* smallest = sheetState("limit-min");
  const StateDef* largest = sheetState("limit-max");
  ASSERT_NE(open, nullptr);
  ASSERT_NE(smallest, nullptr);
  ASSERT_NE(largest, nullptr);

  const dink::ui::Record middle = recordOf(*open);
  const std::vector<fui::Rect> down = hitsOf(middle, Action::TextSizeDown);
  const std::vector<fui::Rect> up = hitsOf(middle, Action::TextSizeUp);
  ASSERT_EQ(down.size(), 1u);
  ASSERT_EQ(up.size(), 1u);

  const dink::ui::Record atMin = recordOf(*smallest);
  EXPECT_NE(labelWith(atMin, "28 px"), nullptr);
  EXPECT_TRUE(hitsOf(atMin, Action::TextSizeDown).empty());
  EXPECT_EQ(raisedAt(*smallest, down[0]), static_cast<fui::ActionId>(Action::None));
  EXPECT_EQ(raisedAt(*smallest, up[0]), static_cast<fui::ActionId>(Action::TextSizeUp));

  const dink::ui::Record atMax = recordOf(*largest);
  EXPECT_NE(labelWith(atMax, "72 px"), nullptr);
  EXPECT_TRUE(hitsOf(atMax, Action::TextSizeUp).empty());
  EXPECT_EQ(raisedAt(*largest, up[0]), static_cast<fui::ActionId>(Action::None));
  EXPECT_EQ(raisedAt(*largest, down[0]), static_cast<fui::ActionId>(Action::TextSizeDown));
}

TEST(TextSheet, WorstCasePagesTwelveFonts) {
  const RenderResult worst = shotOf("text-sheet", "worst-case");
  ASSERT_GT(worst.image.width, 0);
  EXPECT_TRUE(worst.record.pager);
  EXPECT_FALSE(worst.record.scrollIndicator);
  EXPECT_TRUE(worst.record.truncatedLabels.empty());

  // The pager stands inside the sheet, under what is left of the page.
  ASSERT_EQ(worst.record.textRects.size(), 1u);
  const int16_t sheetTop = static_cast<int16_t>(worst.record.textRects[0].y + worst.record.textRects[0].height);
  const std::vector<fui::Rect> previous = hitsOf(worst.record, Action::PagePrev);
  const std::vector<fui::Rect> next = hitsOf(worst.record, Action::PageNext);
  ASSERT_EQ(previous.size(), 1u);
  ASSERT_EQ(next.size(), 1u);
  EXPECT_GT(previous[0].y, sheetTop);
  EXPECT_GT(next[0].y, sheetTop);
  const dink::ui::RecordedLabel* count = labelOf(worst.record, StringId::PageOf);
  ASSERT_NE(count, nullptr);
  EXPECT_NE(count->text.find("12"), std::string::npos);

  // The long name is data: cut on its line, never recorded as truncated.
  const bool cut = std::any_of(
      worst.record.labels.begin(), worst.record.labels.end(),
      [](const dink::ui::RecordedLabel& label) { return label.stringId < 0 && label.ellipsised && label.lines == 1; });
  EXPECT_TRUE(cut);
}

TEST(TextSheet, ApplyingShowsProgressInTheSheet) {
  const StateDef* applying = sheetState("applying");
  const StateDef* open = sheetState("open");
  ASSERT_NE(applying, nullptr);
  ASSERT_NE(open, nullptr);
  const dink::ui::Record busy = recordOf(*applying);
  EXPECT_NE(labelOf(busy, StringId::Applying), nullptr);
  EXPECT_EQ(labelOf(recordOf(*open), StringId::Applying), nullptr);

  ASSERT_EQ(busy.textRects.size(), 1u);
  const std::vector<fui::Rect> cancel = hitsOf(busy, Action::Cancel);
  ASSERT_EQ(cancel.size(), 1u);
  EXPECT_GT(cancel[0].y, busy.textRects[0].y + busy.textRects[0].height);
  EXPECT_EQ(raisedAt(*applying, cancel[0]), static_cast<fui::ActionId>(Action::Cancel));
}

TEST(TextSheet, PageStaysVisibleAboveTheSheet) {
  const RenderResult sheet = shotOf("text-sheet", "open");
  const RenderResult page = shotOf("reading-page", "reading");
  ASSERT_GT(sheet.image.width, 0);
  ASSERT_EQ(sheet.image.width, page.image.width);
  ASSERT_EQ(sheet.image.height, page.image.height);

  // The sheet cuts the page's text off at its top edge.
  ASSERT_EQ(sheet.record.textRects.size(), 1u);
  ASSERT_EQ(page.record.textRects.size(), 1u);
  const fui::Rect left = sheet.record.textRects[0];
  const fui::Rect whole = page.record.textRects[0];
  EXPECT_EQ(left.y, whole.y);
  const int32_t sheetTop = left.y + left.height;
  EXPECT_LT(sheetTop, whole.y + whole.height);
  EXPECT_GE(sheetTop, 2 * tokens::kTouchTarget);
  for (const auto& target : sheet.record.targets) EXPECT_GE(target.hit.y, sheetTop);

  size_t ink = 0;
  size_t differing = 0;
  for (int32_t y = 0; y < sheetTop; ++y) {
    for (int32_t x = 0; x < sheet.image.width; ++x) {
      const size_t at = static_cast<size_t>(y) * sheet.image.width + static_cast<size_t>(x);
      if (sheet.image.levels[at] != page.image.levels[at]) ++differing;
      if (page.image.levels[at] != 0) ++ink;
    }
  }
  EXPECT_EQ(differing, 0u);
  EXPECT_GT(ink, 0u);
}

namespace {

size_t liveOnTheSheet(const dink::ui::Record& record, Action except) {
  size_t live = 0;
  for (const auto& target : record.targets) {
    if (target.layer == tokens::kOverlayLayer && target.action != static_cast<uint16_t>(except)) ++live;
  }
  return live;
}

dink::ui::Record recordOfSheet(const dink::TextSheetState& state) {
  Scene scene;
  scene.input = fui::InputSnapshot{};
  scene.frame =
      std::make_unique<dink::ui::UiFrame>(scene.canvas->target(), scene.device, scene.input, scene.interactions);
  scene.record = dink::ui::Record{};
  dink::drawTextSheet(*scene.canvas, *scene.frame, state);
  scene.frame->finish();
  return scene.record;
}

}  // namespace

TEST(TextSheet, ApplyingLeavesOnlyCancelLive) {
  const StateDef* applying = sheetState("applying");
  const StateDef* open = sheetState("open");
  ASSERT_NE(applying, nullptr);
  ASSERT_NE(open, nullptr);
  EXPECT_GT(liveOnTheSheet(recordOf(*open), Action::Cancel), 0u);

  const dink::ui::Record busy = recordOf(*applying);
  EXPECT_EQ(hitsOf(busy, Action::Cancel).size(), 1u);
  EXPECT_EQ(liveOnTheSheet(busy, Action::Cancel), 0u);
  // The settings are still named and still show their values.
  for (const StringId id : {StringId::Font, StringId::TextSize, StringId::LineSpacing, StringId::Margins,
                            StringId::Justified, StringId::OnlyThisBook}) {
    EXPECT_NE(labelOf(busy, id), nullptr) << dink::ui::tr(id, Lang::En);
  }
}

TEST(TextSheet, ApplyingStopsTheFontPagerToo) {
  dink::TextSheetState state;
  state.fontName = "Literata";
  state.font = 3;
  state.fontCount = 12;
  EXPECT_EQ(hitsOf(recordOfSheet(state), Action::PagePrev).size(), 1u);
  EXPECT_EQ(hitsOf(recordOfSheet(state), Action::PageNext).size(), 1u);

  state.applying = true;
  const dink::ui::Record busy = recordOfSheet(state);
  EXPECT_EQ(liveOnTheSheet(busy, Action::Cancel), 0u);
  EXPECT_NE(labelOf(busy, StringId::PageOf), nullptr);
}
