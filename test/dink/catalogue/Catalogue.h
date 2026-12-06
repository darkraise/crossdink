#pragma once

#include <cstdint>

#include "dataset/Dataset.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/Toolkit.h"

namespace dink {
struct HomeState;
struct LibraryState;
}  // namespace dink

namespace dink::boards {

// The device key a Key step presses, named by the input field it sets.
enum KeyId : uint8_t { kKeyFocusNext, kKeyFocusPrev, kKeyConfirm, kKeyBack, kKeyPrev, kKeyNext };

// One frame of input given to a state before the frame that is kept.
struct InputStep {
  enum Kind : uint8_t { Key, TouchDown, TouchUp } kind;
  int16_t x;
  int16_t y;
  uint8_t key;
};

// Which cells of the state matrix a state fills.
enum MatrixBit : uint8_t {
  kLoading = 1 << 0,
  kEmpty = 1 << 1,
  kPopulated = 1 << 2,
  kWorstCase = 1 << 3,
  kError = 1 << 4,
  kOffline = 1 << 5,
  kIndexing = 1 << 6,
};

enum StateFlag : uint8_t {
  // The state shows a list with more items than fit.
  kPagedList = 1 << 0,
  // A state a board rule must reject; the rules' own sweep skips it.
  kNegativeFixture = 1 << 1,
  // The gallery labels the text block as stand-in text.
  kStandInText = 1 << 2,
};

struct StateDef {
  const char* name;
  const char* contractIds;
  uint8_t matrix;
  uint8_t flags;
  // Shown on its side as well, at 1216x684.
  bool landscape;
  const InputStep* script;
  uint8_t scriptLength;
  void (*draw)(ui::Canvas&, ui::UiFrame&, const Fixtures&);
};

// Why a board has no state for one cell of the matrix.
struct MatrixNote {
  uint8_t state;
  bool deferred;
  const char* epic;
  const char* reason;
};

struct BoardDef {
  const char* name;
  const char* title;
  const StateDef* states;
  uint16_t stateCount;
  const MatrixNote* notes;
  uint8_t noteCount;
};

// A state of the product catalogue that is answered once for every screen.
struct GlobalNote {
  const char* state;
  const char* reason;
};

// Offline, no SD card and low battery, in that order.
extern const GlobalNote kGlobalNotes[];
extern const uint8_t kGlobalNoteCount;

// Every board, in the order the gallery shows them.
const BoardDef* catalogue(uint16_t* count);

// A board of one of the contract's screens, which the state matrix answers
// for; the Components board is not one.
bool isScreenBoard(const BoardDef& board);

// A state is shown in Vietnamese as well when it holds text worth reading in
// it. Every state is still laid out in both languages.
inline bool hasVietnameseImage(const StateDef& state) { return (state.matrix & (kPopulated | kWorstCase)) != 0; }

// Every state is shown upright; one flagged landscape is then shown on its
// side too. The second orientation is the landscape one.
inline uint8_t orientationCount(const StateDef& state) { return state.landscape ? 2 : 1; }

const BoardDef& componentsBoard();
const BoardDef& homeBoard();
const BoardDef& libraryBoard();
const BoardDef& readingPageBoard();
const BoardDef& readerChromeBoard();
const BoardDef& textSheetBoard();
const BoardDef& quickPanelBoard();
const BoardDef& bookSheetBoard();
const BoardDef& settingsBoard();
const BoardDef& firstRunSetupBoard();
const BoardDef& sleepScreenBoard();
const BoardDef& noSdCardBoard();
const BoardDef& lowBatteryBoard();
const BoardDef& crashReportBoard();
const BoardDef& firmwareUpdateBoard();

// Home in ordinary use, as the Home board's `populated` state shows it: what
// a board that stands over Home draws under itself.
HomeState homeInUse(const Fixtures& fixtures);

// The Library as its board's `populated-list` state shows it.
LibraryState libraryInUse(const Fixtures& fixtures);

// The board the runner's own tests use; in the catalogue only where the build
// asks for it.
const BoardDef& probeBoard();

}  // namespace dink::boards
