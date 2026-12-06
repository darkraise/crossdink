#include "HeaderBar.h"

#include "Button.h"
#include "dink/ui/DinkTokens.h"

namespace dink::ui {

void headerBar(Canvas& canvas, UiFrame& frame, fui::Rect rect, const HeaderBarProps& props) {
  // The toolkit's header paints the band and the rule under it; it is given
  // no title and no action.
  fui::HeaderProps band;
  band.styles = boxStyles(BoxLook::Outline);
  fui::setStyleRadius(band.styles, 0);
  band.borderEdges = fui::EdgeBottom;
  band.sidePadding = 0;
  fui::header(frame, rect, band);

  const int16_t y = static_cast<int16_t>(rect.y + (rect.height - tokens::kIconButton) / 2);
  int16_t left = rect.x;
  if (props.back) {
    IconButtonProps back;
    back.icon = IconId::Back;
    back.action = Action::Back;
    back.layer = props.layer;
    back.outlined = false;
    iconButton(canvas, frame, fui::Rect{left, y, tokens::kIconButton, tokens::kIconButton}, back);
    left = static_cast<int16_t>(left + tokens::kIconButton + tokens::kSpace2);
  }

  // A hit area is wider than its icon's box, so the boxes stand a touch
  // target and the gap apart.
  const uint8_t count = props.actionCount > 2 ? 2 : props.actionCount;
  const int16_t pitch = static_cast<int16_t>(tokens::kTouchTarget + tokens::kTargetGap);
  int16_t right = rect.right();
  for (uint8_t i = 0; i < count; ++i) {
    const HeaderAction& each = props.actions[i];
    const int16_t x = static_cast<int16_t>(rect.right() - tokens::kIconButton - (count - 1 - i) * pitch);
    if (i == 0) right = static_cast<int16_t>(x - tokens::kSpace2);
    IconButtonProps action;
    action.icon = each.icon;
    action.action = each.action;
    action.value = each.value;
    action.layer = props.layer;
    action.outlined = false;
    action.on = each.on;
    iconButton(canvas, frame, fui::Rect{x, y, tokens::kIconButton, tokens::kIconButton}, action);
  }

  const fui::Rect title{left, rect.y, static_cast<int16_t>(right - left), rect.height};
  if (props.titleId != StringId::Count) {
    label(canvas, title, props.titleId, FontRole::TitleStrong, Align::Start);
  } else if (props.title != nullptr) {
    labelText(canvas, title, props.title, FontRole::BodyStrong, Align::Start, 1);
  }
}

}  // namespace dink::ui
