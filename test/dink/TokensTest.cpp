#include <gtest/gtest.h>

#include <type_traits>

#include "dink/ui/DinkTokens.h"
#include "dink/ui/Theme.h"
#include "dink/ui/Toolkit.h"

namespace tokens = dink::tokens;

TEST(Tokens, ProductValues) {
  EXPECT_EQ(tokens::kTouchTarget, 104);
  EXPECT_EQ(tokens::kTargetGap, 16);
  EXPECT_EQ(tokens::kTextCaption, 26);
  EXPECT_EQ(tokens::kTextBody, 34);
  EXPECT_EQ(tokens::kTextTitle, 44);
  EXPECT_EQ(tokens::kTextHeading, 56);
  EXPECT_EQ(tokens::kScreenMargin, 32);
  EXPECT_EQ(tokens::kReaderTextMin, 28);
  EXPECT_EQ(tokens::kReaderTextMax, 72);
  EXPECT_EQ(tokens::kReaderTextStep, 2);
  EXPECT_EQ(tokens::kReaderTextDefault, 44);
  EXPECT_EQ(tokens::kReaderMarginMin, 24);
  EXPECT_EQ(tokens::kReaderMarginMax, 96);
  EXPECT_EQ(tokens::kEdgeDeadBand, 24);
  EXPECT_EQ(tokens::kKeyMinWidth, 64);
  EXPECT_EQ(tokens::kKeyboardColumns, 10);
}

TEST(Tokens, ReaderTextDefaultIsOnTheScale) {
  EXPECT_GE(tokens::kReaderTextDefault, tokens::kReaderTextMin);
  EXPECT_LE(tokens::kReaderTextDefault, tokens::kReaderTextMax);
  EXPECT_EQ((tokens::kReaderTextDefault - tokens::kReaderTextMin) % tokens::kReaderTextStep, 0);
  EXPECT_EQ((tokens::kReaderTextMax - tokens::kReaderTextMin) % tokens::kReaderTextStep, 0);
}

TEST(Tokens, ThemeMapsTouchSize) {
  const dink::fui::ThemeTokens theme = dink::ui::toThemeTokens();
  EXPECT_EQ(theme.minTouchSize, 104);
  EXPECT_EQ(theme.rowHeight, tokens::kTouchTarget);
  EXPECT_EQ(theme.listTouchMinRowHeight, tokens::kTouchTarget);
  EXPECT_EQ(theme.listTouchRowGap, tokens::kTargetGap);
}

TEST(Tokens, FrameHoldsTheInteractionBudget) {
  static_assert(std::is_same_v<dink::ui::UiFrame, dink::fui::Frame<tokens::kMaxInteractions>>);
  EXPECT_EQ(tokens::kMaxInteractions, 64u);
}
