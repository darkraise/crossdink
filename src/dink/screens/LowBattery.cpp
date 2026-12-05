#include "dink/screens/LowBattery.h"

#include "dink/screens/Notice.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Format.h"
#include "dink/ui/Strings.h"

namespace dink {

void drawLowBattery(ui::Canvas& canvas, ui::UiFrame& frame, const LowBatteryState& state) {
  using ui::StringId;
  char percent[tokens::kTextBytes];
  NoticeProps props;
  if (state.charging) {
    ui::formatPercent(percent, sizeof(percent), state.percent);
    props.title = StringId::Charging;
    props.messageText = percent;
  } else {
    props.title = StringId::BatteryTooLow;
    props.message = StringId::PlugInToCharge;
  }
  drawNotice(canvas, frame, props);
}

}  // namespace dink
