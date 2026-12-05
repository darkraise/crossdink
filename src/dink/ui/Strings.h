#pragma once

#include <cstdint>

namespace dink::ui {

enum class Lang : uint8_t;

// Every fixed label of the interface. Each screen's task adds the ids it uses.
enum class StringId : int16_t {
  Home,
  Library,
  Stats,
  Settings,
  Back,
  Search,
  ContinueReading,
  NoBooksYet,
  AddBooks,
  NothingInProgress,
  OpenLibrary,
  MarkedFinished,
  Undo,
  // "%1" is the number of books.
  ReadingCount,
  RecentlyAdded,
  All,
  // "%1" is a number of minutes.
  MinutesLeftInChapter,
  // "%1" is the number of books indexed so far and "%2" the number found.
  IndexingProgress,
  // "%1" is a book's title.
  CouldntOpenMissing,
  Reading,
  Unread,
  Finished,
  // "%1" is the page shown and "%2" the number of pages.
  PageOf,
  Cancel,
  Opening,
  Sort,
  TextSize,
  Brightness,
  Font,
  LeftHandedLayout,
  DeleteBook,
  KeepBook,
  // "%1" is a book's title.
  DeleteBookQuestion,
  SearchLibrary,
  SortRecent,
  SortTitle,
  SortAuthor,
  ViewList,
  ViewGrid,
  ViewFolders,
  Recent,
  Title,
  Author,
  NoResults,
  ClearSearch,
  NoUnreadBooks,
  NoFinishedBooksYet,
  ShowAll,
  CouldntReadLibrary,
  RebuildIndex,
  // "%1" is the number of books in a folder.
  BooksCount,
  // "%1" is a number of minutes.
  MinutesLeft,
  CouldntOpenBook,
  BackToLibrary,
  Contents,
  Text,
  Light,
  More,
  // "%1" is a chapter's number.
  ChapterShort,
  LineSpacing,
  Margins,
  Justified,
  OnlyThisBook,
  Applying,
  // "%1" is a number of pixels.
  Pixels,
  Warmth,
  WiFi,
  Night,
  Refresh,
  Transfer,
  Sleep,
  Off,
  Connecting,
  // "%1" is a network's name.
  CouldntConnect,
  Start,
  MarkFinished,
  RemoveFromReading,
  BookDetails,
  Delete,
  NotStarted,
  // "%1" is a date.
  LastRead,
  FileName,
  Format,
  Size,
  DateAdded,
  Folder,
  // The settings group; StringId::Reading is the shelf of books in progress.
  ReadingSettings,
  DisplayAndLight,
  Controls,
  Network,
  Device,
  Footer,
  TapZones,
  Theme,
  WaveformProfile,
  CleaningRefresh,
  Vcom,
  SleepScreen,
  VolumeKeys,
  BezelKeys,
  ShortcutKey,
  Vibration,
  DefaultSort,
  DefaultView,
  KoreaderSync,
  OpdsCatalogues,
  Calibre,
  Language,
  DateAndTime,
  AutoPowerOff,
  BatteryLog,
  Storage,
  FirmwareUpdate,
  About,
  // The three waveform profiles.
  Clear,
  Balanced,
  Fast,
  Count
};

const char* tr(StringId id, Lang lang);

}  // namespace dink::ui
