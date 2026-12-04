#include "Smooth.h"

#include "GrayFrame.h"

namespace dink::ui {

namespace {

// A pixel is sampled at a grid of points, each a full step of coverage.
constexpr int kGrid = 4;
constexpr uint8_t kSamples = kGrid * kGrid;
constexpr uint8_t kHalf = kSamples / 2;
// Distances are counted in parts of a pixel fine enough to hold the centre
// of a sample.
constexpr int kParts = 2 * kGrid;
constexpr uint8_t kInkLevel = 15;

int16_t smallest(int16_t a, int16_t b, int16_t c) {
  const int16_t ab = a < b ? a : b;
  return ab < c ? ab : c;
}

// How many samples of the pixel `across`, `down` from the outside corner of a
// square of side `side` lie within `radius` of the square's inside corner.
uint8_t samplesWithin(int16_t across, int16_t down, int16_t side, int16_t radius) {
  if (radius <= 0) return 0;
  const int32_t centre = static_cast<int32_t>(side) * kParts;
  const int32_t limit = static_cast<int32_t>(radius) * kParts * radius * kParts;
  uint8_t inside = 0;
  for (int a = 0; a < kGrid; ++a) {
    const int32_t dx = centre - (across * kParts + 1 + 2 * a);
    for (int b = 0; b < kGrid; ++b) {
      const int32_t dy = centre - (down * kParts + 1 + 2 * b);
      if (dx * dx + dy * dy <= limit) ++inside;
    }
  }
  return inside;
}

}  // namespace

bool SmoothTarget::smooths(fui::Paint paint, uint8_t radius) const {
  if (!enabled_ || radius == 0 || paint.kind != fui::PaintKind::Solid) return false;
  return paint.color == fui::Color::Black || paint.color == fui::Color::White;
}

void SmoothTarget::blend(int16_t x, int16_t y, fui::Paint paint, uint8_t samples) {
  if (samples == 0) return;
  if (x < 0 || y < 0 || x >= display_.logicalWidth() || y >= display_.logicalHeight()) return;
  if (!display_.clipRect().contains(x, y)) return;
  const fui::Rect dot{x, y, 1, 1};
#if FREEINK_UI_GRAY16
  if (gray4_ != nullptr) {
    GrayFrame frame{gray4_, orientation_, display_.logicalWidth(), display_.logicalHeight()};
    const int under = frame.level(x, y);
    const int over = paint.color == fui::Color::Black ? kInkLevel : 0;
    const int level = (under * kSamples + (over - under) * samples + kHalf) / kSamples;
    // The dot goes first: the display target writes its own level for it.
    if (samples >= kHalf) display_.fill(dot, paint);
    frame.setLevel(x, y, static_cast<uint8_t>(level));
    return;
  }
#endif
  if (samples >= kHalf) display_.fill(dot, paint);
}

void SmoothTarget::corner(fui::Rect square, bool left, bool top, int16_t inner, fui::Paint paint) {
  const int16_t side = square.width;
  for (int16_t down = 0; down < side; ++down) {
    for (int16_t across = 0; across < side; ++across) {
      const uint8_t samples =
          static_cast<uint8_t>(samplesWithin(across, down, side, side) - samplesWithin(across, down, side, inner));
      const int16_t x = static_cast<int16_t>(left ? square.x + across : square.right() - 1 - across);
      const int16_t y = static_cast<int16_t>(top ? square.y + down : square.bottom() - 1 - down);
      blend(x, y, paint, samples);
    }
  }
}

void SmoothTarget::fill(fui::Rect rect, fui::Paint paint, uint8_t radius, uint8_t corners) {
  if (!smooths(paint, radius)) {
    display_.fill(rect, paint, radius, corners);
    return;
  }
  const int16_t r = smallest(radius, static_cast<int16_t>(rect.width / 2), static_cast<int16_t>(rect.height / 2));
  const int16_t across = static_cast<int16_t>(rect.width - 2 * r);
  display_.fill(
      fui::Rect{rect.x, static_cast<int16_t>(rect.y + r), rect.width, static_cast<int16_t>(rect.height - 2 * r)},
      paint);
  display_.fill(fui::Rect{static_cast<int16_t>(rect.x + r), rect.y, across, r}, paint);
  display_.fill(fui::Rect{static_cast<int16_t>(rect.x + r), static_cast<int16_t>(rect.bottom() - r), across, r}, paint);

  const struct {
    uint8_t bit;
    bool left;
    bool top;
  } each[] = {{fui::CornerTopLeft, true, true},
              {fui::CornerTopRight, false, true},
              {fui::CornerBottomLeft, true, false},
              {fui::CornerBottomRight, false, false}};
  for (const auto& one : each) {
    const fui::Rect square{static_cast<int16_t>(one.left ? rect.x : rect.right() - r),
                           static_cast<int16_t>(one.top ? rect.y : rect.bottom() - r), r, r};
    if ((corners & one.bit) != 0) {
      corner(square, one.left, one.top, 0, paint);
    } else {
      display_.fill(square, paint);
    }
  }
}

void SmoothTarget::stroke(fui::Rect rect, fui::Paint paint, uint8_t width, uint8_t radius, uint8_t corners) {
  if (!smooths(paint, radius) || width == 0) {
    display_.stroke(rect, paint, width, radius, corners);
    return;
  }
  const int16_t r = smallest(radius, static_cast<int16_t>(rect.width / 2), static_cast<int16_t>(rect.height / 2));
  const int16_t w = smallest(width, static_cast<int16_t>(rect.width / 2), static_cast<int16_t>(rect.height / 2));
  const int16_t across = static_cast<int16_t>(rect.width - 2 * r);
  const int16_t down = static_cast<int16_t>(rect.height - 2 * r);
  display_.fill(fui::Rect{static_cast<int16_t>(rect.x + r), rect.y, across, w}, paint);
  display_.fill(fui::Rect{static_cast<int16_t>(rect.x + r), static_cast<int16_t>(rect.bottom() - w), across, w}, paint);
  display_.fill(fui::Rect{rect.x, static_cast<int16_t>(rect.y + r), w, down}, paint);
  display_.fill(fui::Rect{static_cast<int16_t>(rect.right() - w), static_cast<int16_t>(rect.y + r), w, down}, paint);

  const struct {
    uint8_t bit;
    bool left;
    bool top;
  } each[] = {{fui::CornerTopLeft, true, true},
              {fui::CornerTopRight, false, true},
              {fui::CornerBottomLeft, true, false},
              {fui::CornerBottomRight, false, false}};
  for (const auto& one : each) {
    const fui::Rect square{static_cast<int16_t>(one.left ? rect.x : rect.right() - r),
                           static_cast<int16_t>(one.top ? rect.y : rect.bottom() - r), r, r};
    if ((corners & one.bit) != 0) {
      corner(square, one.left, one.top, static_cast<int16_t>(r - w), paint);
      continue;
    }
    // A square corner: the two arms of the outline, each as wide as it.
    const int16_t arm = w < r ? w : r;
    display_.fill(fui::Rect{square.x, static_cast<int16_t>(one.top ? square.y : square.bottom() - arm), r, arm}, paint);
    display_.fill(fui::Rect{static_cast<int16_t>(one.left ? square.x : square.right() - arm), square.y, arm, r}, paint);
  }
}

}  // namespace dink::ui
