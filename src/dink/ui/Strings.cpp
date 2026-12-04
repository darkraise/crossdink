#include "Strings.h"

#include <cstddef>

#include "Canvas.h"

namespace dink::ui {

namespace {

struct Entry {
  const char* en;
  const char* vi;
};

// In StringId order.
constexpr Entry kStrings[] = {
    {"Home", "Trang chủ"},   {"Library", "Thư viện"}, {"Stats", "Thống kê"},
    {"Settings", "Cài đặt"}, {"Back", "Quay lại"},    {"Search", "Tìm kiếm"},
};

static_assert(sizeof(kStrings) / sizeof(kStrings[0]) == static_cast<size_t>(StringId::Count), "one entry per StringId");

}  // namespace

const char* tr(StringId id, Lang lang) {
  const Entry& entry = kStrings[static_cast<size_t>(id)];
  return lang == Lang::Vi ? entry.vi : entry.en;
}

}  // namespace dink::ui
