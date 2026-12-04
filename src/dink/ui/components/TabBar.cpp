#include "TabBar.h"

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

namespace dink::ui {

namespace {

constexpr StringId kTabLabels[tokens::kTabCount] = {StringId::Home, StringId::Library, StringId::Stats,
                                                    StringId::Settings};

}  // namespace

void tabBar(Canvas& canvas, UiFrame& frame, fui::Rect rect, const TabBarProps& props) {
  rule(canvas, fui::Rect{rect.x, rect.y, rect.width, tokens::kStroke});

  fui::Rect slots[tokens::kTabCount];
  splitRow(rect, tokens::kTabCount, 0, slots);
  // The tabs are drawn touching; their hit areas keep the gap between them.
  const int16_t hitInset = tokens::kTargetGap / 2;
  // The focus ring has to stay on the screen, so the pill leaves room for it.
  const int16_t pillInset = static_cast<int16_t>(tokens::kFocusRingGap + tokens::kFocusRingWidth);

  for (uint8_t i = 0; i < tokens::kTabCount; ++i) {
    const fui::Rect slot = slots[i];
    const fui::Rect hit{static_cast<int16_t>(slot.x + hitInset), slot.y,
                        static_cast<int16_t>(slot.width - 2 * hitInset), slot.height};
    targetWithHit(canvas, frame, slot, hit, Action::OpenTab, i, props.layer);
    const fui::State state = frame.stateFor(static_cast<fui::ActionId>(Action::OpenTab), i);

    const bool current = i == props.current;
    BoxLook look = current ? BoxLook::Filled : BoxLook::Bare;
    if (fui::hasState(state, fui::StateActive)) look = BoxLook::Outline;

    // The toolkit paints one pill; it is given no action and no label.
    const fui::Rect pill = inset(slot, pillInset);
    fui::TabItem item;
    fui::TabBarProps bar;
    bar.tabs = &item;
    bar.count = 1;
    bar.tabStyles = boxStyles(look);
    bar.tabInset = fui::Insets{};
    bar.contentInset = fui::Insets{};
    fui::tabBar(frame, pill, bar);

    label(canvas, pill, kTabLabels[i], current ? FontRole::CaptionStrong : FontRole::Caption, Align::Centre,
          toneOn(look));
    if (fui::hasState(state, fui::StateFocused)) focusRing(canvas, pill);
  }
}

}  // namespace dink::ui
