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

// A place in a book as the reader's bars name it: "71 %" for 710.
void formatPlace(char* out, size_t size, uint16_t permille);

// "21:04" for minute 1264 of the day.
void formatClock(char* out, size_t size, uint16_t minuteOfDay);

// An entry of the string table with "%1" and "%2" replaced by the numbers,
// grouped in thousands as the language writes them: "Reading (5,012)".
void formatText(char* out, size_t size, StringId pattern, Lang lang, uint32_t first, uint32_t second = 0);

// An entry of the string table with "%1" replaced by the first `maxChars`
// characters of `text`, followed by three full stops when that cuts it:
// "Couldn't open Dune. The file is missing.". A null text is an empty one.
void formatQuoting(char* out, size_t size, StringId pattern, Lang lang, const char* text, uint8_t maxChars);

// Two texts a strip shows side by side, with a middle dot between them:
// "12 min left · 14%".
void formatPair(char* out, size_t size, const char* first, const char* second);

}  // namespace dink::ui
