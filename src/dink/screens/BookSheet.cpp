#include "dink/screens/BookSheet.h"

#include <iterator>
#include <numeric>

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/ConfirmDialog.h"
#include "dink/ui/components/CoverTile.h"
#include "dink/ui/components/Sheet.h"

namespace dink {

namespace {

using ui::Align;
using ui::FontRole;
using ui::StringId;

constexpr uint8_t kLayer = tokens::kOverlayLayer;
constexpr FontRole kTitleRole = FontRole::BodyStrong;
constexpr FontRole kAuthorRole = FontRole::Body;
constexpr FontRole kStatusRole = FontRole::Caption;
// A line of the details is half a row tall.
constexpr int16_t kDetailLine = tokens::kRowHeight / 2;
constexpr int16_t kDetailLabelWidth = 2 * tokens::kTouchTarget;

bool started(const BookSummary& book) { return book.progressPermille > 0 || book.finished; }

struct SheetAction {
  StringId label;
  Action action;
  ui::ButtonVariant variant;
  bool applies;
};

struct Detail {
  StringId label;
  const char* value;
  uint8_t lines;
};

// Room for the longest title, an author and the status line, and never less
// than the cover: the head is the same size for every book.
int16_t headHeight(ui::Canvas& canvas) {
  const int16_t text = static_cast<int16_t>(tokens::kSheetTitleLines * ui::lineHeight(canvas, kTitleRole) +
                                            ui::lineHeight(canvas, kAuthorRole) + ui::lineHeight(canvas, kStatusRole));
  return text > static_cast<int16_t>(tokens::kCoverTileHeight) ? text : static_cast<int16_t>(tokens::kCoverTileHeight);
}

// How far the book has been read, and when it was last open.
void drawStatus(ui::Canvas& canvas, fui::Rect line, const BookSheetState& state) {
  const BookSummary& book = *state.book;
  if (book.finished) {
    ui::label(canvas, line, StringId::Finished, kStatusRole, Align::Start);
    return;
  }
  if (!started(book)) {
    ui::label(canvas, line, StringId::NotStarted, kStatusRole, Align::Start);
    return;
  }
  char progress[tokens::kTextBytes];
  ui::formatProgress(progress, sizeof(progress), book.progressPermille);
  if (state.lastRead == nullptr) {
    ui::labelText(canvas, line, progress, kStatusRole, Align::Start, 1);
    return;
  }
  char lastRead[tokens::kMessageBytes];
  ui::formatQuoting(lastRead, sizeof(lastRead), StringId::LastRead, canvas.lang(), state.lastRead,
                    tokens::kQuotedTitleChars);
  char status[tokens::kMessageBytes];
  ui::formatPair(status, sizeof(status), progress, lastRead);
  ui::labelText(canvas, line, status, kStatusRole, Align::Start, 1);
}

// The cover, and beside it the title, the author when there is one, and the
// status under whatever stands above it.
void drawHead(ui::Canvas& canvas, fui::Rect rect, const BookSheetState& state) {
  const BookSummary& book = *state.book;
  const char* title = displayTitle(book);
  ui::coverArt(canvas, fui::Rect{rect.x, rect.y, tokens::kCoverTileWidth, tokens::kCoverTileHeight}, state.cover,
               title);

  const int16_t step = static_cast<int16_t>(tokens::kCoverTileWidth + tokens::kSpace2);
  const int16_t x = static_cast<int16_t>(rect.x + step);
  const int16_t width = static_cast<int16_t>(rect.width - step);
  const int16_t titleLine = ui::lineHeight(canvas, kTitleRole);
  // A block taller than its rectangle starts at the rectangle's top, and a
  // shorter one is centred in it: one line's height keeps the title at the top.
  const uint8_t lines = ui::labelText(canvas, fui::Rect{x, rect.y, width, titleLine}, title, kTitleRole, Align::Start,
                                      tokens::kSheetTitleLines);
  int16_t y = static_cast<int16_t>(rect.y + lines * titleLine);
  if (book.author[0] != '\0') {
    const int16_t authorLine = ui::lineHeight(canvas, kAuthorRole);
    ui::labelText(canvas, fui::Rect{x, y, width, authorLine}, book.author, kAuthorRole, Align::Start, 1);
    y = static_cast<int16_t>(y + authorLine);
  }
  drawStatus(canvas, fui::Rect{x, y, width, ui::lineHeight(canvas, kStatusRole)}, state);
}

fui::Rect buttonIn(fui::Rect slot) {
  return fui::Rect{slot.x, static_cast<int16_t>(slot.y + (slot.height - tokens::kButtonHeight) / 2), slot.width,
                   tokens::kButtonHeight};
}

void drawAction(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect slot, const SheetAction& action) {
  ui::ButtonProps props;
  props.label = action.label;
  props.variant = action.variant;
  props.action = action.action;
  props.layer = kLayer;
  ui::button(canvas, frame, buttonIn(slot), props);
}

void drawDetail(ui::Canvas& canvas, fui::Rect rect, const Detail& detail) {
  // Both are centred on the lines the value may take.
  ui::label(canvas, fui::Rect{rect.x, rect.y, kDetailLabelWidth, rect.height}, detail.label, kStatusRole, Align::Start);
  if (detail.value == nullptr) return;
  ui::labelText(canvas,
                fui::Rect{static_cast<int16_t>(rect.x + kDetailLabelWidth), rect.y,
                          static_cast<int16_t>(rect.width - kDetailLabelWidth), rect.height},
                detail.value, kAuthorRole, Align::Start, detail.lines);
}

void drawQuestion(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const BookSheetState& state) {
  char question[tokens::kMessageBytes];
  ui::formatQuoting(question, sizeof(question), StringId::DeleteBookQuestion, canvas.lang(), displayTitle(*state.book),
                    tokens::kQuotedTitleChars);
  ui::ConfirmDialogProps props;
  props.message = question;
  props.confirm = Action::ConfirmDelete;
  props.cancel = Action::Dismiss;
  ui::confirmDialog(canvas, frame, rect, props);
}

}  // namespace

void drawBookSheet(ui::Canvas& canvas, ui::UiFrame& frame, const BookSheetState& state) {
  if (state.library != nullptr) drawLibrary(canvas, frame, *state.library);
  if (state.book == nullptr) return;
  const BookSummary& book = *state.book;
  const fui::Rect screen = canvas.screen();

  // The question stands in place of the sheet it was asked from.
  if (state.mode == BookSheetMode::ConfirmDelete) {
    const fui::Rect body = ui::screenBody(canvas);
    drawQuestion(canvas, frame,
                 fui::Rect{body.x, static_cast<int16_t>(screen.y + (screen.height - tokens::kDialogHeight) / 2),
                           body.width, tokens::kDialogHeight},
                 state);
    return;
  }

  // An action that does not apply to the book is left out, never disabled.
  const bool begun = started(book);
  const SheetAction actions[] = {
      {begun ? StringId::ContinueReading : StringId::Start, begun ? Action::ContinueReading : Action::StartBook,
       ui::ButtonVariant::Primary, true},
      {StringId::MarkFinished, Action::MarkFinished, ui::ButtonVariant::Secondary, !book.finished},
      {StringId::RemoveFromReading, Action::RemoveFromReading, ui::ButtonVariant::Secondary, begun && !book.finished},
      {StringId::BookDetails, Action::OpenBookDetails, ui::ButtonVariant::Secondary, true},
      {StringId::Delete, Action::DeleteBook, ui::ButtonVariant::Secondary, true},
  };
  const Detail details[] = {
      {StringId::FileName, book.fileName, tokens::kFileNameLines},
      {StringId::Format, state.format, 1},
      {StringId::Size, state.size, 1},
      {StringId::DateAdded, state.added, 1},
      {StringId::Folder, state.folder, 1},
  };
  const bool detailed = state.mode == BookSheetMode::Details;

  // The sheet is as tall as what it holds: the head, then the actions, or
  // the details and the way back.
  int16_t body = 0;
  if (detailed) {
    body = std::accumulate(std::begin(details), std::end(details), body, [](int16_t sum, const Detail& each) {
      return static_cast<int16_t>(sum + each.lines * kDetailLine);
    });
    body = static_cast<int16_t>(body + tokens::kRowHeight);
  } else {
    for (const SheetAction& each : actions) {
      if (each.applies) body = static_cast<int16_t>(body + tokens::kRowHeight);
    }
  }
  const ui::SheetProps sheet;
  const int16_t top = ui::sheetContent(canvas, fui::Rect{screen.x, 0, screen.width, 0}, sheet).y;
  const int16_t head = headHeight(canvas);
  const int16_t height = static_cast<int16_t>(top + head + tokens::kSpace2 + body + tokens::kScreenMargin);
  const fui::Rect rect{screen.x, static_cast<int16_t>(screen.bottom() - height), screen.width, height};
  ui::sheet(canvas, frame, rect, sheet);

  const fui::Rect content = ui::sheetContent(canvas, rect, sheet);
  drawHead(canvas, fui::Rect{content.x, content.y, content.width, head}, state);

  // Targets are declared in reading order, which is the order focus moves in.
  int16_t y = static_cast<int16_t>(content.y + head + tokens::kSpace2);
  if (detailed) {
    for (const Detail& each : details) {
      const int16_t rows = static_cast<int16_t>(each.lines * kDetailLine);
      drawDetail(canvas, fui::Rect{content.x, y, content.width, rows}, each);
      y = static_cast<int16_t>(y + rows);
    }
    drawAction(canvas, frame, fui::Rect{content.x, y, content.width, tokens::kRowHeight},
               SheetAction{StringId::Back, Action::Back, ui::ButtonVariant::Secondary, true});
  } else {
    for (const SheetAction& each : actions) {
      if (!each.applies) continue;
      drawAction(canvas, frame, fui::Rect{content.x, y, content.width, tokens::kRowHeight}, each);
      y = static_cast<int16_t>(y + tokens::kRowHeight);
    }
  }
}

}  // namespace dink
