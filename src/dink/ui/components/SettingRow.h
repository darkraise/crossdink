#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

enum class SettingKind : uint8_t { Value, Toggle, Stepper };

// One setting in a list: its name, and its value in the way its kind shows it.
struct SettingRowProps {
  StringId label = StringId::Count;
  SettingKind kind = SettingKind::Value;
  // The current value, formatted by the view. A toggle shows none; a value
  // too long for the row is cut, never the label.
  const char* valueText = nullptr;
  // What a tap on a value or toggle row raises. A stepper raises `stepDown`
  // and `stepUp` from its two buttons instead.
  Action action = Action::ChangeSetting;
  // What a stepper's two buttons raise.
  Action stepDown = Action::StepDown;
  Action stepUp = Action::StepUp;
  int16_t value = 0;
  uint8_t layer = 0;
  // A toggle that is on.
  bool checked = false;
  // A stepper at an end of its range: that button cannot be used.
  bool atMin = false;
  bool atMax = false;
  // Not enabled, the row declares no target: a stepper's buttons cannot be
  // used, a value row drops its chevron and a toggle is a thin empty track
  // that shows its knob.
  bool enabled = true;
};

void settingRow(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SettingRowProps& props);

}  // namespace dink::ui
