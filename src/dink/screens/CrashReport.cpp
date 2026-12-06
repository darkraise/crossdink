#include "dink/screens/CrashReport.h"

#include "dink/screens/Notice.h"
#include "dink/ui/Actions.h"
#include "dink/ui/Strings.h"

namespace dink {

void drawCrashReport(ui::Canvas& canvas, ui::UiFrame& frame, const CrashReportState& state) {
  using ui::StringId;
  NoticeProps props;
  props.title = StringId::RestartedAfterProblem;
  if (state.bootLoop) {
    props.message = StringId::BookNotReopened;
    props.primary = NoticeButton{StringId::Home, Action::GoHome};
  } else {
    props.message = StringId::ReportSaved;
    props.secondary = NoticeButton{StringId::Home, Action::GoHome};
    props.primary = NoticeButton{StringId::Continue, Action::ContinueReading};
  }
  drawNotice(canvas, frame, props);
}

}  // namespace dink
