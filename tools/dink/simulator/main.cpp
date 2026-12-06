#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "BoardRunner.h"
#include "Gallery.h"
#include "Png.h"
#include "StandInText.h"
#include "Window.h"
#include "catalogue/Catalogue.h"
#include "dink/ui/Canvas.h"
#include "dink/ui/Record.h"

namespace {

using dink::boards::BoardDef;
using dink::boards::StateDef;
using dink::ui::Lang;
using dink::ui::Theme;

constexpr int kExitOk = 0;
constexpr int kExitDiffers = 1;
constexpr int kExitUsage = 2;

struct FontOption {
  const char* name;
  const char* value;
};

// The value is the macro's own expansion in this build, so a flag CMake
// names but the compiler did not get prints its own name and no value.
#define DINK_STRINGIFY_EXPANDED(value) #value
#define DINK_STRINGIFY(value) DINK_STRINGIFY_EXPANDED(value)
#define DINK_FONT_OPTION(name) {#name, DINK_STRINGIFY(name)},
constexpr FontOption kFontOptions[] = {
#include "FontOptionNames.inc"
    {nullptr, nullptr}};

constexpr char kUsage[] =
    "usage: dink-sim list\n"
    "       dink-sim render --out DIR [--board NAME] [--state NAME] [--theme light|night] [--lang en|vi]\n"
    "       dink-sim diff A.png B.png [--out D.png]\n"
    "       dink-sim gallery --images DIR --out DIR [--approved DIR]\n"
    "       dink-sim window BOARD [--state NAME] [--theme light|night] [--lang en|vi] [--landscape]\n"
    "       dink-sim font-options\n";

int usage() {
  std::fputs(kUsage, stderr);
  return kExitUsage;
}

std::string joined(const std::vector<std::string>& names) {
  std::string text;
  for (const std::string& name : names) {
    if (!text.empty()) text += ", ";
    text += name;
  }
  return text;
}

int unknown(const char* kind, const std::string& name, const std::vector<std::string>& valid) {
  std::fprintf(stderr, "dink-sim: unknown %s '%s'; valid: %s\n", kind, name.c_str(), joined(valid).c_str());
  return kExitUsage;
}

int list() {
  uint16_t count = 0;
  const BoardDef* boards = dink::boards::catalogue(&count);
  for (uint16_t b = 0; b < count; ++b) {
    for (uint16_t s = 0; s < boards[b].stateCount; ++s) {
      std::printf("%s/%s\n", boards[b].name, boards[b].states[s].name);
    }
  }
  return kExitOk;
}

int fontOptions() {
  for (const FontOption& option : kFontOptions) {
    if (option.name != nullptr) std::printf("%s=%s\n", option.name, option.value);
  }
  return kExitOk;
}

struct RenderArgs {
  std::string out;
  std::string board;
  std::string state;
  std::string theme;
  std::string lang;
};

struct Flag {
  const char* name;
  std::string* into;
};

// Every argument after the command is a flag of `flags` followed by its value.
bool parseFlags(int argc, char** argv, const std::vector<Flag>& flags) {
  for (int i = 2; i < argc; i += 2) {
    if (i + 1 >= argc) return false;
    bool known = false;
    for (const Flag& flag : flags) {
      if (std::strcmp(argv[i], flag.name) != 0) continue;
      *flag.into = argv[i + 1];
      known = true;
    }
    if (!known) return false;
  }
  return true;
}

bool parseRenderArgs(int argc, char** argv, RenderArgs* args) {
  const bool parsed = parseFlags(argc, argv,
                                 {{"--out", &args->out},
                                  {"--board", &args->board},
                                  {"--state", &args->state},
                                  {"--theme", &args->theme},
                                  {"--lang", &args->lang}});
  return parsed && !args->out.empty();
}

struct Job {
  const BoardDef* board;
  const StateDef* state;
};

bool writeText(const std::string& path, const std::string& text) {
  std::ofstream file(path, std::ios::binary);
  file << text << '\n';
  return static_cast<bool>(file);
}

// `what` is the output folder, the board and the image's name.
int cannotRender(const std::string& what) {
  std::fprintf(stderr, "dink-sim: cannot render %s\n", what.c_str());
  return kExitDiffers;
}

int cannotWrite(const std::string& path) {
  std::fprintf(stderr, "dink-sim: cannot write %s\n", path.c_str());
  return kExitDiffers;
}

// Names the font or fixture a render cannot do without.
bool assetsReadable() {
  std::string missing;
  if (!dink::sim::loadRenderFonts(&missing)) {
    std::fprintf(stderr, "dink-sim: cannot read font %s\n", missing.c_str());
    return false;
  }
  if (!dink::boards::fixturesReady(&missing)) {
    std::fprintf(stderr, "dink-sim: cannot read fixture %s\n", missing.c_str());
    return false;
  }
  for (const Lang lang : {Lang::En, Lang::Vi}) {
    if (!dink::sim::standInProse(lang).empty()) continue;
    std::fprintf(stderr, "dink-sim: cannot read fixture %s\n", dink::sim::standInProsePath(lang).c_str());
    return false;
  }
  return true;
}

int render(int argc, char** argv) {
  RenderArgs args;
  if (!parseRenderArgs(argc, argv, &args)) return usage();

  uint16_t count = 0;
  const BoardDef* boards = dink::boards::catalogue(&count);
  std::vector<std::string> boardNames;
  std::vector<std::string> stateNames;
  std::vector<Job> jobs;
  bool boardFound = false;
  for (uint16_t b = 0; b < count; ++b) {
    boardNames.push_back(boards[b].name);
    if (!args.board.empty() && args.board != boards[b].name) continue;
    boardFound = true;
    for (uint16_t s = 0; s < boards[b].stateCount; ++s) {
      const StateDef& state = boards[b].states[s];
      if (std::find(stateNames.begin(), stateNames.end(), state.name) == stateNames.end()) {
        stateNames.push_back(state.name);
      }
      if (args.state.empty() || args.state == state.name) jobs.push_back(Job{&boards[b], &state});
    }
  }
  if (!args.board.empty() && !boardFound) return unknown("board", args.board, boardNames);
  if (!args.state.empty() && jobs.empty()) return unknown("state", args.state, stateNames);

  std::vector<Theme> themes = {Theme::Light, Theme::Night};
  if (args.theme == "light") themes = {Theme::Light};
  if (args.theme == "night") themes = {Theme::Night};
  if (!args.theme.empty() && themes.size() != 1) return unknown("theme", args.theme, {"light", "night"});
  std::vector<Lang> langs = {Lang::En, Lang::Vi};
  if (args.lang == "en") langs = {Lang::En};
  if (args.lang == "vi") langs = {Lang::Vi};
  if (!args.lang.empty() && langs.size() != 1) return unknown("language", args.lang, {"en", "vi"});

  if (!assetsReadable()) return kExitUsage;

  for (const Job& job : jobs) {
    const std::string folder = args.out + "/" + job.board->name;
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error) return cannotWrite(folder);
    for (uint8_t o = 0; o < dink::boards::orientationCount(*job.state); ++o) {
      const bool landscape = o > 0;
      for (const Theme theme : themes) {
        for (const Lang lang : langs) {
          const dink::sim::RenderResult result = dink::sim::render(*job.board, *job.state, theme, lang, landscape);
          const std::string stem = folder + "/" + dink::sim::imageStem(*job.state, theme, lang, landscape);
          if (result.image.levels.empty()) return cannotRender(stem);
          // Every state is laid out in Vietnamese, so its record is always
          // written; the image only where the state has one.
          const bool hasImage = lang == Lang::En || dink::boards::hasVietnameseImage(*job.state);
          if (hasImage && !dink::sim::writePng(stem + ".png", result.image)) return cannotWrite(stem + ".png");
          if (!writeText(stem + ".json", dink::ui::toJson(result.record))) return cannotWrite(stem + ".json");
          for (const dink::sim::RaisedAction& raised : result.actions) {
            std::printf("action: %s %d\n", dink::sim::actionName(raised.action), raised.value);
          }
        }
      }
    }
  }
  return kExitOk;
}

int window(int argc, char** argv) {
  if (argc <= 2) return usage();
  const std::string boardName = argv[2];
  std::string stateName;
  std::string themeName;
  std::string langName;
  dink::sim::WindowOptions options;
  for (int i = 3; i < argc; ++i) {
    const std::string argument = argv[i];
    if (argument == "--landscape") {
      options.landscape = true;
      continue;
    }
    std::string* into = nullptr;
    if (argument == "--state") into = &stateName;
    if (argument == "--theme") into = &themeName;
    if (argument == "--lang") into = &langName;
    if (into == nullptr || i + 1 >= argc) return usage();
    *into = argv[++i];
  }

  uint16_t count = 0;
  const BoardDef* boards = dink::boards::catalogue(&count);
  std::vector<std::string> boardNames;
  for (uint16_t b = 0; b < count; ++b) {
    boardNames.push_back(boards[b].name);
    if (boardName == boards[b].name) options.board = &boards[b];
  }
  if (options.board == nullptr) return unknown("board", boardName, boardNames);

  std::vector<std::string> stateNames;
  bool stateFound = stateName.empty();
  for (uint16_t s = 0; s < options.board->stateCount; ++s) {
    stateNames.push_back(options.board->states[s].name);
    if (stateName != options.board->states[s].name) continue;
    options.state = s;
    stateFound = true;
  }
  if (!stateFound) return unknown("state", stateName, stateNames);

  if (themeName == "night") options.theme = Theme::Night;
  if (!themeName.empty() && themeName != "light" && themeName != "night") {
    return unknown("theme", themeName, {"light", "night"});
  }
  if (langName == "vi") options.lang = Lang::Vi;
  if (!langName.empty() && langName != "en" && langName != "vi") return unknown("language", langName, {"en", "vi"});

#if defined(DINK_HAVE_SDL2)
  if (!assetsReadable()) return kExitUsage;
  return dink::sim::runWindow(options);
#else
  std::fputs("dink-sim: built without SDL2; run tools/dink/setup\n", stderr);
  return kExitUsage;
#endif
}

int gallery(int argc, char** argv) {
  dink::sim::GalleryPaths paths;
  if (!parseFlags(argc, argv, {{"--images", &paths.images}, {"--out", &paths.out}, {"--approved", &paths.approved}}) ||
      paths.images.empty() || paths.out.empty()) {
    return usage();
  }
  if (!std::filesystem::is_directory(paths.images)) {
    std::fprintf(stderr, "dink-sim: cannot read images %s\n", paths.images.c_str());
    return kExitUsage;
  }
  std::string failed;
  return dink::sim::writeGallery(paths, &failed) ? kExitOk : cannotWrite(failed);
}

constexpr uint8_t kDarkest = 15;
// A pixel both images agree on is kept, faint, so the difference has a place.
constexpr uint8_t kFaintShift = 2;

uint8_t levelAt(const dink::sim::Image& image, uint16_t x, uint16_t y, bool* inside) {
  *inside = x < image.width && y < image.height;
  return *inside ? image.levels[static_cast<size_t>(y) * image.width + x] : uint8_t{0};
}

int diff(int argc, char** argv) {
  std::vector<std::string> paths;
  std::string out;
  for (int i = 2; i < argc; ++i) {
    if (std::strcmp(argv[i], "--out") == 0) {
      if (i + 1 >= argc) return usage();
      out = argv[++i];
    } else {
      paths.push_back(argv[i]);
    }
  }
  if (paths.size() != 2) return usage();

  dink::sim::Image images[2];
  for (size_t i = 0; i < paths.size(); ++i) {
    if (dink::sim::readPng(paths[i], &images[i])) continue;
    std::fprintf(stderr, "dink-sim: cannot read image %s\n", paths[i].c_str());
    return kExitUsage;
  }

  // Over the larger of the two extents: a pixel only one image has differs.
  dink::sim::Image marked;
  marked.width = std::max(images[0].width, images[1].width);
  marked.height = std::max(images[0].height, images[1].height);
  marked.levels.assign(static_cast<size_t>(marked.width) * marked.height, 0);
  uint32_t differing = 0;
  uint16_t left = marked.width;
  uint16_t top = marked.height;
  uint16_t right = 0;
  uint16_t bottom = 0;
  for (uint16_t y = 0; y < marked.height; ++y) {
    for (uint16_t x = 0; x < marked.width; ++x) {
      bool inFirst = false;
      bool inSecond = false;
      const uint8_t first = levelAt(images[0], x, y, &inFirst);
      const uint8_t second = levelAt(images[1], x, y, &inSecond);
      uint8_t& mark = marked.levels[static_cast<size_t>(y) * marked.width + x];
      if (inFirst == inSecond && first == second) {
        mark = static_cast<uint8_t>(first >> kFaintShift);
        continue;
      }
      mark = kDarkest;
      ++differing;
      left = std::min(left, x);
      top = std::min(top, y);
      right = std::max(right, x);
      bottom = std::max(bottom, y);
    }
  }
  if (differing == 0) return kExitOk;

  std::printf("diff: %u pixels, box %u,%u %ux%u\n", static_cast<unsigned>(differing), static_cast<unsigned>(left),
              static_cast<unsigned>(top), static_cast<unsigned>(right - left + 1),
              static_cast<unsigned>(bottom - top + 1));
  if (!out.empty() && !dink::sim::writePng(out, marked)) {
    std::fprintf(stderr, "dink-sim: cannot write %s\n", out.c_str());
  }
  return kExitDiffers;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) return usage();
  const std::string command = argv[1];
  if (command == "list") return list();
  if (command == "render") return render(argc, argv);
  if (command == "diff") return diff(argc, argv);
  if (command == "gallery") return gallery(argc, argv);
  if (command == "window") return window(argc, argv);
  if (command == "font-options") return fontOptions();
  return usage();
}
