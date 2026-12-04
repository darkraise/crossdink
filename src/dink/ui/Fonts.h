#pragma once

#include <cstdint>
#include <vector>

#include "Toolkit.h"

namespace dink::ui {

// Chrome text: every glyph pixel is solid ink or paper, whatever the glyph's
// size, so a 1-bit refresh shows what the 16-level frame holds.
class ThresholdGlyphSource final : public fui::RuntimeGlyphSource {
 public:
  ThresholdGlyphSource(ffont::RasterFont& font, uint8_t threshold) : font_(font), threshold_(threshold) {}

  bool glyph(uint32_t codepoint, uint16_t pixelSize, Glyph* out) override;
  int16_t advance(uint32_t codepoint, uint16_t pixelSize) override;

 private:
  ffont::RasterFont& font_;
  uint8_t threshold_;
  // Sized to the glyph in hand: the toolkit's own threshold source leaves a
  // glyph above 64x64 pixels uncut.
  std::vector<uint8_t> cut_;
};

// Reading text: the rasteriser's coverage is kept, and the 16-level frame
// shows it as gray levels.
class CoverageGlyphSource final : public fui::RuntimeGlyphSource {
 public:
  explicit CoverageGlyphSource(ffont::RasterFont& font) : font_(font) {}

  bool glyph(uint32_t codepoint, uint16_t pixelSize, Glyph* out) override;
  int16_t advance(uint32_t codepoint, uint16_t pixelSize) override;

 private:
  ffont::RasterFont& font_;
};

}  // namespace dink::ui
