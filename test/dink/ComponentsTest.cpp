#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/ui/Actions.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/CoverTile.h"
#include "dink/ui/components/HeroBookCard.h"
#include "dink/ui/components/StatusStrip.h"
#include "support/Boards.h"
#include "support/Scene.h"

namespace {

namespace fui = dink::fui;
namespace tokens = dink::tokens;
using dink::Action;
using dink::test::Scene;
using dink::ui::ButtonProps;
using dink::ui::ButtonVariant;
using dink::ui::StringId;

constexpr uint8_t kPaper = 0;
constexpr uint8_t kInk = 15;
constexpr fui::Rect kButtonRect{40, 200, 320, tokens::kButtonHeight};

ButtonProps continueButton(bool enabled) {
  ButtonProps props;
  props.label = StringId::ContinueReading;
  props.variant = ButtonVariant::Secondary;
  props.action = Action::ContinueReading;
  props.enabled = enabled;
  return props;
}

void releaseAtCentre(Scene& scene, fui::Rect rect) {
  scene.input.touchReleased = true;
  scene.input.touchX = static_cast<int16_t>(rect.x + rect.width / 2);
  scene.input.touchY = static_cast<int16_t>(rect.y + rect.height / 2);
}

bool inside(const fui::Rect& rect, int16_t x, int16_t y) { return rect.contains(x, y); }

// Pixels of the whole screen that are neither paper nor ink, outside `except`.
size_t grayOutside(const Scene& scene, const std::vector<fui::Rect>& except) {
  size_t count = 0;
  const fui::Rect screen = scene.canvas->screen();
  for (int16_t y = 0; y < screen.height; ++y) {
    for (int16_t x = 0; x < screen.width; ++x) {
      bool skipped = false;
      for (const fui::Rect& rect : except) skipped = skipped || inside(rect, x, y);
      const uint8_t level = scene.frames.level(x, y);
      if (!skipped && level != kPaper && level != kInk) ++count;
    }
  }
  return count;
}

std::vector<uint8_t> levelsOf(const Scene& scene, fui::Rect rect) {
  std::vector<uint8_t> levels;
  for (int16_t y = rect.y; y < rect.y + rect.height; ++y) {
    for (int16_t x = rect.x; x < rect.x + rect.width; ++x) levels.push_back(scene.frames.level(x, y));
  }
  return levels;
}

}  // namespace

TEST(Components, BoardListsTheStatesOfSpecTable) {
  const dink::boards::BoardDef* board = dink::test::findBoard("components");
  ASSERT_NE(board, nullptr);
  const std::vector<std::string> expected = {
      "status-strip-default",
      "status-strip-low-battery",
      "status-strip-charging",
      "tab-bar-default",
      "tab-bar-selected",
      "tab-bar-focus",
      "tab-bar-pressed",
      "hero-card-default",
      "hero-card-focus",
      "hero-card-pressed",
      "cover-tile-default",
      "cover-tile-placeholder",
      "cover-tile-focus",
      "cover-tile-pressed",
      "button-primary-default",
      "button-primary-focus",
      "button-primary-pressed",
      "button-primary-disabled",
      "button-secondary-default",
      "button-secondary-focus",
      "button-secondary-pressed",
      "button-secondary-disabled",
      "button-toggle-default",
      "button-toggle-focus",
      "button-toggle-pressed",
      "button-toggle-disabled",
      "button-toggle-checked",
      "empty-state-default",
      "empty-state-action-focus",
      "empty-state-action-pressed",
      "toast-default",
      "toast-action-focus",
      "toast-action-pressed",
  };
  for (const std::string& name : expected) {
    EXPECT_NE(dink::test::findState(*board, name.c_str()), nullptr) << name;
  }
}

TEST(Components, ButtonRaisesItsAction) {
  Scene enabled;
  releaseAtCentre(enabled, kButtonRect);
  dink::ui::button(*enabled.canvas, *enabled.frame, kButtonRect, continueButton(true));
  const fui::ActionEvent raised = enabled.frame->finish();
  EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::ContinueReading));
  ASSERT_EQ(enabled.record.targets.size(), 1u);
  EXPECT_EQ(enabled.record.targets[0].action, static_cast<uint16_t>(Action::ContinueReading));

  Scene disabled;
  releaseAtCentre(disabled, kButtonRect);
  dink::ui::button(*disabled.canvas, *disabled.frame, kButtonRect, continueButton(false));
  const fui::ActionEvent none = disabled.frame->finish();
  EXPECT_EQ(none.action, fui::NO_ACTION);
  EXPECT_TRUE(disabled.record.targets.empty());
}

TEST(Components, HeroCardDrawsNoToolkitGray) {
  std::string missing;
  ASSERT_TRUE(dink::boards::fixturesReady(&missing)) << missing;
  const dink::boards::Fixtures& fixtures = dink::boards::fixtures();

  Scene scene;
  const fui::Rect body{tokens::kScreenMargin, 100, 620, static_cast<int16_t>(tokens::kCoverHeroHeight)};
  dink::ui::HeroBookCardProps props;
  props.title = "The Left Hand of Darkness";
  props.author = "Ursula K. Le Guin";
  props.cover = fixtures.cover(0, dink::boards::CoverSize::Hero);
  props.progressPermille = 400;
  props.progressText = "40%";
  props.timeLeft = "12 min left in chapter";
  dink::ui::heroBookCard(*scene.canvas, *scene.frame, body, props);

  ASSERT_EQ(scene.record.imageRects.size(), 1u);
  const fui::Rect cover = scene.record.imageRects[0];
  EXPECT_EQ(cover.width, tokens::kCoverHeroWidth);
  EXPECT_EQ(cover.height, tokens::kCoverHeroHeight);
  EXPECT_EQ(grayOutside(scene, {cover}), 0u);
  // The card drew its text and its progress bar beside the cover.
  EXPECT_GT(
      scene.ink(fui::Rect{cover.right(), body.y, static_cast<int16_t>(body.right() - cover.right()), body.height}), 0u);

  bool title = false;
  bool progress = false;
  for (const dink::ui::RecordedLabel& label : scene.record.labels) {
    title = title || label.text == "The Left Hand of Darkness";
    progress = progress || label.text == "40%";
  }
  EXPECT_TRUE(title);
  EXPECT_TRUE(progress);
}

TEST(Components, CoverTilePlaceholderShowsTitle) {
  const dink::BookSummary& book = dink::boards::fixtures().books[dink::boards::kBookLongVietnamese];
  ASSERT_EQ(book.coverIndex, -1);

  Scene scene;
  const fui::Rect rect{tokens::kScreenMargin, 100, static_cast<int16_t>(tokens::kCoverTileWidth),
                       static_cast<int16_t>(tokens::kCoverTileHeight)};
  dink::ui::CoverTileProps props;
  props.title = book.title;
  dink::ui::coverTile(*scene.canvas, *scene.frame, rect, props);

  EXPECT_TRUE(scene.record.imageRects.empty());
  EXPECT_GT(scene.ink(rect), 0u);
  EXPECT_EQ(grayOutside(scene, {}), 0u);
  bool title = false;
  for (const dink::ui::RecordedLabel& label : scene.record.labels) {
    if (label.text != book.title) continue;
    title = true;
    EXPECT_TRUE(label.ellipsised);
    EXPECT_EQ(label.lines, tokens::kPlaceholderLines);
  }
  EXPECT_TRUE(title);
}

TEST(Components, DisabledIsNotGray) {
  for (const ButtonVariant variant : {ButtonVariant::Primary, ButtonVariant::Secondary, ButtonVariant::Toggle}) {
    ButtonProps props = continueButton(true);
    props.variant = variant;
    Scene plain;
    dink::ui::button(*plain.canvas, *plain.frame, kButtonRect, props);

    props.enabled = false;
    Scene disabled;
    dink::ui::button(*disabled.canvas, *disabled.frame, kButtonRect, props);

    EXPECT_EQ(grayOutside(disabled, {}), 0u);
    EXPECT_GT(disabled.ink(kButtonRect), 0u);
    EXPECT_NE(levelsOf(disabled, kButtonRect), levelsOf(plain, kButtonRect));
  }
}

TEST(Components, StatusStripVariantsDropTheBattery) {
  const fui::Rect rect{tokens::kScreenMargin, 100, 620, tokens::kStatusStripHeight};
  const fui::Rect batteryEnd{static_cast<int16_t>(rect.right() - tokens::kBatteryWidth), rect.y, tokens::kBatteryWidth,
                             rect.height};
  dink::ui::StatusStripProps props;
  props.leading = "Ch. 7";
  props.batteryPercent = 50;

  Scene screen;
  dink::ui::statusStrip(*screen.canvas, *screen.frame, rect, props);
  EXPECT_GT(screen.ink(batteryEnd), 0u);
  EXPECT_EQ(grayOutside(screen, {}), 0u);

  props.variant = dink::ui::StatusStripVariant::ReadingFooter;
  props.trailing = "62%";
  Scene footer;
  dink::ui::statusStrip(*footer.canvas, *footer.frame, rect, props);
  ASSERT_EQ(footer.record.labels.size(), 2u);
  // With no battery the trailing text ends at the edge of the strip.
  EXPECT_EQ(footer.record.labels[0].text, "62%");
  EXPECT_EQ(footer.record.labels[0].rect.right(), rect.right());
  EXPECT_EQ(footer.record.labels[1].text, "Ch. 7");
  EXPECT_EQ(footer.ink(fui::Rect{rect.x, rect.y, rect.width, tokens::kHairline}), 0u);

  props.variant = dink::ui::StatusStripVariant::Indexing;
  props.trailing = nullptr;
  Scene indexing;
  dink::ui::statusStrip(*indexing.canvas, *indexing.frame, rect, props);
  // The indexing line is ruled off from the list above it.
  EXPECT_EQ(indexing.ink(fui::Rect{rect.x, rect.y, rect.width, tokens::kHairline}), static_cast<size_t>(rect.width));
  EXPECT_TRUE(indexing.record.targets.empty());
}
