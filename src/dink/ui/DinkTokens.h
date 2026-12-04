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

inline constexpr uint16_t kCoverTileWidth = 144;
inline constexpr uint16_t kCoverTileHeight = 216;
inline constexpr uint16_t kCoverHeroWidth = 208;
inline constexpr uint16_t kCoverHeroHeight = 312;
inline constexpr uint16_t kCoverSleepWidth = 400;
inline constexpr uint16_t kCoverSleepHeight = 600;

// The look.
enum class Hinting : uint8_t { None, Light, Auto };

inline constexpr int16_t kStroke = 2;
inline constexpr uint8_t kRadius = 8;
inline constexpr int16_t kSpace1 = 8;
inline constexpr int16_t kSpace2 = 16;
inline constexpr int16_t kSpace3 = 24;
inline constexpr int16_t kSpace4 = 32;
inline constexpr int16_t kSpace5 = 48;
// Glyph coverage at or above this is ink in chrome text.
inline constexpr uint8_t kGlyphThreshold = 128;
inline constexpr Hinting kChromeHinting = Hinting::Light;

}  // namespace dink::tokens
