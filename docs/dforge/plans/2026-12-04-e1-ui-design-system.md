# E1 UI Design System, Simulator and State Boards Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: dforge:executing-plans. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the host simulator, the token file, the seventeen components and four basics, and an owner-approved state board for each of the fourteen contract screens, with the approved images committed as the binding record.

**Architecture:** Crossdink's views live under `src/dink/` and include only the C++ standard library, the SDK's UI toolkit and its font engine, so one source tree serves the firmware build, the host tests and the simulator. A CMake project at `tools/dink/simulator/` renders the board catalogue held under `test/dink/` into 4-bit PNG files and an HTML gallery, and a Python helper keeps the approval record under `docs/dink/boards/`. The `test/dink` CMake project reuses the simulator's sources and runs inside the existing `host-tests` step of `tools/dink/check`.

**Tech Stack:** C++ (valid C++17, compiled as C++20 on the host), FreeInkUI and FreeInkFont from `freeink-sdk` (FreeType backend), CMake 3.16+ with Ninja, GoogleTest 1.17.0, miniz (vendored), SDL2 2.x for the window, Python 3.13 (`unittest`), bash (Git Bash on Windows, `ubuntu-latest` in CI).

**Spec:** docs/dforge/specs/2026-12-04-e1-ui-design-system-design.md

**Execution:** inline — `claude --model opus --effort high` — the hardest tasks total 7

**Parallelism:** sequential — inline execution

**Task check:** `source tools/dink/env.sh && cmake -S test/dink -B build/dink/test-dink -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build/dink/test-dink && (cd build/dink/test-dink && ctest --output-on-failure -j 8)` — rule 3: the `test/dink` project is the change-relevant subset; the full check last passed in 1099 s

**Integration check:** `bash tools/dink/check`

**CI:** `.github/workflows/dink-ci.yml` — platforms: uutils (ubuntu-latest) — local: `bash tools/dink/check`; `bash tools/dink/build` — uncovered: uutils (ubuntu-latest)

**Early CI:** after task 1 — consented 2026-12-04

**Worktree setup:** none

**Plan review:** 2026-12-04 — dforge:judge-opus — executability 10 / coherence 11 / coverage 15 / assumptions 14 (round 1)

## Global Constraints

- Nothing in this plan flashes, erases or writes to the device, and nothing under `src/dink/` is called from the firmware's `main`.
- Every new file sits under an additive root: `src/dink/`, `lib/Dink*/`, `test/dink/`, `tools/dink/`, `docs/dforge/`, `docs/dink/`, `.github/workflows/dink-*.yml`, `.dforge/`. No upstream file is edited, no hook is added, `python tools/dink/hooks-audit` must keep passing, and the `freeink-sdk` commit does not move.
- Code under `src/dink/ui/` and `src/dink/screens/` includes only the C++ standard library, FreeInkUI and FreeInkFont headers. It includes no Arduino, ESP-IDF, hardware-layer or upstream `src/` header, defines no global object with dynamic initialisation, declares no `float` or `double`, never defines `FREEINK_UI_GRAY16`, and is valid C++17.
- No file under `tools/dink/simulator/` or `test/dink/` that takes part in rendering declares a `float` or `double`. Glyphs come from the FreeType backend (`FtFont`), never from `stb_truetype`, and FreeType's monochrome rasteriser is not used.
- Every host target compiles with `-DFREEINK_UI_GRAY16=1`, with SDK headers as SYSTEM includes and without `-Werror` on SDK sources. Crossdink's own sources compile with `-Wall -Wextra -pedantic` and no warning.
- Token values fixed by the product spec: touch target 104 px, target gap 16 px, text sizes 26, 34, 44 and 56 px, screen margin 32 px, reader text 28 to 72 px in steps of 2 with 44 as default, reader margins 24 to 96 px, edge dead band 24 px. Chrome is pure black and white: outside recorded image and reading-text rectangles every pixel is level 0 or level 15.
- No file under `src/dink/screens/` or `src/dink/ui/components/` holds an integer literal above 2 or names a toolkit `Color`; sizes, counts and colours come from `DinkTokens.h`. No file under `src/dink/screens/` calls a drawing primitive of the canvas or the toolkit.
- No animation and no scrolling: a list with more items than fit shows a pager; a view takes no time input and reads no clock, file or global.
- Panel: 1216x684 native, 684x1216 logical portrait, 1216x684 logical landscape (the Reading page only).
- Firmware budget: `firmware.bin` grows by at most 4,096 bytes against the baseline recorded in Task 1.
- `src/dink/` must pass the `format` and `static` steps of `tools/dink/check` with no entry in `tools/dink/baseline.txt`. Every new C and C++ file, under any root, is formatted with the repository's clang-format 21 configuration, which the `format` step checks.
- An owner gate (C9) is never passed without the owner's own words written in the conversation. `--approve` is never run with invented or paraphrased words.
- Run every script from Git Bash, not PowerShell. Every long-running command gets an explicit bound: 60 minutes for a firmware build, 30 minutes for a host build or CTest run, 120 minutes for a whole `check` run, 45 minutes for `gh run watch`, 10 minutes for a fetch, push or download. On a timeout, kill the process tree and report. A simulator window started by a task is closed before the task ends.
- New bash entry points start with `#!/usr/bin/env bash`, are staged with `git update-index --chmod=+x`, and source `tools/dink/env.sh`. Python helpers start with `#!/usr/bin/env python3`.
- Commits follow `<type>(<scope>): <subject>`, subject at most 50 characters, no attribution lines.
- uutils (ubuntu-latest): a lock built on `mkdir` failing when the directory exists does not exclude a second process; create the lock file with `set -C` (noclobber), or use `flock`.
- uutils (ubuntu-latest): `timeout` signals only the command it started, so the command's children keep running; run the command in its own process group (`setsid`) and signal the group.
- Windows Git Bash: a native program given a path built from `$PWD` or `$(pwd)` gets a POSIX form it cannot open; convert with `cygpath -m` first. Native program output ends lines with `\r`; pipe through `tr -d '\r'` before comparing or parsing.

## Contracts

**C0. Names.** Crossdink's namespaces are `dink`, `dink::tokens`, `dink::ui`, `dink::boards` and `dink::sim`. The toolkit's namespace is `freeink::ui` and the font engine's is `freeink::font`. `src/dink/ui/Toolkit.h` (Task 1) includes the toolkit and font engine headers and declares, inside `namespace dink`, the aliases `namespace fui = freeink::ui;` and `namespace ffont = freeink::font;`. Crossdink code and this plan write toolkit types as `fui::X` and `ffont::X`, never as a bare `ui::X`, which inside `namespace dink` names `dink::ui`. `Rect`, `Color`, `Orientation`, `InputSnapshot`, `ActionEvent` and `State` without a prefix in this plan are the toolkit's (`fui::`). The toolkit's pressed state is `fui::StateActive` and its focus state is `fui::StateFocused`, read through the frame's `stateFor(action, value)`.

**C1. Host build layout.** `tools/dink/simulator/CMakeLists.txt` is a CMake project (`cmake_minimum_required(VERSION 3.16)`) defining the static library `dink_sim_core` and, from Task 5, the executable `dink-sim`. `dink_sim_core` holds every `.cpp` under `src/dink/`, the simulator sources, `test/dink/catalogue/*.cpp`, `test/dink/dataset/*.cpp`, `freeink-sdk/libs/ui/FreeInkUI/src/FreeInkUI.cpp`, `freeink-sdk/libs/font/FreeInkFont/src/FtFont.cpp`, `FontAlloc.c`, the seventeen wrappers `freeink-sdk/libs/font/FreeInkFont/src/freetype/ft_*.c`, and `lib/miniz/third_party/miniz.c` compiled directly (never through `lib/miniz/src/MinizConfig.h`). `test/dink/CMakeLists.txt` is a second project that does `add_subdirectory(<repo>/tools/dink/simulator dink-sim)`, fetches GoogleTest `v1.17.0` as `test/CMakeLists.txt` does, links each test executable to `dink_sim_core` and `GTest::gtest_main`, and registers it with `gtest_discover_tests`. Build directories: `build/dink/sim` for the two scripts, `build/dink/test-dink` for the `host-tests` step and the Task check. The compile definition `DINK_REPO_ROOT` holds the repository root with forward slashes.

**C2. Font options.** `python tools/dink/simulator/font_options.py --ini platformio.ini --env metalio_eink4_plus` prints one `NAME=VALUE` line per `-DFREEINK_FONT_*` flag of that environment, `extends` resolved, sorted by name; today `FREEINK_FONT_ENABLE_AUTOHINT=1` and `FREEINK_FONT_ENABLE_CFF=1`. With `--compare FILE`, where `FILE` is the output of `pio project config --json-output`, it exits 1 and prints `font-options: mismatch: <name>` for each name whose value differs. The simulator's CMake file runs it at configure time and applies the result to `dink_sim_core` as PUBLIC compile definitions. `dink-sim font-options` prints the same lines from the macros compiled in.

**C3. Frames and PNG** (`tools/dink/simulator/Frames.h`, `Png.h`, namespace `dink::sim`).
- `class Frames`: owns a 1-bit frame (1216x684, 152 bytes per row, MSB first, set bit white) and a 4-bpp frame (608 bytes per row, high nibble left, 0 white, 15 darkest), both cleared to white; `fui::DisplayTarget& target()`, `void setOrientation(fui::Orientation)`, `uint8_t level(int16_t x, int16_t y) const` in logical coordinates, `Image toImage() const` in the logical orientation.
- `struct Image { uint16_t width, height; std::vector<uint8_t> levels; }`: one level (0 to 15) per pixel, row-major.
- `bool writePng(const std::string& path, const Image&)` writes colour type 0, bit depth 4, sample = 15 minus level. `bool readPng(const std::string& path, Image* out)` reads what `writePng` wrote.
- `uint64_t fnv1a64(const Image&)`: FNV-1a over width, height (little-endian 16-bit each), then the levels.

**C4. Glyph sources and fonts** (`src/dink/ui/Fonts.h`, namespace `dink::ui`).
- `class ThresholdGlyphSource : public fui::RuntimeGlyphSource` built on a `ffont::RasterFont&` and a `uint8_t threshold`; `glyph()` returns coverage cut to 0 or 255 for a glyph of any size. `class CoverageGlyphSource` keeps coverage.
- `enum class FontRole : uint8_t { Caption, Body, Title, Heading, CaptionStrong, BodyStrong, TitleStrong, HeadingStrong, Reading }`. The eight chrome roles own toolkit slots 0 to 7; `Reading` is assigned a slot per render.
- `struct FontBytes { const uint8_t* data; uint32_t size; }` and `struct FontSet { FontBytes sans, sansStrong, serif; }`: the views never read a file; the simulator loads the bytes and passes them in.
- Bundled files, under `src/dink/assets/fonts/`: `BeVietnamPro-Regular.ttf`, one stronger weight chosen in the look round (until then `BeVietnamPro-SemiBold.ttf`), `Literata-Regular.ttf`, `OFL-BeVietnamPro.txt`, `OFL-Literata.txt`; beside the folder, `src/dink/assets/FONT-SOURCES.md`.

**C5. Canvas and record** (`src/dink/ui/Canvas.h`, `Record.h`).
- `struct CanvasInit { fui::DisplayTarget* display; fui::Orientation orientation; Theme theme; Lang lang; Record* record; const FontBindings* fonts; uint8_t* gray4; }`: `gray4` is the 4-bpp frame in the panel's native layout (C3) and is null where `FREEINK_UI_GRAY16` is off; `record` may be null, and then nothing is recorded.
- `class Canvas`: `explicit Canvas(const CanvasInit&)`. In Night it owns a `fui::InvertedDrawTarget` over the display target. `fui::DrawTarget& target()` returns that wrapper in Night and the display target in Light. `void image(Rect, const GrayImage&)` draws at 1:1, clipped to the rectangle, never inverted, and records the rectangle. `void readingText(Rect block, const ReadingLine* lines, uint16_t lineCount, const ReadingStyle&)` draws each word at its position in the serif face and records `block`. `Theme theme() const`, `Lang lang() const`, `Record* record()`, `const FontBindings& fonts() const`.
- `struct ReadingWord { const char* utf8; uint16_t bytes; int16_t x; }`, `struct ReadingLine { int16_t baselineY; const ReadingWord* words; uint8_t wordCount; }` (absolute logical pixels), `struct ReadingStyle { uint16_t sizePx; }`.
- `struct FontBindings`: filled by `bindFonts` (Task 3); holds the toolkit font id of each chrome role, the `FontBytes` of the serif face and the slot `readingText` rebinds. Views never read its fields; they pass a `FontRole`.
- `struct GrayImage { uint16_t width, height; const uint8_t* levels; }`: 4 bits per pixel, high nibble first.
- `struct Record`: `targets` (each `{ Rect hit; uint16_t action; int16_t value; uint8_t layer; bool key; }`), `imageRects`, `textRects`, `truncatedLabels` (string ids), `labels` (each `{ Rect rect; int16_t stringId; std::string text; uint8_t lines; bool ellipsised; uint8_t missingGlyphs; }`, one per `label()` and `labelText()` call, `stringId` -1 for data text, `text` the whole string the caller gave), `bool pager`, `bool scrollIndicator`. `std::string toJson(const Record&)` lists the same fields under those names.
- How a test contract reads the record: "draws the text T" means a `labels` entry whose `text` is T; "occupies N lines" means that entry's `lines` is N; "ends in an ellipsis" means its `ellipsised` is set; "draws the missing-glyph box" means its `missingGlyphs` is at least 1. A test never proves a drawn text by reading the fixture it passed in.
- `enum class Theme : uint8_t { Light, Night }`, `enum class Lang : uint8_t { En, Vi }`.

**C6. Views.** `using UiFrame = fui::Frame<dink::tokens::kMaxInteractions>` in `src/dink/ui/Toolkit.h`. A view is `void draw<Screen>(dink::ui::Canvas&, dink::ui::UiFrame&, const <Screen>State&)` declared in `src/dink/screens/<Screen>.h`. A component is `void <name>(dink::ui::Canvas&, dink::ui::UiFrame&, fui::Rect, const <Name>Props&)` in `src/dink/ui/components/<Name>.h`. Actions are the enumerators of `dink::Action : uint16_t` in `src/dink/ui/Actions.h`; a view raises one through the frame's `hit()` (by way of `target()`, Task 4) and never handles it; a test reads the raised action from the `fui::ActionEvent` the frame's `finish()` returns. `const char* tr(StringId, Lang)` in `src/dink/ui/Strings.h` returns the table entry.

**C7. Catalogue** (`test/dink/catalogue/Catalogue.h`, namespace `dink::boards`).
- `struct InputStep { enum Kind : uint8_t { Key, TouchDown, TouchUp } kind; int16_t x, y; uint8_t key; }`.
- Matrix bits: `kLoading, kEmpty, kPopulated, kWorstCase, kError, kOffline, kIndexing`.
- State flags: `kPagedList` (the state shows a list with more items than fit), `kNegativeFixture` (a probe state a rule must reject; skipped by the rules' own sweep), `kStandInText` (the gallery labels the text block as stand-in text).
- `struct StateDef { const char* name; const char* contractIds; uint8_t matrix; uint8_t flags; bool landscape; const InputStep* script; uint8_t scriptLength; void (*draw)(dink::ui::Canvas&, dink::ui::UiFrame&, const Fixtures&); }`.
- `struct MatrixNote { uint8_t state; bool deferred; const char* epic; const char* reason; }`.
- `struct BoardDef { const char* name; const char* title; const StateDef* states; uint16_t stateCount; const MatrixNote* notes; uint8_t noteCount; }`.
- `Fixtures` is declared in `test/dink/dataset/Dataset.h` (C11), which Task 5 creates with an empty set and Task 6 fills.
- `const BoardDef* catalogue(uint16_t* count)`. Board names: `components`, `home`, `library`, `reading-page`, `reader-chrome`, `quick-panel`, `book-sheet`, `text-sheet`, `settings`, `first-run-setup`, `sleep-screen`, `no-sd-card`, `low-battery`, `crash-report`, `firmware-update`.
- A state has a Vietnamese image when its matrix holds `kPopulated` or `kWorstCase`. Every state is laid out in both languages.

**C8. `dink-sim` and the two scripts.**
- `dink-sim list` prints one `<board>/<state>` line per state.
- `dink-sim render --out DIR [--board NAME] [--state NAME] [--theme light|night] [--lang en|vi]` writes, for each state the filters keep, `DIR/<board>/<state>.<light|night>.<en|vi>[.landscape].png` (C3) and a record beside each image with the suffix `.json` (C5). Vietnamese images follow C7; the records of the Vietnamese layout are written for every state.
- `dink-sim diff A.png B.png [--out D.png]` exits 0 when the decoded pixels are equal; otherwise it exits 1 and prints `diff: <n> pixels, box <x>,<y> <w>x<h>`, writing a difference image when `--out` is given.
- `dink-sim gallery --images DIR --out DIR [--approved DIR]` writes `index.html` and one page per board.
- `dink-sim window <board> [--state NAME] [--theme light|night] [--lang en|vi] [--landscape]` opens the window (Task 22).
- Errors, all exit 2 with nothing written: `dink-sim: unknown <board|state|theme|language> '<name>'; valid: <comma-separated names>`; `dink-sim: cannot read font <path>`; `dink-sim: cannot read fixture <path>`; `dink-sim: built without SDL2; run tools/dink/setup`.
- `bash tools/dink/boards [--no-build]` builds into `build/dink/sim` (when the environment variable `DINK_SIM` names a `dink-sim` binary it uses that one and builds nothing), renders every state into `build/dink/boards/` and writes `build/dink/boards/index.html`. `--check`, `--approve <board>... --words "<words>"`, `--update <board>...`, `--approved` and `--export-approved DIR` are implemented by `tools/dink/boards.py` (C10).
- `bash tools/dink/sim <board> [options]` builds and runs `dink-sim window`; `bash tools/dink/sim --list` runs `dink-sim list`.

**C9. Owner gate.** A step marked **Owner gate** runs this procedure.
1. Run `bash tools/dink/boards` and confirm exit 0.
2. If the gate's result is already recorded (for a board gate, `docs/dink/boards/approvals.md` holds an `approved` row for every board named and `bash tools/dink/boards --check` exits 0; for the look gate, the UI profile's Decisions hold the pick), go on to the next step.
3. Otherwise run `bash <plugin-root>/scripts/auto-run stop --reason "owner gate: <gate name> awaits the owner"` when `bash <plugin-root>/scripts/auto-run status` exits 0, then end the turn with a message that gives the absolute path of `build/dink/boards/index.html`, names the gallery pages to look at, and asks for approval or changes.
4. Changes asked for: make them inside this task, test first, render again, and ask again. Approval: run the command the step names with the owner's words verbatim, run `bash <plugin-root>/scripts/auto-run resume` when a run was stopped in item 3, and continue.

**C10. Approval record** (`tools/dink/boards.py`, called by `tools/dink/boards`).
- Committed images: `docs/dink/boards/<board>/<image name>.png`. Manifest: `docs/dink/boards/<board>/manifest.sha256`, one `<sha256 hex>  <file name>` line per image, sorted by file name, LF endings.
- `docs/dink/boards/approvals.md`: a table `| Board | State | Date | Words | Manifest | Commit |`. State is `approved` or `pending`; Manifest is the SHA-256 of the manifest file's bytes; Commit is `-` on an approved row and, on a pending row, the commit that still holds the approved images.
- `--approve <board>... --words "<words>"`: refuses with exit 1 and `boards: <board>: <n> truncation or ergonomics failures` when the board's records, read from the `.json` files of every state in both languages, hold `<n>` failures, copying nothing: one per `truncatedLabels` entry, one per target with `key` false whose hit area is under 104x104 or closer than 16 px to another target of the same layer, and one per target with `key` true under 64 px wide or 104 px tall (the limits `BoardRules` tests, checked again here in Python); otherwise it copies the images, writes the manifest and the row, and exits 0.
- `--update <board>...`: replaces images and manifest, sets the row to `pending`, keeps Date and Words, and writes Commit as `git rev-parse HEAD` when the row was `approved` (a pending row keeps its Commit).
- `--check`: for every board that has a row, exits 1 naming board and image when: decoded pixels differ (`boards: <board>: <image>: <n> pixels differ, box <x>,<y> <w>x<h>`, with the fresh and difference images under `build/dink/boards/diff/`); a catalogued image is not committed (`missing`); a row's Manifest differs from the manifest file (`row-hash`); a committed image's SHA-256 differs from its manifest line (`image-hash`); the manifest lists an absent image or the folder holds an unlisted one (`manifest`); a row, folder or image names a board or state the catalogue lacks (`stale`). Each line reads `boards: <board>: <image or ->: <code>`.
- `--export-approved DIR`: writes each board's last approved images into `DIR/<board>/`: the committed ones for an `approved` row and, for a `pending` row, those `git show <Commit>:docs/dink/boards/<board>/<file>` gives. When that commit is not in the repository it writes nothing for the board and prints `boards: <board>: approved images unavailable (commit <sha7> not found)`.
- `--approved`: exits 0 only when every catalogued board has an `approved` row and `--check` passes; otherwise exit 1 with `boards: <board>: <no-row|pending>`.

**C11. Dataset** (`test/dink/dataset/Dataset.h`). `struct Fixtures` holds `std::vector<dink::BookSummary> books` (5,000 records) and six fixture covers in three sizes, read through `const GrayImage& cover(int16_t coverIndex, CoverSize) const` with `enum class CoverSize : uint8_t { Tile, Hero, Sleep }`. `const Fixtures& fixtures()` builds the set once from `generate(uint32_t seed)` with seed `0xD1CE0001` and loads the covers once from `DINK_REPO_ROOT/test/dink/fixtures/covers/`; `const Fixtures& emptyCard()` has no book. The generator uses its own integer generator (xorshift32) and no standard-library distribution or shuffle. `dink::BookSummary` is declared in `src/dink/screens/Models.h` with `title`, `author`, `fileName` (fixed-capacity character arrays sized by the tokens `kTitleBytes`, `kAuthorBytes` and `kFileNameBytes`, no heap), `coverIndex` (-1 for none), `progressPermille`, `sizeBytes`, `chapterCount`, `isNew`, `finished`.

**C12. Firmware budget.** `docs/dink/baseline/e1-firmware-size.txt` holds one line, the byte size of `firmware.bin` built from the tree E1 started from. `python tools/dink/firmware_budget.py --baseline <file> --bin build/dink/firmware/firmware.bin --limit 4096` prints `budget: +<n> bytes of 4096 ok` and exits 0, or `budget: +<n> bytes exceeds 4096` and exits 1.

## Assumptions (evidence)

- The SDK's toolkit and font engine compile and run on this host: spec `## Riskiest assumption`, evidence run on 2026-12-04 with MSYS2 UCRT64 GCC 16.2.0.
- The design's parts joined end to end (a bundled face through `FtFont` with the firmware's options, the cut to solid ink, `DisplayTarget` with the 16-level frame): unverified — Task 1 verifies it.
- Pixel identity between Windows and `ubuntu-latest`: unverified — Task 1 verifies it through the early CI run. If it fails, stop and ask the owner, as the spec's fallback rewrites A4 and A25.
- `DisplayTarget` draws a glyph's 8-bit coverage as gray levels in the 4-bpp frame, so reading text needs no drawing code of its own: unverified — Task 3 verifies it; if the toolkit draws 1-bit glyphs only, `Canvas::readingText` writes the coverage into the 4-bpp frame itself.
- The fonts are downloadable: Literata from `https://raw.githubusercontent.com/googlefonts/literata/main/fonts/ttf/Literata-Regular.ttf` (`lib/EpdFont/scripts/sd-fonts.yaml:73-82`, read 2026-12-04); Be Vietnam Pro from `https://raw.githubusercontent.com/google/fonts/main/ofl/bevietnampro/` (`BeVietnamPro-Regular.ttf`, `BeVietnamPro-SemiBold.ttf`, `OFL.txt`): unverified — Task 1 verifies both and stops if either is unreachable.
- `firmware.bin` is the same size for the same inputs across two builds: unverified — Task 1 verifies it by building twice.
- `git diff --stat a2ce5312 HEAD -- src lib platformio.ini partitions.csv boards freeink-sdk` is empty at the start of Task 1, so a build of the current tree is the build of `a2ce5312`: unverified — Task 1 verifies it.
- The firmware build compiles every `.cpp` under `src/`, and TTF files are not compiled: `platformio.ini` has no source filter (spec section 2, read 2026-12-04).
- `tools/dink/check`'s `host-tests` step is `step_host_tests`, lines 121-226, building into `build/test` and running `ctest --output-on-failure -j 8`; `tools/dink/tests/test_check.py` fakes `cmake`, `ninja` and `ctest` with stubs (lines 27-68): read 2026-12-04.
- `tools/dink/setup` installs MSYS2 packages from the list at line 379 and verifies zlib and expat through `cmake_probe` (lines 227-261): read 2026-12-04.
- `DisplayTarget::FONT_SLOTS` is 8 (`FreeInkUIDisplayTarget.h:70`); `setGray16` and the gray frame exist only under `FREEINK_UI_GRAY16` (lines 38-39, 110-112): read 2026-12-04.
- `dink-ci.yml` declares `workflow_dispatch`, so the early run can be started with `gh workflow run`: read 2026-12-04.
- The full check is not fast (`.dforge/suites.tsv`: `bash tools/dink/check` passed in 1099 s on `f5a30311`), so the Task check is the `test/dink` project alone. It applies from Task 1 on; `tools/dink/tests` changes are verified by the unittest command their task names.
- The toolkit keeps focus and pressed state in the interaction buffer between frames, and `stateFor` returns `StateFocused` and `StateActive` from it (`FreeInkUICore.h:1071-1091`, `Frame::hit` and `finish` at 1527-1538, read 2026-12-04), so a state's input script is replayed as one frame per step followed by the frame that is kept: unverified in a running build — Task 5's `Runner.InputScriptSetsFocusAndPressed` verifies it. If a held touch gives no `StateActive`, `target()` derives pressed from the snapshot's `touchHeld` and point.
- The toolkit and the font engine live in `freeink::ui` and `freeink::font` (`FreeInkUICore.h:19-20`, `FtFont.h:33-36`, read 2026-12-04); `InputSnapshot` has the fields `touchReleased`, `touchPressed`, `touchHeld`, `longPress`, `touchX`, `touchY`, `focusNext`, `focusPrev`, `confirm`, `back`, `prev`, `next` (`FreeInkUICore.h:1001-1019`).
- Which snapshot field each device key sets is E4's input model. For the window alone this plan maps PREV and NEXT (Left, Right) to `focusPrev` and `focusNext`, Volume + and − (Up, Down, Page Up, Page Down) to `prev` and `next`, BOOT (Enter, Space) to `confirm` and HOME (Escape) to `back`.
- A32's "the host build fails when they differ" is read as the `host-tests` step failing: the simulator's CMake configure fails when `font_options.py` exits non-zero, and the CTest `dink-font-options` fails when PlatformIO reports different options, which fails `tools/dink/check`.
- E1 adds no binary file under `tools/dink/`, so its `.gitattributes` needs no new `binary` line (review ruling on the tools root).
- `BeVietnamPro-Bold.ttf` is downloadable from the same `google/fonts` folder as the other two weights: unverified — Task 10 verifies it and, if it is unreachable, stops and reports before the look round.
- The keyboard's four rows (digits, two letter rows ending in Backspace, a third ending in Space, `-` and Search) and the starting cover sizes are my planning decisions; the spec fixes only QWERTY, ten keys per row, the key size and no diacritic keys. The owner sees both at the Components and Home gates.
- The push in Task 24 Step 6 is what A1, A4 and A25 require (the finished branch on `ubuntu-latest`); it goes to the owner's own fork, as Task 1's consented early run does.
- Plan review round 1 scored executability 10 and coherence 11, both borderline, on 16 Important findings and no Critical one. Every Important and Minor finding is fixed in this plan (report: `.dforge/sdd/2026-12-04-e1-ui-design-system/plan-review-round-1-report.md`); no second round runs, because no finding was Critical and no score was 8 or below.
- Gate cadence is my planning decision: one stop for the look pick, one per board in the spec's order, and one sitting for the six system screens, which `--approve` takes together. The owner was told at the spec review that the run stops at the look pick and at each board approval.
- A board that changes after its approval (a shared component changed by a later task) goes `pending` through `--update` and is cleared at the next gate in the same sitting.
- Slugs for state names are mine; the tables of spec 3.8 name the states in prose. A state added or renamed at a gate is written back into spec 3.8 in the approval commit, as the spec requires.

## Task index

1. Prove the render chain and wire the host tests
2. Tokens and the source rules
3. Canvas, themes and font roles
4. Record, basics, strings and layout helpers
5. Catalogue, board runner and the boards command
6. The worst-case dataset
7. Home's components
8. The gallery
9. The Home view in two states
10. The look round
11. The approval record
12. The Home board
13. The remaining components and the Components board
14. The Library board
15. The Reading page board
16. The Reader chrome board
17. The Text sheet board
18. The Quick panel board
19. The Book sheet board
20. The Settings board
21. The system screen boards
22. The window
23. The state matrix and the Copy page
24. Documents, CI and the closing gate

---

### Task 1: Prove the render chain and wire the host tests

**Files:**
- Create: `tools/dink/simulator/CMakeLists.txt`, `tools/dink/simulator/Frames.h`, `tools/dink/simulator/Frames.cpp`, `tools/dink/simulator/Png.h`, `tools/dink/simulator/Png.cpp`, `tools/dink/simulator/font_options.py`
- Create: `src/dink/ui/Toolkit.h`
- Create: `src/dink/ui/Fonts.h`, `src/dink/ui/Fonts.cpp`, `src/dink/assets/fonts/` (C4's files), `src/dink/.gitattributes`
- Create: `test/dink/CMakeLists.txt`, `test/dink/.gitattributes`, `test/dink/ChainTest.cpp`, `test/dink/PngTest.cpp`
- Create: `docs/dink/baseline/e1-firmware-size.txt`, `tools/dink/firmware_budget.py`, `tools/dink/tests/test_firmware_budget.py`, `tools/dink/tests/test_font_options.py`
- Modify: `tools/dink/check` (`step_host_tests`)
- Test: `tools/dink/tests/test_check.py`

**Interfaces:**
- Consumes: nothing.
- Produces: C0, C1, C2, C3, the glyph sources of C4, C12, and the `test/dink` run inside `host-tests`.

**Items:** 1
**UI/UX:** UI-1
**Depends on:** none
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 2 = 7

- [ ] **Step 1: Write the failing test**

- `test/dink/PngTest.cpp::Png.RoundTripKeepsEveryLevel` (unit): given a 684x1216 `Image` whose pixel (x, y) has level `(x + y) % 16`, `writePng` then `readPng` return true and the read image equals the written one; fails today because `Png.h` does not exist.
- `test/dink/PngTest.cpp::Png.HeaderIsFourBitGray` (unit): given that file, bytes 16 to 25 of the PNG decode to width 684, height 1216, bit depth 4, colour type 0; fails today for the same reason.
- `test/dink/ChainTest.cpp::Chain.FramesMapPortraitToNative` (unit): given `Frames` in `Orientation::Portrait` and a 1x1 black fill at logical (0, 0) and at (683, 1215), `level()` returns 15 at those two points and 0 at (1, 1), and `toImage()` is 684x1216; fails today because `Frames` does not exist.
- `test/dink/ChainTest.cpp::Chain.SoDoIsSolidInkAndStable` (integration): given `BeVietnamPro-Regular.ttf` through `FtFont` and `ThresholdGlyphSource` at threshold 128, the text "Số Đỏ" drawn at 26 px and at 56 px into `Frames`, every pixel of `toImage()` is level 0 or 15, at least one pixel is 15, a second render gives the same `fnv1a64`, and each hash equals the constant written in the test (taken from the first Windows run and committed); the test also writes the image to `so-do.png` in its working directory, `build/dink/test-dink`; fails today because nothing renders.
- `test/dink/ChainTest.cpp::Chain.CoverageSourceGivesGrayLevels` (integration): given `Literata-Regular.ttf` through `CoverageGlyphSource`, "Số Đỏ" at 44 px gives at least one pixel with a level from 1 to 14; fails today because the source does not exist.
- `tools/dink/tests/test_font_options.py::FontOptions.test_reads_extended_flags` (unit): given an ini whose `[base]` holds `-DFREEINK_FONT_ENABLE_AUTOHINT=1 -DFREEINK_FONT_ENABLE_CFF=1` and whose environment `extends = base`, prints exactly `FREEINK_FONT_ENABLE_AUTOHINT=1` and `FREEINK_FONT_ENABLE_CFF=1`; `test_compare_reports_mismatch`: given a JSON file where the environment's flags lack `FREEINK_FONT_ENABLE_CFF`, exits 1 and prints `font-options: mismatch: FREEINK_FONT_ENABLE_CFF`; both fail today because the script does not exist.
- `tools/dink/tests/test_firmware_budget.py::Budget.test_within_and_over` (unit): given a baseline file holding `1000` and a 5,096-byte file, prints `budget: +4096 bytes of 4096 ok` and exits 0; with a 5,097-byte file prints `budget: +4097 bytes exceeds 4096` and exits 1; fails today because the helper does not exist.
- `tools/dink/tests/test_check.py::CheckHostTests.test_dink_project_runs_after_upstream` (integration): given a fixture tree holding `test/dink/CMakeLists.txt`, the `cmake` stub is called with `-S <tree>/test/dink -B <tree>/build/dink/test-dink`, `ctest` runs in `build/dink/test-dink` after the upstream run, and a non-zero exit there makes `check` print `check: host-tests FAILED`; `test_dink_project_absent_is_skipped`: given no `test/dink/CMakeLists.txt`, `cmake` is never called with `test/dink`; both fail today because the step never looks at `test/dink`.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check, and `python -m unittest tools.dink.tests.test_font_options tools.dink.tests.test_firmware_budget tools.dink.tests.test_check -v`
Expected: the CMake configure fails because `test/dink/CMakeLists.txt` does not exist, and the three Python modules fail on the missing scripts and the missing `test/dink` call.

- [ ] **Step 3: Record the firmware baseline**

1. Confirm `git diff --stat a2ce5312 HEAD -- src lib platformio.ini partitions.csv boards freeink-sdk` prints nothing; if it prints anything, stop and report.
2. Before any file is added under `src/dink/`, run `bash tools/dink/build` twice (60-minute bound each) and read the size of `build/dink/firmware/firmware.bin` after each. If the two sizes differ, stop and report. Write the size as the single line of `docs/dink/baseline/e1-firmware-size.txt`.

- [ ] **Step 4: Implement**

1. Download the four files of C4 with `curl --fail --max-time 600` from the URLs in Assumptions into `src/dink/assets/fonts/`, save each family's `OFL.txt` under the name C4 gives, and write `src/dink/assets/FONT-SOURCES.md` with each file's URL, download date and SHA-256. Stop and report if a download fails.
2. Write `src/dink/ui/Toolkit.h` as C0 states (the `UiFrame` alias of C6 joins it in Task 2, when the token exists). Write two `.gitattributes` files: `test/dink/.gitattributes` holds `* text eol=lf`, `*.png binary` and `*.g4 binary`; `src/dink/.gitattributes` holds `*.ttf binary` and `*.otf binary`. (`docs/dink/boards/.gitattributes` arrives in Task 11.)
3. `font_options.py` as C2 states; resolve `extends` chains and `${...}` references to other sections' `build_flags`.
4. `Png.cpp`: a chunk writer and reader over `miniz.c` compiled with deflate enabled (C1); filter type 0 on every row; `IHDR`, one `IDAT`, `IEND`; the reader accepts only what the writer produces and returns false otherwise.
5. `Frames` as C3 states, passing the 1-bit frame to the `DisplayTarget` constructor with panel width 1216, height 684, 152 bytes per row, and the 4-bpp frame to `setGray16`.
6. `Fonts.cpp`: the two glyph sources of C4. `ThresholdGlyphSource` thresholds into its own buffer sized to the glyph, so a glyph larger than 64x64 is cut as well.
7. The two CMake projects as C1 states. FreeType and `FtFont.cpp` take the definitions `font_options.py` prints; no `FREEINK_FONT_ENABLE_MONOCHROME`. Register the CTest `dink-font-options`: it runs `dink_pio project config --json-output` (through `bash -c 'source tools/dink/env.sh && ...'`) into `build/dink/test-dink/project-config.json`, then `font_options.py --ini platformio.ini --env metalio_eink4_plus --compare` on that file, so a difference between what the host build was configured with and what PlatformIO reports fails the host tests.
8. In `tools/dink/check`, at the end of `step_host_tests` and only when `$TREE/test/dink/CMakeLists.txt` exists: configure it into `$TREE/build/dink/test-dink` with the same generator, build type and `Python3_EXECUTABLE` as the upstream configure, build it, and run `ctest --output-on-failure -j 8` there. No baseline entry applies to it: any build or test failure fails the step. The six result lines do not change.
9. Run `ChainTest` once, copy the printed hashes into the test's constants, and run it again.

- [ ] **Step 5: Run the tests to verify they pass**

Run: the Task check, then `python -m unittest tools.dink.tests.test_font_options tools.dink.tests.test_firmware_budget tools.dink.tests.test_check -v`
Expected: every test passes. Open the PNG the chain test writes to `build/dink/test-dink/so-do.png` and confirm in one sentence that it shows "Số Đỏ" with its diacritics at two sizes.

- [ ] **Step 6: Measure the firmware and commit**

Run `bash tools/dink/build`, then `python tools/dink/firmware_budget.py --baseline docs/dink/baseline/e1-firmware-size.txt --bin build/dink/firmware/firmware.bin --limit 4096`.
Expected: `budget: +<n> bytes of 4096 ok`. Commit as `feat(dink): prove the host render chain`.

- [ ] **Step 7: Early CI run**

Push the work branch (`git push -u origin <branch>`, 10-minute bound), start the workflow with `gh workflow run dink-ci.yml --ref <branch>`, and watch it with `gh run watch` (45-minute bound).
Expected: the `check` job passes, which proves the committed hashes on `ubuntu-latest`. If `Chain.SoDoIsSolidInkAndStable` fails there while every other test passes, pixel identity across platforms does not hold: stop the run and ask the owner, quoting the spec's fallback.

### Task 2: Tokens and the source rules

**Files:**
- Create: `src/dink/ui/DinkTokens.h`, `src/dink/ui/Theme.h`, `src/dink/ui/Theme.cpp`
- Modify: `src/dink/ui/Toolkit.h`
- Create: `test/dink/lint/source_rules.py`, `test/dink/lint/test_source_rules.py`, `test/dink/TokensTest.cpp`
- Modify: `test/dink/CMakeLists.txt`

**Interfaces:**
- Consumes: C1.
- Produces: namespace `dink::tokens` (`kTouchTarget`, `kTargetGap`, `kTextCaption`, `kTextBody`, `kTextTitle`, `kTextHeading`, `kScreenMargin`, `kReaderTextMin`, `kReaderTextMax`, `kReaderTextStep`, `kReaderTextDefault`, `kReaderMarginMin`, `kReaderMarginMax`, `kEdgeDeadBand`, `kMaxInteractions`, `kKeyMinWidth`, `kKeyboardColumns`, `kTitleBytes`, `kAuthorBytes`, `kFileNameBytes`, the cover sizes `kCoverTileWidth`, `kCoverTileHeight`, `kCoverHeroWidth`, `kCoverHeroHeight`, `kCoverSleepWidth`, `kCoverSleepHeight`, the look tokens `kStroke`, `kRadius`, `kSpace1` to `kSpace5`, `kGlyphThreshold`, `kChromeHinting`), `fui::ThemeTokens dink::ui::toThemeTokens()`, and `python test/dink/lint/source_rules.py --root <repo>`.

**Items:** 2
**UI/UX:** UI-1
**Depends on:** Task 1
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 1 = 6

- [ ] **Step 1: Write the failing test**

- `test/dink/TokensTest.cpp::Tokens.ProductValues` (unit): asserts `kTouchTarget == 104`, `kTargetGap == 16`, the four text sizes 26, 34, 44, 56, `kScreenMargin == 32`, reader text 28, 72, step 2, default 44, reader margins 24 and 96, `kEdgeDeadBand == 24`, `kKeyMinWidth == 64`, `kKeyboardColumns == 10`; fails today because `DinkTokens.h` does not exist.
- `test/dink/TokensTest.cpp::Tokens.ThemeMapsTouchSize` (unit): `toThemeTokens().minTouchSize == 104`; fails today for the same reason.
- `test/dink/lint/test_source_rules.py::Rules.test_raw_value` (unit): given a temporary tree with `src/dink/screens/X.cpp` holding `int w = 3;`, the lint exits 1 and prints `source-rules: raw-value: src/dink/screens/X.cpp:1`; with `int w = 2;` it exits 0; with `Color::Black` under `src/dink/ui/components/` it prints `source-rules: toolkit-colour: <path>:1`; the same literal in `src/dink/ui/Canvas.cpp` passes.
- `test/dink/lint/test_source_rules.py::Rules.test_forbidden_constructs` (unit): one case each, exit 1 with the code shown: `#include <Arduino.h>` (`include`), `#include "esp_log.h"` (`include`), `float x;` under `src/dink/ui/` (`float`), `double y;` in a file under `tools/dink/simulator/` whose name is not `Window.cpp` (`float`), `#define FREEINK_UI_GRAY16 1` (`gray16-define`), a namespace-scope `std::string g;` (`dynamic-init`), `#include <chrono>` or a call of `millis(` under `src/dink/` (`clock`), and a file under `src/dink/screens/` calling `canvas.target().fill(` (`primitive`); each fails today because the lint does not exist.
- CTest `dink-source-rules` (integration): `python test/dink/lint/source_rules.py --root <repo>` exits 0 on the tree; fails today because the test is not registered.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check.
Expected: configure or build fails on the missing files.

- [ ] **Step 3: Implement**

1. `DinkTokens.h`: `inline constexpr` values in `dink::tokens`. The look tokens start at these values and are replaced in Task 10: `kStroke 2`, `kRadius 8`, `kSpace1` to `kSpace5` 8, 16, 24, 32, 48, `kGlyphThreshold 128`, `kChromeHinting` Light auto-hinting. `kMaxInteractions 64`, `kTitleBytes 481` (120 characters of up to four bytes each and a terminator), `kAuthorBytes 241`, `kFileNameBytes 256`. The cover sizes start at tile 144x216, hero 208x312 and sleep 400x600, and may change in Task 10.
2. Add `UiFrame` (C6) to `Toolkit.h`. `toThemeTokens()` maps the tokens onto `fui::ThemeTokens`, starting from `fui::defaultThemeTokens()`.
3. `source_rules.py`: the checks named in Step 1, each printing `source-rules: <code>: <path>:<line>`. It reads only files whose name ends in `.h`, `.hpp`, `.c` or `.cpp`. `raw-value` and `toolkit-colour` apply to `src/dink/screens/` and `src/dink/ui/components/`; `float` applies to `src/dink/ui/`, `src/dink/screens/`, and every file under `tools/dink/simulator/` and `test/dink/` except `Window.cpp` and files whose name ends in `Test.cpp`; `include`, `gray16-define`, `dynamic-init` and `clock` (`<chrono>`, `<ctime>`, `millis(`, `time(`) apply to `src/dink/ui/` and `src/dink/screens/`; `primitive` applies to `src/dink/screens/` and matches a call of `fill`, `stroke`, `line`, `triangle`, `text`, `bitmap`, `image` or `readingText` on a canvas or a draw target. Comments and string literals are skipped.
4. Register `dink-source-rules` and the lint's own unit tests with `add_test(NAME ... COMMAND ${Python3_EXECUTABLE} ...)`.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check.
Expected: PASS, the lint tests included.

- [ ] **Step 5: Commit**

Commit as `feat(dink): add design tokens and source rules`.

### Task 3: Canvas, themes and font roles

**Files:**
- Create: `src/dink/ui/Canvas.h`, `src/dink/ui/Canvas.cpp`
- Create: `src/dink/ui/Record.h`
- Modify: `src/dink/ui/Fonts.h`, `src/dink/ui/Fonts.cpp`
- Create: `tools/dink/simulator/FontLoader.h`, `tools/dink/simulator/FontLoader.cpp`
- Test: `test/dink/CanvasTest.cpp`

**Interfaces:**
- Consumes: C3, the glyph sources of C4, the tokens of Task 2.
- Produces: C5 (the `Record` struct without `toJson`; `labels` is filled from Task 4 on), `FontBindings`, the font roles of C4, `bool dink::ui::bindFonts(fui::DisplayTarget&, const FontSet&, FontBindings*)`, `bool dink::sim::loadFonts(const std::string& dir, LoadedFonts* out, std::string* missingPath)` with `struct LoadedFonts { std::vector<uint8_t> sans, sansStrong, serif; FontSet set() const; }`.

**Items:** 2
**UI/UX:** UI-1
**Depends on:** Task 1, Task 2
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 2 = 7

- [ ] **Step 1: Write the failing test**

- `test/dink/CanvasTest.cpp::Canvas.NightInvertsChromeNotImages` (integration): given a black 10x10 fill and a 10x10 `GrayImage` of level 5 drawn in Light and in Night, the fill's pixels are 15 in Light and 0 in Night with a level-15 background in Night, and the image's pixels are 5 in both; fails today because `Canvas` does not exist.
- `Canvas.ImageIsRecorded` (unit): after `image()` the record's `imageRects` holds that rectangle; after `readingText()` its `textRects` holds the text rectangle.
- `Canvas.ChromeTextIsOneBit` (integration): given the string "Thư viện" in each of the eight chrome roles, every pixel of the frame is 0 or 15.
- `Canvas.ReadingTextKeepsGray` (integration): given one `ReadingLine` holding the two words "Số" and "Đỏ" through `readingText` at 44 px, at least one pixel inside the recorded text rectangle has a level from 1 to 14 and none outside it does.
- `Canvas.MissingGlyphDrawsABox` (integration): given U+4E2D, which neither family covers, in the Body role, the ink bounds of the drawn text are a rectangle as wide as the glyph's advance and nothing crashes; given U+1F600, the toolkit's `?` is drawn (the pixels equal those of the string "?").
- `Canvas.RoleSizes` (unit): `lineHeight` of the Caption, Body, Title and Heading roles is at least 26, 34, 44 and 56.
- `FontLoader.NamesTheMissingFile` (unit): given an empty directory, `loadFonts` returns false and `missingPath` ends in `BeVietnamPro-Regular.ttf`.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing headers.

- [ ] **Step 3: Implement**

1. `Canvas` as C5 states. `image()` writes levels straight into the 4-bpp frame and an ordered-dither (4x4 Bayer, integer thresholds) rendition into the 1-bit frame through the display target; the 4-bpp branch sits behind `#if FREEINK_UI_GRAY16`. Night wraps the display target in `fui::InvertedDrawTarget`; `image()` bypasses the inversion.
2. `bindFonts` binds the eight chrome roles to slots 0 to 7 through `ThresholdGlyphSource` at `kGlyphThreshold` with the hinting mode of `kChromeHinting`, and installs a fallback glyph source that draws a box of the glyph's advance for a character no face covers.
3. `readingText` rebinds one slot to the serif face at the requested size through `CoverageGlyphSource`, draws, records the rectangle, and restores the slot. If the toolkit draws coverage glyphs in 1 bit only (Assumptions), write the coverage into the 4-bpp frame as `level = coverage * 15 / 255` instead.
4. `loadFonts` reads the three TTF files of C4 from a directory into memory.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Commit**

Commit as `feat(dink): add canvas, themes and font roles`.

### Task 4: Record, basics, strings and layout helpers

**Files:**
- Create: `src/dink/ui/Basics.h`, `src/dink/ui/Basics.cpp`, `src/dink/ui/Layout.h`, `src/dink/ui/Layout.cpp`, `src/dink/ui/Strings.h`, `src/dink/ui/Icons.h`
- Create: `src/dink/ui/Strings.cpp`
- Create: `src/dink/ui/Actions.h`
- Modify: `src/dink/ui/Record.h` (add `Record.cpp` with `toJson`)
- Test: `test/dink/BasicsTest.cpp`

**Interfaces:**
- Consumes: C5, the font roles of C4.
- Produces: the basics `void label(Canvas&, Rect, StringId, FontRole, Align)`, `void labelText(Canvas&, Rect, const char* utf8, FontRole, Align, uint8_t maxLines)`, `void rule(Canvas&, Rect)`, `void icon(Canvas&, Rect, IconId)`, `void image(Canvas&, Rect, const GrayImage&)`; `Rect target(Canvas&, UiFrame&, Rect drawn, Action, int16_t value, uint8_t layer)`, which declares a hit area and records it; `Rect targetWithHit(Canvas&, UiFrame&, Rect drawn, Rect hit, Action, int16_t value, uint8_t layer)` for a hit area the caller gives; `Rect keyTarget(Canvas&, UiFrame&, Rect, Action, int16_t value, uint8_t layer)` for a keyboard key; `enum class Align : uint8_t { Start, Centre, End }`; `enum class IconId : uint8_t` in `Icons.h`; the layout helpers `Rect inset(Rect, int16_t)`, `void splitRow(Rect, uint8_t count, int16_t gap, Rect* out)`, `void splitColumn(...)`, `Rect screenBody(const Canvas&)`; `tr()` of C6; `toJson` of C5.

**Items:** 2
**UI/UX:** UI-2
**Depends on:** Task 3
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 1 = 6

- [ ] **Step 1: Write the failing test**

- `test/dink/BasicsTest.cpp::Basics.FixedLabelThatDoesNotFitIsRecorded` (unit): given `label()` with a string id whose English text is wider than a 40 px rectangle, the record's `truncatedLabels` holds that id; given a 600 px rectangle it stays empty; fails today because `Basics.h` does not exist.
- `Basics.BookTextIsEllipsisedNotRecorded` (unit): given `labelText()` with a 120-character title in a 300 px rectangle and `maxLines` 2, its `labels` entry has `lines == 2` and `ellipsised` set, and `truncatedLabels` stays empty; the same title in a 2,000 px rectangle gives `lines == 1` and `ellipsised` clear.
- `Basics.TargetRecordsHitAreaAndLayer` (unit): given `target()` with a 90x90 drawn rectangle, the returned and recorded hit area is at least 104x104 and centred on it, with the given action and layer.
- `Basics.SplitRowKeepsGap` (unit): given a 684 px wide rectangle split into 4 with gap 16, the four rectangles are equal in width, 16 px apart, and span the rectangle.
- `Strings.EveryEntryHasBothLanguages` (unit): for every `StringId`, `tr(id, Lang::En)` and `tr(id, Lang::Vi)` are non-empty.
- `Record.JsonListsEveryField` (unit): given a record with one target, one image rectangle and one truncated label, `toJson` contains the keys `targets`, `imageRects`, `textRects`, `truncatedLabels`, `labels`, `pager`, `scrollIndicator`, the target's `hit`, `action`, `value`, `layer`, `key`, and the label's `rect`, `stringId`, `text`, `lines`, `ellipsised`, `missingGlyphs`.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing headers.

- [ ] **Step 3: Implement**

1. The four basics take every size and colour from the tokens and carry no interaction. `label()` measures the string in the canvas's language and records the id when it does not fit; it never shortens a fixed label. `labelText()` wraps on spaces up to `maxLines` and ends the last line with "…". Both append a `labels` entry (C5): the rectangle, the string id or -1, the text, the line count, whether it was ellipsised, and the count of characters drawn as the missing-glyph box.
2. `target()` grows the hit area to the token minimum around the drawn rectangle's centre (`targetWithHit()` takes the hit rectangle from the caller instead), calls the frame's `hit()`, and appends to the record. A keyboard key is declared through `keyTarget()`, which records `key = true` and applies no minimum.
3. `Strings.cpp`: one table of `{ en, vi }` pairs indexed by `StringId`; the ids this task needs are those of its tests, and each later task adds the ids its screen uses.
4. `Icons.h`: 1-bit icon masks as `constexpr` arrays (battery, bookmark, new mark, back, search, chevrons); later tasks add the icons they need.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Commit**

Commit as `feat(dink): add basics, strings and layout helpers`.

### Task 5: Catalogue, board runner and the boards command

**Files:**
- Create: `test/dink/catalogue/Catalogue.cpp`
- Create: `test/dink/catalogue/Catalogue.h`
- Create: `test/dink/catalogue/ProbeBoard.cpp`
- Create: `tools/dink/simulator/BoardRunner.h`, `tools/dink/simulator/BoardRunner.cpp`
- Create: `tools/dink/simulator/main.cpp`
- Create: `tools/dink/boards`
- Create: `src/dink/screens/Models.h`
- Create: `test/dink/dataset/Dataset.h`
- Create: `test/dink/dataset/Dataset.cpp`
- Modify: `tools/dink/simulator/CMakeLists.txt`
- Test: `test/dink/RunnerTest.cpp`, `test/dink/BoardRulesTest.cpp`

**Interfaces:**
- Consumes: C3, C5, C6, the basics and `target()` of Task 4.
- Produces: C7, the declarations of C11 with an empty set behind them, the `list`, `render`, `diff` and `font-options` commands of C8 with their errors, `tools/dink/boards` without its approval flags, `dink::sim::RenderResult render(const BoardDef&, const StateDef&, Theme, Lang, bool landscape)` returning the image and the record, and the `BoardRules` suite every later board must pass.

**Items:** 1
**UI/UX:** UI-12
**Depends on:** Task 4
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 2 = 7

- [ ] **Step 1: Write the failing test**

- `test/dink/RunnerTest.cpp::Runner.SameInputsSamePixels` (integration): given every catalogued state, theme, language and orientation, two calls of `render` give equal `fnv1a64`; fails today because the runner does not exist.
- `Runner.InputScriptSetsFocusAndPressed` (integration): given the probe board's state `focus`, whose script is one `Key` step for focus-next, the rendered image differs from state `default` only inside the focused target's rectangle grown by the stroke token; given state `pressed`, whose script is one `TouchDown` at the target's centre, the image differs from `default` inside that target.
- `Runner.RenderWritesNamedFiles` (integration): given `dink-sim render --out <tmp> --board probe`, the files `<tmp>/probe/default.light.en.png`, `default.night.en.png` and `default.light.en.json` exist, each PNG is 684x1216, and a state flagged `landscape` also has `.landscape.png` files of 1216x684.
- `Runner.UnknownNamesExitTwo` (integration): `dink-sim render --out <tmp> --board nope` exits 2, prints `dink-sim: unknown board 'nope'; valid: ` followed by the board names, and leaves `<tmp>` empty; `--board probe --state nope` prints `dink-sim: unknown state 'nope'; valid: ` followed by the probe's state names, `--theme dusk` prints `dink-sim: unknown theme 'dusk'; valid: light, night`, and `--lang fr` prints `dink-sim: unknown language 'fr'; valid: en, vi`, each with exit 2 and nothing written.
- `Runner.MissingFontExitsTwo` (integration): given `DINK_FONT_DIR` pointing at an empty directory, `dink-sim render` exits 2 and prints `dink-sim: cannot read font ` followed by the path.
- `Runner.FontOptionsMatchTheScript` (integration): the lines `dink-sim font-options` prints equal the lines `python tools/dink/simulator/font_options.py --ini platformio.ini --env metalio_eink4_plus` prints.
- `Runner.DiffReportsCountAndBox` (integration): given two images differing in a 3x2 block at (10, 20), `dink-sim diff` exits 1 and prints `diff: 6 pixels, box 10,20 3x2`; given equal images it exits 0.
- `test/dink/BoardRulesTest.cpp::BoardRules.ChromeIsOneBit` (integration, every state, both themes): each pixel outside the record's image and text rectangles is 0 or 15, and each image rectangle holds the same levels in Light and in Night.
- `BoardRules.TargetsMeetTheErgonomics` (integration, every state, both languages): each recorded target with `key == false` is at least 104x104 and at least 16 px from every other target of the same layer; each target with `key == true` is at least 64 px wide and 104 px tall. The probe board's state `too-small`, flagged `kNegativeFixture`, must fail the rule.
- `BoardRules.NoFixedLabelIsTruncated` (integration, every state, both languages): `truncatedLabels` is empty; the probe's negative state `truncated` must fail the rule.
- `BoardRules.ListsPageAndNeverScroll` (integration): no record has `scrollIndicator` set, and every state flagged `kPagedList` has `pager` set.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing files.

- [ ] **Step 3: Implement**

1. `Models.h` with `dink::BookSummary` as C11 lists it, and `Dataset.h` with `Fixtures`, `CoverSize`, `fixtures()` and `emptyCard()` as C11 states; in this task `Dataset.cpp` returns a set with no book and no cover from both, and Task 6 fills it. `Catalogue.h` as C7 states. `ProbeBoard.cpp` defines the board `probe` with the states `default`, `focus`, `pressed`, one `landscape` state and the two negative fixtures; the catalogue returns it only when the compile definition `DINK_PROBE_BOARD` is set, which the test project sets and the `dink-sim` executable does not.
2. `render`: build `Frames`, bind the fonts, and keep one `fui::InteractionBuffer<kMaxInteractions>` and one `fui::DeviceContext` (684x1216, or 1216x684 for landscape) for the whole call. For each step of the state's input script, build a `fui::InputSnapshot` from the step (`Key` sets the field its `key` names; `TouchDown` sets `touchPressed` and `touchHeld` with the point; `TouchUp` sets `touchReleased`), build a `UiFrame` and a `Canvas` over a scratch `Frames`, call the state's `draw` and the frame's `finish()`. Then draw the result frame into the returned `Frames` with a snapshot that holds only `touchHeld` and the point when the script ended on a `TouchDown`, and is empty otherwise; the record comes from this last draw. A state with no script is drawn once. `render` reads no clock, file or global beyond the font bytes loaded once.
3. The rule sweeps of `BoardRulesTest.cpp` skip states flagged `kNegativeFixture` and assert separately that each such state fails its rule.
4. `main.cpp`: the commands and errors of C8. The font directory is `DINK_FONT_DIR` when set, otherwise `DINK_REPO_ROOT/src/dink/assets/fonts`. An action a view raises is printed as `action: <name> <value>`.
5. `tools/dink/boards`: source `env.sh`, configure and build `tools/dink/simulator` into `build/dink/sim` unless `--no-build` is given, remove `build/dink/boards/`, run `dink-sim render --out build/dink/boards`, and print `boards: <n> images in build/dink/boards`. The gallery call arrives in Task 8 and the approval flags in Task 11.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check, then `bash tools/dink/boards`. Expected: PASS, and the script exits 0 with an empty catalogue (`boards: 0 images in build/dink/boards`).

- [ ] **Step 5: Commit**

Commit as `feat(dink): add the board catalogue and runner`.

### Task 6: The worst-case dataset

**Files:**
- Modify: `test/dink/dataset/Dataset.h`, `test/dink/dataset/Dataset.cpp`
- Create: `test/dink/dataset/Covers.cpp`, `test/dink/fixtures/covers/` (generated `.g4` files), `test/dink/dataset/make_covers.py`
- Test: `test/dink/DatasetTest.cpp`

**Interfaces:**
- Consumes: C5 (`GrayImage`), the declarations of C11 from Task 5, the cover-size tokens of Task 2.
- Produces: the generated set and the covers behind C11, and `bool dink::boards::loadCovers(const std::string& dir, Fixtures*, std::string* missingPath)`.

**Items:** 3
**UI/UX:** UI-12
**Depends on:** Task 5
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/DatasetTest.cpp::Dataset.SameSeedSameRecords` (unit): two calls of `generate(0xD1CE0001)` give 5,000 records with equal fields, and the FNV-1a hash of all titles equals the constant written in the test; fails today because the generator does not exist.
- `Dataset.HoldsEveryWorstCase` (unit): the records include a title of exactly 120 characters, a Vietnamese title in precomposed form, one Vietnamese title in decomposed form (it contains a code point from U+0300 to U+036F), an English title, a record with `coverIndex == -1`, a record with empty `title` and `author` and a non-empty `fileName`, one record with `sizeBytes == 3 * 1024 * 1024` and `chapterCount == 1`, and one title containing U+4E2D.
- `Dataset.EmptyCardIsAvailable` (unit): `emptyCard()` returns fixtures with zero books.
- `Dataset.CoversAreSixteenLevel` (unit): for each of the six covers and each `CoverSize`, `cover()` returns a `GrayImage` whose width and height equal the matching cover-size tokens and which holds at least four distinct levels.
- `Dataset.MissingCoverFileIsNamed` (unit): given an empty directory, `loadCovers` returns false and `missingPath` ends in `cover-0-tile.g4`.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing files.

- [ ] **Step 3: Implement**

1. `Dataset.cpp` replaces Task 5's empty set with the generated one; `emptyCard()` keeps no book.
2. The generator: xorshift32 seeded as C11 states; titles composed from committed English and Vietnamese word lists inside `Dataset.cpp`; the special records placed at fixed indices 0 to 7 so states can name them.
3. `python test/dink/dataset/make_covers.py --tokens src/dink/ui/DinkTokens.h --out test/dink/fixtures/covers` reads the six cover-size tokens by name and writes six typographic covers at each of the three sizes as raw 4-bpp files named `cover-<0..5>-<tile|hero|sleep>.g4` (width and height as 16-bit little-endian, then the levels, high nibble first), using integer arithmetic only. `Covers.cpp` holds `loadCovers`, which reads those files at run time; `fixtures()` calls it once with `DINK_REPO_ROOT/test/dink/fixtures/covers`, and `dink-sim` exits 2 with C8's fixture error when it fails. The script is run by hand and its output committed. A task that changes a cover-size token runs it again and commits the files; `Dataset.CoversAreSixteenLevel` fails until it does.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Commit**

Commit as `test(dink): add the worst-case dataset`.

### Task 7: Home's components

**Files:**
- Create: `src/dink/ui/components/StatusStrip.{h,cpp}`, `TabBar.{h,cpp}`, `HeroBookCard.{h,cpp}`, `CoverTile.{h,cpp}`, `Button.{h,cpp}`, `EmptyState.{h,cpp}`, `Toast.{h,cpp}`
- Create: `test/dink/catalogue/ComponentsBoard.cpp`
- Modify: `src/dink/ui/DinkTokens.h`
- Test: `test/dink/ComponentsTest.cpp`

**Interfaces:**
- Consumes: C5, C6, the basics and `target()` of Task 4, C7, C11.
- Produces: the seven components with their props structs (`StatusStripProps`, `TabBarProps`, `HeroBookCardProps`, `CoverTileProps`, `ButtonProps` with `ButtonVariant { Primary, Secondary, Toggle }`, `EmptyStateProps`, `ToastProps`), and the board `components` with these components' states.

**Items:** 2
**UI/UX:** UI-2
**Depends on:** Task 6
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 1 = 6

- [ ] **Step 1: Write the failing test**

- `test/dink/ComponentsTest.cpp::Components.BoardListsTheStatesOfSpecTable` (unit): for each of the seven components, the board `components` holds one state named `<slug>-<control state>` for every control state spec 3.5's table lists, with the slugs `status-strip` (default, low-battery, charging), `tab-bar` (default, selected, focus, pressed), `hero-card` (default, focus, pressed), `cover-tile` (default, placeholder, focus, pressed), `button` (for each of `primary`, `secondary`, `toggle`: default, focus, pressed, disabled; and `toggle-checked`), `empty-state` (default, action-focus, action-pressed), `toast` (default, action-focus, action-pressed); fails today because the board does not exist.
- `Components.ButtonRaisesItsAction` (unit): given a button with action `Action::ContinueReading` and a touch released at its centre, the frame's `finish()` returns that action; a disabled button returns none.
- `Components.HeroCardDrawsNoToolkitGray` (integration): given a hero card with a cover and 40 % progress, every pixel outside the cover's image rectangle is 0 or 15.
- `Components.CoverTilePlaceholderShowsTitle` (integration): given a book with `coverIndex == -1`, the tile records no image rectangle and draws ink inside its rectangle.
- `Components.DisabledIsNotGray` (integration): a disabled button's pixels are all 0 or 15 and differ from the default button's.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing headers.

- [ ] **Step 3: Implement**

1. Each component is built on the toolkit component spec 3.5's table names, along the paths that paint black and white only; it draws the rest itself. The hero card passes its own cover painter and draws its own progress bar; no component enters a toolkit disabled branch. The disabled treatment is a token (`kDisabledPattern`, starting as an outline with no fill) fixed in Task 10.
2. The reading page's footer line and the indexing line are variants of the status strip (`StatusStripProps::variant`).
3. Each component's interactive parts are declared through `target()`, and its focus ring and pressed highlight are read from the frame's state for that target.
4. `ComponentsBoard.cpp`: one state per control state, each drawing the component alone on a labelled page; the control state is produced by the state's input script, never by a flag that bypasses the frame.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS, `BoardRules` included for the new states.

- [ ] **Step 5: Measure and commit**

Run `bash tools/dink/build` and the budget helper (C12). Expected: `ok`. Commit as `feat(dink): add the components Home needs`.

### Task 8: The gallery

**Files:**
- Create: `tools/dink/simulator/Gallery.cpp`
- Create: `tools/dink/simulator/Gallery.h`
- Modify: `tools/dink/simulator/main.cpp`
- Modify: `tools/dink/boards`
- Modify: `test/dink/catalogue/ProbeBoard.cpp`
- Test: `test/dink/GalleryTest.cpp`

**Interfaces:**
- Consumes: C7, C8's `render`.
- Produces: `dink-sim gallery` of C8 and the gallery call inside `tools/dink/boards`.

**Items:** 3
**Depends on:** Task 7
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 0 = 4

- [ ] **Step 1: Write the failing test**

- `test/dink/GalleryTest.cpp::Gallery.OnePagePerBoard` (integration): given a rendered image directory, `dink-sim gallery` writes `index.html` linking one `<board>.html` per catalogued board, and each board page holds one `<img>` per state whose `src` is a relative path to an existing PNG with `width="684"`; fails today because the command does not exist.
- `Gallery.LabelsAndSwitches` (integration): each state's block holds its name and its contract ids, the page holds a control with the id `theme-switch`, one with `lang-switch` and one with `half-size`, and the block of a state flagged `kStandInText` holds the text "stand-in text" while no other block does (asserted on the probe board's state `stand-in`, which this task adds).
- `Gallery.ShowsApprovedBesideChanged` (integration): given `--approved <dir>` holding an image that differs from the fresh one, that state's block holds two `<img>` elements, the second with the class `approved`; given an equal image it holds one.
- `Gallery.NoNetworkReferences` (unit): no written file contains `http://` or `https://`.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: FAIL on the unknown command.

- [ ] **Step 3: Implement**

1. Static HTML with inline CSS and a few lines of inline script for the three switches; a paper-toned background; images at device pixels with `image-rendering: pixelated`; no external resource.
2. `tools/dink/boards` calls `dink-sim gallery --images build/dink/boards --out build/dink/boards --approved docs/dink/boards` after rendering and prints the absolute path of `index.html`.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check, then `bash tools/dink/boards`. Expected: PASS, and `build/dink/boards/index.html` exists. Open `components.html` and confirm in one sentence that the seven components show in Light and Night.

- [ ] **Step 5: Commit**

Commit as `feat(dink): add the board gallery`.

### Task 9: The Home view in two states

**Files:**
- Create: `src/dink/screens/Home.cpp`
- Create: `src/dink/screens/Home.h`
- Create: `test/dink/catalogue/HomeBoard.cpp`
- Modify: `src/dink/ui/Strings.cpp`
- Modify: `src/dink/ui/Actions.h`
- Test: `test/dink/HomeTest.cpp`

**Interfaces:**
- Consumes: the components of Task 7, C6, C7, C11.
- Produces: `struct HomeState` (`hero`, `hasHero`, `reading[]`, `readingCount`, `recent[]`, `recentCount`, `loading`, `indexing`, `indexed`, `indexTotal`, `toast`, `battery`, `charging`, `firstUse`), `drawHome`, and the board `home` with the states `populated` and `worst-case`.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 8
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/HomeTest.cpp::Home.ContinueReadingRaisesItsAction` (unit): given the `populated` state and a touch released at the centre of the Continue reading target, `finish()` returns `Action::ContinueReading`; fails today because `drawHome` does not exist.
- `Home.ShelfTileRaisesOpenBookWithIndex` (unit): a touch released on the second Reading shelf tile returns `Action::OpenBook` with value 1.
- `Home.FocusOrderIsReadingOrder` (unit): in `populated`, which shows four Reading tiles and four Recently added tiles, thirteen focus-next keys from no focus give focus in this order, one target per key: Continue reading, the Reading shelf's All, the four Reading tiles left to right, the four Recently added tiles left to right, the three tabs left to right. After key n, the target whose `stateFor` holds `fui::StateFocused` is the n-th of that list and no other target holds it.
- `Home.WorstCaseWrapsAndEllipsises` (integration): given the `worst-case` state (the 120-character Vietnamese title, no author, no cover, 37 books in Reading), the hero title's label occupies exactly two lines and ends in an ellipsis, the Reading shelf records four tile targets and the All target, and `BoardRules` pass.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing header.

- [ ] **Step 3: Implement**

1. `drawHome` lays out the status strip, the hero card, the Reading shelf (a heading label with its count beside the secondary button All, over four tiles), the Recently added shelf (a heading label over four tiles) and the tab bar inside the screen margin, using components, layout helpers and basics only.
2. `HomeBoard.cpp` builds the two states from the fixtures: `populated` from records 8 to 20, `worst-case` from the special records of C11. Both carry `kPopulated` or `kWorstCase` in their matrix, so both get Vietnamese images.
3. Add the string ids Home uses, in English and Vietnamese.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Commit**

Commit as `feat(dink): add the Home view`.

### Task 10: The look round

**Files:**
- Create (removed again in this task): `src/dink/ui/Looks.h`, `test/dink/catalogue/LookBoard.cpp`
- Modify: `src/dink/ui/DinkTokens.h`, `src/dink/ui/components/*.cpp`, `src/dink/screens/Home.cpp`, `docs/dforge/ui-ux/profile.md`
- Modify: `test/dink/lint/source_rules.py`, `test/dink/lint/test_source_rules.py`
- Modify: `tools/dink/simulator/FontLoader.h`, `tools/dink/simulator/FontLoader.cpp`, `src/dink/assets/FONT-SOURCES.md`, `test/dink/fixtures/covers/`
- Test: `test/dink/LookTest.cpp`

**Interfaces:**
- Consumes: Tasks 7 to 9.
- Produces: the final look tokens in `DinkTokens.h` (stroke, radii, spacing, weights, tab and selection treatment, focus ring, disabled treatment, hinting mode, glyph threshold) and the look pick in the UI profile's Decisions.

**Items:** 3
**UI/UX:** UI-1
**Depends on:** Task 9
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 2 = 7

- [ ] **Step 1: Write the failing test**

- `test/dink/LookTest.cpp::Look.ThreeLooksRenderHome` (integration): the board `look` holds the six states `quiet-populated`, `quiet-worst-case`, `framed-populated`, `framed-worst-case`, `bold-populated`, `bold-worst-case`; each renders in Light and Night at 684x1216, passes `BoardRules`, and the three `-populated` images differ pairwise; fails today because the board does not exist.

- [ ] **Step 2: Run the test to verify it fails**

Run: the Task check. Expected: FAIL, no board named `look`.

- [ ] **Step 3: Implement the three looks**

1. `Looks.h` holds three token sets, selected through a look parameter the look board passes to the canvas: Quiet (hairline rules in place of boxes, regular weights, space as the separator, thinly outlined covers, the current tab marked by an underline), Framed (outlined cards and tiles with rounded corners, semibold headings, the current tab and the primary button filled black), Bold (solid black status strip and tab bar, heavy headings, a cover-led hero across the full width, square corners).
2. Components and `drawHome` read the look-dependent values through the token accessors, so a look is a token set plus the hero's layout variant.
3. Each look names its strong face: Quiet uses `BeVietnamPro-Regular.ttf` for both sans roles, Framed uses `BeVietnamPro-SemiBold.ttf`, Bold uses `BeVietnamPro-Bold.ttf`. Download the Bold file from the folder Assumptions names (`curl --fail --max-time 600`) and add its URL, date and SHA-256 to `SOURCES.md`. `loadFonts` gains a `const char* strongFile` argument, which the look board's states set and every other board leaves at `BeVietnamPro-SemiBold.ttf`.
4. During the round the cover-size tokens stay as they are; the Bold look's full-width hero draws the `Sleep`-size cover clipped to its rectangle.
5. Run the Task check, then `bash tools/dink/boards`.

- [ ] **Step 4: Owner gate — the look pick**

Follow C9 with the gate name `look pick`, pointing the owner at `look.html`. The owner picks one look or names parts of several; a mixed pick is rendered once more as a fourth pair of states and confirmed before going on. Record the pick in `docs/dforge/ui-ux/profile.md` under `## Decisions` as `Look: <pick> — "<the owner's words>" (owner, <date>)`.

- [ ] **Step 5: Fix the look**

1. Write the picked values into `DinkTokens.h`, delete `Looks.h`, `LookBoard.cpp` and `LookTest.cpp`, and remove the look parameter and the `strongFile` argument (the picked strong face becomes the loader's constant), so no trace of the other variants stays in the tree.
2. Keep only the weights of Be Vietnam Pro the pick uses, at most two, under `src/dink/assets/fonts/`, updating `src/dink/assets/FONT-SOURCES.md`; C4's second weight is the picked strong face. If the pick changes a cover-size token, run `make_covers.py` again (Task 6) and commit the files.
3. Before deleting anything, add two checks to `test/dink/lint/source_rules.py` with their unit test `test/dink/lint/test_source_rules.py::Rules.test_look_leftovers`: given a temporary tree holding `src/dink/ui/Looks.h`, the lint exits 1 and prints `source-rules: look-leftover: src/dink/ui/Looks.h:1` (the same for `test/dink/catalogue/LookBoard.cpp`); given three files matching `src/dink/assets/fonts/BeVietnamPro-*.ttf`, it prints `source-rules: font-weights: src/dink/assets/fonts:1`; with neither it exits 0. Run the Task check and see `dink-source-rules` fail on the real tree, then do items 1 and 2 and see it pass.

- [ ] **Step 6: Run the tests and commit**

Run: the Task check. Expected: PASS. Run the budget helper after `bash tools/dink/build`. Commit as `feat(dink): fix the look the owner picked`.

### Task 11: The approval record

**Files:**
- Create: `tools/dink/boards.py`, `docs/dink/boards/.gitattributes`, `docs/dink/boards/approvals.md`
- Modify: `tools/dink/boards`, `test/dink/CMakeLists.txt`
- Test: `tools/dink/tests/test_boards.py`

**Interfaces:**
- Consumes: C8 (`render`, `diff`, `list`), the `BoardRules` suite.
- Produces: C10 and the CTest `dink-boards-check`.

**Items:** 3
**Depends on:** Task 10
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 2 = 7

- [ ] **Step 1: Write the failing test**

Each test builds a temporary repository with a stub `dink-sim` (through `stubs.make_env`) whose `list`, `render` and `diff` are driven by fixture files, and runs `python tools/dink/boards.py` there. All fail today because `boards.py` does not exist.

- `tools/dink/tests/test_boards.py::Approve.test_writes_images_manifest_and_row`: given `--approve home --words "Looks right"`, `docs/dink/boards/home/` holds the rendered images, `manifest.sha256` lists each with its SHA-256 sorted by name, and `approvals.md` holds the row `| home | approved | <today> | "Looks right" | <sha256 of the manifest> | - |`.
- `Approve.test_refuses_a_failing_board`: given a record with a truncated label, exits 1 with `boards: home: 1 truncation or ergonomics failures` and creates nothing; given instead a record whose only fault is one 90x90 target with `key` false, the same line and nothing created; given two 104x104 targets of one layer 10 px apart, `boards: home: 2 truncation or ergonomics failures`; given a key target 60 px wide, `boards: home: 1 truncation or ergonomics failures`.
- `Approve.test_requires_words`: given `--approve home` without `--words`, exits 2.
- `Update.test_sets_pending_and_keeps_the_approval`: given an approved board and changed renders, `--update home` replaces the images and manifest, the row reads `pending` with the same Date and Words, and Commit holds the output of `git rev-parse HEAD`; a second `--update` keeps that Commit.
- `Check.test_passes_when_committed_equals_fresh`: exits 0 with an approved or a pending board whose images equal the fresh render.
- `Check.test_reports_each_failure`: one case per code of C10 (`pixels differ` with count and box and the two files under `build/dink/boards/diff/`, `missing`, `row-hash`, `image-hash`, `manifest` for an absent and for an unlisted image, `stale` for a row, a folder and an image), each exiting 1 with the line C10 gives.
- `Pending.test_last_approved_images_come_from_the_recorded_commit`: given a pending row whose Commit holds the approved images, `python tools/dink/boards.py --export-approved build/dink/boards/approved` writes that board's images as `git show <commit>:docs/dink/boards/<board>/<file>` gives them, and an approved board's images as committed; given a Commit that does not exist, it writes nothing for that board and prints `boards: <board>: approved images unavailable (commit <sha7> not found)`.
- `Approved.test_needs_every_board_approved`: exits 1 with `boards: library: no-row` when a catalogued board has no row, with `boards: home: pending` when a row is pending, and 0 when every board is approved and `--check` passes.

- [ ] **Step 2: Run the tests to verify they fail**

Run: `python -m unittest tools.dink.tests.test_boards -v`. Expected: FAIL, no module to run.

- [ ] **Step 3: Implement**

1. `boards.py` as C10 states. Pixel comparison goes through `dink-sim diff`; hashes use `hashlib`; the Markdown table is rewritten whole, rows sorted in the catalogue's order.
2. `docs/dink/boards/.gitattributes` holds `* text eol=lf` and `*.png binary`. `approvals.md` starts with the table header and no row.
3. `tools/dink/boards` passes `--check`, `--approve`, `--update` and `--approved` to `boards.py` after its build and render. Before the gallery call it runs `boards.py --export-approved build/dink/boards/approved` and gives that folder to `dink-sim gallery --approved`, so a pending state is shown beside the image last approved; a board whose approved images are unavailable is shown alone with that message on its page.
4. `test/dink/CMakeLists.txt` registers `dink-boards-check`: `bash tools/dink/boards --check --no-build` with `DINK_SIM` pointing at the `dink-sim` built in the test project.

- [ ] **Step 4: Run the tests to verify they pass**

Run: `python -m unittest tools.dink.tests.test_boards -v`, then the Task check. Expected: PASS; `dink-boards-check` passes with no row.

- [ ] **Step 5: Commit**

Commit as `feat(dink): add the board approval record`.

### Task 12: The Home board

**Files:**
- Modify: `src/dink/screens/Home.cpp`, `src/dink/screens/Home.h`, `test/dink/catalogue/HomeBoard.cpp`, `src/dink/ui/Strings.cpp`
- Create: `docs/dink/boards/home/` (by `--approve`)
- Test: `test/dink/HomeTest.cpp`

**Interfaces:**
- Consumes: Task 9's view, C9, C10.
- Produces: the approved board `home`.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 11
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/HomeTest.cpp::Home.BoardHoldsEveryState` (unit): the board `home` holds exactly the states `populated`, `first-use`, `nothing-in-progress`, `one-book`, `worst-case`, `loading`, `indexing`, `error`, `undo`, `battery-low`, `battery-charging`, `focus-continue`, `focus-tile`, `focus-tab`, `pressed-tile`, with the matrix bits `kEmpty` on `first-use` and `nothing-in-progress`, `kLoading` on `loading`, `kIndexing` on `indexing`, `kError` on `error`; fails today because only two states exist.
- `Home.LoadingHasNoLayoutShift` (integration): the recorded targets of `loading` equal those of `populated`.
- `Home.OneBookHidesTheReadingShelf` (unit): the `one-book` state records no shelf tile target for Reading.
- `Home.UndoToastRaisesUndo` (unit): a touch released on the toast's action in `undo` returns `Action::Undo`.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: FAIL on the missing states.

- [ ] **Step 3: Implement**

Add the states as the Home table of spec 3.8 describes them, with the copy it quotes ("No books yet", "Add books", "Open library", "Indexing 1,240 of 5,012", "Couldn't open [title]. The file is missing.", "Marked as finished", "Undo") in English and its Vietnamese entries. Focus and pressed states come from input scripts.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the Home board**

Follow C9 with the gate name `Home board` and the page `home.html`. On approval run `bash tools/dink/boards --approve home --words "<the owner's words>"`, then `bash tools/dink/boards --check` (expected exit 0), then the budget helper after `bash tools/dink/build`.

- [ ] **Step 6: Commit**

Commit the view, the catalogue, `docs/dink/boards/home/` and `approvals.md` as `feat(dink): add the approved Home board`.

### Task 13: The remaining components and the Components board

**Files:**
- Create: `src/dink/ui/components/BookRow.{h,cpp}`, `SegmentedFilter.{h,cpp}`, `Pager.{h,cpp}`, `Sheet.{h,cpp}`, `SliderRow.{h,cpp}`, `SettingRow.{h,cpp}`, `InlineProgress.{h,cpp}`, `HeaderBar.{h,cpp}`, `ConfirmDialog.{h,cpp}`, `SearchKeyboard.{h,cpp}`
- Modify: `test/dink/catalogue/ComponentsBoard.cpp`, `src/dink/ui/Strings.cpp`
- Create: `docs/dink/boards/components/` (by `--approve`)
- Test: `test/dink/ComponentsTest.cpp`

**Interfaces:**
- Consumes: C5, C6, the basics, `target()` and `keyTarget()` of Task 4, C9, C10.
- Produces: the ten components with their props structs (`BookRowProps`, `SegmentedFilterProps`, `PagerProps`, `SheetProps`, `SliderRowProps` with `scrubber`, `SettingRowProps` with `SettingKind { Value, Toggle, Stepper }`, `InlineProgressProps`, `HeaderBarProps`, `ConfirmDialogProps`, `SearchKeyboardProps`) and the approved board `components`.

**Items:** 2
**UI/UX:** UI-2
**Depends on:** Task 12
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 1 = 6

- [ ] **Step 1: Extend the test `test/dink/ComponentsTest.cpp::Components.BoardListsTheStatesOfSpecTable`**

- The table gains the ten components with the control states spec 3.5 lists: `book-row` (default, focus, pressed), `segmented-filter` (default, selected, focus, pressed), `pager` (default, focus, pressed, disabled-first, disabled-last), `sheet` (default), `slider-row` (default, focus, pressed-mid-drag, disabled), `setting-row` (default, focus, pressed, checked, disabled-at-limit), `inline-progress` (default, cancel-focus, cancel-pressed), `header-bar` (default, back-focus, back-pressed, action-focus, action-pressed), `confirm-dialog` (default, focus, pressed), `search-keyboard` (default, key-focus, key-pressed, field-with-text), and the page `basics` showing the four basics; `Components.SetIsSeventeen` asserts the board's states cover exactly seventeen component slugs plus `basics`; both fail today because the ten are absent.
- `Components.KeyboardKeysMeetTheException` (integration): the `search-keyboard-default` state records exactly forty targets with `key == true` in four rows of ten, each 104 px tall; in each row the ten hit areas tile x = 0 to 684 with no gap, the first and last 70 px wide and the others 68 px. Row by row the keys raise `Action::Key` with these values: the digits `1` to `9` then `0`; `q w e r t y u i o p`; `a s d f g h j k l` then Backspace (value 8); `z x c v b n m`, Space (value 32), `-`, and the Search key, which raises `Action::SubmitSearch` instead. No key's label is outside ASCII.
- `Components.PagerDisablesAtTheEnds` (unit): on page 1 of 5 the previous target raises nothing and the next raises `Action::PageNext`; on page 5 of 5 the reverse.
- `Components.ScrubberReportsDragPermille` (unit): given a touch held at 71 % of the scrubber's width, the raised event's `dragPermille` is 710 within 5.
- `Components.ConfirmDialogTargetsSitOnTheTopLayer` (unit): the dialog's two targets are recorded with a layer above the screen's.
- `Components.ListAndDialogDrawNoScrollTrack` (integration): a book row list and the confirm dialog leave every pixel 0 or 15 and record no scroll indicator.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing headers.

- [ ] **Step 3: Implement**

1. Each component follows spec 3.5's "Built on" column along 1-bit paths only: the slider row, setting row and confirm dialog draw their own disabled treatment and no scroll track.
2. `SearchKeyboard`: a QWERTY layout, four rows of ten keys as the test lists them, across the full 684 px outside the screen margin (68 px keys), declared through `keyTarget()`; the field shows a placeholder or its text.
3. Add the states to `ComponentsBoard.cpp` and the string ids the components use.
4. If a change here alters an approved Home image, run `bash tools/dink/boards --update home` in the same commit.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the Components board**

Follow C9 with the gate name `Components board` and the page `components.html` (and `home.html` when Home went pending). On approval run `bash tools/dink/boards --approve components [home] --words "<the owner's words>"`, then `--check`, then the budget helper after a build.

- [ ] **Step 6: Commit**

Commit as `feat(dink): add the approved Components board`.

### Task 14: The Library board

**Files:**
- Create: `src/dink/screens/Library.h`, `src/dink/screens/Library.cpp`, `test/dink/catalogue/LibraryBoard.cpp`, `docs/dink/boards/library/` (by `--approve`)
- Modify: `src/dink/ui/Strings.cpp`, `src/dink/ui/Actions.h`
- Test: `test/dink/LibraryTest.cpp`

**Interfaces:**
- Consumes: the components of Tasks 7 and 13, C6, C7, C9, C10, C11.
- Produces: `struct LibraryState`, `drawLibrary`, and the approved board `library`.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 13
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/LibraryTest.cpp::Library.BoardHoldsEveryState` (unit): the board `library` holds exactly `populated-list`, `populated-grid`, `filter-unread`, `filter-finished`, `filter-all`, `sort`, `folders`, `search-results`, `search-none`, `empty-first-use`, `empty-filtered`, `indexing`, `loading`, `worst-case`, `error`, `focus-row`, `focus-filter`, `pressed-row`, with `kPopulated` on the two populated states, `kEmpty` on the two empty states, and `kLoading`, `kWorstCase`, `kError`, `kIndexing` on the states of those names; fails today because the board does not exist.
- `Library.WorstCasePagesFiveThousandBooks` (integration): the `worst-case` record has `pager` set, shows page 1, and its page count equals 5,000 divided by the number of rows drawn, rounded up; every row target is at least 104 px tall.
- `Library.RowRaisesOpenBookAndLongPressRaisesSheet` (unit): a touch released on the first row returns `Action::OpenBook` with value 0; the same touch flagged as a long press returns `Action::OpenBookSheet`.
- `Library.SearchResultsShowTheFoldedMatch` (integration): the `search-results` state draws the text "Số Đỏ" inside a row's rectangle and the text "so do" inside the search field's rectangle.
- `Library.FilterRaisesItsIndex` (unit): a touch on the third filter segment returns `Action::SetFilter` with value 2.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing header.

- [ ] **Step 3: Implement**

The view and its states as the Library table of spec 3.8 describes them, with its quoted copy in both languages. The view shows the page it is given: `LibraryState` carries the visible rows, the page number and the page count, and does no filtering, sorting or searching of its own. The `indexing` state shows the status line on its own line above the pager and file names as titles. The `worst-case` state uses the 5,000-record fixtures.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the Library board**

Follow C9 with the gate name `Library board` and the page `library.html`, naming any board that went pending. On approval run `bash tools/dink/boards --approve library [pending boards] --words "<the owner's words>"`, then `--check`, then the budget helper after a build.

- [ ] **Step 6: Commit**

Commit as `feat(dink): add the approved Library board`.

### Task 15: The Reading page board

**Files:**
- Create: `src/dink/screens/ReadingPage.h`, `src/dink/screens/ReadingPage.cpp`, `tools/dink/simulator/StandInText.h`, `tools/dink/simulator/StandInText.cpp`, `test/dink/catalogue/ReadingPageBoard.cpp`, `test/dink/fixtures/prose-en.txt`, `test/dink/fixtures/prose-vi.txt`, `docs/dink/boards/reading-page/` (by `--approve`)
- Modify: `src/dink/ui/Strings.cpp`
- Test: `test/dink/ReadingPageTest.cpp`

**Interfaces:**
- Consumes: C5 (`readingText`), the status strip, inline progress, empty-state and icon basics, C7, C9, C10.
- Produces: `struct ReadingPageState` (`const ReadingLine* lines` and `lineCount` (C5), `textSizePx`, `marginPx`, `footer`, `bookmarked`, `image`, `chapterTitle`, `loading`, `error`), `drawReadingPage`, the stand-in justifier `bool dink::sim::layOut(FontBytes serif, const char* utf8, uint16_t textSizePx, Rect block, LaidOutPage* out)` with `struct LaidOutPage { std::string text; std::vector<ReadingWord> words; std::vector<ReadingLine> lines; }`, which owns the storage its lines point into, and the approved board `reading-page`.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 14
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 2 = 6

- [ ] **Step 1: Write the failing test**

- `test/dink/ReadingPageTest.cpp::ReadingPage.BoardHoldsEveryState` (unit): the board `reading-page` holds exactly `reading`, `footer-percent`, `footer-hidden`, `text-28`, `text-44`, `text-72`, `margin-24`, `margin-96`, `lang-en`, `lang-vi`, `chapter-start`, `image`, `bookmarked`, `worst-case`, `loading`, `error`, every one flagged `landscape` and `kStandInText`, with `kPopulated` on `reading`, `kWorstCase` on `worst-case`, `kLoading` and `kError` on the states of those names, and matrix notes `kEmpty` deferred to E6 and `kIndexing` none (UX-7); fails today because the board does not exist.
- `ReadingPage.TextStaysInsideTheMargins` (integration): for `margin-24` and `margin-96`, in portrait and landscape, the recorded text rectangle is inset from the screen by exactly the margin on the left and right.
- `ReadingPage.JustifierIsIntegerAndStable` (unit): `layOut` of the Vietnamese fixture at 44 px into a 588 px wide block gives the same words, positions and line breaks on two calls; on every line but a paragraph's last, the first word's `x` is the block's left edge and the last word's `x` plus its measured advance is within one pixel of the block's right edge; no word ends beyond that edge; and no `float` or `double` appears in `StandInText.cpp` (the source rules of Task 2 cover it).
- `ReadingPage.PageHasNoTargets` (unit): the `reading` state records no interactive target.
- `ReadingPage.LoadingOffersCancel` (unit): a touch on Cancel in `loading` returns `Action::CancelOpen`.
- `ReadingPage.LandscapeIs1216By684` (integration): every state's landscape image is 1216x684 in both themes.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing header.

- [ ] **Step 3: Implement**

1. The view draws the lines it is given through `readingText`, the footer as the status strip's footer variant, and the bookmark mark as an icon; it does no text layout. The stand-in justifier lives in the simulator, measures each word with `FtFont` at the text size, breaks lines greedily on spaces, spreads each full line's slack over its word gaps in whole pixels from left to right, uses integer arithmetic only, and fills `ReadingPageState::lines` for the board states from the two committed public-domain prose fixtures.
2. The `worst-case` state is a Vietnamese page at 72 px text and 96 px margins. `key focus` and `pressed` have no state: the page has no focusable element.
3. Every `reading-page` state carries `kStandInText`, so the gallery of Task 8 labels its text block as stand-in text.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the Reading page board**

Follow C9 with the gate name `Reading page board` and the page `reading-page.html`. On approval run `bash tools/dink/boards --approve reading-page [pending boards] --words "<the owner's words>"`, then `--check`, then the budget helper after a build.

- [ ] **Step 6: Commit**

Commit as `feat(dink): add the approved Reading page board`.

### Task 16: The Reader chrome board

**Files:**
- Create: `src/dink/screens/ReaderChrome.h`, `src/dink/screens/ReaderChrome.cpp`, `test/dink/catalogue/ReaderChromeBoard.cpp`, `docs/dink/boards/reader-chrome/` (by `--approve`)
- Modify: `src/dink/ui/Strings.cpp`, `src/dink/ui/Actions.h`
- Test: `test/dink/ReaderChromeTest.cpp`

**Interfaces:**
- Consumes: the header bar, slider row (scrubber), button and label basics, `drawReadingPage`, C7, C9, C10.
- Produces: `struct ReaderChromeState`, `drawReaderChrome`, and the approved board `reader-chrome`.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 15
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/ReaderChromeTest.cpp::ReaderChrome.BoardHoldsEveryState` (unit): the board holds exactly `shown`, `long-title`, `bookmarked`, `scrubbing`, `no-chapters`, `focus-back`, `focus-scrubber`, `focus-text`, `pressed-contents`, with `kPopulated` on `shown`, `kWorstCase` on `long-title`, `kEmpty` on `no-chapters`, and notes `kLoading`, `kError` and `kIndexing` none with the reasons of spec 3.8's matrix; fails today because the board does not exist.
- `ReaderChrome.BarsRaiseTheirActions` (unit): touches on Back, Bookmark, Find, Contents, Text, Light and More return `Action::Back`, `ToggleBookmark`, `FindInBook`, `OpenContents`, `OpenTextSheet`, `OpenLight`, `OpenMore`.
- `ReaderChrome.LongTitleKeepsActionSizes` (integration): the action targets of `long-title` equal those of `shown`.
- `ReaderChrome.ScrubbingShowsItsTarget` (integration): the `scrubbing` state draws the text "Ch. 9 · 71%".
- `ReaderChrome.PageStaysBehind` (integration): the pixels between the two bars equal those of the `reading` state of `reading-page` in the same rectangle.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing header.

- [ ] **Step 3: Implement**

The view draws the top and bottom bars over a page drawn by `drawReadingPage`, as the Reader chrome table of spec 3.8 describes, with targets on the chrome's layer.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the Reader chrome board**

Follow C9 with the gate name `Reader chrome board` and the page `reader-chrome.html`. On approval run `bash tools/dink/boards --approve reader-chrome [pending boards] --words "<the owner's words>"`, then `--check`, then the budget helper after a build.

- [ ] **Step 6: Commit**

Commit as `feat(dink): add the approved Reader chrome board`.

### Task 17: The Text sheet board

**Files:**
- Create: `src/dink/screens/TextSheet.h`, `src/dink/screens/TextSheet.cpp`, `test/dink/catalogue/TextSheetBoard.cpp`, `docs/dink/boards/text-sheet/` (by `--approve`)
- Modify: `src/dink/ui/Strings.cpp`, `src/dink/ui/Actions.h`
- Test: `test/dink/TextSheetTest.cpp`

**Interfaces:**
- Consumes: the sheet, setting row, pager, inline progress, `drawReadingPage`, C7, C9, C10.
- Produces: `struct TextSheetState`, `drawTextSheet`, and the approved board `text-sheet`.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 16
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/TextSheetTest.cpp::TextSheet.BoardHoldsEveryState` (unit): the board holds exactly `open`, `limit-min`, `limit-max`, `worst-case`, `applying`, `focus-size`, `pressed-font`, with `kPopulated` on `open`, `kWorstCase` on `worst-case`, `kLoading` on `applying`, and notes `kEmpty` none, `kError` deferred to E6, `kIndexing` none; fails today because the board does not exist.
- `TextSheet.SizeStepperStopsAtTheLimits` (unit): in `limit-min` (28 px) the decrease target raises nothing and increase raises `Action::TextSizeUp`; in `limit-max` (72 px) the reverse.
- `TextSheet.WorstCasePagesTwelveFonts` (integration): the `worst-case` record has `pager` set inside the sheet and no font name label is recorded as truncated (font names are data and may be ellipsised).
- `TextSheet.PageStaysVisibleAboveTheSheet` (integration): the rows above the sheet's top edge equal the `reading` page's pixels.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing header.

- [ ] **Step 3: Implement**

The sheet and its states as the Text sheet table of spec 3.8 describes: font, size, line spacing, margins, alignment and Only this book, over a page drawn by `drawReadingPage`.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the Text sheet board**

Follow C9 with the gate name `Text sheet board` and the page `text-sheet.html`. On approval run `bash tools/dink/boards --approve text-sheet [pending boards] --words "<the owner's words>"`, then `--check`, then the budget helper after a build.

- [ ] **Step 6: Commit**

Commit as `feat(dink): add the approved Text sheet board`.

### Task 18: The Quick panel board

**Files:**
- Create: `src/dink/screens/QuickPanel.h`, `src/dink/screens/QuickPanel.cpp`, `test/dink/catalogue/QuickPanelBoard.cpp`, `docs/dink/boards/quick-panel/` (by `--approve`)
- Modify: `src/dink/ui/Strings.cpp`, `src/dink/ui/Actions.h`
- Test: `test/dink/QuickPanelTest.cpp`

**Interfaces:**
- Consumes: the sheet, slider row, toggle button, toast, `drawHome`, `drawReadingPage`, C7, C9, C10.
- Produces: `struct QuickPanelState`, `drawQuickPanel`, and the approved board `quick-panel`.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 17
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/QuickPanelTest.cpp::QuickPanel.BoardHoldsEveryState` (unit): the board holds exactly `open-home`, `open-reading`, `sliders-min`, `sliders-mid`, `sliders-max`, `light-off`, `wifi-off`, `wifi-connecting`, `wifi-on`, `night-off`, `night-on`, `refresh-pressed`, `error`, `worst-case`, `focus-slider`, `focus-toggle`, with `kPopulated` on the two open states, `kLoading` on `wifi-connecting`, `kError` on `error`, `kWorstCase` on `worst-case`, `kOffline` on `wifi-off`, and notes `kEmpty` and `kIndexing` none; fails today because the board does not exist.
- `QuickPanel.ControlsRaiseTheirActions` (unit): touches on Wi-Fi, Night, Refresh, Transfer and Sleep return `Action::ToggleWifi`, `ToggleNight`, `RefreshScreen`, `OpenTransfer`, `Sleep`; a drag on the brightness slider returns `Action::SetBrightness` with a `dragPermille`.
- `QuickPanel.WorstCaseCutsTheNetworkNameNotTheLabel` (integration): the `worst-case` state shows the toast with a 32-character network name ellipsised and records no truncated fixed label.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing header.

- [ ] **Step 3: Implement**

The panel and its states as the Quick panel table of spec 3.8 describes, drawn over Home and over the reading page, with the clock as a label the state supplies as text.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the Quick panel board**

Follow C9 with the gate name `Quick panel board` and the page `quick-panel.html`. On approval run `bash tools/dink/boards --approve quick-panel [pending boards] --words "<the owner's words>"`, then `--check`, then the budget helper after a build.

- [ ] **Step 6: Commit**

Commit as `feat(dink): add the approved Quick panel board`.

### Task 19: The Book sheet board

**Files:**
- Create: `src/dink/screens/BookSheet.h`, `src/dink/screens/BookSheet.cpp`, `test/dink/catalogue/BookSheetBoard.cpp`, `docs/dink/boards/book-sheet/` (by `--approve`)
- Modify: `src/dink/ui/Strings.cpp`, `src/dink/ui/Actions.h`
- Test: `test/dink/BookSheetTest.cpp`

**Interfaces:**
- Consumes: the sheet, cover tile, button, confirm dialog, label basics, `drawLibrary`, C7, C9, C10, C11.
- Produces: `struct BookSheetState`, `drawBookSheet`, and the approved board `book-sheet`.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 18
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/BookSheetTest.cpp::BookSheet.BoardHoldsEveryState` (unit): the board holds exactly `in-progress`, `unread`, `finished`, `details`, `delete`, `worst-case`, `focus-first`, `pressed-action`, with `kPopulated` on `in-progress`, `kWorstCase | kLoading | kIndexing` on `worst-case`, and notes `kEmpty` none and `kError` deferred to E5; fails today because the board does not exist.
- `BookSheet.ActionsThatDoNotApplyAreLeftOut` (unit): `unread` records no target for `Action::RemoveFromReading` and has `Action::StartBook` in place of `ContinueReading`; `finished` records no target for `Action::MarkFinished`; no state records a disabled action.
- `BookSheet.DeleteAsksOnce` (unit): in `delete`, a touch on Delete book returns `Action::ConfirmDelete` and on Keep book returns `Action::Dismiss`, both on the dialog's layer.
- `BookSheet.WorstCaseUsesThreeLines` (integration): the 120-character title's label occupies exactly three lines, and the state draws the text "Not started".

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing header.

- [ ] **Step 3: Implement**

The sheet and its states as the Book sheet table of spec 3.8 describes, with its quoted copy ("Delete [title]? The file is removed from the card.", "Delete book", "Keep book") in both languages, over the Library.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the Book sheet board**

Follow C9 with the gate name `Book sheet board` and the page `book-sheet.html`. On approval run `bash tools/dink/boards --approve book-sheet [pending boards] --words "<the owner's words>"`, then `--check`, then the budget helper after a build.

- [ ] **Step 6: Commit**

Commit as `feat(dink): add the approved Book sheet board`.

### Task 20: The Settings board

**Files:**
- Create: `src/dink/screens/Settings.h`, `src/dink/screens/Settings.cpp`, `test/dink/catalogue/SettingsBoard.cpp`, `docs/dink/boards/settings/` (by `--approve`)
- Modify: `src/dink/ui/Strings.cpp`, `src/dink/ui/Actions.h`
- Test: `test/dink/SettingsTest.cpp`

**Interfaces:**
- Consumes: the setting row, header bar, tab bar, sheet, pager, C7, C9, C10.
- Produces: `struct SettingsState`, `drawSettings`, and the approved board `settings`.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 19
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/SettingsTest.cpp::Settings.BoardHoldsEveryState` (unit): the board holds exactly `groups`, `page-reading`, `page-display`, `page-controls`, `page-library`, `page-network`, `page-device`, `changing-choice`, `changing-toggle`, `changing-stepper`, `worst-case`, `focus-group`, `focus-row`, `pressed-row`, with `kPopulated` on `groups` and the six page states, `kWorstCase` on `worst-case`, and notes `kLoading` and `kEmpty` none, `kError` deferred with the epic text `each row's epic`, `kIndexing` none; fails today because the board does not exist.
- `Settings.GroupsAreSix` (unit): the `groups` state records six row targets, each raising `Action::OpenSettingsGroup` with values 0 to 5.
- `Settings.WorstCaseCutsTheValueNeverTheLabel` (integration): in `worst-case`, with the longest Vietnamese labels and a 32-character network name as a value, no fixed label is recorded as truncated and the value is ellipsised.
- `Settings.LongGroupPages` (integration): a group page with more rows than fit records `pager` and no scroll indicator.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing header.

- [ ] **Step 3: Implement**

The view and its states as the Settings table of spec 3.8 lists them, with the rows of each group as that table's draft and their Vietnamese entries. The view is data-driven: `SettingsState` carries the rows of the page shown.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the Settings board**

Follow C9 with the gate name `Settings board` and the page `settings.html`; the owner settles the rows here. Rows the owner changes are written back into spec 3.8's Settings table in the approval commit. On approval run `bash tools/dink/boards --approve settings [pending boards] --words "<the owner's words>"`, then `--check`, then the budget helper after a build.

- [ ] **Step 6: Commit**

Commit as `feat(dink): add the approved Settings board`.

### Task 21: The system screen boards

**Files:**
- Create: `src/dink/screens/FirstRunSetup.{h,cpp}`, `SleepScreen.{h,cpp}`, `NoSdCard.{h,cpp}`, `LowBattery.{h,cpp}`, `CrashReport.{h,cpp}`, `FirmwareUpdate.{h,cpp}`, `test/dink/catalogue/SystemBoards.cpp`, six folders under `docs/dink/boards/` (by `--approve`)
- Modify: `src/dink/ui/Strings.cpp`, `src/dink/ui/Actions.h`
- Test: `test/dink/SystemScreensTest.cpp`

**Interfaces:**
- Consumes: the button, empty-state, inline progress, cover tile, setting row, basics, C7, C9, C10, C11.
- Produces: six state structs and views (`drawFirstRunSetup`, `drawSleepScreen`, `drawNoSdCard`, `drawLowBattery`, `drawCrashReport`, `drawFirmwareUpdate`) and the six approved boards.

**Items:** 3
**UI/UX:** UI-12, UX-12
**Depends on:** Task 20
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: Write the failing test**

- `test/dink/SystemScreensTest.cpp::System.BoardsHoldEveryState` (unit): `first-run-setup` holds exactly `language`, `font`, `tap-zones`, `last-step`, `focus`; `sleep-screen` holds `cover`, `chosen-image`, `placeholder`, `long-title`, `no-book`, `low-battery`; `no-sd-card` holds `no-card`, `unreadable`; `low-battery` holds `too-low`, `charging`; `crash-report` holds `restarted`, `boot-loop`; `firmware-update` holds `found`, `installing`, `updated`, `failed`, `invalid`. Every state of the four fixed-copy boards carries `kPopulated`; `sleep-screen` carries `kPopulated` on `cover`, `kWorstCase` on `long-title`, `kLoading` on `placeholder`, `kEmpty` on `no-book`; `firmware-update` carries `kPopulated` on `found`, `kLoading` on `installing`, `kError` on `failed` and `invalid`; the notes follow spec 3.8's matrix; fails today because the boards do not exist.
- `System.SetupStepsRaiseBackAndNext` (unit): in `font`, touches on Back and Next return `Action::SetupBack` and `Action::SetupNext`; in `last-step` the primary button returns `Action::SetupFinish`.
- `System.SleepScreenHasNoTargets` (unit): no `sleep-screen` state records a target.
- `System.NoCardOffersTryAgainAndPowerOff` (unit): touches return `Action::RetryCard` and `Action::PowerOff`.
- `System.UpdateInstallingHasNoTargets` (unit): `installing` records no target and draws the text "Do not power off".
- `System.TapZoneDiagramUsesBasicsOnly` (integration): the `tap-zones` state records no image rectangle and every pixel is 0 or 15.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: build failure on the missing headers.

- [ ] **Step 3: Implement**

The six views and their states as the System screens table of spec 3.8 describes, with its quoted copy in both languages. The tap-zone diagram is built from rules and labels. The Sleep screen's `long-title` state uses the 120-character title with no cover.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check. Expected: PASS.

- [ ] **Step 5: Owner gate — the system screen boards**

Follow C9 with the gate name `system screen boards` and the six pages. On approval run `bash tools/dink/boards --approve first-run-setup sleep-screen no-sd-card low-battery crash-report firmware-update [pending boards] --words "<the owner's words>"`, then `--check`, then the budget helper after a build. Boards the owner approves separately are approved in separate calls, each with the words said for it.

- [ ] **Step 6: Commit**

Commit as `feat(dink): add the approved system screen boards`.

### Task 22: The window

**Files:**
- Create: `tools/dink/simulator/Window.h`, `tools/dink/simulator/Window.cpp`, `tools/dink/simulator/WindowInput.h`, `tools/dink/simulator/WindowInput.cpp`, `tools/dink/sim`
- Modify: `tools/dink/simulator/CMakeLists.txt`, `tools/dink/simulator/main.cpp`, `tools/dink/setup`
- Test: `tools/dink/tests/test_setup.py`, `test/dink/WindowInputTest.cpp`

**Interfaces:**
- Consumes: C8, the runner's `render`, the catalogue.
- Produces: `dink-sim window`, `tools/dink/sim`, the SDL2 item of `tools/dink/setup` (`setup: sdl2 <version> ok`), and, in `tools/dink/simulator/WindowInput.h` and `.cpp`, which include no SDL header so they are testable without SDL2: `enum class SimKey : uint8_t { Up, PageUp, Down, PageDown, Left, Right, Enter, Space, Escape, Power }`, `fui::InputSnapshot keySnapshot(SimKey, bool held500ms)` and `fui::InputSnapshot mouseSnapshot(MouseEvent kind, int windowX, int windowY, int scaleDivisor, bool held500ms)` with `enum class MouseEvent : uint8_t { Press, Move, Release }`.

**Items:** 1
**Depends on:** Task 21
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 2 = 6

- [ ] **Step 1: Write the failing test**

- `test/dink/WindowInputTest.cpp::WindowInput.KeysMapToDeviceInput` (unit): `keySnapshot` of `Up` and of `PageUp` sets only `prev`; `Down` and `PageDown` set only `next`; `Left` sets `focusPrev` and `Right` sets `focusNext`; `Enter` and `Space` set `confirm`; `Escape` sets `back`; `Power` sets no field; with `held500ms` the snapshot also has `longPress`; fails today because `keySnapshot` does not exist.
- `WindowInput.MouseMapsToTouchInLogicalPixels` (unit): given scale divisor 2, `mouseSnapshot(Release, 100, 200, 2, false)` has `touchReleased` with `touchX == 200` and `touchY == 400` and no `longPress`; the same release with `held500ms` also has `longPress`; `Press` sets `touchPressed` and `touchHeld`, and `Move` sets `touchHeld` only.
- `WindowInput.PressOnAShelfTileShowsItsHighlight` (integration): given the `home` board's `populated` state and the snapshot of a mouse press at the centre of the first Reading shelf tile, the runner's image differs from the unpressed image inside that tile's rectangle and nowhere outside it grown by the stroke token; given three `Right` keys, the focused target (the one whose `stateFor` holds `fui::StateFocused`) is the third in Home's focus order.
- `WindowInput.WithoutSdlTheCommandExitsTwo` (integration, registered only when the build has no SDL2): `dink-sim window home` exits 2 and prints `dink-sim: built without SDL2; run tools/dink/setup`.
- `tools/dink/tests/test_setup.py::Setup.test_sdl2_is_verified_on_windows` (unit): given the CMake probe stub reporting `DINK_SDL2=2.30.9`, `setup --check` on platform `windows` prints `setup: sdl2 2.30.9 ok`; given no such line it prints `setup: sdl2 missing — expected found by CMake find_package(SDL2)` and exits 1; on platform `linux` a missing SDL2 prints nothing and does not fail; `test_sdl2_package_is_installed`: the pacman call lists `mingw-w64-ucrt-x86_64-SDL2`; all fail today because setup knows no SDL2.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check and `python -m unittest tools.dink.tests.test_setup -v`. Expected: FAIL as described.

- [ ] **Step 3: Implement**

1. `tools/dink/setup`: add `mingw-w64-ucrt-x86_64-SDL2` to the pacman package list, add `find_package(SDL2 QUIET)` with a `DINK_SDL2=` status line to `cmake_probe`, and verify it on Windows only, requiring major version 2 and no exact version.
2. `Window.cpp` is the only file that includes SDL headers and is compiled only when `find_package(SDL2)` succeeds, which defines `DINK_HAVE_SDL2`. It shows the frame at device pixels, scaled down by a whole-pixel factor when the display is shorter than 1216 px, redraws after each input event through the runner with the event's `InputSnapshot`, and prints each raised action as `action: <name> <value>`. Keys: `[` and `]` previous and next state, T theme, L language, S save a PNG to `build/dink/boards/`; P is the power key and prints `key: power`, since no view takes it. `Window.cpp` only translates SDL events into `SimKey` and `MouseEvent` values.
3. `tools/dink/sim`: source `env.sh`, build into `build/dink/sim`, then exec `dink-sim window "$@"`, or `dink-sim list` for `--list`.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check and `python -m unittest tools.dink.tests.test_setup -v`, then `bash tools/dink/setup` on this machine. Expected: PASS and `setup: sdl2 2.<x> ok`.

- [ ] **Step 5: See it work, then commit**

Start `bash tools/dink/sim home` as a tracked background process, take a screenshot of the window, confirm in one sentence that it shows Home at 684x1216, and kill the process tree. Commit as `feat(dink): add the simulator window`.

### Task 23: The state matrix and the Copy page

**Files:**
- Modify: `tools/dink/simulator/Gallery.cpp`, `test/dink/catalogue/Catalogue.cpp`
- Test: `test/dink/CompletenessTest.cpp`, `test/dink/GalleryTest.cpp`

**Interfaces:**
- Consumes: every board of Tasks 12 to 21, C7, the gallery of Task 8.
- Produces: the gallery's `matrix.html` and `copy.html`, and the completeness tests.

**Items:** 3
**UI/UX:** UX-12
**Depends on:** Task 22
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 0 = 4

- [ ] **Step 1: Write the failing test**

- `test/dink/CompletenessTest.cpp::Completeness.EveryCatalogueStateIsAnswered` (unit): for each of the fourteen screen boards C7 names (a board the catalogue lacks fails the test) and each of the six states loading, empty, populated, worst case, error and indexing, either a state carries the bit or a matrix note records none or deferred with a non-empty reason, and a deferred note has a non-empty `epic` text (`E5`, `E6`, or `each row's epic` on Settings); offline, no SD card and low battery are answered by the global notes `kGlobalNotes` except `quick-panel`, whose `wifi-off` carries `kOffline`; fails today because `kGlobalNotes` does not exist.
- `Completeness.VietnameseImagesFollowTheMatrix` (integration): after a render, every state whose matrix holds `kPopulated` or `kWorstCase` has `.vi.png` images in both themes, and no other state has one; every state has a Vietnamese record.
- `Completeness.EveryStateHasBothThemes` (integration): every state has `.light.en.png` and `.night.en.png` at 684x1216, and every `reading-page` state also has both at 1216x684. It sweeps the real catalogue after a full render, which `Runner.RenderWritesNamedFiles` (the probe board only) does not.
- `Completeness.WorstCaseStatesUseTheDataset` (integration): every state carrying `kWorstCase` on a board that shows book data (`home`, `library`, `book-sheet`, `sleep-screen`) renders without error from the fixtures, and the Library worst case draws the missing-glyph box for the title holding U+4E2D.
- `test/dink/GalleryTest.cpp::Gallery.MatrixAndCopyPages` (integration): `matrix.html` holds one row per screen board and one cell per catalogue state, each cell naming its states or reading "none" or "deferred" with the reason; `copy.html` holds one row per `StringId` with its English text, its Vietnamese text and the states that use it; fails today because the pages do not exist.

- [ ] **Step 2: Run the tests to verify they fail**

Run: the Task check. Expected: FAIL on the missing notes and pages.

- [ ] **Step 3: Implement**

1. Add `kGlobalNotes` to the catalogue with the three reasons of spec 3.8, and complete each board's notes so the matrix of spec 3.8 is answered cell by cell.
2. The gallery reads which `StringId`s each state used from the `labels` of its records (C5) and writes `matrix.html` and `copy.html` and links both from `index.html`.
3. No board image may change in this task: `bash tools/dink/boards --check` must exit 0.

- [ ] **Step 4: Run the tests to verify they pass**

Run: the Task check, then `bash tools/dink/boards --check`. Expected: PASS and exit 0.

- [ ] **Step 5: Commit**

Commit as `feat(dink): add the state matrix and copy pages`.

### Task 24: Documents, CI and the closing gate

**Files:**
- Create: `docs/dink/design-system.md`
- Modify: `docs/dink/development.md`, `docs/dforge/gates.md`, `docs/dforge/ui-ux/profile.md`, `.github/workflows/dink-ci.yml`
- Test: `tools/dink/tests/test_e1_closing.py`

**Interfaces:**
- Consumes: every earlier task.
- Produces: the boards gate, the documents, and the epic's closing proof.

**Items:** 1, 2, 3
**Depends on:** Task 23
**Evaluation:** files 2 - spec 2 - coupling 1 - risk 1 = 6

- [ ] **Step 1: Write the failing test**

- `tools/dink/tests/test_e1_closing.py::Closing.test_gates_declare_the_boards_gate` (unit): `docs/dforge/gates.md` holds a third gate whose `Command` is `bash tools/dink/boards --approved`, whose `Applies` line names `src/dink/`, `lib/Dink*/`, `test/dink/`, `tools/dink/simulator/`, `docs/dink/boards/` and a change of the `freeink-sdk` commit, and which has no `Tier` line; fails today because the gate is absent.
- `Closing.test_ci_uploads_boards_on_failure` (unit): the `check` job of `dink-ci.yml` has a step guarded by `if: failure()` that uploads `build/dink/boards`; fails today because no such step exists.
- `Closing.test_fonts_folder_holds_only_what_roles_name` (unit): `src/dink/assets/fonts/` holds exactly the files of C4 after Task 10: three TTF files, of which at most two are named `BeVietnamPro-*.ttf`, and the two OFL texts; the provenance record is `src/dink/assets/FONT-SOURCES.md`, outside the folder.
- `Closing.test_token_change_is_caught` (integration, opt-in through `DINK_ACCEPTANCE_BUILT=1`): in a scratch copy of the tree with `kScreenMargin` changed, `bash tools/dink/boards --check` exits 1 and names boards and states with pixel counts; after `--update` for those boards `--check` exits 0, their rows read `pending` with Date, Words and Commit kept, and `--approved` exits 1 naming them.

- [ ] **Step 2: Run the tests to verify they fail**

Run: `python -m unittest tools.dink.tests.test_e1_closing -v`. Expected: FAIL on each missing item.

- [ ] **Step 3: Implement**

1. `docs/dforge/gates.md`: add `## 3. Boards` with `Command: bash tools/dink/boards --approved`, `Green: exit 0`, `Evidence: exit`, the `Applies` line of Step 1, and a `Why` line: a screen or state changed after its board was approved must be seen by the owner before it merges.
2. `dink-ci.yml`: add the upload step to the `check` job, beside the existing log upload.
3. `docs/dink/development.md`: sections for `tools/dink/boards` and `tools/dink/sim` with their flags and green criteria (`boards --check` exit 0; `boards --approved` exit 0).
4. `docs/dink/design-system.md`: the tokens, the seventeen components and four basics, how a view declares targets and strings, and how to add a screen with its board and get it approved.
5. `docs/dforge/ui-ux/profile.md`: update the Harness and UI test runner lines.

- [ ] **Step 4: Run the closing proof**

Run, in this order: `DINK_ACCEPTANCE_BUILT=1 python -m unittest tools.dink.tests.test_e1_closing -v`; `bash tools/dink/boards --approved`; `bash tools/dink/check`; `bash tools/dink/build` and the budget helper; `python tools/dink/hooks-audit`; `git submodule status freeink-sdk`.
Expected: the tests pass with none skipped; `--approved` exits 0; `check` prints six `ok` lines; the budget prints `ok`; the audit prints `hooks-audit: ok (3 hooks, ...)`; the SDK commit is `4af0c3c`. If `--approved` names a pending board, run the owner gate of C9 for those boards before going on. Then read `docs/dforge/ui-ux/profile.md` and confirm in one sentence that its Harness line names `tools/dink/sim` and its UI test runner line holds `bash tools/dink/boards --check`.

- [ ] **Step 5: Commit**

Commit as `docs(dink): document the design system and gate`.

- [ ] **Step 6: Prove the finished branch on Linux**

Push the work branch (10-minute bound), start the workflow with `gh workflow run dink-ci.yml --ref <branch>` and watch it with `gh run watch` (45-minute bound).
Expected: the `check` and `build` jobs pass, which proves A1, A4 and A25 on `ubuntu-latest`. If `dink-boards-check` reports differing pixels there while it passes on Windows, pixel identity across platforms does not hold for a board: download the uploaded `build/dink/boards` artifact, stop the run and ask the owner, quoting the spec's fallback.
