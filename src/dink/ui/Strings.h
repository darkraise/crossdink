#pragma once

#include <cstdint>

namespace dink::ui {

enum class Lang : uint8_t;

// Every fixed label of the interface. Each screen's task adds the ids it uses.
enum class StringId : int16_t {
  Home,
  Library,
  Stats,
  Settings,
  Back,
  Search,
  ContinueReading,
  NoBooksYet,
  AddBooks,
  NothingInProgress,
  OpenLibrary,
  MarkedFinished,
  Undo,
  // "%1" is the number of books.
  ReadingCount,
  RecentlyAdded,
  All,
  // "%1" is a number of minutes.
  MinutesLeftInChapter,
  // "%1" is the number of books indexed so far and "%2" the number found.
  IndexingProgress,
  // "%1" is a book's title.
  CouldntOpenMissing,
  Count
};

const char* tr(StringId id, Lang lang);

}  // namespace dink::ui
