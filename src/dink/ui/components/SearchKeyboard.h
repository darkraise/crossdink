#pragma once

#include <cstdint>

#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"

namespace dink::ui {

// The search field with its keyboard under it. A key raises Action::Key with
// its character, or with tokens::kKeyBackspace or tokens::kKeySpace; the last
// key raises Action::SubmitSearch. The keys run the full width they are
// given, ten to a row.
struct SearchKeyboardProps {
  // What has been typed; null or empty shows the placeholder.
  const char* text = nullptr;
  StringId placeholder = StringId::SearchLibrary;
  uint8_t layer = 0;
};

// The height the field and the rows of keys take.
constexpr int16_t searchKeyboardHeight() {
  return tokens::kFieldHeight + tokens::kSpace2 + tokens::kKeyboardRows * tokens::kKeyHeight;
}

void searchKeyboard(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SearchKeyboardProps& props);

}  // namespace dink::ui
