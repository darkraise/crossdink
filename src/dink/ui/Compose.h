#pragma once

#include <string>

namespace dink::ui {

// `utf8` with each Vietnamese letter that is stored as a base letter followed
// by combining marks joined into the one character it is written as. The
// toolkit draws one glyph per character and positions no mark, so a letter
// left in pieces is drawn with its marks beside it and measured too wide.
// Any other text is returned as given; a null text is an empty one.
std::string composed(const char* utf8);

}  // namespace dink::ui
