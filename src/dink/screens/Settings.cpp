#include "dink/screens/Settings.h"

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/HeaderBar.h"
#include "dink/ui/components/Pager.h"
#include "dink/ui/components/Sheet.h"
#include "dink/ui/components/TabBar.h"

namespace dink {

namespace {

using ui::StringId;

// In the order of SettingsGroup.
constexpr StringId kGroupNames[tokens::kSettingsGroups] = {StringId::ReadingSettings, StringId::DisplayAndLight,
                                                           StringId::Controls,        StringId::Library,
                                                           StringId::Network,         StringId::Device};

// Settings is the last tab.
constexpr uint8_t kSettingsTab = tokens::kTabCount - 1;

// The full width of `body`, `height` tall, from `y`.
fui::Rect band(fui::Rect body, int16_t y, int16_t height) { return fui::Rect{body.x, y, body.width, height}; }

fui::Rect rowAt(fui::Rect body, int16_t top, uint8_t place) {
  return band(body, static_cast<int16_t>(top + place * tokens::kRowHeight), tokens::kRowHeight);
}

// A button as tall as a button, in the middle of a row as tall as a target.
fui::Rect buttonIn(fui::Rect row) {
  return fui::Rect{row.x, static_cast<int16_t>(row.y + (row.height - tokens::kButtonHeight) / 2), row.width,
                   tokens::kButtonHeight};
}

void drawHeader(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const SettingsState& state) {
  ui::HeaderBarProps props;
  // A group's page leads back to the list; the list is the top of the tab.
  props.back = state.inGroup;
  props.titleId = state.inGroup ? kGroupNames[static_cast<uint8_t>(state.group)] : StringId::Settings;
  ui::headerBar(canvas, frame, rect, props);
}

void drawGroups(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect body, int16_t top) {
  for (uint8_t i = 0; i < tokens::kSettingsGroups; ++i) {
    ui::SettingRowProps props;
    props.label = kGroupNames[i];
    props.action = Action::OpenSettingsGroup;
    props.value = i;
    ui::settingRow(canvas, frame, rowAt(body, top, i), props);
  }
}

void drawPager(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const SettingsState& state) {
  char label[tokens::kTextBytes];
  ui::formatText(label, sizeof(label), StringId::PageOf, canvas.lang(), state.page, state.pageCount);
  ui::PagerProps props;
  props.page = state.page;
  props.pageCount = state.pageCount;
  props.label = label;
  ui::pager(canvas, frame, rect, props);
}

void drawPage(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect body, int16_t top, int16_t bottom,
              const SettingsState& state) {
  const bool paged = state.pageCount > 1;
  const uint8_t most = paged ? tokens::kSettingsPagedRows : tokens::kSettingsRows;
  for (uint8_t i = 0; i < state.rowCount && i < most; ++i) {
    const SettingsRow& row = state.rows[i];
    ui::SettingRowProps props;
    props.label = row.label;
    props.kind = row.kind;
    props.valueText = row.value;
    props.value = i;
    props.checked = row.checked;
    props.atMin = row.atMin;
    props.atMax = row.atMax;
    ui::settingRow(canvas, frame, rowAt(body, top, i), props);
  }
  if (paged) {
    drawPager(
        canvas, frame,
        band(body, static_cast<int16_t>(bottom - tokens::kTargetGap - tokens::kTouchTarget), tokens::kTouchTarget),
        state);
  }
}

// Over the page, on a layer of its own: one button to an option, the one in
// force shown as set.
void drawChoices(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect screen, const SettingsState& state) {
  const uint8_t count = state.choiceCount < tokens::kSettingsChoices ? state.choiceCount : tokens::kSettingsChoices;
  ui::SheetProps props;
  props.title = state.choiceTitle;
  const int16_t top = ui::sheetContent(canvas, fui::Rect{screen.x, 0, screen.width, 0}, props).y;
  const int16_t height = static_cast<int16_t>(top + count * tokens::kRowHeight + tokens::kScreenMargin);
  const fui::Rect rect{screen.x, static_cast<int16_t>(screen.bottom() - height), screen.width, height};
  ui::sheet(canvas, frame, rect, props);

  const fui::Rect content = ui::sheetContent(canvas, rect, props);
  for (uint8_t i = 0; i < count; ++i) {
    ui::ButtonProps option;
    option.label = state.choices[i];
    option.variant = ui::ButtonVariant::Toggle;
    option.checked = i == state.chosen;
    option.action = Action::ChooseOption;
    option.value = i;
    option.layer = tokens::kOverlayLayer;
    ui::button(canvas, frame, buttonIn(rowAt(content, content.y, i)), option);
  }
}

}  // namespace

void drawSettings(ui::Canvas& canvas, ui::UiFrame& frame, const SettingsState& state) {
  const fui::Rect body = ui::screenBody(canvas);

  // Targets are declared in reading order, which is the order focus moves in.
  const fui::Rect header = band(body, body.y, tokens::kHeaderHeight);
  drawHeader(canvas, frame, header, state);
  const fui::Rect tabBar =
      band(body, static_cast<int16_t>(body.bottom() - tokens::kTabBarHeight), tokens::kTabBarHeight);

  // A row keeps half the gap to its neighbour inside itself.
  const int16_t top = static_cast<int16_t>(header.bottom() + tokens::kSpace1);
  if (state.inGroup) {
    drawPage(canvas, frame, body, top, tabBar.y, state);
  } else {
    drawGroups(canvas, frame, body, top);
  }

  ui::TabBarProps tabs;
  tabs.current = kSettingsTab;
  ui::tabBar(canvas, frame, tabBar, tabs);

  if (state.inGroup && state.choiceCount > 0) {
    drawChoices(canvas, frame, ui::inset(body, static_cast<int16_t>(-tokens::kScreenMargin)), state);
  }
}

}  // namespace dink
