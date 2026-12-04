#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "BoardRunner.h"
#include "catalogue/Catalogue.h"
#include "dink/ui/Canvas.h"
#include "support/Boards.h"

namespace {

using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::sim::RenderResult;
using dink::ui::Lang;
using dink::ui::Theme;

constexpr uint16_t kPortraitWidth = 684;
constexpr uint16_t kPortraitHeight = 1216;

}  // namespace

TEST(Look, ThreeLooksRenderHome) {
  const BoardDef* board = dink::test::findBoard("look");
  ASSERT_NE(board, nullptr);
  const char* const names[] = {"quiet-populated",   "quiet-worst-case", "framed-populated",
                               "framed-worst-case", "bold-populated",   "bold-worst-case"};
  ASSERT_EQ(board->stateCount, sizeof(names) / sizeof(names[0]));

  std::vector<RenderResult> populated;
  for (const char* name : names) {
    const StateDef* state = dink::test::findState(*board, name);
    ASSERT_NE(state, nullptr) << name;
    for (const Theme theme : {Theme::Light, Theme::Night}) {
      const RenderResult result = dink::sim::render(*board, *state, theme, Lang::En, false);
      EXPECT_EQ(result.image.width, kPortraitWidth) << name;
      EXPECT_EQ(result.image.height, kPortraitHeight) << name;
      // The board rules sweep every state of the catalogue, these six with it.
      EXPECT_TRUE(result.record.truncatedLabels.empty()) << name;
      if (theme == Theme::Light && std::string(name).find("-populated") != std::string::npos) {
        populated.push_back(result);
      }
    }
  }

  ASSERT_EQ(populated.size(), 3u);
  EXPECT_NE(populated[0].image.levels, populated[1].image.levels);
  EXPECT_NE(populated[0].image.levels, populated[2].image.levels);
  EXPECT_NE(populated[1].image.levels, populated[2].image.levels);
}
