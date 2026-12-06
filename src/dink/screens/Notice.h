#pragma once

#include <cstdint>

#include "dink/ui/Actions.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/Strings.h"
#include "dink/ui/Toolkit.h"

namespace dink {

struct NoticeButton {
  ui::StringId label = ui::StringId::Count;
  // Action::None leaves the button out.
  Action action = Action::None;
};

// A screen that says one thing: a title, a message under it, and at most two
// ways on at its foot.
struct NoticeProps {
  ui::StringId title = ui::StringId::Count;
  // Fixed copy under the title. StringId::Count for none.
  ui::StringId message = ui::StringId::Count;
  // Text that holds a value, in the message's place. Null for none. With
  // `message` naming the entry it was formatted from, it is that fixed copy.
  const char* messageText = nullptr;
  // One button alone takes the whole width; of two, the primary is at the
  // end of the row.
  NoticeButton secondary;
  NoticeButton primary;
};

// Returns the room left between the message and the buttons, for what a
// screen shows of its own.
fui::Rect drawNotice(ui::Canvas& canvas, ui::UiFrame& frame, const NoticeProps& props);

}  // namespace dink
