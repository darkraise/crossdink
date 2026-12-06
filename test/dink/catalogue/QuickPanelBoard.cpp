#include <cstddef>
#include <cstdint>

#include "Catalogue.h"
#include "StandInText.h"
#include "dink/screens/Home.h"
#include "dink/screens/QuickPanel.h"
#include "dink/ui/DinkTokens.h"

// The Quick panel (UI-7) in the states of spec 3.8. It is shown once over
// Home as the Home board shows it, and in every other state over the page
// the Reading page board shows as `reading`, built the same way. Upright
// only; a panel over a page on its side is not boarded in E1.

namespace dink::boards {

namespace {

constexpr char kContract[] = "UI-7";

constexpr char kChapterEnglish[] = "Down the Rabbit-Hole";
constexpr char kChapterVietnamese[] = "Sống chết mặc bay";
constexpr uint16_t kMinutesLeft = 12;
constexpr uint16_t kProgress = 140;

constexpr char kClock[] = "21:04";
constexpr uint16_t kBrightness = 600;
constexpr uint16_t kWarmth = 300;
// The lowest level the light is lit at.
constexpr uint16_t kBrightnessMin = 10;
constexpr uint16_t kMiddle = tokens::kPermilleMax / 2;

constexpr char kNetwork[] = "Nha Sach Tre";
// As long as a network's name can be.
constexpr char kLongNetwork[] = "Thu-Vien-Khoa-Hoc-Tong-Hop-5G-02";
static_assert(sizeof(kLongNetwork) - 1 == 32, "the worst case is a 32-character name");

void plain(QuickPanelState&) {}

void lowest(QuickPanelState& state) {
  state.brightnessPermille = kBrightnessMin;
  state.warmthPermille = 0;
}

void middle(QuickPanelState& state) {
  state.brightnessPermille = kMiddle;
  state.warmthPermille = kMiddle;
}

void highest(QuickPanelState& state) {
  state.brightnessPermille = tokens::kPermilleMax;
  state.warmthPermille = tokens::kPermilleMax;
}

void lightOff(QuickPanelState& state) { state.brightnessPermille = 0; }

void connecting(QuickPanelState& state) { state.wifi = QuickWifi::Connecting; }

void connected(QuickPanelState& state) { state.wifi = QuickWifi::On; }

void night(QuickPanelState& state) { state.night = true; }

void failed(QuickPanelState& state) { state.failedNetwork = kNetwork; }

// The longest network name in the toast, with every control at its end.
void worstCase(QuickPanelState& state) {
  highest(state);
  state.night = true;
  state.failedNetwork = kLongNetwork;
}

QuickPanelState inUse() {
  QuickPanelState state;
  state.brightnessPermille = kBrightness;
  state.warmthPermille = kWarmth;
  state.clock = kClock;
  return state;
}

template <void (*adjust)(QuickPanelState&)>
void drawOverHome(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  const HomeState home = homeInUse(fixtures);
  QuickPanelState state = inUse();
  state.home = &home;
  adjust(state);
  drawQuickPanel(canvas, frame, state);
}

template <void (*adjust)(QuickPanelState&)>
void draw(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  ReadingPageState reading;
  reading.chapterTitle = canvas.lang() == ui::Lang::Vi ? kChapterVietnamese : kChapterEnglish;
  reading.minutesLeft = kMinutesLeft;
  reading.progressPermille = kProgress;
  sim::LaidOutPage page;
  if (sim::layOut(canvas.fonts().serif, sim::standInProse(canvas.lang()).c_str(), reading.textSizePx,
                  readingTextBlock(canvas, reading), &page)) {
    reading.lines = page.lines.data();
    reading.lineCount = static_cast<uint16_t>(page.lines.size());
  }

  QuickPanelState state = inUse();
  state.page = &reading;
  adjust(state);
  drawQuickPanel(canvas, frame, state);
}

// Over a page, which has no target of its own, the panel's targets are, in
// order: the two sliders, then Wi-Fi.
constexpr InputStep kNext{InputStep::Key, 0, 0, kKeyFocusNext};
constexpr InputStep kFocusSlider[] = {kNext};
constexpr InputStep kFocusToggle[] = {kNext, kNext, kNext};

// The panel's four rows end a screen margin above the foot of the upright
// screen; the buttons are the third. Refresh is the third of four buttons,
// each as wide as its label asks, and holds this point in both languages
// (QuickPanel.ScriptedStatesReachTheirControl).
constexpr int16_t kScreenWidth = 684;
constexpr int16_t kScreenHeight = 1216;
constexpr int16_t kRowsShown = 4;
constexpr int16_t kButtonRow = 2;
constexpr int16_t kButtonRowY = kScreenHeight - tokens::kScreenMargin - (kRowsShown - kButtonRow) * tokens::kRowHeight;
constexpr int16_t kRefreshX = kScreenWidth * 58 / 100;
constexpr InputStep kPressRefresh[] = {{InputStep::TouchDown, kRefreshX, kButtonRowY + tokens::kRowHeight / 2, 0}};

#define DINK_PLAIN(name, matrix, adjust) {name, kContract, matrix, kStandInText, false, nullptr, 0, draw<adjust>}
#define DINK_STATE(name, script) \
  {name, kContract, 0, kStandInText, false, script, sizeof(script) / sizeof(script[0]), draw<plain>}

constexpr StateDef kStates[] = {
    {"open-home", kContract, kPopulated, 0, false, nullptr, 0, drawOverHome<plain>},
    DINK_PLAIN("open-reading", kPopulated, plain),
    DINK_PLAIN("sliders-min", 0, lowest),
    DINK_PLAIN("sliders-mid", 0, middle),
    DINK_PLAIN("sliders-max", 0, highest),
    DINK_PLAIN("light-off", 0, lightOff),
    DINK_PLAIN("wifi-off", kOffline, plain),
    DINK_PLAIN("wifi-connecting", kLoading, connecting),
    DINK_PLAIN("wifi-on", 0, connected),
    DINK_PLAIN("night-off", 0, plain),
    DINK_PLAIN("night-on", 0, night),
    DINK_STATE("refresh-pressed", kPressRefresh),
    DINK_PLAIN("error", kError, failed),
    DINK_PLAIN("worst-case", kWorstCase, worstCase),
    DINK_STATE("focus-slider", kFocusSlider),
    DINK_STATE("focus-toggle", kFocusToggle),
};

#undef DINK_STATE
#undef DINK_PLAIN

constexpr MatrixNote kNotes[] = {
    {kEmpty, false, nullptr, "the panel's controls are fixed"},
    {kIndexing, false, nullptr, "the panel shows no library data"},
};

constexpr BoardDef kQuickPanel{"quick-panel", "Quick panel",
                               kStates,       sizeof(kStates) / sizeof(kStates[0]),
                               kNotes,        sizeof(kNotes) / sizeof(kNotes[0])};

}  // namespace

const BoardDef& quickPanelBoard() { return kQuickPanel; }

}  // namespace dink::boards
