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
#include "dink/screens/Models.h"
#include "dink/screens/ReaderChrome.h"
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
using dink::ui::Theme;

const BoardDef* chromeBoard() { return dink::test::findBoard("reader-chrome"); }

const StateDef* chromeState(const char* name) {
  const BoardDef* board = chromeBoard();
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

const dink::ui::RecordedLabel* labelWith(const dink::ui::Record& record, const std::string& text) {
  for (const dink::ui::RecordedLabel& label : record.labels) {
    if (label.text == text) return &label;
  }
  return nullptr;
}

bool hasLabelOf(const dink::ui::Record& record, dink::ui::StringId id) {
  return std::any_of(record.labels.begin(), record.labels.end(),
                     [id](const dink::ui::RecordedLabel& label) { return label.stringId == static_cast<int16_t>(id); });
}

bool sameTarget(const dink::ui::RecordedTarget& a, const dink::ui::RecordedTarget& b) {
  return a.hit.x == b.hit.x && a.hit.y == b.hit.y && a.hit.width == b.hit.width && a.hit.height == b.hit.height &&
         a.action == b.action && a.value == b.value && a.layer == b.layer && a.key == b.key;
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

struct WantedAction {
  const char* name;
  Action action;
};

constexpr WantedAction kBarActions[] = {
    {"Back", Action::Back},          {"Bookmark", Action::ToggleBookmark},
    {"Find", Action::FindInBook},    {"Contents", Action::OpenContents},
    {"Text", Action::OpenTextSheet}, {"Light", Action::OpenLight},
    {"More", Action::OpenMore},
};

}  // namespace

TEST(ReaderChrome, BoardHoldsEveryState) {
  using namespace dink::boards;
  const BoardDef* board = chromeBoard();
  ASSERT_NE(board, nullptr);
  const WantedState wanted[] = {
      {"shown", kPopulated}, {"long-title", kWorstCase}, {"bookmarked", 0},
      {"scrubbing", 0},      {"no-chapters", kEmpty},    {"focus-back", 0},
      {"focus-scrubber", 0}, {"focus-text", 0},          {"pressed-contents", 0},
  };
  const size_t count = sizeof(wanted) / sizeof(wanted[0]);
  ASSERT_EQ(board->stateCount, count);
  for (size_t i = 0; i < count; ++i) {
    const StateDef& state = board->states[i];
    EXPECT_STREQ(state.name, wanted[i].name);
    EXPECT_EQ(state.matrix, wanted[i].matrix) << wanted[i].name;
    // The chrome over a page on its side is not boarded in E1.
    EXPECT_FALSE(state.landscape) << wanted[i].name;
    EXPECT_NE(state.flags & kStandInText, 0) << wanted[i].name;
  }

  // The three cells of the matrix the board has no state for.
  ASSERT_EQ(board->noteCount, 3);
  EXPECT_EQ(board->notes[0].state, kLoading);
  EXPECT_NE(std::string(board->notes[0].reason).find("page already shown"), std::string::npos);
  EXPECT_EQ(board->notes[1].state, kError);
  EXPECT_NE(std::string(board->notes[1].reason).find("no result of its own"), std::string::npos);
  EXPECT_EQ(board->notes[2].state, kIndexing);
  EXPECT_NE(std::string(board->notes[2].reason).find("UX-7"), std::string::npos);
  for (uint8_t i = 0; i < board->noteCount; ++i) {
    EXPECT_FALSE(board->notes[i].deferred);
    EXPECT_EQ(board->notes[i].epic, nullptr);
  }
}

TEST(ReaderChrome, BarsRaiseTheirActions) {
  const StateDef* shown = chromeState("shown");
  ASSERT_NE(shown, nullptr);
  Scene scene;
  openFrame(scene, *shown, fui::InputSnapshot{});
  scene.frame->finish();
  const dink::ui::Record atRest = scene.record;

  // The seven and the scrubber, all on the layer over the page.
  EXPECT_EQ(atRest.targets.size(), sizeof(kBarActions) / sizeof(kBarActions[0]) + 1);
  EXPECT_EQ(hitsOf(atRest, Action::Scrub).size(), 1u);
  for (const auto& target : atRest.targets) EXPECT_EQ(target.layer, tokens::kOverlayLayer);

  for (const WantedAction& wanted : kBarActions) {
    const std::vector<fui::Rect> hits = hitsOf(atRest, wanted.action);
    ASSERT_EQ(hits.size(), 1u) << wanted.name;
    openFrame(scene, *shown, releasedAt(hits[0]));
    const fui::ActionEvent raised = scene.frame->finish();
    EXPECT_EQ(raised.action, static_cast<fui::ActionId>(wanted.action)) << wanted.name;
  }
}

TEST(ReaderChrome, ShownNamesTheBookTheChapterAndThePlace) {
  const StateDef* shown = chromeState("shown");
  ASSERT_NE(shown, nullptr);
  Scene scene;
  openFrame(scene, *shown, fui::InputSnapshot{});
  scene.frame->finish();

  const dink::ui::RecordedLabel* title = labelWith(scene.record, "Wonderland");
  ASSERT_NE(title, nullptr);
  EXPECT_FALSE(title->ellipsised);
  EXPECT_NE(labelWith(scene.record, "Ch. 1"), nullptr);
  EXPECT_NE(labelWith(scene.record, "14 %"), nullptr);
  for (const dink::ui::StringId id :
       {dink::ui::StringId::Contents, dink::ui::StringId::Text, dink::ui::StringId::Light, dink::ui::StringId::More}) {
    EXPECT_TRUE(hasLabelOf(scene.record, id)) << dink::ui::tr(id, Lang::En);
  }
  EXPECT_TRUE(scene.record.truncatedLabels.empty());
}

TEST(ReaderChrome, LongTitleKeepsActionSizes) {
  const RenderResult shown = shotOf("reader-chrome", "shown");
  const RenderResult longTitle = shotOf("reader-chrome", "long-title");
  ASSERT_FALSE(shown.record.targets.empty());
  ASSERT_EQ(longTitle.record.targets.size(), shown.record.targets.size());
  for (size_t i = 0; i < shown.record.targets.size(); ++i) {
    EXPECT_TRUE(sameTarget(longTitle.record.targets[i], shown.record.targets[i])) << i;
  }

  // The title is the 120-character one, cut on its one line.
  const auto& books = dink::boards::fixtures().books;
  ASSERT_GT(books.size(), static_cast<size_t>(dink::boards::kBookLongVietnamese));
  const dink::ui::RecordedLabel* title =
      labelWith(longTitle.record, dink::displayTitle(books[dink::boards::kBookLongVietnamese]));
  ASSERT_NE(title, nullptr);
  EXPECT_TRUE(title->ellipsised);
  EXPECT_EQ(title->lines, 1);
}

TEST(ReaderChrome, BookmarkedShowsTheBookmarkSet) {
  const StateDef* shown = chromeState("shown");
  const StateDef* bookmarked = chromeState("bookmarked");
  ASSERT_NE(shown, nullptr);
  ASSERT_NE(bookmarked, nullptr);

  Scene plain;
  openFrame(plain, *shown, fui::InputSnapshot{});
  plain.frame->finish();
  Scene set;
  openFrame(set, *bookmarked, fui::InputSnapshot{});
  set.frame->finish();

  const std::vector<fui::Rect> hits = hitsOf(set.record, Action::ToggleBookmark);
  ASSERT_EQ(hits.size(), 1u);
  // A set bookmark is a filled box: far more ink than the icon alone.
  EXPECT_GT(set.ink(hits[0]), 2 * plain.ink(hits[0]));
}

TEST(ReaderChrome, ScrubbingShowsItsTarget) {
  const StateDef* scrubbing = chromeState("scrubbing");
  ASSERT_NE(scrubbing, nullptr);
  Scene scene;
  openFrame(scene, *scrubbing, fui::InputSnapshot{});
  scene.frame->finish();
  EXPECT_NE(labelWith(scene.record, "Ch. 9 · 71 %"), nullptr);

  // At rest the scrubber names no target.
  const StateDef* shown = chromeState("shown");
  ASSERT_NE(shown, nullptr);
  Scene rest;
  openFrame(rest, *shown, fui::InputSnapshot{});
  rest.frame->finish();
  EXPECT_EQ(labelWith(rest.record, "Ch. 9 · 71 %"), nullptr);

  // The state's own script holds a finger on the scrubber.
  const RenderResult shot = shotOf("reader-chrome", "scrubbing");
  ASSERT_FALSE(shot.actions.empty());
  EXPECT_TRUE(shot.actions.back().action == Action::Scrub);
}

TEST(ReaderChrome, NoChaptersDropsTheChapterLabel) {
  const StateDef* shown = chromeState("shown");
  const StateDef* bare = chromeState("no-chapters");
  ASSERT_NE(shown, nullptr);
  ASSERT_NE(bare, nullptr);

  Scene with;
  openFrame(with, *shown, fui::InputSnapshot{});
  with.frame->finish();
  Scene without;
  openFrame(without, *bare, fui::InputSnapshot{});
  without.frame->finish();

  EXPECT_TRUE(hasLabelOf(with.record, dink::ui::StringId::ChapterShort));
  EXPECT_FALSE(hasLabelOf(without.record, dink::ui::StringId::ChapterShort));
  EXPECT_NE(labelWith(without.record, "14 %"), nullptr);

  // The scrubber takes the label's room.
  const std::vector<fui::Rect> narrow = hitsOf(with.record, Action::Scrub);
  const std::vector<fui::Rect> wide = hitsOf(without.record, Action::Scrub);
  ASSERT_EQ(narrow.size(), 1u);
  ASSERT_EQ(wide.size(), 1u);
  EXPECT_GT(wide[0].width, narrow[0].width);
  EXPECT_EQ(wide[0].x, tokens::kScreenMargin);
}

TEST(ReaderChrome, PageStaysBehind) {
  const RenderResult chrome = shotOf("reader-chrome", "shown");
  const RenderResult page = shotOf("reading-page", "reading");
  ASSERT_GT(chrome.image.width, 0);
  ASSERT_EQ(chrome.image.width, page.image.width);
  ASSERT_EQ(chrome.image.height, page.image.height);

  // What the bars leave of the page's text is the band between them.
  ASSERT_EQ(chrome.record.textRects.size(), 1u);
  ASSERT_EQ(page.record.textRects.size(), 1u);
  const fui::Rect between = chrome.record.textRects[0];
  const fui::Rect whole = page.record.textRects[0];
  EXPECT_GE(between.y, tokens::kHeaderHeight);
  EXPECT_GT(between.y, whole.y);
  EXPECT_LT(between.y + between.height, whole.y + whole.height);
  EXPECT_GT(between.height, chrome.image.height / 2);

  size_t ink = 0;
  size_t differing = 0;
  for (int32_t y = between.y; y < between.y + between.height; ++y) {
    for (int32_t x = 0; x < chrome.image.width; ++x) {
      const size_t at = static_cast<size_t>(y) * chrome.image.width + static_cast<size_t>(x);
      if (chrome.image.levels[at] != page.image.levels[at]) ++differing;
      if (page.image.levels[at] != 0) ++ink;
    }
  }
  EXPECT_EQ(differing, 0u);
  EXPECT_GT(ink, 0u);

  // The bars themselves hide the page: no text is left above or below.
  const std::vector<fui::Rect> back = hitsOf(chrome.record, Action::Back);
  const std::vector<fui::Rect> scrubber = hitsOf(chrome.record, Action::Scrub);
  ASSERT_EQ(back.size(), 1u);
  ASSERT_EQ(scrubber.size(), 1u);
  EXPECT_LE(back[0].y + back[0].height, between.y);
  EXPECT_GE(scrubber[0].y, between.y + between.height);
}
