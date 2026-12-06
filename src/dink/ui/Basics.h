#pragma once

#include <cstdint>

#include "Actions.h"
#include "Canvas.h"
#include "Fonts.h"
#include "Icons.h"
#include "Strings.h"
#include "Theme.h"
#include "Toolkit.h"

namespace dink::ui {

enum class Align : uint8_t { Start, Centre, End };

// The four basics: what a layout helper or a component places. They carry no
// interaction and take every size and colour from the tokens.

// A fixed label in the canvas's language, on one line. It is never shortened:
// one that does not fit is drawn whole and recorded as truncated.
void label(Canvas& canvas, fui::Rect rect, StringId id, FontRole role, Align align, Tone tone = Tone::Ink);

// A fixed label whose entry holds a number: `text` is the entry as formatText
// wrote it. It is held to the same rule as label().
void labelFormatted(Canvas& canvas, fui::Rect rect, StringId id, const char* text, FontRole role, Align align,
                    Tone tone = Tone::Ink);

// Data text, such as a book title: wrapped on spaces up to `maxLines`, the
// last line ending in an ellipsis when the text is longer. Returns the number
// of lines drawn. A block taller than `rect` starts at its top.
uint8_t labelText(Canvas& canvas, fui::Rect rect, const char* utf8, FontRole role, Align align, uint8_t maxLines,
                  Tone tone = Tone::Ink);

// Fixed copy too long for one line: `text` is the entry `id`, or was formatted
// from it. Wrapped as labelText wraps, recorded under its id, and a cut is a
// truncated label as it is for label().
uint8_t labelWrapped(Canvas& canvas, fui::Rect rect, StringId id, const char* text, FontRole role, Align align,
                     uint8_t maxLines, Tone tone = Tone::Ink);

// Reading text in the Reading role: lines someone else laid out, drawn in the
// serif face at the style's size and kept inside `block`.
void label(Canvas& canvas, fui::Rect block, const ReadingLine* lines, uint16_t lineCount, const ReadingStyle& style);

void rule(Canvas& canvas, fui::Rect rect);
void icon(Canvas& canvas, fui::Rect rect, IconId id, Tone tone = Tone::Ink);
void image(Canvas& canvas, fui::Rect rect, const GrayImage& image);

// Declares what a tap on `drawn` raises. The hit area is `drawn` grown about
// its centre to the minimum touch target; it is returned and recorded. With
// `hold`, a long press raises the same action, and the event says so.
fui::Rect target(Canvas& canvas, UiFrame& frame, fui::Rect drawn, Action action, int16_t value, uint8_t layer,
                 bool hold = false);

// As target(), with the hit area the caller gives.
fui::Rect targetWithHit(Canvas& canvas, UiFrame& frame, fui::Rect drawn, fui::Rect hit, Action action, int16_t value,
                        uint8_t layer, bool hold = false);

// A slider's track: a finger held on `hit` raises the action on every frame,
// the event carrying how far along the rectangle it is.
fui::Rect dragTarget(Canvas& canvas, UiFrame& frame, fui::Rect hit, Action action, int16_t value, uint8_t layer);

// A keyboard key: its hit area is its rectangle, with no minimum applied.
fui::Rect keyTarget(Canvas& canvas, UiFrame& frame, fui::Rect rect, Action action, int16_t value, uint8_t layer);

}  // namespace dink::ui
