#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "StandInText.h"
#include "catalogue/Catalogue.h"
#include "dataset/Dataset.h"
#include "dink/screens/ReadingPage.h"
#include "dink/ui/Actions.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Fonts.h"
#include "support/Boards.h"
#include "support/Scene.h"

namespace {

namespace fui = dink::fui;
namespace tokens = dink::tokens;
using dink::Action;
using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::sim::LaidOutPage;
using dink::sim::RenderResult;
using dink::test::Scene;
using dink::ui::Lang;
using dink::ui::ReadingLine;
using dink::ui::ReadingWord;
using dink::ui::Theme;

constexpr uint16_t kPortraitWidth = 684;
constexpr uint16_t kPortraitHeight = 1216;

const BoardDef* readingBoard() { return dink::test::findBoard("reading-page"); }

const StateDef* readingState(const char* name) {
  const BoardDef* board = readingBoard();
  return board == nullptr ? nullptr : dink::test::findState(*board, name);
}

// One frame of the state over the scene's interaction buffer, left open so a
// test can read what it raises.
void openFrame(Scene& scene, const StateDef& state, const fui::InputSnapshot& input) {
  scene.input = input;
  scene.frame =
      std::make_unique<dink::ui::UiFrame>(scene.canvas->target(), scene.device, scene.input, scene.interactions);
  scene.record = dink::ui::Record{};
  state.draw(*scene.canvas, *scene.frame, dink::boards::fixtures());
}

fui::InputSnapshot releasedAt(fui::Rect rect) {
  fui::InputSnapshot input{};
  input.touchReleased = true;
  input.touchX = static_cast<int16_t>(rect.x + rect.width / 2);
  input.touchY = static_cast<int16_t>(rect.y + rect.height / 2);
  return input;
}

std::vector<fui::Rect> hitsOf(const dink::ui::Record& record, Action action) {
  std::vector<fui::Rect> hits;
  for (const auto& target : record.targets) {
    if (target.action == static_cast<uint16_t>(action)) hits.push_back(target.hit);
  }
  return hits;
}

std::vector<std::string> labelsOf(const dink::ui::Record& record) {
  std::vector<std::string> texts;
  for (const dink::ui::RecordedLabel& label : record.labels) texts.push_back(label.text);
  return texts;
}

bool endsWith(const std::string& text, const std::string& tail) {
  return text.size() >= tail.size() && text.compare(text.size() - tail.size(), tail.size(), tail) == 0;
}

// The width the canvas draws `word` at in reading text of `sizePx`.
int16_t drawnWidth(Scene& scene, const std::string& word, uint16_t sizePx) {
  fui::DisplayTarget& display = scene.frames.target();
  dink::ui::lendReadingFont(display, scene.bindings, sizePx);
  fui::TextStyle style;
  style.font = scene.bindings.readingSlot;
  const int16_t width = display.measureText(style.font, word.c_str(), style).width;
  dink::ui::restoreChromeFont(display, scene.bindings);
  return width;
}

// Whether the paragraph ends with the word that ends at `end` of `text`.
bool paragraphEndsAt(const std::string& text, size_t end) {
  while (end < text.size() && (text[end] == ' ' || text[end] == '\r')) ++end;
  return end == text.size() || text[end] == '\n';
}

struct PlacedWord {
  size_t start;
  uint16_t bytes;
  int16_t x;
  int16_t baselineY;
  bool operator==(const PlacedWord& other) const {
    return start == other.start && bytes == other.bytes && x == other.x && baselineY == other.baselineY;
  }
};

std::vector<PlacedWord> placedWords(const LaidOutPage& page) {
  std::vector<PlacedWord> placed;
  for (const ReadingLine& line : page.lines) {
    for (uint8_t w = 0; w < line.wordCount; ++w) {
      const ReadingWord& word = line.words[w];
      placed.push_back(
          PlacedWord{static_cast<size_t>(word.utf8 - page.text.data()), word.bytes, word.x, line.baselineY});
    }
  }
  return placed;
}

struct WantedState {
  const char* name;
  uint8_t matrix;
};

}  // namespace

TEST(ReadingPage, BoardHoldsEveryState) {
  using namespace dink::boards;
  const BoardDef* board = readingBoard();
  ASSERT_NE(board, nullptr);
  const WantedState wanted[] = {
      {"reading", kPopulated}, {"footer-percent", 0},
      {"footer-hidden", 0},    {"text-28", 0},
      {"text-44", 0},          {"text-72", 0},
      {"margin-24", 0},        {"margin-96", 0},
      {"lang-en", 0},          {"lang-vi", 0},
      {"chapter-start", 0},    {"image", 0},
      {"bookmarked", 0},       {"worst-case", kWorstCase},
      {"loading", kLoading},   {"error", kError},
  };
  const size_t count = sizeof(wanted) / sizeof(wanted[0]);
  ASSERT_EQ(board->stateCount, count);
  for (size_t i = 0; i < count; ++i) {
    const StateDef& state = board->states[i];
    EXPECT_STREQ(state.name, wanted[i].name);
    EXPECT_EQ(state.matrix, wanted[i].matrix) << wanted[i].name;
    EXPECT_TRUE(state.landscape) << wanted[i].name;
    EXPECT_NE(state.flags & kStandInText, 0) << wanted[i].name;
  }

  // The two cells of the matrix the board has no state for.
  ASSERT_EQ(board->noteCount, 2);
  EXPECT_EQ(board->notes[0].state, kEmpty);
  EXPECT_TRUE(board->notes[0].deferred);
  EXPECT_STREQ(board->notes[0].epic, "E6");
  EXPECT_EQ(board->notes[1].state, kIndexing);
  EXPECT_FALSE(board->notes[1].deferred);
  EXPECT_NE(std::string(board->notes[1].reason).find("UX-7"), std::string::npos);
}

TEST(ReadingPage, TextStaysInsideTheMargins) {
  const BoardDef* board = readingBoard();
  ASSERT_NE(board, nullptr);
  const struct {
    const char* name;
    int16_t margin;
  } cases[] = {{"margin-24", tokens::kReaderMarginMin}, {"margin-96", tokens::kReaderMarginMax}};
  for (const auto& wanted : cases) {
    const StateDef* state = dink::test::findState(*board, wanted.name);
    ASSERT_NE(state, nullptr) << wanted.name;
    for (const bool landscape : {false, true}) {
      const RenderResult shot = dink::sim::render(*board, *state, Theme::Light, Lang::En, landscape);
      const std::string name = std::string(wanted.name) + (landscape ? " landscape" : " portrait");
      ASSERT_EQ(shot.record.textRects.size(), 1u) << name;
      const fui::Rect block = shot.record.textRects[0];
      EXPECT_EQ(block.x, wanted.margin) << name;
      EXPECT_EQ(block.x + block.width, shot.image.width - wanted.margin) << name;
      EXPECT_GE(block.y, wanted.margin) << name;
      EXPECT_LE(block.y + block.height, shot.image.height) << name;
    }
  }
}

TEST(ReadingPage, JustifierIsIntegerAndStable) {
  Scene scene;
  const std::string& prose = dink::sim::standInProse(Lang::Vi);
  ASSERT_FALSE(prose.empty());
  const uint16_t size = tokens::kReaderTextDefault;
  const fui::Rect block{48, 100, 588, 1000};

  LaidOutPage first;
  LaidOutPage second;
  ASSERT_TRUE(dink::sim::layOut(scene.bindings.serif, prose.c_str(), size, block, &first));
  ASSERT_TRUE(dink::sim::layOut(scene.bindings.serif, prose.c_str(), size, block, &second));
  EXPECT_EQ(placedWords(first), placedWords(second));
  ASSERT_GE(first.lines.size(), 10u);

  size_t justified = 0;
  int16_t baseline = block.y;
  for (const ReadingLine& line : first.lines) {
    ASSERT_GT(line.wordCount, 0);
    EXPECT_GT(line.baselineY, baseline);
    baseline = line.baselineY;
    EXPECT_LE(line.baselineY, block.y + block.height);

    const ReadingWord& last = line.words[line.wordCount - 1];
    const int16_t lastEnd = static_cast<int16_t>(last.x + drawnWidth(scene, std::string(last.utf8, last.bytes), size));
    EXPECT_LE(lastEnd, block.x + block.width);
    for (uint8_t w = 1; w < line.wordCount; ++w) EXPECT_GT(line.words[w].x, line.words[w - 1].x);

    const size_t end = static_cast<size_t>(last.utf8 - first.text.data()) + last.bytes;
    if (paragraphEndsAt(first.text, end)) continue;
    EXPECT_EQ(line.words[0].x, block.x);
    EXPECT_GE(lastEnd, block.x + block.width - 1);
    ++justified;
  }
  EXPECT_GT(justified, 5u);
}

TEST(ReadingPage, PageHasNoTargets) {
  const BoardDef* board = readingBoard();
  const StateDef* reading = readingState("reading");
  ASSERT_NE(reading, nullptr);
  for (const bool landscape : {false, true}) {
    const RenderResult shot = dink::sim::render(*board, *reading, Theme::Light, Lang::En, landscape);
    ASSERT_EQ(shot.record.textRects.size(), 1u);
    EXPECT_TRUE(shot.record.targets.empty());
  }
}

TEST(ReadingPage, ReadingShowsTextAndTheFooter) {
  const StateDef* reading = readingState("reading");
  ASSERT_NE(reading, nullptr);
  Scene scene;
  openFrame(scene, *reading, fui::InputSnapshot{});
  scene.frame->finish();
  ASSERT_EQ(scene.record.textRects.size(), 1u);
  EXPECT_GT(scene.ink(scene.record.textRects[0]), 0u);

  // Chapter at the start of the footer; time left and percentage at its end.
  const std::vector<std::string> labels = labelsOf(scene.record);
  ASSERT_EQ(labels.size(), 2u);
  EXPECT_TRUE(endsWith(labels[0], "14%")) << labels[0];
  EXPECT_NE(labels[0].find("12 min left"), std::string::npos) << labels[0];
  EXPECT_EQ(labels[1], "Down the Rabbit-Hole");
  const fui::Rect block = scene.record.textRects[0];
  for (const dink::ui::RecordedLabel& label : scene.record.labels) {
    EXPECT_GE(label.rect.y, block.y + block.height) << label.text;
  }
}

TEST(ReadingPage, FooterVariantsDropTheirParts) {
  const StateDef* percent = readingState("footer-percent");
  const StateDef* hidden = readingState("footer-hidden");
  ASSERT_NE(percent, nullptr);
  ASSERT_NE(hidden, nullptr);

  Scene scene;
  openFrame(scene, *percent, fui::InputSnapshot{});
  scene.frame->finish();
  EXPECT_EQ(labelsOf(scene.record), std::vector<std::string>{"14%"});
  ASSERT_EQ(scene.record.textRects.size(), 1u);
  const int16_t withFooter = static_cast<int16_t>(scene.record.textRects[0].y + scene.record.textRects[0].height);

  Scene bare;
  openFrame(bare, *hidden, fui::InputSnapshot{});
  bare.frame->finish();
  EXPECT_TRUE(bare.record.labels.empty());
  ASSERT_EQ(bare.record.textRects.size(), 1u);
  const fui::Rect block = bare.record.textRects[0];
  // Without a footer the text runs down to the bottom margin.
  EXPECT_EQ(block.y + block.height, kPortraitHeight - block.x);
  EXPECT_GT(block.y + block.height, withFooter);
}

TEST(ReadingPage, ChapterImageAndBookmarkStandOutsideTheText) {
  const StateDef* plain = readingState("reading");
  const StateDef* chapter = readingState("chapter-start");
  const StateDef* image = readingState("image");
  const StateDef* bookmarked = readingState("bookmarked");
  ASSERT_NE(plain, nullptr);
  ASSERT_NE(chapter, nullptr);
  ASSERT_NE(image, nullptr);
  ASSERT_NE(bookmarked, nullptr);

  Scene base;
  openFrame(base, *plain, fui::InputSnapshot{});
  base.frame->finish();
  const fui::Rect page = base.record.textRects.at(0);

  Scene headed;
  openFrame(headed, *chapter, fui::InputSnapshot{});
  headed.frame->finish();
  const fui::Rect under = headed.record.textRects.at(0);
  EXPECT_GT(under.y, page.y);
  bool found = false;
  for (const dink::ui::RecordedLabel& label : headed.record.labels) {
    if (label.text != "Down the Rabbit-Hole" || label.rect.y >= under.y) continue;
    found = true;
    EXPECT_LE(label.rect.y + label.rect.height, under.y);
  }
  EXPECT_TRUE(found);

  Scene pictured;
  openFrame(pictured, *image, fui::InputSnapshot{});
  pictured.frame->finish();
  ASSERT_EQ(pictured.record.imageRects.size(), 1u);
  const fui::Rect picture = pictured.record.imageRects[0];
  EXPECT_GE(picture.x, page.x);
  EXPECT_LE(picture.x + picture.width, page.x + page.width);
  EXPECT_LE(picture.y + picture.height, pictured.record.textRects.at(0).y);

  // The mark stands in the corner over the page's margin.
  Scene marked;
  openFrame(marked, *bookmarked, fui::InputSnapshot{});
  marked.frame->finish();
  const fui::Rect corner{static_cast<int16_t>(kPortraitWidth - tokens::kReaderMarginDefault), 0,
                         tokens::kReaderMarginDefault, tokens::kReaderMarginDefault};
  EXPECT_EQ(base.ink(corner), 0u);
  EXPECT_GT(marked.ink(corner), 0u);
}

TEST(ReadingPage, LoadingOffersCancel) {
  const StateDef* loading = readingState("loading");
  ASSERT_NE(loading, nullptr);
  Scene scene;
  openFrame(scene, *loading, fui::InputSnapshot{});
  scene.frame->finish();
  EXPECT_TRUE(scene.record.textRects.empty());
  const std::vector<fui::Rect> cancel = hitsOf(scene.record, Action::CancelOpen);
  ASSERT_EQ(cancel.size(), 1u);
  ASSERT_EQ(scene.record.targets.size(), 1u);

  openFrame(scene, *loading, releasedAt(cancel[0]));
  const fui::ActionEvent raised = scene.frame->finish();
  EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::CancelOpen));
}

TEST(ReadingPage, ErrorLeadsBackToTheLibrary) {
  const StateDef* error = readingState("error");
  ASSERT_NE(error, nullptr);
  Scene scene;
  openFrame(scene, *error, fui::InputSnapshot{});
  scene.frame->finish();
  EXPECT_TRUE(scene.record.textRects.empty());
  const std::vector<fui::Rect> back = hitsOf(scene.record, Action::OpenLibrary);
  ASSERT_EQ(back.size(), 1u);

  openFrame(scene, *error, releasedAt(back[0]));
  const fui::ActionEvent raised = scene.frame->finish();
  EXPECT_EQ(raised.action, static_cast<fui::ActionId>(Action::OpenLibrary));
}

TEST(ReadingPage, LandscapeIs1216By684) {
  const BoardDef* board = readingBoard();
  ASSERT_NE(board, nullptr);
  for (uint16_t s = 0; s < board->stateCount; ++s) {
    const StateDef& state = board->states[s];
    for (const Theme theme : {Theme::Light, Theme::Night}) {
      const RenderResult wide = dink::sim::render(*board, state, theme, Lang::En, true);
      EXPECT_EQ(wide.image.width, kPortraitHeight) << state.name;
      EXPECT_EQ(wide.image.height, kPortraitWidth) << state.name;
      const RenderResult tall = dink::sim::render(*board, state, theme, Lang::En, false);
      EXPECT_EQ(tall.image.width, kPortraitWidth) << state.name;
      EXPECT_EQ(tall.image.height, kPortraitHeight) << state.name;
    }
  }
}
