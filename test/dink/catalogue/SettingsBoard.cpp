#include <cstddef>
#include <cstdint>

#include "Catalogue.h"
#include "dink/screens/Settings.h"
#include "dink/ui/DinkTokens.h"

// Settings (UI-9) in the states of spec 3.8. The rows of each group are that
// table's first draft; the owner settles them on this board.

namespace dink::boards {

namespace {

using ui::Lang;
using ui::SettingKind;
using ui::StringId;

constexpr char kContract[] = "UI-9";

// One row of a group, with the value the board shows in each language.
struct Draft {
  StringId label;
  SettingKind kind;
  const char* english;
  const char* vietnamese;
  bool checked;
};

constexpr Draft kReading[] = {
    {StringId::Font, SettingKind::Value, "Literata", "Literata", false},
    {StringId::TextSize, SettingKind::Stepper, "44 px", "44 px", false},
    {StringId::LineSpacing, SettingKind::Stepper, "130%", "130%", false},
    {StringId::Margins, SettingKind::Stepper, "48 px", "48 px", false},
    {StringId::Justified, SettingKind::Toggle, nullptr, nullptr, true},
    {StringId::Footer, SettingKind::Value, "Full", "Đầy đủ", false},
    {StringId::TapZones, SettingKind::Value, "Standard", "Chuẩn", false},
    {StringId::LeftHandedLayout, SettingKind::Toggle, nullptr, nullptr, false},
};

constexpr Draft kDisplay[] = {
    {StringId::Theme, SettingKind::Value, "Light", "Sáng", false},
    {StringId::WaveformProfile, SettingKind::Value, "Balanced", "Cân bằng", false},
    {StringId::CleaningRefresh, SettingKind::Value, "Every 6 pages", "Mỗi 6 trang", false},
    {StringId::Vcom, SettingKind::Value, "1350 mV", "1350 mV", false},
    {StringId::SleepScreen, SettingKind::Value, "Book cover", "Bìa sách", false},
};

constexpr Draft kControls[] = {
    {StringId::VolumeKeys, SettingKind::Value, "Turn pages", "Lật trang", false},
    {StringId::BezelKeys, SettingKind::Value, "Turn pages", "Lật trang", false},
    {StringId::ShortcutKey, SettingKind::Value, "Quick panel", "Bảng nhanh", false},
    {StringId::Vibration, SettingKind::Toggle, nullptr, nullptr, true},
};

constexpr Draft kLibrary[] = {
    {StringId::DefaultSort, SettingKind::Value, "Recent", "Gần đây", false},
    {StringId::DefaultView, SettingKind::Value, "List", "Danh sách", false},
    {StringId::RebuildIndex, SettingKind::Value, nullptr, nullptr, false},
};

constexpr Draft kNetwork[] = {
    {StringId::WiFi, SettingKind::Value, "Nha Minh 5G", "Nha Minh 5G", false},
    {StringId::KoreaderSync, SettingKind::Value, "Off", "Tắt", false},
    {StringId::OpdsCatalogues, SettingKind::Value, "2", "2", false},
    {StringId::Calibre, SettingKind::Value, "Off", "Tắt", false},
};

constexpr Draft kDevice[] = {
    {StringId::Language, SettingKind::Value, "English", "Tiếng Việt", false},
    {StringId::DateAndTime, SettingKind::Value, "5 Dec, 21:04", "5 thg 12, 21:04", false},
    {StringId::AutoPowerOff, SettingKind::Value, "30 min", "30 phút", false},
    {StringId::BatteryLog, SettingKind::Value, nullptr, nullptr, false},
    {StringId::Storage, SettingKind::Value, "12.4 GB free", "Còn 12,4 GB", false},
    {StringId::FirmwareUpdate, SettingKind::Value, "1.0.0", "1.0.0", false},
    {StringId::About, SettingKind::Value, nullptr, nullptr, false},
};

// The worst case gives every row of the Network page a value too long for
// it; the network's name is the 32-character one.
constexpr char kLongNetwork[] = "Thu Vien Tong Hop Thanh Pho - 5G";
static_assert(sizeof(kLongNetwork) - 1 == 32, "the worst case is a 32-character name");
constexpr const char* kLongValues[] = {
    kLongNetwork,
    "sync.koreader.example.org:7200/users",
    "Project Gutenberg, Standard Ebooks, Manybooks",
    "calibre-library.home.example:8080",
};

constexpr char kTextSizeMax[] = "72 px";
constexpr char kLineSpacingMin[] = "100%";

// Page `page` of a group. A group of up to tokens::kSettingsRows rows is one
// page; a longer one leaves a row's place to the pager on every page.
SettingsState pageOf(SettingsGroup group, const Draft* drafts, size_t count, uint32_t page, Lang lang) {
  SettingsState state;
  state.inGroup = true;
  state.group = group;
  const size_t perPage = count > tokens::kSettingsRows ? tokens::kSettingsPagedRows : tokens::kSettingsRows;
  state.pageCount = static_cast<uint32_t>((count + perPage - 1) / perPage);
  state.page = page;
  for (size_t i = (page - 1) * perPage; i < count && state.rowCount < perPage; ++i) {
    SettingsRow& row = state.rows[state.rowCount++];
    row.label = drafts[i].label;
    row.kind = drafts[i].kind;
    row.value = lang == Lang::Vi ? drafts[i].vietnamese : drafts[i].english;
    row.checked = drafts[i].checked;
  }
  return state;
}

template <size_t N>
SettingsState firstPage(SettingsGroup group, const Draft (&drafts)[N], Lang lang) {
  return pageOf(group, drafts, N, 1, lang);
}

SettingsState groups(Lang) { return SettingsState{}; }

SettingsState reading(Lang lang) { return firstPage(SettingsGroup::Reading, kReading, lang); }
SettingsState display(Lang lang) { return firstPage(SettingsGroup::Display, kDisplay, lang); }
SettingsState controls(Lang lang) { return firstPage(SettingsGroup::Controls, kControls, lang); }
SettingsState library(Lang lang) { return firstPage(SettingsGroup::Library, kLibrary, lang); }
SettingsState network(Lang lang) { return firstPage(SettingsGroup::Network, kNetwork, lang); }
SettingsState device(Lang lang) { return firstPage(SettingsGroup::Device, kDevice, lang); }

// The waveform profile's sheet over the Display page.
SettingsState choosing(Lang lang) {
  SettingsState state = display(lang);
  state.choiceTitle = StringId::WaveformProfile;
  state.choices[state.choiceCount++] = StringId::Clear;
  state.choices[state.choiceCount++] = StringId::Balanced;
  state.choices[state.choiceCount++] = StringId::Fast;
  state.chosen = 1;
  return state;
}

// The last page of Reading, with Left-handed layout just turned on.
SettingsState toggling(Lang lang) {
  SettingsState state = pageOf(SettingsGroup::Reading, kReading, sizeof(kReading) / sizeof(kReading[0]), 2, lang);
  for (uint8_t i = 0; i < state.rowCount; ++i) {
    if (state.rows[i].label == StringId::LeftHandedLayout) state.rows[i].checked = true;
  }
  return state;
}

// Text size at the top of its range and line spacing at the bottom: each has
// one button that cannot be used.
SettingsState stepping(Lang lang) {
  SettingsState state = reading(lang);
  for (uint8_t i = 0; i < state.rowCount; ++i) {
    SettingsRow& row = state.rows[i];
    if (row.label == StringId::TextSize) {
      row.value = kTextSizeMax;
      row.atMax = true;
    } else if (row.label == StringId::LineSpacing) {
      row.value = kLineSpacingMin;
      row.atMin = true;
    }
  }
  return state;
}

SettingsState worstCase(Lang lang) {
  SettingsState state = network(lang);
  const size_t values = sizeof(kLongValues) / sizeof(kLongValues[0]);
  for (uint8_t i = 0; i < state.rowCount && i < values; ++i) state.rows[i].value = kLongValues[i];
  return state;
}

template <SettingsState (*make)(Lang)>
void draw(ui::Canvas& canvas, ui::UiFrame& frame, const Fixtures&) {
  drawSettings(canvas, frame, make(canvas.lang()));
}

// Focus moves in reading order: down the groups; on a page Back, then the
// rows.
constexpr InputStep kNext{InputStep::Key, 0, 0, kKeyFocusNext};
constexpr InputStep kFocusGroup[] = {kNext, kNext};
constexpr InputStep kFocusRow[] = {kNext, kNext};

// The middle of a page's first row on the upright screen.
constexpr int16_t kScreenWidth = 684;
constexpr int16_t kFirstRowY = tokens::kScreenMargin + tokens::kHeaderHeight + tokens::kSpace1 + tokens::kRowHeight / 2;
constexpr InputStep kPressRow[] = {{InputStep::TouchDown, kScreenWidth / 2, kFirstRowY, 0}};

#define DINK_PLAIN(name, matrix, flags, make) {name, kContract, matrix, flags, false, nullptr, 0, draw<make>}
#define DINK_STATE(name, script, make) \
  {name, kContract, 0, 0, false, script, sizeof(script) / sizeof(script[0]), draw<make>}

constexpr StateDef kStates[] = {
    DINK_PLAIN("groups", kPopulated, 0, groups),
    DINK_PLAIN("page-reading", kPopulated, kPagedList, reading),
    DINK_PLAIN("page-display", kPopulated, 0, display),
    DINK_PLAIN("page-controls", kPopulated, 0, controls),
    DINK_PLAIN("page-library", kPopulated, 0, library),
    DINK_PLAIN("page-network", kPopulated, 0, network),
    DINK_PLAIN("page-device", kPopulated, 0, device),
    DINK_PLAIN("changing-choice", 0, 0, choosing),
    DINK_PLAIN("changing-toggle", 0, kPagedList, toggling),
    DINK_PLAIN("changing-stepper", 0, kPagedList, stepping),
    DINK_PLAIN("worst-case", kWorstCase, 0, worstCase),
    DINK_STATE("focus-group", kFocusGroup, groups),
    DINK_STATE("focus-row", kFocusRow, display),
    DINK_STATE("pressed-row", kPressRow, display),
};

#undef DINK_STATE
#undef DINK_PLAIN

constexpr MatrixNote kNotes[] = {
    {kLoading, false, nullptr, "the rows are fixed and held in memory"},
    {kEmpty, false, nullptr, "the rows are fixed and held in memory"},
    {kError, true, "each row's epic", "a row's action can fail only once the epic that builds it exists"},
    {kIndexing, false, nullptr, "Rebuild index starts it and the Library shows it"},
};

constexpr BoardDef kSettings{
    "settings", "Settings", kStates, sizeof(kStates) / sizeof(kStates[0]), kNotes, sizeof(kNotes) / sizeof(kNotes[0])};

}  // namespace

const BoardDef& settingsBoard() { return kSettings; }

}  // namespace dink::boards
