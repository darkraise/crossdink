#include "Layout.h"

#include "DinkTokens.h"

namespace dink::ui {

namespace {

// The length of one part and the offset of the first.
void divide(int16_t length, uint8_t count, int16_t gap, int16_t* part, int16_t* lead) {
  const int usable = length - gap * (count - 1);
  *part = static_cast<int16_t>(usable > 0 ? usable / count : 0);
  *lead = static_cast<int16_t>(usable > 0 ? (usable % count) / 2 : 0);
}

}  // namespace

fui::Rect inset(fui::Rect rect, int16_t by) {
  return fui::Rect{static_cast<int16_t>(rect.x + by), static_cast<int16_t>(rect.y + by),
                   static_cast<int16_t>(rect.width - 2 * by), static_cast<int16_t>(rect.height - 2 * by)};
}

void splitRow(fui::Rect rect, uint8_t count, int16_t gap, fui::Rect* out) {
  if (count == 0) return;
  int16_t width = 0;
  int16_t lead = 0;
  divide(rect.width, count, gap, &width, &lead);
  for (uint8_t i = 0; i < count; ++i) {
    out[i] = fui::Rect{static_cast<int16_t>(rect.x + lead + i * (width + gap)), rect.y, width, rect.height};
  }
}

void splitColumn(fui::Rect rect, uint8_t count, int16_t gap, fui::Rect* out) {
  if (count == 0) return;
  int16_t height = 0;
  int16_t lead = 0;
  divide(rect.height, count, gap, &height, &lead);
  for (uint8_t i = 0; i < count; ++i) {
    out[i] = fui::Rect{rect.x, static_cast<int16_t>(rect.y + lead + i * (height + gap)), rect.width, height};
  }
}

int16_t lineHeight(Canvas& canvas, FontRole role) { return canvas.target().lineHeight(fontId(canvas.fonts(), role)); }

int16_t textWidth(Canvas& canvas, const char* utf8, FontRole role) {
  fui::TextStyle style;
  style.font = fontId(canvas.fonts(), role);
  return canvas.target().measureText(style.font, utf8, style).width;
}

fui::Rect screenBody(const Canvas& canvas) { return inset(canvas.screen(), tokens::kScreenMargin); }

}  // namespace dink::ui
