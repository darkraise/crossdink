#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <string>

#include "BoardRunner.h"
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
using dink::ui::Lang;
using dink::ui::Theme;

constexpr uint16_t kPortraitWidth = 684;
constexpr uint16_t kPortraitHeight = 1216;

// The fourteen screens of the contract; the Components board is not one.
const char* const kScreens[] = {
    "home",     "library",         "reading-page", "reader-chrome", "quick-panel", "book-sheet",   "text-sheet",
    "settings", "first-run-setup", "sleep-screen", "no-sd-card",    "low-battery", "crash-report", "firmware-update",
};

const struct {
  uint8_t bit;
  const char* name;
} kOwnStates[] = {
    {dink::boards::kLoading, "loading"},      {dink::boards::kEmpty, "empty"}, {dink::boards::kPopulated, "populated"},
    {dink::boards::kWorstCase, "worst case"}, {dink::boards::kError, "error"}, {dink::boards::kIndexing, "indexing"},
};

bool carried(const BoardDef& board, uint8_t bit) {
  for (uint16_t s = 0; s < board.stateCount; ++s) {
    if ((board.states[s].matrix & bit) != 0) return true;
  }
  return false;
}

bool present(const char* text) { return text != nullptr && text[0] != '\0'; }

// Every board as dink-sim writes it, rendered once for the running test.
const std::string& renderedImages() {
  static const std::string folder = [] {
    const std::string test = ::testing::UnitTest::GetInstance()->current_test_info()->name();
    const fs::path out = fs::current_path() / "completeness-tmp" / test;
    fs::remove_all(out);
    const dink::test::Finished finished = dink::test::run(dink::test::quoted(DINK_SIM_PATH) + " render --out " +
                                                          dink::test::quoted(out.generic_string()));
    EXPECT_EQ(finished.exitCode, 0) << finished.output;
    return out.generic_string();
  }();
  return folder;
}

std::string fileOf(const BoardDef& board, const StateDef& state, Theme theme, Lang lang, bool landscape,
                   const char* extension) {
  return renderedImages() + "/" + board.name + "/" + dink::sim::imageStem(state, theme, lang, landscape) + extension;
}

}  // namespace

TEST(Completeness, EveryCatalogueStateIsAnswered) {
  for (const char* screen : kScreens) {
    const BoardDef* board = dink::test::findBoard(screen);
    ASSERT_NE(board, nullptr) << screen;
    for (const auto& wanted : kOwnStates) {
      const std::string cell = std::string(screen) + " / " + wanted.name;
      size_t notes = 0;
      for (uint8_t n = 0; n < board->noteCount; ++n) {
        const dink::boards::MatrixNote& note = board->notes[n];
        if (note.state != wanted.bit) continue;
        ++notes;
        EXPECT_TRUE(present(note.reason)) << cell;
        EXPECT_TRUE(!note.deferred || present(note.epic)) << cell;
      }
      // A cell is a state or one note, never both and never neither.
      EXPECT_EQ(notes, carried(*board, wanted.bit) ? 0u : 1u) << cell;
    }
    // Offline is answered for every screen at once; the Quick panel alone shows it.
    EXPECT_EQ(carried(*board, dink::boards::kOffline), std::strcmp(screen, "quick-panel") == 0) << screen;
  }

  const BoardDef* quickPanel = dink::test::findBoard("quick-panel");
  ASSERT_NE(quickPanel, nullptr);
  const StateDef* wifiOff = dink::test::findState(*quickPanel, "wifi-off");
  ASSERT_NE(wifiOff, nullptr);
  EXPECT_NE(wifiOff->matrix & dink::boards::kOffline, 0);

  ASSERT_EQ(dink::boards::kGlobalNoteCount, 3u);
  const char* const names[] = {"offline", "no SD card", "low battery"};
  for (uint8_t n = 0; n < dink::boards::kGlobalNoteCount; ++n) {
    EXPECT_STREQ(dink::boards::kGlobalNotes[n].state, names[n]);
    EXPECT_TRUE(present(dink::boards::kGlobalNotes[n].reason)) << names[n];
  }
}

TEST(Completeness, VietnameseImagesFollowTheMatrix) {
  size_t shown = 0;
  dink::test::forEachShownState([&](const BoardDef& board, const StateDef& state, bool landscape) {
    const bool readable = (state.matrix & (dink::boards::kPopulated | dink::boards::kWorstCase)) != 0;
    for (const Theme theme : {Theme::Light, Theme::Night}) {
      const std::string image = fileOf(board, state, theme, Lang::Vi, landscape, ".png");
      EXPECT_EQ(fs::exists(image), readable) << image;
      const std::string record = fileOf(board, state, theme, Lang::Vi, landscape, ".json");
      EXPECT_TRUE(fs::exists(record)) << record;
    }
    if (readable) ++shown;
  });
  EXPECT_GT(shown, 0u);
}

TEST(Completeness, EveryStateHasBothThemes) {
  size_t sideways = 0;
  dink::test::forEachState([&](const BoardDef& board, const StateDef& state) {
    const bool readingPage = std::strcmp(board.name, "reading-page") == 0;
    for (const bool landscape : {false, true}) {
      if (landscape && !readingPage) continue;
      for (const Theme theme : {Theme::Light, Theme::Night}) {
        const std::string path = fileOf(board, state, theme, Lang::En, landscape, ".png");
        Image image;
        ASSERT_TRUE(dink::sim::readPng(path, &image)) << path;
        EXPECT_EQ(image.width, landscape ? kPortraitHeight : kPortraitWidth) << path;
        EXPECT_EQ(image.height, landscape ? kPortraitWidth : kPortraitHeight) << path;
        if (landscape) ++sideways;
      }
    }
  });
  EXPECT_GT(sideways, 0u);
}

TEST(Completeness, WorstCaseStatesUseTheDataset) {
  bool boxDrawn = false;
  for (const char* name : {"home", "library", "book-sheet", "sleep-screen"}) {
    const BoardDef* board = dink::test::findBoard(name);
    ASSERT_NE(board, nullptr) << name;
    size_t worst = 0;
    for (uint16_t s = 0; s < board->stateCount; ++s) {
      const StateDef& state = board->states[s];
      if ((state.matrix & dink::boards::kWorstCase) == 0) continue;
      ++worst;
      for (const Lang lang : {Lang::En, Lang::Vi}) {
        const dink::sim::RenderResult shot = dink::sim::render(*board, state, Theme::Light, lang, false);
        const std::string where = dink::test::nameOf(*board, state);
        EXPECT_EQ(shot.image.levels.size(), static_cast<size_t>(kPortraitWidth) * kPortraitHeight) << where;
        EXPECT_FALSE(shot.record.labels.empty()) << where;
        if (std::strcmp(name, "library") != 0) continue;
        for (const auto& label : shot.record.labels) {
          // U+4E2D, which no bundled face holds.
          if (label.text.find("\xE4\xB8\xAD") != std::string::npos && label.missingGlyphs > 0) boxDrawn = true;
        }
      }
    }
    EXPECT_GT(worst, 0u) << name;
  }
  EXPECT_TRUE(boxDrawn);
}
