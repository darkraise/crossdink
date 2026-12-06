#include "dink/screens/ReaderChrome.h"

#include <iterator>
#include <numeric>

#include "dink/ui/Actions.h"
#include "dink/ui/Basics.h"
#include "dink/ui/DinkTokens.h"
#include "dink/ui/Format.h"
#include "dink/ui/Layout.h"
#include "dink/ui/Strings.h"
#include "dink/ui/components/Button.h"
#include "dink/ui/components/HeaderBar.h"
#include "dink/ui/components/Sheet.h"
#include "dink/ui/components/SliderRow.h"

namespace dink {

namespace {

using ui::Align;
using ui::FontRole;
using ui::StringId;

// The bars stand over the page, on the layer of what covers a screen.
constexpr uint8_t kLayer = tokens::kOverlayLayer;
constexpr FontRole kSideRole = FontRole::Caption;
constexpr FontRole kButtonRole = FontRole::BodyStrong;
// The chapter label and the percentage each take this much beside the
// scrubber.
constexpr int16_t kSideWidth = tokens::kTouchTarget;
constexpr int16_t kSideStep = kSideWidth + tokens::kTargetGap;
// A rule, the scrubber's row and the buttons' row, each a touch target tall.
constexpr int16_t kBottomBarHeight =
    tokens::kSpace2 + tokens::kTouchTarget + tokens::kTargetGap + tokens::kTouchTarget + tokens::kSpace2;

struct BarButton {
  StringId label;
  Action action;
};

constexpr BarButton kButtons[] = {
    {StringId::Contents, Action::OpenContents},
    {StringId::Text, Action::OpenTextSheet},
    {StringId::Light, Action::OpenLight},
    {StringId::More, Action::OpenMore},
};
constexpr uint8_t kButtonCount = sizeof(kButtons) / sizeof(kButtons[0]);

void drawTopBar(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect screen, fui::Rect body,
                const ReaderChromeState& state) {
  const fui::Rect bar{screen.x, screen.y, screen.width, tokens::kHeaderHeight};
  ui::overlayBand(canvas, bar);

  ui::HeaderBarProps props;
  props.title = state.bookTitle;
  props.layer = kLayer;
  ui::HeaderAction& bookmark = props.actions[props.actionCount++];
  bookmark.icon = ui::IconId::Bookmark;
  bookmark.action = Action::ToggleBookmark;
  bookmark.on = state.page.bookmarked;
  ui::HeaderAction& find = props.actions[props.actionCount++];
  find.icon = ui::IconId::Search;
  find.action = Action::FindInBook;
  ui::headerBar(canvas, frame, fui::Rect{body.x, bar.y, body.width, bar.height}, props);
}

// "Ch. 9 · 71%", or the percentage alone in a book without chapters.
void formatScrubTarget(char* out, size_t size, ui::Lang lang, const ReaderChromeState& state) {
  if (state.scrubChapter == 0) {
    ui::formatProgress(out, size, state.scrubPermille);
    return;
  }
  char chapter[tokens::kTextBytes];
  ui::formatText(chapter, sizeof(chapter), StringId::ChapterShort, lang, state.scrubChapter);
  char place[tokens::kTextBytes];
  ui::formatProgress(place, sizeof(place), state.scrubPermille);
  ui::formatPair(out, size, chapter, place);
}

// The chapter's number, the scrubber and the percentage on one row. The two
// texts stand beside the track, under the line the scrubber keeps for what a
// drag aims at.
void drawScrubberRow(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect row, const ReaderChromeState& state) {
  const int16_t aimLine = ui::lineHeight(canvas, FontRole::Body);
  const int16_t sideY = static_cast<int16_t>(row.y + aimLine);
  const int16_t sideHeight = static_cast<int16_t>(row.height - aimLine);
  fui::Rect track{row.x, row.y, static_cast<int16_t>(row.width - kSideStep), row.height};

  if (state.chapter > 0) {
    char chapter[tokens::kTextBytes];
    ui::formatText(chapter, sizeof(chapter), StringId::ChapterShort, canvas.lang(), state.chapter);
    ui::labelFormatted(canvas, fui::Rect{row.x, sideY, kSideWidth, sideHeight}, StringId::ChapterShort, chapter,
                       kSideRole, Align::Start);
    track.x = static_cast<int16_t>(track.x + kSideStep);
    track.width = static_cast<int16_t>(track.width - kSideStep);
  }

  ui::SliderRowProps scrubber;
  scrubber.scrubber = true;
  scrubber.layer = kLayer;
  scrubber.permille = state.scrubbing ? state.scrubPermille : state.page.progressPermille;
  char aim[tokens::kTextBytes];
  if (state.scrubbing) {
    formatScrubTarget(aim, sizeof(aim), canvas.lang(), state);
    scrubber.valueText = aim;
  }
  ui::sliderRow(canvas, frame, track, scrubber);

  char place[tokens::kTextBytes];
  ui::formatProgress(place, sizeof(place), state.page.progressPermille);
  ui::labelText(canvas, fui::Rect{static_cast<int16_t>(row.right() - kSideWidth), sideY, kSideWidth, sideHeight}, place,
                kSideRole, Align::End, 1);
}

// Each button is as wide as its label and an equal share of the room left,
// so the longest label fits in either language.
void drawButtons(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect row) {
  const int16_t labels = std::accumulate(
      std::begin(kButtons), std::end(kButtons), int16_t{0}, [&canvas](int16_t sum, const BarButton& each) {
        return static_cast<int16_t>(sum + ui::textWidth(canvas, ui::tr(each.label, canvas.lang()), kButtonRole));
      });
  const int16_t share =
      static_cast<int16_t>((row.width - (kButtonCount - 1) * tokens::kTargetGap - labels) / kButtonCount);

  const int16_t y = static_cast<int16_t>(row.y + (row.height - tokens::kButtonHeight) / 2);
  int16_t x = row.x;
  for (uint8_t i = 0; i < kButtonCount; ++i) {
    const BarButton& each = kButtons[i];
    // The last one takes the pixels the shares left over.
    const int16_t width =
        i + 1 == kButtonCount
            ? static_cast<int16_t>(row.right() - x)
            : static_cast<int16_t>(ui::textWidth(canvas, ui::tr(each.label, canvas.lang()), kButtonRole) + share);
    ui::ButtonProps props;
    props.label = each.label;
    props.action = each.action;
    props.layer = kLayer;
    ui::button(canvas, frame, fui::Rect{x, y, width, tokens::kButtonHeight}, props);
    x = static_cast<int16_t>(x + width + tokens::kTargetGap);
  }
}

void drawBottomBar(ui::Canvas& canvas, ui::UiFrame& frame, fui::Rect screen, fui::Rect body,
                   const ReaderChromeState& state) {
  const fui::Rect bar{screen.x, static_cast<int16_t>(screen.bottom() - kBottomBarHeight), screen.width,
                      kBottomBarHeight};
  ui::overlayBand(canvas, bar);
  ui::rule(canvas, fui::Rect{body.x, bar.y, body.width, tokens::kHairline});

  const fui::Rect scrubberRow{body.x, static_cast<int16_t>(bar.y + tokens::kSpace2), body.width, tokens::kTouchTarget};
  drawScrubberRow(canvas, frame, scrubberRow, state);
  drawButtons(canvas, frame,
              fui::Rect{body.x, static_cast<int16_t>(scrubberRow.bottom() + tokens::kTargetGap), body.width,
                        tokens::kTouchTarget});
}

}  // namespace

void drawReaderChrome(ui::Canvas& canvas, ui::UiFrame& frame, const ReaderChromeState& state) {
  drawReadingPage(canvas, frame, state.page);

  // Targets are declared in reading order, which is the order focus moves in.
  const fui::Rect screen = canvas.screen();
  const fui::Rect body = ui::screenBody(canvas);
  drawTopBar(canvas, frame, screen, body, state);
  drawBottomBar(canvas, frame, screen, body, state);
}

}  // namespace dink
