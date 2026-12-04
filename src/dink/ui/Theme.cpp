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

}  // namespace dink::ui
