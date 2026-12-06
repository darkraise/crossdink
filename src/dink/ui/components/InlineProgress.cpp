#include "InlineProgress.h"

#include "Button.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

void inlineProgress(Canvas& canvas, UiFrame& frame, fui::Rect rect, const InlineProgressProps& props) {
  fui::Rect content = rect;
  if (props.cancel != Action::None) {
    // As wide as its label asks, and never narrower than a touch target.
    const int16_t labelWidth = textWidth(canvas, tr(StringId::Cancel, canvas.lang()), FontRole::BodyStrong);
    const int16_t asked = static_cast<int16_t>(labelWidth + 2 * tokens::kSpace2);
    const int16_t width = asked > tokens::kTouchTarget ? asked : tokens::kTouchTarget;
    ButtonProps cancel;
    cancel.label = StringId::Cancel;
    cancel.variant = ButtonVariant::Secondary;
    cancel.action = props.cancel;
    cancel.value = props.value;
    cancel.layer = props.layer;
    button(canvas, frame,
           fui::Rect{static_cast<int16_t>(rect.right() - width),
                     static_cast<int16_t>(rect.y + (rect.height - tokens::kButtonHeight) / 2), width,
                     tokens::kButtonHeight},
           cancel);
    content.width = static_cast<int16_t>(content.width - width - tokens::kSpace3);
  }

  const int16_t textLine = lineHeight(canvas, FontRole::Body);
  const int16_t block = static_cast<int16_t>(textLine + tokens::kSpace1 + tokens::kProgressHeight);
  const int16_t top = static_cast<int16_t>(content.y + (content.height - block) / 2);
  label(canvas, fui::Rect{content.x, top, content.width, textLine}, props.label, FontRole::Body, Align::Start);

  // The toolkit's bar with a paper track: its own track is a gray.
  fui::ProgressBarProps bar;
  bar.value = props.permille;
  bar.max = tokens::kPermilleMax;
  bar.track = paint(Tone::Paper);
  bar.fill = paint(Tone::Ink);
  bar.border = paint(Tone::Ink);
  bar.borderWidth = static_cast<uint8_t>(tokens::kHairline);
  bar.radius = static_cast<uint8_t>(tokens::kProgressHeight / 2);
  fui::progressBar(frame,
                   fui::Rect{content.x, static_cast<int16_t>(top + textLine + tokens::kSpace1), content.width,
                             tokens::kProgressHeight},
                   bar);
}

}  // namespace dink::ui
