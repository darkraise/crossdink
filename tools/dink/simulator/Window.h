#pragma once

#include <cstdint>

#include "catalogue/Catalogue.h"
#include "dink/ui/Canvas.h"

namespace dink::sim {

struct WindowOptions {
  const boards::BoardDef* board = nullptr;
  // The state shown first, as its place in the board.
  uint16_t state = 0;
  ui::Theme theme = ui::Theme::Light;
  ui::Lang lang = ui::Lang::En;
  // Asked for; a state with no landscape layout is shown upright.
  bool landscape = false;
};

// Shows the board in a window until the window is closed, and returns the
// exit status. Defined only in a build with SDL2.
int runWindow(const WindowOptions& options);

}  // namespace dink::sim
