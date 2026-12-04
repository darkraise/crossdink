#pragma once

#include <cstdint>

#include "dink/screens/Models.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Toolkit.h"

namespace dink {

struct HomeBook {
  const BookSummary* book = nullptr;
  // Of no size for a book without a cover, and until a cover is decoded.
  ui::GrayImage cover{0, 0, nullptr};
};

enum class HomeToast : uint8_t { None, MarkedFinished, MissingFile };

struct HomeState {
  // The book Continue reading opens.
  HomeBook hero;
  bool hasHero = false;
  // Reading time left in the hero's chapter; none is shown for 0.
  uint16_t heroMinutesLeft = 0;

  // The first books of each shelf. The counts are of the whole shelves. The
  // Reading shelf is left out when the hero's book is the only one on it.
  HomeBook reading[tokens::kShelfTiles];
  uint16_t readingCount = 0;
  HomeBook recent[tokens::kShelfTiles];
  uint16_t recentCount = 0;

  // The library holds no book: nothing but the way to add some is shown.
  bool firstUse = false;
  // Books indexed so far of those found, shown while `indexing`.
  bool indexing = false;
  uint32_t indexed = 0;
  uint32_t indexTotal = 0;
  HomeToast toast = HomeToast::None;
  // The book HomeToast::MissingFile names.
  const char* toastTitle = nullptr;

  uint8_t battery = 0;
  bool batteryLow = false;
  bool charging = false;
  uint16_t clockMinute = 0;
};

// A tap on a tile raises Action::OpenBook: values from 0 count along the
// Reading shelf, values from tokens::kShelfTiles along Recently added.
void drawHome(ui::Canvas& canvas, ui::UiFrame& frame, const HomeState& state);

}  // namespace dink
