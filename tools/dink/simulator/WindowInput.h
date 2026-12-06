#pragma once

#include <cstdint>

#include "dink/ui/Toolkit.h"

namespace dink::sim {

// The keyboard keys that stand for the device's buttons: Left and Right are
// PREV and NEXT, Up, Down and the page keys the volume buttons, Enter and
// Space BOOT, Escape HOME, and Power the power key, which no view takes.
enum class SimKey : uint8_t { Up, PageUp, Down, PageDown, Left, Right, Enter, Space, Escape, Power };

enum class MouseEvent : uint8_t { Press, Move, Release };

// What the device reports when the key is let go; `held500ms` makes it a
// long press.
fui::InputSnapshot keySnapshot(SimKey key, bool held500ms);

// The mouse as one finger. The point is in window pixels, and the window
// shows one pixel for every `scaleDivisor` logical pixels each way.
fui::InputSnapshot mouseSnapshot(MouseEvent kind, int windowX, int windowY, int scaleDivisor, bool held500ms);

}  // namespace dink::sim
