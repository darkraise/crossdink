#include "SegmentedFilter.h"

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

void segmentedFilter(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SegmentedFilterProps& props) {
  if (props.labels == nullptr || props.count == 0 || props.count > tokens::kFilterSegments) return;
  fui::Rect slots[tokens::kFilterSegments];
  splitRow(rect, props.count, 0, slots);

  // The track is as tall as a button; the hit areas are as tall as the row.
  const fui::Rect track{rect.x, static_cast<int16_t>(rect.y + (rect.height - tokens::kButtonHeight) / 2), rect.width,
                        tokens::kButtonHeight};
  canvas.target().stroke(track, paint(Tone::Ink), static_cast<uint8_t>(tokens::kStroke), tokens::kRadius);

  // The segments are drawn touching; their hit areas keep the gap.
  const int16_t hitInset = tokens::kTargetGap / 2;
  const int16_t pillInset = tokens::kFocusRingGap;
  for (uint8_t i = 0; i < props.count; ++i) {
    const fui::Rect slot = slots[i];
    const fui::Rect hit{static_cast<int16_t>(slot.x + hitInset), rect.y,
                        static_cast<int16_t>(slot.width - 2 * hitInset), rect.height};
    targetWithHit(canvas, frame, slot, hit, props.action, i, props.layer);
    const fui::State state = frame.stateFor(static_cast<fui::ActionId>(props.action), i);

    const bool selected = i == props.selected;
    BoxLook look = selected ? BoxLook::Filled : BoxLook::Bare;
    if (fui::hasState(state, fui::StateActive)) look = BoxLook::Outline;

    // The toolkit paints the pill, with the corner that runs parallel to
    // the track's.
    const fui::Rect pill{static_cast<int16_t>(slot.x + pillInset), static_cast<int16_t>(track.y + pillInset),
                         static_cast<int16_t>(slot.width - 2 * pillInset),
                         static_cast<int16_t>(track.height - 2 * pillInset)};
    fui::ButtonProps box;
    box.styles = boxStyles(look);
    fui::setStyleRadius(box.styles, static_cast<uint8_t>(tokens::kRadius - pillInset));
    fui::button(frame, pill, box);

    label(canvas, pill, props.labels[i], selected ? FontRole::CaptionStrong : FontRole::Caption, Align::Centre,
          toneOn(look));
    if (fui::hasState(state, fui::StateFocused)) focusRing(canvas, pill, tokens::kRadius);
  }
}

}  // namespace dink::ui
