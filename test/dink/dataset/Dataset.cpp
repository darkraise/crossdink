#include "Dataset.h"

#include <cstddef>
#include <cstdio>
#include <cstring>

namespace dink::boards {

namespace {

constexpr uint32_t kSeed = 0xD1CE0001;
constexpr size_t kBookCount = 5000;
constexpr size_t kLongTitleLength = 120;
constexpr uint32_t kMebibyte = 1024u * 1024u;
constexpr uint16_t kWholeBook = 1000;

// xorshift32: the same numbers on every platform, which no standard-library
// distribution promises.
class Random {
 public:
  explicit Random(uint32_t seed) : state_(seed != 0 ? seed : kSeed) {}

  uint32_t next() {
    state_ ^= state_ << 13;
    state_ ^= state_ >> 17;
    state_ ^= state_ << 5;
    return state_;
  }

  uint32_t below(uint32_t limit) { return next() % limit; }

 private:
  uint32_t state_;
};

constexpr const char* kEnglishOpenings[] = {"The",   "A",       "Our",   "Last",     "First",
                                            "Quiet", "Distant", "Small", "Northern", "Every"};
constexpr const char* kEnglishWords[] = {
    "river",   "house", "garden", "winter",   "summer",  "letters", "road",    "harbour", "light",   "night",
    "morning", "city",  "island", "mountain", "story",   "stories", "memory",  "sea",     "sky",     "rain",
    "wind",    "field", "bridge", "station",  "library", "journey", "silence", "orchard", "lantern", "window"};
constexpr const char* kEnglishFirstNames[] = {"Eleanor", "Jonas", "Maya", "Arthur", "Clara", "Hugo",
                                              "Iris",    "Leon",  "Nora", "Felix",  "Ada",   "Silas"};
constexpr const char* kEnglishLastNames[] = {"Whitcombe", "Reyes",   "Okafor",      "Lindqvist", "Marlowe",
                                             "Haddad",    "Brennan", "Castellanos", "Novak",     "Ashdown"};

// Precomposed, as a Vietnamese keyboard writes them.
constexpr const char* kVietnameseOpenings[] = {"Những", "Một",   "Chuyện", "Người", "Mùa",  "Đêm",
                                               "Dòng",  "Tiếng", "Bến",    "Ngày",  "Trên", "Giữa"};
// Words of one to seven characters, so a title can be filled to an exact length.
constexpr const char* kVietnameseWords[] = {"mùa", "thu", "hoa",  "sông", "núi",   "biển",   "trời", "đêm",   "ngày",
                                            "gió", "mưa", "nắng", "phố",  "làng",  "quê",    "nhà",  "đường", "xa",
                                            "gần", "cũ",  "mới",  "xanh", "trắng", "vàng",   "lặng", "lẽ",    "nhỏ",
                                            "lớn", "ký",  "ức",   "giấc", "mơ",    "thương", "nhớ",  "tuổi",  "trẻ",
                                            "ở",   "và",  "của",  "trên", "dưới",  "nghiêng"};
constexpr const char* kVietnameseFamilyNames[] = {"Nguyễn", "Trần", "Lê",  "Phạm", "Hoàng",
                                                  "Vũ",     "Đặng", "Bùi", "Đỗ",   "Hồ"};
constexpr const char* kVietnameseMiddleNames[] = {"Văn", "Thị", "Minh", "Ngọc", "Quốc", "Thanh", "Hữu", "Thu"};
constexpr const char* kVietnameseGivenNames[] = {"An",  "Bình", "Châu", "Dũng",  "Hà",  "Hương", "Khoa", "Lan",
                                                 "Mai", "Nam",  "Phúc", "Quỳnh", "Sơn", "Tâm",   "Vy"};

template <size_t N>
const char* pick(Random& random, const char* const (&from)[N]) {
  return from[random.below(static_cast<uint32_t>(N))];
}

size_t characters(const char* utf8) {
  size_t count = 0;
  for (const char* p = utf8; *p != 0; ++p) {
    if ((static_cast<uint8_t>(*p) & 0xC0) != 0x80) ++count;
  }
  return count;
}

// Cut at a character boundary when the text is longer than the field.
template <size_t N>
void put(char (&field)[N], const std::string& text) {
  size_t length = text.size() < N - 1 ? text.size() : N - 1;
  while (length > 0 && length < text.size() && (static_cast<uint8_t>(text[length]) & 0xC0) == 0x80) --length;
  std::memcpy(field, text.data(), length);
  field[length] = '\0';
}

// Vietnamese words up to exactly `length` characters, ending on a whole word.
std::string vietnameseOfLength(size_t length) {
  constexpr size_t kWordCount = sizeof(kVietnameseWords) / sizeof(kVietnameseWords[0]);
  std::string text = kVietnameseOpenings[0];
  size_t count = characters(text.c_str());
  size_t cursor = 0;
  while (count < length) {
    // A space and a word: the word either ends the text or leaves room for
    // another space and a word of two characters.
    const size_t room = length - count - 1;
    const char* chosen = nullptr;
    for (size_t tried = 0; tried < kWordCount && chosen == nullptr; ++tried) {
      const char* word = kVietnameseWords[(cursor + tried) % kWordCount];
      const size_t size = characters(word);
      if (size == room || size + 3 <= room) {
        chosen = word;
        cursor = (cursor + tried + 1) % kWordCount;
      }
    }
    if (chosen == nullptr) break;
    text += ' ';
    text += chosen;
    count += 1 + characters(chosen);
  }
  return text;
}

std::string longFileName() {
  constexpr char kPiece[] = "untitled-scan-";
  constexpr char kExtension[] = ".epub";
  const size_t stemLength = kLongTitleLength - (sizeof(kExtension) - 1);
  std::string name;
  while (name.size() < stemLength) name += kPiece;
  name.resize(stemLength);
  if (name.back() == '-') name.back() = 'x';
  return name + kExtension;
}

void fillSpecialBooks(std::vector<BookSummary>* books) {
  BookSummary& longest = (*books)[kBookLongVietnamese];
  put(longest.title, vietnameseOfLength(kLongTitleLength));
  put(longest.fileName, "truyen-dai.epub");
  longest.coverIndex = -1;
  longest.progressPermille = 421;
  longest.sizeBytes = 2 * kMebibyte;
  longest.chapterCount = 34;

  BookSummary& unnamed = (*books)[kBookFileNameOnly];
  put(unnamed.fileName, longFileName());
  unnamed.coverIndex = -1;
  unnamed.sizeBytes = kMebibyte;
  unnamed.chapterCount = 12;
  unnamed.isNew = true;

  BookSummary& decomposed = (*books)[kBookDecomposed];
  // "Tiếng Việt cho người đọc", each mark a character of its own.
  put(decomposed.title, "Tie\u0302\u0301ng Vie\u0323\u0302t cho ngu\u031Bo\u031B\u0300i \u0111o\u0323c");
  put(decomposed.author, "Nguyễn Văn An");
  put(decomposed.fileName, "tieng-viet.epub");
  decomposed.coverIndex = 2;
  decomposed.progressPermille = 87;
  decomposed.sizeBytes = kMebibyte / 2;
  decomposed.chapterCount = 9;

  BookSummary& english = (*books)[kBookEnglish];
  put(english.title, "The Quiet Harbour at the End of Winter");
  put(english.author, "Eleanor Whitcombe");
  put(english.fileName, "quiet-harbour.epub");
  english.coverIndex = 0;
  english.progressPermille = 640;
  english.sizeBytes = kMebibyte + kMebibyte / 4;
  english.chapterCount = 27;

  BookSummary& single = (*books)[kBookSingleChapter];
  put(single.title, "One Long Chapter");
  put(single.author, "Maya Okafor");
  put(single.fileName, "one-long-chapter.epub");
  single.coverIndex = 1;
  single.progressPermille = 12;
  single.sizeBytes = 3 * kMebibyte;
  single.chapterCount = 1;

  BookSummary& han = (*books)[kBookMissingGlyph];
  put(han.title, "\u4E2D and Other Characters");
  put(han.author, "Leon Novak");
  put(han.fileName, "other-characters.epub");
  han.coverIndex = 3;
  han.progressPermille = 305;
  han.sizeBytes = kMebibyte;
  han.chapterCount = 18;

  BookSummary& vietnamese = (*books)[kBookVietnamese];
  put(vietnamese.title, "Những ngày mưa ở phố nhỏ");
  put(vietnamese.author, "Trần Thị Mai Hương");
  put(vietnamese.fileName, "nhung-ngay-mua.epub");
  vietnamese.coverIndex = 4;
  vietnamese.progressPermille = 215;
  vietnamese.sizeBytes = kMebibyte;
  vietnamese.chapterCount = 21;

  BookSummary& finished = (*books)[kBookFinished];
  put(finished.title, "A Finished Book of Short Tales");
  put(finished.author, "Jonas Reyes");
  put(finished.fileName, "short-tales.epub");
  finished.coverIndex = 5;
  finished.progressPermille = kWholeBook;
  finished.sizeBytes = kMebibyte / 4;
  finished.chapterCount = 14;
  finished.finished = true;
}

void fillRandomBook(Random& random, size_t index, BookSummary* book) {
  constexpr uint32_t kMoreWords = 6;
  constexpr uint32_t kCoverChoices = 8;
  constexpr uint32_t kProgressChoices = 12;
  constexpr uint32_t kSmallestBytes = 64 * 1024;
  constexpr uint32_t kSizeSpread = 24 * kMebibyte;
  constexpr uint32_t kChapterSpread = 79;

  const bool vietnamese = random.below(2) == 0;
  std::string title = vietnamese ? pick(random, kVietnameseOpenings) : pick(random, kEnglishOpenings);
  const uint32_t more = random.below(kMoreWords);
  for (uint32_t i = 0; i < more; ++i) {
    title += ' ';
    title += vietnamese ? pick(random, kVietnameseWords) : pick(random, kEnglishWords);
  }
  put(book->title, title);

  std::string author;
  if (vietnamese) {
    author = pick(random, kVietnameseFamilyNames);
    author += ' ';
    author += pick(random, kVietnameseMiddleNames);
    author += ' ';
    author += pick(random, kVietnameseGivenNames);
  } else {
    author = pick(random, kEnglishFirstNames);
    author += ' ';
    author += pick(random, kEnglishLastNames);
  }
  put(book->author, author);

  char fileName[sizeof("book-00000.epub")];
  std::snprintf(fileName, sizeof(fileName), "book-%05u.epub", static_cast<unsigned>(index));
  put(book->fileName, fileName);

  const uint32_t cover = random.below(kCoverChoices);
  book->coverIndex = cover < static_cast<uint32_t>(kCoverCount) ? static_cast<int16_t>(cover) : int16_t{-1};

  // One book in twelve is unopened and one in twelve is read to the end.
  const uint32_t progress = random.below(kProgressChoices);
  if (progress == 0) {
    book->progressPermille = 0;
  } else if (progress == 1) {
    book->progressPermille = kWholeBook;
  } else {
    book->progressPermille = static_cast<uint16_t>(1 + random.below(kWholeBook - 1));
  }
  book->finished = book->progressPermille == kWholeBook;
  book->isNew = book->progressPermille == 0 && random.below(3) == 0;
  book->sizeBytes = kSmallestBytes + random.below(kSizeSpread);
  // Never one chapter: that is the single-chapter record's own property.
  book->chapterCount = static_cast<uint16_t>(2 + random.below(kChapterSpread));
}

struct Built {
  Fixtures set;
  bool ready = false;
  std::string missingPath;
};

const Built& built() {
  static const Built* const once = [] {
    auto* made = new Built;
    made->set.books = generate(kSeed);
    made->ready =
        loadCovers(std::string(DINK_REPO_ROOT) + "/test/dink/fixtures/covers", &made->set, &made->missingPath);
    return made;
  }();
  return *once;
}

}  // namespace

std::vector<BookSummary> generate(uint32_t seed) {
  std::vector<BookSummary> books(kBookCount);
  fillSpecialBooks(&books);
  Random random(seed);
  for (size_t index = kSpecialBookCount; index < kBookCount; ++index) fillRandomBook(random, index, &books[index]);
  return books;
}

const Fixtures& fixtures() { return built().set; }

bool fixturesReady(std::string* missingPath) {
  if (!built().ready && missingPath != nullptr) *missingPath = built().missingPath;
  return built().ready;
}

const Fixtures& emptyCard() {
  static const Fixtures set;
  return set;
}

}  // namespace dink::boards
