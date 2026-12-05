#pragma once

#include <cstdint>

#include "dink/ui/Canvas.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Strings.h"
#include "dink/ui/Toolkit.h"
#include "dink/ui/components/SettingRow.h"

namespace dink {

// In the order the list of groups shows them.
enum class SettingsGroup : uint8_t { Reading, Display, Controls, Library, Network, Device };

// One setting of the page shown.
struct SettingsRow {
  ui::StringId label = ui::StringId::Count;
  ui::SettingKind kind = ui::SettingKind::Value;
  // The value in force, as text. Null for a toggle, and for a row that only
  // opens something.
  const char* value = nullptr;
  // A toggle that is on.
  bool checked = false;
  // A stepper at an end of its range.
  bool atMin = false;
  bool atMax = false;
};

// The view shows the rows it is given: it holds no setting and does not know
// which rows a group has.
struct SettingsState {
  // The list of the six groups, or with `inGroup` one page of `group`.
  bool inGroup = false;
  SettingsGroup group = SettingsGroup::Reading;

  // The page's rows: up to tokens::kSettingsRows when the group fits one
  // page, tokens::kSettingsPagedRows to a page when it does not.
  SettingsRow rows[tokens::kSettingsRows];
  uint8_t rowCount = 0;
  // Counted from one. The pager is left out when there is one page.
  uint32_t page = 1;
  uint32_t pageCount = 1;

  // The choice sheet stands over the page while `choiceCount` is not zero:
  // the setting it belongs to, its options and the one in force.
  ui::StringId choiceTitle = ui::StringId::Count;
  ui::StringId choices[tokens::kSettingsChoices] = {};
  uint8_t choiceCount = 0;
  uint8_t chosen = 0;
};

// A tap on a group raises Action::OpenSettingsGroup with the group's place.
// A tap on a value or toggle row raises Action::ChangeSetting, and a
// stepper's buttons Action::StepDown and Action::StepUp, each with the row's
// place on the page. An option of the choice sheet raises
// Action::ChooseOption with its place.
void drawSettings(ui::Canvas& canvas, ui::UiFrame& frame, const SettingsState& state);

}  // namespace dink
