#include <cstddef>
#include <cstdint>

#include "Catalogue.h"
#include "StandInText.h"
#include "dink/screens/CrashReport.h"
#include "dink/screens/FirmwareUpdate.h"
#include "dink/screens/FirstRunSetup.h"
#include "dink/screens/LowBattery.h"
#include "dink/screens/Models.h"
#include "dink/screens/NoSdCard.h"
#include "dink/screens/SleepScreen.h"
#include "dink/ui/DinkTokens.h"

// The six system screens (UI-10) in the states of spec 3.8. Their copy is a
// first draft in both languages; the owner settles it on these boards.

namespace dink::boards {

namespace {

constexpr char kContract[] = "UI-10";

#define DINK_PLAIN(name, matrix, flags, draw) {name, kContract, matrix, flags, false, nullptr, 0, draw}
#define DINK_STATE(name, matrix, script, draw) \
  {name, kContract, matrix, 0, false, script, sizeof(script) / sizeof(script[0]), draw}
#define DINK_BOARD(name, title, states, notes) \
  {name, title, states, sizeof(states) / sizeof(states[0]), notes, sizeof(notes) / sizeof(notes[0])}

// The four screens whose copy is fixed show nothing that loads, can be absent
// or can fail, and their longest text is the Vietnamese render.
constexpr MatrixNote kFixedCopyNotes[] = {
    {kWorstCase, false, nullptr, "the copy is fixed: the Vietnamese render is its longest"},
    {kLoading, false, nullptr, "the screen shows nothing that loads"},
    {kEmpty, false, nullptr, "the screen shows nothing that can be absent"},
    {kError, false, nullptr, "the screen shows nothing that can fail"},
    {kIndexing, false, nullptr, "the screen shows no library data"},
};

// First-run setup.

constexpr char kFontName[] = "Literata";

template <SetupStep step, bool leftHanded>
void drawSetup(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  FirstRunSetupState state;
  state.step = step;
  // The board's language stands for the one chosen on the first step.
  state.language = canvas.lang();
  state.fontName = kFontName;
  state.leftHanded = leftHanded;

  sim::LaidOutPage sample;
  if (step == SetupStep::Font && sim::layOut(canvas.fonts().serif, sim::standInProse(canvas.lang()).c_str(),
                                             state.sampleSizePx, setupSampleBlock(canvas), &sample)) {
    state.sample = sample.lines.data();
    state.sampleLineCount = static_cast<uint16_t>(sample.lines.size());
  }
  drawFirstRunSetup(canvas, frame, state);
}

// Focus starts on the first choice.
constexpr InputStep kFocusChoice[] = {{InputStep::Key, 0, 0, kKeyFocusNext}};

constexpr StateDef kSetupStates[] = {
    DINK_PLAIN("language", kPopulated, 0, (drawSetup<SetupStep::Language, false>)),
    DINK_PLAIN("font", kPopulated, kStandInText, (drawSetup<SetupStep::Font, false>)),
    DINK_PLAIN("tap-zones", kPopulated, 0, (drawSetup<SetupStep::TapZones, false>)),
    // The last step again, held in the left hand: the zones are mirrored.
    DINK_PLAIN("last-step", kPopulated, 0, (drawSetup<SetupStep::TapZones, true>)),
    DINK_STATE("focus", kPopulated, kFocusChoice, (drawSetup<SetupStep::Language, false>)),
};

constexpr BoardDef kFirstRunSetup = DINK_BOARD("first-run-setup", "First-run setup", kSetupStates, kFixedCopyNotes);

// Sleep screen.

enum class Asleep : uint8_t { Cover, ChosenImage, Placeholder, LongTitle, NoBook, LowBattery };

constexpr int16_t kChosenImage = 1;

// The first generated book in progress, with a cover or without one.
const BookSummary* bookInProgress(const Fixtures& fixtures, bool covered) {
  for (size_t index = kSpecialBookCount; index < fixtures.books.size(); ++index) {
    const BookSummary& book = fixtures.books[index];
    if (book.progressPermille == 0 || book.finished || (book.coverIndex >= 0) != covered) continue;
    return &book;
  }
  return nullptr;
}

template <Asleep shown>
void drawSleep(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures& fixtures) {
  SleepScreenState state;
  switch (shown) {
    case Asleep::Cover:
    case Asleep::LowBattery:
      state.book = bookInProgress(fixtures, true);
      if (state.book != nullptr) state.cover = fixtures.cover(state.book->coverIndex, CoverSize::Sleep);
      state.batteryLow = shown == Asleep::LowBattery;
      break;
    case Asleep::ChosenImage:
      state.image = fixtures.cover(kChosenImage, CoverSize::Sleep);
      break;
    case Asleep::Placeholder:
      state.book = bookInProgress(fixtures, false);
      break;
    case Asleep::LongTitle:
      if (fixtures.books.size() > kBookLongVietnamese) state.book = &fixtures.books[kBookLongVietnamese];
      break;
    case Asleep::NoBook:
      break;
  }
  drawSleepScreen(canvas, frame, state);
}

constexpr StateDef kSleepStates[] = {
    DINK_PLAIN("cover", kPopulated, 0, drawSleep<Asleep::Cover>),
    DINK_PLAIN("chosen-image", 0, 0, drawSleep<Asleep::ChosenImage>),
    DINK_PLAIN("placeholder", kLoading, 0, drawSleep<Asleep::Placeholder>),
    DINK_PLAIN("long-title", kWorstCase, 0, drawSleep<Asleep::LongTitle>),
    DINK_PLAIN("no-book", kEmpty, 0, drawSleep<Asleep::NoBook>),
    DINK_PLAIN("low-battery", 0, 0, drawSleep<Asleep::LowBattery>),
};

constexpr MatrixNote kSleepNotes[] = {
    {kError, false, nullptr, "the screen is drawn once from what is already known"},
    {kIndexing, false, nullptr, "the screen is drawn once from what is already known"},
};

constexpr BoardDef kSleepScreen = DINK_BOARD("sleep-screen", "Sleep screen", kSleepStates, kSleepNotes);

// No SD card.

template <bool unreadable>
void drawCard(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  NoSdCardState state;
  state.unreadable = unreadable;
  drawNoSdCard(canvas, frame, state);
}

constexpr StateDef kCardStates[] = {
    DINK_PLAIN("no-card", kPopulated, 0, drawCard<false>),
    DINK_PLAIN("unreadable", kPopulated, 0, drawCard<true>),
};

constexpr BoardDef kNoSdCard = DINK_BOARD("no-sd-card", "No SD card", kCardStates, kFixedCopyNotes);

// Low battery.

constexpr uint8_t kChargedPercent = 12;

template <bool charging>
void drawBattery(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  LowBatteryState state;
  state.charging = charging;
  state.percent = kChargedPercent;
  drawLowBattery(canvas, frame, state);
}

constexpr StateDef kBatteryStates[] = {
    DINK_PLAIN("too-low", kPopulated, 0, drawBattery<false>),
    DINK_PLAIN("charging", kPopulated, 0, drawBattery<true>),
};

constexpr BoardDef kLowBattery = DINK_BOARD("low-battery", "Low battery", kBatteryStates, kFixedCopyNotes);

// Crash report.

template <bool bootLoop>
void drawCrash(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  CrashReportState state;
  state.bootLoop = bootLoop;
  drawCrashReport(canvas, frame, state);
}

constexpr StateDef kCrashStates[] = {
    DINK_PLAIN("restarted", kPopulated, 0, drawCrash<false>),
    DINK_PLAIN("boot-loop", kPopulated, 0, drawCrash<true>),
};

constexpr BoardDef kCrashReport = DINK_BOARD("crash-report", "Crash report", kCrashStates, kFixedCopyNotes);

// Firmware update.

constexpr char kVersionFound[] = "1.1.0";
constexpr char kVersionInUse[] = "1.0.0";
constexpr uint16_t kInstalledSoFar = 420;

template <FirmwareUpdateStage stage>
void drawUpdate(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  FirmwareUpdateState state;
  state.stage = stage;
  state.version = kVersionFound;
  state.installed = kVersionInUse;
  state.installedPermille = kInstalledSoFar;
  drawFirmwareUpdate(canvas, frame, state);
}

constexpr StateDef kUpdateStates[] = {
    DINK_PLAIN("found", kPopulated, 0, drawUpdate<FirmwareUpdateStage::Found>),
    DINK_PLAIN("installing", kLoading, 0, drawUpdate<FirmwareUpdateStage::Installing>),
    DINK_PLAIN("updated", 0, 0, drawUpdate<FirmwareUpdateStage::Updated>),
    DINK_PLAIN("failed", kError, 0, drawUpdate<FirmwareUpdateStage::Failed>),
    DINK_PLAIN("invalid", kError, 0, drawUpdate<FirmwareUpdateStage::Invalid>),
};

constexpr MatrixNote kUpdateNotes[] = {
    {kWorstCase, false, nullptr, "the copy is fixed: the Vietnamese render is its longest"},
    {kEmpty, false, nullptr, "the screen opens only when an update file exists"},
    {kIndexing, false, nullptr, "the screen shows no library data"},
};

constexpr BoardDef kFirmwareUpdate = DINK_BOARD("firmware-update", "Firmware update", kUpdateStates, kUpdateNotes);

#undef DINK_BOARD
#undef DINK_STATE
#undef DINK_PLAIN

}  // namespace

const BoardDef& firstRunSetupBoard() { return kFirstRunSetup; }
const BoardDef& sleepScreenBoard() { return kSleepScreen; }
const BoardDef& noSdCardBoard() { return kNoSdCard; }
const BoardDef& lowBatteryBoard() { return kLowBattery; }
const BoardDef& crashReportBoard() { return kCrashReport; }
const BoardDef& firmwareUpdateBoard() { return kFirmwareUpdate; }

}  // namespace dink::boards
