#pragma once

#include <cstddef>
#include <cstdint>

#include "Toolkit.h"

// The 16-level frame as the display target lays it out: 4 bits per pixel in
// the panel's native orientation, high nibble first, 0 white and 15 darkest.

namespace dink::ui {

struct GrayFrame {
  uint8_t* levels;
  fui::Orientation orientation;
  int16_t logicalWidth;
  int16_t logicalHeight;

  // The rotation DisplayTarget applies when it plots a logical pixel.
  size_t index(int16_t x, int16_t y, uint8_t* shift) const {
    const bool portrait =
        orientation == fui::Orientation::Portrait || orientation == fui::Orientation::PortraitInverted;
    const int panelWidth = portrait ? logicalHeight : logicalWidth;
    const int panelHeight = portrait ? logicalWidth : logicalHeight;
    int panelX = x;
    int panelY = y;
    switch (orientation) {
      case fui::Orientation::Portrait:
        panelX = y;
        panelY = panelHeight - 1 - x;
        break;
      case fui::Orientation::PortraitInverted:
        panelX = panelWidth - 1 - y;
        panelY = x;
        break;
      case fui::Orientation::LandscapeClockwise:
        panelX = panelWidth - 1 - x;
        panelY = panelHeight - 1 - y;
        break;
      case fui::Orientation::LandscapeCounterClockwise:
        break;
    }
    *shift = (panelX % 2 == 0) ? kNibbleBits : 0;
    return static_cast<size_t>(panelY) * (panelWidth / 2) + static_cast<size_t>(panelX / 2);
  }

  uint8_t level(int16_t x, int16_t y) const {
    uint8_t shift = 0;
    const size_t at = index(x, y, &shift);
    return static_cast<uint8_t>((levels[at] >> shift) & kLevelMask);
  }

  void setLevel(int16_t x, int16_t y, uint8_t level) {
    uint8_t shift = 0;
    const size_t at = index(x, y, &shift);
    levels[at] = static_cast<uint8_t>((levels[at] & ~(kLevelMask << shift)) | (level << shift));
  }

  static constexpr uint8_t kLevelMask = 0x0F;
  static constexpr uint8_t kNibbleBits = 4;
};

}  // namespace dink::ui
