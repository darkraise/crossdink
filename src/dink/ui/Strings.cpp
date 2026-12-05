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
    {"Sort: Recent", "Xếp: Gần đây"},
    {"Sort: Title", "Xếp: Tên sách"},
    {"Sort: Author", "Xếp: Tác giả"},
    {"View: List", "Xem: Danh sách"},
    {"View: Grid", "Xem: Lưới"},
    {"View: Folders", "Xem: Thư mục"},
    {"Recent", "Gần đây"},
    {"Title", "Tên sách"},
    {"Author", "Tác giả"},
    {"No results", "Không có kết quả"},
    {"Clear search", "Xóa tìm kiếm"},
    {"No unread books", "Không có sách chưa đọc"},
    {"No finished books yet", "Chưa có sách đọc xong"},
    {"Show all", "Xem tất cả"},
    {"Couldn't read the library", "Không đọc được thư viện"},
    {"Rebuild index", "Lập lại chỉ mục"},
    {"%1 books", "%1 cuốn"},
    {"%1 min left", "Còn %1 phút"},
    {"Couldn't open this book", "Không mở được sách này"},
    {"Back to library", "Về thư viện"},
    {"Contents", "Mục lục"},
    {"Text", "Chữ"},
    {"Light", "Đèn"},
    {"More", "Thêm"},
    {"Ch. %1", "Ch. %1"},
    {"Line spacing", "Giãn dòng"},
    {"Margins", "Lề"},
    {"Justified", "Căn đều"},
    {"Only this book", "Chỉ sách này"},
    {"Applying...", "Đang áp dụng..."},
    {"%1 px", "%1 px"},
    {"Warmth", "Độ ấm"},
    {"Wi-Fi", "Wi-Fi"},
    {"Night", "Đêm"},
    {"Refresh", "Làm mới"},
    {"Transfer", "Truyền tệp"},
    {"Sleep", "Ngủ"},
    {"Off", "Tắt"},
    {"Connecting...", "Đang kết nối..."},
    {"Couldn't connect to %1", "Không kết nối được %1"},
    {"Start", "Bắt đầu đọc"},
    {"Mark finished", "Đánh dấu đọc xong"},
    {"Remove from Reading", "Bỏ khỏi Đang đọc"},
    {"Book details", "Chi tiết sách"},
    {"Delete", "Xóa"},
    {"Not started", "Chưa bắt đầu"},
    {"Last read %1", "Đọc lần cuối %1"},
    {"File name", "Tên tệp"},
    {"Format", "Định dạng"},
    {"Size", "Dung lượng"},
    {"Date added", "Ngày thêm"},
    {"Folder", "Thư mục"},
    {"Reading", "Đọc sách"},
    {"Display and light", "Màn hình và đèn"},
    {"Controls", "Điều khiển"},
    {"Network", "Mạng"},
    {"Device", "Thiết bị"},
    {"Footer", "Chân trang"},
    {"Tap zones", "Vùng chạm"},
    {"Theme", "Giao diện"},
    {"Waveform profile", "Kiểu làm tươi"},
    {"Cleaning refresh", "Làm sạch màn hình"},
    {"VCOM", "VCOM"},
    {"Sleep screen", "Màn hình ngủ"},
    {"Volume keys", "Phím âm lượng"},
    {"Bezel keys", "Phím viền"},
    {"Shortcut key", "Phím tắt"},
    {"Vibration", "Rung"},
    {"Default sort", "Sắp xếp mặc định"},
    {"Default view", "Kiểu xem mặc định"},
    {"KOReader sync", "Đồng bộ KOReader"},
    {"OPDS catalogues", "Danh mục OPDS"},
    {"Calibre", "Calibre"},
    {"Language", "Ngôn ngữ"},
    {"Date and time", "Ngày và giờ"},
    {"Auto power-off", "Tự tắt nguồn"},
    {"Battery log", "Nhật ký pin"},
    {"Storage", "Bộ nhớ"},
    {"Firmware update", "Cập nhật phần mềm"},
    {"About", "Giới thiệu"},
    {"Clear", "Rõ nét"},
    {"Balanced", "Cân bằng"},
    {"Fast", "Nhanh"},
};

static_assert(sizeof(kStrings) / sizeof(kStrings[0]) == static_cast<size_t>(StringId::Count), "one entry per StringId");

}  // namespace

const char* tr(StringId id, Lang lang) {
  const Entry& entry = kStrings[static_cast<size_t>(id)];
  return lang == Lang::Vi ? entry.vi : entry.en;
}

}  // namespace dink::ui
