#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "FontLoader.h"
#include "Frames.h"
#include "Png.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Record.h"
#include "dink/ui/Toolkit.h"

namespace {

namespace fui = dink::fui;
namespace tokens = dink::tokens;
using dink::ui::Canvas;
using dink::ui::FontRole;
using dink::ui::Theme;

constexpr char kThuVien[] = "Th\xC6\xB0 vi\xE1\xBB\x87n";
constexpr char kSo[] = "S\xE1\xBB\x91";
constexpr char kDo[] = "\xC4\x90\xE1\xBB\x8F";
constexpr char kCjk[] = "\xE4\xB8\xAD";
constexpr char kCyrillic[] = "\xD1\x8F";
constexpr char kEmoji[] = "\xF0\x9F\x98\x80";

const dink::sim::LoadedFonts& loadedFonts() {
  static const dink::sim::LoadedFonts* fonts = [] {
    auto* loaded = new dink::sim::LoadedFonts;
    std::string missing;
    EXPECT_TRUE(dink::sim::loadFonts(std::string(DINK_REPO_ROOT) + "/src/dink/assets/fonts", loaded, &missing))
        << missing;
    return loaded;
  }();
  return *fonts;
}

struct Scene {
  explicit Scene(Theme theme) {
    frames.setOrientation(fui::Orientation::Portrait);
    dink::ui::FontSet fonts = loadedFonts().set();
    fonts.smooth = false;
    EXPECT_TRUE(dink::ui::bindFonts(frames.target(), fonts, &bindings));
    dink::ui::CanvasInit init{};
    init.display = &frames.target();
    init.orientation = fui::Orientation::Portrait;
    init.theme = theme;
    init.lang = dink::ui::Lang::Vi;
    init.record = &record;
    init.fonts = &bindings;
    init.gray4 = frames.gray4();
    canvas = std::make_unique<Canvas>(init);
  }

  void text(fui::Rect rect, const char* utf8, FontRole role) {
    fui::TextStyle style;
    style.font = dink::ui::fontId(bindings, role);
    canvas->target().text(rect, utf8, style);
  }

  dink::sim::Frames frames;
  dink::ui::FontBindings bindings;
  dink::ui::Record record;
  std::unique_ptr<Canvas> canvas;
};

struct Bounds {
  int16_t left = 0, top = 0, right = -1, bottom = -1;
  size_t ink = 0;
};

Bounds inkBounds(const dink::sim::Frames& frames, fui::Rect within) {
  Bounds bounds;
  for (int16_t y = within.y; y < within.y + within.height; ++y) {
    for (int16_t x = within.x; x < within.x + within.width; ++x) {
      if (frames.level(x, y) == 0) continue;
      if (bounds.ink == 0) bounds = Bounds{x, y, x, y, 0};
      if (x < bounds.left) bounds.left = x;
      if (x > bounds.right) bounds.right = x;
      if (y > bounds.bottom) bounds.bottom = y;
      ++bounds.ink;
    }
  }
  return bounds;
}

bool sameRect(fui::Rect a, fui::Rect b) {
  return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

bool inside(fui::Rect rect, int16_t x, int16_t y) {
  return x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height;
}

void drawSoDo(Scene& scene, fui::Rect block) {
  const dink::ui::ReadingWord words[] = {{kSo, 4, 40}, {kDo, 5, 140}};
  const dink::ui::ReadingLine line{160, words, 2};
  scene.canvas->readingText(block, &line, 1, dink::ui::ReadingStyle{tokens::kReaderTextDefault});
}

}  // namespace

TEST(Canvas, NightInvertsChromeNotImages) {
  const fui::Rect fillRect{20, 20, 10, 10};
  const fui::Rect imageRect{40, 20, 10, 10};
  const std::vector<uint8_t> levels(5 * 10, 0x55);
  const dink::ui::GrayImage image{10, 10, levels.data()};

  for (const Theme theme : {Theme::Light, Theme::Night}) {
    Scene scene(theme);
    scene.canvas->target().fill(fillRect, fui::Paint::solid(fui::Color::Black));
    scene.canvas->image(imageRect, image);

    const uint8_t ink = theme == Theme::Light ? 15 : 0;
    const uint8_t paper = theme == Theme::Light ? 0 : 15;
    for (int16_t y = 0; y < 10; ++y) {
      for (int16_t x = 0; x < 10; ++x) {
        ASSERT_EQ(scene.frames.level(fillRect.x + x, fillRect.y + y), ink);
        ASSERT_EQ(scene.frames.level(imageRect.x + x, imageRect.y + y), 5);
      }
    }
    EXPECT_EQ(scene.frames.level(0, 0), paper);
    EXPECT_EQ(scene.frames.level(19, 20), paper);
    EXPECT_EQ(scene.frames.level(50, 20), paper);
    EXPECT_EQ(scene.frames.level(683, 1215), paper);
  }
}

TEST(Canvas, ImageIsClippedToItsRectangle) {
  const std::vector<uint8_t> levels(5 * 10, 0x99);
  const dink::ui::GrayImage image{10, 10, levels.data()};
  Scene scene(Theme::Light);
  scene.canvas->image(fui::Rect{40, 20, 6, 4}, image);
  scene.canvas->image(fui::Rect{680, 1210, 10, 10}, image);

  EXPECT_EQ(scene.frames.level(45, 23), 9);
  EXPECT_EQ(scene.frames.level(46, 23), 0);
  EXPECT_EQ(scene.frames.level(45, 24), 0);
  EXPECT_EQ(scene.frames.level(683, 1215), 9);
}

TEST(Canvas, ImageIsRecorded) {
  const std::vector<uint8_t> levels(5 * 10, 0x55);
  Scene scene(Theme::Light);
  const fui::Rect imageRect{40, 20, 10, 10};
  scene.canvas->image(imageRect, dink::ui::GrayImage{10, 10, levels.data()});
  ASSERT_EQ(scene.record.imageRects.size(), 1u);
  EXPECT_TRUE(sameRect(scene.record.imageRects[0], imageRect));
  EXPECT_TRUE(scene.record.textRects.empty());

  const fui::Rect block{32, 100, 620, 90};
  drawSoDo(scene, block);
  ASSERT_EQ(scene.record.textRects.size(), 1u);
  EXPECT_TRUE(sameRect(scene.record.textRects[0], block));
}

TEST(Canvas, ChromeTextIsOneBit) {
  Scene scene(Theme::Light);
  const FontRole roles[] = {FontRole::Caption,     FontRole::Body,          FontRole::Title,
                            FontRole::Heading,     FontRole::CaptionStrong, FontRole::BodyStrong,
                            FontRole::TitleStrong, FontRole::HeadingStrong};
  int16_t y = 32;
  for (const FontRole role : roles) {
    const fui::Rect row{32, y, 620, 100};
    scene.text(row, kThuVien, role);
    EXPECT_GT(inkBounds(scene.frames, row).ink, 0u) << "role " << static_cast<int>(role);
    y = static_cast<int16_t>(y + 110);
  }
  const dink::sim::Image image = scene.frames.toImage();
  ASSERT_TRUE(dink::sim::writePng("canvas-roles.png", image));
  for (const uint8_t level : image.levels) {
    ASSERT_TRUE(level == 0 || level == 15) << "level " << static_cast<int>(level);
  }
}

TEST(Canvas, StrongRolesDrawMoreInk) {
  Scene scene(Theme::Light);
  const fui::Rect regular{32, 100, 620, 100};
  const fui::Rect strong{32, 300, 620, 100};
  scene.text(regular, kThuVien, FontRole::Title);
  scene.text(strong, kThuVien, FontRole::TitleStrong);
  EXPECT_GT(inkBounds(scene.frames, strong).ink, inkBounds(scene.frames, regular).ink);
}

TEST(Canvas, ReadingTextKeepsGray) {
  const fui::Rect block{32, 100, 620, 90};
  Scene light(Theme::Light);
  drawSoDo(light, block);
  Scene night(Theme::Night);
  drawSoDo(night, block);

  size_t grayInside = 0;
  size_t belowInkInNight = 0;
  for (int16_t y = 0; y < light.frames.height(); ++y) {
    for (int16_t x = 0; x < light.frames.width(); ++x) {
      const uint8_t level = light.frames.level(x, y);
      const uint8_t nightLevel = night.frames.level(x, y);
      if (!inside(block, x, y)) {
        ASSERT_EQ(level, 0) << x << "," << y;
        ASSERT_EQ(nightLevel, 15) << x << "," << y;
        continue;
      }
      if (level >= 1 && level <= 14) ++grayInside;
      if (level == 0) {
        ASSERT_EQ(nightLevel, 15) << x << "," << y;
      }
      if (nightLevel < 15) ++belowInkInNight;
    }
  }
  EXPECT_GT(grayInside, 0u);
  EXPECT_GT(belowInkInNight, 0u);
  ASSERT_TRUE(dink::sim::writePng("canvas-reading-night.png", night.frames.toImage()));
}

TEST(Canvas, ReadingTextGivesTheSlotBack) {
  Scene before(Theme::Light);
  Scene after(Theme::Light);
  drawSoDo(after, fui::Rect{32, 100, 620, 90});
  const fui::Rect row{32, 400, 620, 100};
  before.text(row, kThuVien, FontRole::HeadingStrong);
  after.text(row, kThuVien, FontRole::HeadingStrong);
  for (int16_t y = row.y; y < row.y + row.height; ++y) {
    for (int16_t x = row.x; x < row.x + row.width; ++x) {
      ASSERT_EQ(before.frames.level(x, y), after.frames.level(x, y)) << x << "," << y;
    }
  }
}

TEST(Canvas, MissingGlyphDrawsABox) {
  Scene scene(Theme::Light);
  const fui::Rect row{32, 100, 300, 100};
  fui::TextStyle style;
  style.font = dink::ui::fontId(scene.bindings, FontRole::Body);
  const int16_t advance = scene.canvas->target().measureText(style.font, kCjk, style).width;
  ASSERT_GT(advance, 4);
  scene.text(row, kCjk, FontRole::Body);

  const Bounds box = inkBounds(scene.frames, fui::Rect{0, 0, 684, 1216});
  ASSERT_GT(box.ink, 0u);
  EXPECT_EQ(box.left, row.x);
  EXPECT_EQ(box.right - box.left + 1, advance);
  for (int16_t x = box.left; x <= box.right; ++x) {
    ASSERT_EQ(scene.frames.level(x, box.top), 15);
    ASSERT_EQ(scene.frames.level(x, box.bottom), 15);
  }
  for (int16_t y = box.top; y <= box.bottom; ++y) {
    ASSERT_EQ(scene.frames.level(box.left, y), 15);
    ASSERT_EQ(scene.frames.level(box.right, y), 15);
  }
  EXPECT_EQ(scene.frames.level((box.left + box.right) / 2, (box.top + box.bottom) / 2), 0);
}

TEST(Canvas, AstralCharacterDrawsTheQuestionMark) {
  Scene emoji(Theme::Light);
  Scene question(Theme::Light);
  const fui::Rect row{32, 100, 300, 100};
  emoji.text(row, kEmoji, FontRole::Body);
  question.text(row, "?", FontRole::Body);
  EXPECT_GT(inkBounds(emoji.frames, row).ink, 0u);
  EXPECT_EQ(dink::sim::fnv1a64(emoji.frames.toImage()), dink::sim::fnv1a64(question.frames.toImage()));
}

TEST(Canvas, ChromeFallsBackToTheOtherFamily) {
  Scene cyrillic(Theme::Light);
  Scene box(Theme::Light);
  const fui::Rect row{32, 100, 300, 100};
  cyrillic.text(row, kCyrillic, FontRole::Body);
  box.text(row, kCjk, FontRole::Body);
  EXPECT_GT(inkBounds(cyrillic.frames, row).ink, 0u);
  EXPECT_NE(dink::sim::fnv1a64(cyrillic.frames.toImage()), dink::sim::fnv1a64(box.frames.toImage()));
  for (const uint8_t level : cyrillic.frames.toImage().levels) ASSERT_TRUE(level == 0 || level == 15);
}

TEST(Canvas, RoleSizes) {
  Scene scene(Theme::Light);
  const FontRole roles[] = {FontRole::Caption, FontRole::Body, FontRole::Title, FontRole::Heading};
  const int16_t sizes[] = {26, 34, 44, 56};
  for (size_t i = 0; i < 4; ++i) {
    const int16_t regular = scene.canvas->target().lineHeight(dink::ui::fontId(scene.bindings, roles[i]));
    EXPECT_GE(regular, sizes[i]);
    EXPECT_EQ(dink::ui::pixelSize(roles[i]), sizes[i]);
  }
  EXPECT_EQ(dink::ui::pixelSize(FontRole::HeadingStrong), tokens::kTextHeading);
}

TEST(FontLoader, NamesTheMissingFile) {
  std::filesystem::create_directories("empty-fonts");
  dink::sim::LoadedFonts fonts;
  std::string missing;
  EXPECT_FALSE(dink::sim::loadFonts("empty-fonts", &fonts, &missing));
  const std::string name = "Bitter-wght.ttf";
  ASSERT_GE(missing.size(), name.size());
  EXPECT_EQ(missing.substr(missing.size() - name.size()), name);
}

TEST(FontLoader, LoadsTheBundledFaces) {
  const dink::ui::FontSet set = loadedFonts().set();
  EXPECT_GT(set.sans.size, 0u);
  EXPECT_GT(set.sansStrong.size, 0u);
  EXPECT_GT(set.serif.size, 0u);
  EXPECT_NE(set.sans.data, nullptr);
}
