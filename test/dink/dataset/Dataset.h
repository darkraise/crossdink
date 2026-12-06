#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "dink/screens/Models.h"
#include "dink/ui/Canvas.h"

namespace dink::boards {

enum class CoverSize : uint8_t { Tile, Hero, Sleep };

inline constexpr int16_t kCoverCount = 6;
inline constexpr uint8_t kCoverSizeCount = 3;

// The records a worst-case state names; every seed puts them at these places.
enum SpecialBook : uint16_t {
  // 120 characters of precomposed Vietnamese, no author, no cover.
  kBookLongVietnamese = 0,
  // No title and no author: the 120-character file name stands in.
  kBookFileNameOnly = 1,
  // Vietnamese written with combining marks.
  kBookDecomposed = 2,
  kBookEnglish = 3,
  // One chapter of exactly three mebibytes.
  kBookSingleChapter = 4,
  // A title with a character neither bundled family holds.
  kBookMissingGlyph = 5,
  kBookVietnamese = 6,
  kBookFinished = 7,
  kSpecialBookCount = 8,
};

// The data every board is drawn from.
struct Fixtures {
  Fixtures() = default;
  // The covers point into their own bytes, so a set is never copied.
  Fixtures(const Fixtures&) = delete;
  Fixtures& operator=(const Fixtures&) = delete;

  std::vector<BookSummary> books;

  // An image of no size when the set holds no cover of that index.
  const ui::GrayImage& cover(int16_t coverIndex, CoverSize size) const;

  struct Cover {
    std::vector<uint8_t> levels;
    ui::GrayImage image{0, 0, nullptr};
  };
  Cover covers[kCoverCount][kCoverSizeCount];
};

// The books of the worst-case card: the same list for the same seed.
std::vector<BookSummary> generate(uint32_t seed);

// Reads the six covers in their three sizes from `dir`. On failure
// `missingPath` names the first file that is absent or not a cover.
bool loadCovers(const std::string& dir, Fixtures* out, std::string* missingPath);

// Built once: the generated books and the repository's covers.
const Fixtures& fixtures();

// False when a cover of fixtures() could not be read; `missingPath` names it.
bool fixturesReady(std::string* missingPath);

// A card with no book on it.
const Fixtures& emptyCard();

}  // namespace dink::boards
