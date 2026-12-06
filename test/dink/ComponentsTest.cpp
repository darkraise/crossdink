#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/ui/Actions.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/components/BookRow.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/ConfirmDialog.h"
#include "dink/ui/components/CoverTile.h"
#include "dink/ui/components/HeroBookCard.h"
#include "dink/ui/components/Pager.h"
#include "dink/ui/components/SettingRow.h"
#include "dink/ui/components/SliderRow.h"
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
      "book-row-default",
      "book-row-focus",
      "book-row-pressed",
      "segmented-filter-default",
      "segmented-filter-selected",
      "segmented-filter-focus",
      "segmented-filter-pressed",
      "pager-default",
      "pager-focus",
      "pager-pressed",
      "pager-disabled-first",
      "pager-disabled-last",
      "sheet-default",
      "slider-row-default",
      "slider-row-focus",
      "slider-row-pressed-mid-drag",
      "slider-row-disabled",
      "setting-row-default",
      "setting-row-focus",
      "setting-row-pressed",
      "setting-row-checked",
      "setting-row-disabled-at-limit",
      "setting-row-disabled",
      "inline-progress-default",
      "inline-progress-cancel-focus",
      "inline-progress-cancel-pressed",
      "header-bar-default",
      "header-bar-back-focus",
      "header-bar-back-pressed",
      "header-bar-action-focus",
      "header-bar-action-pressed",
      "confirm-dialog-default",
      "confirm-dialog-focus",
      "confirm-dialog-pressed",
      "search-keyboard-default",
      "search-keyboard-key-focus",
      "search-keyboard-key-pressed",
      "search-keyboard-field-with-text",
      "basics",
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

TEST(Components, SetIsSeventeen) {
  const dink::boards::BoardDef* board = dink::test::findBoard("components");
  ASSERT_NE(board, nullptr);
  const std::vector<std::string> slugs = {
      "status-strip", "tab-bar", "hero-card",  "cover-tile",     "book-row",        "segmented-filter",
      "pager",        "sheet",   "slider-row", "setting-row",    "toast",           "inline-progress",
      "empty-state",  "button",  "header-bar", "confirm-dialog", "search-keyboard",
  };
  std::set<std::string> seen;
  bool basics = false;
  for (uint16_t s = 0; s < board->stateCount; ++s) {
    const std::string name = board->states[s].name;
    if (name == "basics") {
      basics = true;
      continue;
    }
    bool known = false;
    for (const std::string& slug : slugs) {
      if (name.compare(0, slug.size() + 1, slug + "-") != 0) continue;
      known = true;
      seen.insert(slug);
    }
    EXPECT_TRUE(known) << name;
  }
  EXPECT_EQ(seen.size(), 17u);
  EXPECT_TRUE(basics);
}

namespace {

std::vector<int16_t> codes(const std::string& keys) {
  std::vector<int16_t> out;
  for (const char key : keys) out.push_back(key);
  return out;
}

const dink::boards::StateDef* componentState(const char* name) {
  const dink::boards::BoardDef* board = dink::test::findBoard("components");
  return board == nullptr ? nullptr : dink::test::findState(*board, name);
}

}  // namespace

TEST(Components, KeyboardKeysMeetTheException) {
  const dink::boards::StateDef* state = componentState("search-keyboard-default");
  ASSERT_NE(state, nullptr);
  Scene scene;
  state->draw(*scene.canvas, *scene.frame, dink::boards::fixtures());

  std::vector<dink::ui::RecordedTarget> keys;
  for (const dink::ui::RecordedTarget& target : scene.record.targets) {
    if (target.key) keys.push_back(target);
  }
  constexpr size_t kColumns = 10;
  constexpr size_t kRows = 4;
  constexpr int16_t kScreenWidth = 684;
  ASSERT_EQ(keys.size(), kRows * kColumns);

  std::vector<std::vector<int16_t>> rows = {codes("1234567890"), codes("qwertyuiop"), codes("asdfghjkl"),
                                            codes("zxcvbnm")};
  rows[2].push_back(8);
  rows[3].push_back(32);
  rows[3].push_back('-');
  for (size_t row = 0; row < kRows; ++row) {
    for (size_t column = 0; column < kColumns; ++column) {
      const dink::ui::RecordedTarget& key = keys[row * kColumns + column];
      const bool end = column == 0 || column + 1 == kColumns;
      EXPECT_EQ(key.hit.height, 104) << row << "," << column;
      EXPECT_EQ(key.hit.width, end ? 70 : 68) << row << "," << column;
      EXPECT_EQ(key.hit.x, column == 0 ? 0 : keys[row * kColumns + column - 1].hit.right()) << row << "," << column;
      EXPECT_EQ(key.hit.y, row == 0 ? keys[0].hit.y : keys[(row - 1) * kColumns].hit.bottom()) << row << "," << column;
      if (column + 1 == kColumns) {
        EXPECT_EQ(key.hit.right(), kScreenWidth);
      }
      if (row + 1 == kRows && column + 1 == kColumns) {
        EXPECT_EQ(key.action, static_cast<uint16_t>(Action::SubmitSearch));
      } else {
        EXPECT_EQ(key.action, static_cast<uint16_t>(Action::Key)) << row << "," << column;
        EXPECT_EQ(key.value, rows[row][column]) << row << "," << column;
      }
    }
  }

  for (const dink::ui::RecordedLabel& label : scene.record.labels) {
    if (label.rect.y < keys[0].hit.y) continue;
    for (const unsigned char byte : label.text) EXPECT_LT(byte, 0x80) << label.text;
  }

  // A tap on a key raises it.
  const dink::ui::RecordedTarget& q = keys[kColumns];
  Scene tapped;
  releaseAtCentre(tapped, q.hit);
  state->draw(*tapped.canvas, *tapped.frame, dink::boards::fixtures());
  const fui::ActionEvent raised = tapped.frame->finish();
  EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::Key));
  EXPECT_EQ(raised.value, 'q');
}

TEST(Components, PagerDisablesAtTheEnds) {
  const fui::Rect rect{tokens::kScreenMargin, 200, 620, tokens::kTouchTarget};
  const fui::Rect previous{rect.x, rect.y, tokens::kTouchTarget, rect.height};
  const fui::Rect next{static_cast<int16_t>(rect.right() - tokens::kTouchTarget), rect.y, tokens::kTouchTarget,
                       rect.height};
  struct Case {
    uint16_t page;
    fui::Rect tapped;
    Action expected;
  };
  const Case cases[] = {
      {1, previous, Action::None},
      {1, next, Action::PageNext},
      {5, previous, Action::PagePrev},
      {5, next, Action::None},
  };
  for (const Case& each : cases) {
    dink::ui::PagerProps props;
    props.page = each.page;
    props.pageCount = 5;
    props.label = each.page == 1 ? "Page 1 of 5" : "Page 5 of 5";
    Scene scene;
    releaseAtCentre(scene, each.tapped);
    dink::ui::pager(*scene.canvas, *scene.frame, rect, props);
    const fui::ActionEvent raised = scene.frame->finish();
    EXPECT_EQ(raised.action, static_cast<fui::ActionId>(each.expected)) << each.page;
    ASSERT_EQ(scene.record.targets.size(), 1u) << each.page;
    EXPECT_EQ(scene.record.targets[0].action,
              static_cast<uint16_t>(each.page == 1 ? Action::PageNext : Action::PagePrev));
    EXPECT_TRUE(scene.record.pager);
  }
}

TEST(Components, ScrubberReportsDragPermille) {
  const fui::Rect rect{tokens::kScreenMargin, 300, 620, tokens::kTouchTarget};
  dink::ui::SliderRowProps props;
  props.scrubber = true;
  props.permille = 400;
  props.action = Action::Scrub;

  Scene scene;
  scene.input.touchHeld = true;
  scene.input.touchX = static_cast<int16_t>(rect.x + rect.width * 71 / 100);
  scene.input.touchY = static_cast<int16_t>(rect.y + rect.height / 2);
  dink::ui::sliderRow(*scene.canvas, *scene.frame, rect, props);
  const fui::ActionEvent raised = scene.frame->finish();
  EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::Scrub));
  EXPECT_NEAR(raised.dragPermille, 710, 5);
}

TEST(Components, ConfirmDialogTargetsSitOnTheTopLayer) {
  const fui::Rect rect{tokens::kScreenMargin, 400, 620, tokens::kDialogHeight};
  dink::ui::ConfirmDialogProps props;
  props.message = "Delete Every summer? The file is removed from the card.";
  props.confirm = Action::Confirm;
  props.cancel = Action::Cancel;

  Scene scene;
  dink::ui::confirmDialog(*scene.canvas, *scene.frame, rect, props);
  ASSERT_EQ(scene.record.targets.size(), 2u);
  for (const dink::ui::RecordedTarget& target : scene.record.targets) EXPECT_GT(target.layer, 0);
  EXPECT_NE(scene.record.targets[0].action, scene.record.targets[1].action);
}

TEST(Components, ListAndDialogDrawNoScrollTrack) {
  const dink::boards::Fixtures& fixtures = dink::boards::fixtures();
  constexpr int16_t kRows = 6;
  ASSERT_GT(fixtures.books.size(), static_cast<size_t>(kRows));

  Scene list;
  for (int16_t row = 0; row < kRows; ++row) {
    const dink::BookSummary& book = fixtures.books[row];
    dink::ui::BookRowProps props;
    props.title = book.title;
    props.author = book.author;
    props.trailing = "62%";
    props.value = row;
    const fui::Rect rect{tokens::kScreenMargin, static_cast<int16_t>(100 + row * tokens::kRowHeight), 620,
                         tokens::kRowHeight};
    dink::ui::bookRow(*list.canvas, *list.frame, rect, props);
  }
  EXPECT_EQ(list.record.targets.size(), static_cast<size_t>(kRows));
  EXPECT_EQ(grayOutside(list, {}), 0u);
  EXPECT_FALSE(list.record.scrollIndicator);

  Scene dialog;
  dink::ui::ConfirmDialogProps props;
  props.message = "Delete Every summer? The file is removed from the card.";
  props.confirm = Action::Confirm;
  props.cancel = Action::Cancel;
  dink::ui::confirmDialog(*dialog.canvas, *dialog.frame,
                          fui::Rect{tokens::kScreenMargin, 400, 620, tokens::kDialogHeight}, props);
  EXPECT_GT(dialog.ink(fui::Rect{tokens::kScreenMargin, 400, 620, tokens::kDialogHeight}), 0u);
  EXPECT_EQ(grayOutside(dialog, {}), 0u);
  EXPECT_FALSE(dialog.record.scrollIndicator);
}

TEST(Components, DisabledSettingRowDeclaresNoTarget) {
  const fui::Rect row{tokens::kScreenMargin, 200, 620, tokens::kRowHeight};
  for (const dink::ui::SettingKind kind :
       {dink::ui::SettingKind::Value, dink::ui::SettingKind::Toggle, dink::ui::SettingKind::Stepper}) {
    for (const bool checked : {false, true}) {
      dink::ui::SettingRowProps props;
      props.label = StringId::TextSize;
      props.kind = kind;
      props.valueText = "44 px";
      props.checked = checked;
      Scene live;
      dink::ui::settingRow(*live.canvas, *live.frame, row, props);

      props.enabled = false;
      Scene disabled;
      dink::ui::settingRow(*disabled.canvas, *disabled.frame, row, props);

      EXPECT_FALSE(live.record.targets.empty());
      EXPECT_TRUE(disabled.record.targets.empty());
      EXPECT_EQ(grayOutside(disabled, {}), 0u);
      EXPECT_GT(disabled.ink(row), 0u);
      EXPECT_NE(levelsOf(disabled, row), levelsOf(live, row));
    }
  }
}

TEST(Components, DisabledPagerKeepsItsLabel) {
  const fui::Rect rect{tokens::kScreenMargin, 200, 620, tokens::kTouchTarget};
  dink::ui::PagerProps props;
  props.page = 3;
  props.pageCount = 12;
  props.label = "Page 3 of 12";
  props.enabled = false;
  Scene scene;
  dink::ui::pager(*scene.canvas, *scene.frame, rect, props);
  EXPECT_TRUE(scene.record.targets.empty());
  ASSERT_EQ(scene.record.labels.size(), 1u);
  EXPECT_EQ(scene.record.labels[0].text, "Page 3 of 12");
}
