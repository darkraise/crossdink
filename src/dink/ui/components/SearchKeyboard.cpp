#include "SearchKeyboard.h"

#include "dink/ui/Layout.h"

namespace dink::ui {

namespace {

// The three keys without a character of their own.
constexpr char kBackspace = '<';
constexpr char kSpace = '_';
constexpr char kSubmit = '>';

// No diacritic keys: search folds them, so "so do" finds the title written
// with them.
constexpr char kRows[tokens::kKeyboardRows][tokens::kKeyboardColumns + 1] = {"1234567890", "qwertyuiop", "asdfghjkl<",
                                                                             "zxcvbnm_->"};

void key(Canvas& canvas, UiFrame& frame, fui::Rect hit, char symbol, uint8_t layer) {
  Action action = Action::Key;
  int16_t value = symbol;
  IconId shown = IconId::Count;
  if (symbol == kBackspace) {
    value = tokens::kKeyBackspace;
    shown = IconId::Backspace;
  } else if (symbol == kSpace) {
    value = tokens::kKeySpace;
    shown = IconId::Space;
  } else if (symbol == kSubmit) {
    action = Action::SubmitSearch;
    value = 0;
    shown = IconId::Search;
  }
  keyTarget(canvas, frame, hit, action, value, layer);
  const fui::State state = frame.stateFor(static_cast<fui::ActionId>(action), value);
  // The key that submits is filled; a press shows a key in the other look.
  const bool filled = (action == Action::SubmitSearch) != fui::hasState(state, fui::StateActive);
  const BoxLook look = filled ? BoxLook::Filled : BoxLook::Outline;

  // The keys' hit areas touch; the toolkit paints each key's box inside its
  // own, leaving room for the focus ring.
  const fui::Rect box = inset(hit, tokens::kFocusRingGap);
  fui::ButtonProps face;
  face.styles = boxStyles(look);
  fui::button(frame, box, face);
  if (shown != IconId::Count) {
    icon(canvas, box, shown, toneOn(look));
  } else {
    const char text[] = {symbol, 0};
    labelText(canvas, box, text, FontRole::BodyStrong, Align::Centre, 1, toneOn(look));
  }
  if (fui::hasState(state, fui::StateFocused)) focusRing(canvas, box);
}

}  // namespace

void searchKeyboard(Canvas& canvas, UiFrame& frame, fui::Rect rect, const SearchKeyboardProps& props) {
  // The field stands inside the screen margin; the toolkit paints its box.
  const fui::Rect field{static_cast<int16_t>(rect.x + tokens::kScreenMargin), rect.y,
                        static_cast<int16_t>(rect.width - 2 * tokens::kScreenMargin), tokens::kFieldHeight};
  fui::TextFieldProps box;
  box.text = "";
  box.styles = boxStyles(BoxLook::Outline);
  fui::textField(frame, field, box);
  icon(canvas, fui::Rect{static_cast<int16_t>(field.x + tokens::kSpace2), field.y, tokens::kIconSize, field.height},
       IconId::Search);

  const int16_t textLeft = static_cast<int16_t>(field.x + 2 * tokens::kSpace2 + tokens::kIconSize);
  const fui::Rect text{textLeft, field.y, static_cast<int16_t>(field.right() - tokens::kSpace2 - textLeft),
                       field.height};
  if (props.text != nullptr && props.text[0] != 0) {
    labelText(canvas, text, props.text, FontRole::BodyStrong, Align::Start, 1);
    // The cursor stands after what was typed.
    const int16_t asked = textWidth(canvas, props.text, FontRole::BodyStrong);
    const int16_t width = asked < text.width ? asked : text.width;
    rule(canvas, fui::Rect{static_cast<int16_t>(text.x + width + tokens::kStroke),
                           static_cast<int16_t>(field.y + tokens::kSpace2), tokens::kStroke,
                           static_cast<int16_t>(field.height - 2 * tokens::kSpace2)});
  } else {
    label(canvas, text, props.placeholder, FontRole::Body, Align::Start);
  }

  // Ten keys to a row across the whole width; the pixels that do not divide
  // go to the first and the last key.
  const int16_t width = rect.width / tokens::kKeyboardColumns;
  const int16_t spare = static_cast<int16_t>(rect.width - width * tokens::kKeyboardColumns);
  int16_t y = static_cast<int16_t>(field.bottom() + tokens::kSpace2);
  for (uint8_t row = 0; row < tokens::kKeyboardRows; ++row) {
    int16_t x = rect.x;
    for (uint8_t column = 0; column < tokens::kKeyboardColumns; ++column) {
      int16_t keyWidth = width;
      if (column == 0) keyWidth = static_cast<int16_t>(width + spare / 2);
      if (column + 1 == tokens::kKeyboardColumns) keyWidth = static_cast<int16_t>(width + spare - spare / 2);
      key(canvas, frame, fui::Rect{x, y, keyWidth, tokens::kKeyHeight}, kRows[row][column], props.layer);
      x = static_cast<int16_t>(x + keyWidth);
    }
    y = static_cast<int16_t>(y + tokens::kKeyHeight);
  }
}

}  // namespace dink::ui
