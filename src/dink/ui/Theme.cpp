#include "Theme.h"

#include "DinkTokens.h"

namespace dink::ui {

fui::ThemeTokens toThemeTokens() {
  fui::ThemeTokens theme = fui::defaultThemeTokens();

  theme.spaceXs = tokens::kSpace1;
  theme.spaceSm = tokens::kSpace2;
  theme.spaceMd = tokens::kSpace3;
  theme.spaceLg = tokens::kSpace4;

  theme.minTouchSize = tokens::kTouchTarget;
  theme.rowHeight = tokens::kTouchTarget;
  theme.headerHeight = tokens::kTouchTarget;
  theme.footerHeight = tokens::kTouchTarget;
  theme.listMinRowHeight = tokens::kTouchTarget;
  theme.listTouchMinRowHeight = tokens::kTouchTarget;
  theme.listTouchRowGap = tokens::kTargetGap;
  theme.listSidePadding = tokens::kScreenMargin;
  theme.headerSidePadding = tokens::kScreenMargin;

  theme.headerUnderline = static_cast<uint8_t>(tokens::kStroke);
  theme.controlRadius = tokens::kRadius;
  theme.sheetRadius = tokens::kRadius;

  return theme;
}

fui::Paint paint(Tone tone) { return fui::Paint::solid(tone == Tone::Ink ? fui::Color::Black : fui::Color::White); }

fui::StyleSet boxStyles(BoxLook look) {
  fui::BoxStyle box;
  box.radius = tokens::kRadius;
  switch (look) {
    case BoxLook::Bare:
      break;
    case BoxLook::Outline:
      box.background = paint(Tone::Paper);
      box.border = paint(Tone::Ink);
      box.borderWidth = static_cast<uint8_t>(tokens::kStroke);
      break;
    case BoxLook::Filled:
      box.background = paint(Tone::Ink);
      break;
  }
  box.foreground = paint(toneOn(look));

  fui::StyleSet styles;
  styles.normal = box;
  styles.selected = box;
  styles.focused = box;
  styles.active = box;
  styles.disabled = box;
  styles.explicitlySet = true;
  return styles;
}

void focusRing(Canvas& canvas, fui::Rect around) {
  const int16_t reach = static_cast<int16_t>(tokens::kFocusRingGap + tokens::kFocusRingWidth);
  const fui::Rect ring{static_cast<int16_t>(around.x - reach), static_cast<int16_t>(around.y - reach),
                       static_cast<int16_t>(around.width + 2 * reach), static_cast<int16_t>(around.height + 2 * reach)};
  canvas.target().stroke(ring, paint(Tone::Ink), static_cast<uint8_t>(tokens::kFocusRingWidth),
                         static_cast<uint8_t>(tokens::kRadius + tokens::kFocusRingGap));
}

void disabledBox(Canvas& canvas, fui::Rect rect) {
  const fui::Paint ink = paint(Tone::Ink);
  const uint8_t width = static_cast<uint8_t>(tokens::kHairline);
  if (tokens::kDisabledPattern == tokens::DisabledPattern::Outline) {
    canvas.target().stroke(rect, ink, width, tokens::kRadius);
    return;
  }
  const int16_t pitch = static_cast<int16_t>(2 * tokens::kDashLength);
  for (int16_t x = rect.x; x < rect.right(); x = static_cast<int16_t>(x + pitch)) {
    const int16_t length =
        static_cast<int16_t>(x + tokens::kDashLength > rect.right() ? rect.right() - x : tokens::kDashLength);
    canvas.target().fill(fui::Rect{x, rect.y, length, tokens::kHairline}, ink);
    canvas.target().fill(
        fui::Rect{x, static_cast<int16_t>(rect.bottom() - tokens::kHairline), length, tokens::kHairline}, ink);
  }
  for (int16_t y = rect.y; y < rect.bottom(); y = static_cast<int16_t>(y + pitch)) {
    const int16_t length =
        static_cast<int16_t>(y + tokens::kDashLength > rect.bottom() ? rect.bottom() - y : tokens::kDashLength);
    canvas.target().fill(fui::Rect{rect.x, y, tokens::kHairline, length}, ink);
    canvas.target().fill(
        fui::Rect{static_cast<int16_t>(rect.right() - tokens::kHairline), y, tokens::kHairline, length}, ink);
  }
}

}  // namespace dink::ui
