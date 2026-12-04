#include "Button.h"

#include "dink/ui/Layout.h"
#include "dink/ui/Looks.h"

namespace dink::ui {

void buttonFace(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ButtonProps& props, fui::State state) {
  if (!props.enabled) {
    disabledBox(canvas, rect);
    label(canvas, rect, props.label, FontRole::Body, Align::Centre);
    return;
  }
  const bool on = props.variant == ButtonVariant::Primary || (props.variant == ButtonVariant::Toggle && props.checked);
  const BoxLook rest = on ? canvas.look().primaryButton : canvas.look().secondaryButton;
  const BoxLook look = fui::hasState(state, fui::StateActive) ? pressed(rest) : rest;

  // The toolkit paints the box; it is given no action, so it declares nothing.
  fui::ButtonProps box;
  box.styles = boxStyles(canvas, look, props.ground);
  fui::button(frame, rect, box);
  const Tone tone = toneOn(look, props.ground);
  label(canvas, rect, props.label, FontRole::BodyStrong, Align::Centre, tone);
  // A button with no box is told from plain text by the line under its label.
  if (look == BoxLook::Bare) {
    const int16_t width = textWidth(canvas, tr(props.label, canvas.lang()), FontRole::BodyStrong);
    const int16_t line = lineHeight(canvas, FontRole::BodyStrong);
    canvas.target().fill(fui::Rect{static_cast<int16_t>(rect.x + (rect.width - width) / 2),
                                   static_cast<int16_t>(rect.y + (rect.height + line) / 2), width, tokens::kHairline},
                         paint(tone));
  }
  if (fui::hasState(state, fui::StateFocused)) focusRing(canvas, rect, other(props.ground));
}

void button(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ButtonProps& props) {
  fui::State state = fui::StateNormal;
  if (props.enabled) {
    target(canvas, frame, rect, props.action, props.value, props.layer);
    state = frame.stateFor(static_cast<fui::ActionId>(props.action), props.value);
  }
  buttonFace(canvas, frame, rect, props, state);
}

}  // namespace dink::ui
