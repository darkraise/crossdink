#include "dink/screens/FirmwareUpdate.h"

#include <cstddef>

#include "dink/screens/Notice.h"
#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/InlineProgress.h"

namespace dink {

namespace {

using ui::FontRole;
using ui::StringId;

constexpr FontRole kVersionRole = FontRole::Caption;

void naming(char* out, size_t size, const ui::Canvas& canvas, StringId pattern, const char* version) {
  ui::formatQuoting(out, size, pattern, canvas.lang(), version, tokens::kQuotedTitleChars);
}

}  // namespace

void drawFirmwareUpdate(ui::Canvas& canvas, ui::UiFrame& frame, const FirmwareUpdateState& state) {
  char message[tokens::kMessageBytes];
  NoticeProps props;
  switch (state.stage) {
    case FirmwareUpdateStage::Found:
      naming(message, sizeof(message), canvas, StringId::VersionReady, state.version);
      props.title = StringId::UpdateAvailable;
      props.message = StringId::VersionReady;
      props.messageText = message;
      props.secondary = NoticeButton{StringId::NotNow, Action::Dismiss};
      props.primary = NoticeButton{StringId::Install, Action::InstallUpdate};
      break;
    case FirmwareUpdateStage::Installing:
      // Nothing can be tapped: the install must not be stopped half way.
      props.title = StringId::FirmwareUpdate;
      props.message = StringId::DoNotPowerOff;
      break;
    case FirmwareUpdateStage::Updated:
      naming(message, sizeof(message), canvas, StringId::NowOnVersion, state.version);
      props.title = StringId::Updated;
      props.message = StringId::NowOnVersion;
      props.messageText = message;
      props.primary = NoticeButton{StringId::Continue, Action::Dismiss};
      break;
    case FirmwareUpdateStage::Failed:
      props.title = StringId::UpdateFailed;
      props.message = StringId::StillOnOldVersion;
      props.secondary = NoticeButton{StringId::NotNow, Action::Dismiss};
      props.primary = NoticeButton{StringId::TryAgain, Action::InstallUpdate};
      break;
    case FirmwareUpdateStage::Invalid:
      props.title = StringId::InvalidUpdateFile;
      props.message = StringId::FileNotInstalled;
      props.primary = NoticeButton{StringId::Back, Action::Back};
      break;
  }
  const fui::Rect room = drawNotice(canvas, frame, props);

  if (state.stage == FirmwareUpdateStage::Found && state.installed != nullptr) {
    char installed[tokens::kMessageBytes];
    naming(installed, sizeof(installed), canvas, StringId::InstalledVersion, state.installed);
    ui::labelText(canvas, fui::Rect{room.x, room.y, room.width, ui::lineHeight(canvas, kVersionRole)}, installed,
                  kVersionRole, ui::Align::Centre, 1);
  }
  if (state.stage == FirmwareUpdateStage::Installing) {
    ui::InlineProgressProps progress;
    progress.label = StringId::Installing;
    progress.permille = state.installedPermille;
    progress.cancel = Action::None;
    ui::inlineProgress(canvas, frame, fui::Rect{room.x, room.y, room.width, tokens::kTouchTarget}, progress);
  }
}

}  // namespace dink
