#include "dink/screens/Notice.h"

#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"
#include "dink/ui/components/Button.h"

namespace dink {

namespace {

using ui::Align;
using ui::FontRole;
using ui::StringId;

constexpr FontRole kTitleRole = FontRole::TitleStrong;
constexpr FontRole kMessageRole = FontRole::Body;

bool offered(const NoticeButton& button) { return button.action != Action::None; }

void drawButton(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect row, const NoticeButton& button,
                ui::ButtonVariant variant) {
  ui::ButtonProps props;
  props.label = button.label;
  props.variant = variant;
  props.action = button.action;
  ui::button(canvas, frame,
             fui::Rect{row.x, static_cast<int16_t>(row.y + (row.height - tokens::kButtonHeight) / 2), row.width,
                       tokens::kButtonHeight},
             props);
}

// Wrapped copy from `y` down, centred; returns where it ends. A block taller
// than its rectangle starts at the rectangle's top, so one line's height
// keeps the first line in place however many follow.
int16_t drawCopy(ui::Canvas& canvas, fui::Rect body, int16_t y, StringId id, const char* text, FontRole role,
                 uint8_t maxLines) {
  const int16_t line = ui::lineHeight(canvas, role);
  const fui::Rect first{body.x, y, body.width, line};
  const uint8_t lines = id == StringId::Count
                            ? ui::labelText(canvas, first, text, role, Align::Centre, maxLines)
                            : ui::labelWrapped(canvas, first, id, text, role, Align::Centre, maxLines);
  return static_cast<int16_t>(y + lines * line);
}

}  // namespace

fui::Rect drawNotice(ui::Canvas& canvas, ui::UiFrame& frame, const NoticeProps& props) {
  const fui::Rect body = ui::screenBody(canvas);

  int16_t y = static_cast<int16_t>(body.y + 2 * tokens::kTouchTarget);
  if (props.title != StringId::Count) {
    y = drawCopy(canvas, body, y, props.title, ui::tr(props.title, canvas.lang()), kTitleRole, tokens::kTitleLines);
    y = static_cast<int16_t>(y + tokens::kSpace3);
  }
  const char* message = props.messageText;
  if (message == nullptr && props.message != StringId::Count) message = ui::tr(props.message, canvas.lang());
  if (message != nullptr) {
    y = drawCopy(canvas, body, y, props.message, message, kMessageRole, tokens::kNoticeLines);
    y = static_cast<int16_t>(y + tokens::kSpace3);
  }

  // Targets are declared in reading order, which is the order focus moves in.
  const fui::Rect foot{body.x, static_cast<int16_t>(body.bottom() - tokens::kTouchTarget), body.width,
                       tokens::kTouchTarget};
  if (offered(props.secondary) && offered(props.primary)) {
    fui::Rect halves[2];
    ui::splitRow(foot, 2, tokens::kTargetGap, halves);
    drawButton(canvas, frame, halves[0], props.secondary, ui::ButtonVariant::Secondary);
    drawButton(canvas, frame, halves[1], props.primary, ui::ButtonVariant::Primary);
  } else if (offered(props.primary)) {
    drawButton(canvas, frame, foot, props.primary, ui::ButtonVariant::Primary);
  } else if (offered(props.secondary)) {
    drawButton(canvas, frame, foot, props.secondary, ui::ButtonVariant::Secondary);
  }

  return fui::Rect{body.x, y, body.width, static_cast<int16_t>(foot.y - tokens::kSpace3 - y)};
}

}  // namespace dink
