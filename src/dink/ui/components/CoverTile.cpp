#include "CoverTile.h"

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Looks.h"

namespace dink::ui {

namespace {

int16_t frameReach(const Canvas& canvas) {
  return static_cast<int16_t>(canvas.look().coverFrameGap + canvas.look().coverFrameWidth);
}

int16_t smaller(int16_t a, int16_t b) { return a < b ? a : b; }

}  // namespace

void coverArt(Canvas& canvas, fui::Rect rect, const GrayImage& cover, const char* title, Tone ground) {
  if (cover.width != 0 && cover.height != 0) {
    image(canvas,
          fui::Rect{rect.x, rect.y, smaller(static_cast<int16_t>(cover.width), rect.width),
                    smaller(static_cast<int16_t>(cover.height), rect.height)},
          cover);
    return;
  }
  canvas.target().stroke(rect, paint(other(ground)), static_cast<uint8_t>(canvas.look().stroke));
  labelText(canvas, inset(rect, tokens::kSpace1), title, FontRole::Caption, Align::Centre, tokens::kPlaceholderLines,
            other(ground));
}

fui::Rect coverFrame(Canvas& canvas, fui::Rect around) {
  const Look& look = canvas.look();
  if (look.coverFrameWidth == 0) return around;
  const fui::Rect outer = inset(around, static_cast<int16_t>(-frameReach(canvas)));
  // An outline that touches a cover is square, as the cover is.
  const uint8_t corner = look.coverFrameGap == 0 ? 0 : cornerAround(canvas, look.coverFrameGap);
  canvas.target().stroke(outer, paint(Tone::Ink), static_cast<uint8_t>(look.coverFrameWidth), corner);
  return outer;
}

void coverTile(Canvas& canvas, UiFrame& frame, fui::Rect rect, const CoverTileProps& props) {
  target(canvas, frame, rect, props.action, props.value, props.layer);
  const fui::State state = frame.stateFor(static_cast<fui::ActionId>(props.action), props.value);

  const fui::Rect cover{rect.x, rect.y, static_cast<int16_t>(tokens::kCoverTileWidth),
                        static_cast<int16_t>(tokens::kCoverTileHeight)};
  coverArt(canvas, cover, props.cover, props.title);

  // Both marks sit outside the cover and its outline: an image is never drawn
  // over.
  const fui::Rect framed = canvas.look().tileFrame ? coverFrame(canvas, cover) : cover;
  const int16_t reach = static_cast<int16_t>(tokens::kFocusRingGap + tokens::kFocusRingWidth);
  if (fui::hasState(state, fui::StateActive)) {
    canvas.target().stroke(inset(framed, static_cast<int16_t>(-reach)), paint(Tone::Ink), static_cast<uint8_t>(reach));
  } else if (fui::hasState(state, fui::StateFocused)) {
    focusRing(canvas, framed);
  }

  const int16_t line = lineHeight(canvas, FontRole::Caption);
  const int16_t y = static_cast<int16_t>(framed.bottom() + reach);
  int16_t right = rect.right();
  if (props.isNew) {
    right = static_cast<int16_t>(right - tokens::kIconSize);
    icon(canvas, fui::Rect{right, y, tokens::kIconSize, line}, IconId::NewMark);
  }
  if (props.caption != nullptr) {
    labelText(canvas, fui::Rect{rect.x, y, static_cast<int16_t>(right - rect.x), line}, props.caption,
              FontRole::Caption, Align::Start, 1);
  }
}

int16_t coverTileHeight(Canvas& canvas, bool withCaption) {
  const int16_t cover = static_cast<int16_t>(tokens::kCoverTileHeight);
  if (!withCaption) return cover;
  const int16_t frame = canvas.look().tileFrame ? frameReach(canvas) : int16_t{0};
  return static_cast<int16_t>(cover + frame + tokens::kFocusRingGap + tokens::kFocusRingWidth +
                              lineHeight(canvas, FontRole::Caption));
}

}  // namespace dink::ui
