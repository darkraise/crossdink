#include "SettingRow.h"

#include "Button.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

namespace {

// Draws the two buttons and the value at the right end of `content` and
// returns the width they took.
int16_t stepper(Canvas& canvas, UiFrame& frame, fui::Rect content, const SettingRowProps& props) {
  const int16_t y = static_cast<int16_t>(content.y + (content.height - tokens::kIconButton) / 2);
  const int16_t width = static_cast<int16_t>(2 * tokens::kIconButton + tokens::kStepperValueWidth);
  const int16_t x = static_cast<int16_t>(content.right() - width);

  IconButtonProps down;
  down.icon = IconId::Minus;
  down.action = props.stepDown;
  down.value = props.value;
  down.layer = props.layer;
  down.enabled = props.enabled && !props.atMin;
  iconButton(canvas, frame, fui::Rect{x, y, tokens::kIconButton, tokens::kIconButton}, down);

  if (props.valueText != nullptr) {
    labelText(
        canvas,
        fui::Rect{static_cast<int16_t>(x + tokens::kIconButton), content.y, tokens::kStepperValueWidth, content.height},
        props.valueText, FontRole::BodyStrong, Align::Centre, 1);
  }

  IconButtonProps up;
  up.icon = IconId::Plus;
  up.action = props.stepUp;
  up.value = props.value;
  up.layer = props.layer;
  up.enabled = props.enabled && !props.atMax;
  iconButton(canvas, frame,
             fui::Rect{static_cast<int16_t>(content.right() - tokens::kIconButton), y, tokens::kIconButton,
                       tokens::kIconButton},
             up);
  return width;
}

// The toolkit's switch at the right end of `content`, in the row's two
// colours; it is given no action. Not enabled, its track is a thin outline
// that is never filled, and the knob alone says whether it is on.
void toggle(UiFrame& frame, fui::Rect content, bool checked, bool enabled, Tone tone, Tone ground) {
  fui::ToggleProps props;
  props.checked = checked;
  props.width = tokens::kToggleWidth;
  props.height = tokens::kToggleHeight;
  props.radius = static_cast<uint8_t>(tokens::kToggleHeight / 2);
  props.knobRadius = props.radius;
  props.knobInset = tokens::kToggleKnobInset;
  props.borderWidth = static_cast<uint8_t>(enabled ? tokens::kStroke : tokens::kHairline);
  props.track = paint(ground);
  props.checkedTrack = paint(enabled ? tone : ground);
  props.border = paint(tone);
  props.knob = paint(tone);
  props.checkedKnob = paint(enabled ? ground : tone);
  fui::toggle(frame,
              fui::Rect{static_cast<int16_t>(content.right() - tokens::kToggleWidth),
                        static_cast<int16_t>(content.y + (content.height - tokens::kToggleHeight) / 2),
                        tokens::kToggleWidth, tokens::kToggleHeight},
              props);
}

// Draws the chevron and the value at the right end of `content` and returns
// the width they took.
int16_t valueAndChevron(Canvas& canvas, fui::Rect content, const SettingRowProps& props, Tone tone) {
  const char* valueText = props.valueText;
  // A row that is not enabled leads nowhere; the value keeps its place.
  if (props.enabled) {
    icon(canvas,
         fui::Rect{static_cast<int16_t>(content.right() - tokens::kIconSize), content.y, tokens::kIconSize,
                   content.height},
         IconId::ChevronRight, tone);
  }
  int16_t taken = tokens::kIconSize;
  if (valueText == nullptr) return taken;
  // The value has at most half the row, and no more than the label leaves:
  // the label is never the one cut.
  const int16_t asked = textWidth(canvas, valueText, FontRole::Body);
  const int16_t half = static_cast<int16_t>((content.width - taken) / 2);
  const int16_t named =
      props.label == StringId::Count ? 0 : textWidth(canvas, tr(props.label, canvas.lang()), FontRole::Body);
  const int16_t left = static_cast<int16_t>(content.width - taken - tokens::kSpace1 - tokens::kSpace2 - named);
  const int16_t most = half < left ? half : left;
  const int16_t width = asked < most ? asked : most;
  if (width <= 0) return taken;
  labelText(canvas,
            fui::Rect{static_cast<int16_t>(content.right() - taken - tokens::kSpace1 - width), content.y, width,
                      content.height},
            valueText, FontRole::Body, Align::End, 1, tone);
  return static_cast<int16_t>(taken + tokens::kSpace1 + width);
}

}  // namespace

void settingRow(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SettingRowProps& props) {
  // Rows are drawn touching; their hit areas keep the gap between them.
  const int16_t gap = tokens::kTargetGap / 2;
  const fui::Rect box{rect.x, static_cast<int16_t>(rect.y + gap), rect.width,
                      static_cast<int16_t>(rect.height - 2 * gap)};
  // A stepper is used through its buttons; the row itself is no target.
  fui::State state = fui::StateNormal;
  if (props.kind != SettingKind::Stepper && props.enabled) {
    targetWithHit(canvas, frame, rect, box, props.action, props.value, props.layer);
    state = frame.stateFor(static_cast<fui::ActionId>(props.action), props.value);
  }
  const BoxLook look = fui::hasState(state, fui::StateActive) ? BoxLook::Filled : BoxLook::Bare;
  const Tone tone = toneOn(look);
  const Tone ground = tone == Tone::Ink ? Tone::Paper : Tone::Ink;

  // The toolkit's row paints the box; it is given no text and no action.
  fui::SettingRowProps row;
  row.label = "";
  row.styles = boxStyles(look);
  fui::settingRow(frame, box, row);

  fui::Rect content{static_cast<int16_t>(box.x + tokens::kSpace2), box.y,
                    static_cast<int16_t>(box.width - 2 * tokens::kSpace2), box.height};
  int16_t taken = 0;
  switch (props.kind) {
    case SettingKind::Stepper:
      taken = stepper(canvas, frame, content, props);
      break;
    case SettingKind::Toggle:
      toggle(frame, content, props.checked, props.enabled, tone, ground);
      taken = tokens::kToggleWidth;
      break;
    case SettingKind::Value:
      taken = valueAndChevron(canvas, content, props, tone);
      break;
  }
  content.width = static_cast<int16_t>(content.width - taken - tokens::kSpace2);
  if (props.label != StringId::Count) label(canvas, content, props.label, FontRole::Body, Align::Start, tone);

  rule(canvas,
       fui::Rect{rect.x, static_cast<int16_t>(rect.bottom() - tokens::kHairline), rect.width, tokens::kHairline});
  if (fui::hasState(state, fui::StateFocused)) focusRing(canvas, box);
}

}  // namespace dink::ui
