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

}  // namespace dink
