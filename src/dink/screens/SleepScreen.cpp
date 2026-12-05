#include "dink/screens/SleepScreen.h"

#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/CoverTile.h"

namespace dink {

namespace {

using ui::Align;
using ui::FontRole;
using ui::StringId;

constexpr FontRole kTitleRole = FontRole::TitleStrong;
constexpr FontRole kProgressRole = FontRole::Body;
constexpr FontRole kBatteryRole = FontRole::BodyStrong;
constexpr FontRole kHintRole = FontRole::Caption;

bool shown(const ui::GrayImage& image) { return image.levels != nullptr && image.width > 0 && image.height > 0; }

// The cover, or the frame that stands for it, with the title and how far the
// book has been read under it.
void drawBook(ui::Canvas& canvas, fui::Rect body, const SleepScreenState& state) {
  const BookSummary& book = *state.book;
  const char* title = displayTitle(book);
  const fui::Rect cover{static_cast<int16_t>(body.x + (body.width - tokens::kCoverSleepWidth) / 2),
                        static_cast<int16_t>(body.y + tokens::kTouchTarget),
                        static_cast<int16_t>(tokens::kCoverSleepWidth),
                        static_cast<int16_t>(tokens::kCoverSleepHeight)};
  ui::coverArt(canvas, cover, state.cover, title);

  // One line's height keeps the title's first line in place.
  const int16_t titleLine = ui::lineHeight(canvas, kTitleRole);
  int16_t y = static_cast<int16_t>(cover.bottom() + tokens::kSpace3);
  const uint8_t lines = ui::labelText(canvas, fui::Rect{body.x, y, body.width, titleLine}, title, kTitleRole,
                                      Align::Centre, tokens::kTitleLines);
  y = static_cast<int16_t>(y + lines * titleLine + tokens::kSpace1);

  char progress[tokens::kTextBytes];
  ui::formatProgress(progress, sizeof(progress), book.progressPermille);
  ui::labelText(canvas, fui::Rect{body.x, y, body.width, ui::lineHeight(canvas, kProgressRole)}, progress,
                kProgressRole, Align::Centre, 1);
}

}  // namespace

void drawSleepScreen(ui::Canvas& canvas, ui::UiFrame&, const SleepScreenState& state) {
  const fui::Rect screen = canvas.screen();
  if (shown(state.image)) {
    ui::image(canvas,
              fui::Rect{static_cast<int16_t>(screen.x + (screen.width - state.image.width) / 2),
                        static_cast<int16_t>(screen.y + (screen.height - state.image.height) / 2),
                        static_cast<int16_t>(state.image.width), static_cast<int16_t>(state.image.height)},
              state.image);
    return;
  }

  const fui::Rect body = ui::screenBody(canvas);
  const int16_t hintLine = ui::lineHeight(canvas, kHintRole);
  const fui::Rect hint{body.x, static_cast<int16_t>(body.bottom() - hintLine), body.width, hintLine};
  if (state.book != nullptr) {
    drawBook(canvas, body, state);
  } else {
    const int16_t line = ui::lineHeight(canvas, kTitleRole);
    ui::label(canvas, fui::Rect{body.x, static_cast<int16_t>(body.y + (body.height - line) / 2), body.width, line},
              StringId::Sleeping, kTitleRole, Align::Centre);
  }
  if (state.batteryLow) {
    const int16_t line = ui::lineHeight(canvas, kBatteryRole);
    ui::label(canvas, fui::Rect{body.x, static_cast<int16_t>(hint.y - tokens::kSpace1 - line), body.width, line},
              StringId::BatteryLow, kBatteryRole, Align::Centre);
  }
  ui::label(canvas, hint, StringId::WakeHint, kHintRole, Align::Centre);
}

}  // namespace dink
