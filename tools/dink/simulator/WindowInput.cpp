#include "WindowInput.h"

namespace dink::sim {

fui::InputSnapshot keySnapshot(SimKey key, bool held500ms) {
  fui::InputSnapshot input{};
  input.longPress = held500ms;
  switch (key) {
    case SimKey::Up:
    case SimKey::PageUp:
      input.prev = true;
      break;
    case SimKey::Down:
    case SimKey::PageDown:
      input.next = true;
      break;
    case SimKey::Left:
      input.focusPrev = true;
      break;
    case SimKey::Right:
      input.focusNext = true;
      break;
    case SimKey::Enter:
    case SimKey::Space:
      input.confirm = true;
      break;
    case SimKey::Escape:
      input.back = true;
      break;
    case SimKey::Power:
      break;
  }
  return input;
}

fui::InputSnapshot mouseSnapshot(MouseEvent kind, int windowX, int windowY, int scaleDivisor, bool held500ms) {
  fui::InputSnapshot input{};
  input.longPress = held500ms;
  input.touchX = static_cast<int16_t>(windowX * scaleDivisor);
  input.touchY = static_cast<int16_t>(windowY * scaleDivisor);
  switch (kind) {
    case MouseEvent::Press:
      input.touchPressed = true;
      input.touchHeld = true;
      break;
    case MouseEvent::Move:
      input.touchHeld = true;
      break;
    case MouseEvent::Release:
      input.touchReleased = true;
      break;
  }
  return input;
}

}  // namespace dink::sim
