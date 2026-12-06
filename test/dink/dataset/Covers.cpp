#include <cstddef>
#include <fstream>
#include <iterator>

#include "Dataset.h"

namespace dink::boards {

namespace {

constexpr const char* kSizeNames[kCoverSizeCount] = {"tile", "hero", "sleep"};
constexpr size_t kHeaderBytes = 4;
constexpr ui::GrayImage kNoCover{0, 0, nullptr};

// Width and height as 16-bit little-endian, then the levels: 4 bits per
// pixel, high nibble first, each row starting on a byte.
bool readCover(const std::string& path, Fixtures::Cover* out) {
  std::ifstream file(path, std::ios::binary);
  if (!file) return false;
  const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  if (bytes.size() < kHeaderBytes) return false;
  const uint16_t width = static_cast<uint16_t>(bytes[0] | (bytes[1] << 8));
  const uint16_t height = static_cast<uint16_t>(bytes[2] | (bytes[3] << 8));
  const size_t rowBytes = (static_cast<size_t>(width) + 1) / 2;
  if (width == 0 || height == 0 || bytes.size() != kHeaderBytes + rowBytes * height) return false;
  out->levels.assign(bytes.begin() + kHeaderBytes, bytes.end());
  out->image = ui::GrayImage{width, height, out->levels.data()};
  return true;
}

}  // namespace

const ui::GrayImage& Fixtures::cover(int16_t coverIndex, CoverSize size) const {
  if (coverIndex < 0 || coverIndex >= kCoverCount) return kNoCover;
  return covers[coverIndex][static_cast<uint8_t>(size)].image;
}

bool loadCovers(const std::string& dir, Fixtures* out, std::string* missingPath) {
  for (int16_t index = 0; index < kCoverCount; ++index) {
    for (uint8_t size = 0; size < kCoverSizeCount; ++size) {
      const std::string path = dir + "/cover-" + std::to_string(index) + "-" + kSizeNames[size] + ".g4";
      if (readCover(path, &out->covers[index][size])) continue;
      if (missingPath != nullptr) *missingPath = path;
      return false;
    }
  }
  return true;
}

}  // namespace dink::boards
