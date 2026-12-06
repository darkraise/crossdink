#pragma once

#include <cstdint>

#include "Fonts.h"
#include "Record.h"
#include "Smooth.h"
#include "Toolkit.h"

namespace dink::ui {

enum class Theme : uint8_t { Light, Night };
enum class Lang : uint8_t { En, Vi };

// 4 bits per pixel, high nibble first, each row starting on a byte; 0 is
// white and 15 the darkest level.
struct GrayImage {
  uint16_t width;
  uint16_t height;
  const uint8_t* levels;
};

struct ReadingWord {
  const char* utf8;
  uint16_t bytes;
  int16_t x;
};

// Absolute logical pixels.
struct ReadingLine {
  int16_t baselineY;
  const ReadingWord* words;
  uint8_t wordCount;
};

struct ReadingStyle {
  uint16_t sizePx;
};

struct CanvasInit {
  fui::DisplayTarget* display;
  fui::Orientation orientation;
  Theme theme;
  Lang lang;
  // May be null: nothing is recorded then.
  Record* record;
  const FontBindings* fonts;
  // The 4-bpp frame in the panel's native layout; null where the toolkit is
  // built without its 16-level path.
  uint8_t* gray4;
};

// What a view draws on: the toolkit's draw target in the theme in force, plus
// the two things the toolkit lacks, a 16-level image and reading text. It
// starts a render by clearing the screen to the theme's paper.
class Canvas {
 public:
  explicit Canvas(const CanvasInit& init);

  fui::DrawTarget& target();

  // Drawn at 1:1 and clipped to `rect`; never inverted, so a cover in Night is
  // the same cover on a black page.
  void image(fui::Rect rect, const GrayImage& image);

  // Paints `rect` as paper and takes it out of the recorded image and
  // reading-text rectangles: what an overlay such as a toast stands on.
  void cover(fui::Rect rect);

  void readingText(fui::Rect block, const ReadingLine* lines, uint16_t lineCount, const ReadingStyle& style);

  fui::Rect screen() const { return fui::Rect{0, 0, display_.logicalWidth(), display_.logicalHeight()}; }
  Theme theme() const { return theme_; }
  Lang lang() const { return lang_; }
  Record* record() { return record_; }
  const FontBindings& fonts() const { return *fonts_; }

 private:
  fui::DisplayTarget& display_;
  SmoothTarget smooth_;
  fui::InvertedDrawTarget inverted_;
  fui::Orientation orientation_;
  Theme theme_;
  Lang lang_;
  Record* record_;
  const FontBindings* fonts_;
  uint8_t* gray4_;
};

}  // namespace dink::ui
