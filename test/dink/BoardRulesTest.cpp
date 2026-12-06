#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "catalogue/Catalogue.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Record.h"
#include "support/Boards.h"

// The rules every board must pass, swept over the whole catalogue. A state
// flagged as a negative fixture is left out of the sweeps and must fail.

namespace {

using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::sim::Image;
using dink::sim::RenderResult;
using dink::ui::Lang;
using dink::ui::Record;
using dink::ui::RecordedTarget;
using dink::ui::Theme;

constexpr uint8_t kPaper = 0;
constexpr uint8_t kInk = 15;

bool isNegative(const StateDef& state) { return (state.flags & dink::boards::kNegativeFixture) != 0; }

// One flag per pixel: set where a rectangle of `rects` covers it.
std::vector<uint8_t> coverage(const Image& image, const std::vector<dink::fui::Rect>& rects) {
  std::vector<uint8_t> covered(image.levels.size(), 0);
  for (const dink::fui::Rect& rect : rects) {
    const int right = std::min<int>(rect.x + rect.width, image.width);
    const int bottom = std::min<int>(rect.y + rect.height, image.height);
    for (int y = std::max<int>(rect.y, 0); y < bottom; ++y) {
      for (int x = std::max<int>(rect.x, 0); x < right; ++x) covered[static_cast<size_t>(y) * image.width + x] = 1;
    }
  }
  return covered;
}

size_t grayChromePixels(const RenderResult& shot) {
  std::vector<dink::fui::Rect> gray = shot.record.imageRects;
  gray.insert(gray.end(), shot.record.textRects.begin(), shot.record.textRects.end());
  const std::vector<uint8_t> covered = coverage(shot.image, gray);
  size_t count = 0;
  for (size_t i = 0; i < shot.image.levels.size(); ++i) {
    if (covered[i] == 0 && shot.image.levels[i] != kPaper && shot.image.levels[i] != kInk) ++count;
  }
  return count;
}

size_t imagePixelsThatDiffer(const RenderResult& light, const RenderResult& night) {
  const std::vector<uint8_t> covered = coverage(light.image, light.record.imageRects);
  size_t count = 0;
  for (size_t i = 0; i < light.image.levels.size(); ++i) {
    if (covered[i] != 0 && light.image.levels[i] != night.image.levels[i]) ++count;
  }
  return count;
}

// How far apart two rectangles are along the axis that separates them most;
// 0 when they touch or overlap.
int gapBetween(const dink::fui::Rect& a, const dink::fui::Rect& b) {
  const int dx = std::max({0, a.x - (b.x + b.width), b.x - (a.x + a.width)});
  const int dy = std::max({0, a.y - (b.y + b.height), b.y - (a.y + a.height)});
  return std::max(dx, dy);
}

// One failure per target that is too small or too close to another.
size_t ergonomicsFailures(const Record& record) {
  size_t failures = 0;
  for (size_t i = 0; i < record.targets.size(); ++i) {
    const RecordedTarget& target = record.targets[i];
    bool failed = false;
    if (target.key) {
      failed = target.hit.width < dink::tokens::kKeyMinWidth || target.hit.height < dink::tokens::kTouchTarget;
    } else {
      failed = target.hit.width < dink::tokens::kTouchTarget || target.hit.height < dink::tokens::kTouchTarget;
      for (size_t j = 0; j < record.targets.size() && !failed; ++j) {
        const RecordedTarget& other = record.targets[j];
        if (j == i || other.layer != target.layer) continue;
        failed = gapBetween(target.hit, other.hit) < dink::tokens::kTargetGap;
      }
    }
    if (failed) ++failures;
  }
  return failures;
}

size_t truncationFailures(const Record& record) { return record.truncatedLabels.size(); }

const StateDef* probeState(const char* name) {
  const BoardDef* probe = dink::test::findBoard("probe");
  return probe == nullptr ? nullptr : dink::test::findState(*probe, name);
}

}  // namespace

TEST(BoardRules, ChromeIsOneBit) {
  // A board image is smoothed, so the rule is held on its twin: the same
  // state drawn with smoothing off, which must be solid and laid out alike.
  size_t swept = 0;
  dink::test::forEachShownState([&](const BoardDef& board, const StateDef& state, bool landscape) {
    if (isNegative(state)) return;
    for (const Lang lang : {Lang::En, Lang::Vi}) {
      if (lang == Lang::Vi && !dink::boards::hasVietnameseImage(state)) continue;
      const std::string name = dink::test::nameOf(board, state) + (lang == Lang::Vi ? " vi" : " en");
      const RenderResult light = dink::sim::render(board, state, Theme::Light, lang, landscape);
      const RenderResult night = dink::sim::render(board, state, Theme::Night, lang, landscape);
      ASSERT_FALSE(light.image.levels.empty()) << name;
      ASSERT_EQ(light.image.levels.size(), night.image.levels.size()) << name;
      EXPECT_EQ(imagePixelsThatDiffer(light, night), 0u) << name;

      const Theme themes[] = {Theme::Light, Theme::Night};
      const RenderResult* smoothed[] = {&light, &night};
      for (size_t i = 0; i < 2; ++i) {
        const RenderResult solid = dink::sim::render(board, state, themes[i], lang, landscape, false);
        EXPECT_EQ(grayChromePixels(solid), 0u) << name << (i == 0 ? " light" : " night");
        EXPECT_EQ(dink::ui::toJson(solid.record), dink::ui::toJson(smoothed[i]->record)) << name;
      }
      ++swept;
    }
  });
  EXPECT_GT(swept, 0u);
}

TEST(BoardRules, ProbeHoldsGrayOnlyWhereItIsRecorded) {
  // The sweep above proves nothing on a board with no gray pixel at all.
  const BoardDef* probe = dink::test::findBoard("probe");
  const StateDef* plain = probeState("default");
  ASSERT_NE(plain, nullptr);
  const RenderResult shot = dink::sim::render(*probe, *plain, Theme::Light, Lang::En, false, false);
  ASSERT_EQ(shot.record.imageRects.size(), 1u);
  ASSERT_EQ(shot.record.textRects.size(), 1u);
  size_t gray = 0;
  for (const uint8_t level : shot.image.levels) {
    if (level != kPaper && level != kInk) ++gray;
  }
  EXPECT_GT(gray, 0u);

  Record none;
  RenderResult unrecorded = shot;
  unrecorded.record = none;
  EXPECT_EQ(grayChromePixels(unrecorded), gray);
}

TEST(BoardRules, TargetsMeetTheErgonomics) {
  dink::test::forEachShownState([&](const BoardDef& board, const StateDef& state, bool landscape) {
    if (isNegative(state)) return;
    for (const Lang lang : {Lang::En, Lang::Vi}) {
      const RenderResult shot = dink::sim::render(board, state, Theme::Light, lang, landscape);
      ASSERT_FALSE(shot.image.levels.empty()) << dink::test::nameOf(board, state);
      EXPECT_EQ(ergonomicsFailures(shot.record), 0u) << dink::test::nameOf(board, state);
      EXPECT_EQ(shot.record.droppedTargets, 0) << dink::test::nameOf(board, state);
    }
  });

  const BoardDef* probe = dink::test::findBoard("probe");
  const StateDef* tooSmall = probeState("too-small");
  ASSERT_NE(tooSmall, nullptr);
  ASSERT_TRUE(isNegative(*tooSmall));
  const RenderResult shot = dink::sim::render(*probe, *tooSmall, Theme::Light, Lang::En, false);
  EXPECT_EQ(ergonomicsFailures(shot.record), 1u);
}

TEST(BoardRules, ErgonomicsCountsSizeAndSpacing) {
  const auto target = [](int16_t x, int16_t y, int16_t width, int16_t height, uint8_t layer, bool key) {
    RecordedTarget entry;
    entry.hit = dink::fui::Rect{x, y, width, height};
    entry.action = 1;
    entry.layer = layer;
    entry.key = key;
    return entry;
  };
  Record apart;
  apart.targets = {target(0, 0, 104, 104, 0, false), target(120, 0, 104, 104, 0, false)};
  EXPECT_EQ(ergonomicsFailures(apart), 0u);

  Record close;
  close.targets = {target(0, 0, 104, 104, 0, false), target(119, 0, 104, 104, 0, false)};
  EXPECT_EQ(ergonomicsFailures(close), 2u);

  Record layered;
  layered.targets = {target(0, 0, 104, 104, 0, false), target(50, 50, 104, 104, 1, false)};
  EXPECT_EQ(ergonomicsFailures(layered), 0u);

  Record narrow;
  narrow.targets = {target(0, 0, 103, 104, 0, false), target(0, 200, 104, 103, 0, false)};
  EXPECT_EQ(ergonomicsFailures(narrow), 2u);

  // Keys stand side by side: only their own size is checked.
  Record keys;
  keys.targets = {target(0, 0, 64, 104, 0, true), target(64, 0, 64, 104, 0, true), target(128, 0, 63, 104, 0, true),
                  target(192, 0, 64, 103, 0, true)};
  EXPECT_EQ(ergonomicsFailures(keys), 2u);
}

TEST(BoardRules, NoFixedLabelIsTruncated) {
  dink::test::forEachShownState([&](const BoardDef& board, const StateDef& state, bool landscape) {
    if (isNegative(state)) return;
    for (const Lang lang : {Lang::En, Lang::Vi}) {
      const RenderResult shot = dink::sim::render(board, state, Theme::Light, lang, landscape);
      ASSERT_FALSE(shot.image.levels.empty()) << dink::test::nameOf(board, state);
      EXPECT_EQ(truncationFailures(shot.record), 0u) << dink::test::nameOf(board, state);
    }
  });

  const BoardDef* probe = dink::test::findBoard("probe");
  const StateDef* truncated = probeState("truncated");
  ASSERT_NE(truncated, nullptr);
  ASSERT_TRUE(isNegative(*truncated));
  const RenderResult shot = dink::sim::render(*probe, *truncated, Theme::Light, Lang::En, false);
  EXPECT_EQ(truncationFailures(shot.record), 1u);
}

TEST(BoardRules, EveryNegativeFixtureFailsARule) {
  dink::test::forEachShownState([&](const BoardDef& board, const StateDef& state, bool landscape) {
    if (!isNegative(state)) return;
    const RenderResult shot = dink::sim::render(board, state, Theme::Light, Lang::En, landscape);
    EXPECT_GT(ergonomicsFailures(shot.record) + truncationFailures(shot.record), 0u)
        << dink::test::nameOf(board, state);
  });
}

TEST(BoardRules, ListsPageAndNeverScroll) {
  dink::test::forEachShownState([&](const BoardDef& board, const StateDef& state, bool landscape) {
    if (isNegative(state)) return;
    for (const Lang lang : {Lang::En, Lang::Vi}) {
      const RenderResult shot = dink::sim::render(board, state, Theme::Light, lang, landscape);
      const std::string name = dink::test::nameOf(board, state);
      ASSERT_FALSE(shot.image.levels.empty()) << name;
      EXPECT_FALSE(shot.record.scrollIndicator) << name;
      if ((state.flags & dink::boards::kPagedList) != 0) {
        EXPECT_TRUE(shot.record.pager) << name;
      }
    }
  });
}
