#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "dink/ui/Fonts.h"

namespace dink::sim {

// The bundled font files in memory. The views borrow these bytes, so this
// must outlive the font bindings made from set().
struct LoadedFonts {
  // The interface face: one file that holds every weight.
  std::vector<uint8_t> sans;
  std::vector<uint8_t> serif;

  dink::ui::FontSet set() const;
};

inline constexpr char kSansFile[] = "Bitter-wght.ttf";
inline constexpr char kSerifFile[] = "Literata-Regular.ttf";

// Reads the bundled faces from `dir`. On failure `missingPath` names the
// first file that could not be read.
bool loadFonts(const std::string& dir, LoadedFonts* out, std::string* missingPath);

}  // namespace dink::sim
