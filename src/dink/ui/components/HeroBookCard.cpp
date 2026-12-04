#include "HeroBookCard.h"

#include "Button.h"
#include "CoverTile.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Looks.h"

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

void progressRow(Canvas& canvas, UiFrame& frame, fui::Rect row, const HeroBookCardProps& props, Tone ground) {
  const Tone tone = other(ground);
  int16_t barWidth = row.width;
  if (props.progressText != nullptr) {
    const int16_t width = textWidth(canvas, props.progressText, FontRole::Caption);
    barWidth = static_cast<int16_t>(row.width - width - tokens::kSpace2);
    labelText(canvas, fui::Rect{static_cast<int16_t>(row.right() - width), row.y, width, row.height},
              props.progressText, FontRole::Caption, Align::End, 1, tone);
  }
  // The toolkit's bar with a track of the ground: the card's own track is a
  // gray.
  fui::ProgressBarProps bar;
  bar.value = props.progressPermille;
  bar.max = tokens::kPermilleMax;
  bar.track = paint(ground);
  bar.fill = paint(tone);
  bar.border = paint(tone);
  bar.borderWidth = static_cast<uint8_t>(tokens::kHairline);
  if (canvas.look().roundProgress) bar.radius = static_cast<uint8_t>(tokens::kProgressHeight / 2);
  fui::progressBar(frame,
                   fui::Rect{row.x, static_cast<int16_t>(row.y + (row.height - tokens::kProgressHeight) / 2), barWidth,
                             tokens::kProgressHeight},
                   bar);
}

// Title and author from the top of `column`; the button, the time left and
// the progress from its bottom, `gap` above the button.
void details(Canvas& canvas, UiFrame& frame, fui::Rect column, const HeroBookCardProps& props, fui::State state,
             Tone ground, int16_t gap) {
  const Tone tone = other(ground);
  const int16_t titleLine = lineHeight(canvas, FontRole::TitleStrong);
  const uint8_t lines = labelText(canvas, fui::Rect{column.x, column.y, column.width, titleLine}, props.title,
                                  FontRole::TitleStrong, Align::Start, tokens::kTitleLines, tone);
  if (props.author != nullptr && props.author[0] != 0) {
    labelText(canvas,
              fui::Rect{column.x, static_cast<int16_t>(column.y + lines * titleLine), column.width,
                        lineHeight(canvas, FontRole::Body)},
              props.author, FontRole::Body, Align::Start, 1, tone);
  }

  const fui::Rect buttonRect{column.x, static_cast<int16_t>(column.bottom() - tokens::kButtonHeight), column.width,
                             tokens::kButtonHeight};
  ButtonProps face;
  face.label = StringId::ContinueReading;
  face.variant = ButtonVariant::Primary;
  face.ground = ground;
  buttonFace(canvas, frame, buttonRect, face, state);

  const int16_t line = lineHeight(canvas, FontRole::Caption);
  int16_t bottom = static_cast<int16_t>(buttonRect.y - gap);
  if (props.timeLeft != nullptr) {
    bottom = static_cast<int16_t>(bottom - line);
    labelText(canvas, fui::Rect{column.x, bottom, column.width, line}, props.timeLeft, FontRole::Caption, Align::Start,
              1, tone);
  }
  progressRow(canvas, frame, fui::Rect{column.x, static_cast<int16_t>(bottom - line), column.width, line}, props,
              ground);
}

// A band of ink across the screen: the cover leads it, cut to the band, and
// the text stands on the ink.
void coverLed(Canvas& canvas, UiFrame& frame, fui::Rect rect, const HeroBookCardProps& props, fui::State state) {
  const fui::Rect band = bleed(canvas, rect, Bleed::Sides);
  canvas.target().fill(band, paint(Tone::Ink));
  const fui::Rect cover{band.x, band.y, canvas.look().heroCoverWidth, band.height};
  coverArt(canvas, cover, props.cover, props.title, Tone::Ink);

  // The button is paper: it keeps ink under it.
  const int16_t x = static_cast<int16_t>(cover.right() + tokens::kSpace3);
  const fui::Rect column{x, rect.y, static_cast<int16_t>(rect.right() - x),
                         static_cast<int16_t>(rect.height - tokens::kSpace1)};
  details(canvas, frame, column, props, state, Tone::Ink, tokens::kSpace1);
}

}  // namespace

void heroBookCard(Canvas& canvas, UiFrame& frame, fui::Rect rect, const HeroBookCardProps& props) {
  target(canvas, frame, rect, props.action, props.value, props.layer);
  const fui::State state = frame.stateFor(static_cast<fui::ActionId>(props.action), props.value);
  if (canvas.look().hero == HeroLayout::CoverLed) {
    coverLed(canvas, frame, rect, props, state);
    return;
  }

  // The toolkit's card places the cover; it is given no text, no progress and
  // no action, so it paints nothing of its own.
  CoverContext context{&canvas, &props, fui::Rect{}};
  fui::BookCardProps card;
  card.styles = boxStyles(canvas, BoxLook::Bare);
  card.coverSize =
      fui::Size{static_cast<int16_t>(tokens::kCoverHeroWidth), static_cast<int16_t>(tokens::kCoverHeroHeight)};
  card.padding = fui::Insets{};
  card.progressMax = 0;
  card.coverPainter = paintCover;
  card.coverPainterUserData = &context;
  fui::bookCard(frame, rect, card);

  const fui::Rect cover = context.drawn;
  coverFrame(canvas, canvas.look().heroCard ? rect : cover);

  const int16_t x = static_cast<int16_t>(cover.right() + tokens::kSpace3);
  const fui::Rect column{x, cover.y, static_cast<int16_t>(rect.right() - x), cover.height};
  details(canvas, frame, column, props, state, Tone::Paper, tokens::kSpace2);
}

}  // namespace dink::ui
