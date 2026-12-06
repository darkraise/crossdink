#include "dink/screens/ReadingPage.h"

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/EmptyState.h"
#include "dink/ui/components/InlineProgress.h"
#include "dink/ui/components/StatusStrip.h"

namespace dink {

namespace {

using ui::Align;
using ui::FontRole;
using ui::StringId;

constexpr FontRole kHeadingRole = FontRole::TitleStrong;

bool hasImage(const ReadingPageState& state) { return state.image.levels != nullptr && state.image.height > 0; }

bool hasHeading(const ReadingPageState& state) { return state.chapterStart && state.chapterTitle != nullptr; }

// The footer stands at the foot of the screen, between the page's margins.
fui::Rect footerRect(fui::Rect screen, const ReadingPageState& state) {
  return fui::Rect{static_cast<int16_t>(screen.x + state.marginPx),
                   static_cast<int16_t>(screen.bottom() - tokens::kStatusStripHeight),
                   static_cast<int16_t>(screen.width - 2 * state.marginPx), tokens::kStatusStripHeight};
}

// The screen inside the page's margins, down to the footer when it is shown.
fui::Rect pageRect(fui::Rect screen, const ReadingPageState& state) {
  const int16_t top = static_cast<int16_t>(screen.y + state.marginPx);
  const int16_t bottom = state.footer == ReadingFooter::Hidden ? static_cast<int16_t>(screen.bottom() - state.marginPx)
                                                               : footerRect(screen, state).y;
  return fui::Rect{static_cast<int16_t>(screen.x + state.marginPx), top,
                   static_cast<int16_t>(screen.width - 2 * state.marginPx), static_cast<int16_t>(bottom - top)};
}

fui::Rect headingRect(ui::Canvas& canvas, fui::Rect page) {
  return fui::Rect{page.x, page.y, page.width,
                   static_cast<int16_t>(tokens::kChapterHeadingLines * ui::lineHeight(canvas, kHeadingRole))};
}

// Under the heading when the page has one.
int16_t imageTop(ui::Canvas& canvas, fui::Rect page, const ReadingPageState& state) {
  return hasHeading(state) ? static_cast<int16_t>(headingRect(canvas, page).bottom() + tokens::kSpace4) : page.y;
}

// In the middle of the page's width.
fui::Rect imageRect(ui::Canvas& canvas, fui::Rect page, const ReadingPageState& state) {
  return fui::Rect{static_cast<int16_t>(page.x + (page.width - state.image.width) / 2), imageTop(canvas, page, state),
                   static_cast<int16_t>(state.image.width), static_cast<int16_t>(state.image.height)};
}

void drawFooter(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const ReadingPageState& state) {
  char percent[tokens::kTextBytes];
  ui::formatProgress(percent, sizeof(percent), state.progressPermille);
  char left[tokens::kTextBytes];
  ui::formatText(left, sizeof(left), StringId::MinutesLeft, canvas.lang(), state.minutesLeft);
  char both[tokens::kTextBytes];
  ui::formatPair(both, sizeof(both), left, percent);

  ui::StatusStripProps props;
  props.variant = ui::StatusStripVariant::ReadingFooter;
  const bool full = state.footer == ReadingFooter::Full;
  if (full) props.leading = state.chapterTitle;
  props.trailing = full ? both : percent;
  ui::statusStrip(canvas, frame, rect, props);
}

// The book's title and how far its opening is, with a way to stop it.
void drawLoading(ui::Canvas& canvas, ui::UiFrame& frame, const ReadingPageState& state) {
  const fui::Rect body = ui::screenBody(canvas);
  const fui::Rect title{body.x, static_cast<int16_t>(body.y + tokens::kHeaderHeight), body.width,
                        static_cast<int16_t>(tokens::kChapterHeadingLines * ui::lineHeight(canvas, kHeadingRole))};
  if (state.bookTitle != nullptr) {
    ui::labelText(canvas, title, state.bookTitle, kHeadingRole, Align::Start, tokens::kChapterHeadingLines);
  }
  ui::InlineProgressProps progress;
  progress.label = StringId::Opening;
  progress.permille = state.openedPermille;
  progress.cancel = Action::CancelOpen;
  ui::inlineProgress(
      canvas, frame,
      fui::Rect{body.x, static_cast<int16_t>(title.bottom() + tokens::kSpace3), body.width, tokens::kTouchTarget},
      progress);
}

void drawError(ui::Canvas& canvas, ui::UiFrame& frame) {
  const fui::Rect body = ui::screenBody(canvas);
  ui::EmptyStateProps props;
  props.title = StringId::CouldntOpenBook;
  props.action = Action::OpenLibrary;
  props.actionLabel = StringId::BackToLibrary;
  ui::emptyState(
      canvas, frame,
      fui::Rect{body.x, static_cast<int16_t>(body.y + tokens::kHeaderHeight), body.width, tokens::kEmptyStateHeight},
      props);
}

}  // namespace

fui::Rect readingTextBlock(ui::Canvas& canvas, const ReadingPageState& state) {
  const fui::Rect page = pageRect(canvas.screen(), state);
  int16_t top = imageTop(canvas, page, state);
  if (hasImage(state)) top = static_cast<int16_t>(top + state.image.height + tokens::kSpace3);
  return fui::Rect{page.x, top, page.width, static_cast<int16_t>(page.bottom() - top)};
}

void drawReadingPage(ui::Canvas& canvas, ui::UiFrame& frame, const ReadingPageState& state) {
  if (state.error) {
    drawError(canvas, frame);
    return;
  }
  if (state.loading) {
    drawLoading(canvas, frame, state);
    return;
  }

  const fui::Rect screen = canvas.screen();
  const fui::Rect page = pageRect(screen, state);
  if (hasHeading(state)) {
    ui::labelText(canvas, headingRect(canvas, page), state.chapterTitle, kHeadingRole, Align::Start,
                  tokens::kChapterHeadingLines);
  }
  if (hasImage(state)) ui::image(canvas, imageRect(canvas, page, state), state.image);
  if (state.lines != nullptr && state.lineCount > 0) {
    ui::label(canvas, readingTextBlock(canvas, state), state.lines, state.lineCount,
              ui::ReadingStyle{state.textSizePx});
  }
  if (state.footer != ReadingFooter::Hidden) drawFooter(canvas, frame, footerRect(screen, state), state);

  if (state.bookmarked) {
    // In the corner of the screen, over the page's margin.
    ui::icon(canvas,
             fui::Rect{static_cast<int16_t>(screen.right() - tokens::kSpace1 - tokens::kIconSize), screen.y,
                       tokens::kIconSize, tokens::kIconSize},
             ui::IconId::Bookmark);
  }
}

}  // namespace dink
