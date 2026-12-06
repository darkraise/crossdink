#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"

namespace dink::ui {

// Screen is the strip at the top of a screen, with the battery. The reading
// page's footer and the indexing line are the same strip without it.
enum class StatusStripVariant : uint8_t { Screen, ReadingFooter, Indexing };

struct StatusStripProps {
  StatusStripVariant variant = StatusStripVariant::Screen;
  // Text the caller has formatted; null leaves the place empty.
  const char* leading = nullptr;
  const char* trailing = nullptr;
  // The Screen variant only.
  uint8_t batteryPercent = 0;
  bool batteryLow = false;
  bool charging = false;
};

void statusStrip(Canvas& canvas, UiFrame& frame, fui::Rect rect, const StatusStripProps& props);

}  // namespace dink::ui
