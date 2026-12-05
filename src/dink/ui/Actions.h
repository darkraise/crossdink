#pragma once

#include <cstdint>

namespace dink {

// What a view can ask for. A view raises an action through its frame and
// never handles one; each screen's task adds the actions it raises.
enum class Action : uint16_t {
  None = 0,
  Back,
  OpenTab,
  ContinueReading,
  OpenBook,
  OpenLibrary,
  AddBooks,
  Undo,
  OpenReadingShelf,
  PagePrev,
  PageNext,
  // The value is the segment's place.
  SetFilter,
  // The value is the key's character, or one of the two key tokens.
  Key,
  SubmitSearch,
  Cancel,
  Confirm,
  // A slider or the scrubber: the event carries the position in permille.
  Scrub,
  StepDown,
  StepUp,
  ChangeSetting,
  OpenSearch,
  ClearSearch,
  OpenSort,
  // The value is the sort's place.
  SetSort,
  NextView,
  // The value is the row's place on the page.
  OpenFolder,
  RebuildIndex,
  // Stops a book that is still being opened.
  CancelOpen,
  ToggleBookmark,
  FindInBook,
  OpenContents,
  OpenTextSheet,
  OpenLight,
  OpenMore,
  ChooseFont,
  TextSizeDown,
  TextSizeUp,
  LineSpacingDown,
  LineSpacingUp,
  MarginDown,
  MarginUp,
  ToggleJustified,
  ToggleThisBookOnly,
  // A slider of the quick panel: the event carries the level in permille.
  SetBrightness,
  SetWarmth,
  ToggleWifi,
  ToggleNight,
  RefreshScreen,
  OpenTransfer,
  Sleep,
  // Opens a book that has not been started.
  StartBook,
  MarkFinished,
  RemoveFromReading,
  OpenBookDetails,
  // Asks before anything is removed; ConfirmDelete is the answer that removes.
  DeleteBook,
  ConfirmDelete,
  Dismiss,
  // The value is the group's place in the list of settings groups.
  OpenSettingsGroup,
  // The value is the option's place in a choice sheet.
  ChooseOption,
  // First-run setup: a step back, a step on, and the end of the last step.
  SetupBack,
  SetupNext,
  SetupFinish,
  // The value is the option's place among the step's choices.
  SetupChoose,
  // Looks for the card again.
  RetryCard,
  PowerOff,
  GoHome,
  InstallUpdate,
};

}  // namespace dink
