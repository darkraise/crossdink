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
};

void button(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ButtonProps& props);

// A button that shows an icon in place of a label.
struct IconButtonProps {
  IconId icon = IconId::Count;
  Action action = Action::None;
  int16_t value = 0;
  uint8_t layer = 0;
  // Not enabled, it keeps a thin outline, shows no icon and declares no target.
  bool enabled = true;
  // Without its outline the button is the icon alone until it is pressed.
  bool outlined = true;
  // A button that shows something is set, such as a bookmark.
  bool on = false;
};

void iconButton(Canvas& canvas, UiFrame& frame, fui::Rect rect, const IconButtonProps& props);

// The button as it looks in `state`, declaring no target: for a component
// whose own target the button stands for.
void buttonFace(Canvas& canvas, UiFrame& frame, fui::Rect rect, const ButtonProps& props, fui::State state);

}  // namespace dink::ui
