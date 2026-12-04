#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <vector>

#include "Catalogue.h"
#include "dink/screens/Home.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Looks.h"

// The look round: Home in three looks and the one the owner asked for at the
// gate, to pick from. This board
// goes when the pick is written into the tokens.

namespace dink::boards {

namespace {

constexpr char kContract[] = "UI-1";

// A cover-led hero shows a window on the large cover: its upper part, centred,
// as wide as the look asks and as tall as the hero.
ui::GrayImage heroWindow(const ui::GrayImage& large, uint16_t width, uint16_t height) {
  // One window for each cover, cut once; the views borrow its pixels.
  static std::map<const uint8_t*, std::vector<uint8_t>> windows;
  std::vector<uint8_t>& levels = windows[large.levels];
  const size_t rowBytes = (static_cast<size_t>(width) + 1) / 2;
  if (levels.empty()) {
    const size_t largeRowBytes = (static_cast<size_t>(large.width) + 1) / 2;
    const size_t skipBytes = (largeRowBytes - rowBytes) / 2;
    levels.resize(rowBytes * height);
    for (uint16_t y = 0; y < height; ++y) {
      std::memcpy(&levels[y * rowBytes], large.levels + y * largeRowBytes + skipBytes, rowBytes);
    }
  }
  return ui::GrayImage{width, height, levels.data()};
}

void drawIn(ui::Canvas& canvas, ui::UiFrame& frame, HomeState state, const Fixtures& fixtures) {
  const ui::Look& look = canvas.look();
  if (look.hero == ui::HeroLayout::CoverLed && state.hero.book != nullptr && state.hero.book->coverIndex >= 0) {
    state.hero.cover = heroWindow(fixtures.cover(state.hero.book->coverIndex, CoverSize::Sleep),
                                  static_cast<uint16_t>(look.heroCoverWidth), tokens::kCoverHeroHeight);
  }
  drawHome(canvas, frame, state);
}

void drawPopulated(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  drawIn(canvas, frame, homePopulated(fixtures), fixtures);
}

void drawWorstCase(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  drawIn(canvas, frame, homeWorstCase(fixtures), fixtures);
}

constexpr StateDef kStates[] = {
    {"quiet-populated", kContract, kPopulated, 0, false, nullptr, 0, drawPopulated},
    {"quiet-worst-case", kContract, kWorstCase, 0, false, nullptr, 0, drawWorstCase},
    {"framed-populated", kContract, kPopulated, 0, false, nullptr, 0, drawPopulated},
    {"framed-worst-case", kContract, kWorstCase, 0, false, nullptr, 0, drawWorstCase},
    {"bold-populated", kContract, kPopulated, 0, false, nullptr, 0, drawPopulated},
    {"bold-worst-case", kContract, kWorstCase, 0, false, nullptr, 0, drawWorstCase},
    {"rounded-populated", kContract, kPopulated, 0, false, nullptr, 0, drawPopulated},
    {"rounded-worst-case", kContract, kWorstCase, 0, false, nullptr, 0, drawWorstCase},
};

constexpr size_t kStateCount = sizeof(kStates) / sizeof(kStates[0]);

constexpr const ui::Look* kLooks[kStateCount] = {&ui::kQuietLook,   &ui::kQuietLook,  &ui::kFramedLook,
                                                 &ui::kFramedLook,  &ui::kBoldLook,   &ui::kBoldLook,
                                                 &ui::kRoundedLook, &ui::kRoundedLook};

constexpr BoardDef kLook{"look", "The look round", kStates, kStateCount, nullptr, 0};

}  // namespace

const BoardDef& lookBoard() { return kLook; }

const ui::Look* stateLook(const StateDef& state) {
  for (size_t i = 0; i < kStateCount; ++i) {
    if (&state == &kStates[i]) return kLooks[i];
  }
  return nullptr;
}

}  // namespace dink::boards
