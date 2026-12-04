#include "Fonts.h"

#include <cstddef>

namespace dink::ui {

namespace {

constexpr uint8_t kSolid = 255;
constexpr uint8_t kClear = 0;

bool rasterize(ffont::RasterFont& font, uint32_t codepoint, uint16_t pixelSize, fui::RuntimeGlyphSource::Glyph* out) {
  if (!font.hasGlyph(codepoint)) return false;
  const ffont::GlyphBitmap* bitmap = font.rasterize(codepoint, pixelSize);
  if (bitmap == nullptr) return false;
  out->coverage = bitmap->pixels;
  out->width = bitmap->width;
  out->height = bitmap->height;
  out->xoff = bitmap->xoff;
  out->yoff = bitmap->yoff;
  out->advance = bitmap->advance;
  return true;
}

int16_t advanceOf(ffont::RasterFont& font, uint32_t codepoint, uint16_t pixelSize) {
  return font.hasGlyph(codepoint) ? font.advance(codepoint, pixelSize, ffont::StyleNone) : int16_t{0};
}

}  // namespace

bool ThresholdGlyphSource::glyph(uint32_t codepoint, uint16_t pixelSize, Glyph* out) {
  if (!rasterize(font_, codepoint, pixelSize, out)) return false;
  const size_t count = static_cast<size_t>(out->width) * out->height;
  cut_.resize(count);
  for (size_t i = 0; i < count; ++i) cut_[i] = out->coverage[i] >= threshold_ ? kSolid : kClear;
  out->coverage = cut_.data();
  return true;
}

int16_t ThresholdGlyphSource::advance(uint32_t codepoint, uint16_t pixelSize) {
  return advanceOf(font_, codepoint, pixelSize);
}

bool CoverageGlyphSource::glyph(uint32_t codepoint, uint16_t pixelSize, Glyph* out) {
  return rasterize(font_, codepoint, pixelSize, out);
}

int16_t CoverageGlyphSource::advance(uint32_t codepoint, uint16_t pixelSize) {
  return advanceOf(font_, codepoint, pixelSize);
}

}  // namespace dink::ui
