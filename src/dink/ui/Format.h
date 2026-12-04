#pragma once

#include <cstddef>
#include <cstdint>

#include "dink/ui/Canvas.h"
#include "dink/ui/Strings.h"

namespace dink::ui {

// The text of a number a view shows. Each writes at most `size` bytes with
// the terminator, keeping what fits; tokens::kTextBytes holds every one.

// "48%" for 48.
void formatPercent(char* out, size_t size, uint8_t percent);

// A book's progress: "48%" for 480. 100% is shown only at the end.
void formatProgress(char* out, size_t size, uint16_t permille);

// "21:04" for minute 1264 of the day.
void formatClock(char* out, size_t size, uint16_t minuteOfDay);

// An entry of the string table with "%1" and "%2" replaced by the numbers,
// grouped in thousands as the language writes them: "Reading (5,012)".
void formatText(char* out, size_t size, StringId pattern, Lang lang, uint32_t first, uint32_t second = 0);

}  // namespace dink::ui
