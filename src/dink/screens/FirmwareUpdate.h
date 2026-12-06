#pragma once

#include <cstdint>

#include "dink/ui/Canvas.h"
#include "dink/ui/Toolkit.h"

namespace dink {

enum class FirmwareUpdateStage : uint8_t {
  // An update file is on the card.
  Found,
  Installing,
  Updated,
  // The install did not finish; the old version still runs.
  Failed,
  // The file is not an update for this device.
  Invalid,
};

struct FirmwareUpdateState {
  FirmwareUpdateStage stage = FirmwareUpdateStage::Found;
  // The update's version and the one in use, as text. Null for unknown.
  const char* version = nullptr;
  const char* installed = nullptr;
  // How far the install is.
  uint16_t installedPermille = 0;
};

// Found raises Action::InstallUpdate and Action::Dismiss, and so does Failed,
// where Try again installs; Updated raises Action::Dismiss and Invalid
// Action::Back. While installing there is nothing to tap.
void drawFirmwareUpdate(ui::Canvas& canvas, ui::UiFrame& frame, const FirmwareUpdateState& state);

}  // namespace dink
