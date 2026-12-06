#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "WindowInput.h"
#include "catalogue/Catalogue.h"
#include "dink/ui/Actions.h"
#include "dink/ui/DinkTokens.h"
#include "support/Boards.h"
#include "support/Process.h"

namespace {

namespace fui = dink::fui;
using dink::Action;
using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::sim::Image;
using dink::sim::keySnapshot;
using dink::sim::MouseEvent;
using dink::sim::mouseSnapshot;
using dink::sim::RenderResult;
using dink::sim::Session;
using dink::sim::SimKey;
using dink::ui::Lang;
using dink::ui::Theme;

// The names of the fields an input sets, in the order the toolkit declares them.
std::string setFields(const fui::InputSnapshot& input) {
  std::string names;
  const auto add = [&names](bool set, const char* name) {
    if (!set) return;
    if (!names.empty()) names += ' ';
    names += name;
  };
  add(input.touchReleased, "touchReleased");
  add(input.touchPressed, "touchPressed");
  add(input.touchHeld, "touchHeld");
  add(input.longPress, "longPress");
  add(input.swipeLeft, "swipeLeft");
  add(input.swipeRight, "swipeRight");
  add(input.focusNext, "focusNext");
  add(input.focusPrev, "focusPrev");
  add(input.confirm, "confirm");
  add(input.back, "back");
  add(input.prev, "prev");
  add(input.next, "next");
  return names;
}

struct Difference {
  size_t inside = 0;
  size_t outside = 0;
};

Difference differenceAround(const Image& a, const Image& b, fui::Rect area) {
  Difference difference;
  for (uint16_t y = 0; y < a.height; ++y) {
    for (uint16_t x = 0; x < a.width; ++x) {
      const size_t at = static_cast<size_t>(y) * a.width + x;
      if (a.levels[at] == b.levels[at]) continue;
      const bool within = x >= area.x && x < area.x + area.width && y >= area.y && y < area.y + area.height;
      ++(within ? difference.inside : difference.outside);
    }
  }
  return difference;
}

const StateDef* homePopulated() {
  const BoardDef* home = dink::test::findBoard("home");
  return home == nullptr ? nullptr : dink::test::findState(*home, "populated");
}

}  // namespace

TEST(WindowInput, KeysMapToDeviceInput) {
  const struct {
    SimKey key;
    const char* name;
    std::string fields;
  } cases[] = {
      {SimKey::Up, "Up", "prev"},          {SimKey::PageUp, "PageUp", "prev"},
      {SimKey::Down, "Down", "next"},      {SimKey::PageDown, "PageDown", "next"},
      {SimKey::Left, "Left", "focusPrev"}, {SimKey::Right, "Right", "focusNext"},
      {SimKey::Enter, "Enter", "confirm"}, {SimKey::Space, "Space", "confirm"},
      {SimKey::Escape, "Escape", "back"},  {SimKey::Power, "Power", ""},
  };
  for (const auto& entry : cases) {
    EXPECT_EQ(setFields(keySnapshot(entry.key, false)), entry.fields) << entry.name;
    const std::string held = entry.fields.empty() ? "longPress" : "longPress " + entry.fields;
    EXPECT_EQ(setFields(keySnapshot(entry.key, true)), held) << entry.name << " held";
  }
}

TEST(WindowInput, MouseMapsToTouchInLogicalPixels) {
  const struct {
    MouseEvent kind;
    bool held500ms;
    const char* fields;
  } cases[] = {
      {MouseEvent::Release, false, "touchReleased"},
      {MouseEvent::Release, true, "touchReleased longPress"},
      {MouseEvent::Press, false, "touchPressed touchHeld"},
      {MouseEvent::Move, false, "touchHeld"},
  };
  for (const auto& entry : cases) {
    const fui::InputSnapshot input = mouseSnapshot(entry.kind, 100, 200, 2, entry.held500ms);
    EXPECT_EQ(setFields(input), entry.fields);
    EXPECT_EQ(input.touchX, 200) << entry.fields;
    EXPECT_EQ(input.touchY, 400) << entry.fields;
  }
  const fui::InputSnapshot unscaled = mouseSnapshot(MouseEvent::Release, 100, 200, 1, false);
  EXPECT_EQ(unscaled.touchX, 100);
  EXPECT_EQ(unscaled.touchY, 200);
}

TEST(WindowInput, PressOnAShelfTileShowsItsHighlight) {
  const StateDef* populated = homePopulated();
  ASSERT_NE(populated, nullptr);

  Session touched(*populated, Theme::Light, Lang::En, false);
  const RenderResult idle = touched.apply(fui::InputSnapshot{});
  ASSERT_GT(idle.image.levels.size(), 0u);
  const fui::Rect* tile = nullptr;
  for (const auto& target : idle.record.targets) {
    if (target.action != static_cast<uint16_t>(Action::OpenBook) || target.value != 0) continue;
    tile = &target.hit;
    break;
  }
  ASSERT_NE(tile, nullptr);

  // A window at half size: the point is given in window pixels.
  const int scale = 2;
  const RenderResult pressed = touched.apply(mouseSnapshot(MouseEvent::Press, (tile->x + tile->width / 2) / scale,
                                                           (tile->y + tile->height / 2) / scale, scale, false));
  ASSERT_EQ(pressed.image.levels.size(), idle.image.levels.size());
  EXPECT_GT(differenceAround(idle.image, pressed.image, *tile).inside, 0u);
  // A tile marks itself outside its cover, as far out as its focus ring.
  const int16_t reach = dink::tokens::kFocusRingGap + dink::tokens::kFocusRingWidth;
  const fui::Rect grown{static_cast<int16_t>(tile->x - reach), static_cast<int16_t>(tile->y - reach),
                        static_cast<int16_t>(tile->width + 2 * reach), static_cast<int16_t>(tile->height + 2 * reach)};
  EXPECT_EQ(differenceAround(idle.image, pressed.image, grown).outside, 0u);
  EXPECT_TRUE(pressed.actions.empty());

  const RenderResult released = touched.apply(mouseSnapshot(MouseEvent::Release, (tile->x + tile->width / 2) / scale,
                                                            (tile->y + tile->height / 2) / scale, scale, false));
  ASSERT_EQ(released.actions.size(), 1u);
  EXPECT_EQ(released.actions[0].action, Action::OpenBook);
  EXPECT_EQ(released.actions[0].value, 0);
  EXPECT_EQ(dink::sim::fnv1a64(released.image), dink::sim::fnv1a64(idle.image));

  Session keyed(*populated, Theme::Light, Lang::En, false);
  RenderResult shown;
  for (int key = 0; key < 3; ++key) shown = keyed.apply(keySnapshot(SimKey::Right, false));
  ASSERT_EQ(shown.targetStates.size(), shown.record.targets.size());
  size_t focused = 0;
  for (size_t i = 0; i < shown.record.targets.size(); ++i) {
    if (!fui::hasState(shown.targetStates[i], fui::StateFocused)) continue;
    ++focused;
    // Home's focus order: Continue reading, the Reading shelf's heading, then its first tile.
    EXPECT_EQ(shown.record.targets[i].action, static_cast<uint16_t>(Action::OpenBook));
    EXPECT_EQ(shown.record.targets[i].value, 0);
  }
  EXPECT_EQ(focused, 1u);
}

#if !defined(DINK_HAVE_SDL2)
TEST(WindowInput, WithoutSdlTheCommandExitsTwo) {
  const dink::test::Finished finished = dink::test::run(dink::test::quoted(DINK_SIM_PATH) + " window home");
  EXPECT_EQ(finished.exitCode, 2);
  EXPECT_EQ(finished.output, "dink-sim: built without SDL2; run tools/dink/setup\n");
}
#endif
