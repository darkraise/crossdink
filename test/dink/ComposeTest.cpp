#include <gtest/gtest.h>

#include <string>

#include "dink/ui/Compose.h"

namespace {

namespace ui = dink::ui;

// Every letter Unicode composes from a, e, i, o, u or y and the marks
// Vietnamese uses, a space after each: first as the base letter followed by
// its marks, then as the one character.
constexpr char kDecomposedLower[] =
    "a\u0300 a\u0301 a\u0302 a\u0303 e\u0300 e\u0301 e\u0302 i\u0300 i\u0301 i\u0302 o\u0300 o\u0301 "
    "o\u0302 o\u0303 u\u0300 u\u0301 u\u0302 y\u0301 a\u0306 e\u0306 i\u0303 i\u0306 o\u0306 u\u0303 "
    "u\u0306 y\u0302 o\u031B u\u031B a\u0323 a\u0309 a\u0302\u0301 a\u0302\u0300 a\u0302\u0309 a\u0302\u0303 "
    "a\u0323\u0302 a\u0306\u0301 "
    "a\u0306\u0300 a\u0306\u0309 a\u0306\u0303 a\u0323\u0306 e\u0323 e\u0309 e\u0303 e\u0302\u0301 e\u0302\u0300 "
    "e\u0302\u0309 e\u0302\u0303 e\u0323\u0302 "
    "i\u0309 i\u0323 o\u0323 o\u0309 o\u0302\u0301 o\u0302\u0300 o\u0302\u0309 o\u0302\u0303 o\u0323\u0302 "
    "o\u031B\u0301 o\u031B\u0300 o\u031B\u0309 "
    "o\u031B\u0303 o\u031B\u0323 u\u0323 u\u0309 u\u031B\u0301 u\u031B\u0300 u\u031B\u0309 u\u031B\u0303 u\u031B\u0323 "
    "y\u0300 y\u0323 y\u0309 "
    "y\u0303";
constexpr char kComposedLower[] =
    "à á â ã è é ê ì í î ò ó "
    "ô õ ù ú û ý ă ĕ ĩ ĭ ŏ ũ "
    "ŭ ŷ ơ ư ạ ả ấ ầ ẩ ẫ ậ ắ "
    "ằ ẳ ẵ ặ ẹ ẻ ẽ ế ề ể ễ ệ "
    "ỉ ị ọ ỏ ố ồ ổ ỗ ộ ớ ờ ở "
    "ỡ ợ ụ ủ ứ ừ ử ữ ự ỳ ỵ ỷ "
    "ỹ";
constexpr char kDecomposedUpper[] =
    "A\u0300 A\u0301 A\u0302 A\u0303 E\u0300 E\u0301 E\u0302 I\u0300 I\u0301 I\u0302 O\u0300 O\u0301 "
    "O\u0302 O\u0303 U\u0300 U\u0301 U\u0302 Y\u0301 A\u0306 E\u0306 I\u0303 I\u0306 O\u0306 U\u0303 "
    "U\u0306 Y\u0302 O\u031B U\u031B A\u0323 A\u0309 A\u0302\u0301 A\u0302\u0300 A\u0302\u0309 A\u0302\u0303 "
    "A\u0323\u0302 A\u0306\u0301 "
    "A\u0306\u0300 A\u0306\u0309 A\u0306\u0303 A\u0323\u0306 E\u0323 E\u0309 E\u0303 E\u0302\u0301 E\u0302\u0300 "
    "E\u0302\u0309 E\u0302\u0303 E\u0323\u0302 "
    "I\u0309 I\u0323 O\u0323 O\u0309 O\u0302\u0301 O\u0302\u0300 O\u0302\u0309 O\u0302\u0303 O\u0323\u0302 "
    "O\u031B\u0301 O\u031B\u0300 O\u031B\u0309 "
    "O\u031B\u0303 O\u031B\u0323 U\u0323 U\u0309 U\u031B\u0301 U\u031B\u0300 U\u031B\u0309 U\u031B\u0303 U\u031B\u0323 "
    "Y\u0300 Y\u0323 Y\u0309 "
    "Y\u0303";
constexpr char kComposedUpper[] =
    "À Á Â Ã È É Ê Ì Í Î Ò Ó "
    "Ô Õ Ù Ú Û Ý Ă Ĕ Ĩ Ĭ Ŏ Ũ "
    "Ŭ Ŷ Ơ Ư Ạ Ả Ấ Ầ Ẩ Ẫ Ậ Ắ "
    "Ằ Ẳ Ẵ Ặ Ẹ Ẻ Ẽ Ế Ề Ể Ễ Ệ "
    "Ỉ Ị Ọ Ỏ Ố Ồ Ổ Ỗ Ộ Ớ Ờ Ở "
    "Ỡ Ợ Ụ Ủ Ứ Ừ Ử Ữ Ự Ỳ Ỵ Ỷ "
    "Ỹ";

}  // namespace

TEST(Compose, JoinsADecomposedTitle) {
  EXPECT_EQ(ui::composed("Tie\u0302\u0301ng Vie\u0323\u0302t cho ngu\u031Bo\u031B\u0300i đo\u0323c"),
            "Tiếng Việt cho người đọc");
}

TEST(Compose, JoinsEveryVietnameseLetter) {
  EXPECT_EQ(ui::composed(kDecomposedLower), kComposedLower);
  EXPECT_EQ(ui::composed(kDecomposedUpper), kComposedUpper);
}

TEST(Compose, JoinsMarksStoredInTheOtherOrder) {
  // The vowel's own mark first, then the dot below it, and a tone before the horn.
  EXPECT_EQ(ui::composed("e\u0302\u0323 a\u0306\u0323 o\u0300\u031B"), "ệ ặ ờ");
  // A composed letter takes a further mark.
  EXPECT_EQ(ui::composed("ê\u0301 ơ\u0323"), "ế ợ");
}

TEST(Compose, LeavesOtherTextAsGiven) {
  EXPECT_EQ(ui::composed(nullptr), "");
  EXPECT_EQ(ui::composed(""), "");
  EXPECT_EQ(ui::composed("Dune"), "Dune");
  EXPECT_EQ(ui::composed("Số Đỏ"), "Số Đỏ");
  // No Vietnamese letter is written with these: the mark stays a mark.
  EXPECT_EQ(ui::composed("n\u0303"), "n\u0303");
  EXPECT_EQ(ui::composed("a\u0308"), "a\u0308");
  EXPECT_EQ(ui::composed("\u0301a"), "\u0301a");
  EXPECT_EQ(ui::composed("\xF0\x9F\x93\x96\u0301"), "\xF0\x9F\x93\x96\u0301");
  EXPECT_EQ(ui::composed("\xFF\u0301 \xE1\xBA"), "\xFF\u0301 \xE1\xBA");
}

TEST(Compose, AMarkThatDoesNotJoinEndsItsLetter) { EXPECT_EQ(ui::composed("a\u0308\u0301"), "a\u0308\u0301"); }
