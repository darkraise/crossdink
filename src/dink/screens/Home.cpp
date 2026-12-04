#include "dink/screens/Home.h"

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/CoverTile.h"
#include "dink/ui/components/EmptyState.h"
#include "dink/ui/components/HeroBookCard.h"
#include "dink/ui/components/StatusStrip.h"
#include "dink/ui/components/TabBar.h"
#include "dink/ui/components/Toast.h"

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

// Stands where the hero would: the way on when there is no book to continue.
void drawEmpty(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, StringId title, Action action,
               StringId actionLabel) {
  ui::EmptyStateProps props;
  props.title = title;
  props.action = action;
  props.actionLabel = actionLabel;
  ui::emptyState(canvas, frame, rect, props);
}

// The hero's own book is not repeated on a shelf of its own.
bool showsReading(const HomeState& state) {
  if (state.readingCount == 0) return false;
  const bool onlyTheHero = state.readingCount == 1 && state.hasHero && state.reading[0].book == state.hero.book;
  return !onlyTheHero;
}

void drawIndexing(ui::Canvas& canvas, fui::Rect rect, const HomeState& state) {
  char progress[tokens::kTextBytes];
  ui::formatText(progress, sizeof(progress), StringId::IndexingProgress, canvas.lang(), state.indexed,
                 state.indexTotal);
  ui::labelFormatted(canvas, rect, StringId::IndexingProgress, progress, FontRole::Caption, Align::Centre);
}

// Over the shelves, on a layer of its own.
void drawToast(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const HomeState& state) {
  char message[tokens::kMessageBytes];
  ui::ToastProps props;
  props.layer = 1;
  if (state.toast == HomeToast::MissingFile) {
    ui::formatQuoting(message, sizeof(message), StringId::CouldntOpenMissing, canvas.lang(), state.toastTitle,
                      tokens::kQuotedTitleChars);
    props.text = message;
  } else {
    props.message = StringId::MarkedFinished;
    props.action = Action::Undo;
    props.actionLabel = StringId::Undo;
  }
  ui::toast(canvas, frame, rect, props);
}

// The shelf's name with its count, and All at the end of the row.
void drawReadingHeading(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect row, uint16_t count) {
  char heading[tokens::kTextBytes];
  ui::formatText(heading, sizeof(heading), StringId::ReadingCount, canvas.lang(), count);
  const int16_t labelWidth = static_cast<int16_t>(row.width - tokens::kSideButtonWidth - tokens::kTargetGap);
  ui::labelFormatted(canvas, fui::Rect{row.x, row.y, labelWidth, row.height}, StringId::ReadingCount, heading,
                     FontRole::BodyStrong, Align::Start);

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
  const fui::Rect tabBar =
      band(body, static_cast<int16_t>(body.bottom() - tokens::kTabBarHeight), tokens::kTabBarHeight);

  // Targets are declared in reading order, which is the order focus moves in.
  // Each part stands under the one before it, so a part left out leaves no gap.
  int16_t y = below(strip, tokens::kSpace2);
  if (state.firstUse) {
    drawEmpty(canvas, frame, band(body, y, tokens::kEmptyStateHeight), StringId::NoBooksYet, Action::AddBooks,
              StringId::AddBooks);
  } else {
    if (state.hasHero && state.hero.book != nullptr) {
      const fui::Rect hero = band(body, y, static_cast<int16_t>(tokens::kCoverHeroHeight));
      drawHero(canvas, frame, hero, state);
      y = below(hero, tokens::kTargetGap);
    } else {
      const fui::Rect empty = band(body, y, tokens::kEmptyStateHeight);
      drawEmpty(canvas, frame, empty, StringId::NothingInProgress, Action::OpenLibrary, StringId::OpenLibrary);
      y = below(empty, tokens::kTargetGap);
    }

    if (showsReading(state)) {
      // A row with a target is as tall as a touch target and a gap from the next.
      const fui::Rect heading = band(body, y, tokens::kTouchTarget);
      const fui::Rect shelf = band(body, below(heading, tokens::kTargetGap), ui::coverTileHeight(canvas, true));
      drawReadingHeading(canvas, frame, heading, state.readingCount);
      drawShelf(canvas, frame, shelf, state.reading, state.readingCount, 0, true);
      y = below(shelf, tokens::kSpace1);
    }

    if (state.recentCount > 0) {
      const fui::Rect heading = band(body, y, ui::lineHeight(canvas, FontRole::BodyStrong));
      const fui::Rect shelf = band(body, below(heading, tokens::kSpace1), ui::coverTileHeight(canvas, false));
      ui::label(canvas, heading, StringId::RecentlyAdded, FontRole::BodyStrong, Align::Start);
      drawShelf(canvas, frame, shelf, state.recent, state.recentCount, tokens::kShelfTiles, false);
    }
  }

  // The fullest screen leaves this much above the tab bar.
  if (state.indexing) {
    drawIndexing(canvas, band(body, static_cast<int16_t>(tabBar.y - tokens::kSpace4), tokens::kSpace4), state);
  }
  if (state.toast != HomeToast::None) {
    const int16_t top = static_cast<int16_t>(tabBar.y - tokens::kSpace2 - tokens::kToastHeight);
    drawToast(canvas, frame, band(body, top, tokens::kToastHeight), state);
  }

  ui::TabBarProps tabs;
  ui::tabBar(canvas, frame, tabBar, tabs);
}

}  // namespace dink
