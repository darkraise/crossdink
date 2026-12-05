#include "dink/screens/NoSdCard.h"

#include "dink/screens/Notice.h"
#include "dink/ui/Actions.h"
#include "dink/ui/Strings.h"

namespace dink {

void drawNoSdCard(ui::Canvas& canvas, ui::UiFrame& frame, const NoSdCardState& state) {
  using ui::StringId;
  NoticeProps props;
  props.title = state.unreadable ? StringId::CantReadCard : StringId::NoSdCard;
  // An unreadable card is answered with what to do about it.
  props.message = state.unreadable ? StringId::FormatCard : StringId::InsertCard;
  props.secondary = NoticeButton{StringId::PowerOff, Action::PowerOff};
  props.primary = NoticeButton{StringId::TryAgain, Action::RetryCard};
  drawNotice(canvas, frame, props);
}

}  // namespace dink
