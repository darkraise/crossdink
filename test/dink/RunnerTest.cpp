#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

#include "BoardRunner.h"
#include "Png.h"
#include "catalogue/Catalogue.h"
#include "dink/ui/DinkTokens.h"
#include "support/Boards.h"
#include "support/Process.h"

namespace {

namespace fs = std::filesystem;
using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::sim::Image;
using dink::sim::RenderResult;
using dink::ui::Lang;
using dink::ui::Theme;

constexpr uint16_t kPortraitWidth = 684;
constexpr uint16_t kPortraitHeight = 1216;

const char kSim[] = DINK_SIM_PATH;

// A fresh folder under the build directory, never in the tree.
std::string scratchFolder(const char* name) {
  const fs::path folder = fs::current_path() / "runner-tmp" / name;
  fs::remove_all(folder);
  return folder.generic_string();
}

size_t entriesIn(const std::string& folder) {
  if (!fs::exists(folder)) return 0;
  size_t count = 0;
  for (const auto& entry : fs::recursive_directory_iterator(folder)) {
    (void)entry;
    ++count;
  }
  return count;
}

struct Difference {
  size_t inside = 0;
  size_t outside = 0;
};

Difference differenceAround(const Image& a, const Image& b, dink::fui::Rect area) {
  Difference difference;
  for (uint16_t y = 0; y < a.height; ++y) {
    for (uint16_t x = 0; x < a.width; ++x) {
      const size_t at = static_cast<size_t>(y) * a.width + x;
      if (a.levels[at] == b.levels[at]) continue;
      const bool within = x >= area.x && x < area.x + area.width && y >= area.y && y < area.y + area.height;
      ++(within ? difference.inside : difference.outside);
    }
  }
  return difference;
}

std::string validStates(const BoardDef& board) {
  std::string names;
  for (uint16_t s = 0; s < board.stateCount; ++s) {
    if (s > 0) names += ", ";
    names += board.states[s].name;
  }
  return names;
}

std::string validBoards() {
  uint16_t count = 0;
  const BoardDef* all = dink::boards::catalogue(&count);
  std::string names;
  for (uint16_t b = 0; b < count; ++b) {
    if (b > 0) names += ", ";
    names += all[b].name;
  }
  return names;
}

Image sized(const std::string& path) {
  Image image;
  EXPECT_TRUE(dink::sim::readPng(path, &image)) << path;
  return image;
}

}  // namespace

TEST(Runner, SameInputsSamePixels) {
  size_t rendered = 0;
  dink::test::forEachShownState([&](const BoardDef& board, const StateDef& state, bool landscape) {
    for (const Theme theme : {Theme::Light, Theme::Night}) {
      for (const Lang lang : {Lang::En, Lang::Vi}) {
        const RenderResult first = dink::sim::render(board, state, theme, lang, landscape);
        const RenderResult second = dink::sim::render(board, state, theme, lang, landscape);
        const std::string name = dink::test::nameOf(board, state);
        ASSERT_EQ(first.image.width, landscape ? kPortraitHeight : kPortraitWidth) << name;
        ASSERT_EQ(first.image.height, landscape ? kPortraitWidth : kPortraitHeight) << name;
        EXPECT_EQ(dink::sim::fnv1a64(first.image), dink::sim::fnv1a64(second.image)) << name;
        ++rendered;
      }
    }
  });
  EXPECT_GT(rendered, 0u);
}

TEST(Runner, InputScriptSetsFocusAndPressed) {
  const BoardDef* probe = dink::test::findBoard("probe");
  ASSERT_NE(probe, nullptr);
  const StateDef* plain = dink::test::findState(*probe, "default");
  const StateDef* focus = dink::test::findState(*probe, "focus");
  const StateDef* pressed = dink::test::findState(*probe, "pressed");
  ASSERT_NE(plain, nullptr);
  ASSERT_NE(focus, nullptr);
  ASSERT_NE(pressed, nullptr);

  const RenderResult plainShot = dink::sim::render(*probe, *plain, Theme::Light, Lang::En, false);
  const RenderResult focusShot = dink::sim::render(*probe, *focus, Theme::Light, Lang::En, false);
  const RenderResult pressedShot = dink::sim::render(*probe, *pressed, Theme::Light, Lang::En, false);
  ASSERT_EQ(plainShot.record.targets.size(), 1u);
  ASSERT_EQ(plainShot.image.levels.size(), focusShot.image.levels.size());
  ASSERT_EQ(plainShot.image.levels.size(), pressedShot.image.levels.size());

  const dink::fui::Rect target = plainShot.record.targets[0].hit;
  const int16_t stroke = dink::tokens::kStroke;
  const dink::fui::Rect ring{static_cast<int16_t>(target.x - stroke), static_cast<int16_t>(target.y - stroke),
                             static_cast<int16_t>(target.width + 2 * stroke),
                             static_cast<int16_t>(target.height + 2 * stroke)};

  const Difference focused = differenceAround(plainShot.image, focusShot.image, ring);
  EXPECT_GT(focused.inside, 0u);
  EXPECT_EQ(focused.outside, 0u);
  // The ring is drawn around the target, so the target itself is unchanged.
  EXPECT_EQ(differenceAround(plainShot.image, focusShot.image, target).inside, 0u);

  const Difference held = differenceAround(plainShot.image, pressedShot.image, target);
  EXPECT_GT(held.inside, 0u);
  EXPECT_EQ(held.outside, 0u);
}

TEST(Runner, RenderWritesNamedFiles) {
  const std::string out = scratchFolder("named");
  const dink::test::Finished finished =
      dink::test::run(dink::test::quoted(kSim) + " render --out " + dink::test::quoted(out) + " --board probe");
  ASSERT_EQ(finished.exitCode, 0) << finished.output;

  for (const char* name : {"default.light.en.png", "default.night.en.png", "default.light.vi.png"}) {
    const Image image = sized(out + "/probe/" + name);
    EXPECT_EQ(image.width, kPortraitWidth) << name;
    EXPECT_EQ(image.height, kPortraitHeight) << name;
  }
  EXPECT_TRUE(fs::exists(out + "/probe/default.light.en.json"));

  for (const char* name : {"landscape.light.en.landscape.png", "landscape.night.en.landscape.png"}) {
    const Image image = sized(out + "/probe/" + name);
    EXPECT_EQ(image.width, kPortraitHeight) << name;
    EXPECT_EQ(image.height, kPortraitWidth) << name;
  }
  EXPECT_TRUE(fs::exists(out + "/probe/landscape.light.en.landscape.json"));
  // A state shown on its side is shown upright as well.
  const Image upright = sized(out + "/probe/landscape.light.en.png");
  EXPECT_EQ(upright.width, kPortraitWidth);
  EXPECT_EQ(upright.height, kPortraitHeight);
  EXPECT_TRUE(fs::exists(out + "/probe/landscape.light.en.json"));

  // A state with nothing to read in Vietnamese is still laid out in it.
  EXPECT_TRUE(fs::exists(out + "/probe/too-small.light.en.png"));
  EXPECT_TRUE(fs::exists(out + "/probe/too-small.light.vi.json"));
  EXPECT_FALSE(fs::exists(out + "/probe/too-small.light.vi.png"));
}

TEST(Runner, RenderKeepsOnlyWhatTheFiltersName) {
  const std::string out = scratchFolder("filtered");
  const dink::test::Finished finished =
      dink::test::run(dink::test::quoted(kSim) + " render --out " + dink::test::quoted(out) +
                      " --board probe --state focus --theme night --lang en");
  ASSERT_EQ(finished.exitCode, 0) << finished.output;
  EXPECT_TRUE(fs::exists(out + "/probe/focus.night.en.png"));
  EXPECT_TRUE(fs::exists(out + "/probe/focus.night.en.json"));
  // The folder, the image and its record.
  EXPECT_EQ(entriesIn(out), 3u);
}

TEST(Runner, UnknownNamesExitTwo) {
  const BoardDef* probe = dink::test::findBoard("probe");
  ASSERT_NE(probe, nullptr);
  const struct {
    const char* arguments;
    std::string message;
  } cases[] = {
      {"--board nope", "dink-sim: unknown board 'nope'; valid: " + validBoards() + "\n"},
      {"--board probe --state nope", "dink-sim: unknown state 'nope'; valid: " + validStates(*probe) + "\n"},
      {"--theme dusk", "dink-sim: unknown theme 'dusk'; valid: light, night\n"},
      {"--lang fr", "dink-sim: unknown language 'fr'; valid: en, vi\n"},
  };
  for (const auto& entry : cases) {
    const std::string out = scratchFolder("unknown");
    const dink::test::Finished finished =
        dink::test::run(dink::test::quoted(kSim) + " render --out " + dink::test::quoted(out) + " " + entry.arguments);
    EXPECT_EQ(finished.exitCode, 2) << entry.arguments;
    EXPECT_EQ(finished.output, entry.message) << entry.arguments;
    EXPECT_EQ(entriesIn(out), 0u) << entry.arguments;
  }
}

TEST(Runner, MissingFontExitsTwo) {
  const std::string empty = scratchFolder("no-fonts");
  fs::create_directories(empty);
  const std::string out = scratchFolder("no-fonts-out");

  dink::test::setEnvironment("DINK_FONT_DIR", empty);
  const dink::test::Finished finished =
      dink::test::run(dink::test::quoted(kSim) + " render --out " + dink::test::quoted(out));
  dink::test::setEnvironment("DINK_FONT_DIR", "");

  EXPECT_EQ(finished.exitCode, 2);
  const std::string prefix = "dink-sim: cannot read font " + empty + "/";
  EXPECT_EQ(finished.output.compare(0, prefix.size(), prefix), 0) << finished.output;
  EXPECT_EQ(entriesIn(out), 0u);
}

TEST(Runner, FontOptionsMatchTheScript) {
  const std::string root = DINK_REPO_ROOT;
  const dink::test::Finished compiled = dink::test::run(dink::test::quoted(kSim) + " font-options");
  const dink::test::Finished scripted = dink::test::run(
      dink::test::quoted(DINK_PYTHON_PATH) + " " + dink::test::quoted(root + "/tools/dink/simulator/font_options.py") +
      " --ini " + dink::test::quoted(root + "/platformio.ini") + " --env metalio_eink4_plus");
  ASSERT_EQ(compiled.exitCode, 0) << compiled.output;
  ASSERT_EQ(scripted.exitCode, 0) << scripted.output;
  EXPECT_FALSE(compiled.output.empty());
  EXPECT_EQ(compiled.output, scripted.output);
}

TEST(Runner, DiffReportsCountAndBox) {
  const std::string folder = scratchFolder("diff");
  fs::create_directories(folder);
  Image plain;
  plain.width = 40;
  plain.height = 40;
  plain.levels.assign(static_cast<size_t>(plain.width) * plain.height, 0);
  Image changed = plain;
  for (uint16_t y = 20; y < 22; ++y) {
    for (uint16_t x = 10; x < 13; ++x) changed.levels[static_cast<size_t>(y) * changed.width + x] = 15;
  }
  const std::string a = folder + "/a.png";
  const std::string b = folder + "/b.png";
  const std::string marked = folder + "/d.png";
  ASSERT_TRUE(dink::sim::writePng(a, plain));
  ASSERT_TRUE(dink::sim::writePng(b, changed));

  const std::string diff = dink::test::quoted(kSim) + " diff " + dink::test::quoted(a) + " ";
  const dink::test::Finished differs =
      dink::test::run(diff + dink::test::quoted(b) + " --out " + dink::test::quoted(marked));
  EXPECT_EQ(differs.exitCode, 1);
  EXPECT_EQ(differs.output, "diff: 6 pixels, box 10,20 3x2\n");
  const Image difference = sized(marked);
  EXPECT_EQ(difference.width, plain.width);
  EXPECT_EQ(difference.height, plain.height);

  const dink::test::Finished same = dink::test::run(diff + dink::test::quoted(a));
  EXPECT_EQ(same.exitCode, 0);
  EXPECT_EQ(same.output, "");

  const dink::test::Finished unreadable = dink::test::run(diff + dink::test::quoted(folder + "/absent.png"));
  EXPECT_EQ(unreadable.exitCode, 2);
}
