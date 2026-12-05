#include "dink/screens/FirstRunSetup.h"

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/SettingRow.h"

namespace dink {

namespace {

using ui::Align;
using ui::FontRole;
using ui::StringId;

constexpr FontRole kCountRole = FontRole::Caption;
constexpr FontRole kTitleRole = FontRole::TitleStrong;
constexpr FontRole kZoneRole = FontRole::Caption;

// In the order of SetupStep.
constexpr StringId kTitles[tokens::kSetupSteps] = {StringId::Language, StringId::ReadingFont, StringId::TapZones};

// What a tap does in each zone of the page, from the left, for the right hand.
constexpr StringId kZones[tokens::kTapZoneCount] = {StringId::ZonePrevious, StringId::ZoneMenu, StringId::ZoneNext};

// The full width of `body`, `height` tall, from `y`.
fui::Rect band(fui::Rect body, int16_t y, int16_t height) { return fui::Rect{body.x, y, body.width, height}; }

// A button as tall as a button, in the middle of a row as tall as a target.
fui::Rect buttonIn(fui::Rect row) {
  return fui::Rect{row.x, static_cast<int16_t>(row.y + (row.height - tokens::kButtonHeight) / 2), row.width,
                   tokens::kButtonHeight};
}

struct Places {
  fui::Rect count;
  fui::Rect title;
  // What the step asks, between the title and the buttons.
  fui::Rect content;
  fui::Rect foot;
};

Places placesOn(ui::Canvas& canvas) {
  const fui::Rect body = ui::screenBody(canvas);
  Places at;
  at.count = band(body, body.y, ui::lineHeight(canvas, kCountRole));
  at.title = band(body, static_cast<int16_t>(at.count.bottom() + tokens::kSpace1), ui::lineHeight(canvas, kTitleRole));
  at.foot = band(body, static_cast<int16_t>(body.bottom() - tokens::kTouchTarget), tokens::kTouchTarget);
  const int16_t top = static_cast<int16_t>(at.title.bottom() + tokens::kSpace4);
  at.content = band(body, top, static_cast<int16_t>(at.foot.y - tokens::kSpace4 - top));
  return at;
}

fui::Rect rowAt(fui::Rect content, uint8_t place) {
  return band(content, static_cast<int16_t>(content.y + place * tokens::kRowHeight), tokens::kRowHeight);
}

// Under the step's one row of controls.
fui::Rect underFirstRow(fui::Rect content, int16_t height) {
  return band(content, static_cast<int16_t>(rowAt(content, 0).bottom() + tokens::kSpace3), height);
}

void choice(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect row, StringId label, int16_t place, bool chosen) {
  ui::ButtonProps props;
  props.label = label;
  props.variant = ui::ButtonVariant::Toggle;
  props.checked = chosen;
  props.action = Action::SetupChoose;
  props.value = place;
  ui::button(canvas, frame, buttonIn(row), props);
}

void drawLanguage(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect content, const FirstRunSetupState& state) {
  choice(canvas, frame, rowAt(content, 0), StringId::English, 0, state.language == ui::Lang::En);
  choice(canvas, frame, rowAt(content, 1), StringId::Vietnamese, 1, state.language == ui::Lang::Vi);
}

void drawFont(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect content, const FirstRunSetupState& state) {
  ui::SettingRowProps row;
  row.label = StringId::Font;
  row.valueText = state.fontName;
  row.action = Action::SetupChoose;
  ui::settingRow(canvas, frame, rowAt(content, 0), row);
  if (state.sample != nullptr && state.sampleLineCount > 0) {
    ui::label(canvas, underFirstRow(content, tokens::kSetupSampleHeight), state.sample, state.sampleLineCount,
              ui::ReadingStyle{state.sampleSizePx});
  }
}

// The page as three zones side by side, each named by what a tap there does.
void drawZones(ui::Canvas& canvas, fui::Rect diagram, bool leftHanded) {
  const int16_t stroke = tokens::kStroke;
  ui::rule(canvas, fui::Rect{diagram.x, diagram.y, diagram.width, stroke});
  ui::rule(canvas, fui::Rect{diagram.x, static_cast<int16_t>(diagram.bottom() - stroke), diagram.width, stroke});
  ui::rule(canvas, fui::Rect{diagram.x, diagram.y, stroke, diagram.height});
  ui::rule(canvas, fui::Rect{static_cast<int16_t>(diagram.right() - stroke), diagram.y, stroke, diagram.height});

  fui::Rect zones[tokens::kTapZoneCount];
  ui::splitRow(diagram, tokens::kTapZoneCount, 0, zones);
  for (uint8_t i = 0; i < tokens::kTapZoneCount; ++i) {
    if (i > 0) ui::rule(canvas, fui::Rect{zones[i].x, diagram.y, stroke, diagram.height});
    const uint8_t named = leftHanded ? static_cast<uint8_t>(tokens::kTapZoneCount - 1 - i) : i;
    ui::label(canvas, zones[i], kZones[named], kZoneRole, Align::Centre);
  }
}

void drawTapZones(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect content, const FirstRunSetupState& state) {
  fui::Rect hands[2];
  ui::splitRow(rowAt(content, 0), 2, tokens::kTargetGap, hands);
  choice(canvas, frame, hands[0], StringId::RightHand, 0, !state.leftHanded);
  choice(canvas, frame, hands[1], StringId::LeftHand, 1, state.leftHanded);
  drawZones(canvas, underFirstRow(content, tokens::kZoneDiagramHeight), state.leftHanded);
}

void drawFoot(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect foot, uint8_t place) {
  fui::Rect halves[2];
  ui::splitRow(foot, 2, tokens::kTargetGap, halves);

  ui::ButtonProps back;
  back.label = StringId::Back;
  back.action = Action::SetupBack;
  // Nothing comes before the first step.
  back.enabled = place > 0;
  ui::button(canvas, frame, buttonIn(halves[0]), back);

  const bool last = place + 1 == tokens::kSetupSteps;
  ui::ButtonProps next;
  next.label = last ? StringId::StartReading : StringId::Next;
  next.variant = ui::ButtonVariant::Primary;
  next.action = last ? Action::SetupFinish : Action::SetupNext;
  ui::button(canvas, frame, buttonIn(halves[1]), next);
}

}  // namespace

fui::Rect setupSampleBlock(ui::Canvas& canvas) {
  return underFirstRow(placesOn(canvas).content, tokens::kSetupSampleHeight);
}

void drawFirstRunSetup(ui::Canvas& canvas, ui::UiFrame& frame, const FirstRunSetupState& state) {
  const Places at = placesOn(canvas);
  const uint8_t place = static_cast<uint8_t>(state.step);

  char count[tokens::kTextBytes];
  ui::formatText(count, sizeof(count), StringId::StepOf, canvas.lang(), static_cast<uint32_t>(place + 1),
                 tokens::kSetupSteps);
  ui::labelFormatted(canvas, at.count, StringId::StepOf, count, kCountRole, Align::Start);
  ui::label(canvas, at.title, kTitles[place < tokens::kSetupSteps ? place : 0], kTitleRole, Align::Start);

  // Targets are declared in reading order, which is the order focus moves in.
  switch (state.step) {
    case SetupStep::Language:
      drawLanguage(canvas, frame, at.content, state);
      break;
    case SetupStep::Font:
      drawFont(canvas, frame, at.content, state);
      break;
    case SetupStep::TapZones:
      drawTapZones(canvas, frame, at.content, state);
      break;
  }
  drawFoot(canvas, frame, at.foot, place);
}

}  // namespace dink
