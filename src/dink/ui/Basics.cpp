#include "Basics.h"

#include <string>
#include <vector>

#include "Compose.h"
#include "DinkTokens.h"

namespace dink::ui {

namespace {

// The toolkit draws U+2026 as three of a bitmap font's dots, which a face
// bound at run time does not have, so the ellipsis is three full stops.
constexpr char kEllipsis[] = "...";
constexpr uint8_t kContinuationMask = 0xC0;
constexpr uint8_t kContinuationBits = 0x80;

fui::TextAlign toolkitAlign(Align align) {
  switch (align) {
    case Align::Start:
      return fui::TextAlign::Left;
    case Align::Centre:
      return fui::TextAlign::Center;
    case Align::End:
      break;
  }
  return fui::TextAlign::Right;
}

int16_t widthOf(Canvas& canvas, const fui::TextStyle& style, const std::string& text) {
  return canvas.target().measureText(style.font, text.c_str(), style).width;
}

void dropLastCharacter(std::string& text) {
  while (!text.empty()) {
    const uint8_t byte = static_cast<uint8_t>(text.back());
    text.pop_back();
    if ((byte & kContinuationMask) != kContinuationBits) return;
  }
}

void trimSpaces(std::string& text) {
  while (!text.empty() && text.back() == ' ') text.pop_back();
}

// Breaks `text` into at most `maxLines` lines no wider than `width`. Returns
// whether the last line had to be cut short.
bool wrap(Canvas& canvas, const fui::TextStyle& style, const std::string& text, int16_t width, uint8_t maxLines,
          std::vector<std::string>* lines) {
  size_t at = 0;
  while (at < text.size() && text[at] == ' ') ++at;
  while (at < text.size()) {
    const bool last = lines->size() + 1 >= maxLines;
    std::string line;
    size_t next = at;
    while (next < text.size()) {
      size_t end = text.find(' ', next);
      if (end == std::string::npos) end = text.size();
      const std::string candidate = text.substr(at, end - at);
      if (widthOf(canvas, style, candidate) > width) break;
      line = candidate;
      next = end;
      while (next < text.size() && text[next] == ' ') ++next;
    }
    if (next >= text.size()) {
      lines->push_back(line);
      return false;
    }
    if (last) {
      // Fill the line with what follows, then cut until the ellipsis fits.
      line = text.substr(at);
      while (!line.empty() && widthOf(canvas, style, line + kEllipsis) > width) {
        dropLastCharacter(line);
        trimSpaces(line);
      }
      lines->push_back(line + kEllipsis);
      return true;
    }
    if (line.empty()) {
      // One word wider than the line: break inside it.
      line = text.substr(at, text.find(' ', at) - at);
      while (line.size() > 1 && widthOf(canvas, style, line) > width) dropLastCharacter(line);
      next = at + line.size();
    }
    lines->push_back(line);
    at = next;
  }
  return false;
}

void recordLabel(Canvas& canvas, fui::Rect rect, int16_t stringId, const char* text, uint8_t lines, bool ellipsised) {
  Record* record = canvas.record();
  if (record == nullptr) return;
  RecordedLabel entry;
  entry.rect = rect;
  entry.stringId = stringId;
  entry.text = text;
  entry.lines = lines;
  entry.ellipsised = ellipsised;
  entry.missingGlyphs = missingGlyphs(canvas.fonts(), text);
  record->labels.push_back(entry);
}

fui::Rect declare(Canvas& canvas, UiFrame& frame, fui::Rect hit, Action action, int16_t value, uint8_t layer, bool key,
                  uint16_t inputMask = fui::InputDefault) {
  const bool routed = frame.hit(hit, static_cast<fui::ActionId>(action), value, inputMask);
  if (Record* record = canvas.record()) {
    if (!routed && action != Action::None) {
      ++record->droppedTargets;
      return hit;
    }
    RecordedTarget entry;
    entry.hit = hit;
    entry.action = static_cast<uint16_t>(action);
    entry.value = value;
    entry.layer = layer;
    entry.key = key;
    record->targets.push_back(entry);
  }
  return hit;
}

// A long press reaches only a target that asks for it.
uint16_t maskFor(bool hold) {
  const uint16_t tap = fui::InputDefault;
  return hold ? static_cast<uint16_t>(tap | fui::InputLongPress) : tap;
}

// `length` grown to `minimum` about its middle.
void grow(int16_t* start, int16_t* length, int16_t minimum) {
  if (*length >= minimum) return;
  *start = static_cast<int16_t>(*start - (minimum - *length) / 2);
  *length = minimum;
}

}  // namespace

void label(Canvas& canvas, fui::Rect rect, StringId id, FontRole role, Align align, Tone tone) {
  labelFormatted(canvas, rect, id, tr(id, canvas.lang()), role, align, tone);
}

void labelFormatted(Canvas& canvas, fui::Rect rect, StringId id, const char* text, FontRole role, Align align,
                    Tone tone) {
  fui::TextStyle style;
  style.font = fontId(canvas.fonts(), role);
  style.color = paint(tone).color;
  style.align = toolkitAlign(align);
  const int16_t width = widthOf(canvas, style, text);
  fui::Rect drawn = rect;
  if (width > rect.width) {
    // Drawn whole, so a board shows the overflow the record reports.
    drawn.width = width;
    style.align = fui::TextAlign::Left;
    if (Record* record = canvas.record()) record->truncatedLabels.push_back(static_cast<int16_t>(id));
  }
  canvas.target().text(drawn, text, style);
  recordLabel(canvas, rect, static_cast<int16_t>(id), text, 1, false);
}

namespace {

uint8_t wrapped(Canvas& canvas, fui::Rect rect, int16_t stringId, const char* utf8, FontRole role, Align align,
                uint8_t maxLines, Tone tone) {
  fui::TextStyle style;
  style.font = fontId(canvas.fonts(), role);
  style.color = paint(tone).color;
  style.align = toolkitAlign(align);
  std::vector<std::string> lines;
  const bool ellipsised = wrap(canvas, style, composed(utf8), rect.width, maxLines > 0 ? maxLines : 1, &lines);

  const int16_t lineHeight = canvas.target().lineHeight(style.font);
  const int blockHeight = lineHeight * static_cast<int>(lines.size());
  int16_t y = static_cast<int16_t>(rect.y + (rect.height > blockHeight ? (rect.height - blockHeight) / 2 : 0));
  for (const std::string& line : lines) {
    canvas.target().text(fui::Rect{rect.x, y, rect.width, lineHeight}, line.c_str(), style);
    y = static_cast<int16_t>(y + lineHeight);
  }
  recordLabel(canvas, rect, stringId, utf8, static_cast<uint8_t>(lines.size()), ellipsised);
  if (ellipsised && stringId >= 0) {
    if (Record* record = canvas.record()) record->truncatedLabels.push_back(stringId);
  }
  return static_cast<uint8_t>(lines.size());
}

}  // namespace

uint8_t labelText(Canvas& canvas, fui::Rect rect, const char* utf8, FontRole role, Align align, uint8_t maxLines,
                  Tone tone) {
  return wrapped(canvas, rect, -1, utf8, role, align, maxLines, tone);
}

uint8_t labelWrapped(Canvas& canvas, fui::Rect rect, StringId id, const char* text, FontRole role, Align align,
                     uint8_t maxLines, Tone tone) {
  return wrapped(canvas, rect, static_cast<int16_t>(id), text, role, align, maxLines, tone);
}

void label(Canvas& canvas, fui::Rect block, const ReadingLine* lines, uint16_t lineCount, const ReadingStyle& style) {
  canvas.readingText(block, lines, lineCount, style);
}

void rule(Canvas& canvas, fui::Rect rect) { canvas.target().fill(rect, paint(Tone::Ink)); }

void icon(Canvas& canvas, fui::Rect rect, IconId id, Tone tone) {
  if (id >= IconId::Count) return;
  fui::BitmapRef bitmap;
  bitmap.data = iconMask(id).bits;
  bitmap.width = static_cast<uint16_t>(tokens::kIconSize);
  bitmap.height = static_cast<uint16_t>(tokens::kIconSize);
  bitmap.format = fui::BitmapFormat::BW1;
  canvas.target().bitmap(rect, bitmap, fui::BitmapMode::Center, paint(tone));
}

void image(Canvas& canvas, fui::Rect rect, const GrayImage& image) { canvas.image(rect, image); }

fui::Rect target(Canvas& canvas, UiFrame& frame, fui::Rect drawn, Action action, int16_t value, uint8_t layer,
                 bool hold) {
  fui::Rect hit = drawn;
  grow(&hit.x, &hit.width, tokens::kTouchTarget);
  grow(&hit.y, &hit.height, tokens::kTouchTarget);
  return declare(canvas, frame, hit, action, value, layer, false, maskFor(hold));
}

fui::Rect targetWithHit(Canvas& canvas, UiFrame& frame, fui::Rect, fui::Rect hit, Action action, int16_t value,
                        uint8_t layer, bool hold) {
  return declare(canvas, frame, hit, action, value, layer, false, maskFor(hold));
}

fui::Rect dragTarget(Canvas& canvas, UiFrame& frame, fui::Rect hit, Action action, int16_t value, uint8_t layer) {
  return declare(canvas, frame, hit, action, value, layer, false, fui::InputDefault | fui::InputDrag);
}

fui::Rect keyTarget(Canvas& canvas, UiFrame& frame, fui::Rect rect, Action action, int16_t value, uint8_t layer) {
  return declare(canvas, frame, rect, action, value, layer, true);
}

}  // namespace dink::ui
