#include <gtest/gtest.h>

#include <string>

#include "Png.h"
#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "support/Scene.h"

namespace {

namespace fui = dink::fui;
namespace tokens = dink::tokens;
namespace ui = dink::ui;
using dink::test::Scene;

constexpr char kCjk[] = "\xE4\xB8\xAD";

std::string longTitle() {
  std::string title;
  while (title.size() < 120) title += title.empty() ? "Chuyện" : " chuyện";
  return title;
}

}  // namespace

TEST(Basics, FixedLabelThatDoesNotFitIsRecorded) {
  Scene scene;
  ui::label(*scene.canvas, fui::Rect{32, 100, 40, 60}, ui::StringId::Settings, ui::FontRole::Body, ui::Align::Start);
  ASSERT_EQ(scene.record.truncatedLabels.size(), 1u);
  EXPECT_EQ(scene.record.truncatedLabels[0], static_cast<int16_t>(ui::StringId::Settings));
  // Drawn whole all the same: there is ink right of the 40 px rectangle.
  EXPECT_GT(scene.ink(fui::Rect{72, 100, 200, 60}), 0u);

  Scene wide;
  ui::label(*wide.canvas, fui::Rect{32, 100, 600, 60}, ui::StringId::Settings, ui::FontRole::Body, ui::Align::Start);
  EXPECT_TRUE(wide.record.truncatedLabels.empty());
  ASSERT_EQ(wide.record.labels.size(), 1u);
  EXPECT_EQ(wide.record.labels[0].text, "Settings");
  EXPECT_EQ(wide.record.labels[0].stringId, static_cast<int16_t>(ui::StringId::Settings));
  EXPECT_EQ(wide.record.labels[0].lines, 1);
  EXPECT_FALSE(wide.record.labels[0].ellipsised);
  EXPECT_EQ(wide.record.labels[0].missingGlyphs, 0);
  EXPECT_GT(wide.ink(fui::Rect{32, 100, 600, 60}), 0u);
}

TEST(Basics, LabelFollowsTheLanguageAndTheAlignment) {
  Scene scene(ui::Theme::Light, ui::Lang::Vi);
  const fui::Rect rect{32, 100, 600, 60};
  ui::label(*scene.canvas, rect, ui::StringId::Library, ui::FontRole::Body, ui::Align::End);
  ASSERT_EQ(scene.record.labels.size(), 1u);
  EXPECT_EQ(scene.record.labels[0].text, "Thư viện");
  EXPECT_EQ(scene.ink(fui::Rect{32, 100, 300, 60}), 0u);
  EXPECT_GT(scene.ink(fui::Rect{332, 100, 300, 60}), 0u);
  EXPECT_GT(scene.frames.level(631, 100 + 30) + scene.ink(fui::Rect{600, 100, 32, 60}), 0u);
}

TEST(Basics, BookTextIsEllipsisedNotRecorded) {
  const std::string title = longTitle();
  ASSERT_GE(title.size(), 120u);

  Scene scene;
  const fui::Rect rect{32, 100, 300, 120};
  ui::labelText(*scene.canvas, rect, title.c_str(), ui::FontRole::Body, ui::Align::Start, 2);
  ASSERT_EQ(scene.record.labels.size(), 1u);
  EXPECT_EQ(scene.record.labels[0].lines, 2);
  EXPECT_TRUE(scene.record.labels[0].ellipsised);
  EXPECT_EQ(scene.record.labels[0].text, title);
  EXPECT_EQ(scene.record.labels[0].stringId, -1);
  EXPECT_TRUE(scene.record.truncatedLabels.empty());
  // Nothing is drawn outside the rectangle.
  EXPECT_EQ(scene.ink(fui::Rect{0, 0, 684, 1216}), scene.ink(rect));
  EXPECT_GT(scene.ink(rect), 0u);
  ASSERT_TRUE(dink::sim::writePng("basics-title.png", scene.frames.toImage()));

  Scene wide;
  // Wider than the screen: only the layout is read.
  ui::labelText(*wide.canvas, fui::Rect{0, 100, 2000, 60}, title.c_str(), ui::FontRole::Caption, ui::Align::Start, 2);
  ASSERT_EQ(wide.record.labels.size(), 1u);
  EXPECT_EQ(wide.record.labels[0].lines, 1);
  EXPECT_FALSE(wide.record.labels[0].ellipsised);
}

TEST(Basics, DecomposedTextDrawsAsComposed) {
  const char* const decomposed = "Tie\u0302\u0301ng Vie\u0323\u0302t cho ngu\u031Bo\u031B\u0300i đo\u0323c";
  const fui::Rect rect{32, 100, 600, 60};

  Scene given;
  ui::labelText(*given.canvas, rect, decomposed, ui::FontRole::Body, ui::Align::Start, 1);
  Scene composed;
  ui::labelText(*composed.canvas, rect, "Tiếng Việt cho người đọc", ui::FontRole::Body, ui::Align::Start, 1);

  EXPECT_GT(composed.ink(rect), 0u);
  EXPECT_EQ(given.frames.toImage().levels, composed.frames.toImage().levels);
  ASSERT_EQ(given.record.labels.size(), 1u);
  EXPECT_FALSE(given.record.labels[0].ellipsised);
  // The record keeps the text as the book gave it.
  EXPECT_EQ(given.record.labels[0].text, decomposed);
}

TEST(Basics, OneLongWordIsBrokenAndEllipsised) {
  Scene scene;
  const std::string word(80, 'm');
  const fui::Rect rect{32, 100, 300, 200};
  ui::labelText(*scene.canvas, rect, word.c_str(), ui::FontRole::Body, ui::Align::Start, 3);
  ASSERT_EQ(scene.record.labels.size(), 1u);
  EXPECT_EQ(scene.record.labels[0].lines, 3);
  EXPECT_TRUE(scene.record.labels[0].ellipsised);
  EXPECT_EQ(scene.ink(fui::Rect{0, 0, 684, 1216}), scene.ink(rect));
}

TEST(Basics, MissingGlyphsAreCounted) {
  Scene scene;
  const std::string text = std::string("A ") + kCjk + kCjk + " B";
  ui::labelText(*scene.canvas, fui::Rect{32, 100, 600, 60}, text.c_str(), ui::FontRole::Body, ui::Align::Start, 1);
  ASSERT_EQ(scene.record.labels.size(), 1u);
  EXPECT_EQ(scene.record.labels[0].missingGlyphs, 2);
}

TEST(Basics, RuleIconAndImageDraw) {
  Scene scene;
  ui::rule(*scene.canvas, fui::Rect{32, 100, 600, tokens::kStroke});
  EXPECT_EQ(scene.ink(fui::Rect{32, 100, 600, tokens::kStroke}), 600u * tokens::kStroke);

  const ui::IconId icons[] = {ui::IconId::Battery, ui::IconId::Bookmark,    ui::IconId::NewMark,     ui::IconId::Back,
                              ui::IconId::Search,  ui::IconId::ChevronLeft, ui::IconId::ChevronRight};
  int16_t x = 32;
  for (const ui::IconId id : icons) {
    const fui::Rect cell{x, 200, 64, 64};
    ui::icon(*scene.canvas, cell, id);
    EXPECT_GT(scene.ink(cell), 0u) << "icon " << static_cast<int>(id);
    // Centred at its own size, so the cell's border stays clear.
    EXPECT_EQ(scene.ink(cell), scene.ink(fui::Rect{static_cast<int16_t>(x + 16), 216, 32, 32}));
    x = static_cast<int16_t>(x + 80);
  }

  const std::vector<uint8_t> levels(5 * 10, 0x77);
  ui::image(*scene.canvas, fui::Rect{32, 300, 10, 10}, ui::GrayImage{10, 10, levels.data()});
  EXPECT_EQ(scene.frames.level(36, 304), 7);
  ASSERT_EQ(scene.record.imageRects.size(), 1u);
  ASSERT_TRUE(dink::sim::writePng("basics-icons.png", scene.frames.toImage()));
}

TEST(Basics, TargetRecordsHitAreaAndLayer) {
  Scene scene;
  const fui::Rect drawn{200, 300, 90, 90};
  const fui::Rect hit = ui::target(*scene.canvas, *scene.frame, drawn, dink::Action::OpenTab, 3, 1);
  EXPECT_GE(hit.width, 104);
  EXPECT_GE(hit.height, 104);
  EXPECT_EQ(hit.x + hit.width / 2, drawn.x + drawn.width / 2);
  EXPECT_EQ(hit.y + hit.height / 2, drawn.y + drawn.height / 2);

  ASSERT_EQ(scene.record.targets.size(), 1u);
  const ui::RecordedTarget& recorded = scene.record.targets[0];
  EXPECT_EQ(recorded.hit.x, hit.x);
  EXPECT_EQ(recorded.hit.y, hit.y);
  EXPECT_EQ(recorded.hit.width, hit.width);
  EXPECT_EQ(recorded.hit.height, hit.height);
  EXPECT_EQ(recorded.action, static_cast<uint16_t>(dink::Action::OpenTab));
  EXPECT_EQ(recorded.value, 3);
  EXPECT_EQ(recorded.layer, 1);
  EXPECT_FALSE(recorded.key);

  const fui::Rect large{100, 500, 300, 150};
  const fui::Rect same = ui::target(*scene.canvas, *scene.frame, large, dink::Action::Back, 0, 0);
  EXPECT_EQ(same.width, 300);
  EXPECT_EQ(same.height, 150);
}

TEST(Basics, TargetRaisesItsActionOnATap) {
  Scene scene;
  scene.input.touchReleased = true;
  scene.input.touchX = 245;
  scene.input.touchY = 345;
  ui::target(*scene.canvas, *scene.frame, fui::Rect{200, 300, 90, 90}, dink::Action::OpenTab, 3, 0);
  const fui::ActionEvent event = scene.frame->finish();
  EXPECT_EQ(event.action, static_cast<fui::ActionId>(dink::Action::OpenTab));
  EXPECT_EQ(event.value, 3);
}

TEST(Basics, GivenHitAreaAndKeysAreRecordedAsGiven) {
  Scene scene;
  const fui::Rect hit{210, 300, 104, 120};
  const fui::Rect given =
      ui::targetWithHit(*scene.canvas, *scene.frame, fui::Rect{200, 300, 124, 120}, hit, dink::Action::OpenTab, 1, 0);
  EXPECT_EQ(given.x, 210);
  EXPECT_EQ(given.width, 104);

  const fui::Rect key =
      ui::keyTarget(*scene.canvas, *scene.frame, fui::Rect{0, 900, 64, 104}, dink::Action::Back, 7, 2);
  EXPECT_EQ(key.width, 64);
  ASSERT_EQ(scene.record.targets.size(), 2u);
  EXPECT_FALSE(scene.record.targets[0].key);
  EXPECT_TRUE(scene.record.targets[1].key);
  EXPECT_EQ(scene.record.targets[1].hit.width, 64);
  EXPECT_EQ(scene.record.targets[1].layer, 2);
}

TEST(Basics, SplitRowKeepsGap) {
  fui::Rect parts[4];
  ui::splitRow(fui::Rect{0, 50, 684, 104}, 4, 16, parts);
  EXPECT_EQ(parts[0].x, 0);
  EXPECT_EQ(parts[3].x + parts[3].width, 684);
  for (int i = 0; i < 4; ++i) {
    EXPECT_EQ(parts[i].width, parts[0].width);
    EXPECT_EQ(parts[i].y, 50);
    EXPECT_EQ(parts[i].height, 104);
    if (i > 0) {
      EXPECT_EQ(parts[i].x - (parts[i - 1].x + parts[i - 1].width), 16);
    }
  }

  fui::Rect rows[3];
  ui::splitColumn(fui::Rect{32, 10, 620, 344}, 3, 16, rows);
  EXPECT_EQ(rows[0].y, 10);
  EXPECT_EQ(rows[2].y + rows[2].height, 354);
  EXPECT_EQ(rows[1].y - (rows[0].y + rows[0].height), 16);
  EXPECT_EQ(rows[1].width, 620);
}

TEST(Basics, InsetAndScreenBody) {
  const fui::Rect inner = ui::inset(fui::Rect{10, 20, 100, 200}, 8);
  EXPECT_EQ(inner.x, 18);
  EXPECT_EQ(inner.y, 28);
  EXPECT_EQ(inner.width, 84);
  EXPECT_EQ(inner.height, 184);

  Scene scene;
  const fui::Rect body = ui::screenBody(*scene.canvas);
  EXPECT_EQ(body.x, tokens::kScreenMargin);
  EXPECT_EQ(body.width, 684 - 2 * tokens::kScreenMargin);
  EXPECT_EQ(body.height, 1216 - 2 * tokens::kScreenMargin);
}

TEST(Strings, EveryEntryHasBothLanguages) {
  for (int16_t id = 0; id < static_cast<int16_t>(ui::StringId::Count); ++id) {
    const char* en = ui::tr(static_cast<ui::StringId>(id), ui::Lang::En);
    const char* vi = ui::tr(static_cast<ui::StringId>(id), ui::Lang::Vi);
    ASSERT_NE(en, nullptr);
    ASSERT_NE(vi, nullptr);
    EXPECT_NE(en[0], '\0') << "id " << id;
    EXPECT_NE(vi[0], '\0') << "id " << id;
  }
  EXPECT_STREQ(ui::tr(ui::StringId::Library, ui::Lang::Vi), "Thư viện");
}

TEST(Record, JsonListsEveryField) {
  ui::Record record;
  ui::RecordedTarget target;
  target.hit = fui::Rect{1, 2, 104, 105};
  target.action = 7;
  target.value = -3;
  target.layer = 1;
  target.key = true;
  record.targets.push_back(target);
  record.droppedTargets = 2;
  record.imageRects.push_back(fui::Rect{5, 6, 7, 8});
  record.truncatedLabels.push_back(4);
  ui::RecordedLabel label;
  label.rect = fui::Rect{9, 10, 11, 12};
  label.stringId = 4;
  label.text = "S\xE1\xBB\x91 \"\xC4\x90\xE1\xBB\x8F\"\n";
  label.lines = 2;
  label.ellipsised = true;
  label.missingGlyphs = 1;
  record.labels.push_back(label);
  record.pager = true;

  EXPECT_EQ(ui::toJson(record),
            "{\"targets\":[{\"hit\":[1,2,104,105],\"action\":7,\"value\":-3,\"layer\":1,\"key\":true}],"
            "\"droppedTargets\":2,\"imageRects\":[[5,6,7,8]],\"textRects\":[],\"truncatedLabels\":[4],"
            "\"labels\":[{\"rect\":[9,10,11,12],\"stringId\":4,\"text\":\"S\xE1\xBB\x91 "
            "\\\"\xC4\x90\xE1\xBB\x8F\\\"\\u000a\","
            "\"lines\":2,\"ellipsised\":true,\"missingGlyphs\":1}],\"pager\":true,\"scrollIndicator\":false}\n");
  EXPECT_EQ(
      ui::toJson(ui::Record{}),
      "{\"targets\":[],\"droppedTargets\":0,\"imageRects\":[],\"textRects\":[],\"truncatedLabels\":[],\"labels\":[],"
      "\"pager\":false,\"scrollIndicator\":false}\n");
}

TEST(Basics, ATargetTheFrameHasNoRoomForIsCountedNotRecorded) {
  Scene scene;
  for (size_t i = 0; i <= tokens::kMaxInteractions; ++i) {
    ui::target(*scene.canvas, *scene.frame, fui::Rect{200, 300, 104, 104}, dink::Action::OpenTab,
               static_cast<int16_t>(i), 0);
  }
  EXPECT_EQ(scene.record.targets.size(), tokens::kMaxInteractions);
  EXPECT_EQ(scene.record.droppedTargets, 1);
}

TEST(Basics, WrappedFixedCopyKeepsItsIdAndReportsACut) {
  const ui::StringId id = ui::StringId::InsertCard;
  const char* copy = ui::tr(id, ui::Lang::En);
  Scene scene;
  const uint8_t lines =
      ui::labelWrapped(*scene.canvas, fui::Rect{32, 100, 240, 40}, id, copy, ui::FontRole::Body, ui::Align::Centre, 4);
  EXPECT_GT(lines, 1);
  ASSERT_EQ(scene.record.labels.size(), 1u);
  EXPECT_EQ(scene.record.labels[0].stringId, static_cast<int16_t>(id));
  EXPECT_FALSE(scene.record.labels[0].ellipsised);
  EXPECT_TRUE(scene.record.truncatedLabels.empty());

  ui::labelWrapped(*scene.canvas, fui::Rect{32, 400, 240, 40}, id, copy, ui::FontRole::Body, ui::Align::Centre, 1);
  ASSERT_EQ(scene.record.labels.size(), 2u);
  EXPECT_TRUE(scene.record.labels[1].ellipsised);
  ASSERT_EQ(scene.record.truncatedLabels.size(), 1u);
  EXPECT_EQ(scene.record.truncatedLabels[0], static_cast<int16_t>(id));

  // Data text that is cut is no failure of fixed copy.
  ui::labelText(*scene.canvas, fui::Rect{32, 700, 240, 40}, copy, ui::FontRole::Body, ui::Align::Centre, 1);
  EXPECT_EQ(scene.record.truncatedLabels.size(), 1u);
}

TEST(Basics, TheCountSentinelNamesNoStringAndNoIcon) {
  EXPECT_STREQ(ui::tr(ui::StringId::Count, ui::Lang::En), "");
  EXPECT_STREQ(ui::tr(ui::StringId::Count, ui::Lang::Vi), "");
  Scene scene;
  ui::icon(*scene.canvas, fui::Rect{32, 100, 104, 104}, ui::IconId::Count);
  EXPECT_EQ(scene.ink(fui::Rect{32, 100, 104, 104}), 0u);
}
