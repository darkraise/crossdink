#include "Fonts.h"

#include <cstddef>
#include <utility>

#include "DinkTokens.h"

namespace dink::ui {

namespace {

constexpr uint8_t kSolid = 255;
constexpr uint8_t kClear = 0;
constexpr uint8_t kSizesPerWeight = 4;
constexpr uint16_t kRegularWeight = 400;
constexpr uint16_t kChromeSizes[kSizesPerWeight] = {tokens::kTextCaption, tokens::kTextBody, tokens::kTextTitle,
                                                    tokens::kTextHeading};

bool rasterize(ffont::RasterFont& font, uint32_t codepoint, uint16_t pixelSize, fui::RuntimeGlyphSource::Glyph* out) {
  if (!font.hasGlyph(codepoint)) return false;
  // The toolkit measures a run with advance() and moves its pen by the
  // glyph's; a hinted bitmap's own advance can differ, and a line that
  // measured as fitting would then draw past its rectangle. Read before
  // rasterising: the face has one glyph slot, and advance() reloads it.
  const int16_t advance = font.advance(codepoint, pixelSize, ffont::StyleNone);
  const ffont::GlyphBitmap* bitmap = font.rasterize(codepoint, pixelSize);
  if (bitmap == nullptr) return false;
  out->coverage = bitmap->pixels;
  out->width = bitmap->width;
  out->height = bitmap->height;
  out->xoff = bitmap->xoff;
  out->yoff = bitmap->yoff;
  out->advance = advance;
  return true;
}

int16_t advanceOf(ffont::RasterFont& font, uint32_t codepoint, uint16_t pixelSize) {
  return font.hasGlyph(codepoint) ? font.advance(codepoint, pixelSize, ffont::StyleNone) : int16_t{0};
}

int16_t boxAdvance(uint16_t pixelSize) { return static_cast<int16_t>(pixelSize / 2); }

ffont::FtFont::HintingMode hintingMode(tokens::Hinting hinting) {
  switch (hinting) {
    case tokens::Hinting::None:
      return ffont::FtFont::HintingMode::None;
    case tokens::Hinting::Light:
      return ffont::FtFont::HintingMode::Light;
    case tokens::Hinting::Auto:
      return ffont::FtFont::HintingMode::Auto;
  }
  return ffont::FtFont::HintingMode::Default;
}

bool initFace(ffont::FtFont& face, FontBytes bytes, bool chrome, uint16_t weight = kRegularWeight) {
  if (bytes.data == nullptr || !face.init(bytes.data, bytes.size, tokens::kTextBody, weight)) return false;
  if (!chrome) return true;
  ffont::FtFont::RenderOptions options;
  options.hinting = hintingMode(tokens::kChromeHinting);
  return face.setRenderOptions(options);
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

bool FamilyGlyphSource::glyph(uint32_t codepoint, uint16_t pixelSize, Glyph* out) {
  if (first_.covers(codepoint)) return first_.glyph(codepoint, pixelSize, out);
  if (second_.covers(codepoint)) return second_.glyph(codepoint, pixelSize, out);

  const uint16_t width = static_cast<uint16_t>(boxAdvance(pixelSize));
  const uint16_t height = static_cast<uint16_t>(pixelSize * 2 / 3);
  const uint16_t stroke = static_cast<uint16_t>(tokens::kStroke);
  if (width <= 2 * stroke || height <= 2 * stroke) return false;
  box_.assign(static_cast<size_t>(width) * height, kClear);
  for (uint16_t y = 0; y < height; ++y) {
    for (uint16_t x = 0; x < width; ++x) {
      const bool edge = x < stroke || y < stroke || x >= width - stroke || y >= height - stroke;
      if (edge) box_[static_cast<size_t>(y) * width + x] = kSolid;
    }
  }
  out->coverage = box_.data();
  out->width = width;
  out->height = height;
  out->xoff = 0;
  out->yoff = static_cast<int16_t>(-static_cast<int16_t>(height));
  out->advance = static_cast<int16_t>(width);
  return true;
}

int16_t FamilyGlyphSource::advance(uint32_t codepoint, uint16_t pixelSize) {
  if (first_.covers(codepoint)) return first_.advance(codepoint, pixelSize);
  if (second_.covers(codepoint)) return second_.advance(codepoint, pixelSize);
  return boxAdvance(pixelSize);
}

struct FontBindings::Faces {
  ffont::FtFont sans;
  ffont::FtFont sansStrong;
  ffont::FtFont serifChrome;
  ffont::FtFont serifReading;
  ThresholdGlyphSource sansCut{sans, tokens::kGlyphThreshold};
  ThresholdGlyphSource strongCut{sansStrong, tokens::kGlyphThreshold};
  ThresholdGlyphSource serifCut{serifChrome, tokens::kGlyphThreshold};
  CoverageGlyphSource serifGray{serifReading};
  CoverageGlyphSource sansGray{sans};
  FamilyGlyphSource regular{sansCut, serifCut};
  FamilyGlyphSource strong{strongCut, serifCut};
  FamilyGlyphSource reading{serifGray, sansGray};
  CoverageGlyphSource strongGray{sansStrong};
  CoverageGlyphSource serifChromeGray{serifChrome};
  FamilyGlyphSource regularSmooth{sansGray, serifChromeGray};
  FamilyGlyphSource strongSmooth{strongGray, serifChromeGray};
  bool smooth = false;
};

FontBindings::FontBindings() = default;
FontBindings::~FontBindings() = default;

namespace {

void bindChromeRole(fui::DisplayTarget& display, FontBindings::Faces& faces, uint8_t role) {
  const bool isStrong = role >= kSizesPerWeight;
  ffont::FtFont& face = isStrong ? faces.sansStrong : faces.sans;
  const uint16_t size = kChromeSizes[role % kSizesPerWeight];
  fui::RuntimeGlyphSource& cut = isStrong ? faces.strong : faces.regular;
  fui::RuntimeGlyphSource& gray = isStrong ? faces.strongSmooth : faces.regularSmooth;
  display.setFont(role, faces.smooth ? gray : cut, size, face.lineHeight(size), face.ascent(size));
}

}  // namespace

bool bindFonts(fui::DisplayTarget& display, const FontSet& fonts, FontBindings* out) {
  auto faces = std::make_unique<FontBindings::Faces>();
  faces->smooth = fonts.smooth;
  if (!initFace(faces->sans, fonts.sans, true, fonts.sansWeight) ||
      !initFace(faces->sansStrong, fonts.sansStrong, true, fonts.strongWeight) ||
      !initFace(faces->serifChrome, fonts.serif, true) || !initFace(faces->serifReading, fonts.serif, false)) {
    return false;
  }
  for (uint8_t role = 0; role < kChromeRoleCount; ++role) {
    bindChromeRole(display, *faces, role);
    out->chrome[role] = role;
  }
  out->readingSlot = static_cast<fui::FontId>(kChromeRoleCount - 1);
  out->serif = fonts.serif;
  out->smooth = fonts.smooth;
  out->faces = std::move(faces);
  return true;
}

fui::FontId fontId(const FontBindings& bindings, FontRole role) {
  return role == FontRole::Reading ? bindings.readingSlot : bindings.chrome[static_cast<uint8_t>(role)];
}

uint16_t pixelSize(FontRole role) {
  return role == FontRole::Reading ? tokens::kReaderTextDefault
                                   : kChromeSizes[static_cast<uint8_t>(role) % kSizesPerWeight];
}

uint8_t missingGlyphs(const FontBindings& bindings, const char* utf8) {
  const FontBindings::Faces& faces = *bindings.faces;
  uint8_t missing = 0;
  const auto* p = reinterpret_cast<const uint8_t*>(utf8);
  while (*p != 0) {
    // The toolkit's decoder: an astral character becomes '?', a stray byte is taken as it is.
    uint32_t codepoint = *p;
    uint8_t length = 1;
    if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
      codepoint = ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu);
      length = 2;
    } else if ((p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
      codepoint = ((p[0] & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) | (p[2] & 0x3Fu);
      length = 3;
    } else if ((p[0] & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
      codepoint = '?';
      length = 4;
    }
    p += length;
    if (!faces.sans.hasGlyph(codepoint) && !faces.serifChrome.hasGlyph(codepoint) && missing < UINT8_MAX) ++missing;
  }
  return missing;
}

int16_t lendReadingFont(fui::DisplayTarget& display, const FontBindings& bindings, uint16_t sizePx) {
  FontBindings::Faces& faces = *bindings.faces;
  const int16_t ascent = faces.serifReading.ascent(sizePx);
  display.setFont(bindings.readingSlot, faces.reading, sizePx, faces.serifReading.lineHeight(sizePx), ascent);
  return ascent;
}

void restoreChromeFont(fui::DisplayTarget& display, const FontBindings& bindings) {
  bindChromeRole(display, *bindings.faces, static_cast<uint8_t>(bindings.readingSlot));
}

}  // namespace dink::ui
