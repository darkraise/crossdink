#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/screens/QuickPanel.h"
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
using dink::boards::InputStep;
using dink::boards::StateDef;
using dink::sim::RenderResult;
using dink::test::Scene;
using dink::ui::Lang;
using dink::ui::StringId;
using dink::ui::Theme;

const BoardDef* panelBoard() { return dink::test::findBoard("quick-panel"); }

const StateDef* panelState(const char* name) {
  const BoardDef* board = panelBoard();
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
  const BoardDef* board = panelBoard();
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

constexpr Action kPanelActions[] = {
    Action::SetBrightness, Action::SetWarmth,    Action::ToggleWifi, Action::ToggleNight,
    Action::RefreshScreen, Action::OpenTransfer, Action::Sleep,
};

}  // namespace

TEST(QuickPanel, BoardHoldsEveryState) {
  using namespace dink::boards;
  const BoardDef* board = panelBoard();
  ASSERT_NE(board, nullptr);
  const WantedState wanted[] = {
      {"open-home", kPopulated},
      {"open-reading", kPopulated},
      {"sliders-min", 0},
      {"sliders-mid", 0},
      {"sliders-max", 0},
      {"light-off", 0},
      {"wifi-off", kOffline},
      {"wifi-connecting", kLoading},
      {"wifi-on", 0},
      {"night-off", 0},
      {"night-on", 0},
      {"refresh-pressed", 0},
      {"error", kError},
      {"worst-case", kWorstCase},
      {"focus-slider", 0},
      {"focus-toggle", 0},
  };
  const size_t count = sizeof(wanted) / sizeof(wanted[0]);
  ASSERT_EQ(board->stateCount, count);
  for (size_t i = 0; i < count; ++i) {
    const StateDef& state = board->states[i];
    EXPECT_STREQ(state.name, wanted[i].name);
    EXPECT_EQ(state.matrix, wanted[i].matrix) << wanted[i].name;
    EXPECT_FALSE(state.landscape) << wanted[i].name;
    // Only the first state stands over Home; the others over a page of text.
    EXPECT_EQ((state.flags & kStandInText) != 0, i != 0) << wanted[i].name;
  }

  // The two cells of the matrix the board has no state for.
  ASSERT_EQ(board->noteCount, 2);
  EXPECT_EQ(board->notes[0].state, kEmpty);
  EXPECT_FALSE(board->notes[0].deferred);
  EXPECT_NE(std::string(board->notes[0].reason).find("fixed"), std::string::npos);
  EXPECT_EQ(board->notes[1].state, kIndexing);
  EXPECT_FALSE(board->notes[1].deferred);
  EXPECT_NE(std::string(board->notes[1].reason).find("library"), std::string::npos);
}

TEST(QuickPanel, OpenShowsEveryControl) {
  for (const char* name : {"open-home", "open-reading"}) {
    const StateDef* open = panelState(name);
    ASSERT_NE(open, nullptr) << name;
    for (const Lang lang : {Lang::En, Lang::Vi}) {
      const dink::ui::Record record = recordOf(*open, lang);
      for (const StringId id : {StringId::Brightness, StringId::Warmth, StringId::WiFi, StringId::Night,
                                StringId::Refresh, StringId::Transfer, StringId::Sleep}) {
        EXPECT_NE(labelOf(record, id), nullptr) << name << ": " << dink::ui::tr(id, Lang::En);
      }
      // The clock is the text the state supplies.
      EXPECT_NE(labelWith(record, "21:04"), nullptr) << name;
      EXPECT_NE(labelWith(record, "60%"), nullptr) << name;
      EXPECT_NE(labelWith(record, "30%"), nullptr) << name;
      EXPECT_TRUE(record.truncatedLabels.empty()) << name;

      // Every control of the panel is declared once, on the panel's layer.
      for (const Action action : kPanelActions) {
        size_t declared = 0;
        for (const auto& target : record.targets) {
          if (target.action != static_cast<uint16_t>(action)) continue;
          ++declared;
          EXPECT_EQ(target.layer, tokens::kOverlayLayer) << name << ": " << static_cast<int>(action);
        }
        EXPECT_EQ(declared, 1u) << name << ": " << static_cast<int>(action);
      }
    }
  }
}

TEST(QuickPanel, StandsOverHomeAndOverThePage) {
  const RenderResult overHome = shotOf("open-home");
  const RenderResult overPage = shotOf("open-reading");
  ASSERT_GT(overHome.image.width, 0);
  ASSERT_GT(overPage.image.width, 0);

  // Home is drawn under the panel: its own controls are still declared, on
  // the screen's layer.
  EXPECT_EQ(hitsOf(overHome.record, Action::ContinueReading).size(), 1u);
  EXPECT_TRUE(overPage.record.textRects.size() == 1u);
  EXPECT_TRUE(overHome.record.textRects.empty());

  // The panel cuts the page's text off at its top edge, and every control of
  // the panel is under that edge.
  const fui::Rect left = overPage.record.textRects[0];
  const int32_t panelTop = left.y + left.height;
  EXPECT_GE(panelTop, 2 * tokens::kTouchTarget);
  for (const auto& target : overPage.record.targets) EXPECT_GE(target.hit.y, panelTop);
}

TEST(QuickPanel, ControlsRaiseTheirActions) {
  const StateDef* open = panelState("open-reading");
  ASSERT_NE(open, nullptr);
  const dink::ui::Record record = recordOf(*open);

  for (const Action action :
       {Action::ToggleWifi, Action::ToggleNight, Action::RefreshScreen, Action::OpenTransfer, Action::Sleep}) {
    const std::vector<fui::Rect> hits = hitsOf(record, action);
    ASSERT_EQ(hits.size(), 1u) << static_cast<int>(action);
    EXPECT_EQ(raisedAt(*open, hits[0]), static_cast<fui::ActionId>(action));
  }

  // A finger held on a slider raises its action with the place along it.
  struct Dragged {
    Action action;
    uint16_t permille;
  };
  for (const Dragged& each : {Dragged{Action::SetBrightness, 710}, Dragged{Action::SetWarmth, 250}}) {
    const std::vector<fui::Rect> hits = hitsOf(record, each.action);
    ASSERT_EQ(hits.size(), 1u) << static_cast<int>(each.action);
    fui::InputSnapshot held{};
    held.touchHeld = true;
    held.touchX = static_cast<int16_t>(hits[0].x + hits[0].width * each.permille / tokens::kPermilleMax);
    held.touchY = static_cast<int16_t>(hits[0].y + hits[0].height / 2);
    Scene scene;
    openFrame(scene, *open, fui::InputSnapshot{});
    scene.frame->finish();
    openFrame(scene, *open, held);
    const fui::ActionEvent raised = scene.frame->finish();
    EXPECT_EQ(raised.action, static_cast<fui::ActionId>(each.action));
    EXPECT_NEAR(raised.dragPermille, each.permille, 5);
  }
}

TEST(QuickPanel, SlidersShowTheirEndsAndTheLightOff) {
  const StateDef* lowest = panelState("sliders-min");
  const StateDef* highest = panelState("sliders-max");
  const StateDef* off = panelState("light-off");
  ASSERT_NE(lowest, nullptr);
  ASSERT_NE(highest, nullptr);
  ASSERT_NE(off, nullptr);

  const dink::ui::Record atMin = recordOf(*lowest);
  EXPECT_NE(labelWith(atMin, "1%"), nullptr);
  EXPECT_NE(labelWith(atMin, "0%"), nullptr);
  EXPECT_EQ(labelWith(atMin, dink::ui::tr(StringId::Off, Lang::En)), nullptr);

  const dink::ui::Record atMax = recordOf(*highest);
  size_t full = 0;
  for (const dink::ui::RecordedLabel& label : atMax.labels) {
    if (label.text == "100%") ++full;
  }
  EXPECT_EQ(full, 2u);

  // With the light off the brightness says so and can still be dragged up;
  // the warmth has nothing to set.
  const dink::ui::Record dark = recordOf(*off);
  EXPECT_NE(labelWith(dark, dink::ui::tr(StringId::Off, Lang::En)), nullptr);
  EXPECT_EQ(hitsOf(dark, Action::SetBrightness).size(), 1u);
  EXPECT_TRUE(hitsOf(dark, Action::SetWarmth).empty());
  EXPECT_TRUE(dark.truncatedLabels.empty());
}

TEST(QuickPanel, WifiShowsItsState) {
  const StateDef* off = panelState("wifi-off");
  const StateDef* connecting = panelState("wifi-connecting");
  const StateDef* on = panelState("wifi-on");
  ASSERT_NE(off, nullptr);
  ASSERT_NE(connecting, nullptr);
  ASSERT_NE(on, nullptr);

  for (const Lang lang : {Lang::En, Lang::Vi}) {
    const dink::ui::Record busy = recordOf(*connecting, lang);
    EXPECT_NE(labelOf(busy, StringId::Connecting), nullptr);
    EXPECT_TRUE(busy.truncatedLabels.empty());
    EXPECT_EQ(labelOf(recordOf(*off, lang), StringId::Connecting), nullptr);
    EXPECT_EQ(labelOf(recordOf(*on, lang), StringId::Connecting), nullptr);
  }

  // Off, connecting and on are three different pictures.
  const RenderResult shownOff = shotOf("wifi-off");
  const RenderResult shownBusy = shotOf("wifi-connecting");
  const RenderResult shownOn = shotOf("wifi-on");
  ASSERT_GT(shownOff.image.width, 0);
  EXPECT_NE(shownOff.image.levels, shownBusy.image.levels);
  EXPECT_NE(shownOff.image.levels, shownOn.image.levels);
  EXPECT_NE(shownBusy.image.levels, shownOn.image.levels);
  EXPECT_NE(shotOf("night-off").image.levels, shotOf("night-on").image.levels);
}

TEST(QuickPanel, ErrorReturnsWifiToOffWithAToast) {
  const StateDef* error = panelState("error");
  const StateDef* off = panelState("wifi-off");
  ASSERT_NE(error, nullptr);
  ASSERT_NE(off, nullptr);
  const dink::ui::Record failed = recordOf(*error);
  EXPECT_NE(labelWith(failed, "Couldn't connect to Nha Sach Tre"), nullptr);
  EXPECT_EQ(labelOf(failed, StringId::Connecting), nullptr);
  EXPECT_TRUE(failed.truncatedLabels.empty());

  // The toast stands above the panel and takes none of its controls.
  const dink::ui::Record quiet = recordOf(*off);
  ASSERT_EQ(failed.targets.size(), quiet.targets.size());
  for (size_t i = 0; i < failed.targets.size(); ++i) {
    EXPECT_EQ(failed.targets[i].action, quiet.targets[i].action);
    EXPECT_EQ(failed.targets[i].hit.y, quiet.targets[i].hit.y);
  }
  EXPECT_NE(shotOf("error").image.levels, shotOf("wifi-off").image.levels);
}

TEST(QuickPanel, WorstCaseCutsTheNetworkNameNotTheLabel) {
  const std::string name = "Thu-Vien-Khoa-Hoc-Tong-Hop-5G-02";
  ASSERT_EQ(name.size(), 32u);
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    const RenderResult worst = shotOf("worst-case", lang);
    ASSERT_GT(worst.image.width, 0);
    EXPECT_TRUE(worst.record.truncatedLabels.empty());

    // The toast names the network, cut short and ending in an ellipsis.
    const std::string cut = name.substr(0, tokens::kQuotedTitleChars) + "...";
    bool shown = false;
    for (const dink::ui::RecordedLabel& label : worst.record.labels) {
      if (label.stringId >= 0 || label.text.find(cut) == std::string::npos) continue;
      shown = true;
      EXPECT_EQ(label.text.find(name), std::string::npos);
      EXPECT_FALSE(label.ellipsised);
    }
    EXPECT_TRUE(shown);
  }
  const RenderResult english = shotOf("worst-case");
  EXPECT_NE(labelWith(english.record, "Couldn't connect to " + name.substr(0, tokens::kQuotedTitleChars) + "..."),
            nullptr);
}

TEST(QuickPanel, ScriptedStatesReachTheirControl) {
  // The press lands on Refresh in either language.
  const StateDef* pressed = panelState("refresh-pressed");
  ASSERT_NE(pressed, nullptr);
  ASSERT_EQ(pressed->scriptLength, 1);
  const InputStep& press = pressed->script[0];
  EXPECT_EQ(press.kind, InputStep::TouchDown);
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    const std::vector<fui::Rect> refresh = hitsOf(recordOf(*pressed, lang), Action::RefreshScreen);
    ASSERT_EQ(refresh.size(), 1u);
    EXPECT_TRUE(holds(refresh[0], press.x, press.y));
  }

  // Each scripted state shows something the panel at rest does not.
  const RenderResult rest = shotOf("open-reading");
  ASSERT_GT(rest.image.width, 0);
  for (const char* name : {"refresh-pressed", "focus-slider", "focus-toggle"}) {
    const RenderResult shown = shotOf(name);
    ASSERT_EQ(shown.image.width, rest.image.width) << name;
    EXPECT_NE(shown.image.levels, rest.image.levels) << name;
  }
  EXPECT_NE(shotOf("focus-slider").image.levels, shotOf("focus-toggle").image.levels);
}

TEST(QuickPanel, WifiCannotBeTappedWhileConnecting) {
  const StateDef* off = panelState("wifi-off");
  const StateDef* connecting = panelState("wifi-connecting");
  const StateDef* on = panelState("wifi-on");
  ASSERT_NE(off, nullptr);
  ASSERT_NE(connecting, nullptr);
  ASSERT_NE(on, nullptr);
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    EXPECT_EQ(hitsOf(recordOf(*off, lang), Action::ToggleWifi).size(), 1u);
    EXPECT_EQ(hitsOf(recordOf(*on, lang), Action::ToggleWifi).size(), 1u);
    const dink::ui::Record busy = recordOf(*connecting, lang);
    EXPECT_TRUE(hitsOf(busy, Action::ToggleWifi).empty());
    // The button is still there, named, and the others are still live.
    EXPECT_NE(labelOf(busy, StringId::WiFi), nullptr);
    EXPECT_EQ(hitsOf(busy, Action::ToggleNight).size(), 1u);
  }
}
