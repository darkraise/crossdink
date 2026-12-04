#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "dataset/Dataset.h"
#include "dink/screens/Models.h"
#include "dink/ui/DinkTokens.h"

namespace {

using dink::BookSummary;
using dink::boards::CoverSize;

constexpr uint32_t kSeed = 0xD1CE0001;
constexpr size_t kBookCount = 5000;
constexpr size_t kLongTitle = 120;
constexpr uint32_t kCombiningFirst = 0x0300;
constexpr uint32_t kCombiningLast = 0x036F;
constexpr uint32_t kHan = 0x4E2D;
// A Latin letter with a Vietnamese tone or shape mark sits in one of these.
constexpr uint32_t kLatinExtendedAdditionalFirst = 0x1EA0;
constexpr uint32_t kLatinExtendedAdditionalLast = 0x1EF9;

std::vector<uint32_t> codepoints(const char* utf8) {
  std::vector<uint32_t> out;
  const auto* p = reinterpret_cast<const uint8_t*>(utf8);
  while (*p != 0) {
    uint32_t codepoint = *p;
    size_t length = 1;
    if ((*p & 0xE0) == 0xC0) {
      codepoint = *p & 0x1Fu;
      length = 2;
    } else if ((*p & 0xF0) == 0xE0) {
      codepoint = *p & 0x0Fu;
      length = 3;
    } else if ((*p & 0xF8) == 0xF0) {
      codepoint = *p & 0x07u;
      length = 4;
    }
    for (size_t i = 1; i < length; ++i) codepoint = (codepoint << 6) | (p[i] & 0x3Fu);
    out.push_back(codepoint);
    p += length;
  }
  return out;
}

bool holdsBetween(const std::vector<uint32_t>& text, uint32_t first, uint32_t last) {
  for (const uint32_t codepoint : text) {
    if (codepoint >= first && codepoint <= last) return true;
  }
  return false;
}

bool isDecomposed(const BookSummary& book) {
  return holdsBetween(codepoints(book.title), kCombiningFirst, kCombiningLast);
}

bool isPrecomposedVietnamese(const BookSummary& book) {
  return !isDecomposed(book) &&
         holdsBetween(codepoints(book.title), kLatinExtendedAdditionalFirst, kLatinExtendedAdditionalLast);
}

bool isAscii(const char* text) {
  for (const char* p = text; *p != 0; ++p) {
    if (static_cast<uint8_t>(*p) >= 0x80) return false;
  }
  return true;
}

bool endsWith(const std::string& text, const std::string& tail) {
  return text.size() >= tail.size() && text.compare(text.size() - tail.size(), tail.size(), tail) == 0;
}

bool sameFields(const BookSummary& a, const BookSummary& b) {
  return std::strcmp(a.title, b.title) == 0 && std::strcmp(a.author, b.author) == 0 &&
         std::strcmp(a.fileName, b.fileName) == 0 && a.coverIndex == b.coverIndex &&
         a.progressPermille == b.progressPermille && a.sizeBytes == b.sizeBytes && a.chapterCount == b.chapterCount &&
         a.isNew == b.isNew && a.finished == b.finished;
}

uint64_t hashOfTitles(const std::vector<BookSummary>& books) {
  uint64_t hash = 0xcbf29ce484222325ull;
  for (const BookSummary& book : books) {
    // The terminator is hashed too, so two titles never run together.
    for (const char* p = book.title;; ++p) {
      hash = (hash ^ static_cast<uint8_t>(*p)) * 0x100000001b3ull;
      if (*p == 0) break;
    }
  }
  return hash;
}

}  // namespace

TEST(Dataset, SameSeedSameRecords) {
  const std::vector<BookSummary> first = dink::boards::generate(kSeed);
  const std::vector<BookSummary> second = dink::boards::generate(kSeed);
  ASSERT_EQ(first.size(), kBookCount);
  ASSERT_EQ(second.size(), kBookCount);
  for (size_t i = 0; i < kBookCount; ++i) {
    ASSERT_TRUE(sameFields(first[i], second[i])) << "record " << i;
  }
  EXPECT_EQ(hashOfTitles(first), 0xfb7463fda8df8f3aull);
}

TEST(Dataset, AnotherSeedGivesOtherRecords) {
  const std::vector<BookSummary> first = dink::boards::generate(kSeed);
  const std::vector<BookSummary> other = dink::boards::generate(kSeed + 1);
  ASSERT_EQ(other.size(), kBookCount);
  EXPECT_NE(hashOfTitles(first), hashOfTitles(other));
}

TEST(Dataset, HoldsEveryWorstCase) {
  const std::vector<BookSummary>& books = dink::boards::fixtures().books;
  ASSERT_EQ(books.size(), kBookCount);

  size_t decomposed = 0;
  size_t english = 0;
  size_t noCover = 0;
  size_t singleChapterThreeMegabytes = 0;
  size_t han = 0;
  for (const BookSummary& book : books) {
    const std::vector<uint32_t> title = codepoints(book.title);
    if (isDecomposed(book)) ++decomposed;
    if (!title.empty() && isAscii(book.title)) ++english;
    if (book.coverIndex == -1) ++noCover;
    if (book.sizeBytes == 3u * 1024 * 1024 && book.chapterCount == 1) ++singleChapterThreeMegabytes;
    if (holdsBetween(title, kHan, kHan)) ++han;
    EXPECT_GE(book.coverIndex, -1);
    EXPECT_LT(book.coverIndex, dink::boards::kCoverCount);
    EXPECT_LE(book.progressPermille, 1000);
    EXPECT_GT(std::strlen(book.fileName), 0u);
  }
  EXPECT_EQ(decomposed, 1u);
  EXPECT_GT(english, 0u);
  EXPECT_GT(noCover, 0u);
  EXPECT_EQ(singleChapterThreeMegabytes, 1u);
  EXPECT_EQ(han, 1u);

  // The Home and Sleep screen worst case, whole in one record.
  const BookSummary& longest = books[dink::boards::kBookLongVietnamese];
  EXPECT_EQ(codepoints(longest.title).size(), kLongTitle);
  EXPECT_TRUE(isPrecomposedVietnamese(longest));
  EXPECT_STREQ(longest.author, "");
  EXPECT_EQ(longest.coverIndex, -1);

  // The Book sheet worst case: its title is the file name.
  const BookSummary& unnamed = books[dink::boards::kBookFileNameOnly];
  EXPECT_STREQ(unnamed.title, "");
  EXPECT_STREQ(unnamed.author, "");
  EXPECT_EQ(std::strlen(unnamed.fileName), kLongTitle);
  EXPECT_TRUE(isAscii(unnamed.fileName));
  EXPECT_TRUE(endsWith(unnamed.fileName, ".epub"));
  EXPECT_EQ(unnamed.coverIndex, -1);
  EXPECT_EQ(unnamed.progressPermille, 0);
  EXPECT_FALSE(unnamed.finished);

  EXPECT_TRUE(isDecomposed(books[dink::boards::kBookDecomposed]));
  EXPECT_TRUE(isAscii(books[dink::boards::kBookEnglish].title));
  EXPECT_GT(std::strlen(books[dink::boards::kBookEnglish].title), 0u);
  EXPECT_EQ(books[dink::boards::kBookSingleChapter].sizeBytes, 3u * 1024 * 1024);
  EXPECT_EQ(books[dink::boards::kBookSingleChapter].chapterCount, 1);
  EXPECT_TRUE(holdsBetween(codepoints(books[dink::boards::kBookMissingGlyph].title), kHan, kHan));
  EXPECT_TRUE(isPrecomposedVietnamese(books[dink::boards::kBookVietnamese]));
  EXPECT_GE(books[dink::boards::kBookVietnamese].coverIndex, 0);
  EXPECT_TRUE(books[dink::boards::kBookFinished].finished);
  EXPECT_EQ(books[dink::boards::kBookFinished].progressPermille, 1000);
}

TEST(Dataset, EmptyCardIsAvailable) { EXPECT_TRUE(dink::boards::emptyCard().books.empty()); }

TEST(Dataset, CoversAreSixteenLevel) {
  const struct {
    CoverSize size;
    uint16_t width;
    uint16_t height;
  } sizes[] = {
      {CoverSize::Tile, dink::tokens::kCoverTileWidth, dink::tokens::kCoverTileHeight},
      {CoverSize::Hero, dink::tokens::kCoverHeroWidth, dink::tokens::kCoverHeroHeight},
      {CoverSize::Sleep, dink::tokens::kCoverSleepWidth, dink::tokens::kCoverSleepHeight},
  };
  std::string missing;
  ASSERT_TRUE(dink::boards::fixturesReady(&missing)) << missing;
  const dink::boards::Fixtures& set = dink::boards::fixtures();
  for (int16_t index = 0; index < dink::boards::kCoverCount; ++index) {
    for (const auto& size : sizes) {
      const dink::ui::GrayImage& image = set.cover(index, size.size);
      ASSERT_EQ(image.width, size.width) << "cover " << index;
      ASSERT_EQ(image.height, size.height) << "cover " << index;
      ASSERT_NE(image.levels, nullptr);
      std::set<uint8_t> levels;
      const size_t rowBytes = (static_cast<size_t>(image.width) + 1) / 2;
      for (size_t i = 0; i < rowBytes * image.height; ++i) {
        levels.insert(static_cast<uint8_t>(image.levels[i] >> 4));
        levels.insert(static_cast<uint8_t>(image.levels[i] & 0x0F));
      }
      EXPECT_GE(levels.size(), 4u) << "cover " << index;
    }
  }
  EXPECT_EQ(set.cover(-1, CoverSize::Tile).width, 0);
  EXPECT_EQ(set.cover(dink::boards::kCoverCount, CoverSize::Tile).width, 0);
}

TEST(Dataset, MissingCoverFileIsNamed) {
  const std::filesystem::path empty = std::filesystem::current_path() / "dataset-tmp" / "no-covers";
  std::filesystem::remove_all(empty);
  std::filesystem::create_directories(empty);
  dink::boards::Fixtures set;
  std::string missing;
  EXPECT_FALSE(dink::boards::loadCovers(empty.generic_string(), &set, &missing));
  const std::string tail = "cover-0-tile.g4";
  ASSERT_GE(missing.size(), tail.size());
  EXPECT_EQ(missing.substr(missing.size() - tail.size()), tail);
}

TEST(Dataset, ShortCoverFileIsRefused) {
  const std::filesystem::path folder = std::filesystem::current_path() / "dataset-tmp" / "short-cover";
  std::filesystem::remove_all(folder);
  std::filesystem::create_directories(folder);
  const std::string path = (folder / "cover-0-tile.g4").generic_string();
  FILE* file = std::fopen(path.c_str(), "wb");
  ASSERT_NE(file, nullptr);
  // A header for a tile cover with no pixel behind it.
  const uint8_t header[] = {static_cast<uint8_t>(dink::tokens::kCoverTileWidth), 0,
                            static_cast<uint8_t>(dink::tokens::kCoverTileHeight), 0};
  std::fwrite(header, 1, sizeof(header), file);
  std::fclose(file);

  dink::boards::Fixtures set;
  std::string missing;
  EXPECT_FALSE(dink::boards::loadCovers(folder.generic_string(), &set, &missing));
  EXPECT_EQ(missing, path);
}
