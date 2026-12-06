#pragma once

#include <cstdint>

#include "dink/screens/Library.h"
#include "dink/screens/Models.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/Toolkit.h"

namespace dink {

enum class BookSheetMode : uint8_t {
  // The book and what can be done with it.
  Actions,
  // The book and its file.
  Details,
  // The question Delete asks, in place of the sheet.
  ConfirmDelete,
};

// What can be done with one book, in a sheet over the library page it was
// opened from.
struct BookSheetState {
  // The page behind the sheet. Null for none.
  const LibraryState* library = nullptr;

  const BookSummary* book = nullptr;
  // Of no size for a book without a cover, and until a cover is decoded.
  ui::GrayImage cover{0, 0, nullptr};
  // The day the book was last open, already formatted. Null for none.
  const char* lastRead = nullptr;

  BookSheetMode mode = BookSheetMode::Actions;

  // The file's details, already formatted. The file's name is the book's.
  const char* format = nullptr;
  const char* size = nullptr;
  const char* added = nullptr;
  const char* folder = nullptr;
};

// The actions raise ContinueReading or StartBook, MarkFinished,
// RemoveFromReading, OpenBookDetails and DeleteBook; an action that does not
// apply to the book is left out. The details raise Back, and the question
// ConfirmDelete and Dismiss.
void drawBookSheet(ui::Canvas& canvas, ui::UiFrame& frame, const BookSheetState& state);

}  // namespace dink
