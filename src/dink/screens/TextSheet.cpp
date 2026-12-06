#include "dink/screens/TextSheet.h"

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/InlineProgress.h"
#include "dink/ui/components/Pager.h"
#include "dink/ui/components/SettingRow.h"
#include "dink/ui/components/Sheet.h"

namespace dink {

namespace {

using ui::StringId;

constexpr uint8_t kLayer = tokens::kOverlayLayer;

// The settings the sheet always shows, one to a row, from the top.
enum class Setting : uint8_t { Font, Size, LineSpacing, Margins, Justified, ThisBookOnly, Count };
constexpr uint8_t kSettingCount = static_cast<uint8_t>(Setting::Count);

bool paged(const TextSheetState& state) { return state.fontCount > 1; }

// A row's worth of the sheet, `index` rows down.
fui::Rect slotAt(fui::Rect content, uint8_t index) {
  return fui::Rect{content.x, static_cast<int16_t>(content.y + index * tokens::kRowHeight), content.width,
                   tokens::kRowHeight};
}

// A touch target's height in the middle of a slot, so what stands in it keeps
// the gap to the rows over and under it.
fui::Rect bandIn(fui::Rect slot) {
  return fui::Rect{slot.x, static_cast<int16_t>(slot.y + tokens::kTargetGap / 2), slot.width, tokens::kTouchTarget};
}

void drawFont(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect slot, const TextSheetState& state) {
  ui::SettingRowProps props;
  props.label = StringId::Font;
  props.valueText = state.fontName;
  props.action = Action::ChooseFont;
  props.layer = kLayer;
  props.enabled = !state.applying;
  ui::settingRow(canvas, frame, slot, props);
}

void drawFontPager(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect slot, const TextSheetState& state) {
  char label[tokens::kTextBytes];
  ui::formatText(label, sizeof(label), StringId::PageOf, canvas.lang(), state.font, state.fontCount);
  ui::PagerProps props;
  props.page = state.font;
  props.pageCount = state.fontCount;
  props.label = label;
  props.layer = kLayer;
  props.enabled = !state.applying;
  ui::pager(canvas, frame, bandIn(slot), props);
}

struct Stepper {
  StringId label;
  const char* value;
  bool atMin;
  bool atMax;
  Action down;
  Action up;
  bool enabled;
};

void drawStepper(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect slot, const Stepper& stepper) {
  ui::SettingRowProps props;
  props.label = stepper.label;
  props.kind = ui::SettingKind::Stepper;
  props.valueText = stepper.value;
  props.atMin = stepper.atMin;
  props.atMax = stepper.atMax;
  props.stepDown = stepper.down;
  props.stepUp = stepper.up;
  props.layer = kLayer;
  props.enabled = stepper.enabled;
  ui::settingRow(canvas, frame, slot, props);
}

void drawSwitch(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect slot, StringId label, bool on, Action action,
                bool enabled) {
  ui::SettingRowProps props;
  props.label = label;
  props.kind = ui::SettingKind::Toggle;
  props.checked = on;
  props.action = action;
  props.layer = kLayer;
  props.enabled = enabled;
  ui::settingRow(canvas, frame, slot, props);
}

void drawApplying(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect slot, const TextSheetState& state) {
  ui::InlineProgressProps props;
  props.label = StringId::Applying;
  props.permille = state.appliedPermille;
  props.layer = kLayer;
  ui::inlineProgress(canvas, frame, bandIn(slot), props);
}

}  // namespace

void drawTextSheet(ui::Canvas& canvas, ui::UiFrame& frame, const TextSheetState& state) {
  drawReadingPage(canvas, frame, state.page);

  // The sheet is as tall as its rows: the six settings, the font pager when
  // there is more than one font, and the progress while a change is applied.
  const uint8_t slots = static_cast<uint8_t>(kSettingCount + (paged(state) ? 1 : 0) + (state.applying ? 1 : 0));
  const fui::Rect screen = canvas.screen();
  ui::SheetProps sheet;
  sheet.title = StringId::Text;
  const int16_t top = ui::sheetContent(canvas, fui::Rect{screen.x, 0, screen.width, 0}, sheet).y;
  const int16_t height = static_cast<int16_t>(top + slots * tokens::kRowHeight + tokens::kScreenMargin);
  const fui::Rect rect{screen.x, static_cast<int16_t>(screen.bottom() - height), screen.width, height};
  ui::sheet(canvas, frame, rect, sheet);

  // While a change is applied the settings cannot be used: a second tap would
  // ask for the change again, and Cancel is the one thing left to do.
  const bool live = !state.applying;

  // Targets are declared in reading order, which is the order focus moves in.
  const fui::Rect content = ui::sheetContent(canvas, rect, sheet);
  const ui::Lang lang = canvas.lang();
  uint8_t slot = 0;
  drawFont(canvas, frame, slotAt(content, slot++), state);
  if (paged(state)) drawFontPager(canvas, frame, slotAt(content, slot++), state);

  char size[tokens::kTextBytes];
  ui::formatText(size, sizeof(size), StringId::Pixels, lang, state.page.textSizePx);
  drawStepper(canvas, frame, slotAt(content, slot++),
              Stepper{StringId::TextSize, size, state.page.textSizePx <= tokens::kReaderTextMin,
                      state.page.textSizePx >= tokens::kReaderTextMax, Action::TextSizeDown, Action::TextSizeUp, live});

  char spacing[tokens::kTextBytes];
  ui::formatPercent(spacing, sizeof(spacing), state.lineSpacingPercent);
  drawStepper(canvas, frame, slotAt(content, slot++),
              Stepper{StringId::LineSpacing, spacing, state.lineSpacingPercent <= tokens::kLineSpacingMin,
                      state.lineSpacingPercent >= tokens::kLineSpacingMax, Action::LineSpacingDown,
                      Action::LineSpacingUp, live});

  char margins[tokens::kTextBytes];
  ui::formatText(margins, sizeof(margins), StringId::Pixels, lang, static_cast<uint32_t>(state.page.marginPx));
  drawStepper(canvas, frame, slotAt(content, slot++),
              Stepper{StringId::Margins, margins, state.page.marginPx <= tokens::kReaderMarginMin,
                      state.page.marginPx >= tokens::kReaderMarginMax, Action::MarginDown, Action::MarginUp, live});

  drawSwitch(canvas, frame, slotAt(content, slot++), StringId::Justified, state.justified, Action::ToggleJustified,
             live);
  drawSwitch(canvas, frame, slotAt(content, slot++), StringId::OnlyThisBook, state.thisBookOnly,
             Action::ToggleThisBookOnly, live);
  if (state.applying) drawApplying(canvas, frame, slotAt(content, slot++), state);
}

}  // namespace dink
