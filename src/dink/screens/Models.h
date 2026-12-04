#pragma once

#include <cstdint>

#include "dink/ui/DinkTokens.h"

namespace dink {

// What a list or a card shows of one book. The text is held in the record
// itself, so a page of books costs no allocation.
struct BookSummary {
  char title[tokens::kTitleBytes] = {};
  char author[tokens::kAuthorBytes] = {};
  char fileName[tokens::kFileNameBytes] = {};
  // -1 when the book has no cover.
  int16_t coverIndex = -1;
  uint16_t progressPermille = 0;
  uint32_t sizeBytes = 0;
  uint16_t chapterCount = 0;
  bool isNew = false;
  bool finished = false;
};

// What a book is called on screen: its title, or its file name without one.
inline const char* displayTitle(const BookSummary& book) { return book.title[0] != '\0' ? book.title : book.fileName; }

}  // namespace dink
