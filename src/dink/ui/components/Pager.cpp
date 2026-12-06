#include "Pager.h"

#include "Button.h"
#include "dink/ui/DinkTokens.h"

namespace dink::ui {

void pager(Canvas& canvas, UiFrame& frame, fui::Rect rect, const PagerProps& props) {
  if (Record* record = canvas.record()) record->pager = true;

  const int16_t y = static_cast<int16_t>(rect.y + (rect.height - tokens::kIconButton) / 2);
  IconButtonProps previous;
  previous.icon = IconId::ChevronLeft;
  previous.action = Action::PagePrev;
  previous.layer = props.layer;
  previous.enabled = props.enabled && props.page > 1;
  iconButton(canvas, frame, fui::Rect{rect.x, y, tokens::kTouchTarget, tokens::kIconButton}, previous);

  const int16_t between = static_cast<int16_t>(tokens::kTouchTarget + tokens::kSpace2);
  if (props.label != nullptr) {
    labelFormatted(canvas,
                   fui::Rect{static_cast<int16_t>(rect.x + between), rect.y,
                             static_cast<int16_t>(rect.width - 2 * between), rect.height},
                   StringId::PageOf, props.label, FontRole::Body, Align::Centre);
  }

  IconButtonProps next;
  next.icon = IconId::ChevronRight;
  next.action = Action::PageNext;
  next.layer = props.layer;
  next.enabled = props.enabled && props.page < props.pageCount;
  iconButton(canvas, frame,
             fui::Rect{static_cast<int16_t>(rect.right() - tokens::kTouchTarget), y, tokens::kTouchTarget,
                       tokens::kIconButton},
             next);
}

}  // namespace dink::ui
