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
    {"Home", "Trang chủ"},
    {"Library", "Thư viện"},
    {"Stats", "Thống kê"},
    {"Settings", "Cài đặt"},
    {"Back", "Quay lại"},
    {"Search", "Tìm kiếm"},
    {"Continue reading", "Đọc tiếp"},
    {"No books yet", "Chưa có sách"},
    {"Add books", "Thêm sách"},
    {"Nothing in progress", "Chưa đọc dở cuốn nào"},
    {"Open library", "Mở thư viện"},
    {"Marked as finished", "Đã đánh dấu đọc xong"},
    {"Undo", "Hoàn tác"},
    {"Reading (%1)", "Đang đọc (%1)"},
    {"Recently added", "Mới thêm"},
    {"All", "Tất cả"},
    {"%1 min left in chapter", "Còn %1 phút trong chương"},
    {"Indexing %1 of %2", "Đang lập chỉ mục %1 trên %2"},
    {"Couldn't open %1. The file is missing.", "Không mở được %1. Không tìm thấy tệp."},
    {"Reading", "Đang đọc"},
    {"Unread", "Chưa đọc"},
    {"Finished", "Đọc xong"},
    {"Page %1 of %2", "Trang %1 / %2"},
    {"Cancel", "Hủy"},
    {"Opening...", "Đang mở..."},
    {"Sort", "Sắp xếp"},
    {"Text size", "Cỡ chữ"},
    {"Brightness", "Độ sáng"},
    {"Font", "Phông chữ"},
    {"Left-handed layout", "Bố cục tay trái"},
    {"Delete book", "Xóa sách"},
    {"Keep book", "Giữ sách"},
    {"Delete %1? The file is removed from the card.", "Xóa %1? Tệp sẽ bị xóa khỏi thẻ nhớ."},
    {"Search library", "Tìm trong thư viện"},
};

static_assert(sizeof(kStrings) / sizeof(kStrings[0]) == static_cast<size_t>(StringId::Count), "one entry per StringId");

}  // namespace

const char* tr(StringId id, Lang lang) {
  const Entry& entry = kStrings[static_cast<size_t>(id)];
  return lang == Lang::Vi ? entry.vi : entry.en;
}

}  // namespace dink::ui
