#pragma once

#include <gtest/gtest.h>

#include <memory>
#include <string>

#include "FontLoader.h"
#include "Frames.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Record.h"
#include "dink/ui/Toolkit.h"

namespace dink::test {

inline const sim::LoadedFonts& bundledFonts() {
  static const sim::LoadedFonts* fonts = [] {
    auto* loaded = new sim::LoadedFonts;
    std::string missing;
    EXPECT_TRUE(sim::loadFonts(std::string(DINK_REPO_ROOT) + "/src/dink/assets/fonts", loaded, &missing)) << missing;
    return loaded;
  }();
  return *fonts;
}

// One portrait render with its frame, as a view is given them.
struct Scene {
  explicit Scene(ui::Theme theme = ui::Theme::Light, ui::Lang lang = ui::Lang::En) {
    frames.setOrientation(fui::Orientation::Portrait);
    // Solid chrome: the pipeline the black and white rule is stated on.
    ui::FontSet fonts = bundledFonts().set();
    fonts.smooth = false;
    EXPECT_TRUE(ui::bindFonts(frames.target(), fonts, &bindings));
    ui::CanvasInit init{};
    init.display = &frames.target();
    init.orientation = fui::Orientation::Portrait;
    init.theme = theme;
    init.lang = lang;
    init.record = &record;
    init.fonts = &bindings;
    init.gray4 = frames.gray4();
    canvas = std::make_unique<ui::Canvas>(init);
    device = frames.target().deviceContext();
    frame = std::make_unique<ui::UiFrame>(canvas->target(), device, input, interactions);
  }

  size_t ink(fui::Rect within) const {
    size_t count = 0;
    for (int16_t y = within.y; y < within.y + within.height; ++y) {
      for (int16_t x = within.x; x < within.x + within.width; ++x) {
        if (frames.level(x, y) != 0) ++count;
      }
    }
    return count;
  }

  sim::Frames frames;
  ui::FontBindings bindings;
  ui::Record record;
  std::unique_ptr<ui::Canvas> canvas;
  fui::DeviceContext device;
  fui::InputSnapshot input{};
  fui::InteractionBuffer<tokens::kMaxInteractions> interactions;
  std::unique_ptr<ui::UiFrame> frame;
};

}  // namespace dink::test
