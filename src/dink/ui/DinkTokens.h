#pragma once

// The single source of every size, count and look value of Crossdink's
// interface. Views and components hold no raw value of their own.

#include <cstddef>
#include <cstdint>

namespace dink::tokens {

// Fixed by the product spec; the look round does not vary these.
inline constexpr int16_t kTouchTarget = 104;
inline constexpr int16_t kTargetGap = 16;
inline constexpr uint16_t kTextCaption = 26;
inline constexpr uint16_t kTextBody = 34;
inline constexpr uint16_t kTextTitle = 44;
inline constexpr uint16_t kTextHeading = 56;
inline constexpr int16_t kScreenMargin = 32;
inline constexpr uint16_t kReaderTextMin = 28;
inline constexpr uint16_t kReaderTextMax = 72;
inline constexpr uint16_t kReaderTextStep = 2;
inline constexpr uint16_t kReaderTextDefault = 44;
inline constexpr int16_t kReaderMarginMin = 24;
inline constexpr int16_t kReaderMarginMax = 96;
inline constexpr int16_t kReaderMarginDefault = 48;
// A chapter heading wraps this far before it is cut.
inline constexpr uint8_t kChapterHeadingLines = 2;
// Line spacing, in hundredths of the text size.
inline constexpr uint8_t kLineSpacingMin = 100;
inline constexpr uint8_t kLineSpacingMax = 180;
inline constexpr uint8_t kLineSpacingDefault = 130;
inline constexpr int16_t kEdgeDeadBand = 24;

// Keyboard keys are the one exception to the touch target: ten to a row.
inline constexpr int16_t kKeyMinWidth = 64;
inline constexpr uint8_t kKeyboardColumns = 10;

inline constexpr size_t kMaxInteractions = 64;

inline constexpr int16_t kIconSize = 32;

// Book text is held in fixed buffers: 120 characters of up to four bytes each
// and a terminator for a title, 60 for an author.
inline constexpr size_t kTitleBytes = 481;
inline constexpr size_t kAuthorBytes = 241;
inline constexpr size_t kFileNameBytes = 256;
// Room for a formatted line of chrome, such as a shelf heading with its count.
inline constexpr size_t kTextBytes = 96;
// Room for a message that names a book, and how much of the title it quotes.
inline constexpr size_t kMessageBytes = 256;
inline constexpr uint8_t kQuotedTitleChars = 24;

// Four tiles fill a shelf with gaps wider than the gap between targets.
inline constexpr uint16_t kCoverTileWidth = 128;
inline constexpr uint16_t kCoverTileHeight = 192;
inline constexpr uint8_t kShelfTiles = 4;
inline constexpr uint16_t kCoverHeroWidth = 208;
inline constexpr uint16_t kCoverHeroHeight = 312;
inline constexpr uint16_t kCoverSleepWidth = 400;
inline constexpr uint16_t kCoverSleepHeight = 600;

// The look the owner picked: rounded and flat, set in Bitter, with smoothed
// edges.
enum class Hinting : uint8_t { None, Light, Auto };

inline constexpr int16_t kStroke = 2;
inline constexpr uint8_t kRadius = 16;
inline constexpr int16_t kSpace1 = 8;
inline constexpr int16_t kSpace2 = 16;
inline constexpr int16_t kSpace3 = 24;
inline constexpr int16_t kSpace4 = 32;
inline constexpr int16_t kSpace5 = 48;
// The interface face holds every weight in one file; these are the two drawn.
inline constexpr uint16_t kSansWeight = 400;
inline constexpr uint16_t kStrongWeight = 600;
// Chrome text and rounded corners keep the gray of their edges in the
// 16-level frame. Off, both are solid ink, as the 1-bit frame always is.
inline constexpr bool kChromeSmooth = true;
// Glyph coverage at or above this is ink in chrome text that is not smoothed.
inline constexpr uint8_t kGlyphThreshold = 128;
inline constexpr Hinting kChromeHinting = Hinting::Light;

inline constexpr int16_t kHairline = 1;
// The ring key focus draws around a target: this far from it, this thick.
inline constexpr int16_t kFocusRingGap = 4;
inline constexpr int16_t kFocusRingWidth = 4;
// The ring's corner round a cover: a cover is square, and a rounder ring
// would run over its corners.
inline constexpr uint8_t kCoverRingRadius = 2 * kFocusRingGap + kFocusRingWidth;
// A control that cannot be used is never gray: its box loses its fill and
// keeps a thin outline, whole or dashed.
enum class DisabledPattern : uint8_t { Outline, Dashed };
inline constexpr DisabledPattern kDisabledPattern = DisabledPattern::Outline;
inline constexpr int16_t kDashLength = 8;

// Components.
inline constexpr uint16_t kPermilleMax = 1000;
inline constexpr int16_t kStatusStripHeight = 56;
inline constexpr int16_t kBatteryWidth = 36;
inline constexpr int16_t kBatteryHeight = 18;
inline constexpr int16_t kTabBarHeight = 120;
inline constexpr uint8_t kTabCount = 4;
inline constexpr int16_t kButtonHeight = 72;
// A button beside a heading, wide enough for its label in either language.
inline constexpr int16_t kSideButtonWidth = 152;
inline constexpr int16_t kProgressHeight = 8;
// The hero card's outline stands this far outside the cover and the text.
inline constexpr int16_t kHeroCardGap = 8;
inline constexpr uint8_t kTitleLines = 2;
inline constexpr uint8_t kPlaceholderLines = 4;
inline constexpr uint8_t kMessageLines = 2;
// A book's title at the head of its sheet, and a file's name among its details.
inline constexpr uint8_t kSheetTitleLines = 3;
inline constexpr uint8_t kFileNameLines = 2;
inline constexpr int16_t kToastHeight = 136;
inline constexpr int16_t kEmptyStateHeight = 320;

// A list row is drawn as tall as a touch target and the gap to the next one,
// so rows touch while their hit areas keep the gap.
inline constexpr int16_t kRowHeight = kTouchTarget + kTargetGap;
inline constexpr int16_t kHeaderHeight = kTouchTarget;
// The box of a button that shows an icon.
inline constexpr int16_t kIconButton = kButtonHeight;
inline constexpr uint8_t kFilterSegments = 4;
inline constexpr int16_t kToggleWidth = 72;
inline constexpr int16_t kToggleHeight = 40;
inline constexpr int16_t kToggleKnobInset = 6;
// Room for a stepper's value between its two buttons.
inline constexpr int16_t kStepperValueWidth = 112;
inline constexpr int16_t kSliderKnobWidth = 24;
inline constexpr int16_t kSliderKnobHeight = 48;
inline constexpr int16_t kSheetGrabberWidth = 72;
inline constexpr int16_t kSheetGrabberHeight = 6;
inline constexpr int16_t kDialogHeight = 320;
inline constexpr uint8_t kDialogLines = 4;
// What stands over a screen is on a layer of its own: a toast or a sheet,
// and above them a dialog.
inline constexpr uint8_t kOverlayLayer = 1;
inline constexpr uint8_t kDialogLayer = 2;
inline constexpr int16_t kFieldHeight = kButtonHeight;
inline constexpr int16_t kKeyHeight = kTouchTarget;
inline constexpr uint8_t kKeyboardRows = 4;
// What the two keys without a character raise.
inline constexpr int16_t kKeyBackspace = 8;
inline constexpr int16_t kKeySpace = 32;

// The Library: what one page holds as rows, as cover tiles, and beside the
// keyboard; and the ways to sort.
inline constexpr uint8_t kLibraryRows = 4;
inline constexpr uint8_t kLibraryGridRows = 2;
inline constexpr uint8_t kLibraryGridItems = kLibraryGridRows * kShelfTiles;
inline constexpr uint8_t kSearchRows = 3;
inline constexpr uint8_t kSortOptions = 3;
inline constexpr uint8_t kViewOptions = 3;

// Settings: the groups; the rows of a group that fits one page, and of each
// page of one that does not, where the pager takes a row's place; and the
// most options a choice sheet offers.
inline constexpr uint8_t kSettingsGroups = 6;
inline constexpr uint8_t kSettingsRows = 7;
inline constexpr uint8_t kSettingsPagedRows = 6;
inline constexpr uint8_t kSettingsChoices = 4;

// The system screens: how far a notice's message wraps; the steps of
// first-run setup, the room its font sample takes, and its tap-zone diagram.
inline constexpr uint8_t kNoticeLines = 4;
inline constexpr uint8_t kSetupSteps = 3;
inline constexpr int16_t kSetupSampleHeight = 360;
inline constexpr uint8_t kTapZoneCount = 3;
inline constexpr int16_t kZoneDiagramHeight = 400;

}  // namespace dink::tokens
