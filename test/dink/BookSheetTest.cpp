#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/screens/BookSheet.h"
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

const BoardDef* sheetBoard() { return dink::test::findBoard("book-sheet"); }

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
dink::ui::Record recordOf(const StateDef& state, Lang lang = Lang::En) {
  Scene scene(Theme::Light, lang);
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

RenderResult shotOf(const char* state, Lang lang = Lang::En) {
  const BoardDef* board = sheetBoard();
  const StateDef* shown = board == nullptr ? nullptr : dink::test::findState(*board, state);
  if (shown == nullptr) return RenderResult{};
  return dink::sim::render(*board, *shown, Theme::Light, lang, false);
}

bool holds(fui::Rect rect, int16_t x, int16_t y) {
  return x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height;
}

struct WantedState {
  const char* name;
  uint8_t matrix;
};

std::vector<Action> actionsOf(const dink::ui::Record& record, uint8_t layer) {
  std::vector<Action> actions;
  for (const auto& target : record.targets) {
    if (target.layer == layer) actions.push_back(static_cast<Action>(target.action));
  }
  return actions;
}

}  // namespace

TEST(BookSheet, BoardHoldsEveryState) {
  using namespace dink::boards;
  const BoardDef* board = sheetBoard();
  ASSERT_NE(board, nullptr);
  const WantedState wanted[] = {
      {"in-progress", kPopulated},
      {"unread", 0},
      {"finished", 0},
      {"details", 0},
      {"delete", 0},
      {"worst-case", kWorstCase | kLoading | kIndexing},
      {"focus-first", 0},
      {"pressed-action", 0},
  };
  const size_t count = sizeof(wanted) / sizeof(wanted[0]);
  ASSERT_EQ(board->stateCount, count);
  for (size_t i = 0; i < count; ++i) {
    const StateDef& state = board->states[i];
    EXPECT_STREQ(state.name, wanted[i].name);
    EXPECT_EQ(state.matrix, wanted[i].matrix) << wanted[i].name;
    EXPECT_FALSE(state.landscape) << wanted[i].name;
  }

  // The two cells of the matrix the board has no state for.
  ASSERT_EQ(board->noteCount, 2);
  EXPECT_EQ(board->notes[0].state, kEmpty);
  EXPECT_FALSE(board->notes[0].deferred);
  EXPECT_NE(std::string(board->notes[0].reason).find("one book"), std::string::npos);
  EXPECT_EQ(board->notes[1].state, kError);
  EXPECT_TRUE(board->notes[1].deferred);
  EXPECT_STREQ(board->notes[1].epic, "E5");
}

TEST(BookSheet, InProgressShowsTheBookAndItsActions) {
  const StateDef* shown = sheetState("in-progress");
  ASSERT_NE(shown, nullptr);
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    const dink::ui::Record record = recordOf(*shown, lang);
    EXPECT_TRUE(record.truncatedLabels.empty());
    // The cover, and the book's own text beside it.
    EXPECT_FALSE(record.imageRects.empty());
    for (const StringId id : {StringId::ContinueReading, StringId::MarkFinished, StringId::RemoveFromReading,
                              StringId::BookDetails, StringId::Delete}) {
      EXPECT_NE(labelOf(record, id), nullptr) << dink::ui::tr(id, Lang::En);
    }
    const std::vector<Action> actions = actionsOf(record, tokens::kOverlayLayer);
    const std::vector<Action> wanted = {Action::ContinueReading, Action::MarkFinished, Action::RemoveFromReading,
                                        Action::OpenBookDetails, Action::DeleteBook};
    EXPECT_EQ(actions, wanted);
  }

  // Each action is raised by a tap on its button; the library stays under
  // the sheet, on the screen's layer.
  const dink::ui::Record record = recordOf(*shown);
  EXPECT_FALSE(actionsOf(record, 0).empty());
  for (const auto& target : record.targets) {
    if (target.layer != tokens::kOverlayLayer) continue;
    EXPECT_EQ(raisedAt(*shown, target.hit), static_cast<fui::ActionId>(target.action));
  }
  // The author stands under the title, never on it. The page behind the
  // sheet names the same book, so the sheet's own labels are the last ones.
  const dink::ui::RecordedLabel* title = nullptr;
  const dink::ui::RecordedLabel* author = nullptr;
  for (const dink::ui::RecordedLabel& label : record.labels) {
    if (label.text == "Every summer") title = &label;
    if (label.text == "Hugo Castellanos") author = &label;
  }
  ASSERT_NE(title, nullptr);
  ASSERT_NE(author, nullptr);
  EXPECT_EQ(title->lines, 1);
  EXPECT_GE(author->rect.y, title->rect.y + title->rect.height);
  EXPECT_EQ(author->rect.x, title->rect.x);

  bool progress = false;
  for (const dink::ui::RecordedLabel& label : record.labels) {
    if (label.stringId < 0 && label.text.find('%') != std::string::npos &&
        label.text.find("Last read") != std::string::npos) {
      progress = true;
    }
  }
  EXPECT_TRUE(progress);
}

TEST(BookSheet, ActionsThatDoNotApplyAreLeftOut) {
  const StateDef* unread = sheetState("unread");
  const StateDef* finished = sheetState("finished");
  ASSERT_NE(unread, nullptr);
  ASSERT_NE(finished, nullptr);

  const dink::ui::Record fresh = recordOf(*unread);
  const std::vector<Action> freshWanted = {Action::StartBook, Action::MarkFinished, Action::OpenBookDetails,
                                           Action::DeleteBook};
  EXPECT_EQ(actionsOf(fresh, tokens::kOverlayLayer), freshWanted);
  EXPECT_NE(labelOf(fresh, StringId::Start), nullptr);
  EXPECT_NE(labelOf(fresh, StringId::NotStarted), nullptr);
  EXPECT_EQ(labelOf(fresh, StringId::ContinueReading), nullptr);
  EXPECT_EQ(labelOf(fresh, StringId::RemoveFromReading), nullptr);

  const dink::ui::Record done = recordOf(*finished);
  const std::vector<Action> doneWanted = {Action::ContinueReading, Action::OpenBookDetails, Action::DeleteBook};
  EXPECT_EQ(actionsOf(done, tokens::kOverlayLayer), doneWanted);
  EXPECT_EQ(labelOf(done, StringId::MarkFinished), nullptr);
  EXPECT_NE(labelOf(done, StringId::Finished), nullptr);

  // Nothing is shown disabled: every action label a state draws has a
  // target that raises it.
  const BoardDef* board = sheetBoard();
  ASSERT_NE(board, nullptr);
  const StringId labels[] = {
      StringId::ContinueReading, StringId::Start,  StringId::MarkFinished, StringId::RemoveFromReading,
      StringId::BookDetails,     StringId::Delete, StringId::Back};
  for (uint16_t s = 0; s < board->stateCount; ++s) {
    const dink::ui::Record record = recordOf(board->states[s]);
    size_t drawn = 0;
    for (const StringId id : labels) {
      if (labelOf(record, id) != nullptr) ++drawn;
    }
    EXPECT_EQ(drawn, actionsOf(record, tokens::kOverlayLayer).size()) << board->states[s].name;
  }
}

TEST(BookSheet, DetailsNameTheFile) {
  const StateDef* details = sheetState("details");
  ASSERT_NE(details, nullptr);
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    const dink::ui::Record record = recordOf(*details, lang);
    EXPECT_TRUE(record.truncatedLabels.empty());
    for (const StringId id :
         {StringId::FileName, StringId::Format, StringId::Size, StringId::DateAdded, StringId::Folder}) {
      EXPECT_NE(labelOf(record, id), nullptr) << dink::ui::tr(id, Lang::En);
    }
    const std::vector<Action> wanted = {Action::Back};
    EXPECT_EQ(actionsOf(record, tokens::kOverlayLayer), wanted);
  }
  const dink::ui::Record record = recordOf(*details);
  EXPECT_NE(labelWith(record, "EPUB"), nullptr);
  EXPECT_NE(labelWith(record, "1.4 MB"), nullptr);
  EXPECT_NE(labelWith(record, "/Books/Fiction"), nullptr);
}

TEST(BookSheet, DeleteAsksOnce) {
  const StateDef* asking = sheetState("delete");
  ASSERT_NE(asking, nullptr);
  const dink::ui::Record record = recordOf(*asking);
  EXPECT_TRUE(record.truncatedLabels.empty());
  // The dialog offers the answer that keeps the book first.
  const std::vector<Action> wanted = {Action::Dismiss, Action::ConfirmDelete};
  EXPECT_EQ(actionsOf(record, tokens::kDialogLayer), wanted);
  EXPECT_NE(labelOf(record, StringId::DeleteBook), nullptr);
  EXPECT_NE(labelOf(record, StringId::KeepBook), nullptr);
  for (const Action action : wanted) {
    const std::vector<fui::Rect> hits = hitsOf(record, action);
    ASSERT_EQ(hits.size(), 1u);
    EXPECT_EQ(raisedAt(*asking, hits[0]), static_cast<fui::ActionId>(action));
  }
  bool asked = false;
  for (const dink::ui::RecordedLabel& label : record.labels) {
    if (label.text.rfind("Delete ", 0) == 0 &&
        label.text.find("? The file is removed from the card.") != std::string::npos) {
      asked = true;
    }
  }
  EXPECT_TRUE(asked);
}

TEST(BookSheet, WorstCaseUsesThreeLines) {
  const dink::BookSummary& book = dink::boards::fixtures().books[dink::boards::kBookFileNameOnly];
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    const RenderResult worst = shotOf("worst-case", lang);
    ASSERT_GT(worst.image.width, 0);
    EXPECT_TRUE(worst.record.truncatedLabels.empty());
    // No cover: nothing is drawn as an image.
    EXPECT_TRUE(worst.record.imageRects.empty());
    EXPECT_NE(labelOf(worst.record, StringId::NotStarted), nullptr);

    // The name is cut on its third line.
    size_t titles = 0;
    for (const dink::ui::RecordedLabel& label : worst.record.labels) {
      if (label.stringId >= 0 || label.lines != 3) continue;
      ++titles;
      EXPECT_TRUE(label.ellipsised);
      EXPECT_EQ(std::string(book.fileName).rfind(label.text.substr(0, 8), 0), 0u);
    }
    EXPECT_EQ(titles, 1u);
  }
  EXPECT_NE(labelWith(shotOf("worst-case").record, "Not started"), nullptr);
}

TEST(BookSheet, ScriptedStatesReachTheirAction) {
  const StateDef* rest = sheetState("in-progress");
  const StateDef* focused = sheetState("focus-first");
  const StateDef* pressed = sheetState("pressed-action");
  ASSERT_NE(rest, nullptr);
  ASSERT_NE(focused, nullptr);
  ASSERT_NE(pressed, nullptr);
  const dink::ui::Record record = recordOf(*rest);

  // Key focus walks the library's controls before it reaches the sheet's
  // first action.
  EXPECT_EQ(focused->scriptLength, actionsOf(record, 0).size() + 1);
  const std::vector<fui::Rect> first = hitsOf(record, Action::ContinueReading);
  ASSERT_EQ(first.size(), 1u);

  const RenderResult plain = shotOf("in-progress");
  const RenderResult ringed = shotOf("focus-first");
  ASSERT_EQ(plain.image.levels.size(), ringed.image.levels.size());
  size_t differing = 0;
  const fui::Rect near{static_cast<int16_t>(first[0].x - tokens::kSpace3),
                       static_cast<int16_t>(first[0].y - tokens::kSpace3),
                       static_cast<int16_t>(first[0].width + 2 * tokens::kSpace3),
                       static_cast<int16_t>(first[0].height + 2 * tokens::kSpace3)};
  for (int32_t y = 0; y < plain.image.height; ++y) {
    for (int32_t x = 0; x < plain.image.width; ++x) {
      const size_t at = static_cast<size_t>(y) * plain.image.width + static_cast<size_t>(x);
      if (plain.image.levels[at] == ringed.image.levels[at]) continue;
      ++differing;
      EXPECT_TRUE(holds(near, static_cast<int16_t>(x), static_cast<int16_t>(y))) << x << "," << y;
      if (!holds(near, static_cast<int16_t>(x), static_cast<int16_t>(y))) return;
    }
  }
  EXPECT_GT(differing, 0u);

  // The press lands on one of the sheet's actions.
  ASSERT_EQ(pressed->scriptLength, 1);
  bool landed = false;
  for (const auto& target : record.targets) {
    if (target.layer == tokens::kOverlayLayer && holds(target.hit, pressed->script[0].x, pressed->script[0].y)) {
      landed = true;
    }
  }
  EXPECT_TRUE(landed);
  EXPECT_NE(shotOf("pressed-action").image.levels, plain.image.levels);
}
