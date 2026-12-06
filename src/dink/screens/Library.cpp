#include "dink/screens/Library.h"

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/BookRow.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/CoverTile.h"
#include "dink/ui/components/EmptyState.h"
#include "dink/ui/components/HeaderBar.h"
#include "dink/ui/components/Pager.h"
#include "dink/ui/components/SearchKeyboard.h"
#include "dink/ui/components/SegmentedFilter.h"
#include "dink/ui/components/Sheet.h"
#include "dink/ui/components/TabBar.h"

namespace dink {

namespace {

using ui::Align;
using ui::FontRole;
using ui::StringId;

// Each in the order of its enumeration.
constexpr StringId kFilterLabels[tokens::kFilterSegments] = {StringId::Reading, StringId::Unread, StringId::Finished,
                                                             StringId::All};
constexpr StringId kSortButtons[tokens::kSortOptions] = {StringId::SortRecent, StringId::SortTitle,
                                                         StringId::SortAuthor};
constexpr StringId kSortNames[tokens::kSortOptions] = {StringId::Recent, StringId::Title, StringId::Author};
constexpr StringId kViewButtons[tokens::kViewOptions] = {StringId::ViewList, StringId::ViewGrid, StringId::ViewFolders};
// What a page with no book says under each filter.
constexpr StringId kEmptyTitles[tokens::kFilterSegments] = {StringId::NothingInProgress, StringId::NoUnreadBooks,
                                                            StringId::NoFinishedBooksYet, StringId::NoBooksYet};

constexpr uint8_t kLibraryTab = 1;
constexpr uint8_t kControls = 2;

// The full width of `body`, `height` tall, from `y`.
fui::Rect band(fui::Rect body, int16_t y, int16_t height) { return fui::Rect{body.x, y, body.width, height}; }

int16_t below(fui::Rect rect, int16_t gap) { return static_cast<int16_t>(rect.bottom() + gap); }

// A button as tall as a button, in the middle of a row as tall as a target.
fui::Rect buttonIn(fui::Rect row) {
  return fui::Rect{row.x, static_cast<int16_t>(row.y + (row.height - tokens::kButtonHeight) / 2), row.width,
                   tokens::kButtonHeight};
}

void drawHeader(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const LibraryState& state) {
  ui::HeaderBarProps props;
  if (state.mode == LibraryMode::Search) {
    props.titleId = StringId::Search;
  } else {
    // Inside a folder the bar names it and leads back out.
    props.back = state.folder != nullptr;
    if (state.folder != nullptr) {
      props.title = state.folder;
    } else {
      props.titleId = StringId::Library;
    }
    props.actions[0].icon = ui::IconId::Search;
    props.actions[0].action = Action::OpenSearch;
    props.actionCount = 1;
  }
  ui::headerBar(canvas, frame, rect, props);
}

void drawFilter(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const LibraryState& state) {
  ui::SegmentedFilterProps props;
  props.labels = kFilterLabels;
  props.count = tokens::kFilterSegments;
  props.selected = static_cast<uint8_t>(state.filter);
  ui::segmentedFilter(canvas, frame, rect, props);
}

// Each button names the choice in force; the first opens the sort sheet and
// the second moves on to the next view.
void drawControls(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect row, const LibraryState& state) {
  fui::Rect cells[kControls];
  ui::splitRow(row, kControls, tokens::kTargetGap, cells);

  ui::ButtonProps sort;
  sort.label = kSortButtons[static_cast<uint8_t>(state.sort)];
  sort.action = Action::OpenSort;
  ui::button(canvas, frame, buttonIn(cells[0]), sort);

  ui::ButtonProps view;
  view.label = kViewButtons[static_cast<uint8_t>(state.view)];
  view.action = Action::NextView;
  ui::button(canvas, frame, buttonIn(cells[1]), view);
}

void drawRow(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const LibraryItem& item, int16_t value) {
  char trailing[tokens::kTextBytes];
  ui::BookRowProps props;
  props.value = value;
  if (item.folder != nullptr) {
    ui::formatText(trailing, sizeof(trailing), StringId::BooksCount, canvas.lang(), item.folderBooks);
    props.title = item.folder;
    props.trailing = trailing;
    props.action = Action::OpenFolder;
  } else if (item.book != nullptr) {
    const BookSummary& book = *item.book;
    props.title = displayTitle(book);
    props.author = book.author;
    props.isNew = book.isNew;
    if (book.progressPermille > 0) {
      ui::formatProgress(trailing, sizeof(trailing), book.progressPermille);
      props.trailing = trailing;
    }
    props.hold = true;
  } else {
    return;
  }
  ui::bookRow(canvas, frame, rect, props);
}

// Up to `most` rows, one under the other from `y`.
void drawRows(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect body, int16_t y, const LibraryState& state,
              uint8_t most) {
  for (uint8_t i = 0; i < state.itemCount && i < most; ++i) {
    drawRow(canvas, frame, band(body, static_cast<int16_t>(y + i * tokens::kRowHeight), tokens::kRowHeight),
            state.items[i], i);
  }
}

void drawGrid(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect body, int16_t y, const LibraryState& state) {
  const int16_t height = ui::coverTileHeight(canvas, true);
  const int16_t gap =
      static_cast<int16_t>((body.width - tokens::kShelfTiles * tokens::kCoverTileWidth) / (tokens::kShelfTiles - 1));
  for (uint8_t row = 0; row < tokens::kLibraryGridRows; ++row) {
    fui::Rect cells[tokens::kShelfTiles];
    ui::splitRow(band(body, static_cast<int16_t>(y + row * (height + tokens::kTargetGap)), height), tokens::kShelfTiles,
                 gap, cells);
    for (uint8_t column = 0; column < tokens::kShelfTiles; ++column) {
      const uint8_t place = static_cast<uint8_t>(row * tokens::kShelfTiles + column);
      if (place >= state.itemCount) return;
      const LibraryItem& item = state.items[place];
      if (item.book == nullptr) continue;
      char progress[tokens::kTextBytes];
      ui::formatProgress(progress, sizeof(progress), item.book->progressPermille);
      ui::CoverTileProps props;
      props.title = displayTitle(*item.book);
      props.cover = item.cover;
      props.caption = item.book->progressPermille > 0 ? progress : nullptr;
      props.isNew = item.book->isNew;
      props.value = place;
      props.hold = true;
      ui::coverTile(canvas, frame, cells[column], props);
    }
  }
}

void drawEmpty(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, StringId title, Action action,
               StringId actionLabel, int16_t value = 0) {
  ui::EmptyStateProps props;
  props.title = title;
  props.action = action;
  props.actionLabel = actionLabel;
  props.value = value;
  ui::emptyState(canvas, frame, rect, props);
}

void drawPager(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect rect, const LibraryState& state) {
  char label[tokens::kTextBytes];
  ui::formatText(label, sizeof(label), StringId::PageOf, canvas.lang(), state.page, state.pageCount);
  ui::PagerProps props;
  props.page = state.page;
  props.pageCount = state.pageCount;
  props.label = label;
  ui::pager(canvas, frame, rect, props);
}

void drawIndexing(ui::Canvas& canvas, fui::Rect rect, const LibraryState& state) {
  char progress[tokens::kTextBytes];
  ui::formatText(progress, sizeof(progress), StringId::IndexingProgress, canvas.lang(), state.indexed,
                 state.indexTotal);
  ui::labelFormatted(canvas, rect, StringId::IndexingProgress, progress, FontRole::Caption, Align::Centre);
}

// Over the page, on a layer of its own: one button to a sort, the one in
// force shown as set.
void drawSortSheet(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect screen, const LibraryState& state) {
  ui::SheetProps props;
  props.title = StringId::Sort;
  const int16_t top = ui::sheetContent(canvas, fui::Rect{screen.x, 0, screen.width, 0}, props).y;
  const int16_t height = static_cast<int16_t>(top + tokens::kSortOptions * tokens::kRowHeight + tokens::kScreenMargin);
  const fui::Rect rect{screen.x, static_cast<int16_t>(screen.bottom() - height), screen.width, height};
  ui::sheet(canvas, frame, rect, props);

  const fui::Rect content = ui::sheetContent(canvas, rect, props);
  for (uint8_t i = 0; i < tokens::kSortOptions; ++i) {
    ui::ButtonProps option;
    option.label = kSortNames[i];
    option.variant = ui::ButtonVariant::Toggle;
    option.checked = i == static_cast<uint8_t>(state.sort);
    option.action = Action::SetSort;
    option.value = i;
    option.layer = tokens::kOverlayLayer;
    ui::button(canvas, frame,
               buttonIn(band(content, static_cast<int16_t>(content.y + i * tokens::kRowHeight), tokens::kRowHeight)),
               option);
  }
}

// The results stand over the field, and the field over its keys.
void drawSearch(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect body, fui::Rect screen, const LibraryState& state) {
  const fui::Rect header = band(body, body.y, tokens::kHeaderHeight);
  drawHeader(canvas, frame, header, state);
  const int16_t keysTop = static_cast<int16_t>(body.bottom() - ui::searchKeyboardHeight());
  const bool typed = state.query != nullptr && state.query[0] != '\0';

  const int16_t y = below(header, tokens::kSpace1);
  if (state.itemCount > 0) {
    drawRows(canvas, frame, body, y, state, tokens::kSearchRows);
  } else if (typed) {
    drawEmpty(canvas, frame, band(body, static_cast<int16_t>(y + tokens::kSpace1), tokens::kEmptyStateHeight),
              StringId::NoResults, Action::ClearSearch, StringId::ClearSearch);
  }
  if (state.pageCount > 1) {
    drawPager(
        canvas, frame,
        band(body, static_cast<int16_t>(keysTop - tokens::kTargetGap - tokens::kTouchTarget), tokens::kTouchTarget),
        state);
  }

  ui::SearchKeyboardProps keys;
  keys.text = state.query;
  ui::searchKeyboard(canvas, frame, fui::Rect{screen.x, keysTop, screen.width, ui::searchKeyboardHeight()}, keys);
}

void drawBrowse(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect body, int16_t top, int16_t bottom,
                const LibraryState& state) {
  const fui::Rect filter = band(body, top, tokens::kTouchTarget);
  drawFilter(canvas, frame, filter, state);
  const fui::Rect controls = band(body, below(filter, tokens::kTargetGap), tokens::kTouchTarget);
  drawControls(canvas, frame, controls, state);

  // A row keeps half the gap inside itself; a tile and the panel do not.
  const int16_t y = below(controls, tokens::kSpace1);
  const int16_t clear = static_cast<int16_t>(y + tokens::kSpace1);
  if (state.itemCount == 0) {
    const bool all = state.filter == LibraryFilter::All;
    drawEmpty(canvas, frame, band(body, clear, tokens::kEmptyStateHeight),
              kEmptyTitles[static_cast<uint8_t>(state.filter)], all ? Action::AddBooks : Action::SetFilter,
              all ? StringId::AddBooks : StringId::ShowAll, static_cast<int16_t>(LibraryFilter::All));
  } else if (state.view == LibraryView::Grid) {
    drawGrid(canvas, frame, body, clear, state);
  } else {
    drawRows(canvas, frame, body, y, state, tokens::kLibraryRows);
  }

  // The status line stands over the pager, clear of the last row.
  const fui::Rect pager =
      band(body, static_cast<int16_t>(bottom - tokens::kTargetGap - tokens::kTouchTarget), tokens::kTouchTarget);
  if (state.indexing) {
    drawIndexing(canvas, band(body, static_cast<int16_t>(pager.y - tokens::kSpace4), tokens::kSpace4), state);
  }
  if (state.pageCount > 1) drawPager(canvas, frame, pager, state);
}

}  // namespace

void drawLibrary(ui::Canvas& canvas, ui::UiFrame& frame, const LibraryState& state) {
  const fui::Rect body = ui::screenBody(canvas);
  const fui::Rect screen = ui::inset(body, static_cast<int16_t>(-tokens::kScreenMargin));
  if (state.mode == LibraryMode::Search) {
    drawSearch(canvas, frame, body, screen, state);
    return;
  }

  // Targets are declared in reading order, which is the order focus moves in.
  const fui::Rect header = band(body, body.y, tokens::kHeaderHeight);
  drawHeader(canvas, frame, header, state);
  const fui::Rect tabBar =
      band(body, static_cast<int16_t>(body.bottom() - tokens::kTabBarHeight), tokens::kTabBarHeight);

  const int16_t top = below(header, tokens::kTargetGap);
  if (state.mode == LibraryMode::FirstUse) {
    drawEmpty(canvas, frame, band(body, top, tokens::kEmptyStateHeight), StringId::NoBooksYet, Action::AddBooks,
              StringId::AddBooks);
  } else if (state.mode == LibraryMode::Error) {
    drawEmpty(canvas, frame, band(body, top, tokens::kEmptyStateHeight), StringId::CouldntReadLibrary,
              Action::RebuildIndex, StringId::RebuildIndex);
  } else {
    drawBrowse(canvas, frame, body, top, tabBar.y, state);
  }

  ui::TabBarProps tabs;
  tabs.current = kLibraryTab;
  ui::tabBar(canvas, frame, tabBar, tabs);

  if (state.sortSheet && state.mode == LibraryMode::Browse) drawSortSheet(canvas, frame, screen, state);
}

}  // namespace dink
