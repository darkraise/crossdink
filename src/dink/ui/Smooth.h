#pragma once

#include <cstdint>

#include "Toolkit.h"

namespace dink::ui {

// The display target with the corners of rounded boxes smoothed: the edge of
// a corner is drawn at its coverage, as a gray level in the 16-level frame
// and cut at half in the 1-bit frame. Everything else passes straight
// through, and so does a rounded box when smoothing is off.
class SmoothTarget final : public fui::DrawTarget {
 public:
  SmoothTarget(fui::DisplayTarget& display, fui::Orientation orientation, uint8_t* gray4, bool enabled)
      : display_(display), orientation_(orientation), gray4_(gray4), enabled_(enabled) {}

  fui::Rect clipRect() const override { return display_.clipRect(); }
  bool setClipRect(fui::Rect rect) override { return display_.setClipRect(rect); }
  fui::Size measureText(fui::FontId font, const char* text, fui::TextStyle style) const override {
    return display_.measureText(font, text, style);
  }
  int16_t lineHeight(fui::FontId font) const override { return display_.lineHeight(font); }
  fui::Rect inkBounds(fui::FontId font, const char* text, fui::TextStyle style) const override {
    return display_.inkBounds(font, text, style);
  }
  void fill(fui::Rect rect, fui::Paint paint, uint8_t radius = 0, uint8_t corners = fui::CornersAll) override;
  void stroke(fui::Rect rect, fui::Paint paint, uint8_t width, uint8_t radius = 0,
              uint8_t corners = fui::CornersAll) override;
  void line(fui::Point from, fui::Point to, uint8_t width, fui::Paint paint) override {
    display_.line(from, to, width, paint);
  }
  void triangle(fui::Point a, fui::Point b, fui::Point c, fui::Paint paint) override {
    display_.triangle(a, b, c, paint);
  }
  void text(fui::Rect rect, const char* text, fui::TextStyle style) override { display_.text(rect, text, style); }
  void bitmap(fui::Rect rect, fui::BitmapRef bitmap, fui::BitmapMode mode,
              fui::Paint foreground = fui::Paint::solid(fui::Color::Black),
              fui::Rotation rotation = fui::Rotation::None) override {
    display_.bitmap(rect, bitmap, mode, foreground, rotation);
  }

 private:
  bool smooths(fui::Paint paint, uint8_t radius) const;
  // One corner square of side `outer`, its coverage that of a disc of radius
  // `outer` less a disc of radius `inner` about the square's inside corner.
  void corner(fui::Rect square, bool left, bool top, int16_t inner, fui::Paint paint);
  void blend(int16_t x, int16_t y, fui::Paint paint, uint8_t samples);

  fui::DisplayTarget& display_;
  fui::Orientation orientation_;
  uint8_t* gray4_;
  bool enabled_;
};

}  // namespace dink::ui
