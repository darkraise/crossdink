#include "SliderRow.h"

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

void sliderRow(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SliderRowProps& props) {
  fui::State state = fui::StateNormal;
  if (props.enabled) {
    dragTarget(canvas, frame, rect, props.action, props.value, props.layer);
    state = frame.stateFor(static_cast<fui::ActionId>(props.action), props.value);
  }

  // The label and the value stand over the track.
  const int16_t textLine = lineHeight(canvas, FontRole::Body);
  fui::Rect text{rect.x, rect.y, rect.width, textLine};
  if (props.valueText != nullptr) {
    if (props.scrubber) {
      labelText(canvas, text, props.valueText, FontRole::CaptionStrong, Align::Centre, 1);
    } else {
      const int16_t width = textWidth(canvas, props.valueText, FontRole::Body);
      labelText(canvas, fui::Rect{static_cast<int16_t>(text.right() - width), text.y, width, text.height},
                props.valueText, FontRole::Body, Align::End, 1);
      text.width = static_cast<int16_t>(text.width - width - tokens::kSpace2);
    }
  }
  if (!props.scrubber && props.label != StringId::Count) label(canvas, text, props.label, FontRole::Body, Align::Start);

  const fui::Rect band{rect.x, static_cast<int16_t>(rect.y + textLine), rect.width,
                       static_cast<int16_t>(rect.height - textLine)};
  const fui::Rect track{band.x, static_cast<int16_t>(band.y + (band.height - tokens::kProgressHeight) / 2), band.width,
                        tokens::kProgressHeight};
  const uint8_t radius = static_cast<uint8_t>(tokens::kProgressHeight / 2);
  // The track's outline is drawn here: the toolkit's own track is a gray, and
  // so is all it draws of a slider that cannot be used.
  canvas.target().stroke(track, paint(Tone::Ink), static_cast<uint8_t>(tokens::kHairline), radius);
  if (!props.enabled) return;

  // The toolkit paints the filled part and the knob; it is given no action.
  // A held knob is shown hollow.
  fui::SliderProps slider;
  slider.value = props.permille;
  slider.max = tokens::kPermilleMax;
  slider.track = fui::Paint::none();
  slider.fill = paint(Tone::Ink);
  slider.knob = paint(fui::hasState(state, fui::StateActive) ? Tone::Paper : Tone::Ink);
  slider.border = paint(Tone::Ink);
  slider.trackHeight = tokens::kProgressHeight;
  slider.knobWidth = tokens::kSliderKnobWidth;
  slider.knobHeight = tokens::kSliderKnobHeight;
  slider.horizontalPadding = 0;
  slider.radius = radius;
  fui::slider(frame, band, slider);

  if (fui::hasState(state, fui::StateFocused)) focusRing(canvas, rect);
}

}  // namespace dink::ui
