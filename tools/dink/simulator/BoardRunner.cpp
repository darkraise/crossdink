#include "BoardRunner.h"

#include <cstdlib>
#include <map>
#include <memory>
#include <utility>

#include "FontLoader.h"
#include "Frames.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Looks.h"
#include "dink/ui/Toolkit.h"

namespace dink::sim {

namespace {

// One set for each pair of sans files a look names, read once.
const LoadedFonts* loadedFonts(std::string* missingPath, const ui::Look* look = nullptr) {
  const char* sansFile = look != nullptr ? look->sansFile : kSansFile;
  const char* strongFile = look != nullptr ? look->strongFile : kSansStrongFile;
  static std::map<std::string, std::unique_ptr<LoadedFonts>> sets;
  std::unique_ptr<LoadedFonts>& set = sets[std::string(sansFile) + "|" + strongFile];
  if (set == nullptr) {
    auto fonts = std::make_unique<LoadedFonts>();
    if (!loadFonts(fontDir(), fonts.get(), missingPath, strongFile, sansFile)) return nullptr;
    set = std::move(fonts);
  }
  return set.get();
}

fui::InputSnapshot snapshotOf(const boards::InputStep& step) {
  fui::InputSnapshot input{};
  switch (step.kind) {
    case boards::InputStep::Key:
      input.focusNext = step.key == boards::kKeyFocusNext;
      input.focusPrev = step.key == boards::kKeyFocusPrev;
      input.confirm = step.key == boards::kKeyConfirm;
      input.back = step.key == boards::kKeyBack;
      input.prev = step.key == boards::kKeyPrev;
      input.next = step.key == boards::kKeyNext;
      break;
    case boards::InputStep::TouchDown:
      input.touchPressed = true;
      input.touchHeld = true;
      input.touchX = step.x;
      input.touchY = step.y;
      break;
    case boards::InputStep::TouchUp:
      input.touchReleased = true;
      input.touchX = step.x;
      input.touchY = step.y;
      break;
  }
  return input;
}

struct Pass {
  Frames& frames;
  const fui::DeviceContext& device;
  fui::InteractionBuffer<tokens::kMaxInteractions>& interactions;
  const LoadedFonts& fonts;
  fui::Orientation orientation;
  ui::Theme theme;
  ui::Lang lang;
  const ui::Look* look;
};

// One frame of the state: drawn, then its input routed.
bool drawFrame(const Pass& pass, const boards::StateDef& state, const fui::InputSnapshot& input, ui::Record* record,
               std::vector<RaisedAction>* actions) {
  ui::FontSet set = pass.fonts.set();
  if (pass.look != nullptr) {
    set.sansWeight = pass.look->sansWeight;
    set.strongWeight = pass.look->strongWeight;
    set.smooth = pass.look->smooth;
  }
  ui::FontBindings bindings;
  if (!ui::bindFonts(pass.frames.target(), set, &bindings)) return false;
  ui::CanvasInit init{};
  init.display = &pass.frames.target();
  init.orientation = pass.orientation;
  init.theme = pass.theme;
  init.lang = pass.lang;
  init.record = record;
  init.fonts = &bindings;
  init.gray4 = pass.frames.gray4();
  init.look = pass.look;
  ui::Canvas canvas(init);
  ui::UiFrame frame(canvas.target(), pass.device, input, pass.interactions);
  state.draw(canvas, frame, boards::fixtures());
  const fui::ActionEvent event = frame.finish();
  if (event) actions->push_back(RaisedAction{static_cast<Action>(event.action), event.value});
  return true;
}

}  // namespace

std::string fontDir() {
  const char* fromEnvironment = std::getenv("DINK_FONT_DIR");
  if (fromEnvironment != nullptr && fromEnvironment[0] != '\0') return fromEnvironment;
  return std::string(DINK_REPO_ROOT) + "/src/dink/assets/fonts";
}

bool loadRenderFonts(std::string* missingPath) { return loadedFonts(missingPath) != nullptr; }

RenderResult render(const boards::BoardDef&, const boards::StateDef& state, ui::Theme theme, ui::Lang lang,
                    bool landscape) {
  RenderResult result;
  const ui::Look* look = boards::stateLook(state);
  const LoadedFonts* fonts = loadedFonts(nullptr, look);
  if (fonts == nullptr) return result;

  const fui::Orientation orientation =
      landscape ? fui::Orientation::LandscapeCounterClockwise : fui::Orientation::Portrait;
  Frames kept;
  kept.setOrientation(orientation);
  const fui::DeviceContext device = kept.target().deviceContext();
  // Focus and the pressed target live here from one frame to the next.
  fui::InteractionBuffer<tokens::kMaxInteractions> interactions;

  fui::InputSnapshot last{};
  if (state.scriptLength > 0) {
    Frames scratch;
    scratch.setOrientation(orientation);
    const Pass pass{scratch, device, interactions, *fonts, orientation, theme, lang, look};
    for (uint8_t i = 0; i < state.scriptLength; ++i) {
      if (!drawFrame(pass, state, snapshotOf(state.script[i]), nullptr, &result.actions)) return result;
    }
    const boards::InputStep& lastStep = state.script[state.scriptLength - 1];
    if (lastStep.kind == boards::InputStep::TouchDown) {
      last.touchHeld = true;
      last.touchX = lastStep.x;
      last.touchY = lastStep.y;
    }
  }

  const Pass pass{kept, device, interactions, *fonts, orientation, theme, lang, look};
  if (!drawFrame(pass, state, last, &result.record, &result.actions)) return result;
  result.image = kept.toImage();
  return result;
}

const char* actionName(Action action) {
  switch (action) {
    case Action::None:
      return "None";
    case Action::Back:
      return "Back";
    case Action::OpenTab:
      return "OpenTab";
    case Action::ContinueReading:
      return "ContinueReading";
    case Action::OpenBook:
      return "OpenBook";
    case Action::OpenLibrary:
      return "OpenLibrary";
    case Action::AddBooks:
      return "AddBooks";
    case Action::Undo:
      return "Undo";
    case Action::OpenReadingShelf:
      return "OpenReadingShelf";
  }
  return "?";
}

}  // namespace dink::sim
