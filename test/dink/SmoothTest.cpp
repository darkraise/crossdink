#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "BoardRunner.h"
#include "Frames.h"
#include "catalogue/Catalogue.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Record.h"
#include "dink/ui/Smooth.h"
#include "dink/ui/Toolkit.h"
#include "support/Boards.h"

namespace {

using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::sim::RenderResult;
using dink::ui::Lang;
using dink::ui::Theme;
namespace fui = dink::fui;

constexpr uint8_t kPaper = 0;
constexpr uint8_t kInk = 15;

// Pixels that are neither paper nor ink, outside the recorded images and
// reading text.
size_t grayChromePixels(const RenderResult& shot) {
  std::vector<uint8_t> covered(shot.image.levels.size(), 0);
  std::vector<fui::Rect> rects = shot.record.imageRects;
  rects.insert(rects.end(), shot.record.textRects.begin(), shot.record.textRects.end());
  for (const fui::Rect& rect : rects) {
    for (int y = rect.y; y < rect.y + rect.height && y < shot.image.height; ++y) {
      for (int x = rect.x; x < rect.x + rect.width && x < shot.image.width; ++x) {
        if (x >= 0 && y >= 0) covered[static_cast<size_t>(y) * shot.image.width + x] = 1;
      }
    }
  }
  size_t count = 0;
  for (size_t i = 0; i < shot.image.levels.size(); ++i) {
    if (covered[i] == 0 && shot.image.levels[i] != kPaper && shot.image.levels[i] != kInk) ++count;
  }
  return count;
}

RenderResult renderHome(const char* name, Theme theme, Lang lang, bool smooth) {
  const BoardDef* board = dink::test::findBoard("home");
  const StateDef* state = board == nullptr ? nullptr : dink::test::findState(*board, name);
  if (state == nullptr) return RenderResult{};
  return dink::sim::render(*board, *state, theme, lang, false, smooth);
}

}  // namespace

TEST(Smooth, HomeChromeIsSmoothed) {
  ASSERT_TRUE(dink::tokens::kChromeSmooth);
  for (const Theme theme : {Theme::Light, Theme::Night}) {
    const RenderResult board = renderHome("populated", theme, Lang::En, dink::tokens::kChromeSmooth);
    const RenderResult solid = renderHome("populated", theme, Lang::En, false);
    ASSERT_FALSE(board.image.levels.empty());
    ASSERT_FALSE(solid.image.levels.empty());
    EXPECT_GT(grayChromePixels(board), 0u);
    EXPECT_EQ(grayChromePixels(solid), 0u);
  }
}

TEST(Smooth, BitterHoldsEveryFixedString) {
  for (const char* name : {"populated", "worst-case"}) {
    for (const Lang lang : {Lang::En, Lang::Vi}) {
      const RenderResult result = renderHome(name, Theme::Light, lang, true);
      ASSERT_FALSE(result.image.levels.empty()) << name;
      size_t fixed = 0;
      for (const dink::ui::RecordedLabel& label : result.record.labels) {
        if (label.stringId < 0) continue;
        ++fixed;
        EXPECT_EQ(label.missingGlyphs, 0) << name << " " << label.text;
      }
      EXPECT_GT(fixed, 0u) << name;
    }
  }
}

TEST(Smooth, RoundedCornersAreSymmetric) {
  dink::sim::Frames frames;
  frames.setOrientation(fui::Orientation::Portrait);
  dink::ui::SmoothTarget target(frames.target(), fui::Orientation::Portrait, frames.gray4(), true);
  const fui::Rect box{40, 60, 120, 80};
  const int16_t radius = dink::tokens::kRadius;
  target.fill(box, fui::Paint::solid(fui::Color::Black), dink::tokens::kRadius);

  size_t gray = 0;
  for (int16_t down = 0; down < radius; ++down) {
    for (int16_t across = 0; across < radius; ++across) {
      const int16_t left = static_cast<int16_t>(box.x + across);
      const int16_t right = static_cast<int16_t>(box.right() - 1 - across);
      const int16_t top = static_cast<int16_t>(box.y + down);
      const int16_t bottom = static_cast<int16_t>(box.bottom() - 1 - down);
      const uint8_t level = frames.level(left, top);
      EXPECT_EQ(frames.level(right, top), level) << across << "," << down;
      EXPECT_EQ(frames.level(left, bottom), level) << across << "," << down;
      EXPECT_EQ(frames.level(right, bottom), level) << across << "," << down;
      if (level != kPaper && level != kInk) ++gray;
    }
  }
  EXPECT_GT(gray, 0u);
  EXPECT_EQ(frames.level(box.x, box.y), kPaper);
  EXPECT_EQ(frames.level(static_cast<int16_t>(box.x + radius), static_cast<int16_t>(box.y + radius)), kInk);
}
