#include "EmptyState.h"

#include "Button.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

void emptyState(Canvas& canvas, UiFrame& frame, fui::Rect rect, const EmptyStateProps& props) {
  // The toolkit paints the panel; it is given no text and no action.
  fui::MessagePanelProps panel;
  panel.panelStyles = boxStyles(canvas, BoxLook::Outline);
  fui::messagePanel(frame, rect, panel);

  const bool hasAction = props.action != Action::None;
  const int16_t titleLine = lineHeight(canvas, FontRole::Title);
  const int16_t block = static_cast<int16_t>(titleLine + (hasAction ? tokens::kSpace3 + tokens::kButtonHeight : 0));
  const int16_t y = static_cast<int16_t>(rect.y + (rect.height - block) / 2);
  label(canvas, fui::Rect{rect.x, y, rect.width, titleLine}, props.title, FontRole::Title, Align::Centre);
  if (!hasAction) return;

  const int16_t width = rect.width / 2;
  ButtonProps action;
  action.label = props.actionLabel;
  action.variant = ButtonVariant::Primary;
  action.action = props.action;
  action.value = props.value;
  action.layer = props.layer;
  button(canvas, frame,
         fui::Rect{static_cast<int16_t>(rect.x + (rect.width - width) / 2),
                   static_cast<int16_t>(y + titleLine + tokens::kSpace3), width, tokens::kButtonHeight},
         action);
}

}  // namespace dink::ui
