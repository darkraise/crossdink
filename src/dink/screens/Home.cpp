#include "dink/screens/Home.h"

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Looks.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/CoverTile.h"
#include "dink/ui/components/HeroBookCard.h"
#include "dink/ui/components/StatusStrip.h"
#include "dink/ui/components/TabBar.h"

namespace dink {

namespace {

using ui::Align;
using ui::FontRole;
using ui::StringId;

// The full width of `body`, `height` tall, from `y`.
fui::Rect band(fui::Rect body, int16_t y, int16_t height) { return fui::Rect{body.x, y, body.width, height}; }

int16_t below(fui::Rect rect, int16_t gap) { return static_cast<int16_t>(rect.bottom() + gap); }

void drawStrip(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const HomeState& state) {
  char clock[tokens::kTextBytes];
  char battery[tokens::kTextBytes];
  ui::formatClock(clock, sizeof(clock), state.clockMinute);
  ui::formatPercent(battery, sizeof(battery), state.battery);
  ui::StatusStripProps props;
  props.leading = clock;
  props.trailing = battery;
  props.batteryPercent = state.battery;
  props.batteryLow = state.batteryLow;
  props.charging = state.charging;
  ui::statusStrip(canvas, frame, rect, props);
}

void drawHero(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const HomeState& state) {
  const BookSummary& book = *state.hero.book;
  char progress[tokens::kTextBytes];
  char timeLeft[tokens::kTextBytes];
  ui::formatProgress(progress, sizeof(progress), book.progressPermille);
  ui::formatText(timeLeft, sizeof(timeLeft), StringId::MinutesLeftInChapter, canvas.lang(), state.heroMinutesLeft);
  ui::HeroBookCardProps props;
  props.title = displayTitle(book);
  props.author = book.author;
  props.cover = state.hero.cover;
  props.progressPermille = book.progressPermille;
  props.progressText = progress;
  props.timeLeft = state.heroMinutesLeft > 0 ? timeLeft : nullptr;
  ui::heroBookCard(canvas, frame, rect, props);
}

// The shelf's name with its count, and All at the end of the row.
void drawReadingHeading(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect row, uint16_t count) {
  char heading[tokens::kTextBytes];
  ui::formatText(heading, sizeof(heading), StringId::ReadingCount, canvas.lang(), count);
  const int16_t labelWidth = static_cast<int16_t>(row.width - tokens::kSideButtonWidth - tokens::kTargetGap);
  ui::labelFormatted(canvas, fui::Rect{row.x, row.y, labelWidth, row.height}, StringId::ReadingCount, heading,
                     canvas.look().shelfHeading, Align::Start);

  const fui::Rect all{static_cast<int16_t>(row.right() - tokens::kSideButtonWidth),
                      static_cast<int16_t>(row.y + (row.height - tokens::kButtonHeight) / 2), tokens::kSideButtonWidth,
                      tokens::kButtonHeight};
  ui::ButtonProps props;
  props.label = StringId::All;
  props.action = Action::OpenReadingShelf;
  ui::button(canvas, frame, all, props);
}

void drawShelf(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect row, const HomeBook* books, uint16_t count,
               int16_t firstValue, bool withProgress) {
  fui::Rect cells[tokens::kShelfTiles];
  const int16_t gap =
      static_cast<int16_t>((row.width - tokens::kShelfTiles * tokens::kCoverTileWidth) / (tokens::kShelfTiles - 1));
  ui::splitRow(row, tokens::kShelfTiles, gap, cells);
  for (uint8_t i = 0; i < tokens::kShelfTiles && i < count; ++i) {
    if (books[i].book == nullptr) continue;
    char progress[tokens::kTextBytes];
    ui::formatProgress(progress, sizeof(progress), books[i].book->progressPermille);
    ui::CoverTileProps props;
    props.title = displayTitle(*books[i].book);
    props.cover = books[i].cover;
    props.caption = withProgress ? progress : nullptr;
    props.value = static_cast<int16_t>(firstValue + i);
    ui::coverTile(canvas, frame, cells[i], props);
  }
}

}  // namespace

void drawHome(ui::Canvas& canvas, ui::UiFrame& frame, const HomeState& state) {
  const fui::Rect body = ui::screenBody(canvas);
  const fui::Rect strip = band(body, body.y, tokens::kStatusStripHeight);
  drawStrip(canvas, frame, strip, state);

  // Targets are declared in reading order, which is the order focus moves in.
  const fui::Rect hero =
      band(body, below(strip, canvas.look().heroGap), static_cast<int16_t>(tokens::kCoverHeroHeight));
  if (state.hasHero && state.hero.book != nullptr) drawHero(canvas, frame, hero, state);

  // A row with a target is as tall as a touch target and a gap from the next.
  const fui::Rect readingHeading = band(body, below(hero, tokens::kTargetGap), tokens::kTouchTarget);
  const fui::Rect reading = band(body, below(readingHeading, tokens::kTargetGap), ui::coverTileHeight(canvas, true));
  if (state.readingCount > 0) {
    drawReadingHeading(canvas, frame, readingHeading, state.readingCount);
    drawShelf(canvas, frame, reading, state.reading, state.readingCount, 0, true);
  }

  const fui::Rect recentHeading =
      band(body, below(reading, tokens::kSpace2), ui::lineHeight(canvas, canvas.look().shelfHeading));
  const fui::Rect recent = band(body, below(recentHeading, tokens::kSpace1), ui::coverTileHeight(canvas, false));
  if (state.recentCount > 0) {
    ui::label(canvas, recentHeading, StringId::RecentlyAdded, canvas.look().shelfHeading, Align::Start);
    drawShelf(canvas, frame, recent, state.recent, state.recentCount, tokens::kShelfTiles, false);
  }

  ui::TabBarProps tabs;
  ui::tabBar(canvas, frame,
             band(body, static_cast<int16_t>(body.bottom() - tokens::kTabBarHeight), tokens::kTabBarHeight), tabs);
}

}  // namespace dink
