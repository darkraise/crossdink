#include "BookRow.h"

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

void bookRow(Canvas& canvas, UiFrame& frame, fui::Rect rect, const BookRowProps& props) {
  // Rows are drawn touching; their hit areas keep the gap between them.
  const int16_t gap = tokens::kTargetGap / 2;
  const fui::Rect box{rect.x, static_cast<int16_t>(rect.y + gap), rect.width,
                      static_cast<int16_t>(rect.height - 2 * gap)};
  targetWithHit(canvas, frame, rect, box, props.action, props.value, props.layer, props.hold);
  const fui::State state = frame.stateFor(static_cast<fui::ActionId>(props.action), props.value);
  const BoxLook look = fui::hasState(state, fui::StateActive) ? BoxLook::Filled : BoxLook::Bare;
  const Tone tone = toneOn(look);

  // The toolkit's list paints the one row; it is given no text, no action
  // and no scroll track.
  fui::ListItem item;
  item.label = "";
  fui::ListProps list;
  list.items = &item;
  list.count = 1;
  list.rowStyles = boxStyles(look);
  list.rowHeight = box.height;
  list.sidePadding = 0;
  list.scrollIndicator = false;
  fui::list(frame, box, list);
  if (Record* record = canvas.record()) record->scrollIndicator = record->scrollIndicator || list.scrollIndicator;

  fui::Rect text{static_cast<int16_t>(box.x + tokens::kSpace2), box.y,
                 static_cast<int16_t>(box.width - 2 * tokens::kSpace2), box.height};
  if (props.isNew) {
    icon(canvas,
         fui::Rect{static_cast<int16_t>(text.right() - tokens::kIconSize), text.y, tokens::kIconSize, text.height},
         IconId::NewMark, tone);
    text.width = static_cast<int16_t>(text.width - tokens::kIconSize - tokens::kSpace2);
  } else if (props.trailing != nullptr) {
    const int16_t width = textWidth(canvas, props.trailing, FontRole::Caption);
    labelText(canvas, fui::Rect{static_cast<int16_t>(text.right() - width), text.y, width, text.height}, props.trailing,
              FontRole::Caption, Align::End, 1, tone);
    text.width = static_cast<int16_t>(text.width - width - tokens::kSpace2);
  }

  const bool hasAuthor = props.author != nullptr && props.author[0] != 0;
  const int16_t titleLine = lineHeight(canvas, FontRole::BodyStrong);
  const int16_t authorLine = hasAuthor ? lineHeight(canvas, FontRole::Caption) : 0;
  const int16_t top = static_cast<int16_t>(text.y + (text.height - titleLine - authorLine) / 2);
  if (props.title != nullptr) {
    labelText(canvas, fui::Rect{text.x, top, text.width, titleLine}, props.title, FontRole::BodyStrong, Align::Start, 1,
              tone);
  }
  if (hasAuthor) {
    labelText(canvas, fui::Rect{text.x, static_cast<int16_t>(top + titleLine), text.width, authorLine}, props.author,
              FontRole::Caption, Align::Start, 1, tone);
  }

  rule(canvas,
       fui::Rect{rect.x, static_cast<int16_t>(rect.bottom() - tokens::kHairline), rect.width, tokens::kHairline});
  if (fui::hasState(state, fui::StateFocused)) focusRing(canvas, box);
}

}  // namespace dink::ui
