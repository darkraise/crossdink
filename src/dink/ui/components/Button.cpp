#include "Button.h"

namespace dink::ui {

void buttonFace(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ButtonProps& props, fui::State state) {
  if (!props.enabled) {
    disabledBox(canvas, rect);
    label(canvas, rect, props.label, FontRole::Body, Align::Centre);
    return;
  }
  // A press shows the button in the other look.
  const bool on = props.variant == ButtonVariant::Primary || (props.variant == ButtonVariant::Toggle && props.checked);
  const BoxLook look = on != fui::hasState(state, fui::StateActive) ? BoxLook::Filled : BoxLook::Outline;

  // The toolkit paints the box; it is given no action, so it declares nothing.
  fui::ButtonProps box;
  box.styles = boxStyles(look);
  fui::button(frame, rect, box);
  label(canvas, rect, props.label, FontRole::BodyStrong, Align::Centre, toneOn(look));
  if (fui::hasState(state, fui::StateFocused)) focusRing(canvas, rect);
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
