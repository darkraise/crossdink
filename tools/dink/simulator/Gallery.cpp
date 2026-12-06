#include "Gallery.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "Frames.h"
#include "Png.h"
#include "dink/ui/Strings.h"

namespace dink::sim {

namespace {

namespace fs = std::filesystem;
using boards::BoardDef;
using boards::StateDef;
using ui::Lang;
using ui::Theme;

struct Variant {
  Theme theme;
  Lang lang;
  // The attribute of an image that holds this variant's file.
  const char* attribute;
};

// The first is what a page shows before a switch is touched.
constexpr Variant kVariants[] = {
    {Theme::Light, Lang::En, "data-light-en"},
    {Theme::Night, Lang::En, "data-night-en"},
    {Theme::Light, Lang::Vi, "data-light-vi"},
    {Theme::Night, Lang::Vi, "data-night-vi"},
};
constexpr size_t kVariantCount = sizeof(kVariants) / sizeof(kVariants[0]);

constexpr uint8_t kOrientations = 2;
constexpr int kPortraitWidth = Frames::kPanelHeight;
constexpr int kPortraitHeight = Frames::kPanelWidth;

constexpr char kStyle[] = R"css(
:root { color-scheme: light; }
body { margin: 0; background: #ebe7da; color: #1d1b17; font: 16px/1.5 system-ui, sans-serif; }
a { color: inherit; }
header { position: sticky; top: 0; z-index: 1; display: flex; flex-wrap: wrap; align-items: center;
  gap: 8px 24px; padding: 12px 24px; background: #ebe7da; border-bottom: 1px solid #1d1b17; }
h1 { margin: 0; font-size: 22px; }
h2 { margin: 0; font-size: 18px; font-family: ui-monospace, monospace; }
.controls { display: flex; flex-wrap: wrap; gap: 8px 20px; }
.controls label { display: flex; align-items: center; gap: 8px; min-height: 32px; cursor: pointer; }
.controls input { width: 20px; height: 20px; margin: 0; }
nav { padding: 12px 24px 0; }
nav a { display: inline-block; margin: 0 12px 4px 0; font-family: ui-monospace, monospace; font-size: 14px; }
/* Bottom-aligned, so the images of a row line up whatever notes stand above. */
main { display: flex; flex-wrap: wrap; align-items: flex-end; gap: 40px 32px; padding: 24px; }
section { scroll-margin-top: 72px; }
p { margin: 0; }
.ids { font-size: 14px; }
.note { max-width: 684px; font-size: 14px; font-weight: 600; }
.only-english { display: none; }
body.vi .only-english { display: block; }
.shots { display: flex; align-items: flex-start; gap: 16px; margin-top: 8px; }
figure { margin: 0; }
figcaption { font-size: 14px; }
img { display: block; outline: 1px solid #8f8a7b; image-rendering: pixelated; }
body.half img { height: auto; image-rendering: auto; }
ul { margin: 0; padding: 24px 24px 24px 48px; }
li { margin-bottom: 8px; }
table { margin: 24px; border-collapse: collapse; font-size: 14px; }
th, td { padding: 6px 10px; border: 1px solid #8f8a7b; text-align: left; vertical-align: top; }
)css";

constexpr char kScript[] = R"js(
(function () {
  var theme = document.getElementById('theme-switch');
  var lang = document.getElementById('lang-switch');
  var half = document.getElementById('half-size');
  function show() {
    var name = 'data-' + (theme.checked ? 'night' : 'light') + '-' + (lang.checked ? 'vi' : 'en');
    document.body.classList.toggle('half', half.checked);
    document.body.classList.toggle('vi', lang.checked);
    var shots = document.querySelectorAll('.shots img');
    for (var i = 0; i < shots.length; i++) {
      var file = shots[i].getAttribute(name);
      shots[i].parentNode.hidden = !file;
      if (file) shots[i].setAttribute('src', file);
    }
  }
  theme.onchange = lang.onchange = half.onchange = show;
  show();
})();
)js";

std::string escaped(const std::string& text) {
  std::string out;
  for (const char c : text) {
    switch (c) {
      case '&':
        out += "&amp;";
        break;
      case '<':
        out += "&lt;";
        break;
      case '>':
        out += "&gt;";
        break;
      case '"':
        out += "&quot;";
        break;
      default:
        out += c;
    }
  }
  return out;
}

bool readBytes(const fs::path& path, std::string* bytes) {
  std::ifstream file(path, std::ios::binary);
  if (!file) return false;
  std::stringstream text;
  text << file.rdbuf();
  *bytes = text.str();
  return true;
}

// Whether the approved image exists and shows other pixels than the fresh one.
bool differs(const fs::path& fresh, const fs::path& approved) {
  std::string approvedBytes;
  std::error_code error;
  // One that is there and cannot be read is shown, not passed over as equal.
  if (!readBytes(approved, &approvedBytes)) return fs::exists(approved, error);
  std::string freshBytes;
  // One writer made both, so equal bytes are equal pixels.
  if (readBytes(fresh, &freshBytes) && freshBytes == approvedBytes) return false;
  Image was;
  if (!readPng(approved.generic_string(), &was)) return true;
  Image now;
  if (!readPng(fresh.generic_string(), &now)) return true;
  return was.width != now.width || was.height != now.height || was.levels != now.levels;
}

// How a page in `from` names `file`.
std::string linkTo(const fs::path& file, const fs::path& from) {
  std::error_code error;
  const fs::path relative = fs::relative(file, from, error);
  // Another drive has no relative path.
  if (error || relative.empty()) return "file:///" + fs::absolute(file).generic_string();
  return relative.generic_string();
}

struct Shots {
  std::string fresh[kVariantCount];
  std::string approved[kVariantCount];
  bool changed = false;
};

Shots shotsOf(const GalleryPaths& paths, const BoardDef& board, const StateDef& state, bool landscape) {
  Shots shots;
  for (size_t v = 0; v < kVariantCount; ++v) {
    // A state with no Vietnamese image keeps showing its English one.
    const Lang lang = boards::hasVietnameseImage(state) ? kVariants[v].lang : Lang::En;
    const std::string file = imageStem(state, kVariants[v].theme, lang, landscape) + ".png";
    const fs::path fresh = fs::path(paths.images) / board.name / file;
    if (!fs::exists(fresh)) continue;
    shots.fresh[v] = linkTo(fresh, paths.out);
    if (paths.approved.empty()) continue;
    const fs::path approved = fs::path(paths.approved) / board.name / file;
    if (!differs(fresh, approved)) continue;
    shots.approved[v] = linkTo(approved, paths.out);
    shots.changed = true;
  }
  return shots;
}

// `caption` may be null: a state shown alone needs none.
void writeImage(std::ostream& page, bool landscape, const std::string files[], const char* kind, const std::string& alt,
                const char* caption) {
  size_t first = 0;
  while (first < kVariantCount && files[first].empty()) ++first;
  if (first == kVariantCount) return;
  const int width = landscape ? kPortraitHeight : kPortraitWidth;
  const int height = landscape ? kPortraitWidth : kPortraitHeight;

  // The caption stands above, so the images of a row end on one line.
  page << "<figure" << (first == 0 ? "" : " hidden") << ">";
  if (caption != nullptr) page << "<figcaption>" << caption << "</figcaption>";
  page << "<img class=\"" << kind << "\" src=\"" << escaped(files[first]) << "\" width=\"" << width << "\" height=\""
       << height << "\" alt=\"" << escaped(alt) << "\"";
  for (size_t v = 0; v < kVariantCount; ++v) {
    page << " " << kVariants[v].attribute << "=\"" << escaped(files[v]) << "\"";
  }
  page << "></figure>\n";
}

// `shots` holds the state upright and, where it has `count` two, on its side.
void writeState(std::ostream& page, const BoardDef& board, const StateDef& state, const Shots shots[], uint8_t count) {
  bool changed = false;
  for (uint8_t o = 0; o < count; ++o) changed = changed || shots[o].changed;
  page << "<section class=\"state\" id=\"" << escaped(state.name) << "\">\n"
       << "<h2>" << escaped(state.name) << "</h2>\n"
       << "<p class=\"ids\">Contract: " << escaped(state.contractIds) << "</p>\n";
  if ((state.flags & boards::kStandInText) != 0) {
    page << "<p class=\"note\">The text block holds stand-in text, not the reading engine's layout.</p>\n";
  }
  if (changed) page << "<p class=\"note\">Changed since its approval.</p>\n";
  if (shots[0].fresh[0].empty()) page << "<p class=\"note\">Not rendered.</p>\n";
  if (!boards::hasVietnameseImage(state)) {
    page << "<p class=\"note only-english\">No Vietnamese image: the English one is shown.</p>\n";
  }
  for (uint8_t o = 0; o < count; ++o) {
    const bool landscape = o > 0;
    const std::string name = std::string(board.title) + ", " + state.name + (landscape ? ", landscape" : "");
    page << "<div class=\"shots\">\n";
    writeImage(page, landscape, shots[o].fresh, "fresh", name, shots[o].changed ? "Now" : nullptr);
    writeImage(page, landscape, shots[o].approved, "approved", name + ", approved", "Approved");
    page << "</div>\n";
  }
  page << "</section>\n";
}

void writeHead(std::ostream& page, const std::string& title) {
  page << "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
       << "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
       << "<title>" << escaped(title) << "</title>\n<style>"
       << kStyle
       // Half size is half the device's pixels, whichever way the page is held.
       << "body.half img { width: " << kPortraitWidth / 2 << "px; }\n"
       << "body.half img[width=\"" << kPortraitHeight << "\"] { width: " << kPortraitHeight / 2 << "px; }\n"
       << "</style>\n</head>\n<body>\n";
}

bool save(const fs::path& path, const std::ostringstream& page, std::string* failedPath) {
  std::ofstream file(path, std::ios::binary);
  file << page.str();
  if (file) return true;
  *failedPath = path.generic_string();
  return false;
}

// What the approval record says in place of the board's approved images, or
// nothing: a line `<board>: <message>` of unavailable.txt beside them.
std::string unavailableNote(const GalleryPaths& paths, const BoardDef& board) {
  if (paths.approved.empty()) return "";
  std::ifstream file(fs::path(paths.approved) / "unavailable.txt");
  const std::string prefix = std::string(board.name) + ": ";
  for (std::string line; std::getline(file, line);) {
    if (line.compare(0, prefix.size(), prefix) == 0) return line.substr(prefix.size());
  }
  return "";
}

// Writes the board's page and returns how many of its states changed, or -1.
int writeBoard(const GalleryPaths& paths, const BoardDef& board, std::string* failedPath) {
  std::ostringstream page;
  writeHead(page, std::string(board.title) + " board");
  page << "<header>\n<a href=\"index.html\">All boards</a>\n<h1>" << escaped(board.title) << "</h1>\n"
       << "<div class=\"controls\">\n"
       << "<label><input type=\"checkbox\" id=\"theme-switch\"> Night</label>\n"
       << "<label><input type=\"checkbox\" id=\"lang-switch\"> Ti\xE1\xBA\xBFng Vi\xE1\xBB\x87t</label>\n"
       << "<label><input type=\"checkbox\" id=\"half-size\"> Half size</label>\n"
       << "</div>\n</header>\n<nav aria-label=\"States\">\n";
  for (uint16_t s = 0; s < board.stateCount; ++s) {
    const std::string name = escaped(board.states[s].name);
    page << "<a href=\"#" << name << "\">" << name << "</a>\n";
  }
  page << "</nav>\n<main>\n";
  const std::string unavailable = unavailableNote(paths, board);
  if (!unavailable.empty()) page << "<p class=\"note\">Last approval: " << escaped(unavailable) << ".</p>\n";
  int changed = 0;
  for (uint16_t s = 0; s < board.stateCount; ++s) {
    const StateDef& state = board.states[s];
    Shots shots[kOrientations];
    const uint8_t count = boards::orientationCount(state);
    bool stateChanged = false;
    for (uint8_t o = 0; o < count; ++o) {
      shots[o] = shotsOf(paths, board, state, o > 0);
      stateChanged = stateChanged || shots[o].changed;
    }
    if (stateChanged) ++changed;
    writeState(page, board, state, shots, count);
  }
  page << "</main>\n<script>" << kScript << "</script>\n</body>\n</html>\n";
  return save(fs::path(paths.out) / (std::string(board.name) + ".html"), page, failedPath) ? changed : -1;
}

constexpr size_t kUnicodeEscapeDigits = 4;
constexpr int kHexBase = 16;

std::string stateLink(const BoardDef& board, const StateDef& state, const std::string& text) {
  return "<a href=\"" + escaped(board.name) + ".html#" + escaped(state.name) + "\">" + escaped(text) + "</a>";
}

// The nine states of the product catalogue. Three have no bit of their own
// and are answered by a global note; offline has both.
struct MatrixColumn {
  const char* name;
  uint8_t bit;
  int8_t globalNote;
};

constexpr MatrixColumn kMatrixColumns[] = {
    {"loading", boards::kLoading, -1},
    {"empty", boards::kEmpty, -1},
    {"populated", boards::kPopulated, -1},
    {"worst case", boards::kWorstCase, -1},
    {"error", boards::kError, -1},
    {"offline", boards::kOffline, 0},
    {"low battery", 0, 2},
    {"no SD card", 0, 1},
    {"indexing", boards::kIndexing, -1},
};

// Why the board has no state for the cell, as its note gives it.
std::string noteText(const BoardDef& board, uint8_t bit) {
  for (uint8_t n = 0; n < board.noteCount; ++n) {
    const boards::MatrixNote& note = board.notes[n];
    if (note.state != bit) continue;
    const std::string kind = note.deferred ? std::string("deferred to ") + note.epic : "none";
    return escaped(kind + ": " + note.reason);
  }
  return "unanswered";
}

bool writeMatrix(const GalleryPaths& paths, std::string* failedPath) {
  std::ostringstream page;
  writeHead(page, "State matrix");
  page << "<header>\n<a href=\"index.html\">All boards</a>\n<h1>State matrix</h1>\n</header>\n"
       << "<table>\n<tr><th>Screen</th>";
  for (const MatrixColumn& column : kMatrixColumns) page << "<th>" << column.name << "</th>";
  page << "</tr>\n";
  uint16_t count = 0;
  const BoardDef* all = boards::catalogue(&count);
  for (uint16_t b = 0; b < count; ++b) {
    const BoardDef& board = all[b];
    if (!boards::isScreenBoard(board)) continue;
    page << "<tr id=\"" << escaped(board.name) << "\"><th><a href=\"" << escaped(board.name) << ".html\">"
         << escaped(board.title) << "</a></th>";
    for (const MatrixColumn& column : kMatrixColumns) {
      std::string cell;
      for (uint16_t s = 0; s < board.stateCount; ++s) {
        if ((board.states[s].matrix & column.bit) == 0) continue;
        if (!cell.empty()) cell += ", ";
        cell += stateLink(board, board.states[s], board.states[s].name);
      }
      if (cell.empty()) {
        cell = column.globalNote >= 0 ? escaped(boards::kGlobalNotes[column.globalNote].reason)
                                      : noteText(board, column.bit);
      }
      page << "<td>" << cell << "</td>";
    }
    page << "</tr>\n";
  }
  page << "</table>\n</body>\n</html>\n";
  return save(fs::path(paths.out) / "matrix.html", page, failedPath);
}

bool hexDigitsAt(const std::string& text, size_t at) {
  if (at + kUnicodeEscapeDigits > text.size()) return false;
  for (size_t i = 0; i < kUnicodeEscapeDigits; ++i) {
    if (std::isxdigit(static_cast<unsigned char>(text[at + i])) == 0) return false;
  }
  return true;
}

// The string a record gives in quotes from `at`, which is left after it.
std::string quotedText(const std::string& json, size_t* at) {
  std::string text;
  size_t i = *at + 1;
  for (; i < json.size() && json[i] != '"'; ++i) {
    if (json[i] != '\\' || i + 1 >= json.size()) {
      text += json[i];
      continue;
    }
    const char escape = json[++i];
    if (escape == 'n') {
      text += '\n';
    } else if (escape == 't') {
      text += '\t';
    } else if (escape == 'u' && hexDigitsAt(json, i + 1)) {
      // A record escapes control characters only.
      text += static_cast<char>(std::stoi(json.substr(i + 1, kUnicodeEscapeDigits), nullptr, kHexBase));
      i += kUnicodeEscapeDigits;
    } else if (escape == 'u') {
      // Not an escape the record writes: kept as it stands.
      text += "\\u";
    } else {
      text += escape;
    }
  }
  *at = i + 1;
  return text;
}

// Whether a label's own text is the table entry: word for word, or, for a
// pattern, with anything where its %1 and %2 stand.
bool drawnFrom(const std::string& drawn, const std::string& entry) {
  static const std::string kFirst = "%1";
  static const std::string kSecond = "%2";
  const size_t first = entry.find(kFirst);
  if (first == std::string::npos) return drawn == entry;
  const size_t second = entry.rfind(kSecond);
  const size_t last = second == std::string::npos || second < first ? entry.rfind(kFirst) : second;
  const std::string before = entry.substr(0, first);
  const std::string after = entry.substr(last + kFirst.size());
  if (before.empty() && after.empty()) return false;
  return drawn.size() >= before.size() + after.size() && drawn.compare(0, before.size(), before) == 0 &&
         drawn.compare(drawn.size() - after.size(), after.size(), after) == 0;
}

// Marks the strings the record's labels name, and those of the table a label
// gives as text of its own, as a notice does for copy that wraps.
void markCopy(const std::string& json, const std::vector<std::string>& english, std::vector<bool>* used) {
  static const std::string kId = "\"stringId\":";
  static const std::string kText = ",\"text\":";
  for (size_t at = json.find(kId); at != std::string::npos; at = json.find(kId, at)) {
    at += kId.size();
    const int id = std::atoi(json.c_str() + at);
    size_t text = json.find(kText, at);
    if (text == std::string::npos) return;
    text += kText.size();
    const std::string drawn = quotedText(json, &text);
    at = text;
    for (size_t s = 0; s < english.size(); ++s) {
      if (id == static_cast<int>(s) || (id < 0 && drawnFrom(drawn, english[s]))) (*used)[s] = true;
    }
  }
}

bool writeCopy(const GalleryPaths& paths, std::string* failedPath) {
  const size_t strings = static_cast<size_t>(ui::StringId::Count);
  std::vector<std::string> english;
  for (size_t s = 0; s < strings; ++s) english.push_back(ui::tr(static_cast<ui::StringId>(s), Lang::En));

  std::vector<std::string> uses(strings);
  uint16_t count = 0;
  const BoardDef* all = boards::catalogue(&count);
  for (uint16_t b = 0; b < count; ++b) {
    for (uint16_t s = 0; s < all[b].stateCount; ++s) {
      const StateDef& state = all[b].states[s];
      std::string json;
      // A state with no record on disk is listed under no string.
      readBytes(fs::path(paths.images) / all[b].name / (imageStem(state, Theme::Light, Lang::En, false) + ".json"),
                &json);
      std::vector<bool> used(strings, false);
      markCopy(json, english, &used);
      for (size_t id = 0; id < strings; ++id) {
        if (!used[id]) continue;
        if (!uses[id].empty()) uses[id] += ", ";
        uses[id] += stateLink(all[b], state, std::string(all[b].name) + "/" + state.name);
      }
    }
  }

  std::ostringstream page;
  writeHead(page, "Copy");
  page << "<header>\n<a href=\"index.html\">All boards</a>\n<h1>Copy</h1>\n</header>\n"
       << "<table>\n<tr><th>String</th><th>English</th><th>Vietnamese</th><th>States that use it</th></tr>\n";
  for (size_t id = 0; id < strings; ++id) {
    page << "<tr id=\"string-" << id << "\"><th>" << id << "</th><td>" << escaped(english[id])
         << "</td><td lang=\"vi\">" << escaped(ui::tr(static_cast<ui::StringId>(id), Lang::Vi)) << "</td><td>"
         << (uses[id].empty() ? "no boarded state" : uses[id]) << "</td></tr>\n";
  }
  page << "</table>\n</body>\n</html>\n";
  return save(fs::path(paths.out) / "copy.html", page, failedPath);
}

}  // namespace

std::string imageStem(const StateDef& state, Theme theme, Lang lang, bool landscape) {
  std::string stem = std::string(state.name) + (theme == Theme::Night ? ".night" : ".light");
  stem += lang == Lang::Vi ? ".vi" : ".en";
  if (landscape) stem += ".landscape";
  return stem;
}

bool writeGallery(const GalleryPaths& paths, std::string* failedPath) {
  std::error_code error;
  if (!fs::is_directory(paths.images, error)) {
    *failedPath = paths.images;
    return false;
  }
  fs::create_directories(paths.out, error);
  if (error) {
    *failedPath = paths.out;
    return false;
  }

  std::ostringstream index;
  writeHead(index, "Crossdink boards");
  index << "<header>\n<h1>Crossdink boards</h1>\n</header>\n<ul>\n";
  uint16_t count = 0;
  const BoardDef* all = boards::catalogue(&count);
  for (uint16_t b = 0; b < count; ++b) {
    const int changed = writeBoard(paths, all[b], failedPath);
    if (changed < 0) return false;
    index << "<li><a href=\"" << escaped(all[b].name) << ".html\">" << escaped(all[b].title) << "</a>, "
          << all[b].stateCount << (all[b].stateCount == 1 ? " state" : " states");
    if (changed > 0) index << ", " << changed << " changed since approval";
    index << "</li>\n";
  }
  index << "</ul>\n<nav>\n<a href=\"matrix.html\">State matrix</a>\n<a href=\"copy.html\">Copy</a>\n</nav>\n"
        << "</body>\n</html>\n";
  if (!writeMatrix(paths, failedPath) || !writeCopy(paths, failedPath)) return false;
  return save(fs::path(paths.out) / "index.html", index, failedPath);
}

}  // namespace dink::sim
