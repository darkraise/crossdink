#pragma once

#include <cstdint>

#include "Canvas.h"
#include "Toolkit.h"

namespace dink::ui {

// The tokens as the toolkit's components read them. Light and Night share one
// set: Night inverts what is drawn.
fui::ThemeTokens toThemeTokens();

// The two colours chrome is drawn in. Night swaps them on the way to the
// screen, so a component never asks which theme it is in.
enum class Tone : uint8_t { Ink, Paper };

fui::Paint paint(Tone tone);

// How a toolkit part paints the box of a control.
enum class BoxLook : uint8_t { Bare, Outline, Filled };

// One look in every state of the set: a component chooses the look from the
// state itself, so the toolkit's own focus and disabled styles are never used.
fui::StyleSet boxStyles(BoxLook look);

// What is drawn on a box of that look.
constexpr Tone toneOn(BoxLook look) { return look == BoxLook::Filled ? Tone::Paper : Tone::Ink; }

// The corner of an outline `gap` outside a box with the token corner, so the
// two run parallel.
constexpr uint8_t cornerAround(int16_t gap) { return static_cast<uint8_t>(tokens::kRadius + gap); }

// The ring key focus shows, outside `around`, with the corner that runs
// parallel to a box of the token corner unless another is given.
void focusRing(Canvas& canvas, fui::Rect around, uint8_t corner = cornerAround(tokens::kFocusRingGap));

// The box of a control that cannot be used.
void disabledBox(Canvas& canvas, fui::Rect rect);

}  // namespace dink::ui
