#pragma once

#include <string>
#include <vector>

#include "Png.h"
#include "catalogue/Catalogue.h"
#include "dink/ui/Actions.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Record.h"
#include "dink/ui/Toolkit.h"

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
  // The toolkit state of each recorded target as the frame was drawn, in the
  // record's order.
  std::vector<fui::State> targetStates;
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

// One state kept on screen, as the window keeps it: focus and the pressed
// target live from one input to the next. The state's own input script is not
// replayed.
class Session {
 public:
  Session(const boards::StateDef& state, ui::Theme theme, ui::Lang lang, bool landscape,
          bool smooth = tokens::kChromeSmooth);

  // Draws a frame that is not kept, for what the input does to focus and the
  // pressed target and for the action it raises. False when the fonts could
  // not be read.
  bool route(const fui::InputSnapshot& input, std::vector<RaisedAction>* actions);
  // Draws the frame that is kept.
  RenderResult draw(const fui::InputSnapshot& input);
  // Routes one input, then draws the frame the device shows after it.
  RenderResult apply(const fui::InputSnapshot& input);

 private:
  const boards::StateDef& state_;
  fui::Orientation orientation_;
  ui::Theme theme_;
  ui::Lang lang_;
  bool smooth_;
  fui::DeviceContext device_;
  fui::InteractionBuffer<tokens::kMaxInteractions> interactions_;
};

const char* actionName(Action action);

}  // namespace dink::sim
