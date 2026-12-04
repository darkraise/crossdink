#include "StandInText.h"

#include <cstddef>
#include <fstream>
#include <sstream>
#include <unordered_map>

#include "dink/ui/DinkTokens.h"

namespace dink::sim {

namespace {

constexpr uint16_t kRegularWeight = 400;
// A line's word count is held in a byte.
constexpr size_t kMostWords = 255;

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\r'; }

// The toolkit's decoder: an astral character becomes '?', a stray byte is
// taken as it is.
uint32_t decode(const uint8_t* p, size_t left, size_t* length) {
  if (left >= 2 && (p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
    *length = 2;
    return ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu);
  }
  if (left >= 3 && (p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
    *length = 3;
    return ((p[0] & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) | (p[2] & 0x3Fu);
  }
  if (left >= 4 && (p[0] & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
    *length = 4;
    return '?';
  }
  *length = 1;
  return p[0];
}

// The advance of each character, as the canvas's reading font reports it.
class Measure {
 public:
  Measure(ffont::FtFont& face, uint16_t sizePx) : face_(face), sizePx_(sizePx) {}

  int32_t of(uint32_t codepoint) {
    const auto known = advances_.find(codepoint);
    if (known != advances_.end()) return known->second;
    // A character the face lacks is drawn as a box half the size wide.
    const int32_t advance =
        face_.hasGlyph(codepoint) ? face_.advance(codepoint, sizePx_, ffont::StyleNone) : sizePx_ / 2;
    advances_.emplace(codepoint, advance);
    return advance;
  }

  int32_t of(const char* utf8, size_t bytes) {
    int32_t width = 0;
    const auto* p = reinterpret_cast<const uint8_t*>(utf8);
    for (size_t i = 0; i < bytes;) {
      size_t length = 1;
      width += of(decode(p + i, bytes - i, &length));
      i += length;
    }
    return width;
  }

 private:
  ffont::FtFont& face_;
  uint16_t sizePx_;
  std::unordered_map<uint32_t, int32_t> advances_;
};

struct Span {
  size_t start;
  size_t bytes;
  int32_t width;
};

struct SetLine {
  int16_t baselineY;
  uint8_t wordCount;
};

std::string read(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) return "";
  std::stringstream text;
  text << file.rdbuf();
  return text.str();
}

}  // namespace

bool layOut(ui::FontBytes serif, const char* utf8, uint16_t textSizePx, fui::Rect block, LaidOutPage* out) {
  out->text = utf8 == nullptr ? "" : utf8;
  out->words.clear();
  out->lines.clear();

  ffont::FtFont face;
  if (serif.data == nullptr || !face.init(serif.data, serif.size, tokens::kTextBody, kRegularWeight)) return false;
  const int32_t lineHeight = face.lineHeight(textSizePx);
  const int32_t ascent = face.ascent(textSizePx);
  if (lineHeight <= 0) return false;
  Measure measure(face, textSizePx);
  const int32_t space = measure.of(' ');

  const std::string& text = out->text;
  std::vector<SetLine> set;
  int32_t top = block.y;
  bool full = false;
  for (size_t at = 0; at < text.size() && !full;) {
    size_t end = text.find('\n', at);
    if (end == std::string::npos) end = text.size();
    std::vector<Span> spans;
    for (size_t p = at; p < end;) {
      while (p < end && isSpace(text[p])) ++p;
      const size_t start = p;
      while (p < end && !isSpace(text[p])) ++p;
      if (p > start) spans.push_back(Span{start, p - start, measure.of(text.data() + start, p - start)});
    }
    at = end + 1;
    if (spans.empty()) continue;
    // Half a line between paragraphs.
    if (!set.empty()) top += lineHeight / 2;

    for (size_t first = 0; first < spans.size();) {
      if (top + lineHeight > block.y + block.height) {
        full = true;
        break;
      }
      int32_t width = spans[first].width;
      size_t last = first + 1;
      while (last < spans.size() && last - first < kMostWords && width + space + spans[last].width <= block.width) {
        width += space + spans[last].width;
        ++last;
      }
      // A paragraph's last line keeps its gaps; so does a word alone.
      const int32_t gaps = static_cast<int32_t>(last - first) - 1;
      const int32_t slack = last < spans.size() && gaps > 0 ? block.width - width : 0;
      int32_t x = block.x;
      for (size_t w = first; w < last; ++w) {
        out->words.push_back(ui::ReadingWord{text.data() + spans[w].start, static_cast<uint16_t>(spans[w].bytes),
                                             static_cast<int16_t>(x)});
        x += spans[w].width + space;
        const int32_t gap = static_cast<int32_t>(w - first);
        if (slack > 0) x += slack / gaps + (gap < slack % gaps ? 1 : 0);
      }
      set.push_back(SetLine{static_cast<int16_t>(top + ascent), static_cast<uint8_t>(last - first)});
      top += lineHeight;
      first = last;
    }
  }

  // The words are all in place now, so their addresses hold.
  size_t firstWord = 0;
  for (const SetLine& line : set) {
    out->lines.push_back(ui::ReadingLine{line.baselineY, out->words.data() + firstWord, line.wordCount});
    firstWord += line.wordCount;
  }
  return !out->lines.empty();
}

std::string standInProsePath(ui::Lang lang) {
  return std::string(DINK_REPO_ROOT) + "/test/dink/fixtures/" +
         (lang == ui::Lang::Vi ? "prose-vi.txt" : "prose-en.txt");
}

const std::string& standInProse(ui::Lang lang) {
  static const std::string english = read(standInProsePath(ui::Lang::En));
  static const std::string vietnamese = read(standInProsePath(ui::Lang::Vi));
  return lang == ui::Lang::Vi ? vietnamese : english;
}

}  // namespace dink::sim
