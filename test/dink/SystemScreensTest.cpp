#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/screens/CrashReport.h"
#include "dink/screens/FirmwareUpdate.h"
#include "dink/screens/FirstRunSetup.h"
#include "dink/screens/LowBattery.h"
#include "dink/screens/NoSdCard.h"
#include "dink/screens/SleepScreen.h"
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
using dink::ui::Record;
using dink::ui::RecordedLabel;
using dink::ui::RecordedTarget;
using dink::ui::StringId;
using dink::ui::Theme;

constexpr Lang kLanguages[] = {Lang::En, Lang::Vi};

const StateDef* shownState(const char* board, const char* state) {
  const BoardDef* found = dink::test::findBoard(board);
  return found == nullptr ? nullptr : dink::test::findState(*found, state);
}

// One frame of the state over the scene's interaction buffer, left open so a
// test can read what it raises.
void openFrame(Scene& scene, const StateDef& state, const fui::InputSnapshot& input) {
  scene.input = input;
  scene.frame =
      std::make_unique<dink::ui::UiFrame>(scene.canvas->target(), scene.device, scene.input, scene.interactions);
  scene.record = Record{};
  state.draw(*scene.canvas, *scene.frame, dink::boards::fixtures());
}

fui::InputSnapshot releasedAt(fui::Rect rect) {
  fui::InputSnapshot input{};
  input.touchReleased = true;
  input.touchX = static_cast<int16_t>(rect.x + rect.width / 2);
  input.touchY = static_cast<int16_t>(rect.y + rect.height / 2);
  return input;
}

std::vector<RecordedTarget> targetsOf(const Record& record, Action action) {
  std::vector<RecordedTarget> targets;
  for (const RecordedTarget& target : record.targets) {
    if (target.action == static_cast<uint16_t>(action)) targets.push_back(target);
  }
  return targets;
}

const RecordedLabel* labelOf(const Record& record, StringId id) {
  for (const RecordedLabel& label : record.labels) {
    if (label.stringId == static_cast<int16_t>(id)) return &label;
  }
  return nullptr;
}

const RecordedLabel* labelReading(const Record& record, const std::string& text) {
  for (const RecordedLabel& label : record.labels) {
    if (label.text == text) return &label;
  }
  return nullptr;
}

bool anyLabelHolds(const Record& record, const std::string& part) {
  for (const RecordedLabel& label : record.labels) {
    if (label.text.find(part) != std::string::npos) return true;
  }
  return false;
}

// The record of the state at rest.
Record recordOf(const StateDef& state, Lang lang = Lang::En) {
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

// The state's one target for `action` raises it when tapped.
void expectRaises(const StateDef& state, Action action) {
  const std::vector<RecordedTarget> targets = targetsOf(recordOf(state), action);
  ASSERT_EQ(targets.size(), 1u) << state.name << " " << dink::sim::actionName(action);
  EXPECT_EQ(raisedAt(state, targets[0].hit).action, static_cast<fui::ActionId>(action)) << state.name;
}

struct WantedState {
  const char* name;
  uint8_t matrix;
};

struct WantedBoard {
  const char* name;
  std::vector<WantedState> states;
  // The cells of the matrix the board has no state for.
  std::vector<uint8_t> notes;
};

}  // namespace

TEST(System, BoardsHoldEveryState) {
  using namespace dink::boards;
  const std::vector<uint8_t> fixedCopy = {kWorstCase, kLoading, kEmpty, kError, kIndexing};
  const WantedBoard wanted[] = {
      {"first-run-setup",
       {{"language", kPopulated},
        {"font", kPopulated},
        {"tap-zones", kPopulated},
        {"last-step", kPopulated},
        {"focus", kPopulated}},
       fixedCopy},
      {"sleep-screen",
       {{"cover", kPopulated},
        {"chosen-image", 0},
        {"placeholder", kLoading},
        {"long-title", kWorstCase},
        {"no-book", kEmpty},
        {"low-battery", 0}},
       {kError, kIndexing}},
      {"no-sd-card", {{"no-card", kPopulated}, {"unreadable", kPopulated}}, fixedCopy},
      {"low-battery", {{"too-low", kPopulated}, {"charging", kPopulated}}, fixedCopy},
      {"crash-report", {{"restarted", kPopulated}, {"boot-loop", kPopulated}}, fixedCopy},
      {"firmware-update",
       {{"found", kPopulated}, {"installing", kLoading}, {"updated", 0}, {"failed", kError}, {"invalid", kError}},
       {kWorstCase, kEmpty, kIndexing}},
  };
  for (const WantedBoard& want : wanted) {
    const BoardDef* board = dink::test::findBoard(want.name);
    ASSERT_NE(board, nullptr) << want.name;
    ASSERT_EQ(board->stateCount, want.states.size()) << want.name;
    for (size_t i = 0; i < want.states.size(); ++i) {
      const StateDef& state = board->states[i];
      EXPECT_STREQ(state.name, want.states[i].name) << want.name;
      EXPECT_EQ(state.matrix, want.states[i].matrix) << want.name << "/" << want.states[i].name;
      EXPECT_STREQ(state.contractIds, "UI-10") << want.name;
      EXPECT_FALSE(state.landscape) << want.name;
    }
    ASSERT_EQ(board->noteCount, want.notes.size()) << want.name;
    for (size_t i = 0; i < want.notes.size(); ++i) {
      EXPECT_EQ(board->notes[i].state, want.notes[i]) << want.name;
      // None of these is another epic's to build: each has its reason.
      EXPECT_FALSE(board->notes[i].deferred) << want.name;
      ASSERT_NE(board->notes[i].reason, nullptr) << want.name;
      EXPECT_NE(board->notes[i].reason[0], '\0') << want.name;
    }
  }
}

TEST(System, SetupStepsRaiseBackAndNext) {
  const StateDef* font = shownState("first-run-setup", "font");
  ASSERT_NE(font, nullptr);
  expectRaises(*font, Action::SetupBack);
  expectRaises(*font, Action::SetupNext);
  EXPECT_TRUE(targetsOf(recordOf(*font), Action::SetupFinish).empty());

  const StateDef* last = shownState("first-run-setup", "last-step");
  ASSERT_NE(last, nullptr);
  expectRaises(*last, Action::SetupBack);
  expectRaises(*last, Action::SetupFinish);
  const Record lastRecord = recordOf(*last);
  EXPECT_TRUE(targetsOf(lastRecord, Action::SetupNext).empty());
  EXPECT_NE(labelOf(lastRecord, StringId::StartReading), nullptr);

  // Nothing comes before the first step.
  const StateDef* first = shownState("first-run-setup", "language");
  ASSERT_NE(first, nullptr);
  expectRaises(*first, Action::SetupNext);
  EXPECT_TRUE(targetsOf(recordOf(*first), Action::SetupBack).empty());
}

TEST(System, SetupNamesItsStep) {
  const char* const states[] = {"language", "font", "tap-zones"};
  const char* const counts[] = {"Step 1 of 3", "Step 2 of 3", "Step 3 of 3"};
  for (size_t i = 0; i < sizeof(states) / sizeof(states[0]); ++i) {
    const StateDef* state = shownState("first-run-setup", states[i]);
    ASSERT_NE(state, nullptr) << states[i];
    EXPECT_NE(labelReading(recordOf(*state), counts[i]), nullptr) << states[i];
  }
}

TEST(System, SetupChoicesRaiseTheirPlace) {
  for (const char* name : {"language", "tap-zones"}) {
    const StateDef* state = shownState("first-run-setup", name);
    ASSERT_NE(state, nullptr) << name;
    const std::vector<RecordedTarget> choices = targetsOf(recordOf(*state), Action::SetupChoose);
    ASSERT_EQ(choices.size(), 2u) << name;
    for (size_t i = 0; i < choices.size(); ++i) {
      EXPECT_EQ(choices[i].value, static_cast<int16_t>(i)) << name;
      const fui::ActionEvent raised = raisedAt(*state, choices[i].hit);
      EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::SetupChoose)) << name;
      EXPECT_EQ(raised.value, static_cast<int16_t>(i)) << name;
    }
  }

  // Both languages are named in their own words, whatever the interface's.
  const StateDef* language = shownState("first-run-setup", "language");
  for (const Lang lang : kLanguages) {
    const Record record = recordOf(*language, lang);
    EXPECT_NE(labelReading(record, "English"), nullptr);
    EXPECT_NE(labelReading(record, "Tiếng Việt"), nullptr);
  }
}

TEST(System, SetupFontShowsItsNameAndASample) {
  const StateDef* font = shownState("first-run-setup", "font");
  ASSERT_NE(font, nullptr);
  EXPECT_NE(font->flags & dink::boards::kStandInText, 0);
  const Record record = recordOf(*font);
  EXPECT_NE(labelReading(record, "Literata"), nullptr);
  ASSERT_EQ(record.textRects.size(), 1u);
  const std::vector<RecordedTarget> back = targetsOf(record, Action::SetupBack);
  ASSERT_EQ(back.size(), 1u);
  EXPECT_LE(record.textRects[0].y + record.textRects[0].height, back[0].hit.y);

  Scene scene;
  const fui::Rect block = dink::setupSampleBlock(*scene.canvas);
  EXPECT_EQ(block.x, record.textRects[0].x);
  EXPECT_EQ(block.y, record.textRects[0].y);
  EXPECT_EQ(block.height, tokens::kSetupSampleHeight);
}

TEST(System, SetupFocusStandsOnALanguage) {
  const BoardDef* board = dink::test::findBoard("first-run-setup");
  ASSERT_NE(board, nullptr);
  const StateDef* focus = dink::test::findState(*board, "focus");
  const StateDef* language = dink::test::findState(*board, "language");
  ASSERT_NE(focus, nullptr);
  ASSERT_NE(language, nullptr);
  ASSERT_GT(focus->scriptLength, 0);

  const RenderResult plain = dink::sim::render(*board, *language, Theme::Light, Lang::En, false);
  const RenderResult focused = dink::sim::render(*board, *focus, Theme::Light, Lang::En, false);
  ASSERT_GT(plain.image.width, 0);
  ASSERT_EQ(plain.image.levels.size(), focused.image.levels.size());
  const std::vector<RecordedTarget> choices = targetsOf(plain.record, Action::SetupChoose);
  ASSERT_EQ(choices.size(), 2u);
  // The ring is drawn round the first choice and nowhere else.
  const fui::Rect near = choices[0].hit;
  size_t differing = 0;
  for (int32_t y = 0; y < plain.image.height; ++y) {
    for (int32_t x = 0; x < plain.image.width; ++x) {
      const size_t at = static_cast<size_t>(y) * plain.image.width + static_cast<size_t>(x);
      if (plain.image.levels[at] == focused.image.levels[at]) continue;
      ++differing;
      ASSERT_TRUE(y >= near.y - tokens::kSpace3 && y < near.y + near.height + tokens::kSpace3) << x << "," << y;
    }
  }
  EXPECT_GT(differing, 0u);
}

TEST(System, TapZoneDiagramUsesBasicsOnly) {
  const BoardDef* board = dink::test::findBoard("first-run-setup");
  ASSERT_NE(board, nullptr);
  const StateDef* zones = dink::test::findState(*board, "tap-zones");
  ASSERT_NE(zones, nullptr);

  // Solid chrome: smoothed edges are gray by design.
  const RenderResult shot = dink::sim::render(*board, *zones, Theme::Light, Lang::En, false, false);
  ASSERT_GT(shot.image.width, 0);
  EXPECT_TRUE(shot.record.imageRects.empty());
  EXPECT_TRUE(shot.record.textRects.empty());
  for (const uint8_t level : shot.image.levels) ASSERT_TRUE(level == 0 || level == 15) << static_cast<int>(level);

  // The right hand turns the page forward at the right; the left hand's
  // diagram is the mirror of it.
  const RecordedLabel* previous = labelOf(shot.record, StringId::ZonePrevious);
  const RecordedLabel* menu = labelOf(shot.record, StringId::ZoneMenu);
  const RecordedLabel* next = labelOf(shot.record, StringId::ZoneNext);
  ASSERT_NE(previous, nullptr);
  ASSERT_NE(menu, nullptr);
  ASSERT_NE(next, nullptr);
  EXPECT_LT(previous->rect.x, menu->rect.x);
  EXPECT_LT(menu->rect.x, next->rect.x);

  const StateDef* last = dink::test::findState(*board, "last-step");
  ASSERT_NE(last, nullptr);
  const Record mirrored = recordOf(*last);
  ASSERT_NE(labelOf(mirrored, StringId::ZonePrevious), nullptr);
  ASSERT_NE(labelOf(mirrored, StringId::ZoneNext), nullptr);
  EXPECT_GT(labelOf(mirrored, StringId::ZonePrevious)->rect.x, labelOf(mirrored, StringId::ZoneNext)->rect.x);
}

TEST(System, SleepScreenHasNoTargets) {
  const BoardDef* board = dink::test::findBoard("sleep-screen");
  ASSERT_NE(board, nullptr);
  for (uint16_t s = 0; s < board->stateCount; ++s) {
    for (const Lang lang : kLanguages) {
      EXPECT_TRUE(recordOf(board->states[s], lang).targets.empty()) << board->states[s].name;
    }
  }
}

TEST(System, SleepScreenShowsWhatItIsGiven) {
  const StateDef* cover = shownState("sleep-screen", "cover");
  ASSERT_NE(cover, nullptr);
  const Record covered = recordOf(*cover);
  ASSERT_EQ(covered.imageRects.size(), 1u);
  EXPECT_EQ(covered.imageRects[0].width, static_cast<int16_t>(tokens::kCoverSleepWidth));
  EXPECT_EQ(covered.imageRects[0].height, static_cast<int16_t>(tokens::kCoverSleepHeight));
  EXPECT_TRUE(anyLabelHolds(covered, "%"));
  EXPECT_NE(labelOf(covered, StringId::WakeHint), nullptr);
  EXPECT_EQ(labelOf(covered, StringId::BatteryLow), nullptr);

  // A chosen image stands alone.
  const StateDef* chosen = shownState("sleep-screen", "chosen-image");
  ASSERT_NE(chosen, nullptr);
  const Record image = recordOf(*chosen);
  EXPECT_EQ(image.imageRects.size(), 1u);
  EXPECT_TRUE(image.labels.empty());

  const StateDef* placeholder = shownState("sleep-screen", "placeholder");
  ASSERT_NE(placeholder, nullptr);
  const Record framed = recordOf(*placeholder);
  EXPECT_TRUE(framed.imageRects.empty());
  EXPECT_TRUE(anyLabelHolds(framed, "%"));

  // The 120 characters stand inside the frame and, cut to its lines, under it.
  const StateDef* longTitle = shownState("sleep-screen", "long-title");
  ASSERT_NE(longTitle, nullptr);
  const Record longest = recordOf(*longTitle);
  EXPECT_TRUE(longest.imageRects.empty());
  const char* title = dink::displayTitle(dink::boards::fixtures().books[dink::boards::kBookLongVietnamese]);
  size_t drawn = 0;
  size_t cut = 0;
  for (const RecordedLabel& label : longest.labels) {
    if (label.text != title) continue;
    ++drawn;
    if (label.ellipsised && label.lines == tokens::kTitleLines) ++cut;
  }
  EXPECT_EQ(drawn, 2u);
  EXPECT_EQ(cut, 1u);

  const StateDef* noBook = shownState("sleep-screen", "no-book");
  ASSERT_NE(noBook, nullptr);
  const Record empty = recordOf(*noBook);
  EXPECT_TRUE(empty.imageRects.empty());
  EXPECT_NE(labelOf(empty, StringId::Sleeping), nullptr);

  const StateDef* low = shownState("sleep-screen", "low-battery");
  ASSERT_NE(low, nullptr);
  const Record lowRecord = recordOf(*low);
  EXPECT_EQ(lowRecord.imageRects.size(), 1u);
  EXPECT_NE(labelOf(lowRecord, StringId::BatteryLow), nullptr);
}

TEST(System, NoCardOffersTryAgainAndPowerOff) {
  for (const char* name : {"no-card", "unreadable"}) {
    const StateDef* state = shownState("no-sd-card", name);
    ASSERT_NE(state, nullptr) << name;
    expectRaises(*state, Action::RetryCard);
    expectRaises(*state, Action::PowerOff);
  }
  EXPECT_NE(labelReading(recordOf(*shownState("no-sd-card", "no-card")), "No SD card"), nullptr);
  // An unreadable card says what to do about it.
  EXPECT_TRUE(anyLabelHolds(recordOf(*shownState("no-sd-card", "unreadable")), "FAT32"));
}

TEST(System, LowBatterySaysToPlugIn) {
  const StateDef* tooLow = shownState("low-battery", "too-low");
  ASSERT_NE(tooLow, nullptr);
  const Record record = recordOf(*tooLow);
  EXPECT_NE(labelReading(record, "Plug in to charge"), nullptr);
  EXPECT_TRUE(record.targets.empty());

  dink::LowBatteryState state;
  state.charging = true;
  state.percent = 37;
  Scene scene;
  dink::drawLowBattery(*scene.canvas, *scene.frame, state);
  scene.frame->finish();
  EXPECT_NE(labelReading(scene.record, "Charging"), nullptr);
  EXPECT_NE(labelReading(scene.record, "37%"), nullptr);
  EXPECT_EQ(labelReading(scene.record, "Plug in to charge"), nullptr);
  EXPECT_TRUE(scene.record.targets.empty());
}

TEST(System, CrashReportOffersContinueAndHome) {
  const StateDef* restarted = shownState("crash-report", "restarted");
  ASSERT_NE(restarted, nullptr);
  expectRaises(*restarted, Action::ContinueReading);
  expectRaises(*restarted, Action::GoHome);
  EXPECT_NE(labelReading(recordOf(*restarted), "A report was saved to the card."), nullptr);

  // Home is already open: there is no book to continue.
  const StateDef* bootLoop = shownState("crash-report", "boot-loop");
  ASSERT_NE(bootLoop, nullptr);
  expectRaises(*bootLoop, Action::GoHome);
  EXPECT_TRUE(targetsOf(recordOf(*bootLoop), Action::ContinueReading).empty());
}

TEST(System, UpdateFoundOffersInstallAndNotNow) {
  const StateDef* found = shownState("firmware-update", "found");
  ASSERT_NE(found, nullptr);
  expectRaises(*found, Action::InstallUpdate);
  expectRaises(*found, Action::Dismiss);
  // Both versions: the one found and the one in use.
  const Record record = recordOf(*found);
  EXPECT_TRUE(anyLabelHolds(record, "1.1.0"));
  EXPECT_TRUE(anyLabelHolds(record, "1.0.0"));

  const StateDef* failed = shownState("firmware-update", "failed");
  ASSERT_NE(failed, nullptr);
  expectRaises(*failed, Action::InstallUpdate);
  expectRaises(*failed, Action::Dismiss);
  EXPECT_NE(labelReading(recordOf(*failed), "Still on the old version."), nullptr);

  const StateDef* invalid = shownState("firmware-update", "invalid");
  ASSERT_NE(invalid, nullptr);
  EXPECT_TRUE(targetsOf(recordOf(*invalid), Action::InstallUpdate).empty());
  EXPECT_EQ(recordOf(*invalid).targets.size(), 1u);
}

TEST(System, UpdateInstallingHasNoTargets) {
  const StateDef* installing = shownState("firmware-update", "installing");
  ASSERT_NE(installing, nullptr);
  const Record record = recordOf(*installing);
  EXPECT_TRUE(record.targets.empty());
  EXPECT_NE(labelReading(record, "Do not power off"), nullptr);
  EXPECT_NE(labelOf(record, StringId::Installing), nullptr);
}

TEST(System, FixedCopyIsNeverCut) {
  for (const char* name : {"first-run-setup", "no-sd-card", "low-battery", "crash-report", "firmware-update"}) {
    const BoardDef* board = dink::test::findBoard(name);
    ASSERT_NE(board, nullptr) << name;
    for (uint16_t s = 0; s < board->stateCount; ++s) {
      for (const Lang lang : kLanguages) {
        const Record record = recordOf(board->states[s], lang);
        EXPECT_TRUE(record.truncatedLabels.empty()) << name << "/" << board->states[s].name;
        for (const RecordedLabel& label : record.labels) {
          EXPECT_FALSE(label.ellipsised) << name << "/" << board->states[s].name << ": " << label.text;
          EXPECT_EQ(label.missingGlyphs, 0) << name << "/" << board->states[s].name << ": " << label.text;
        }
      }
    }
  }
}
