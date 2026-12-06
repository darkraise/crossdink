#include "Sheet.h"

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

namespace {

constexpr int16_t kGrabberBand = 2 * tokens::kSpace2 + tokens::kSheetGrabberHeight;

}  // namespace

fui::Rect sheetContent(Canvas& canvas, fui::Rect rect, const SheetProps& props) {
  int16_t top = kGrabberBand;
  if (props.title != StringId::Count) {
    top = static_cast<int16_t>(top + lineHeight(canvas, FontRole::BodyStrong) + tokens::kSpace2);
  }
  return fui::Rect{static_cast<int16_t>(rect.x + tokens::kScreenMargin), static_cast<int16_t>(rect.y + top),
                   static_cast<int16_t>(rect.width - 2 * tokens::kScreenMargin),
                   static_cast<int16_t>(rect.height - top - tokens::kSpace3)};
}

void overlayBand(Canvas& canvas, fui::Rect rect) { canvas.cover(rect); }

void sheet(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SheetProps& props) {
  // A sheet stands on whatever the screen shows.
  canvas.cover(rect);
  // The toolkit paints the panel and its grabber. Its rule is a straight
  // line across rounded corners, so the outline is drawn here.
  fui::SheetProps panel;
  panel.anchor = fui::SheetEdge::Bottom;
  panel.background = paint(Tone::Paper);
  panel.ruleWidth = 0;
  panel.grabber = paint(Tone::Ink);
  panel.grabberWidth = tokens::kSheetGrabberWidth;
  panel.grabberHeight = tokens::kSheetGrabberHeight;
  panel.grabberInset = tokens::kSpace2;
  panel.radius = tokens::kRadius;
  fui::sheet(frame, rect, panel);
  canvas.target().stroke(rect, paint(Tone::Ink), static_cast<uint8_t>(tokens::kStroke), tokens::kRadius,
                         fui::CornersTop);

  if (props.title == StringId::Count) return;
  label(
      canvas,
      fui::Rect{static_cast<int16_t>(rect.x + tokens::kScreenMargin), static_cast<int16_t>(rect.y + kGrabberBand),
                static_cast<int16_t>(rect.width - 2 * tokens::kScreenMargin), lineHeight(canvas, FontRole::BodyStrong)},
      props.title, FontRole::BodyStrong, Align::Start);
}

}  // namespace dink::ui
