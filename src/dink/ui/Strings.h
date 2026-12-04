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
  Count
};

const char* tr(StringId id, Lang lang);

}  // namespace dink::ui
