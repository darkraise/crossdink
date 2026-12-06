#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "Toolkit.h"

namespace dink::ui {

// A glyph source that can say whether its face holds a character, so a chain
// can tell a missing glyph from one with no advance.
class FaceGlyphSource : public fui::RuntimeGlyphSource {
 public:
  virtual bool covers(uint32_t codepoint) const = 0;
};

// Chrome text: every glyph pixel is solid ink or paper, whatever the glyph's
// size, so a 1-bit refresh shows what the 16-level frame holds.
class ThresholdGlyphSource final : public FaceGlyphSource {
 public:
  ThresholdGlyphSource(ffont::RasterFont& font, uint8_t threshold) : font_(font), threshold_(threshold) {}

  bool glyph(uint32_t codepoint, uint16_t pixelSize, Glyph* out) override;
  int16_t advance(uint32_t codepoint, uint16_t pixelSize) override;
  bool covers(uint32_t codepoint) const override { return font_.hasGlyph(codepoint); }

 private:
  ffont::RasterFont& font_;
  uint8_t threshold_;
  // Sized to the glyph in hand: the toolkit's own threshold source leaves a
  // glyph above 64x64 pixels uncut.
  std::vector<uint8_t> cut_;
};

// Reading text: the rasteriser's coverage is kept, and the 16-level frame
// shows it as gray levels.
class CoverageGlyphSource final : public FaceGlyphSource {
 public:
  explicit CoverageGlyphSource(ffont::RasterFont& font) : font_(font) {}

  bool glyph(uint32_t codepoint, uint16_t pixelSize, Glyph* out) override;
  int16_t advance(uint32_t codepoint, uint16_t pixelSize) override;
  bool covers(uint32_t codepoint) const override { return font_.hasGlyph(codepoint); }

 private:
  ffont::RasterFont& font_;
};

// Draws a character from the first family that holds it. One neither family
// holds is a box as wide as its advance.
class FamilyGlyphSource final : public fui::RuntimeGlyphSource {
 public:
  FamilyGlyphSource(FaceGlyphSource& first, FaceGlyphSource& second) : first_(first), second_(second) {}

  bool glyph(uint32_t codepoint, uint16_t pixelSize, Glyph* out) override;
  int16_t advance(uint32_t codepoint, uint16_t pixelSize) override;

 private:
  FaceGlyphSource& first_;
  FaceGlyphSource& second_;
  std::vector<uint8_t> box_;
};

enum class FontRole : uint8_t {
  Caption,
  Body,
  Title,
  Heading,
  CaptionStrong,
  BodyStrong,
  TitleStrong,
  HeadingStrong,
  Reading
};

inline constexpr uint8_t kChromeRoleCount = 8;

// The views never read a file: whoever owns the bytes passes them in, and
// they must outlive the bindings.
struct FontBytes {
  const uint8_t* data = nullptr;
  uint32_t size = 0;
};

struct FontSet {
  FontBytes sans;
  FontBytes sansStrong;
  FontBytes serif;
  // The design weight of each sans face, for a file that holds every weight;
  // a file of one weight ignores it.
  uint16_t sansWeight = tokens::kSansWeight;
  uint16_t strongWeight = tokens::kStrongWeight;
  // Chrome text keeps the coverage of its edges instead of being cut to
  // solid ink, and rounded corners are drawn at their coverage.
  bool smooth = tokens::kChromeSmooth;
};

// The faces behind the font roles and the toolkit slot each role draws from.
// It must outlive every draw on the display target it was bound to.
struct FontBindings {
  FontBindings();
  ~FontBindings();
  FontBindings(const FontBindings&) = delete;
  FontBindings& operator=(const FontBindings&) = delete;

  fui::FontId chrome[kChromeRoleCount] = {};
  // All eight slots belong to chrome roles; reading text borrows this one for
  // the length of a readingText call.
  fui::FontId readingSlot = 0;
  FontBytes serif;
  // What the set these were bound from asked for.
  bool smooth = false;

  struct Faces;
  std::unique_ptr<Faces> faces;
};

// Binds the eight chrome roles to the display target's slots 0 to 7. False
// when a face cannot be parsed or the build lacks the hinting mode asked for.
bool bindFonts(fui::DisplayTarget& display, const FontSet& fonts, FontBindings* out);

// The toolkit font of a role; for Reading, the slot readingText borrows.
fui::FontId fontId(const FontBindings& bindings, FontRole role);

// The token size of a chrome role. Reading text has no fixed size.
uint16_t pixelSize(FontRole role);

// How many characters of `utf8` neither family holds, so are drawn as a box.
uint8_t missingGlyphs(const FontBindings& bindings, const char* utf8);

// Lends the reading slot to the serif face at `sizePx` and returns that
// face's ascent; restoreChromeFont gives the slot back to its chrome role.
int16_t lendReadingFont(fui::DisplayTarget& display, const FontBindings& bindings, uint16_t sizePx);
void restoreChromeFont(fui::DisplayTarget& display, const FontBindings& bindings);

}  // namespace dink::ui
