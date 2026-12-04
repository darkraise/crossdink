#include <array>
#include <cstddef>

#include "Catalogue.h"
#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Layout.h"

// The board the runner and the board rules are tested on: one target that
// shows focus and a press, an image and a line of reading text, a state the
// gallery labels as stand-in text, and two states the rules must reject.

namespace dink::boards {

namespace {

constexpr int16_t kButtonWidth = 320;
constexpr int16_t kGap = tokens::kSpace4;

constexpr uint16_t kImageWidth = 64;
constexpr uint16_t kImageHeight = 32;
constexpr uint16_t kLevels = 16;
constexpr size_t kImageRowBytes = kImageWidth / 2;

// The sixteen levels side by side, darkest on the right.
constexpr std::array<uint8_t, kImageRowBytes * kImageHeight> makeRamp() {
  std::array<uint8_t, kImageRowBytes * kImageHeight> bytes{};
  for (size_t y = 0; y < kImageHeight; ++y) {
    for (size_t x = 0; x < kImageWidth; ++x) {
      const uint8_t level = static_cast<uint8_t>(x * kLevels / kImageWidth);
      const uint8_t shift = (x % 2 == 0) ? 4 : 0;
      bytes[y * kImageRowBytes + x / 2] = static_cast<uint8_t>(bytes[y * kImageRowBytes + x / 2] | (level << shift));
    }
  }
  return bytes;
}

constexpr std::array<uint8_t, kImageRowBytes * kImageHeight> kRamp = makeRamp();
constexpr ui::GrayImage kRampImage{kImageWidth, kImageHeight, kRamp.data()};

constexpr int16_t kTextBlockHeight = 80;
constexpr int16_t kBaseline = 56;
constexpr int16_t kSecondWordX = 96;
constexpr char kFirstWord[] = "S\xE1\xBB\x91";
constexpr char kSecondWord[] = "\xC4\x90\xE1\xBB\x8F";

fui::Rect buttonRect(const ui::Canvas& canvas) {
  const fui::Rect body = ui::screenBody(canvas);
  return fui::Rect{body.x, body.y, kButtonWidth, tokens::kTouchTarget};
}

void drawButton(ui::Canvas& canvas, ui::UiFrame& frame) {
  const fui::Rect rect = buttonRect(canvas);
  const fui::Paint ink = fui::Paint::solid(fui::Color::Black);
  const uint8_t stroke = static_cast<uint8_t>(tokens::kStroke);
  ui::target(canvas, frame, rect, Action::OpenTab, 0, 0);
  // Asked after the target is declared: the toolkit matches the state against
  // the interactions this frame has declared so far.
  const fui::State state = frame.stateFor(static_cast<fui::ActionId>(Action::OpenTab), 0);

  canvas.target().stroke(rect, ink, stroke);
  if (fui::hasState(state, fui::StateActive)) {
    canvas.target().fill(ui::inset(rect, static_cast<int16_t>(2 * stroke)), ink);
  } else {
    ui::label(canvas, rect, ui::StringId::Home, ui::FontRole::Body, ui::Align::Centre);
  }
  if (fui::hasState(state, fui::StateFocused)) {
    canvas.target().stroke(ui::inset(rect, static_cast<int16_t>(-tokens::kStroke)), ink, stroke);
  }
}

void drawProbe(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  drawButton(canvas, frame);

  const fui::Rect body = ui::screenBody(canvas);
  const fui::Rect button = buttonRect(canvas);
  const int16_t imageY = static_cast<int16_t>(button.y + button.height + kGap);
  ui::image(canvas, fui::Rect{body.x, imageY, static_cast<int16_t>(kImageWidth), static_cast<int16_t>(kImageHeight)},
            kRampImage);

  const fui::Rect block{body.x, static_cast<int16_t>(imageY + kImageHeight + kGap), body.width, kTextBlockHeight};
  const ui::ReadingWord words[] = {
      {kFirstWord, static_cast<uint16_t>(sizeof(kFirstWord) - 1), block.x},
      {kSecondWord, static_cast<uint16_t>(sizeof(kSecondWord) - 1), static_cast<int16_t>(block.x + kSecondWordX)},
  };
  const ui::ReadingLine line{static_cast<int16_t>(block.y + kBaseline), words, 2};
  canvas.readingText(block, &line, 1, ui::ReadingStyle{tokens::kReaderTextDefault});
}

constexpr int16_t kSmallHit = 40;

void drawTooSmall(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  const fui::Rect rect = buttonRect(canvas);
  canvas.target().stroke(rect, fui::Paint::solid(fui::Color::Black), static_cast<uint8_t>(tokens::kStroke));
  ui::targetWithHit(canvas, frame, rect, fui::Rect{rect.x, rect.y, kSmallHit, kSmallHit}, Action::OpenTab, 0, 0);
}

constexpr int16_t kNarrowLabel = 24;

void drawTruncated(ui::Canvas& canvas, ui::UiFrame&, const Fixtures&) {
  const fui::Rect rect = buttonRect(canvas);
  ui::label(canvas, fui::Rect{rect.x, rect.y, kNarrowLabel, rect.height}, ui::StringId::Settings, ui::FontRole::Body,
            ui::Align::Start);
}

constexpr InputStep kFocusScript[] = {{InputStep::Key, 0, 0, kKeyFocusNext}};
constexpr InputStep kPressScript[] = {{InputStep::TouchDown, tokens::kScreenMargin + kButtonWidth / 2,
                                       tokens::kScreenMargin + tokens::kTouchTarget / 2, 0}};

constexpr StateDef kStates[] = {
    {"default", "-", kPopulated, 0, false, nullptr, 0, drawProbe},
    {"focus", "-", kPopulated, 0, false, kFocusScript, 1, drawProbe},
    {"pressed", "-", kPopulated, 0, false, kPressScript, 1, drawProbe},
    {"landscape", "-", kPopulated, 0, true, nullptr, 0, drawProbe},
    {"stand-in", "-", kPopulated, kStandInText, false, nullptr, 0, drawProbe},
    {"too-small", "-", kEmpty, kNegativeFixture, false, nullptr, 0, drawTooSmall},
    {"truncated", "-", kEmpty, kNegativeFixture, false, nullptr, 0, drawTruncated},
};

constexpr BoardDef kProbe{"probe", "Probe", kStates, sizeof(kStates) / sizeof(kStates[0]), nullptr, 0};

}  // namespace

const BoardDef& probeBoard() { return kProbe; }

}  // namespace dink::boards
