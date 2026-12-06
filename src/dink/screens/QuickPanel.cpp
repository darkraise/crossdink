#include "dink/screens/QuickPanel.h"

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/Sheet.h"
#include "dink/ui/components/SliderRow.h"
#include "dink/ui/components/Toast.h"

namespace dink {

namespace {

using ui::Align;
using ui::FontRole;
using ui::StringId;

constexpr uint8_t kLayer = tokens::kOverlayLayer;
constexpr FontRole kButtonRole = FontRole::BodyStrong;

// The panel's rows, from the top.
enum class Row : uint8_t { Brightness, Warmth, Switches, Foot, Count };
constexpr uint8_t kRowCount = static_cast<uint8_t>(Row::Count);

fui::Rect slotAt(fui::Rect content, Row row) {
  return fui::Rect{content.x, static_cast<int16_t>(content.y + static_cast<uint8_t>(row) * tokens::kRowHeight),
                   content.width, tokens::kRowHeight};
}

// A touch target's height in the middle of a slot, so what stands in it keeps
// the gap to the rows over and under it.
fui::Rect bandIn(fui::Rect slot) {
  return fui::Rect{slot.x, static_cast<int16_t>(slot.y + tokens::kTargetGap / 2), slot.width, tokens::kTouchTarget};
}

fui::Rect buttonIn(fui::Rect slot, int16_t x, int16_t width) {
  return fui::Rect{x, static_cast<int16_t>(slot.y + (slot.height - tokens::kButtonHeight) / 2), width,
                   tokens::kButtonHeight};
}

struct Slider {
  StringId label;
  Action action;
  uint16_t permille;
  // Null for a slider that shows no value.
  const char* value;
  bool enabled;
};

void drawSlider(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect slot, const Slider& slider) {
  ui::SliderRowProps props;
  props.label = slider.label;
  props.valueText = slider.value;
  props.permille = slider.permille;
  props.action = slider.action;
  props.layer = kLayer;
  props.enabled = slider.enabled;
  ui::sliderRow(canvas, frame, bandIn(slot), props);
}

struct Switch {
  StringId label;
  Action action;
  ui::ButtonVariant variant;
  bool checked;
  bool enabled;
};

int16_t labelWidth(ui::Canvas& canvas, StringId label) {
  return ui::textWidth(canvas, ui::tr(label, canvas.lang()), kButtonRole);
}

// Each button is as wide as its label and an equal share of the room left,
// so the longest label fits in either language. A label too short for that
// to make a touch target is given one, and the others share what is left:
// a narrower button's hit area would reach into the gap to its neighbours.
void drawSwitches(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect slot, const QuickPanelState& state) {
  const Switch switches[] = {
      // While a connection is being made a tap could mean on, off or cancel:
      // the button cannot be used until Wi-Fi is on or the attempt has failed.
      {StringId::WiFi, Action::ToggleWifi, ui::ButtonVariant::Toggle, state.wifi == QuickWifi::On,
       state.wifi != QuickWifi::Connecting},
      {StringId::Night, Action::ToggleNight, ui::ButtonVariant::Toggle, state.night, true},
      {StringId::Refresh, Action::RefreshScreen, ui::ButtonVariant::Secondary, false, true},
      {StringId::Transfer, Action::OpenTransfer, ui::ButtonVariant::Secondary, false, true},
  };
  constexpr uint8_t count = sizeof(switches) / sizeof(switches[0]);

  int16_t labels[count];
  bool held[count] = {};
  for (uint8_t i = 0; i < count; ++i) labels[i] = labelWidth(canvas, switches[i].label);
  int16_t share = 0;
  for (uint8_t pass = 0; pass < count; ++pass) {
    int16_t room = static_cast<int16_t>(slot.width - (count - 1) * tokens::kTargetGap);
    uint8_t sharing = 0;
    for (uint8_t i = 0; i < count; ++i) {
      room = static_cast<int16_t>(room - (held[i] ? tokens::kTouchTarget : labels[i]));
      if (!held[i]) ++sharing;
    }
    share = sharing == 0 ? 0 : static_cast<int16_t>(room / sharing);
    bool settled = true;
    for (uint8_t i = 0; i < count; ++i) {
      if (held[i] || labels[i] + share >= tokens::kTouchTarget) continue;
      held[i] = true;
      settled = false;
    }
    if (settled) break;
  }

  int16_t x = slot.x;
  for (uint8_t i = 0; i < count; ++i) {
    const Switch& each = switches[i];
    // The last one takes the pixels the shares left over.
    const int16_t width = i + 1 == count ? static_cast<int16_t>(slot.right() - x)
                          : held[i]      ? tokens::kTouchTarget
                                         : static_cast<int16_t>(labels[i] + share);
    ui::ButtonProps props;
    props.label = each.label;
    props.variant = each.variant;
    props.checked = each.checked;
    props.action = each.action;
    props.layer = kLayer;
    props.enabled = each.enabled;
    ui::button(canvas, frame, buttonIn(slot, x, width), props);
    x = static_cast<int16_t>(x + width + tokens::kTargetGap);
  }
}

// Sleep at the start of the row and the clock at its end; what Wi-Fi is
// doing stands beside the clock while a connection is being made.
void drawFoot(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect slot, const QuickPanelState& state) {
  const int16_t asked = static_cast<int16_t>(labelWidth(canvas, StringId::Sleep) + 2 * tokens::kSpace3);
  const int16_t width = asked > tokens::kTouchTarget ? asked : tokens::kTouchTarget;
  ui::ButtonProps sleep;
  sleep.label = StringId::Sleep;
  sleep.action = Action::Sleep;
  sleep.layer = kLayer;
  ui::button(canvas, frame, buttonIn(slot, slot.x, width), sleep);

  int16_t right = slot.right();
  if (state.clock != nullptr) {
    const int16_t clockWidth = ui::textWidth(canvas, state.clock, FontRole::Body);
    ui::labelText(canvas, fui::Rect{static_cast<int16_t>(right - clockWidth), slot.y, clockWidth, slot.height},
                  state.clock, FontRole::Body, Align::End, 1);
    right = static_cast<int16_t>(right - clockWidth - tokens::kSpace2);
  }
  if (state.wifi == QuickWifi::Connecting) {
    const int16_t left = static_cast<int16_t>(slot.x + width + tokens::kSpace2);
    ui::label(canvas, fui::Rect{left, slot.y, static_cast<int16_t>(right - left), slot.height}, StringId::Connecting,
              FontRole::Caption, Align::End);
  }
}

void drawFailure(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const QuickPanelState& state) {
  char message[tokens::kMessageBytes];
  ui::formatQuoting(message, sizeof(message), StringId::CouldntConnect, canvas.lang(), state.failedNetwork,
                    tokens::kQuotedTitleChars);
  ui::ToastProps props;
  props.text = message;
  props.layer = kLayer;
  ui::toast(canvas, frame, rect, props);
}

}  // namespace

void drawQuickPanel(ui::Canvas& canvas, ui::UiFrame& frame, const QuickPanelState& state) {
  if (state.page != nullptr) {
    drawReadingPage(canvas, frame, *state.page);
  } else if (state.home != nullptr) {
    drawHome(canvas, frame, *state.home);
  }

  // The panel is as tall as its rows.
  const fui::Rect screen = canvas.screen();
  const ui::SheetProps sheet;
  const int16_t top = ui::sheetContent(canvas, fui::Rect{screen.x, 0, screen.width, 0}, sheet).y;
  const int16_t height = static_cast<int16_t>(top + kRowCount * tokens::kRowHeight + tokens::kScreenMargin);
  const fui::Rect rect{screen.x, static_cast<int16_t>(screen.bottom() - height), screen.width, height};
  ui::sheet(canvas, frame, rect, sheet);

  // Targets are declared in reading order, which is the order focus moves in.
  const fui::Rect content = ui::sheetContent(canvas, rect, sheet);
  const bool lit = state.brightnessPermille > 0;
  char brightness[tokens::kTextBytes];
  ui::formatProgress(brightness, sizeof(brightness), state.brightnessPermille);
  drawSlider(canvas, frame, slotAt(content, Row::Brightness),
             Slider{StringId::Brightness, Action::SetBrightness, state.brightnessPermille,
                    lit ? brightness : ui::tr(StringId::Off, canvas.lang()), true});
  char warmth[tokens::kTextBytes];
  ui::formatProgress(warmth, sizeof(warmth), state.warmthPermille);
  drawSlider(canvas, frame, slotAt(content, Row::Warmth),
             Slider{StringId::Warmth, Action::SetWarmth, state.warmthPermille, lit ? warmth : nullptr, lit});
  drawSwitches(canvas, frame, slotAt(content, Row::Switches), state);
  drawFoot(canvas, frame, slotAt(content, Row::Foot), state);

  if (state.failedNetwork != nullptr) {
    drawFailure(canvas, frame,
                fui::Rect{content.x, static_cast<int16_t>(rect.y - tokens::kSpace2 - tokens::kToastHeight),
                          content.width, tokens::kToastHeight},
                state);
  }
}

}  // namespace dink
