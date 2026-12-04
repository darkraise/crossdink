#pragma once

// The look round: three token sets Home is rendered in, for the owner to pick
// from. This file goes when the pick is written into DinkTokens.h.

#include <cstdint>

#include "DinkTokens.h"
#include "Fonts.h"
#include "Theme.h"

namespace dink::ui {

// How the tab bar marks the current tab.
enum class TabMark : uint8_t { Pill, Underline, Block };

// Where the hero card puts its cover: beside the text at the cover's own
// size, or leading a band that runs the full width of the screen.
enum class HeroLayout : uint8_t { Beside, CoverLed };

struct Look {
  // The file of the strong sans face in the bundled font folder.
  const char* strongFile = "BeVietnamPro-SemiBold.ttf";

  int16_t stroke = tokens::kStroke;
  uint8_t radius = tokens::kRadius;
  int16_t tabRule = tokens::kStroke;

  BoxLook primaryButton = BoxLook::Filled;
  BoxLook secondaryButton = BoxLook::Outline;

  // The outline round a cover: this far from it, this thick; none at 0.
  int16_t coverFrameGap = 0;
  int16_t coverFrameWidth = 0;
  // The hero card carries that outline round the whole card.
  bool heroCard = false;

  // The ground of the status strip and the tab bar.
  Tone bars = Tone::Paper;
  TabMark tabMark = TabMark::Pill;
  int16_t tabUnderline = 0;

  HeroLayout hero = HeroLayout::Beside;
  // The part of the large cover a cover-led hero shows.
  int16_t heroCoverWidth = 0;
  int16_t heroGap = tokens::kSpace1;

  FontRole shelfHeading = FontRole::BodyStrong;
};

// The look every other board is drawn in until the pick.
inline constexpr Look kBaseLook{};

constexpr Look quietLook() {
  Look look;
  look.strongFile = "BeVietnamPro-Regular.ttf";
  look.radius = 4;
  look.tabRule = tokens::kHairline;
  look.primaryButton = BoxLook::Outline;
  look.secondaryButton = BoxLook::Bare;
  look.coverFrameWidth = tokens::kHairline;
  look.tabMark = TabMark::Underline;
  look.tabUnderline = 4;
  return look;
}

constexpr Look framedLook() {
  Look look;
  look.coverFrameGap = 4;
  look.coverFrameWidth = tokens::kStroke;
  look.heroCard = true;
  return look;
}

constexpr Look boldLook() {
  Look look;
  look.strongFile = "BeVietnamPro-Bold.ttf";
  look.stroke = 4;
  look.radius = 0;
  look.bars = Tone::Ink;
  look.tabMark = TabMark::Block;
  look.hero = HeroLayout::CoverLed;
  look.heroCoverWidth = 272;
  look.heroGap = 0;
  look.shelfHeading = FontRole::TitleStrong;
  return look;
}

inline constexpr Look kQuietLook = quietLook();
inline constexpr Look kFramedLook = framedLook();
inline constexpr Look kBoldLook = boldLook();

}  // namespace dink::ui
