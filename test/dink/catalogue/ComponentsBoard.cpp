#include <cstdint>

#include "Catalogue.h"
#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/components/BookRow.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/ConfirmDialog.h"
#include "dink/ui/components/CoverTile.h"
#include "dink/ui/components/EmptyState.h"
#include "dink/ui/components/HeaderBar.h"
#include "dink/ui/components/HeroBookCard.h"
#include "dink/ui/components/InlineProgress.h"
#include "dink/ui/components/Pager.h"
#include "dink/ui/components/SearchKeyboard.h"
#include "dink/ui/components/SegmentedFilter.h"
#include "dink/ui/components/SettingRow.h"
#include "dink/ui/components/Sheet.h"
#include "dink/ui/components/SliderRow.h"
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

// --- Book row

constexpr fui::Rect kRowRect{kLeft, kTop, kBodyWidth, tokens::kRowHeight};

constexpr fui::Rect rowAt(int16_t place) {
  return fui::Rect{kLeft, static_cast<int16_t>(kTop + place * tokens::kRowHeight), kBodyWidth, tokens::kRowHeight};
}

void drawBookRow(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  page(canvas, "Book row");
  if (fixtures.books.size() <= kBookVietnamese) return;
  const BookSummary& read = fixtures.books[kBookVietnamese];
  ui::BookRowProps first;
  first.title = read.title;
  first.author = read.author;
  first.trailing = "62%";
  ui::bookRow(canvas, frame, rowAt(0), first);

  // A long title with no author, not opened yet.
  ui::BookRowProps second;
  second.title = fixtures.books[kBookLongVietnamese].title;
  second.isNew = true;
  second.value = 1;
  ui::bookRow(canvas, frame, rowAt(1), second);
}

// --- Segmented filter

constexpr fui::Rect kFilterRect{kLeft, kTop, kBodyWidth, tokens::kTouchTarget};
constexpr ui::StringId kFilterLabels[tokens::kFilterSegments] = {ui::StringId::Reading, ui::StringId::Unread,
                                                                 ui::StringId::Finished, ui::StringId::All};

template <uint8_t Selected>
void drawFilter(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Segmented filter");
  ui::SegmentedFilterProps props;
  props.labels = kFilterLabels;
  props.count = tokens::kFilterSegments;
  props.selected = Selected;
  ui::segmentedFilter(canvas, frame, kFilterRect, props);
}

// --- Pager

constexpr fui::Rect kPagerRect{kLeft, kTop, kBodyWidth, tokens::kTouchTarget};
constexpr uint16_t kPages = 42;

template <uint16_t Page>
void drawPager(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Pager");
  char label[tokens::kTextBytes];
  ui::formatText(label, sizeof(label), ui::StringId::PageOf, canvas.lang(), Page, kPages);
  ui::PagerProps props;
  props.page = Page;
  props.pageCount = kPages;
  props.label = label;
  ui::pager(canvas, frame, kPagerRect, props);
}

// --- Sheet

constexpr int16_t kSheetHeight = 400;
constexpr fui::Rect kSheetRect{0, kTop, kScreenWidth, kSheetHeight};

void drawSheet(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Sheet");
  ui::SheetProps props;
  props.title = ui::StringId::Sort;
  ui::sheet(canvas, frame, kSheetRect, props);
}

// --- Slider row, and the scrubber under it

constexpr fui::Rect kSliderRect{kLeft, kTop, kBodyWidth, tokens::kTouchTarget};
constexpr fui::Rect kScrubberRect{kLeft, kTop + tokens::kTouchTarget + tokens::kSpace5, kBodyWidth,
                                  tokens::kTouchTarget};
constexpr uint16_t kBrightness = 600;
constexpr uint16_t kReadSoFar = 400;
constexpr uint16_t kAimedAt = 710;

template <bool Enabled, bool Aiming>
void drawSlider(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Slider row");
  ui::SliderRowProps slider;
  slider.label = ui::StringId::Brightness;
  slider.valueText = "60%";
  slider.permille = kBrightness;
  slider.enabled = Enabled;
  ui::sliderRow(canvas, frame, kSliderRect, slider);

  ui::SliderRowProps scrubber;
  scrubber.scrubber = true;
  scrubber.permille = Aiming ? kAimedAt : kReadSoFar;
  scrubber.value = 1;
  scrubber.enabled = Enabled;
  // While the knob is held, the place it would land on.
  if (Aiming) scrubber.valueText = "Ch. 9 · 71%";
  ui::sliderRow(canvas, frame, kScrubberRect, scrubber);
}

// --- Setting row: a value, a toggle and a stepper

template <bool Checked, bool AtLimit>
void drawSettings(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Setting row");
  ui::SettingRowProps font;
  font.label = ui::StringId::Font;
  font.valueText = "Literata";
  ui::settingRow(canvas, frame, rowAt(0), font);

  ui::SettingRowProps hand;
  hand.label = ui::StringId::LeftHandedLayout;
  hand.kind = ui::SettingKind::Toggle;
  hand.checked = Checked;
  hand.value = 1;
  ui::settingRow(canvas, frame, rowAt(1), hand);

  ui::SettingRowProps size;
  size.label = ui::StringId::TextSize;
  size.kind = ui::SettingKind::Stepper;
  size.valueText = AtLimit ? "28 px" : "44 px";
  size.atMin = AtLimit;
  size.value = 2;
  ui::settingRow(canvas, frame, rowAt(2), size);
}

// Every kind of row when it cannot be used, with a toggle off and one on.
void drawSettingsDisabled(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Setting row");
  ui::SettingRowProps font;
  font.label = ui::StringId::Font;
  font.valueText = "Literata";
  font.enabled = false;
  ui::settingRow(canvas, frame, rowAt(0), font);

  ui::SettingRowProps hand;
  hand.label = ui::StringId::LeftHandedLayout;
  hand.kind = ui::SettingKind::Toggle;
  hand.value = 1;
  hand.enabled = false;
  ui::settingRow(canvas, frame, rowAt(1), hand);

  ui::SettingRowProps justified;
  justified.label = ui::StringId::Justified;
  justified.kind = ui::SettingKind::Toggle;
  justified.checked = true;
  justified.value = 2;
  justified.enabled = false;
  ui::settingRow(canvas, frame, rowAt(2), justified);

  ui::SettingRowProps size;
  size.label = ui::StringId::TextSize;
  size.kind = ui::SettingKind::Stepper;
  size.valueText = "44 px";
  size.value = 3;
  size.enabled = false;
  ui::settingRow(canvas, frame, rowAt(3), size);
}

// --- Inline progress

constexpr fui::Rect kProgressRect{kLeft, kTop, kBodyWidth, tokens::kTouchTarget};
constexpr uint16_t kOpened = 350;

void drawProgress(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Inline progress");
  ui::InlineProgressProps props;
  props.permille = kOpened;
  ui::inlineProgress(canvas, frame, kProgressRect, props);
}

// --- Header bar

constexpr fui::Rect kHeaderRect{kLeft, kTop, kBodyWidth, tokens::kHeaderHeight};

void drawHeader(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  page(canvas, "Header bar");
  if (fixtures.books.size() <= kBookLongVietnamese) return;
  ui::HeaderBarProps props;
  props.title = fixtures.books[kBookLongVietnamese].title;
  props.actions[0].icon = ui::IconId::Bookmark;
  props.actions[0].action = Action::ChangeSetting;
  props.actions[1].icon = ui::IconId::Search;
  props.actions[1].action = Action::ChangeSetting;
  props.actions[1].value = 1;
  props.actionCount = 2;
  ui::headerBar(canvas, frame, kHeaderRect, props);
}

// --- Confirm dialog

constexpr fui::Rect kDialogRect{kLeft, kTop, kBodyWidth, tokens::kDialogHeight};

void drawDialog(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  page(canvas, "Confirm dialog");
  if (fixtures.books.size() <= kBookVietnamese) return;
  char message[tokens::kMessageBytes];
  ui::formatQuoting(message, sizeof(message), ui::StringId::DeleteBookQuestion, canvas.lang(),
                    fixtures.books[kBookVietnamese].title, tokens::kQuotedTitleChars);
  ui::ConfirmDialogProps props;
  props.message = message;
  ui::confirmDialog(canvas, frame, kDialogRect, props);
}

// --- Search field and keyboard

constexpr fui::Rect kKeyboardRect{0, kTop, kScreenWidth, ui::searchKeyboardHeight()};

template <bool Typed>
void drawKeyboard(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  page(canvas, "Search field and keyboard");
  ui::SearchKeyboardProps props;
  if (Typed) props.text = "so do";
  ui::searchKeyboard(canvas, frame, kKeyboardRect, props);
}

// --- The four basics

struct Sample {
  const char* name;
  ui::FontRole role;
  ui::FontRole strong;
};

constexpr Sample kSamples[] = {
    {"Caption 26", ui::FontRole::Caption, ui::FontRole::CaptionStrong},
    {"Body 34", ui::FontRole::Body, ui::FontRole::BodyStrong},
    {"Title 44", ui::FontRole::Title, ui::FontRole::TitleStrong},
    {"Heading 56", ui::FontRole::Heading, ui::FontRole::HeadingStrong},
};

void drawBasics(ui::Canvas& canvas, ui::UiFrame&, const Fixtures& fixtures) {
  page(canvas, "Basics: label, rule, icon, image");
  int16_t y = kTop;
  // A label in each size, regular and strong.
  for (const Sample& sample : kSamples) {
    const int16_t line = ui::lineHeight(canvas, sample.role);
    ui::labelText(canvas, fui::Rect{kLeft, y, kBodyWidth / 2, line}, sample.name, sample.role, ui::Align::Start, 1);
    ui::labelText(canvas, fui::Rect{kLeft + kBodyWidth / 2, y, kBodyWidth / 2, line}, sample.name, sample.strong,
                  ui::Align::Start, 1);
    y = static_cast<int16_t>(y + line + tokens::kSpace1);
  }

  y = static_cast<int16_t>(y + tokens::kSpace2);
  ui::rule(canvas, fui::Rect{kLeft, y, kBodyWidth, tokens::kStroke});
  y = static_cast<int16_t>(y + tokens::kSpace4);

  const int16_t pitch = tokens::kIconSize + tokens::kSpace2;
  for (uint8_t id = 0; id < static_cast<uint8_t>(ui::IconId::Count); ++id) {
    ui::icon(canvas, fui::Rect{static_cast<int16_t>(kLeft + id * pitch), y, tokens::kIconSize, tokens::kIconSize},
             static_cast<ui::IconId>(id));
  }
  y = static_cast<int16_t>(y + tokens::kIconSize + tokens::kSpace4);

  ui::image(canvas, fui::Rect{kLeft, y, tokens::kCoverTileWidth, tokens::kCoverTileHeight},
            fixtures.cover(1, CoverSize::Tile));
}

// --- Input scripts

constexpr InputStep kPressRow[] = {{InputStep::TouchDown, centreX(kRowRect), centreY(kRowRect), 0}};
constexpr int16_t kSegmentWidth = kBodyWidth / tokens::kFilterSegments;
constexpr InputStep kPressSecondSegment[] = {
    {InputStep::TouchDown, kLeft + kSegmentWidth + kSegmentWidth / 2, centreY(kFilterRect), 0}};
// The control at the right end of a row is a touch target wide.
constexpr int16_t kRowEnd = kLeft + kBodyWidth - tokens::kTouchTarget / 2;
constexpr InputStep kPressNextPage[] = {{InputStep::TouchDown, kRowEnd, centreY(kPagerRect), 0}};
constexpr InputStep kPressCancel[] = {{InputStep::TouchDown, kRowEnd, centreY(kProgressRect), 0}};
constexpr InputStep kDragScrubber[] = {
    {InputStep::TouchDown, kLeft + kBodyWidth* kAimedAt / tokens::kPermilleMax, centreY(kScrubberRect), 0}};
constexpr InputStep kPressBack[] = {{InputStep::TouchDown, kLeft + tokens::kIconButton / 2, centreY(kHeaderRect), 0}};
constexpr InputStep kPressLastAction[] = {
    {InputStep::TouchDown, kLeft + kBodyWidth - tokens::kIconButton / 2, centreY(kHeaderRect), 0}};
// The answer that confirms is the second of two buttons along the bottom.
constexpr InputStep kPressConfirm[] = {{InputStep::TouchDown, kLeft + kBodyWidth * 3 / 4,
                                        kTop + tokens::kDialogHeight - tokens::kSpace3 - tokens::kButtonHeight / 2, 0}};
// The fifth key of the third row.
constexpr int16_t kKeyWidth = kScreenWidth / tokens::kKeyboardColumns;
constexpr InputStep kPressKey[] = {
    {InputStep::TouchDown, kScreenWidth / 2 - kKeyWidth / 2,
     kTop + tokens::kFieldHeight + tokens::kSpace2 + 2 * tokens::kKeyHeight + tokens::kKeyHeight / 2, 0}};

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

    DINK_PLAIN("book-row-default", kPopulated, drawBookRow),
    DINK_STATE("book-row-focus", 0, kFocusFirst, drawBookRow),
    DINK_STATE("book-row-pressed", 0, kPressRow, drawBookRow),

    DINK_PLAIN("segmented-filter-default", kPopulated, drawFilter<0>),
    DINK_PLAIN("segmented-filter-selected", 0, drawFilter<2>),
    DINK_STATE("segmented-filter-focus", 0, kFocusSecond, drawFilter<0>),
    DINK_STATE("segmented-filter-pressed", 0, kPressSecondSegment, drawFilter<0>),

    DINK_PLAIN("pager-default", kPopulated, drawPager<3>),
    DINK_STATE("pager-focus", 0, kFocusFirst, drawPager<3>),
    DINK_STATE("pager-pressed", 0, kPressNextPage, drawPager<3>),
    DINK_PLAIN("pager-disabled-first", 0, drawPager<1>),
    DINK_PLAIN("pager-disabled-last", 0, drawPager<kPages>),

    DINK_PLAIN("sheet-default", kPopulated, drawSheet),

    DINK_PLAIN("slider-row-default", kPopulated, (drawSlider<true, false>)),
    DINK_STATE("slider-row-focus", 0, kFocusFirst, (drawSlider<true, false>)),
    DINK_STATE("slider-row-pressed-mid-drag", 0, kDragScrubber, (drawSlider<true, true>)),
    DINK_PLAIN("slider-row-disabled", 0, (drawSlider<false, false>)),

    DINK_PLAIN("setting-row-default", kPopulated, (drawSettings<false, false>)),
    DINK_STATE("setting-row-focus", 0, kFocusFirst, (drawSettings<false, false>)),
    DINK_STATE("setting-row-pressed", 0, kPressRow, (drawSettings<false, false>)),
    DINK_PLAIN("setting-row-checked", 0, (drawSettings<true, false>)),
    DINK_PLAIN("setting-row-disabled-at-limit", 0, (drawSettings<false, true>)),
    DINK_PLAIN("setting-row-disabled", 0, drawSettingsDisabled),

    DINK_PLAIN("inline-progress-default", kPopulated, drawProgress),
    DINK_STATE("inline-progress-cancel-focus", 0, kFocusFirst, drawProgress),
    DINK_STATE("inline-progress-cancel-pressed", 0, kPressCancel, drawProgress),

    DINK_PLAIN("header-bar-default", kPopulated, drawHeader),
    DINK_STATE("header-bar-back-focus", 0, kFocusFirst, drawHeader),
    DINK_STATE("header-bar-back-pressed", 0, kPressBack, drawHeader),
    DINK_STATE("header-bar-action-focus", 0, kFocusSecond, drawHeader),
    DINK_STATE("header-bar-action-pressed", 0, kPressLastAction, drawHeader),

    DINK_PLAIN("confirm-dialog-default", kPopulated, drawDialog),
    DINK_STATE("confirm-dialog-focus", 0, kFocusFirst, drawDialog),
    DINK_STATE("confirm-dialog-pressed", 0, kPressConfirm, drawDialog),

    DINK_PLAIN("search-keyboard-default", kPopulated, drawKeyboard<false>),
    DINK_STATE("search-keyboard-key-focus", 0, kFocusFirst, drawKeyboard<false>),
    DINK_STATE("search-keyboard-key-pressed", 0, kPressKey, drawKeyboard<false>),
    DINK_PLAIN("search-keyboard-field-with-text", 0, drawKeyboard<true>),

    DINK_PLAIN("basics", 0, drawBasics),
};

#undef DINK_STATE
#undef DINK_PLAIN

constexpr BoardDef kComponents{"components", "Components", kStates, sizeof(kStates) / sizeof(kStates[0]), nullptr, 0};

}  // namespace

const BoardDef& componentsBoard() { return kComponents; }

}  // namespace dink::boards
