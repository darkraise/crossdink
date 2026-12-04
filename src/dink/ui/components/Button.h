#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

enum class ButtonVariant : uint8_t { Primary, Secondary, Toggle };

struct ButtonProps {
  StringId label = StringId::Count;
  ButtonVariant variant = ButtonVariant::Secondary;
  Action action = Action::None;
  int16_t value = 0;
  uint8_t layer = 0;
  // A button that is not enabled declares no target.
  bool enabled = true;
  // A toggle that is on.
  bool checked = false;
  // What the button stands on.
  Tone ground = Tone::Paper;
};

void button(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ButtonProps& props);

// The button as it looks in `state`, declaring no target: for a component
// whose own target the button stands for.
void buttonFace(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ButtonProps& props, fui::State state);

}  // namespace dink::ui
