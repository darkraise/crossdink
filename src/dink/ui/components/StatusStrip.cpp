#include "StatusStrip.h"

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Looks.h"

namespace dink::ui {

namespace {

// Draws the battery at the right end of `rect` and returns where it starts.
int16_t battery(Canvas& canvas, UiFrame& frame, fui::Rect rect, const StatusStripProps& props, Tone tone) {
  // The toolkit adds a terminal of its own width to the right of the body.
  const int16_t width = static_cast<int16_t>(tokens::kBatteryWidth + tokens::kSpace1);
  const fui::Rect glyph{static_cast<int16_t>(rect.right() - width), rect.y, width, rect.height};
  fui::BatteryIndicatorProps indicator;
  indicator.percent = props.batteryPercent;
  indicator.glyphWidth = tokens::kBatteryWidth;
  indicator.glyphHeight = tokens::kBatteryHeight;
  indicator.color = shade(tone);
  // Charging is shown by the mark beside the battery: the toolkit's own
  // charging path fills the battery with a dithered gray.
  fui::batteryIndicator(frame, glyph, indicator);

  int16_t left = glyph.x;
  if (props.charging || props.batteryLow) {
    left = static_cast<int16_t>(left - tokens::kIconSize);
    icon(canvas, fui::Rect{left, rect.y, tokens::kIconSize, rect.height},
         props.charging ? IconId::Charging : IconId::Alert, tone);
  }
  return left;
}

}  // namespace

void statusStrip(Canvas& canvas, UiFrame& frame, fui::Rect rect, const StatusStripProps& props) {
  // A strip of ink runs to the edges of the screen.
  const Tone ground = props.variant == StatusStripVariant::Screen ? canvas.look().bars : Tone::Paper;
  const Tone tone = other(ground);
  fui::StatusBarProps bar;
  bar.fillBackground = true;
  bar.background = paint(ground);
  fui::statusBar(frame, ground == Tone::Ink ? bleed(canvas, rect, Bleed::Up) : rect, bar);

  if (props.variant == StatusStripVariant::Indexing) {
    rule(canvas, fui::Rect{rect.x, rect.y, rect.width, tokens::kHairline});
  }

  int16_t right = rect.right();
  if (props.variant == StatusStripVariant::Screen) {
    right = static_cast<int16_t>(battery(canvas, frame, rect, props, tone) - tokens::kSpace1);
  }
  if (props.trailing != nullptr) {
    const bool strong = props.variant == StatusStripVariant::Screen && props.batteryLow && !props.charging;
    const FontRole role = strong ? FontRole::CaptionStrong : FontRole::Caption;
    const int16_t width = textWidth(canvas, props.trailing, role);
    right = static_cast<int16_t>(right - width);
    labelText(canvas, fui::Rect{right, rect.y, width, rect.height}, props.trailing, role, Align::End, 1, tone);
    right = static_cast<int16_t>(right - tokens::kSpace2);
  }
  if (props.leading != nullptr && right > rect.x) {
    labelText(canvas, fui::Rect{rect.x, rect.y, static_cast<int16_t>(right - rect.x), rect.height}, props.leading,
              FontRole::Caption, Align::Start, 1, tone);
  }
}

}  // namespace dink::ui
