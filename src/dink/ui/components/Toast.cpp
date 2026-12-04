#include "Toast.h"

#include "Button.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

void toast(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ToastProps& props) {
  // A toast stands on whatever the screen shows, covers included.
  canvas.cover(rect);
  // The toolkit's toast is its popup placed on the screen and sized to a
  // message it draws itself; the popup alone paints the panel here.
  fui::PopupProps panel;
  panel.message = "";
  panel.styles = boxStyles(BoxLook::Outline);
  fui::popup(frame, rect, panel);

  fui::Rect content = inset(rect, tokens::kSpace2);
  if (props.action != Action::None) {
    // As wide as its label asks, and never narrower than a touch target.
    const int16_t labelWidth = textWidth(canvas, tr(props.actionLabel, canvas.lang()), FontRole::BodyStrong);
    const int16_t asked = static_cast<int16_t>(labelWidth + 2 * tokens::kSpace2);
    const int16_t width = asked > tokens::kTouchTarget ? asked : tokens::kTouchTarget;
    ButtonProps action;
    action.label = props.actionLabel;
    action.variant = ButtonVariant::Secondary;
    action.action = props.action;
    action.value = props.value;
    action.layer = props.layer;
    button(canvas, frame,
           fui::Rect{static_cast<int16_t>(content.right() - width),
                     static_cast<int16_t>(rect.y + (rect.height - tokens::kButtonHeight) / 2), width,
                     tokens::kButtonHeight},
           action);
    content.width = static_cast<int16_t>(content.width - width - tokens::kSpace2);
  }
  if (props.text != nullptr) {
    labelText(canvas, content, props.text, FontRole::Body, Align::Start, tokens::kMessageLines);
  } else {
    label(canvas, content, props.message, FontRole::Body, Align::Start);
  }
}

}  // namespace dink::ui
