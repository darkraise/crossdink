#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Toolkit.h"

namespace dink::ui {

struct RecordedTarget {
  fui::Rect hit;
  uint16_t action = 0;
  int16_t value = 0;
  uint8_t layer = 0;
  bool key = false;
};

struct RecordedLabel {
  fui::Rect rect;
  // -1 for data text, which has no entry in the string table.
  int16_t stringId = -1;
  std::string text;
  uint8_t lines = 0;
  bool ellipsised = false;
  uint8_t missingGlyphs = 0;
};

// What one render drew, for the rules that are checked on every board.
struct Record {
  std::vector<RecordedTarget> targets;
  // Targets the frame had no room left for: they are routed to nothing.
  uint16_t droppedTargets = 0;
  std::vector<fui::Rect> imageRects;
  std::vector<fui::Rect> textRects;
  std::vector<int16_t> truncatedLabels;
  std::vector<RecordedLabel> labels;
  bool pager = false;
  bool scrollIndicator = false;
};

// One JSON object on one line: every field of the record under its own name,
// a rectangle as [x, y, width, height].
std::string toJson(const Record& record);

}  // namespace dink::ui
