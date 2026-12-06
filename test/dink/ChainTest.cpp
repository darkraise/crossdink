#include <gtest/gtest.h>

#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "Frames.h"
#include "Png.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Toolkit.h"

namespace {

using dink::ffont::FtFont;
namespace fui = dink::fui;

constexpr char kSoDo[] = "S\xE1\xBB\x91 \xC4\x90\xE1\xBB\x8F";
constexpr uint8_t kThreshold = 128;
constexpr uint16_t kCaptionPx = 26;
constexpr uint16_t kHeadingPx = 56;
constexpr uint16_t kReadingPx = 44;
// Taken from the first Windows run; the early CI run proves it on ubuntu-latest.
constexpr uint64_t kSoDoHash = 0x0b780f95547709e8ull;

std::vector<uint8_t> fontBytes(const char* name) {
  std::ifstream file(std::string(DINK_REPO_ROOT) + "/src/dink/assets/fonts/" + name, std::ios::binary);
  return std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

void drawLine(dink::sim::Frames& frames, fui::FontId slot, FtFont& font, fui::RuntimeGlyphSource& source,
              uint16_t sizePx, int16_t y) {
  const int16_t lineHeight = font.lineHeight(sizePx);
  frames.target().setFont(slot, source, sizePx, lineHeight, font.ascent(sizePx));
  fui::TextStyle style;
  style.font = slot;
  frames.target().text(fui::Rect{32, y, 620, lineHeight}, kSoDo, style);
}

dink::sim::Image renderSoDo() {
  const std::vector<uint8_t> bytes = fontBytes("Bitter-wght.ttf");
  FtFont caption;
  FtFont heading;
  EXPECT_TRUE(caption.init(bytes.data(), static_cast<uint32_t>(bytes.size()), kCaptionPx, dink::tokens::kSansWeight));
  EXPECT_TRUE(heading.init(bytes.data(), static_cast<uint32_t>(bytes.size()), kHeadingPx, dink::tokens::kSansWeight));
  dink::ui::ThresholdGlyphSource captionSource(caption, kThreshold);
  dink::ui::ThresholdGlyphSource headingSource(heading, kThreshold);

  dink::sim::Frames frames;
  frames.setOrientation(fui::Orientation::Portrait);
  drawLine(frames, 0, caption, captionSource, kCaptionPx, 32);
  drawLine(frames, 1, heading, headingSource, kHeadingPx, 96);
  return frames.toImage();
}

}  // namespace

TEST(Chain, FramesMapPortraitToNative) {
  dink::sim::Frames frames;
  frames.setOrientation(fui::Orientation::Portrait);
  frames.target().fill(fui::Rect{0, 0, 1, 1}, fui::Paint::solid(fui::Color::Black));
  frames.target().fill(fui::Rect{683, 1215, 1, 1}, fui::Paint::solid(fui::Color::Black));

  EXPECT_EQ(frames.level(0, 0), 15);
  EXPECT_EQ(frames.level(683, 1215), 15);
  EXPECT_EQ(frames.level(1, 1), 0);

  const dink::sim::Image image = frames.toImage();
  ASSERT_EQ(image.width, 684);
  ASSERT_EQ(image.height, 1216);
  ASSERT_EQ(image.levels.size(), 684u * 1216u);
  EXPECT_EQ(image.levels.front(), 15);
  EXPECT_EQ(image.levels.back(), 15);
  EXPECT_EQ(image.levels[684 + 1], 0);
}

TEST(Chain, SoDoIsSolidInkAndStable) {
  const dink::sim::Image first = renderSoDo();
  const dink::sim::Image second = renderSoDo();

  size_t ink = 0;
  for (const uint8_t level : first.levels) {
    ASSERT_TRUE(level == 0 || level == 15) << "level " << static_cast<int>(level);
    if (level == 15) ++ink;
  }
  EXPECT_GT(ink, 0u);

  ASSERT_TRUE(dink::sim::writePng("so-do.png", first));
  const uint64_t firstHash = dink::sim::fnv1a64(first);
  std::printf("so-do hash: 0x%016" PRIx64 "\n", firstHash);
  EXPECT_EQ(firstHash, dink::sim::fnv1a64(second));
  EXPECT_EQ(firstHash, kSoDoHash);
}

TEST(Chain, ThresholdCutsGlyphsAboveTheToolkitScratch) {
  constexpr uint16_t kLargePx = 160;
  const std::vector<uint8_t> bytes = fontBytes("Bitter-wght.ttf");
  FtFont large;
  ASSERT_TRUE(large.init(bytes.data(), static_cast<uint32_t>(bytes.size()), kLargePx, dink::tokens::kSansWeight));
  dink::ui::ThresholdGlyphSource source(large, kThreshold);

  fui::RuntimeGlyphSource::Glyph glyph{};
  ASSERT_TRUE(source.glyph('M', kLargePx, &glyph));
  const size_t count = static_cast<size_t>(glyph.width) * glyph.height;
  ASSERT_GT(count, 64u * 64u);
  size_t solid = 0;
  for (size_t i = 0; i < count; ++i) {
    ASSERT_TRUE(glyph.coverage[i] == 0 || glyph.coverage[i] == 255)
        << "coverage " << static_cast<int>(glyph.coverage[i]);
    if (glyph.coverage[i] == 255) ++solid;
  }
  EXPECT_GT(solid, 0u);
}

TEST(Chain, CoverageSourceGivesGrayLevels) {
  const std::vector<uint8_t> bytes = fontBytes("Literata-Regular.ttf");
  FtFont reading;
  ASSERT_TRUE(reading.init(bytes.data(), static_cast<uint32_t>(bytes.size()), kReadingPx));
  dink::ui::CoverageGlyphSource source(reading);

  dink::sim::Frames frames;
  frames.setOrientation(fui::Orientation::Portrait);
  drawLine(frames, 0, reading, source, kReadingPx, 32);

  size_t gray = 0;
  for (const uint8_t level : frames.toImage().levels) {
    if (level >= 1 && level <= 14) ++gray;
  }
  EXPECT_GT(gray, 0u);
}
