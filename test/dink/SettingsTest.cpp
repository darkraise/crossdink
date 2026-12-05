#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/screens/Settings.h"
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

const BoardDef* boardShown() { return dink::test::findBoard("settings"); }

const StateDef* settingsState(const char* name) {
  const BoardDef* board = boardShown();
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

std::vector<dink::ui::RecordedTarget> targetsOf(const dink::ui::Record& record, Action action) {
  std::vector<dink::ui::RecordedTarget> targets;
  for (const auto& target : record.targets) {
    if (target.action == static_cast<uint16_t>(action)) targets.push_back(target);
  }
  return targets;
}

const dink::ui::RecordedLabel* labelOf(const dink::ui::Record& record, StringId id) {
  for (const dink::ui::RecordedLabel& label : record.labels) {
    if (label.stringId == static_cast<int16_t>(id)) return &label;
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
fui::ActionEvent raisedAt(const StateDef& state, fui::Rect hit) {
  Scene scene;
  openFrame(scene, state, fui::InputSnapshot{});
  scene.frame->finish();
  openFrame(scene, state, releasedAt(hit));
  return scene.frame->finish();
}

RenderResult shotOf(const char* state) {
  const BoardDef* board = boardShown();
  const StateDef* shown = board == nullptr ? nullptr : dink::test::findState(*board, state);
  if (shown == nullptr) return RenderResult{};
  return dink::sim::render(*board, *shown, Theme::Light, Lang::En, false);
}

bool holds(fui::Rect rect, int16_t x, int16_t y) {
  return x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height;
}

// Every pixel `changed` shows differently from `plain` lies within a margin
// of `around`, and there is at least one.
void expectChangeOnlyNear(const RenderResult& plain, const RenderResult& changed, fui::Rect around) {
  ASSERT_GT(plain.image.width, 0);
  ASSERT_EQ(plain.image.levels.size(), changed.image.levels.size());
  const fui::Rect near{static_cast<int16_t>(around.x - tokens::kSpace3),
                       static_cast<int16_t>(around.y - tokens::kSpace3),
                       static_cast<int16_t>(around.width + 2 * tokens::kSpace3),
                       static_cast<int16_t>(around.height + 2 * tokens::kSpace3)};
  size_t differing = 0;
  for (int32_t y = 0; y < plain.image.height; ++y) {
    for (int32_t x = 0; x < plain.image.width; ++x) {
      const size_t at = static_cast<size_t>(y) * plain.image.width + static_cast<size_t>(x);
      if (plain.image.levels[at] == changed.image.levels[at]) continue;
      ++differing;
      ASSERT_TRUE(holds(near, static_cast<int16_t>(x), static_cast<int16_t>(y))) << x << "," << y;
    }
  }
  EXPECT_GT(differing, 0u);
}

struct WantedState {
  const char* name;
  uint8_t matrix;
};

struct WantedPage {
  const char* state;
  StringId title;
  std::vector<StringId> rows;
};

}  // namespace

TEST(Settings, BoardHoldsEveryState) {
  using namespace dink::boards;
  const BoardDef* board = boardShown();
  ASSERT_NE(board, nullptr);
  const WantedState wanted[] = {
      {"groups", kPopulated},
      {"page-reading", kPopulated},
      {"page-display", kPopulated},
      {"page-controls", kPopulated},
      {"page-library", kPopulated},
      {"page-network", kPopulated},
      {"page-device", kPopulated},
      {"changing-choice", 0},
      {"changing-toggle", 0},
      {"changing-stepper", 0},
      {"worst-case", kWorstCase},
      {"focus-group", 0},
      {"focus-row", 0},
      {"pressed-row", 0},
  };
  const size_t count = sizeof(wanted) / sizeof(wanted[0]);
  ASSERT_EQ(board->stateCount, count);
  for (size_t i = 0; i < count; ++i) {
    const StateDef& state = board->states[i];
    EXPECT_STREQ(state.name, wanted[i].name);
    EXPECT_EQ(state.matrix, wanted[i].matrix) << wanted[i].name;
    EXPECT_FALSE(state.landscape) << wanted[i].name;
  }

  // The four cells of the matrix the board has no state for.
  ASSERT_EQ(board->noteCount, 4);
  EXPECT_EQ(board->notes[0].state, kLoading);
  EXPECT_FALSE(board->notes[0].deferred);
  EXPECT_EQ(board->notes[1].state, kEmpty);
  EXPECT_FALSE(board->notes[1].deferred);
  EXPECT_EQ(board->notes[2].state, kError);
  EXPECT_TRUE(board->notes[2].deferred);
  EXPECT_STREQ(board->notes[2].epic, "each row's epic");
  EXPECT_EQ(board->notes[3].state, kIndexing);
  EXPECT_FALSE(board->notes[3].deferred);
  for (uint8_t i = 0; i < board->noteCount; ++i) {
    ASSERT_NE(board->notes[i].reason, nullptr);
    EXPECT_NE(board->notes[i].reason[0], '\0');
  }
}

TEST(Settings, GroupsAreSix) {
  const StateDef* groups = settingsState("groups");
  ASSERT_NE(groups, nullptr);
  const StringId names[] = {StringId::ReadingSettings, StringId::DisplayAndLight, StringId::Controls,
                            StringId::Library,         StringId::Network,         StringId::Device};
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    const dink::ui::Record record = recordOf(*groups, lang);
    EXPECT_TRUE(record.truncatedLabels.empty());
    EXPECT_FALSE(record.pager);
    const std::vector<dink::ui::RecordedTarget> rows = targetsOf(record, Action::OpenSettingsGroup);
    ASSERT_EQ(rows.size(), 6u);
    for (size_t i = 0; i < rows.size(); ++i) {
      EXPECT_EQ(rows[i].value, static_cast<int16_t>(i));
      EXPECT_GE(rows[i].hit.height, tokens::kTouchTarget);
      if (i > 0) {
        EXPECT_GE(rows[i].hit.y, rows[i - 1].hit.y + rows[i - 1].hit.height + tokens::kTargetGap);
      }
      // Each row names its group.
      const dink::ui::RecordedLabel* name = labelOf(record, names[i]);
      ASSERT_NE(name, nullptr) << dink::ui::tr(names[i], Lang::En);
      EXPECT_TRUE(holds(rows[i].hit, name->rect.x, static_cast<int16_t>(name->rect.y + name->rect.height / 2)));
    }
    // The list is the top of Settings: there is nothing to go back to.
    EXPECT_TRUE(targetsOf(record, Action::Back).empty());
    EXPECT_NE(labelOf(record, StringId::Settings), nullptr);
    EXPECT_EQ(targetsOf(record, Action::OpenTab).size(), static_cast<size_t>(tokens::kTabCount));
  }

  const dink::ui::Record record = recordOf(*groups);
  for (const dink::ui::RecordedTarget& row : targetsOf(record, Action::OpenSettingsGroup)) {
    const fui::ActionEvent raised = raisedAt(*groups, row.hit);
    EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::OpenSettingsGroup));
    EXPECT_EQ(raised.value, row.value);
  }
}

TEST(Settings, EachPageNamesItsGroupAndItsRows) {
  // The rows of spec 3.8's Settings table, as far as each group's first page
  // shows them.
  const WantedPage pages[] = {
      {"page-reading",
       StringId::ReadingSettings,
       {StringId::Font, StringId::TextSize, StringId::LineSpacing, StringId::Margins, StringId::Justified,
        StringId::Footer}},
      {"page-display",
       StringId::DisplayAndLight,
       {StringId::Theme, StringId::WaveformProfile, StringId::CleaningRefresh, StringId::Vcom, StringId::SleepScreen}},
      {"page-controls",
       StringId::Controls,
       {StringId::VolumeKeys, StringId::BezelKeys, StringId::ShortcutKey, StringId::Vibration}},
      {"page-library", StringId::Library, {StringId::DefaultSort, StringId::DefaultView, StringId::RebuildIndex}},
      {"page-network",
       StringId::Network,
       {StringId::WiFi, StringId::KoreaderSync, StringId::OpdsCatalogues, StringId::Calibre}},
      {"page-device",
       StringId::Device,
       {StringId::Language, StringId::DateAndTime, StringId::AutoPowerOff, StringId::BatteryLog, StringId::Storage,
        StringId::FirmwareUpdate, StringId::About}},
  };
  for (const WantedPage& page : pages) {
    const StateDef* shown = settingsState(page.state);
    ASSERT_NE(shown, nullptr) << page.state;
    for (const Lang lang : {Lang::En, Lang::Vi}) {
      const dink::ui::Record record = recordOf(*shown, lang);
      EXPECT_TRUE(record.truncatedLabels.empty()) << page.state;
      EXPECT_EQ(targetsOf(record, Action::Back).size(), 1u) << page.state;
      EXPECT_TRUE(targetsOf(record, Action::OpenSettingsGroup).empty()) << page.state;
      // The header names the group, over the rows.
      const dink::ui::RecordedLabel* title = labelOf(record, page.title);
      ASSERT_NE(title, nullptr) << page.state;
      int16_t under = static_cast<int16_t>(title->rect.y + title->rect.height);
      for (const StringId row : page.rows) {
        const dink::ui::RecordedLabel* name = nullptr;
        for (const dink::ui::RecordedLabel& label : record.labels) {
          if (label.stringId == static_cast<int16_t>(row) && label.rect.y >= under) name = &label;
        }
        ASSERT_NE(name, nullptr) << page.state << ": " << dink::ui::tr(row, Lang::En);
        under = static_cast<int16_t>(name->rect.y + name->rect.height);
      }
    }
  }

  // A tap on a row names the row by its place on the page.
  const StateDef* display = settingsState("page-display");
  const std::vector<dink::ui::RecordedTarget> rows = targetsOf(recordOf(*display), Action::ChangeSetting);
  ASSERT_EQ(rows.size(), 5u);
  for (size_t i = 0; i < rows.size(); ++i) {
    const fui::ActionEvent raised = raisedAt(*display, rows[i].hit);
    EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::ChangeSetting));
    EXPECT_EQ(raised.value, static_cast<int16_t>(i));
  }
}

TEST(Settings, WorstCaseCutsTheValueNeverTheLabel) {
  const StateDef* worst = settingsState("worst-case");
  ASSERT_NE(worst, nullptr);
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    const dink::ui::Record record = recordOf(*worst, lang);
    EXPECT_TRUE(record.truncatedLabels.empty());
    EXPECT_NE(labelOf(record, StringId::WiFi), nullptr);

    // The network's name is the one value 32 characters long, and it is cut.
    size_t names = 0;
    size_t cut = 0;
    for (const dink::ui::RecordedLabel& label : record.labels) {
      if (label.stringId >= 0) continue;
      if (label.ellipsised) ++cut;
      if (label.text.size() != 32) continue;
      ++names;
      EXPECT_TRUE(label.ellipsised);
      EXPECT_EQ(label.lines, 1);
    }
    EXPECT_EQ(names, 1u);
    // Every row of the page holds a value too long for it.
    EXPECT_EQ(cut, targetsOf(record, Action::ChangeSetting).size());
    EXPECT_GE(cut, 2u);
  }

  // No state of the board cuts a fixed label, in either language.
  const BoardDef* board = boardShown();
  ASSERT_NE(board, nullptr);
  for (uint16_t s = 0; s < board->stateCount; ++s) {
    for (const Lang lang : {Lang::En, Lang::Vi}) {
      EXPECT_TRUE(recordOf(board->states[s], lang).truncatedLabels.empty())
          << board->states[s].name << (lang == Lang::Vi ? " vi" : " en");
    }
  }
}

TEST(Settings, LongGroupPages) {
  // Reading has more rows than a page holds.
  const StateDef* reading = settingsState("page-reading");
  ASSERT_NE(reading, nullptr);
  const dink::ui::Record record = recordOf(*reading);
  EXPECT_TRUE(record.pager);
  EXPECT_FALSE(record.scrollIndicator);
  EXPECT_NE(labelOf(record, StringId::PageOf), nullptr);
  // Page 1: there is a next page and no page before it.
  EXPECT_TRUE(targetsOf(record, Action::PagePrev).empty());
  const std::vector<dink::ui::RecordedTarget> next = targetsOf(record, Action::PageNext);
  ASSERT_EQ(next.size(), 1u);
  // The pager stands clear of the last row and of the tabs.
  for (const auto& target : record.targets) {
    if (target.action == static_cast<uint16_t>(Action::PageNext)) continue;
    const bool over = target.hit.y + target.hit.height + tokens::kTargetGap <= next[0].hit.y;
    const bool under = next[0].hit.y + next[0].hit.height + tokens::kTargetGap <= target.hit.y;
    EXPECT_TRUE(over || under) << target.action;
  }

  // The second page is the one the toggle state shows.
  const StateDef* toggled = settingsState("changing-toggle");
  ASSERT_NE(toggled, nullptr);
  const dink::ui::Record last = recordOf(*toggled);
  EXPECT_TRUE(last.pager);
  EXPECT_EQ(targetsOf(last, Action::PagePrev).size(), 1u);
  EXPECT_TRUE(targetsOf(last, Action::PageNext).empty());

  // A group whose rows fit shows no pager.
  for (const char* name : {"page-display", "page-controls", "page-library", "page-network", "page-device"}) {
    const StateDef* page = settingsState(name);
    ASSERT_NE(page, nullptr) << name;
    const dink::ui::Record whole = recordOf(*page);
    EXPECT_FALSE(whole.pager) << name;
    EXPECT_FALSE(whole.scrollIndicator) << name;
  }
}

TEST(Settings, ChangingStatesShowEachWayToChange) {
  // A choice sheet over the page, one button to an option.
  const StateDef* choice = settingsState("changing-choice");
  ASSERT_NE(choice, nullptr);
  const dink::ui::Record chosen = recordOf(*choice);
  const std::vector<dink::ui::RecordedTarget> options = targetsOf(chosen, Action::ChooseOption);
  ASSERT_EQ(options.size(), 3u);
  for (size_t i = 0; i < options.size(); ++i) {
    EXPECT_EQ(options[i].layer, tokens::kOverlayLayer);
    EXPECT_EQ(options[i].value, static_cast<int16_t>(i));
    const fui::ActionEvent raised = raisedAt(*choice, options[i].hit);
    EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::ChooseOption));
    EXPECT_EQ(raised.value, static_cast<int16_t>(i));
  }
  for (const StringId id : {StringId::Clear, StringId::Balanced, StringId::Fast}) {
    EXPECT_NE(labelOf(chosen, id), nullptr) << dink::ui::tr(id, Lang::En);
  }
  // The sheet is named after its setting, which the page behind it lists too.
  size_t named = 0;
  for (const dink::ui::RecordedLabel& label : chosen.labels) {
    if (label.stringId == static_cast<int16_t>(StringId::WaveformProfile)) ++named;
  }
  EXPECT_EQ(named, 2u);
  EXPECT_NE(shotOf("changing-choice").image.levels, shotOf("page-display").image.levels);

  // A toggle row is one target; a stepper row is its two buttons.
  const StateDef* toggle = settingsState("changing-toggle");
  ASSERT_NE(toggle, nullptr);
  const dink::ui::Record toggled = recordOf(*toggle);
  EXPECT_NE(labelOf(toggled, StringId::LeftHandedLayout), nullptr);
  EXPECT_EQ(targetsOf(toggled, Action::ChangeSetting).size(), 2u);

  const StateDef* stepper = settingsState("changing-stepper");
  ASSERT_NE(stepper, nullptr);
  const dink::ui::Record stepped = recordOf(*stepper);
  // Three steppers: the first stands at the top of its range and the second
  // at the bottom, so each has lost one button.
  EXPECT_EQ(targetsOf(stepped, Action::StepDown).size(), 2u);
  EXPECT_EQ(targetsOf(stepped, Action::StepUp).size(), 2u);
  const dink::ui::Record resting = recordOf(*settingsState("page-reading"));
  EXPECT_EQ(targetsOf(resting, Action::StepDown).size(), 3u);
  EXPECT_EQ(targetsOf(resting, Action::StepUp).size(), 3u);
  for (const dink::ui::RecordedTarget& down : targetsOf(resting, Action::StepDown)) {
    const fui::ActionEvent raised = raisedAt(*settingsState("page-reading"), down.hit);
    EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::StepDown));
    EXPECT_EQ(raised.value, down.value);
  }
}

TEST(Settings, ScriptedStatesReachTheirControl) {
  const StateDef* focusGroup = settingsState("focus-group");
  const StateDef* focusRow = settingsState("focus-row");
  const StateDef* pressed = settingsState("pressed-row");
  ASSERT_NE(focusGroup, nullptr);
  ASSERT_NE(focusRow, nullptr);
  ASSERT_NE(pressed, nullptr);

  // Focus starts on the first group and moves down the list.
  const std::vector<dink::ui::RecordedTarget> groups =
      targetsOf(recordOf(*settingsState("groups")), Action::OpenSettingsGroup);
  ASSERT_EQ(groups.size(), 6u);
  ASSERT_GE(focusGroup->scriptLength, 1);
  ASSERT_LE(static_cast<size_t>(focusGroup->scriptLength), groups.size());
  expectChangeOnlyNear(shotOf("groups"), shotOf("focus-group"), groups[focusGroup->scriptLength - 1].hit);

  // On a page Back comes first, then the rows.
  const std::vector<dink::ui::RecordedTarget> rows =
      targetsOf(recordOf(*settingsState("page-display")), Action::ChangeSetting);
  ASSERT_FALSE(rows.empty());
  ASSERT_GE(focusRow->scriptLength, 2);
  ASSERT_LE(static_cast<size_t>(focusRow->scriptLength - 2), rows.size() - 1);
  expectChangeOnlyNear(shotOf("page-display"), shotOf("focus-row"), rows[focusRow->scriptLength - 2].hit);

  // The press lands on a row and shows on it alone.
  ASSERT_EQ(pressed->scriptLength, 1);
  const dink::ui::RecordedTarget* landed = nullptr;
  for (const dink::ui::RecordedTarget& row : rows) {
    if (holds(row.hit, pressed->script[0].x, pressed->script[0].y)) landed = &row;
  }
  ASSERT_NE(landed, nullptr);
  expectChangeOnlyNear(shotOf("page-display"), shotOf("pressed-row"), landed->hit);
}
