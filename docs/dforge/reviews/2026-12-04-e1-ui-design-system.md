# Review record: 2026-12-04-e1-ui-design-system

Plan: docs/dforge/plans/2026-12-04-e1-ui-design-system.md
Retained: 2026-12-07

Review depth: full (spec)
Acceptance QA: complete — 27 pass, 0 fail, 0 flaky, 1 cannot-test, 5 demo
final review lens security — 0 Critical, 0 Important, 6 Minor; fixed 5, rejected 0
final review lens ui-ux — 0 Critical, 3 Important, 7 Minor; fixed 1, rejected 9
final review lens silent-failures — 0 Critical, 2 Important, 8 Minor; fixed 9, rejected 1
final review lens test-quality — 0 Critical, 2 Important, 8 Minor; fixed 9, rejected 2
final review lens code-quality — 0 Critical, 0 Important, 10 Minor; fixed 9, rejected 1; parts lang-bash=0,lang-python=3,type-design=3,docs-comments=4
Test ratio: 12279 test / 10323 code lines (a2ce531..82f1a06)
Final review: clean (commits a2ce531..82f1a06, 2 parked)

## Amendments

## A1 — Header
Reason: a literal reading of C1 puts `dink-sim`'s `main()` into the library that every GoogleTest binary links.
Cost if wrong: none; the clarification only states what a careful implementer would do.
### Old
````text
**C1. Host build layout.** `tools/dink/simulator/CMakeLists.txt` is a CMake project (`cmake_minimum_required(VERSION 3.16)`) defining the static library `dink_sim_core` and, from Task 5, the executable `dink-sim`. `dink_sim_core` holds every `.cpp` under `src/dink/`, the simulator sources, `test/dink/catalogue/*.cpp`, `test/dink/dataset/*.cpp`, `freeink-sdk/libs/ui/FreeInkUI/src/FreeInkUI.cpp`, `freeink-sdk/libs/font/FreeInkFont/src/FtFont.cpp`, `FontAlloc.c`, the seventeen wrappers `freeink-sdk/libs/font/FreeInkFont/src/freetype/ft_*.c`, and `lib/miniz/third_party/miniz.c` compiled directly (never through `lib/miniz/src/MinizConfig.h`). `test/dink/CMakeLists.txt` is a second project that does `add_subdirectory(<repo>/tools/dink/simulator dink-sim)`, fetches GoogleTest `v1.17.0` as `test/CMakeLists.txt` does, links each test executable to `dink_sim_core` and `GTest::gtest_main`, and registers it with `gtest_discover_tests`. Build directories: `build/dink/sim` for the two scripts, `build/dink/test-dink` for the `host-tests` step and the Task check. The compile definition `DINK_REPO_ROOT` holds the repository root with forward slashes.
````
### New
````text
**C1. Host build layout.** `tools/dink/simulator/CMakeLists.txt` is a CMake project (`cmake_minimum_required(VERSION 3.16)`) defining the static library `dink_sim_core` and, from Task 5, the executable `dink-sim`. `dink_sim_core` holds every `.cpp` under `src/dink/`, the simulator sources except `main.cpp` and `Window.cpp` (both compiled into the `dink-sim` executable only, `Window.cpp` only when SDL2 is found, Task 22), `test/dink/catalogue/*.cpp`, `test/dink/dataset/*.cpp`, `freeink-sdk/libs/ui/FreeInkUI/src/FreeInkUI.cpp`, `freeink-sdk/libs/font/FreeInkFont/src/FtFont.cpp`, `FontAlloc.c`, the seventeen wrappers `freeink-sdk/libs/font/FreeInkFont/src/freetype/ft_*.c`, and `lib/miniz/third_party/miniz.c` compiled directly (never through `lib/miniz/src/MinizConfig.h`). `test/dink/CMakeLists.txt` is a second project that does `add_subdirectory(<repo>/tools/dink/simulator dink-sim)`, fetches GoogleTest `v1.17.0` as `test/CMakeLists.txt` does, links each test executable to `dink_sim_core` and `GTest::gtest_main`, and registers it with `gtest_discover_tests`. Build directories: `build/dink/sim` for the two scripts, `build/dink/test-dink` for the `host-tests` step and the Task check. The compile definition `DINK_REPO_ROOT` holds the repository root with forward slashes.
````

## A2 — Task 11
Reason: spec 3.9 gives `docs/dink/boards/.gitattributes` the fixture format's `binary` line as well as `*.png binary`.
Cost if wrong: one unused line in a gitattributes file.
### Old
````text
2. `docs/dink/boards/.gitattributes` holds `* text eol=lf` and `*.png binary`. `approvals.md` starts with the table header and no row.
````
### New
````text
2. `docs/dink/boards/.gitattributes` holds `* text eol=lf`, `*.png binary` and `*.g4 binary` (spec 3.9 gives this folder and `test/dink/` the same lines). `approvals.md` starts with the table header and no row.
````

## A3 — Task 2
Reason: the `primitive` rule must not flag the basics, one of which is also named `image`.
Cost if wrong: one extra lint test case.
### Old
````text
- `test/dink/lint/test_source_rules.py::Rules.test_forbidden_constructs` (unit): one case each, exit 1 with the code shown: `#include <Arduino.h>` (`include`), `#include "esp_log.h"` (`include`), `float x;` under `src/dink/ui/` (`float`), `double y;` in a file under `tools/dink/simulator/` whose name is not `Window.cpp` (`float`), `#define FREEINK_UI_GRAY16 1` (`gray16-define`), a namespace-scope `std::string g;` (`dynamic-init`), `#include <chrono>` or a call of `millis(` under `src/dink/` (`clock`), and a file under `src/dink/screens/` calling `canvas.target().fill(` (`primitive`); each fails today because the lint does not exist.
````
### New
````text
- `test/dink/lint/test_source_rules.py::Rules.test_forbidden_constructs` (unit): one case each, exit 1 with the code shown: `#include <Arduino.h>` (`include`), `#include "esp_log.h"` (`include`), `float x;` under `src/dink/ui/` (`float`), `double y;` in a file under `tools/dink/simulator/` whose name is not `Window.cpp` (`float`), `#define FREEINK_UI_GRAY16 1` (`gray16-define`), a namespace-scope `std::string g;` (`dynamic-init`), `#include <chrono>` or a call of `millis(` under `src/dink/` (`clock`), and a file under `src/dink/screens/` calling `canvas.target().fill(` (`primitive`) or `canvas.image(` (`primitive`); and one case that exits 0: a file under `src/dink/screens/` calling the basics `image(canvas, r, cover);` and `label(canvas, r, id, role, align);`, because `primitive` matches only a member call (`.name(` or `->name(`); each fails today because the lint does not exist.
````

## A4 — Task 15
Reason: views may not call `Canvas::readingText` (Task 2's `primitive` rule, spec A10); the reading text goes through the label basic in the `Reading` role.
Cost if wrong: a reviewer counts a fifth basic; renaming the overload fixes it.
### Old
````text
1. The view draws the lines it is given through `readingText`, the footer as the status strip's footer variant, and the bookmark mark as an icon; it does no text layout. The stand-in justifier lives in the simulator, measures each word with `FtFont` at the text size, breaks lines greedily on spaces, spreads each full line's slack over its word gaps in whole pixels from left to right, uses integer arithmetic only, and fills `ReadingPageState::lines` for the board states from the two committed public-domain prose fixtures.
````
### New
````text
1. The view draws the lines it is given through the label basic's Reading-role overload `void label(Canvas&, Rect block, const ReadingLine* lines, uint16_t lineCount, const ReadingStyle&)`, which this task adds to `src/dink/ui/Basics.h` and `src/dink/ui/Basics.cpp` and which calls `Canvas::readingText`; the view never calls `readingText` on the canvas, which Task 2's `primitive` rule rejects and spec A10 forbids. It draws the footer as the status strip's footer variant and the bookmark mark as an icon; it does no text layout. The stand-in justifier lives in the simulator, measures each word with `FtFont` at the text size, breaks lines greedily on spaces, spreads each full line's slack over its word gaps in whole pixels from left to right, uses integer arithmetic only, and fills `ReadingPageState::lines` for the board states from the two committed public-domain prose fixtures.
````

## A5 — Task 6
Reason: the Home, Sleep screen and Book sheet worst cases each need one record that carries several worst-case properties at once.
Cost if wrong: the generator meets two constraints more than strictly needed.
### Old
````text
- `Dataset.HoldsEveryWorstCase` (unit): the records include a title of exactly 120 characters, a Vietnamese title in precomposed form, one Vietnamese title in decomposed form (it contains a code point from U+0300 to U+036F), an English title, a record with `coverIndex == -1`, a record with empty `title` and `author` and a non-empty `fileName`, one record with `sizeBytes == 3 * 1024 * 1024` and `chapterCount == 1`, and one title containing U+4E2D.
````
### New
````text
- `Dataset.HoldsEveryWorstCase` (unit): the records include a title of exactly 120 characters, a Vietnamese title in precomposed form, one Vietnamese title in decomposed form (it contains a code point from U+0300 to U+036F), an English title, a record with `coverIndex == -1`, a record with empty `title` and `author` and a non-empty `fileName`, one record with `sizeBytes == 3 * 1024 * 1024` and `chapterCount == 1`, and one title containing U+4E2D. Two of them combine properties, because single worst-case states use them whole: the 120-character title is Vietnamese in precomposed form on a record with an empty `author` and `coverIndex == -1` (Home and Sleep screen worst cases); the record with empty `title` and `author` has a `fileName` of exactly 120 ASCII characters ending in `.epub`, `coverIndex == -1`, `progressPermille == 0` and `finished` false (the Book sheet worst case, whose title is the file name).
````

## A6 — Task 11
Reason: `dink-boards-check` deletes and rewrites `build/dink/boards/` while CTest runs other tests with `-j 8`.
Cost if wrong: the suite loses a few seconds of parallelism.
### Old
````text
4. `test/dink/CMakeLists.txt` registers `dink-boards-check`: `bash tools/dink/boards --check --no-build` with `DINK_SIM` pointing at the `dink-sim` built in the test project.
````
### New
````text
4. `test/dink/CMakeLists.txt` registers `dink-boards-check`: `bash tools/dink/boards --check --no-build` with `DINK_SIM` pointing at the `dink-sim` built in the test project, and sets its CTest property `RUN_SERIAL TRUE`, because it deletes and rewrites `build/dink/boards/` and must not run beside other tests under `ctest -j 8`.
````

## A7 — Task 24
Reason: a Quiet pick keeps one Be Vietnam Pro weight, so the folder holds two TTF files, not three.
Cost if wrong: the test is looser by one file but still requires every TTF to be one the loader names.
### Old
````text
- `Closing.test_fonts_folder_holds_only_what_roles_name` (unit): `src/dink/assets/fonts/` holds exactly the files of C4 after Task 10: three TTF files, of which at most two are named `BeVietnamPro-*.ttf`, the two OFL texts and `SOURCES.md`.
````
### New
````text
- `Closing.test_fonts_folder_holds_only_what_roles_name` (unit): `src/dink/assets/fonts/` holds exactly the files of C4 after Task 10: `Literata-Regular.ttf`, `BeVietnamPro-Regular.ttf`, at most one other `BeVietnamPro-*.ttf` (none when the pick uses Regular for both sans roles, as Quiet does), the two OFL texts and `SOURCES.md`; every TTF file present is one the font loader's constants name.
````

## A8 — Task 3
Reason: reading text must invert in Night (spec 3.3), and the fallback path bypasses the inverting target.
Cost if wrong: one extra assertion in an existing test.
### Old
````text
- `Canvas.ReadingTextKeepsGray` (integration): given one `ReadingLine` holding the two words "Số" and "Đỏ" through `readingText` at 44 px, at least one pixel inside the recorded text rectangle has a level from 1 to 14 and none outside it does.
````
### New
````text
- `Canvas.ReadingTextKeepsGray` (integration): given one `ReadingLine` holding the two words "Số" and "Đỏ" through `readingText` at 44 px, at least one pixel inside the recorded text rectangle has a level from 1 to 14 and none outside it does. Drawn the same way in Night, every pixel of the text rectangle that is level 0 in Light is level 15, and at least one pixel inside it is below 15, so reading text inverts with the chrome on whichever path Step 3 item 3 takes.
````

## A9 — Task 5
Reason: the task's own tests run `dink-sim render --board probe`, which the current text says the executable cannot do.
Cost if wrong: the probe board also appears in the uncommitted renders that `dink-boards-check` makes.
### Old
````text
1. `Models.h` with `dink::BookSummary` as C11 lists it, and `Dataset.h` with `Fixtures`, `CoverSize`, `fixtures()` and `emptyCard()` as C11 states; in this task `Dataset.cpp` returns a set with no book and no cover from both, and Task 6 fills it. `Catalogue.h` as C7 states. `ProbeBoard.cpp` defines the board `probe` with the states `default`, `focus`, `pressed`, one `landscape` state and the two negative fixtures; the catalogue returns it only when the compile definition `DINK_PROBE_BOARD` is set, which the test project sets and the `dink-sim` executable does not.
````
### New
````text
1. `Models.h` with `dink::BookSummary` as C11 lists it, and `Dataset.h` with `Fixtures`, `CoverSize`, `fixtures()` and `emptyCard()` as C11 states; in this task `Dataset.cpp` returns a set with no book and no cover from both, and Task 6 fills it. `Catalogue.h` as C7 states. `ProbeBoard.cpp` defines the board `probe` with the states `default`, `focus`, `pressed`, one `landscape` state and the two negative fixtures; the catalogue returns it only when the compile definition `DINK_PROBE_BOARD` is set. `tools/dink/simulator/CMakeLists.txt` declares `option(DINK_PROBE_BOARD "Include the probe board" OFF)` and, when it is ON, adds the definition to `dink_sim_core`; `test/dink/CMakeLists.txt` sets it ON before `add_subdirectory`, so the test executables and the `dink-sim` built in `build/dink/test-dink` (which the `Runner` tests and `dink-boards-check` run) carry the probe, and the `dink-sim` that `tools/dink/boards` and `tools/dink/sim` build in `build/dink/sim` never does.
````

## A10 — Task 9
Reason: the product spec's tab bar is "always the same four: Home │ Library │ Stats │ Settings".
Cost if wrong: if the owner wants Stats hidden until its epic, the Home gate shows it and the test changes by one constant.
### Old
````text
- `Home.FocusOrderIsReadingOrder` (unit): in `populated`, which shows four Reading tiles and four Recently added tiles, thirteen focus-next keys from no focus give focus in this order, one target per key: Continue reading, the Reading shelf's All, the four Reading tiles left to right, the four Recently added tiles left to right, the three tabs left to right. After key n, the target whose `stateFor` holds `fui::StateFocused` is the n-th of that list and no other target holds it.
````
### New
````text
- `Home.FocusOrderIsReadingOrder` (unit): in `populated`, which shows four Reading tiles and four Recently added tiles, fourteen focus-next keys from no focus give focus in this order, one target per key: Continue reading, the Reading shelf's All, the four Reading tiles left to right, the four Recently added tiles left to right, the four tabs Home, Library, Stats and Settings left to right (the product spec's tab bar is "always the same four"). After key n, the target whose `stateFor` holds `fui::StateFocused` is the n-th of that list and no other target holds it.
````

## A11 — Task 14
Reason: the toolkit returns the row's own action with `longPress` set; a second action would need an overlapping target that the ergonomics rule fails.
Cost if wrong: E4 changes one assertion when it wires the book sheet.
### Old
````text
- `Library.RowRaisesOpenBookAndLongPressRaisesSheet` (unit): a touch released on the first row returns `Action::OpenBook` with value 0; the same touch flagged as a long press returns `Action::OpenBookSheet`.
````
### New
````text
- `Library.RowRaisesOpenBookAndLongPressRaisesSheet` (unit): a touch released on the first row returns `Action::OpenBook` with value 0 and `longPress` clear; the same touch flagged as a long press returns `Action::OpenBook` with value 0 and the `fui::ActionEvent`'s `longPress` set. The row declares one target; which screen a long press opens is E4's (C6: a view never handles an action).
````

## A12 — Task 13
Reason: "every pixel 0 or 15" holds only on the unsmoothed pipeline once smoothing is the default.
Cost if wrong: none; the shared Scene fixture already draws with smoothing off after Task 10.
### Old
````text
- `Components.ListAndDialogDrawNoScrollTrack` (integration): a book row list and the confirm dialog leave every pixel 0 or 15 and record no scroll indicator.
````
### New
````text
- `Components.ListAndDialogDrawNoScrollTrack` (integration): a book row list and the confirm dialog, drawn with chrome smoothing off (the shared `Scene` fixture, Task 10), leave every pixel 0 or 15 and record no scroll indicator.
````

## A13 — Task 13
Reason: "1-bit paths only" would read as a ban on the smoothed rounded boxes the owner picked.
Cost if wrong: none; the meaning (no toolkit gray as a colour) is unchanged.
### Old
````text
1. Each component follows spec 3.5's "Built on" column along 1-bit paths only: the slider row, setting row and confirm dialog draw their own disabled treatment and no scroll track.
````
### New
````text
1. Each component follows spec 3.5's "Built on" column along the toolkit paths that paint black and white only (the gray that chrome smoothing adds to glyph edges and rounded corners is not a painted gray): the slider row, setting row and confirm dialog draw their own disabled treatment and no scroll track.
````

## A14 — Task 10
Reason: the owner picked the rounded look with Bitter and smoothed chrome; Step 5 kept Be Vietnam Pro and an exception-free 0-or-15 rule that the pick falsifies.
Cost if wrong: smoothed fixtures instead would mean rewriting five completed gray-count tests against the twin render.
### Old
````text
1. Write the picked values into `DinkTokens.h`, delete `Looks.h`, `LookBoard.cpp` and `LookTest.cpp`, and remove the look parameter and the `strongFile` argument (the picked strong face becomes the loader's constant), so no trace of the other variants stays in the tree.
2. Keep only the weights of Be Vietnam Pro the pick uses, at most two, under `src/dink/assets/fonts/`, updating `SOURCES.md`; C4's second weight is the picked strong face. If the pick changes a cover-size token, run `make_covers.py` again (Task 6) and commit the files.
3. Before deleting anything, add two checks to `test/dink/lint/source_rules.py` with their unit test `test/dink/lint/test_source_rules.py::Rules.test_look_leftovers`: given a temporary tree holding `src/dink/ui/Looks.h`, the lint exits 1 and prints `source-rules: look-leftover: src/dink/ui/Looks.h:1` (the same for `test/dink/catalogue/LookBoard.cpp`); given three files matching `src/dink/assets/fonts/BeVietnamPro-*.ttf`, it prints `source-rules: font-weights: src/dink/assets/fonts:1`; with neither it exits 0. Run the Task check and see `dink-source-rules` fail on the real tree, then do items 1 and 2 and see it pass.
````
### New
````text
1. Before deleting anything, add two checks to `test/dink/lint/source_rules.py` with their unit test `test/dink/lint/test_source_rules.py::Rules.test_look_leftovers`: given a temporary tree holding `src/dink/ui/Looks.h`, the lint exits 1 and prints `source-rules: look-leftover: src/dink/ui/Looks.h:1` (the same for `test/dink/catalogue/LookBoard.cpp`); given `src/dink/assets/fonts/` holding `Bitter-wght.ttf`, `Literata-Regular.ttf` and `BeVietnamPro-Regular.ttf`, it prints `source-rules: font-weights: src/dink/assets/fonts:1` (any `.ttf` in that folder other than `Bitter-wght.ttf` and `Literata-Regular.ttf` fails it); with neither it exits 0. Run the Task check and see `dink-source-rules` fail on the real tree, then do items 2 to 6 and see it pass.
2. Tokens: write the rounded look's values into `DinkTokens.h` (`kRadius` 16, `kStroke` 2, the hero in an outlined card, the tabs in one outlined track with the current tab a filled pill, the rounded progress bar, the gaps, `kSansWeight` 400, `kStrongWeight` 600, `kChromeSmooth` true). Delete `Looks.h`, `LookBoard.cpp` and `LookTest.cpp`, and remove the look parameter (Canvas, Theme, BoardRunner, Catalogue, HomeBoard) and the `strongFile` and `sansFile` arguments of `loadFonts`, so no trace of the other looks stays in the tree. `Smooth.h`, `Smooth.cpp` and `GrayFrame.h` stay. `FontSet`'s new fields default to the three tokens (C4). `dink::sim::render` gains a last parameter `bool smooth = tokens::kChromeSmooth` that sets the font set's `smooth`; `dink-sim` gains no flag. If a cover-size token changes, run `make_covers.py` again (Task 6) and commit the files.
3. Fonts: delete `BeVietnamPro-Regular.ttf`, `BeVietnamPro-SemiBold.ttf`, `BeVietnamPro-Bold.ttf` and `OFL-BeVietnamPro.txt` and their `SOURCES.md` rows; the loader's sans constant names `Bitter-wght.ttf` for both sans roles. `ChainTest.cpp` draws "Số Đỏ" (both tests that name the old face) from `Bitter-wght.ttf` at `kSansWeight`, and the `so-do` golden hash is taken again after viewing `so-do.png`, as Task 4 did; `FontLoader.NamesTheMissingFile` expects a path ending in `Bitter-wght.ttf`.
4. Unsmoothed fixtures: the two fixtures that bind a `FontSet` for direct drawing, `test/dink/support/Scene.h` and the `Scene` in `test/dink/CanvasTest.cpp`, set `smooth = false`, so `Canvas.ChromeTextIsOneBit` and the Components tests that count gray pixels keep testing the unsmoothed pipeline the chrome rule rests on.
5. `BoardRules.ChromeIsOneBit` loses its look exception and tests the Global Constraints chrome rule: for every state that is not a negative fixture, in Light and in Night, in English and, for a state with a Vietnamese image (C7), in Vietnamese, `render(..., false)` has no pixel other than 0 or 15 outside its image and reading-text rectangles and its `toJson(record)` equals that of `render(...)` with smoothing on; and the image rectangles of the smoothed render hold the same levels in Light and in Night.
6. `test/dink/SmoothTest.cpp` takes the look round's tests for smoothing and the face: `Smooth.HomeChromeIsSmoothed` (Home `populated` rendered with smoothing on holds at least one pixel from 1 to 14 outside its image rectangles, and with smoothing off none); `Smooth.BitterHoldsEveryFixedString` (every fixed string Home uses, in English and in Vietnamese, records `missingGlyphs == 0`); `Smooth.RoundedCornersAreSymmetric` (a filled rounded box's corner coverage is the same in its four corners, mirrored).
7. Edit `docs/dforge/specs/2026-12-04-e1-ui-design-system-design.md` and `docs/dforge/specs/2026-12-03-crossdink-design.md` with the statements Item 5 of `.dforge/sdd/2026-12-04-e1-ui-design-system/rulings-blocked-plan-10-report.md` gives, word for word, in this task's commit.
````

## A15 — Task 10
Reason: Step 5 now adds and changes tests beyond `LookTest.cpp`, which it deletes.
Cost if wrong: none; the list is informational.
### Old
````text
- Test: `test/dink/LookTest.cpp`
````
### New
````text
- Test: `test/dink/LookTest.cpp` (removed in Step 5), `test/dink/SmoothTest.cpp`, `test/dink/BoardRulesTest.cpp`, `test/dink/ChainTest.cpp`, `test/dink/CanvasTest.cpp`, `test/dink/support/Scene.h`
````

## A16 — Task 24
Reason: the owner's choice of Bitter removes Be Vietnam Pro; one variable file carries both interface weights.
Cost if wrong: a later bundled face changes the test by one file name.
### Old
````text
- `Closing.test_fonts_folder_holds_only_what_roles_name` (unit): `src/dink/assets/fonts/` holds exactly the files of C4 after Task 10: `Literata-Regular.ttf`, `BeVietnamPro-Regular.ttf`, at most one other `BeVietnamPro-*.ttf` (none when the pick uses Regular for both sans roles, as Quiet does), the two OFL texts and `SOURCES.md`; every TTF file present is one the font loader's constants name.
````
### New
````text
- `Closing.test_fonts_folder_holds_only_what_roles_name` (unit): `src/dink/assets/fonts/` holds exactly the files of C4 after Task 10: `Bitter-wght.ttf`, `Literata-Regular.ttf`, `OFL-Bitter.txt`, `OFL-Literata.txt` and `SOURCES.md`; every TTF file present is one the font loader's constants name.
````

## A17 — Header
Reason: the owner's decision (2026-12-04) replaces pure black-and-white chrome with smoothed edges; the twin render keeps the rule exact.
Cost if wrong: a fault inside the smoothing path itself is caught only by eye at a board gate.
### Old
````text
- Token values fixed by the product spec: touch target 104 px, target gap 16 px, text sizes 26, 34, 44 and 56 px, screen margin 32 px, reader text 28 to 72 px in steps of 2 with 44 as default, reader margins 24 to 96 px, edge dead band 24 px. Chrome is pure black and white: outside recorded image and reading-text rectangles every pixel is level 0 or level 15.
````
### New
````text
- Token values fixed by the product spec: touch target 104 px, target gap 16 px, text sizes 26, 34, 44 and 56 px, screen margin 32 px, reader text 28 to 72 px in steps of 2 with 44 as default, reader margins 24 to 96 px, edge dead band 24 px. Chrome is black and white with smoothed edges (owner, 2026-12-04; token `kChromeSmooth`): every state rendered with smoothing off holds, in Light and in Night, level 0 or level 15 at each pixel outside recorded image and reading-text rectangles, and its record equals that of the smoothed render; with smoothing on, gray outside those rectangles comes only from the coverage of chrome glyphs and rounded corners.
````

## A18 — Header
Reason: the owner chose Bitter, one variable file drawn at two weights, and smoothed chrome, which FontSet must carry; the font's source is Google Fonts, not this repository's upstream.
Cost if wrong: two test fixtures set one field each; a `false` default is one line in Fonts.h.
### Old
````text
- `struct FontBytes { const uint8_t* data; uint32_t size; }` and `struct FontSet { FontBytes sans, sansStrong, serif; }`: the views never read a file; the simulator loads the bytes and passes them in.
- Bundled files, under `src/dink/assets/fonts/`: `BeVietnamPro-Regular.ttf`, one stronger weight chosen in the look round (until then `BeVietnamPro-SemiBold.ttf`), `Literata-Regular.ttf`, `OFL-BeVietnamPro.txt`, `OFL-Literata.txt`, `SOURCES.md`.
````
### New
````text
- `struct FontBytes { const uint8_t* data; uint32_t size; }` and `struct FontSet { FontBytes sans, sansStrong, serif; uint16_t sansWeight = tokens::kSansWeight; uint16_t strongWeight = tokens::kStrongWeight; bool smooth = tokens::kChromeSmooth; }`: the views never read a file; the simulator loads the bytes and passes them in. `sans` and `sansStrong` hold the interface face, one variable file that `FtFont::init(..., weight)` draws at `sansWeight` and `strongWeight`; the names are kept though Bitter is a slab serif. `smooth` binds the chrome roles to `CoverageGlyphSource` and lets `SmoothTarget` (`src/dink/ui/Smooth.h`) draw rounded corners at their coverage; off, the chrome roles use `ThresholdGlyphSource` and `SmoothTarget` passes through.
- Bundled files, under `src/dink/assets/fonts/`: `Bitter-wght.ttf` (Google Fonts' variable `Bitter[wght].ttf`, the interface face, drawn at weights 400 and 600), `Literata-Regular.ttf`, `OFL-Bitter.txt`, `OFL-Literata.txt`, `SOURCES.md`.
````
