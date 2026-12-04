#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "catalogue/Catalogue.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/Record.h"
#include "support/Boards.h"

namespace {

using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::sim::RenderResult;
using dink::ui::Lang;
using dink::ui::Theme;

constexpr uint16_t kPortraitWidth = 684;
constexpr uint16_t kPortraitHeight = 1216;
constexpr uint8_t kInk = 15;

// Pixels that are neither paper nor ink, outside the recorded images.
size_t grayChromePixels(const RenderResult& shot) {
  std::vector<uint8_t> covered(shot.image.levels.size(), 0);
  for (const dink::fui::Rect& rect : shot.record.imageRects) {
    for (int y = rect.y; y < rect.y + rect.height && y < shot.image.height; ++y) {
      for (int x = rect.x; x < rect.x + rect.width && x < shot.image.width; ++x) {
        if (x >= 0 && y >= 0) covered[static_cast<size_t>(y) * shot.image.width + x] = 1;
      }
    }
  }
  size_t count = 0;
  for (size_t i = 0; i < shot.image.levels.size(); ++i) {
    if (covered[i] == 0 && shot.image.levels[i] != 0 && shot.image.levels[i] != kInk) ++count;
  }
  return count;
}

RenderResult renderLook(const char* name, Theme theme, Lang lang) {
  const BoardDef* board = dink::test::findBoard("look");
  const StateDef* state = board == nullptr ? nullptr : dink::test::findState(*board, name);
  if (state == nullptr) return RenderResult{};
  return dink::sim::render(*board, *state, theme, lang, false);
}

}  // namespace

TEST(Look, FourLooksRenderHome) {
  const BoardDef* board = dink::test::findBoard("look");
  ASSERT_NE(board, nullptr);
  const char* const names[] = {"quiet-populated", "quiet-worst-case", "framed-populated",  "framed-worst-case",
                               "bold-populated",  "bold-worst-case",  "rounded-populated", "rounded-worst-case"};
  ASSERT_EQ(board->stateCount, sizeof(names) / sizeof(names[0]));

  std::vector<RenderResult> populated;
  for (const char* name : names) {
    const StateDef* state = dink::test::findState(*board, name);
    ASSERT_NE(state, nullptr) << name;
    for (const Theme theme : {Theme::Light, Theme::Night}) {
      const RenderResult result = dink::sim::render(*board, *state, theme, Lang::En, false);
      EXPECT_EQ(result.image.width, kPortraitWidth) << name;
      EXPECT_EQ(result.image.height, kPortraitHeight) << name;
      // The board rules sweep every state of the catalogue, these with it.
      EXPECT_TRUE(result.record.truncatedLabels.empty()) << name;
      if (theme == Theme::Light && std::string(name).find("-populated") != std::string::npos) {
        populated.push_back(result);
      }
    }
  }

  ASSERT_EQ(populated.size(), 4u);
  for (size_t a = 0; a < populated.size(); ++a) {
    for (size_t b = a + 1; b < populated.size(); ++b) {
      EXPECT_NE(populated[a].image.levels, populated[b].image.levels) << a << " and " << b;
    }
  }
}

TEST(Look, OnlyTheRoundedLookSmoothsItsChrome) {
  for (const Theme theme : {Theme::Light, Theme::Night}) {
    const RenderResult framed = renderLook("framed-populated", theme, Lang::En);
    const RenderResult rounded = renderLook("rounded-populated", theme, Lang::En);
    ASSERT_FALSE(framed.image.levels.empty());
    ASSERT_FALSE(rounded.image.levels.empty());
    EXPECT_EQ(grayChromePixels(framed), 0u);
    EXPECT_GT(grayChromePixels(rounded), 0u);
  }
}

TEST(Look, TheRoundedFaceHoldsEveryFixedString) {
  for (const char* name : {"rounded-populated", "rounded-worst-case"}) {
    for (const Lang lang : {Lang::En, Lang::Vi}) {
      const RenderResult result = renderLook(name, Theme::Light, lang);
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
