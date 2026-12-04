#include "TabBar.h"

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Looks.h"

namespace dink::ui {

namespace {

constexpr StringId kTabLabels[tokens::kTabCount] = {StringId::Home, StringId::Library, StringId::Stats,
                                                    StringId::Settings};

}  // namespace

void tabBar(Canvas& canvas, UiFrame& frame, fui::Rect rect, const TabBarProps& props) {
  const Look& look = canvas.look();
  const Tone ground = look.bars;
  if (ground == Tone::Ink) {
    canvas.target().fill(bleed(canvas, rect, Bleed::Down), paint(Tone::Ink));
  } else if (!look.tabTrack) {
    rule(canvas, fui::Rect{rect.x, rect.y, rect.width, look.tabRule});
  }
  const bool underlined = look.tabMark == TabMark::Underline;

  fui::Rect slots[tokens::kTabCount];
  splitRow(rect, tokens::kTabCount, 0, slots);
  // The tabs are drawn touching; their hit areas keep the gap between them.
  const int16_t hitInset = tokens::kTargetGap / 2;
  // The focus ring has to stay on the screen, so the pill leaves room for it.
  // Inside a track it also stays clear of the track's outline.
  const int16_t ringReach = static_cast<int16_t>(tokens::kFocusRingGap + tokens::kFocusRingWidth);
  const int16_t pillInset = static_cast<int16_t>(look.tabTrack ? ringReach + tokens::kFocusRingGap : ringReach);
  if (look.tabTrack) {
    canvas.target().stroke(rect, paint(other(ground)), static_cast<uint8_t>(look.stroke),
                           cornerAround(canvas, pillInset));
  }

  for (uint8_t i = 0; i < tokens::kTabCount; ++i) {
    const fui::Rect slot = slots[i];
    const fui::Rect hit{static_cast<int16_t>(slot.x + hitInset), slot.y,
                        static_cast<int16_t>(slot.width - 2 * hitInset), slot.height};
    targetWithHit(canvas, frame, slot, hit, Action::OpenTab, i, props.layer);
    const fui::State state = frame.stateFor(static_cast<fui::ActionId>(Action::OpenTab), i);

    const bool current = i == props.current;
    BoxLook box = current && !underlined ? BoxLook::Filled : BoxLook::Bare;
    if (fui::hasState(state, fui::StateActive)) box = underlined ? BoxLook::Filled : BoxLook::Outline;

    // The toolkit paints one pill; it is given no action and no label.
    const fui::Rect pill = inset(slot, pillInset);
    fui::TabItem item;
    fui::TabBarProps bar;
    bar.tabs = &item;
    bar.count = 1;
    bar.tabStyles = boxStyles(canvas, box, ground);
    bar.tabInset = fui::Insets{};
    bar.contentInset = fui::Insets{};
    fui::tabBar(frame, pill, bar);

    const FontRole role = current ? FontRole::CaptionStrong : FontRole::Caption;
    const Tone tone = toneOn(box, ground);
    label(canvas, pill, kTabLabels[i], role, Align::Centre, tone);
    if (current && underlined) {
      const int16_t width = textWidth(canvas, tr(kTabLabels[i], canvas.lang()), role);
      canvas.target().fill(
          fui::Rect{static_cast<int16_t>(pill.x + (pill.width - width) / 2),
                    static_cast<int16_t>(pill.y + (pill.height + lineHeight(canvas, role)) / 2 + tokens::kSpace1),
                    width, look.tabUnderline},
          paint(tone));
    }
    if (fui::hasState(state, fui::StateFocused)) focusRing(canvas, pill, other(ground));
  }
}

}  // namespace dink::ui
