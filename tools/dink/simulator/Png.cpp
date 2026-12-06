#include "Png.h"

#include <miniz.h>

#include <cstddef>
#include <cstring>
#include <fstream>
#include <iterator>
#include <utility>

namespace dink::sim {

namespace {

constexpr uint8_t kSignature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
constexpr uint8_t kBitDepth = 4;
constexpr uint8_t kColourGray = 0;
constexpr uint8_t kDarkest = 15;
constexpr size_t kHeaderBytes = 13;
constexpr int kDeflateLevel = 6;
// A header names its size before any data is read, so the reader takes no
// more than a few times the panel's longest side.
constexpr uint32_t kMaxSide = 4096;

void appendBigEndian32(std::vector<uint8_t>& bytes, uint32_t value) {
  bytes.push_back(static_cast<uint8_t>(value >> 24));
  bytes.push_back(static_cast<uint8_t>(value >> 16));
  bytes.push_back(static_cast<uint8_t>(value >> 8));
  bytes.push_back(static_cast<uint8_t>(value));
}

uint32_t bigEndian32(const uint8_t* bytes) {
  return (static_cast<uint32_t>(bytes[0]) << 24) | (static_cast<uint32_t>(bytes[1]) << 16) |
         (static_cast<uint32_t>(bytes[2]) << 8) | static_cast<uint32_t>(bytes[3]);
}

uint32_t chunkCrc(const char* type, const uint8_t* data, size_t size) {
  mz_ulong crc = mz_crc32(MZ_CRC32_INIT, reinterpret_cast<const unsigned char*>(type), 4);
  if (size > 0) crc = mz_crc32(crc, data, size);
  return static_cast<uint32_t>(crc);
}

void appendChunk(std::vector<uint8_t>& file, const char* type, const std::vector<uint8_t>& data) {
  appendBigEndian32(file, static_cast<uint32_t>(data.size()));
  file.insert(file.end(), type, type + 4);
  file.insert(file.end(), data.begin(), data.end());
  appendBigEndian32(file, chunkCrc(type, data.data(), data.size()));
}

size_t rowBytes(uint16_t width) { return (static_cast<size_t>(width) + 1) / 2; }

// Each row is a filter byte (0, none) and two pixels per byte, the left one in the high nibble.
std::vector<uint8_t> packRows(const Image& image) {
  const size_t stride = 1 + rowBytes(image.width);
  std::vector<uint8_t> raw(stride * image.height, 0);
  for (size_t y = 0; y < image.height; ++y) {
    uint8_t* row = raw.data() + y * stride + 1;
    for (size_t x = 0; x < image.width; ++x) {
      const uint8_t sample = static_cast<uint8_t>(kDarkest - image.levels[y * image.width + x]);
      row[x / 2] = static_cast<uint8_t>(row[x / 2] | ((x % 2 == 0) ? (sample << 4) : sample));
    }
  }
  return raw;
}

struct Chunk {
  const uint8_t* data = nullptr;
  uint32_t size = 0;
};

// Reads the chunk at `offset` when it has the expected type and a valid CRC.
bool takeChunk(const std::vector<uint8_t>& file, size_t& offset, const char* type, Chunk* chunk) {
  if (file.size() - offset < 12) return false;
  const uint32_t size = bigEndian32(file.data() + offset);
  if (file.size() - offset - 12 < size) return false;
  const uint8_t* body = file.data() + offset + 8;
  if (std::memcmp(file.data() + offset + 4, type, 4) != 0) return false;
  if (bigEndian32(body + size) != chunkCrc(type, body, size)) return false;
  chunk->data = body;
  chunk->size = size;
  offset += 12 + static_cast<size_t>(size);
  return true;
}

}  // namespace

bool writePng(const std::string& path, const Image& image) {
  if (image.width == 0 || image.height == 0) return false;
  if (image.levels.size() != static_cast<size_t>(image.width) * image.height) return false;
  for (const uint8_t level : image.levels) {
    if (level > kDarkest) return false;
  }

  std::vector<uint8_t> header;
  appendBigEndian32(header, image.width);
  appendBigEndian32(header, image.height);
  header.insert(header.end(), {kBitDepth, kColourGray, 0, 0, 0});

  const std::vector<uint8_t> raw = packRows(image);
  mz_ulong packedSize = mz_compressBound(static_cast<mz_ulong>(raw.size()));
  std::vector<uint8_t> packed(packedSize);
  if (mz_compress2(packed.data(), &packedSize, raw.data(), static_cast<mz_ulong>(raw.size()), kDeflateLevel) != MZ_OK) {
    return false;
  }
  packed.resize(packedSize);

  std::vector<uint8_t> file(kSignature, kSignature + sizeof(kSignature));
  appendChunk(file, "IHDR", header);
  appendChunk(file, "IDAT", packed);
  appendChunk(file, "IEND", {});

  std::ofstream stream(path, std::ios::binary | std::ios::trunc);
  stream.write(reinterpret_cast<const char*>(file.data()), static_cast<std::streamsize>(file.size()));
  stream.close();
  return !stream.fail();
}

bool readPng(const std::string& path, Image* out) {
  std::ifstream stream(path, std::ios::binary);
  if (!stream) return false;
  const std::vector<uint8_t> file((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
  if (file.size() < sizeof(kSignature) || std::memcmp(file.data(), kSignature, sizeof(kSignature)) != 0) return false;

  size_t offset = sizeof(kSignature);
  Chunk header;
  Chunk data;
  Chunk end;
  if (!takeChunk(file, offset, "IHDR", &header) || header.size != kHeaderBytes) return false;
  if (!takeChunk(file, offset, "IDAT", &data)) return false;
  if (!takeChunk(file, offset, "IEND", &end) || end.size != 0 || offset != file.size()) return false;

  const uint32_t width = bigEndian32(header.data);
  const uint32_t height = bigEndian32(header.data + 4);
  if (width == 0 || height == 0 || width > kMaxSide || height > kMaxSide) return false;
  const uint8_t expected[5] = {kBitDepth, kColourGray, 0, 0, 0};
  if (std::memcmp(header.data + 8, expected, sizeof(expected)) != 0) return false;

  const size_t stride = 1 + rowBytes(static_cast<uint16_t>(width));
  std::vector<uint8_t> raw(stride * height);
  mz_ulong rawSize = static_cast<mz_ulong>(raw.size());
  if (mz_uncompress(raw.data(), &rawSize, data.data, data.size) != MZ_OK || rawSize != raw.size()) return false;

  Image image;
  image.width = static_cast<uint16_t>(width);
  image.height = static_cast<uint16_t>(height);
  image.levels.resize(static_cast<size_t>(width) * height);
  for (size_t y = 0; y < height; ++y) {
    const uint8_t* row = raw.data() + y * stride;
    if (row[0] != 0) return false;
    for (size_t x = 0; x < width; ++x) {
      const uint8_t byte = row[1 + x / 2];
      const uint8_t sample = (x % 2 == 0) ? static_cast<uint8_t>(byte >> 4) : static_cast<uint8_t>(byte & 0x0F);
      image.levels[y * width + x] = static_cast<uint8_t>(kDarkest - sample);
    }
    if (width % 2 == 1 && (row[stride - 1] & 0x0F) != 0) return false;
  }
  *out = std::move(image);
  return true;
}

uint64_t fnv1a64(const Image& image) {
  constexpr uint64_t kOffsetBasis = 0xCBF29CE484222325ull;
  constexpr uint64_t kPrime = 0x100000001B3ull;
  uint64_t hash = kOffsetBasis;
  const auto mix = [&hash](uint8_t byte) {
    hash ^= byte;
    hash *= kPrime;
  };
  mix(static_cast<uint8_t>(image.width & 0xFF));
  mix(static_cast<uint8_t>(image.width >> 8));
  mix(static_cast<uint8_t>(image.height & 0xFF));
  mix(static_cast<uint8_t>(image.height >> 8));
  for (const uint8_t level : image.levels) mix(level);
  return hash;
}

}  // namespace dink::sim
