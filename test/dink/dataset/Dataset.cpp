#include "Dataset.h"

namespace dink::boards {

namespace {

constexpr ui::GrayImage kNoCover{0, 0, nullptr};

}  // namespace

const ui::GrayImage& Fixtures::cover(int16_t, CoverSize) const { return kNoCover; }

std::vector<BookSummary> generate(uint32_t) { return {}; }

const Fixtures& fixtures() {
  static const Fixtures set{};
  return set;
}

const Fixtures& emptyCard() {
  static const Fixtures set{};
  return set;
}

}  // namespace dink::boards
