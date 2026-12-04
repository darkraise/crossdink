#pragma once

#include "Toolkit.h"

namespace dink::ui {

// The tokens as the toolkit's components read them. Light and Night share one
// set: Night inverts what is drawn.
fui::ThemeTokens toThemeTokens();

}  // namespace dink::ui
