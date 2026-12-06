#pragma once

#include <cstdint>

#include "DinkTokens.h"

namespace dink::ui {

enum class IconId : uint8_t {
  Battery,
  Bookmark,
  NewMark,
  Back,
  Search,
  ChevronLeft,
  ChevronRight,
  Charging,
  Alert,
  Plus,
  Minus,
  Backspace,
  Space,
  Count
};

inline constexpr uint8_t kIconRowBytes = tokens::kIconSize / 8;

// One bit per pixel, rows from the top, most significant bit on the left; a
// set bit is ink.
struct IconMask {
  uint8_t bits[tokens::kIconSize * kIconRowBytes];
};

// The icons are described as shapes and turned into masks by the compiler.
namespace icons {

constexpr void dot(IconMask& mask, int x, int y) {
  if (x < 0 || y < 0 || x >= tokens::kIconSize || y >= tokens::kIconSize) return;
  uint8_t& byte = mask.bits[y * kIconRowBytes + x / 8];
  byte = static_cast<uint8_t>(byte | (0x80 >> (x % 8)));
}

// Edges are inclusive.
constexpr void box(IconMask& mask, int left, int top, int right, int bottom) {
  for (int y = top; y <= bottom; ++y) {
    for (int x = left; x <= right; ++x) dot(mask, x, y);
  }
}

constexpr void outline(IconMask& mask, int left, int top, int right, int bottom, int width) {
  box(mask, left, top, right, top + width - 1);
  box(mask, left, bottom - width + 1, right, bottom);
  box(mask, left, top, left + width - 1, bottom);
  box(mask, right - width + 1, top, right, bottom);
}

// A straight stroke between two points, `width` pixels thick.
constexpr void stroke(IconMask& mask, int x0, int y0, int x1, int y1, int width) {
  const int dx = x1 - x0;
  const int dy = y1 - y0;
  const int spanX = dx < 0 ? -dx : dx;
  const int spanY = dy < 0 ? -dy : dy;
  const int steps = spanX > spanY ? spanX : spanY;
  for (int i = 0; i <= steps; ++i) {
    const int x = steps == 0 ? x0 : x0 + dx * i / steps;
    const int y = steps == 0 ? y0 : y0 + dy * i / steps;
    box(mask, x, y, x + width - 1, y + width - 1);
  }
}

constexpr void ring(IconMask& mask, int centreX, int centreY, int outer, int inner) {
  for (int y = centreY - outer; y <= centreY + outer; ++y) {
    for (int x = centreX - outer; x <= centreX + outer; ++x) {
      const int distance = (x - centreX) * (x - centreX) + (y - centreY) * (y - centreY);
      if (distance <= outer * outer && distance >= inner * inner) dot(mask, x, y);
    }
  }
}

constexpr IconMask battery() {
  IconMask mask{};
  outline(mask, 3, 9, 25, 22, 2);
  box(mask, 26, 13, 28, 18);
  return mask;
}

constexpr IconMask bookmark() {
  IconMask mask{};
  for (int y = 4; y <= 27; ++y) {
    for (int x = 9; x <= 22; ++x) {
      const int fromCentre = 2 * x - 31 < 0 ? 31 - 2 * x : 2 * x - 31;
      if (y >= 21 && fromCentre < 2 * (y - 20)) continue;
      dot(mask, x, y);
    }
  }
  return mask;
}

constexpr IconMask newMark() {
  IconMask mask{};
  ring(mask, 16, 16, 6, 0);
  return mask;
}

constexpr IconMask chevron(bool left) {
  IconMask mask{};
  const int tip = left ? 10 : 20;
  const int tail = left ? 19 : 11;
  stroke(mask, tail, 6, tip, 15, 3);
  stroke(mask, tip, 15, tail, 24, 3);
  return mask;
}

constexpr IconMask back() {
  IconMask mask{};
  stroke(mask, 13, 6, 4, 15, 3);
  stroke(mask, 4, 15, 13, 24, 3);
  box(mask, 5, 14, 27, 16);
  return mask;
}

constexpr IconMask search() {
  IconMask mask{};
  ring(mask, 13, 13, 9, 6);
  stroke(mask, 19, 19, 26, 26, 3);
  return mask;
}

constexpr IconMask charging() {
  IconMask mask{};
  stroke(mask, 18, 3, 9, 16, 3);
  box(mask, 9, 15, 22, 17);
  stroke(mask, 20, 16, 11, 28, 3);
  return mask;
}

constexpr IconMask alert() {
  IconMask mask{};
  box(mask, 14, 5, 17, 19);
  box(mask, 14, 23, 17, 26);
  return mask;
}

constexpr IconMask plus(bool upright) {
  IconMask mask{};
  box(mask, 6, 14, 25, 17);
  if (upright) box(mask, 14, 6, 17, 25);
  return mask;
}

constexpr IconMask backspace() {
  IconMask mask{};
  box(mask, 11, 7, 28, 8);
  box(mask, 11, 23, 28, 24);
  box(mask, 27, 7, 28, 24);
  stroke(mask, 11, 7, 3, 15, 2);
  stroke(mask, 3, 15, 11, 23, 2);
  stroke(mask, 14, 11, 22, 19, 2);
  stroke(mask, 22, 11, 14, 19, 2);
  return mask;
}

constexpr IconMask space() {
  IconMask mask{};
  box(mask, 5, 20, 26, 22);
  box(mask, 5, 14, 7, 22);
  box(mask, 24, 14, 26, 22);
  return mask;
}

inline constexpr IconMask kBattery = battery();
inline constexpr IconMask kBookmark = bookmark();
inline constexpr IconMask kNewMark = newMark();
inline constexpr IconMask kBack = back();
inline constexpr IconMask kSearch = search();
inline constexpr IconMask kChevronLeft = chevron(true);
inline constexpr IconMask kChevronRight = chevron(false);
inline constexpr IconMask kCharging = charging();
inline constexpr IconMask kAlert = alert();
inline constexpr IconMask kPlus = plus(true);
inline constexpr IconMask kMinus = plus(false);
inline constexpr IconMask kBackspace = backspace();
inline constexpr IconMask kSpace = space();

}  // namespace icons

constexpr const IconMask& iconMask(IconId id) {
  switch (id) {
    case IconId::Battery:
      return icons::kBattery;
    case IconId::Bookmark:
      return icons::kBookmark;
    case IconId::NewMark:
      return icons::kNewMark;
    case IconId::Back:
      return icons::kBack;
    case IconId::Search:
      return icons::kSearch;
    case IconId::ChevronLeft:
      return icons::kChevronLeft;
    case IconId::Charging:
      return icons::kCharging;
    case IconId::Alert:
      return icons::kAlert;
    case IconId::Plus:
      return icons::kPlus;
    case IconId::Minus:
      return icons::kMinus;
    case IconId::Backspace:
      return icons::kBackspace;
    case IconId::Space:
      return icons::kSpace;
    case IconId::ChevronRight:
    case IconId::Count:
      break;
  }
  return icons::kChevronRight;
}

}  // namespace dink::ui
