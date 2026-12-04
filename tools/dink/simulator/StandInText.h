#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "dink/ui/Canvas.h"
#include "dink/ui/Fonts.h"
#include "dink/ui/Toolkit.h"

namespace dink::sim {

// A page of stand-in text. It owns what its lines point into, so it outlives
// their use and is never copied once filled.
struct LaidOutPage {
  std::string text;
  std::vector<ui::ReadingWord> words;
  std::vector<ui::ReadingLine> lines;
};

// Sets `utf8` into `block` in the serif face at `textSizePx`, justified: the
// board's stand-in for the reading engine, which is E6's. Words are measured
// as the canvas draws them, lines are broken greedily on spaces, and a full
// line's slack goes into its gaps in whole pixels from the left. A new line
// of `utf8` starts a paragraph, and what does not fit the block is left out.
// False when the face cannot be read or the block holds no line.
bool layOut(ui::FontBytes serif, const char* utf8, uint16_t textSizePx, fui::Rect block, LaidOutPage* out);

// The committed prose of a language, read once; empty when its file cannot
// be read. standInProsePath() names that file.
const std::string& standInProse(ui::Lang lang);
std::string standInProsePath(ui::Lang lang);

}  // namespace dink::sim
