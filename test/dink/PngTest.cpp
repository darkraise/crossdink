#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "Png.h"

namespace {

constexpr uint16_t kWidth = 684;
constexpr uint16_t kHeight = 1216;

dink::sim::Image gradient() {
  dink::sim::Image image;
  image.width = kWidth;
  image.height = kHeight;
  image.levels.resize(static_cast<size_t>(kWidth) * kHeight);
  for (uint32_t y = 0; y < kHeight; ++y) {
    for (uint32_t x = 0; x < kWidth; ++x) {
      image.levels[y * kWidth + x] = static_cast<uint8_t>((x + y) % 16);
    }
  }
  return image;
}

uint32_t bigEndian32(const std::vector<uint8_t>& bytes, size_t offset) {
  return (static_cast<uint32_t>(bytes[offset]) << 24) | (static_cast<uint32_t>(bytes[offset + 1]) << 16) |
         (static_cast<uint32_t>(bytes[offset + 2]) << 8) | static_cast<uint32_t>(bytes[offset + 3]);
}

}  // namespace

TEST(Png, RoundTripKeepsEveryLevel) {
  const dink::sim::Image written = gradient();
  ASSERT_TRUE(dink::sim::writePng("png-round-trip.png", written));

  dink::sim::Image read;
  ASSERT_TRUE(dink::sim::readPng("png-round-trip.png", &read));
  EXPECT_EQ(read.width, written.width);
  EXPECT_EQ(read.height, written.height);
  EXPECT_EQ(read.levels, written.levels);
}

TEST(Png, HeaderIsFourBitGray) {
  ASSERT_TRUE(dink::sim::writePng("png-header.png", gradient()));

  std::ifstream file("png-header.png", std::ios::binary);
  const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  ASSERT_GE(bytes.size(), 26u);
  EXPECT_EQ(bigEndian32(bytes, 16), kWidth);
  EXPECT_EQ(bigEndian32(bytes, 20), kHeight);
  EXPECT_EQ(bytes[24], 4);
  EXPECT_EQ(bytes[25], 0);
}

TEST(Png, ReaderTakesNoImageFarLargerThanThePanel) {
  dink::sim::Image wide;
  wide.width = 4096;
  wide.height = 1;
  wide.levels.assign(wide.width, 0);
  ASSERT_TRUE(dink::sim::writePng("png-widest.png", wide));
  dink::sim::Image read;
  EXPECT_TRUE(dink::sim::readPng("png-widest.png", &read));

  dink::sim::Image tall;
  tall.width = 1;
  tall.height = 4097;
  tall.levels.assign(tall.height, 0);
  ASSERT_TRUE(dink::sim::writePng("png-too-tall.png", tall));
  EXPECT_FALSE(dink::sim::readPng("png-too-tall.png", &read));
  wide.width = 4097;
  wide.levels.assign(wide.width, 0);
  ASSERT_TRUE(dink::sim::writePng("png-too-wide.png", wide));
  EXPECT_FALSE(dink::sim::readPng("png-too-wide.png", &read));
}

TEST(Png, ReaderRejectsWhatTheWriterDoesNotProduce) {
  std::ofstream("png-not-a-png.png", std::ios::binary) << "not a png";
  dink::sim::Image read;
  EXPECT_FALSE(dink::sim::readPng("png-not-a-png.png", &read));
  EXPECT_FALSE(dink::sim::readPng("png-absent.png", &read));
}
