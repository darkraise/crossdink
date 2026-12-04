#include <cstdint>

#include "Catalogue.h"
#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/CoverTile.h"
#include "dink/ui/components/EmptyState.h"
#include "dink/ui/components/HeroBookCard.h"
#include "dink/ui/components/StatusStrip.h"
#include "dink/ui/components/TabBar.h"
#include "dink/ui/components/Toast.h"

// Every component alone on a page, once per control state. A state is reached
// through its input script, the way the device reaches it.

namespace dink::boards {

namespace {

constexpr int16_t kScreenWidth = 684;
constexpr int16_t kHeadingHeight = 40;
constexpr int16_t kLeft = tokens::kScreenMargin;
constexpr int16_t kTop = tokens::kScreenMargin + kHeadingHeight + tokens::kSpace4;
constexpr int16_t kBodyWidth = kScreenWidth - 2 * tokens::kScreenMargin;

constexpr int16_t kCaptionRow = 48;
constexpr int16_t kButtonWidth = 320;

constexpr fui::Rect kStripRect{kLeft, kTop, kBodyWidth, tokens::kStatusStripHeight};
constexpr fui::Rect kTabBarRect{0, kTop, kScreenWidth, tokens::kTabBarHeight};
constexpr fui::Rect kHeroRect{kLeft, kTop, kBodyWidth, tokens::kCoverHeroHeight};
constexpr fui::Rect kTileRect{kLeft, kTop, tokens::kCoverTileWidth, tokens::kCoverTileHeight + kCaptionRow};
constexpr fui::Rect kButtonRect{kLeft, kTop, kButtonWidth, tokens::kButtonHeight};
constexpr fui::Rect kEmptyRect{kLeft, kTop, kBodyWidth, tokens::kEmptyStateHeight};
constexpr fui::Rect kToastRect{kLeft, kTop, kBodyWidth, tokens::kToastHeight};

constexpr int16_t centreX(fui::Rect rect) { return static_cast<int16_t>(rect.x + rect.width / 2); }
constexpr int16_t centreY(fui::Rect rect) { return static_cast<int16_t>(rect.y + rect.height / 2); }

void page(ui::Canvas& canvas, const char* name) {
  ui::labelText(canvas, fui::Rect{kLeft, tokens::kScreenMargin, kBodyWidth, kHeadingHeight}, name,
                ui::FontRole::Caption, ui::Align::Start, 1);
}

const char* inLanguage(const ui::Canvas& canvas, const char* english, const char* vietnamese) {
  return canvas.lang() == ui::Lang::Vi ? vietnamese : english;
}

// --- Status strip

template <uint8_t Percent, bool Low, bool Charging>
void drawStrip(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Status strip");
  ui::StatusStripProps props;
  props.leading = "21:04";
  props.trailing = Low ? "9%" : Charging ? "64%" : "82%";
  props.batteryPercent = Percent;
  props.batteryLow = Low;
  props.charging = Charging;
  ui::statusStrip(canvas, frame, kStripRect, props);
}

// --- Tab bar

template <uint8_t Current>
void drawTabBar(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Tab bar");
  ui::TabBarProps props;
  props.current = Current;
  ui::tabBar(canvas, frame, kTabBarRect, props);
}

// --- Hero book card

void drawHero(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  page(canvas, "Hero book card");
  if (fixtures.books.size() <= kBookVietnamese) return;
  const BookSummary& book = fixtures.books[kBookVietnamese];
  ui::HeroBookCardProps props;
  props.title = book.title;
  props.author = book.author;
  props.cover = fixtures.cover(book.coverIndex, CoverSize::Hero);
  props.progressPermille = 480;
  props.progressText = "48%";
  props.timeLeft = inLanguage(canvas, "12 min left in chapter", "C\xC3\xB2n 12 ph\xC3\xBAt trong ch\xC6\xB0\xC6\xA1ng");
  ui::heroBookCard(canvas, frame, kHeroRect, props);
}

// --- Cover tile

template <uint16_t Book, bool WithCover>
void drawTile(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  page(canvas, "Cover tile");
  if (fixtures.books.size() <= Book) return;
  ui::CoverTileProps props;
  props.title = fixtures.books[Book].title;
  if (WithCover) props.cover = fixtures.cover(1, CoverSize::Tile);
  props.caption = "62%";
  props.isNew = !WithCover;
  ui::coverTile(canvas, frame, kTileRect, props);
}

// --- Button

template <ui::ButtonVariant Variant, bool Enabled, bool Checked>
void drawButton(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, Variant == ui::ButtonVariant::Primary     ? "Button, primary"
               : Variant == ui::ButtonVariant::Secondary ? "Button, secondary"
                                                         : "Button, toggle");
  ui::ButtonProps props;
  props.label = Variant == ui::ButtonVariant::Primary     ? ui::StringId::ContinueReading
                : Variant == ui::ButtonVariant::Secondary ? ui::StringId::OpenLibrary
                                                          : ui::StringId::Search;
  props.variant = Variant;
  props.action = Action::ContinueReading;
  props.enabled = Enabled;
  props.checked = Checked;
  ui::button(canvas, frame, kButtonRect, props);
}

// --- Empty state

void drawEmptyState(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Empty-state block");
  ui::EmptyStateProps props;
  props.title = ui::StringId::NoBooksYet;
  props.action = Action::AddBooks;
  props.actionLabel = ui::StringId::AddBooks;
  ui::emptyState(canvas, frame, kEmptyRect, props);
}

// --- Toast

void drawToast(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Toast");
  ui::ToastProps props;
  props.message = ui::StringId::MarkedFinished;
  props.action = Action::Undo;
  props.actionLabel = ui::StringId::Undo;
  ui::toast(canvas, frame, kToastRect, props);
}

// --- Input scripts

constexpr InputStep kFocusFirst[] = {{InputStep::Key, 0, 0, kKeyFocusNext}};
constexpr InputStep kFocusSecond[] = {{InputStep::Key, 0, 0, kKeyFocusNext}, {InputStep::Key, 0, 0, kKeyFocusNext}};

constexpr int16_t kTabWidth = kScreenWidth / tokens::kTabCount;
constexpr InputStep kPressSecondTab[] = {{InputStep::TouchDown, kTabWidth + kTabWidth / 2, centreY(kTabBarRect), 0}};
constexpr InputStep kPressHero[] = {{InputStep::TouchDown, centreX(kHeroRect), centreY(kHeroRect), 0}};
constexpr InputStep kPressTile[] = {{InputStep::TouchDown, centreX(kTileRect), centreY(kTileRect), 0}};
constexpr InputStep kPressButton[] = {{InputStep::TouchDown, centreX(kButtonRect), centreY(kButtonRect), 0}};
// The action sits under the title, a little below the middle of the block.
constexpr int16_t kEmptyActionOffset = 40;
constexpr InputStep kPressEmptyAction[] = {
    {InputStep::TouchDown, centreX(kEmptyRect), centreY(kEmptyRect) + kEmptyActionOffset, 0}};
constexpr InputStep kPressToastAction[] = {
    {InputStep::TouchDown, kLeft + kBodyWidth - tokens::kSpace2 - tokens::kTouchTarget / 2, centreY(kToastRect), 0}};

constexpr uint8_t kBatteryFull = 82;
constexpr uint8_t kBatteryLow = 9;
constexpr uint8_t kBatteryCharging = 64;

using Variant = ui::ButtonVariant;

#define DINK_STATE(name, matrix, script, draw) \
  {name, "UI-2", matrix, 0, false, script, static_cast<uint8_t>(sizeof(script) / sizeof(script[0])), draw}
#define DINK_PLAIN(name, matrix, draw) {name, "UI-2", matrix, 0, false, nullptr, 0, draw}

// A default state is shown in Vietnamese too; the control states differ from
// it by a ring or a fill and are shown in English only.
constexpr StateDef kStates[] = {
    DINK_PLAIN("status-strip-default", kPopulated, (drawStrip<kBatteryFull, false, false>)),
    DINK_PLAIN("status-strip-low-battery", 0, (drawStrip<kBatteryLow, true, false>)),
    DINK_PLAIN("status-strip-charging", 0, (drawStrip<kBatteryCharging, false, true>)),

    DINK_PLAIN("tab-bar-default", kPopulated, drawTabBar<0>),
    DINK_PLAIN("tab-bar-selected", 0, drawTabBar<1>),
    DINK_STATE("tab-bar-focus", 0, kFocusSecond, drawTabBar<0>),
    DINK_STATE("tab-bar-pressed", 0, kPressSecondTab, drawTabBar<0>),

    DINK_PLAIN("hero-card-default", kPopulated, drawHero),
    DINK_STATE("hero-card-focus", 0, kFocusFirst, drawHero),
    DINK_STATE("hero-card-pressed", 0, kPressHero, drawHero),

    DINK_PLAIN("cover-tile-default", kPopulated, (drawTile<kBookEnglish, true>)),
    DINK_PLAIN("cover-tile-placeholder", kWorstCase, (drawTile<kBookLongVietnamese, false>)),
    DINK_STATE("cover-tile-focus", 0, kFocusFirst, (drawTile<kBookEnglish, true>)),
    DINK_STATE("cover-tile-pressed", 0, kPressTile, (drawTile<kBookEnglish, true>)),

    DINK_PLAIN("button-primary-default", kPopulated, (drawButton<Variant::Primary, true, false>)),
    DINK_STATE("button-primary-focus", 0, kFocusFirst, (drawButton<Variant::Primary, true, false>)),
    DINK_STATE("button-primary-pressed", 0, kPressButton, (drawButton<Variant::Primary, true, false>)),
    DINK_PLAIN("button-primary-disabled", 0, (drawButton<Variant::Primary, false, false>)),
    DINK_PLAIN("button-secondary-default", kPopulated, (drawButton<Variant::Secondary, true, false>)),
    DINK_STATE("button-secondary-focus", 0, kFocusFirst, (drawButton<Variant::Secondary, true, false>)),
    DINK_STATE("button-secondary-pressed", 0, kPressButton, (drawButton<Variant::Secondary, true, false>)),
    DINK_PLAIN("button-secondary-disabled", 0, (drawButton<Variant::Secondary, false, false>)),
    DINK_PLAIN("button-toggle-default", kPopulated, (drawButton<Variant::Toggle, true, false>)),
    DINK_STATE("button-toggle-focus", 0, kFocusFirst, (drawButton<Variant::Toggle, true, false>)),
    DINK_STATE("button-toggle-pressed", 0, kPressButton, (drawButton<Variant::Toggle, true, false>)),
    DINK_PLAIN("button-toggle-disabled", 0, (drawButton<Variant::Toggle, false, false>)),
    DINK_PLAIN("button-toggle-checked", 0, (drawButton<Variant::Toggle, true, true>)),

    DINK_PLAIN("empty-state-default", kPopulated, drawEmptyState),
    DINK_STATE("empty-state-action-focus", 0, kFocusFirst, drawEmptyState),
    DINK_STATE("empty-state-action-pressed", 0, kPressEmptyAction, drawEmptyState),

    DINK_PLAIN("toast-default", kPopulated, drawToast),
    DINK_STATE("toast-action-focus", 0, kFocusFirst, drawToast),
    DINK_STATE("toast-action-pressed", 0, kPressToastAction, drawToast),
};

#undef DINK_STATE
#undef DINK_PLAIN

constexpr BoardDef kComponents{"components", "Components", kStates, sizeof(kStates) / sizeof(kStates[0]), nullptr, 0};

}  // namespace

const BoardDef& componentsBoard() { return kComponents; }

}  // namespace dink::boards
