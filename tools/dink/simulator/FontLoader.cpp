#include "FontLoader.h"

#include <fstream>
#include <iterator>

namespace dink::sim {

namespace {

constexpr char kSansFile[] = "BeVietnamPro-Regular.ttf";
constexpr char kSansStrongFile[] = "BeVietnamPro-SemiBold.ttf";
constexpr char kSerifFile[] = "Literata-Regular.ttf";

bool readFile(const std::string& path, std::vector<uint8_t>* out) {
  std::ifstream file(path, std::ios::binary);
  if (!file) return false;
  out->assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
  return !out->empty();
}

dink::ui::FontBytes bytesOf(const std::vector<uint8_t>& data) {
  return dink::ui::FontBytes{data.data(), static_cast<uint32_t>(data.size())};
}

}  // namespace

dink::ui::FontSet LoadedFonts::set() const {
  return dink::ui::FontSet{bytesOf(sans), bytesOf(sansStrong), bytesOf(serif)};
}

bool loadFonts(const std::string& dir, LoadedFonts* out, std::string* missingPath) {
  const struct {
    const char* name;
    std::vector<uint8_t>* into;
  } files[] = {{kSansFile, &out->sans}, {kSansStrongFile, &out->sansStrong}, {kSerifFile, &out->serif}};
  for (const auto& file : files) {
    const std::string path = dir + "/" + file.name;
    if (readFile(path, file.into)) continue;
    if (missingPath != nullptr) *missingPath = path;
    return false;
  }
  return true;
}

}  // namespace dink::sim
