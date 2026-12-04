#include "CoverTile.h"

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

void coverArt(Canvas& canvas, fui::Rect rect, const GrayImage& cover, const char* title) {
  if (cover.width != 0 && cover.height != 0) {
    image(canvas, fui::Rect{rect.x, rect.y, static_cast<int16_t>(cover.width), static_cast<int16_t>(cover.height)},
          cover);
    return;
  }
  canvas.target().stroke(rect, paint(Tone::Ink), static_cast<uint8_t>(tokens::kStroke));
  labelText(canvas, inset(rect, tokens::kSpace1), title, FontRole::Caption, Align::Centre, tokens::kPlaceholderLines);
}

void coverTile(Canvas& canvas, UiFrame& frame, fui::Rect rect, const CoverTileProps& props) {
  target(canvas, frame, rect, props.action, props.value, props.layer, props.hold);
  const fui::State state = frame.stateFor(static_cast<fui::ActionId>(props.action), props.value);

  const fui::Rect cover{rect.x, rect.y, static_cast<int16_t>(tokens::kCoverTileWidth),
                        static_cast<int16_t>(tokens::kCoverTileHeight)};
  coverArt(canvas, cover, props.cover, props.title);

  // Both marks sit outside the cover: an image is never drawn over.
  const int16_t reach = static_cast<int16_t>(tokens::kFocusRingGap + tokens::kFocusRingWidth);
  if (fui::hasState(state, fui::StateActive)) {
    canvas.target().stroke(inset(cover, static_cast<int16_t>(-reach)), paint(Tone::Ink), static_cast<uint8_t>(reach));
  } else if (fui::hasState(state, fui::StateFocused)) {
    focusRing(canvas, cover, tokens::kCoverRingRadius);
  }

  const int16_t line = lineHeight(canvas, FontRole::Caption);
  const int16_t y = static_cast<int16_t>(cover.bottom() + reach);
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
  return static_cast<int16_t>(cover + tokens::kFocusRingGap + tokens::kFocusRingWidth +
                              lineHeight(canvas, FontRole::Caption));
}

}  // namespace dink::ui
