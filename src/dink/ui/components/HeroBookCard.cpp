#include "HeroBookCard.h"

#include "Button.h"
#include "CoverTile.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

namespace {

struct CoverContext {
  Canvas* canvas;
  const HeroBookCardProps* props;
  fui::Rect drawn;
};

// The toolkit's own cover is a dithered gray under a 1-bit bitmap.
bool paintCover(fui::DrawTarget&, fui::Rect rect, const fui::BookCardProps&, void* userData) {
  auto* context = static_cast<CoverContext*>(userData);
  coverArt(*context->canvas, rect, context->props->cover, context->props->title);
  context->drawn = rect;
  return true;
}

void progressRow(Canvas& canvas, UiFrame& frame, fui::Rect row, const HeroBookCardProps& props) {
  int16_t barWidth = row.width;
  if (props.progressText != nullptr) {
    const int16_t width = textWidth(canvas, props.progressText, FontRole::Caption);
    barWidth = static_cast<int16_t>(row.width - width - tokens::kSpace2);
    labelText(canvas, fui::Rect{static_cast<int16_t>(row.right() - width), row.y, width, row.height},
              props.progressText, FontRole::Caption, Align::End, 1);
  }
  // The toolkit's bar with a paper track: the card's own track is a gray.
  fui::ProgressBarProps bar;
  bar.value = props.progressPermille;
  bar.max = tokens::kPermilleMax;
  bar.track = paint(Tone::Paper);
  bar.fill = paint(Tone::Ink);
  bar.border = paint(Tone::Ink);
  bar.borderWidth = static_cast<uint8_t>(tokens::kHairline);
  bar.radius = static_cast<uint8_t>(tokens::kProgressHeight / 2);
  fui::progressBar(frame,
                   fui::Rect{row.x, static_cast<int16_t>(row.y + (row.height - tokens::kProgressHeight) / 2), barWidth,
                             tokens::kProgressHeight},
                   bar);
}

}  // namespace

void heroBookCard(Canvas& canvas, UiFrame& frame, fui::Rect rect, const HeroBookCardProps& props) {
  target(canvas, frame, rect, props.action, props.value, props.layer);
  const fui::State state = frame.stateFor(static_cast<fui::ActionId>(props.action), props.value);

  // The toolkit's card places the cover; it is given no text, no progress and
  // no action, so it paints nothing of its own.
  CoverContext context{&canvas, &props, fui::Rect{}};
  fui::BookCardProps card;
  card.styles = boxStyles(BoxLook::Bare);
  card.coverSize =
      fui::Size{static_cast<int16_t>(tokens::kCoverHeroWidth), static_cast<int16_t>(tokens::kCoverHeroHeight)};
  card.padding = fui::Insets{};
  card.progressMax = 0;
  card.coverPainter = paintCover;
  card.coverPainterUserData = &context;
  fui::bookCard(frame, rect, card);

  // The card's outline stands outside the cover and the text, so the cover,
  // a square image, never meets its rounded corner.
  const int16_t reach = static_cast<int16_t>(tokens::kHeroCardGap + tokens::kStroke);
  canvas.target().stroke(inset(rect, static_cast<int16_t>(-reach)), paint(Tone::Ink),
                         static_cast<uint8_t>(tokens::kStroke), cornerAround(tokens::kHeroCardGap));

  const fui::Rect cover = context.drawn;
  const int16_t x = static_cast<int16_t>(cover.right() + tokens::kSpace3);
  const int16_t width = static_cast<int16_t>(rect.right() - x);

  // Title and author from the top of the cover.
  const int16_t titleLine = lineHeight(canvas, FontRole::TitleStrong);
  const uint8_t lines = labelText(canvas, fui::Rect{x, cover.y, width, titleLine}, props.title, FontRole::TitleStrong,
                                  Align::Start, tokens::kTitleLines);
  if (props.author != nullptr && props.author[0] != 0) {
    labelText(
        canvas,
        fui::Rect{x, static_cast<int16_t>(cover.y + lines * titleLine), width, lineHeight(canvas, FontRole::Body)},
        props.author, FontRole::Body, Align::Start, 1);
  }

  // The button, the time left and the progress from the bottom of the cover.
  const fui::Rect buttonRect{x, static_cast<int16_t>(cover.bottom() - tokens::kButtonHeight), width,
                             tokens::kButtonHeight};
  ButtonProps face;
  face.label = StringId::ContinueReading;
  face.variant = ButtonVariant::Primary;
  buttonFace(canvas, frame, buttonRect, face, state);

  const int16_t line = lineHeight(canvas, FontRole::Caption);
  int16_t bottom = static_cast<int16_t>(buttonRect.y - tokens::kSpace2);
  if (props.timeLeft != nullptr) {
    bottom = static_cast<int16_t>(bottom - line);
    labelText(canvas, fui::Rect{x, bottom, width, line}, props.timeLeft, FontRole::Caption, Align::Start, 1);
  }
  progressRow(canvas, frame, fui::Rect{x, static_cast<int16_t>(bottom - line), width, line}, props);
}

}  // namespace dink::ui
