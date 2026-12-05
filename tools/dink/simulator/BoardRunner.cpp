#include "BoardRunner.h"

#include <cstdlib>
#include <memory>

#include "FontLoader.h"
#include "Frames.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Toolkit.h"

namespace dink::sim {

namespace {

const LoadedFonts* loadedFonts(std::string* missingPath) {
  static LoadedFonts fonts;
  static bool loaded = false;
  if (!loaded) loaded = loadFonts(fontDir(), &fonts, missingPath);
  return loaded ? &fonts : nullptr;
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
  bool smooth;
};

// One frame of the state: drawn, then its input routed.
bool drawFrame(const Pass& pass, const boards::StateDef& state, const fui::InputSnapshot& input, ui::Record* record,
               std::vector<RaisedAction>* actions) {
  ui::FontSet set = pass.fonts.set();
  set.smooth = pass.smooth;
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
                    bool landscape, bool smooth) {
  RenderResult result;
  const LoadedFonts* fonts = loadedFonts(nullptr);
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
    const Pass pass{scratch, device, interactions, *fonts, orientation, theme, lang, smooth};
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

  const Pass pass{kept, device, interactions, *fonts, orientation, theme, lang, smooth};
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
    case Action::PagePrev:
      return "PagePrev";
    case Action::PageNext:
      return "PageNext";
    case Action::SetFilter:
      return "SetFilter";
    case Action::Key:
      return "Key";
    case Action::SubmitSearch:
      return "SubmitSearch";
    case Action::Cancel:
      return "Cancel";
    case Action::Confirm:
      return "Confirm";
    case Action::Scrub:
      return "Scrub";
    case Action::StepDown:
      return "StepDown";
    case Action::StepUp:
      return "StepUp";
    case Action::ChangeSetting:
      return "ChangeSetting";
    case Action::OpenSearch:
      return "OpenSearch";
    case Action::ClearSearch:
      return "ClearSearch";
    case Action::OpenSort:
      return "OpenSort";
    case Action::SetSort:
      return "SetSort";
    case Action::NextView:
      return "NextView";
    case Action::OpenFolder:
      return "OpenFolder";
    case Action::RebuildIndex:
      return "RebuildIndex";
    case Action::CancelOpen:
      return "CancelOpen";
    case Action::ToggleBookmark:
      return "ToggleBookmark";
    case Action::FindInBook:
      return "FindInBook";
    case Action::OpenContents:
      return "OpenContents";
    case Action::OpenTextSheet:
      return "OpenTextSheet";
    case Action::OpenLight:
      return "OpenLight";
    case Action::OpenMore:
      return "OpenMore";
    case Action::ChooseFont:
      return "ChooseFont";
    case Action::TextSizeDown:
      return "TextSizeDown";
    case Action::TextSizeUp:
      return "TextSizeUp";
    case Action::LineSpacingDown:
      return "LineSpacingDown";
    case Action::LineSpacingUp:
      return "LineSpacingUp";
    case Action::MarginDown:
      return "MarginDown";
    case Action::MarginUp:
      return "MarginUp";
    case Action::ToggleJustified:
      return "ToggleJustified";
    case Action::ToggleThisBookOnly:
      return "ToggleThisBookOnly";
    case Action::SetBrightness:
      return "SetBrightness";
    case Action::SetWarmth:
      return "SetWarmth";
    case Action::ToggleWifi:
      return "ToggleWifi";
    case Action::ToggleNight:
      return "ToggleNight";
    case Action::RefreshScreen:
      return "RefreshScreen";
    case Action::OpenTransfer:
      return "OpenTransfer";
    case Action::Sleep:
      return "Sleep";
    case Action::StartBook:
      return "StartBook";
    case Action::MarkFinished:
      return "MarkFinished";
    case Action::RemoveFromReading:
      return "RemoveFromReading";
    case Action::OpenBookDetails:
      return "OpenBookDetails";
    case Action::DeleteBook:
      return "DeleteBook";
    case Action::ConfirmDelete:
      return "ConfirmDelete";
    case Action::Dismiss:
      return "Dismiss";
    case Action::OpenSettingsGroup:
      return "OpenSettingsGroup";
    case Action::ChooseOption:
      return "ChooseOption";
    case Action::SetupBack:
      return "SetupBack";
    case Action::SetupNext:
      return "SetupNext";
    case Action::SetupFinish:
      return "SetupFinish";
    case Action::SetupChoose:
      return "SetupChoose";
    case Action::RetryCard:
      return "RetryCard";
    case Action::PowerOff:
      return "PowerOff";
    case Action::GoHome:
      return "GoHome";
    case Action::InstallUpdate:
      return "InstallUpdate";
  }
  return "?";
}

}  // namespace dink::sim
