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

constexpr Tone other(Tone tone) { return tone == Tone::Ink ? Tone::Paper : Tone::Ink; }

fui::Paint paint(Tone tone);

// The same colour for a toolkit part that takes no paint.
fui::Color shade(Tone tone);

// How a toolkit part paints the box of a control.
enum class BoxLook : uint8_t { Bare, Outline, Filled };

// One look in every state of the set: a component chooses the look from the
// state itself, so the toolkit's own focus and disabled styles are never used.
// `ground` is what the box stands on.
fui::StyleSet boxStyles(const Canvas& canvas, BoxLook look, Tone ground = Tone::Paper);

// What is drawn on a box of that look.
constexpr Tone toneOn(BoxLook look, Tone ground = Tone::Paper) {
  return look == BoxLook::Filled ? ground : other(ground);
}

// What a press turns a box of that look into.
constexpr BoxLook pressed(BoxLook look) { return look == BoxLook::Filled ? BoxLook::Outline : BoxLook::Filled; }

// The ring key focus shows, outside `around`.
void focusRing(Canvas& canvas, fui::Rect around, Tone tone = Tone::Ink);

// The corner of an outline `gap` outside a box of the look's own corner: it
// clears a square corner inside it.
uint8_t cornerAround(const Canvas& canvas, int16_t gap);

// `rect` widened to the edges of the screen, and up or down to its edge.
enum class Bleed : uint8_t { Sides, Up, Down };
fui::Rect bleed(const Canvas& canvas, fui::Rect rect, Bleed to);

// The box of a control that cannot be used.
void disabledBox(Canvas& canvas, fui::Rect rect);

}  // namespace dink::ui
