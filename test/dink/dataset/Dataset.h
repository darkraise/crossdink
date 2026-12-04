#pragma once

#include <cstdint>
#include <vector>

#include "dink/screens/Models.h"
#include "dink/ui/Canvas.h"

namespace dink::boards {

enum class CoverSize : uint8_t { Tile, Hero, Sleep };

// The data every board is drawn from.
struct Fixtures {
  std::vector<BookSummary> books;

  // An image of no size when the set holds no cover of that index.
  const ui::GrayImage& cover(int16_t coverIndex, CoverSize size) const;
};

// The books of the worst-case card: the same list for the same seed.
std::vector<BookSummary> generate(uint32_t seed);

// Built once; the covers are read once from the repository's fixtures.
const Fixtures& fixtures();

// A card with no book on it.
const Fixtures& emptyCard();

}  // namespace dink::boards
