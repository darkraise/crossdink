#pragma once

#include <string>
#include <vector>

#include "Png.h"
#include "catalogue/Catalogue.h"
#include "dink/ui/Actions.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Record.h"

namespace dink::sim {

struct RaisedAction {
  Action action = Action::None;
  int16_t value = 0;
};

struct RenderResult {
  // Of no size when the fonts could not be read.
  Image image;
  ui::Record record;
  // What the state's input script made the view raise, in order.
  std::vector<RaisedAction> actions;
};

// Where the bundled fonts are read from: DINK_FONT_DIR when it is set,
// otherwise the repository's own folder.
std::string fontDir();

// Reads the fonts once for every later render. On failure `missingPath`
// names the first file that could not be read.
bool loadRenderFonts(std::string* missingPath);

// Draws one state as the device would show it. The state's input script is
// replayed one frame per step, and the frame after it is the one returned.
// The same arguments give the same pixels: nothing here reads a clock.
// With `smooth` off, chrome is drawn in solid ink: the frame the board rules
// hold to pure black and white.
RenderResult render(const boards::BoardDef& board, const boards::StateDef& state, ui::Theme theme, ui::Lang lang,
                    bool landscape, bool smooth = tokens::kChromeSmooth);

const char* actionName(Action action);

}  // namespace dink::sim
