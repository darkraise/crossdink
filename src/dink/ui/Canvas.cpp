#include "Canvas.h"

#include <cstddef>
#include <string>
#include <vector>

#include "GrayFrame.h"

namespace dink::ui {

namespace {

constexpr uint8_t kBayerSide = 4;
constexpr uint8_t kBayer[kBayerSide][kBayerSide] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
constexpr uint8_t kLevelMask = GrayFrame::kLevelMask;
constexpr uint8_t kNibbleBits = GrayFrame::kNibbleBits;

// Level 0 is never ink and level 15 always is; each level between inks its
// share of the 16 cells.
bool inkAt(uint8_t level, int16_t x, int16_t y) {
  const uint8_t cell = kBayer[y % kBayerSide][x % kBayerSide];
  return level * 17 > cell * 16 + 8;
}

uint8_t levelAt(const GrayImage& image, uint16_t x, uint16_t y) {
  const size_t rowBytes = (static_cast<size_t>(image.width) + 1) / 2;
  const uint8_t byte = image.levels[y * rowBytes + x / 2];
  return (x % 2 == 0) ? static_cast<uint8_t>(byte >> kNibbleBits) : static_cast<uint8_t>(byte & kLevelMask);
}

int16_t larger(int16_t a, int16_t b) { return a > b ? a : b; }
int16_t smaller(int16_t a, int16_t b) { return a < b ? a : b; }

// Replaces each rectangle with the parts of it that `cut` leaves: the bands
// above and below the overlap, then the pieces left and right of it.
void cutOut(std::vector<fui::Rect>& rects, fui::Rect cut) {
  std::vector<fui::Rect> kept;
  for (const fui::Rect& whole : rects) {
    const int16_t left = larger(whole.x, cut.x);
    const int16_t right = smaller(whole.right(), cut.right());
    const int16_t top = larger(whole.y, cut.y);
    const int16_t bottom = smaller(whole.bottom(), cut.bottom());
    if (left >= right || top >= bottom) {
      kept.push_back(whole);
      continue;
    }
    const auto keep = [&kept](int16_t x, int16_t y, int16_t toX, int16_t toY) {
      if (toX > x && toY > y)
        kept.push_back(fui::Rect{x, y, static_cast<int16_t>(toX - x), static_cast<int16_t>(toY - y)});
    };
    keep(whole.x, whole.y, whole.right(), top);
    keep(whole.x, bottom, whole.right(), whole.bottom());
    keep(whole.x, top, left, bottom);
    keep(right, top, whole.right(), bottom);
  }
  rects.swap(kept);
}

}  // namespace

Canvas::Canvas(const CanvasInit& init)
    : display_(*init.display),
      smooth_(*init.display, init.orientation, init.gray4, init.fonts != nullptr && init.fonts->smooth),
      inverted_(smooth_),
      orientation_(init.orientation),
      theme_(init.theme),
      lang_(init.lang),
      record_(init.record),
      fonts_(init.fonts),
      gray4_(init.gray4) {
  display_.setOrientation(orientation_);
  const fui::Rect screen{0, 0, display_.logicalWidth(), display_.logicalHeight()};
  target().fill(screen, fui::Paint::solid(fui::Color::White));
}

fui::DrawTarget& Canvas::target() {
  if (theme_ == Theme::Night) return inverted_;
  return smooth_;
}

void Canvas::image(fui::Rect rect, const GrayImage& image) {
  const fui::Rect clip = display_.clipRect();
  const int16_t screenWidth = display_.logicalWidth();
  const int16_t screenHeight = display_.logicalHeight();
  for (uint16_t iy = 0; iy < image.height && iy < rect.height; ++iy) {
    const int16_t y = static_cast<int16_t>(rect.y + iy);
    if (y < 0 || y >= screenHeight) continue;
    for (uint16_t ix = 0; ix < image.width && ix < rect.width; ++ix) {
      const int16_t x = static_cast<int16_t>(rect.x + ix);
      if (x < 0 || x >= screenWidth || !clip.contains(x, y)) continue;
      const uint8_t level = levelAt(image, ix, iy);
      const fui::Color dot = inkAt(level, x, y) ? fui::Color::Black : fui::Color::White;
      display_.fill(fui::Rect{x, y, 1, 1}, fui::Paint::solid(dot));
#if FREEINK_UI_GRAY16
      // After the dot: the display target writes its own level for it.
      if (gray4_ != nullptr) GrayFrame{gray4_, orientation_, screenWidth, screenHeight}.setLevel(x, y, level);
#endif
    }
  }
  if (record_ != nullptr) record_->imageRects.push_back(rect);
}

void Canvas::cover(fui::Rect rect) {
  target().fill(rect, fui::Paint::solid(fui::Color::White));
  if (record_ == nullptr) return;
  cutOut(record_->imageRects, rect);
  cutOut(record_->textRects, rect);
}

void Canvas::readingText(fui::Rect block, const ReadingLine* lines, uint16_t lineCount, const ReadingStyle& style) {
  const int16_t ascent = lendReadingFont(display_, *fonts_, style.sizePx);
  fui::TextStyle textStyle;
  textStyle.font = fonts_->readingSlot;
  const int16_t lineHeight = display_.lineHeight(textStyle.font);
  const fui::Rect clip = display_.clipRect();
  display_.setClipRect(block);

  std::string word;
  for (uint16_t i = 0; i < lineCount; ++i) {
    const ReadingLine& line = lines[i];
    for (uint8_t w = 0; w < line.wordCount; ++w) {
      word.assign(line.words[w].utf8, line.words[w].bytes);
      const int16_t width = display_.measureText(textStyle.font, word.c_str(), textStyle).width;
      const fui::Rect at{line.words[w].x, static_cast<int16_t>(line.baselineY - ascent), width, lineHeight};
      target().text(at, word.c_str(), textStyle);
    }
  }

  display_.setClipRect(clip);
  restoreChromeFont(display_, *fonts_);
  if (record_ != nullptr) record_->textRects.push_back(block);
}

}  // namespace dink::ui
