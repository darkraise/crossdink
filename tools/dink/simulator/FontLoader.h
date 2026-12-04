#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "dink/ui/Fonts.h"

namespace dink::sim {

// The bundled font files in memory. The views borrow these bytes, so this
// must outlive the font bindings made from set().
struct LoadedFonts {
  std::vector<uint8_t> sans;
  std::vector<uint8_t> sansStrong;
  std::vector<uint8_t> serif;

  dink::ui::FontSet set() const;
};

inline constexpr char kSansFile[] = "BeVietnamPro-Regular.ttf";
inline constexpr char kSansStrongFile[] = "BeVietnamPro-SemiBold.ttf";

// Reads the three bundled faces from `dir`, the two sans faces from the
// files named. On failure `missingPath` names the first file that could not
// be read.
bool loadFonts(const std::string& dir, LoadedFonts* out, std::string* missingPath,
               const char* strongFile = kSansStrongFile, const char* sansFile = kSansFile);

}  // namespace dink::sim
