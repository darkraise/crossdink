#include "Record.h"

namespace dink::ui {

namespace {

constexpr char kHex[] = "0123456789abcdef";
constexpr unsigned char kFirstPrintable = 0x20;

void appendRect(std::string& out, fui::Rect rect) {
  out += '[';
  out += std::to_string(rect.x);
  out += ',';
  out += std::to_string(rect.y);
  out += ',';
  out += std::to_string(rect.width);
  out += ',';
  out += std::to_string(rect.height);
  out += ']';
}

void appendRects(std::string& out, const std::vector<fui::Rect>& rects) {
  out += '[';
  for (size_t i = 0; i < rects.size(); ++i) {
    if (i > 0) out += ',';
    appendRect(out, rects[i]);
  }
  out += ']';
}

void appendBool(std::string& out, bool value) { out += value ? "true" : "false"; }

// UTF-8 passes through; JSON needs only the quote, the backslash and the
// control characters escaped.
void appendString(std::string& out, const std::string& text) {
  out += '"';
  for (const char ch : text) {
    const unsigned char byte = static_cast<unsigned char>(ch);
    if (ch == '"' || ch == '\\') {
      out += '\\';
      out += ch;
    } else if (byte < kFirstPrintable) {
      out += "\\u00";
      out += kHex[byte >> 4];
      out += kHex[byte & 0x0F];
    } else {
      out += ch;
    }
  }
  out += '"';
}

}  // namespace

std::string toJson(const Record& record) {
  std::string out = "{\"targets\":[";
  for (size_t i = 0; i < record.targets.size(); ++i) {
    const RecordedTarget& target = record.targets[i];
    if (i > 0) out += ',';
    out += "{\"hit\":";
    appendRect(out, target.hit);
    out += ",\"action\":" + std::to_string(target.action);
    out += ",\"value\":" + std::to_string(target.value);
    out += ",\"layer\":" + std::to_string(target.layer);
    out += ",\"key\":";
    appendBool(out, target.key);
    out += '}';
  }
  out += "],\"droppedTargets\":" + std::to_string(record.droppedTargets) + ",\"imageRects\":";
  appendRects(out, record.imageRects);
  out += ",\"textRects\":";
  appendRects(out, record.textRects);
  out += ",\"truncatedLabels\":[";
  for (size_t i = 0; i < record.truncatedLabels.size(); ++i) {
    if (i > 0) out += ',';
    out += std::to_string(record.truncatedLabels[i]);
  }
  out += "],\"labels\":[";
  for (size_t i = 0; i < record.labels.size(); ++i) {
    const RecordedLabel& label = record.labels[i];
    if (i > 0) out += ',';
    out += "{\"rect\":";
    appendRect(out, label.rect);
    out += ",\"stringId\":" + std::to_string(label.stringId);
    out += ",\"text\":";
    appendString(out, label.text);
    out += ",\"lines\":" + std::to_string(label.lines);
    out += ",\"ellipsised\":";
    appendBool(out, label.ellipsised);
    out += ",\"missingGlyphs\":" + std::to_string(label.missingGlyphs);
    out += '}';
  }
  out += "],\"pager\":";
  appendBool(out, record.pager);
  out += ",\"scrollIndicator\":";
  appendBool(out, record.scrollIndicator);
  out += "}\n";
  return out;
}

}  // namespace dink::ui
