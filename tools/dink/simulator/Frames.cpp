#include "Frames.h"

#include <cstddef>

namespace dink::sim {

namespace {

constexpr uint8_t kMonoWhite = 0xFF;
constexpr uint8_t kGrayWhite = 0x00;

bool isPortrait(dink::fui::Orientation orientation) {
  return orientation == dink::fui::Orientation::Portrait || orientation == dink::fui::Orientation::PortraitInverted;
}

}  // namespace

Frames::Frames()
    : mono_(static_cast<size_t>(kMonoRowBytes) * kPanelHeight, kMonoWhite),
      gray_(static_cast<size_t>(kGrayRowBytes) * kPanelHeight, kGrayWhite),
      target_(mono_.data(), kPanelWidth, kPanelHeight, kMonoRowBytes, orientation_) {
  target_.setGray16(gray_.data());
}

void Frames::setOrientation(fui::Orientation orientation) {
  orientation_ = orientation;
  target_.setOrientation(orientation);
}

int16_t Frames::width() const { return isPortrait(orientation_) ? kPanelHeight : kPanelWidth; }

int16_t Frames::height() const { return isPortrait(orientation_) ? kPanelWidth : kPanelHeight; }

// The same rotation DisplayTarget applies when it plots a logical pixel.
uint8_t Frames::level(int16_t x, int16_t y) const {
  if (x < 0 || y < 0 || x >= width() || y >= height()) return 0;
  int panelX = x;
  int panelY = y;
  switch (orientation_) {
    case fui::Orientation::Portrait:
      panelX = y;
      panelY = kPanelHeight - 1 - x;
      break;
    case fui::Orientation::PortraitInverted:
      panelX = kPanelWidth - 1 - y;
      panelY = x;
      break;
    case fui::Orientation::LandscapeClockwise:
      panelX = kPanelWidth - 1 - x;
      panelY = kPanelHeight - 1 - y;
      break;
    case fui::Orientation::LandscapeCounterClockwise:
      break;
  }
  const uint8_t byte = gray_[static_cast<size_t>(panelY) * kGrayRowBytes + static_cast<size_t>(panelX / 2)];
  return (panelX % 2 == 0) ? static_cast<uint8_t>(byte >> 4) : static_cast<uint8_t>(byte & 0x0F);
}

Image Frames::toImage() const {
  Image image;
  image.width = static_cast<uint16_t>(width());
  image.height = static_cast<uint16_t>(height());
  image.levels.reserve(static_cast<size_t>(image.width) * image.height);
  for (int16_t y = 0; y < height(); ++y) {
    for (int16_t x = 0; x < width(); ++x) image.levels.push_back(level(x, y));
  }
  return image;
}

}  // namespace dink::sim
