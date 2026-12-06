#include "dink/ui/Format.h"

#include <string>

#include "dink/ui/Compose.h"
#include "dink/ui/DinkTokens.h"

namespace dink::ui {

namespace {

constexpr uint32_t kBase = 10;
constexpr uint8_t kGroupDigits = 3;
constexpr uint8_t kDigitsMax = 10;
constexpr uint16_t kPermillePerPercent = 10;
constexpr uint16_t kMinutesPerHour = 60;
constexpr uint8_t kClockDigits = 2;
constexpr char kPlaceholder = '%';
constexpr char kCutMark[] = "...";
// A UTF-8 byte that continues a character has these two top bits.
constexpr uint8_t kContinuationMask = 0xC0;
constexpr uint8_t kContinuationBits = 0x80;

bool startsCharacter(char c) { return (static_cast<uint8_t>(c) & kContinuationMask) != kContinuationBits; }

class Writer {
 public:
  Writer(char* out, size_t size) : out_(out), size_(size) {
    if (size_ > 0) out_[0] = '\0';
  }

  void put(char c) {
    if (used_ + 1 >= size_) return;
    out_[used_++] = c;
    out_[used_] = '\0';
  }

  // `separator` of 0 writes the digits unbroken.
  void number(uint32_t value, char separator, uint8_t minDigits) {
    char digits[kDigitsMax];
    uint8_t count = 0;
    do {
      digits[count++] = static_cast<char>('0' + value % kBase);
      value /= kBase;
    } while (value > 0 || count < minDigits);
    while (count > 0) {
      put(digits[--count]);
      if (separator != '\0' && count > 0 && count % kGroupDigits == 0) put(separator);
    }
  }

 private:
  char* out_;
  size_t size_;
  size_t used_ = 0;
};

char thousandsSeparator(Lang lang) { return lang == Lang::Vi ? '.' : ','; }

}  // namespace

void formatPercent(char* out, size_t size, uint8_t percent) {
  Writer writer(out, size);
  writer.number(percent, '\0', 1);
  writer.put('%');
}

void formatProgress(char* out, size_t size, uint16_t permille) {
  const uint16_t shown = permille > tokens::kPermilleMax ? tokens::kPermilleMax : permille;
  formatPercent(out, size, static_cast<uint8_t>(shown / kPermillePerPercent));
}

void formatClock(char* out, size_t size, uint16_t minuteOfDay) {
  Writer writer(out, size);
  writer.number(minuteOfDay / kMinutesPerHour, '\0', kClockDigits);
  writer.put(':');
  writer.number(minuteOfDay % kMinutesPerHour, '\0', kClockDigits);
}

void formatText(char* out, size_t size, StringId pattern, Lang lang, uint32_t first, uint32_t second) {
  Writer writer(out, size);
  for (const char* p = tr(pattern, lang); *p != '\0'; ++p) {
    const bool numbered = *p == kPlaceholder && (p[1] == '1' || p[1] == '2');
    if (!numbered) {
      writer.put(*p);
      continue;
    }
    writer.number(p[1] == '1' ? first : second, thousandsSeparator(lang), 1);
    ++p;
  }
}

void formatQuoting(char* out, size_t size, StringId pattern, Lang lang, const char* text, uint8_t maxChars) {
  Writer writer(out, size);
  for (const char* p = tr(pattern, lang); *p != '\0'; ++p) {
    if (*p != kPlaceholder || p[1] != '1') {
      writer.put(*p);
      continue;
    }
    ++p;
    uint8_t characters = 0;
    // Counted and cut as written: a letter stored with its marks apart is one.
    const std::string whole = composed(text);
    const char* c = whole.c_str();
    for (; *c != '\0'; ++c) {
      if (startsCharacter(*c) && characters++ == maxChars) break;
      writer.put(*c);
    }
    if (*c != '\0') {
      for (const char* mark = kCutMark; *mark != '\0'; ++mark) writer.put(*mark);
    }
  }
}

void formatPair(char* out, size_t size, const char* first, const char* second) {
  if (size == 0) return;
  constexpr char kBetween[] = " · ";
  size_t used = 0;
  for (const char* part : {first, kBetween, second}) {
    for (const char* p = part; p != nullptr && *p != '\0' && used + 1 < size; ++p) out[used++] = *p;
  }
  out[used] = '\0';
}

}  // namespace dink::ui
