#include "ConfirmDialog.h"

#include "Button.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

void confirmDialog(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ConfirmDialogProps& props) {
  // A dialog stands on whatever the screen shows.
  canvas.cover(rect);
  // The toolkit's dialog paints the panel; it is given no text and no
  // option, so it draws no scroll track.
  fui::OptionDialogProps panel;
  panel.styles = boxStyles(BoxLook::Outline);
  fui::optionDialog(frame, rect, panel);

  const fui::Rect content = inset(rect, tokens::kSpace3);
  if (props.message != nullptr) {
    labelText(canvas,
              fui::Rect{content.x, content.y, content.width,
                        static_cast<int16_t>(content.height - tokens::kButtonHeight - tokens::kSpace3)},
              props.message, FontRole::Body, Align::Start, tokens::kDialogLines);
  }

  // The answer that changes nothing comes first.
  fui::Rect slots[2];
  splitRow(fui::Rect{content.x, static_cast<int16_t>(content.bottom() - tokens::kButtonHeight), content.width,
                     tokens::kButtonHeight},
           2, tokens::kSpace2, slots);
  ButtonProps cancel;
  cancel.label = props.cancelLabel;
  cancel.variant = ButtonVariant::Secondary;
  cancel.action = props.cancel;
  cancel.value = props.value;
  cancel.layer = props.layer;
  button(canvas, frame, slots[0], cancel);

  ButtonProps confirm;
  confirm.label = props.confirmLabel;
  confirm.variant = ButtonVariant::Primary;
  confirm.action = props.confirm;
  confirm.value = props.value;
  confirm.layer = props.layer;
  button(canvas, frame, slots[1], confirm);
}

}  // namespace dink::ui
