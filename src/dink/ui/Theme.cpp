#include "Theme.h"

#include "DinkTokens.h"
#include "Looks.h"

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

fui::Color shade(Tone tone) { return tone == Tone::Ink ? fui::Color::Black : fui::Color::White; }

fui::Paint paint(Tone tone) { return fui::Paint::solid(shade(tone)); }

fui::StyleSet boxStyles(const Canvas& canvas, BoxLook look, Tone ground) {
  fui::BoxStyle box;
  box.radius = canvas.look().radius;
  switch (look) {
    case BoxLook::Bare:
      break;
    case BoxLook::Outline:
      box.background = paint(ground);
      box.border = paint(other(ground));
      box.borderWidth = static_cast<uint8_t>(canvas.look().stroke);
      break;
    case BoxLook::Filled:
      box.background = paint(other(ground));
      break;
  }
  box.foreground = paint(toneOn(look, ground));

  fui::StyleSet styles;
  styles.normal = box;
  styles.selected = box;
  styles.focused = box;
  styles.active = box;
  styles.disabled = box;
  styles.explicitlySet = true;
  return styles;
}

uint8_t cornerAround(const Canvas& canvas, int16_t gap) { return static_cast<uint8_t>(canvas.look().radius + gap); }

fui::Rect bleed(const Canvas& canvas, fui::Rect rect, Bleed to) {
  const fui::Rect screen = canvas.screen();
  fui::Rect wide{screen.x, rect.y, screen.width, rect.height};
  if (to == Bleed::Up) {
    wide.y = screen.y;
    wide.height = static_cast<int16_t>(rect.bottom() - screen.y);
  } else if (to == Bleed::Down) {
    wide.height = static_cast<int16_t>(screen.bottom() - rect.y);
  }
  return wide;
}

void focusRing(Canvas& canvas, fui::Rect around, Tone tone) {
  const int16_t reach = static_cast<int16_t>(tokens::kFocusRingGap + tokens::kFocusRingWidth);
  const fui::Rect ring{static_cast<int16_t>(around.x - reach), static_cast<int16_t>(around.y - reach),
                       static_cast<int16_t>(around.width + 2 * reach), static_cast<int16_t>(around.height + 2 * reach)};
  canvas.target().stroke(ring, paint(tone), static_cast<uint8_t>(tokens::kFocusRingWidth),
                         cornerAround(canvas, tokens::kFocusRingGap));
}

void disabledBox(Canvas& canvas, fui::Rect rect) {
  const fui::Paint ink = paint(Tone::Ink);
  const uint8_t width = static_cast<uint8_t>(tokens::kHairline);
  if (tokens::kDisabledPattern == tokens::DisabledPattern::Outline) {
    canvas.target().stroke(rect, ink, width, canvas.look().radius);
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
