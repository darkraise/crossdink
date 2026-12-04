#pragma once

#include <cstdint>

#include "Canvas.h"
#include "Toolkit.h"

namespace dink::ui {

fui::Rect inset(fui::Rect rect, int16_t by);

// `count` equal rectangles side by side, `gap` apart, written to `out`.
// Pixels that do not divide evenly are left in equal parts at both ends.
void splitRow(fui::Rect rect, uint8_t count, int16_t gap, fui::Rect* out);
void splitColumn(fui::Rect rect, uint8_t count, int16_t gap, fui::Rect* out);

// The screen inside its margins.
fui::Rect screenBody(const Canvas& canvas);

}  // namespace dink::ui
