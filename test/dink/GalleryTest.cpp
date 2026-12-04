#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "Gallery.h"
#include "Png.h"
#include "catalogue/Catalogue.h"
#include "support/Boards.h"
#include "support/Process.h"

namespace {

namespace fs = std::filesystem;
using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::sim::Image;

const char kSim[] = DINK_SIM_PATH;

std::string scratchFolder(const char* name) {
  const fs::path folder = fs::current_path() / "gallery-tmp" / name;
  fs::remove_all(folder);
  return folder.generic_string();
}

// Every board, rendered once for the running test. CTest starts each test as
// its own process, so the folder carries the test's name.
const std::string& renderedImages() {
  static const std::string folder = [] {
    const std::string test = ::testing::UnitTest::GetInstance()->current_test_info()->name();
    const std::string out = scratchFolder(("images-" + test).c_str());
    const dink::test::Finished finished =
        dink::test::run(dink::test::quoted(kSim) + " render --out " + dink::test::quoted(out));
    EXPECT_EQ(finished.exitCode, 0) << finished.output;
    return out;
  }();
  return folder;
}

dink::test::Finished runGallery(const std::string& out, const std::string& approved) {
  std::string command = dink::test::quoted(kSim) + " gallery --images " + dink::test::quoted(renderedImages()) +
                        " --out " + dink::test::quoted(out);
  if (!approved.empty()) command += " --approved " + dink::test::quoted(approved);
  return dink::test::run(command);
}

std::string readFile(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  std::stringstream text;
  text << file.rdbuf();
  return text.str();
}

// The state's block of a board page, or nothing when the page has none.
std::string blockOf(const std::string& page, const StateDef& state) {
  const std::string opening = std::string(" id=\"") + state.name + "\"";
  const size_t at = page.find(opening);
  if (at == std::string::npos) return "";
  const size_t start = page.rfind("<section", at);
  const size_t end = page.find("</section>", at);
  if (start == std::string::npos || end == std::string::npos) return "";
  return page.substr(start, end - start);
}

std::vector<std::string> imageTags(const std::string& block) {
  std::vector<std::string> tags;
  for (size_t at = block.find("<img"); at != std::string::npos; at = block.find("<img", at + 1)) {
    tags.push_back(block.substr(at, block.find('>', at) - at + 1));
  }
  return tags;
}

std::string attribute(const std::string& tag, const char* name) {
  const std::string opening = std::string(" ") + name + "=\"";
  const size_t at = tag.find(opening);
  if (at == std::string::npos) return "";
  const size_t start = at + opening.size();
  return tag.substr(start, tag.find('"', start) - start);
}

bool hasWord(const std::string& text, const std::string& word) {
  std::stringstream words(text);
  std::string each;
  while (words >> each) {
    if (each == word) return true;
  }
  return false;
}

}  // namespace

TEST(Gallery, OnePagePerBoard) {
  const std::string out = scratchFolder("pages");
  const dink::test::Finished finished = runGallery(out, "");
  ASSERT_EQ(finished.exitCode, 0) << finished.output;

  const std::string index = readFile(out + "/index.html");
  uint16_t count = 0;
  const BoardDef* boards = dink::boards::catalogue(&count);
  ASSERT_GT(count, 0u);
  for (uint16_t b = 0; b < count; ++b) {
    const BoardDef& board = boards[b];
    EXPECT_NE(index.find(std::string("href=\"") + board.name + ".html\""), std::string::npos) << board.name;
    const std::string page = readFile(out + "/" + board.name + ".html");
    ASSERT_FALSE(page.empty()) << board.name;

    for (uint16_t s = 0; s < board.stateCount; ++s) {
      const StateDef& state = board.states[s];
      const std::string name = dink::test::nameOf(board, state);
      const std::vector<std::string> tags = imageTags(blockOf(page, state));
      // Upright first, then on its side where the state is shown so.
      ASSERT_EQ(tags.size(), static_cast<size_t>(dink::boards::orientationCount(state))) << name;

      const std::string src = attribute(tags[0], "src");
      ASSERT_FALSE(src.empty()) << name;
      EXPECT_TRUE(fs::path(src).is_relative()) << src;
      EXPECT_EQ(src.find(':'), std::string::npos) << src;
      Image image;
      ASSERT_TRUE(dink::sim::readPng(out + "/" + src, &image)) << src;
      EXPECT_EQ(attribute(tags[0], "width"), std::to_string(image.width)) << name;
      EXPECT_EQ(attribute(tags[0], "height"), std::to_string(image.height)) << name;
      EXPECT_EQ(attribute(tags[0], "width"), "684") << name;
      if (state.landscape) {
        const std::string wide = attribute(tags[1], "src");
        EXPECT_NE(wide.find(".landscape.png"), std::string::npos) << wide;
        Image side;
        ASSERT_TRUE(dink::sim::readPng(out + "/" + wide, &side)) << wide;
        EXPECT_EQ(side.width, 1216) << name;
        EXPECT_EQ(attribute(tags[1], "width"), "1216") << name;
        EXPECT_EQ(attribute(tags[1], "height"), "684") << name;
      }

      // What the two switches show: every theme, and Vietnamese where the
      // state has such an image, English where it has none.
      EXPECT_EQ(src, attribute(tags[0], "data-light-en")) << name;
      const std::string night = attribute(tags[0], "data-night-en");
      EXPECT_NE(night.find(".night.en"), std::string::npos) << name;
      EXPECT_TRUE(fs::exists(out + "/" + night)) << night;
      const std::string vietnamese = attribute(tags[0], "data-night-vi");
      const char* shown = dink::boards::hasVietnameseImage(state) ? ".night.vi" : ".night.en";
      EXPECT_NE(vietnamese.find(shown), std::string::npos) << name;
      EXPECT_TRUE(fs::exists(out + "/" + vietnamese)) << vietnamese;
    }
  }
}

TEST(Gallery, LabelsAndSwitches) {
  const std::string out = scratchFolder("labels");
  const dink::test::Finished finished = runGallery(out, "");
  ASSERT_EQ(finished.exitCode, 0) << finished.output;

  size_t standIn = 0;
  uint16_t count = 0;
  const BoardDef* boards = dink::boards::catalogue(&count);
  for (uint16_t b = 0; b < count; ++b) {
    const BoardDef& board = boards[b];
    const std::string page = readFile(out + "/" + board.name + ".html");
    for (const char* id : {"theme-switch", "lang-switch", "half-size"}) {
      EXPECT_NE(page.find(std::string(" id=\"") + id + "\""), std::string::npos) << board.name << " " << id;
    }
    for (uint16_t s = 0; s < board.stateCount; ++s) {
      const StateDef& state = board.states[s];
      const std::string name = dink::test::nameOf(board, state);
      const std::string block = blockOf(page, state);
      EXPECT_NE(block.find(std::string(">") + state.name + "<"), std::string::npos) << name;
      EXPECT_NE(block.find(std::string(state.contractIds) + "<"), std::string::npos) << name;

      const bool flagged = (state.flags & dink::boards::kStandInText) != 0;
      EXPECT_EQ(block.find("stand-in text") != std::string::npos, flagged) << name;
      if (flagged) ++standIn;
    }
  }
  const BoardDef* probe = dink::test::findBoard("probe");
  ASSERT_NE(probe, nullptr);
  const StateDef* flagged = dink::test::findState(*probe, "stand-in");
  ASSERT_NE(flagged, nullptr);
  EXPECT_NE(flagged->flags & dink::boards::kStandInText, 0);
  EXPECT_GT(standIn, 0u);
}

TEST(Gallery, ShowsApprovedBesideChanged) {
  const std::string approved = scratchFolder("approved");
  fs::create_directories(approved + "/probe");
  const std::string fresh = renderedImages() + "/probe/";
  fs::copy_file(fresh + "default.light.en.png", approved + "/probe/default.light.en.png");
  Image changed;
  ASSERT_TRUE(dink::sim::readPng(fresh + "focus.light.en.png", &changed));
  changed.levels[0] = static_cast<uint8_t>(changed.levels[0] == 0 ? 15 : 0);
  ASSERT_TRUE(dink::sim::writePng(approved + "/probe/focus.light.en.png", changed));

  const std::string out = scratchFolder("beside");
  const dink::test::Finished finished = runGallery(out, approved);
  ASSERT_EQ(finished.exitCode, 0) << finished.output;

  const BoardDef* probe = dink::test::findBoard("probe");
  ASSERT_NE(probe, nullptr);
  const std::string page = readFile(out + "/probe.html");

  const std::vector<std::string> differing = imageTags(blockOf(page, *dink::test::findState(*probe, "focus")));
  ASSERT_EQ(differing.size(), 2u);
  EXPECT_FALSE(hasWord(attribute(differing[0], "class"), "approved"));
  EXPECT_TRUE(hasWord(attribute(differing[1], "class"), "approved"));
  Image shown;
  ASSERT_TRUE(dink::sim::readPng(out + "/" + attribute(differing[1], "src"), &shown));
  EXPECT_EQ(shown.levels, changed.levels);

  // An approved image equal to the fresh one, and a state with none.
  EXPECT_EQ(imageTags(blockOf(page, *dink::test::findState(*probe, "default"))).size(), 1u);
  EXPECT_EQ(imageTags(blockOf(page, *dink::test::findState(*probe, "pressed"))).size(), 1u);
}

TEST(Gallery, SaysWhenTheApprovedImagesAreGone) {
  const std::string approved = scratchFolder("gone-approved");
  fs::create_directories(approved);
  const std::string message = "approved images unavailable (commit deadbee not found)";
  std::ofstream(approved + "/unavailable.txt", std::ios::binary) << "probe: " << message << "\n";

  const std::string out = scratchFolder("gone");
  dink::sim::GalleryPaths paths;
  paths.images = renderedImages();
  paths.out = out;
  paths.approved = approved;
  std::string failed;
  ASSERT_TRUE(dink::sim::writeGallery(paths, &failed)) << failed;

  EXPECT_NE(readFile(out + "/probe.html").find("<p class=\"note\">Last approval: " + message + ".</p>"),
            std::string::npos);
  EXPECT_EQ(readFile(out + "/components.html").find("unavailable"), std::string::npos);
}

TEST(Gallery, NoNetworkReferences) {
  const std::string out = scratchFolder("offline");
  dink::sim::GalleryPaths paths;
  paths.images = renderedImages();
  paths.out = out;
  std::string failed;
  ASSERT_TRUE(dink::sim::writeGallery(paths, &failed)) << failed;

  size_t pages = 0;
  for (const auto& entry : fs::directory_iterator(out)) {
    const std::string text = readFile(entry.path().generic_string());
    EXPECT_EQ(text.find("http://"), std::string::npos) << entry.path();
    EXPECT_EQ(text.find("https://"), std::string::npos) << entry.path();
    ++pages;
  }
  uint16_t count = 0;
  dink::boards::catalogue(&count);
  EXPECT_EQ(pages, static_cast<size_t>(count) + 1);
}

TEST(Gallery, MissingImageFolderExitsTwo) {
  const std::string out = scratchFolder("no-images-out");
  const std::string absent = scratchFolder("no-images");
  const dink::test::Finished finished =
      dink::test::run(dink::test::quoted(kSim) + " gallery --images " + dink::test::quoted(absent) + " --out " +
                      dink::test::quoted(out));
  EXPECT_EQ(finished.exitCode, 2);
  EXPECT_EQ(finished.output, "dink-sim: cannot read images " + absent + "\n");
  EXPECT_FALSE(fs::exists(out));
}
