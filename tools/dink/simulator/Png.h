#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace dink::sim {

// One gray level per pixel, row-major: 0 is white and 15 the darkest ink.
struct Image {
  uint16_t width = 0;
  uint16_t height = 0;
  std::vector<uint8_t> levels;
};

// Colour type 0, bit depth 4, sample = 15 - level, so a viewer shows level 0 white.
bool writePng(const std::string& path, const Image& image);

// Reads only what writePng wrote: anything else returns false.
bool readPng(const std::string& path, Image* out);

// FNV-1a over width and height (little-endian 16-bit each), then the levels.
uint64_t fnv1a64(const Image& image);

}  // namespace dink::sim
