#pragma once

#include <cstdint>

#include "dink/screens/Home.h"
#include "dink/screens/ReadingPage.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/Toolkit.h"

namespace dink {

enum class QuickWifi : uint8_t { Off, Connecting, On };

// The controls reached from every screen, in a panel over the screen they
// were opened from.
struct QuickPanelState {
  // What the panel stands over: the page of the open book when `page` is
  // set, Home otherwise.
  const HomeState* home = nullptr;
  const ReadingPageState* page = nullptr;

  // The front light in permille; at 0 the light is off and its warmth has
  // nothing to set.
  uint16_t brightnessPermille = 0;
  uint16_t warmthPermille = 0;

  QuickWifi wifi = QuickWifi::Off;
  bool night = false;

  // The time of day, already formatted. Null for none.
  const char* clock = nullptr;
  // The network a connection could not be made to, named in a toast over
  // the panel. Null for none.
  const char* failedNetwork = nullptr;
};

// The sliders raise SetBrightness and SetWarmth, the event carrying the
// level in permille; the buttons raise ToggleWifi, ToggleNight,
// RefreshScreen, OpenTransfer and Sleep.
void drawQuickPanel(ui::Canvas& canvas, ui::UiFrame& frame, const QuickPanelState& state);

}  // namespace dink
