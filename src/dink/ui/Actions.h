#pragma once

#include <cstdint>

namespace dink {

// What a view can ask for. A view raises an action through its frame and
// never handles one; each screen's task adds the actions it raises.
enum class Action : uint16_t {
  None = 0,
  Back,
  OpenTab,
  ContinueReading,
  OpenBook,
  OpenLibrary,
  AddBooks,
  Undo,
  OpenReadingShelf,
};

}  // namespace dink
