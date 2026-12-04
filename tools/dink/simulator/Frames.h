#pragma once

#include <cstdint>
#include <vector>

#include "Png.h"
#include "dink/ui/Toolkit.h"

namespace dink::sim {

// The two frames the panel driver takes, in the panel's native layout, with a
// toolkit target drawing into both. Coordinates passed in are logical.
class Frames {
 public:
  static constexpr int16_t kPanelWidth = 1216;
  static constexpr int16_t kPanelHeight = 684;
  // 1 bit per pixel, MSB first, a set bit is white.
  static constexpr int16_t kMonoRowBytes = kPanelWidth / 8;
  // 4 bits per pixel, the left pixel in the high nibble, 0 is white and 15 the darkest.
  static constexpr int16_t kGrayRowBytes = kPanelWidth / 2;

  Frames();
  Frames(const Frames&) = delete;
  Frames& operator=(const Frames&) = delete;

  fui::DisplayTarget& target() { return target_; }
  uint8_t* gray4() { return gray_.data(); }
  void setOrientation(fui::Orientation orientation);

  int16_t width() const;
  int16_t height() const;
  uint8_t level(int16_t x, int16_t y) const;
  Image toImage() const;

 private:
  std::vector<uint8_t> mono_;
  std::vector<uint8_t> gray_;
  fui::Orientation orientation_ = fui::Orientation::Portrait;
  fui::DisplayTarget target_;
};

}  // namespace dink::sim
