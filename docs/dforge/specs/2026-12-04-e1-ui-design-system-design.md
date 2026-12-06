# E1 — UI design system, simulator and state boards

**Date:** 2026-12-04
**Execution strategy:** sequential — inline execution
**Depth:** full — new-subsystem
**Product spec:** `docs/dforge/specs/2026-12-03-crossdink-design.md` (epic E1, requirements R1 to R3, contract items UI-1, UI-2, UI-12)
**Register:** `docs/dforge/registers/2026-12-04-e1-ui-design-system.md`

## Decisions

- **Process.** Asked "fast mode, fast mode for this session, or the full dforge flow?", the
  owner answered "Full dforge flow (Recommended)".
- **Simulator approach.** Asked which simulator E1 builds, the owner answered "A. Thin view
  simulator (Recommended)": a small desktop program that compiles only Crossdink's own
  screen views with the UI toolkit and the font engine, writes PNG files and opens a window.
  No upstream firmware code runs in it. The reading-page board uses stand-in text, and E6
  re-boards that page from the real EPUB engine before it builds the reader. Rejected: a
  whole-firmware simulator with stubbed hardware, and a PNG-only renderer with no window.
- **Look round.** Asked how the two or three Home looks are produced, the owner answered
  "Real simulator renders (Recommended)": the simulator is built first, then Home is rendered
  through the real toolkit in three variants.
- **Board scope.** Asked which screens get a board in E1, the owner answered "Contract
  screens only (Recommended)": Home, Library, Reading page, Reader chrome, Quick panel, Book
  sheet, Text sheet, Settings and the six system screens. Stats, Transfer and the reader's
  sub-screens (Contents, Search in book, Bookmarks and highlights, More) are boarded by their
  own epics before they are built.
- **Carried from the UI profile (owner, 2026-12-03).** The look round shows Home at 684×1216
  as e-ink-like images in 16 grays. Boards are reviewed as an HTML gallery, one screen at a
  time as each is ready. Boards are binding: they show the actual UI rendered from the real
  components, the implementation must follow them strictly, and the owner reviews every
  board before its screen is built.
- **Decided without asking (my choices, open to change at the spec review):**
  - Chrome text is drawn at run time from the bundled TTF files by the SDK's font engine,
    with its edges smoothed in the 16-level frame and cut to solid ink in the 1-bit frame
    (owner, 2026-12-04; 3.3). No pre-baked glyph tables.
  - Covers and images are drawn in 16 grays by a small Crossdink drawing layer beside the
    toolkit, because the toolkit has no 16-level image format. The SDK fork is not changed.
  - Approved board images are committed to the repository, in plain git, as the binding
    record.
  - The on-screen keyboard is a QWERTY layout whose keys are smaller than the 104 px touch
    target. The owner accepted that exception at the spec review (A30, below).
  - Every state is rendered in Light and in Night. The states the state matrix (3.8) names
    as populated or worst case are also rendered in Vietnamese, and every state is laid
    out and checked in both languages.
  - UI strings live in a Crossdink string table under `src/dink/`, not in upstream's
    `lib/I18n`, which could only be extended by editing upstream files.
  - The window uses SDL2, installed by `tools/dink/setup` with the other Windows host
    packages. CI does not build the window.
  - Reader chrome and sheets over a landscape page are not boarded in E1; the product
    contract (OP-2) asks for landscape on the reading page only.
  - OP-1 is read strictly. The product spec's OP-1 lets pixel offsets differ; here a pixel
    difference on an approved board is a failed check until the owner approves it, because
    a board rendered from the same view cannot differ unless the screen changed. The cost
    is a re-approval sitting whenever an approved board changes, including after an
    upstream merge that changes the toolkit's drawing. The product spec's OP-1 line is
    amended to match when this spec is approved.
- **Spec review (owner, 2026-12-04).**
  - A19, asked "May the set grow by these four, with the product spec's UI-2 line amended
    to match?", the owner answered "Right (Recommended)".
  - A27, asked "Should the UI instead have a text-size setting, for example Standard and
    Large, which would add a second full set of boards?", the owner answered "Right
    (Recommended)": one fixed UI text scale and no UI text-size setting.
  - A30, which is also the one item the Fable review left undecided, asked "Accept this
    exception, or use a five-column letter grid that keeps 104 px keys?", the owner
    answered "Right: QWERTY (Recommended)".
  - Asked whether CI should run early on the pushed work, the owner answered "After the
    first task (Recommended)".
  - Asked what happens to the work branch when the plan is finished, the owner answered
    "Merge into feat/crossdink (Recommended)".
  - Asked to approve the spec, the owner answered "Approve and run unattended".
- **Finishing (2026-12-07).** Asked how to resolve the UI proof's dispute of UI-1 (the
  token file defines neither the chrome colours nor the font roles), the owner answered
  "Amend the wording (Recommended)": UI-1, 3.1 and 3.4 now say where each is defined.
  Asked whether the two deferred Important look findings stay deferred, the owner answered
  "Fix before merge": the Text sheet's settings are disabled while a change is applied and
  the Quick panel's Wi-Fi button is disabled while connecting; the setting row gains the
  `disabled` state (3.5), and 3.8 reads as the two boards now show. Asked whether the
  Components board is approved as it stands, the owner answered "Yes, approved".

Early CI: first — consented 2026-12-04

Finish: merge

## 1. Goal

Give Crossdink its visual system before any screen is wired to data: a host simulator that
renders the real screen code at device resolution, a token file and component set built on
the SDK's UI toolkit, and an owner-approved state board for every screen of contract items
UI-3 to UI-10. After E1, a later epic builds a screen by feeding real data into a view that
already exists and already matches its approved board.

Nothing in this epic touches the device, and nothing in it is reachable from the firmware's
`main`.

## 2. What exists today

Read on 2026-12-04 from `feat/crossdink` at `a2ce5312` (SDK submodule at `4af0c3c`).

- **The UI toolkit runs on a desktop.** `freeink-sdk/libs/ui/FreeInkUI` is freestanding
  C++17. Its `DisplayTarget` draws into a raw 1-bit framebuffer and, with
  `-DFREEINK_UI_GRAY16=1`, also into a 4-bpp 16-level frame, in the panel's own layout. It
  rotates logical portrait coordinates into a landscape-native panel, which is what the Plus
  is (1216×684 native, 684×1216 portrait).
- **The font engine runs on a desktop.** `freeink-sdk/libs/font/FreeInkFont` rasterises
  TTF and OTF faces through FreeType or stb_truetype. The toolkit's `RasterGlyphSource`
  bridges it to a `DisplayTarget` font slot and can threshold coverage to solid ink.
- **The toolkit has themes, dark mode and input routing.** `ThemeTokens` carries sizes and
  component styles, `InvertedDrawTarget` inverts a whole frame, and `InputSnapshot` with
  `Frame` routes taps and key focus to actions and resolves pressed and focused states.
- **The toolkit has no 16-level image format.** `BitmapFormat` offers `Mask1`, `BW1`,
  `Gray2` and `NativeBmp`.
- **The SDK's own host scripts fail on the installed host compiler.** They pass
  `-Werror`, and GCC 16.2 raises a new `-Wextra` warning in `components/lists/list.h`.
  Without `-Werror` the same sources compile and pass.
- **Upstream's screens draw through `GfxRenderer`,** which needs the hardware layer. They
  are not reusable in a thin simulator, and Crossdink's screens are new code anyway
  (product spec 7.2).
- **Host tests** are a CMake and GoogleTest project at `test/`, an upstream file. It is
  built and run by the `host-tests` step of `tools/dink/check`. `test/dink/` is an additive
  root with nothing in it yet.
- **The firmware build compiles everything under `src/`.** There is no source filter in
  `platformio.ini`, so files added under `src/dink/` are compiled for the Plus.
- **Flash is tight.** The M1 register records about 200 KB of headroom per 6.25 MB app
  slot. A 3.4 MB `spiffs` partition exists.
- **CI** (`.github/workflows/dink-ci.yml`) runs `tools/dink/check` and `tools/dink/build` on
  `ubuntu-latest`. Development is on Windows 11 under Git Bash with MSYS2 UCRT64 GCC.

## 3. Design

### 3.1 Parts and where they live

Every path is under an additive root. E1 edits no upstream file, adds no hook and does not
move the SDK submodule.

| Path | Holds |
|---|---|
| `src/dink/ui/DinkTokens.h` | The design tokens (UI-1): every raw size, count and look value |
| `src/dink/ui/` | The drawing layer, the theme mapping, font roles, the string table and the components (UI-2) |
| `src/dink/screens/` | One view per screen: a plain state struct and a draw function |
| `src/dink/assets/fonts/` | The bundled TTF files and their Open Font License texts |
| `tools/dink/simulator/` | The host program's source: frames, PNG writer, window, board runner, gallery writer |
| `tools/dink/sim`, `tools/dink/boards` | The two scripts a person runs (3.2, 3.9) |
| `test/dink/` | A CMake project of host tests, the board catalogue's fixtures and the worst-case dataset |
| `docs/dink/boards/` | Approved board images, their manifests and `approvals.md` |
| `docs/dink/design-system.md` | Reference: tokens, components, how to add a screen and its board |
| `build/dink/boards/` | Rendered images and the gallery. Never committed |

Rules for the code under `src/dink/ui/` and `src/dink/screens/`:

- It includes only the C++ standard library, the UI toolkit and the font engine. No
  Arduino, ESP-IDF, hardware-layer or upstream `src/` header. This is what lets one source
  tree serve the simulator, the host tests and the firmware.
- It has no global object with dynamic initialisation, so the firmware's linker can drop
  all of it while nothing references it.
- SDK headers are included as system headers in Crossdink's host builds, so a warning in
  SDK code never fails a Crossdink build.

One rule outside those folders: no binary file is added under `tools/dink/` without a
`binary` line in `tools/dink/.gitattributes`, whose `* text eol=lf` would otherwise
rewrite it.

Because the firmware build compiles `src/dink/`, every view is proven to compile for the
device from its first commit, except the canvas's 16-level branch, which the firmware
first compiles in E4 (3.3). Nothing in upstream calls it, so the image does not grow:
the budget is 4,096 bytes of growth in `firmware.bin` across the whole epic, measured
against the build of `a2ce5312`, the commit E1 starts from. The first commit that adds
code under `src/dink/` measures it, and each board's approval measures it again, so
growth is seen when it starts and not at the end.

### 3.2 The simulator

The simulator allocates the two frames the device has, in the panel's native layout: a
1-bit frame and a 4-bpp 16-level frame, 1216×684. A toolkit `DisplayTarget` over them
draws in portrait (684×1216) or landscape (1216×684). The output image is the 16-level
frame, turned to the logical orientation and written as a 4-bit grayscale PNG by a small
chunk writer, with a matching reader that `--check` uses to compare decoded pixels. Both
sit over `lib/miniz/third_party/miniz.c`, which the simulator compiles itself with deflate
enabled, because the firmware's `lib/miniz/src/MinizConfig.h` defines
`MINIZ_NO_DEFLATE_APIS`. This vendored third-party file is the only part of the upstream
tree the simulator compiles; no firmware logic runs in it. No image library is added.

The simulator is a CMake project at `tools/dink/simulator/`, built with Ninja into
`build/dink/sim/` by both scripts. The `test/dink` project includes it with
`add_subdirectory`, so the tests, the board runner and the window are compiled from one
list of sources and flags.

One binary, `build/dink/sim/dink-sim`, behind two scripts:

- `bash tools/dink/boards` builds the simulator, renders every catalogued state and writes
  the gallery (3.8). `--check`, `--approve` and `--approved` are described in 3.9.
- `bash tools/dink/sim <screen> [--state <name>] [--theme light|night] [--lang en|vi]
  [--landscape]` opens the window on one screen. `bash tools/dink/sim --list` prints every
  screen and state.

**The window** shows the frame at device pixels, scaled down by a whole-pixel factor when
the monitor is shorter than 1216 px. Input goes through the toolkit's `InputSnapshot`, the
same routing the device will use, so pressed and focused states are the real ones.

| Desktop input | Device input |
|---|---|
| Mouse press, drag, release | Touch down, move, up |
| Up, Page Up | Volume + |
| Down, Page Down | Volume − |
| Left, Right | PREV, NEXT bezel keys |
| Enter, Space | BOOT key |
| Escape | HOME bezel key |
| P | Power key |
| Holding any of them 500 ms | Long-press |
| `[` and `]` | Previous and next state of the screen |
| T, L, S | Toggle theme, toggle language, save a PNG |

An action a view raises (a tap on a book, Continue reading) is printed to the terminal
with its name and value. The window does not navigate between screens: the input model
and navigation are E4's.

**Rendering is a pure function** of screen, state, theme, language, orientation and the
state's input script. A view reads no clock, no file and no global. The input script is
part of a board state: the key presses or the held touch point replayed into the toolkit's
`Frame` before drawing, which is how a board shows key focus, a pressed target or a
scrubber mid-drag. Two renders of the same inputs give the same pixels, on Windows and on
`ubuntu-latest`.

The render path uses integer arithmetic only: the toolkit's drawing and hit-testing code
and FreeType are integer and fixed-point code (the toolkit's only `float` is in
`touchToLogical` and the edge-swipe helpers, which no board calls), glyphs come from the
FreeType backend and never from stb_truetype, and
Crossdink's own drawing and layout code declares no `float` or `double`. Pixel identity
across compilers is therefore a property of the code, not of a compiler version.

Beside each image the board runner writes a small record of what the view declared: the
rectangle of every interactive target, the rectangles drawn as images or reading text, and
every fixed label that did not fit. A target belongs to the layer on top: an open sheet,
dialog or panel, or the screen itself when none is open. The tests of the `test/dink`
project read these records.

### 3.3 Drawing layer, themes and fonts

Views draw through `dink::ui::Canvas`, a thin layer over the toolkit's `DrawTarget`. It
adds the one thing the toolkit lacks, `image()` for a 16-level image, written straight into
the 16-level frame and dithered into the 1-bit frame. Its implementation over the two
frames is shared source under `src/dink/ui/`.

The toolkit compiles its 16-level path only under `-DFREEINK_UI_GRAY16=1`. The simulator
and the `test/dink` project set that flag for every translation unit. The firmware build
does not set it, and setting it needs a one-line hook in `platformio.ini`. E1 adds no
hook: the canvas's 16-level branch sits behind `#if FREEINK_UI_GRAY16`, so in E1 the
firmware compiles the 1-bit branch only. No file under `src/dink/` may define that macro,
because a definition that differs between translation units changes `DisplayTarget`'s
layout without a compiler error. E4 adds the hook when it wires the first screen (3.12),
and from then on the device runs the same source the boards were rendered with.

- **Light and Night.** Night wraps the canvas in the toolkit's inverting target, so chrome
  and reading text invert together. Images are not inverted: a cover in Night is the same
  cover on a black page. Chrome is black and white in both themes, with smoothed edges
  (owner, 2026-12-04): outside image and reading-text rectangles the 16-level frame holds
  level 0 and level 15, except the gray that smoothing leaves on the edges of chrome text
  and rounded corners; rendered with smoothing off it holds only level 0 and level 15
  there (A7).
- **Font roles.** Four chrome roles at the sizes of product spec 8.2 (caption 26 px, body
  34 px, title 44 px, heading 56 px) in Bitter, and the reading role in Literata. Bitter
  is bundled as one variable file, `Bitter-wght.ttf`, drawn at weight 400 for the regular
  roles and 600 for the strong roles (owner, 2026-12-04). E1 commits only the font files
  its boards use. The toolkit's target has eight font slots; four chrome roles in two
  weights can fill them all, so the reading role is assigned to a slot per render.
- **Glyphs.** Chrome glyphs come from the FreeType backend. The token `kChromeSmooth`,
  which the owner set on (2026-12-04), switches chrome smoothing: on, chrome glyphs keep
  their coverage and rounded corners are drawn at their coverage in the 16-level frame,
  and both are cut at half to solid ink in the 1-bit frame the device shows first; off,
  chrome glyphs are cut to solid ink at a coverage threshold and corners are solid. The
  cut is made in Crossdink's glyph source
  for a glyph of any size: the toolkit's own bridge thresholds only glyphs that fit a
  64×64 buffer, which a 56 px heading glyph with stacked diacritics can exceed. FreeType's
  monochrome rasteriser is not used. Reading text keeps its coverage and is drawn in 16
  levels. The hinting mode and the coverage threshold of chrome text are tokens fixed by
  the look round. The starting point is the auto-hinter's Light mode with the cut at half
  coverage, which upstream's note in `platformio.ini` records as needed for thin strokes
  to survive a 1-bit cut.
- **Font engine options.** The simulator and `test/dink` compile the font engine with the
  same `FREEINK_FONT_*` options as the `metalio_eink4_plus` environment, read from
  `platformio.ini` by the build script, so board glyphs are the device's glyphs.
- **Missing glyphs.** A character neither family covers draws a box of the glyph's
  advance. A character above U+FFFF draws the toolkit's `?`. Nothing crashes and nothing
  misaligns.

### 3.4 Tokens (UI-1)

`DinkTokens.h` is the single source of every size, count and look value, and maps onto the
toolkit's `ThemeTokens` through one function (`toThemeTokens()` in `Theme.h`). Chrome has
two colours, ink and paper (`Tone` in `Theme.h`); only the drawing layer names the
toolkit's black and white, and Night swaps them through the inverting target. The font
roles are `FontRole` in `Fonts.h`.

Fixed by the product spec and not varied by the look round: minimum touch target 104×104
px, minimum gap between targets 16 px, the four chrome text sizes, screen margin 32 px,
reader text 28 to 72 px in 2 px steps with 44 px as default, reader margins 24 to 96 px,
edge dead band 24 px, and black and white chrome colours (chrome text and rounded corners
keep the gray of their edges when smoothed, 3.3).

Fixed by the look round: stroke widths, corner radii, the spacing scale, type weights, the
tab bar and selection treatment, the focus ring style, and the disabled treatment, which
cannot be a gray.

A lint in the host tests fails when a file under `src/dink/screens/` or
`src/dink/ui/components/` holds an integer literal above 2 or names a toolkit `Color`.
Counts and columns are tokens too. The drawing layer, which lives outside those two
folders, is exempt.

**Targets.** A target is its hit area, the rectangle a view declares for a tap. It may be
inset from what is drawn, so tabs, filter segments and list rows can be drawn touching
while their hit areas keep the gap. The 104×104 px minimum and the 16 px gap are measured
on hit areas. Keyboard keys are the one exception (3.5).

### 3.5 Components (UI-2)

Each component is a function that takes a canvas, a rectangle and a props struct, built on
a toolkit component where one fits. Views call components and layout helpers only; a view
never calls a drawing primitive. A layout helper either computes rectangles or places one
of four basics, which carry no interaction and take every size and colour from the
tokens: a text label in a font role, a rule, an icon and an image. The basics are not
components; the Components board shows them on a page of their own. Everything else a
board shows is one of the seventeen: the reading page's footer line and the indexing line
are variants of the status strip, the bookmark mark and the New mark are icons, a shelf
heading is a label beside a secondary button, and the tap-zone diagram is built from
rules and labels.

| # | Component | Built on | Control states on the board |
|---|---|---|---|
| 1 | Status strip | toolkit status bar and battery indicator | default, low battery, charging |
| 2 | Tab bar | toolkit tab bar | default, selected, key focus, pressed |
| 3 | Hero book card | toolkit book card | default, key focus, pressed |
| 4 | Cover tile | new, with a typographic placeholder for a missing cover | default, placeholder, key focus, pressed |
| 5 | Book row | toolkit list row | default, key focus, pressed |
| 6 | Segmented filter | new | default, selected, key focus, pressed |
| 7 | Pager | new | default, key focus, pressed, disabled at the first and last page |
| 8 | Sheet | toolkit sheet | default |
| 9 | Slider row | toolkit slider row; the chapter scrubber is a variant | default, key focus, pressed mid-drag, disabled |
| 10 | Setting row | toolkit setting, toggle and stepper rows | default, key focus, pressed, checked, disabled at a stepper's limit, disabled |
| 11 | Toast | toolkit toast, with an optional action | default; on its action, key focus and pressed |
| 12 | Inline progress | toolkit progress bar, with a label and Cancel | default; on Cancel, key focus and pressed |
| 13 | Empty-state block | toolkit message panel | default; on its action, key focus and pressed |
| 14 | Button | toolkit button; primary, secondary and toggle variants | for each variant: default, key focus, pressed, disabled; checked for toggle |
| 15 | Header bar | toolkit header; Back, title and up to two actions | default; on Back and on an action, key focus and pressed |
| 16 | Confirm dialog | toolkit option dialog | default, key focus, pressed |
| 17 | Search field and keyboard | toolkit text field and QWERTY keyboard, with the key exception below | default, key focus on a key, pressed on a key, a field holding text |

Several toolkit components paint a dithered gray that no property turns off: the disabled
slider and checkbox, the book card's progress track and default cover placeholder, and
the scroll tracks of the list and the option dialog. In the 16-level frame a dithered
gray is a flat gray level, which 3.3 and A7 forbid in chrome. A Crossdink component
therefore uses a toolkit component only along the paths that paint black and white and
draws the rest itself: the hero card passes its own cover painter and draws its own
progress bar, and no Crossdink component enters a toolkit disabled branch. "Built on"
means the toolkit part is used where it paints 1-bit, not that it is used whole.

Components 14 to 17 are additions to the thirteen that UI-2 names. The product spec's own
wireframes need them (Continue reading, the reader's top bar, the Delete confirmation,
Library search), and UI-2 says every screen is built only from the set. The owner
confirmed them at the spec review (A19), and the product spec's UI-2 line is amended in
the commit that records the approval.

**The keyboard exception.** Ten 104 px keys with 16 px gaps need 1,184 px and the screen
is 684 px wide. The keyboard is therefore QWERTY with ten keys per row. It runs the full
684 px width of the screen, outside the 32 px screen margin, which gives ten 68 px keys;
each hit area is at least 64 px wide and 104 px tall, adjacent with no gap. A 68 px key
is about 5.8 mm by 8.9 mm, close to a phone's keys. It has no diacritic keys: search
folds Vietnamese diacritics
(UX-6), so "so do" finds "Số Đỏ". The owner accepted the exception at the spec review
(A30); the rejected alternative is a five-column letter grid that keeps 104 px keys.

The Components board shows every component in each control state the table lists for it.
Hover, invalid and read-only are unreachable on this device.

### 3.6 Screens as views

A screen is a state struct and a draw function, for example `HomeState` and
`drawHome(Canvas&, Frame&, const HomeState&)`. The view lays out components, declares its
interactive targets and their focus order, and nothing else: no data access, no
navigation, no timing. E4 to E6 fill the state from their services and handle the actions.

Every UI string is an entry of the Crossdink string table, in English and Vietnamese. E1's
table covers the boarded screens; E4 completes it for the product (UX-13). I draft the
Vietnamese copy and the owner reviews it on the boards.

A board state is a named instance of the screen's state struct, built from the dataset in
`test/dink/fixtures/`. The fixtures enter through the same struct real data will use, so a
board cannot show something the view could not show on the device.

**The dataset (OP-3)** is produced at run time, by the tests and by the simulator alike,
from a seeded generator under `test/dink/`; the generator is committed, its output is
not. It uses its own integer generator and no standard-library distribution or shuffle,
whose results differ between library versions. It yields 5,000 book records, titles up
to 120 characters, Vietnamese and English mixed, books with no cover, books with no
metadata (file name only), a record for a 3 MB single-chapter book, one title holding a
character outside both fonts, one Vietnamese title in decomposed form (base letters
followed by combining marks), and an empty card. No book file exists in
E1: a view never opens one, so a book is its record. Fixture covers are a handful of
committed 16-level images, either generated typographic covers or public-domain artwork;
no JPEG decoding happens in E1.

**The reading page's text block** is stand-in text: English and Vietnamese public-domain
prose set in Literata by a simple justifier in the simulator. The footer, the bookmark mark
and every other part of the page are the real components and basics (3.5). The gallery labels the text
block as a stand-in.

### 3.7 The look round

The first owner gate. It runs as soon as the simulator, the token file and the components
Home needs exist.

Three looks of Home, each a token set and a layout variant, each rendered in the populated
and worst-case states, in Light and Night, at 684×1216 in 16 grays:

- **Quiet** — hairline rules in place of boxes, regular weights, space as the separator,
  thinly outlined covers, the current tab marked by an underline.
- **Framed** — outlined cards and tiles with rounded corners, semibold headings, the
  current tab and the primary button filled black.
- **Bold** — solid black status strip and tab bar, heavy headings, a cover-led hero across
  the full width, square corners.

The owner picks one, or names parts of several; a mixed pick gets one more render before
it is confirmed. The pick is recorded in the UI profile's Decisions with the owner's
words, `DinkTokens.h` is set to it, and the other variants are deleted. No other board is
built before the pick.

### 3.8 The boards and the gallery (UI-12)

Fifteen boards: Components, and one per screen. Every state is rendered in Light and
Night at 684×1216; the Reading page's states are also rendered at 1216×684. The states the
state matrix names as populated or worst case are also rendered in Vietnamese. The board
runner lays out every state in both languages and writes its record (3.2) for both, so
the truncation and ergonomics tests cover Vietnamese in every state; only the images
named above are written and committed in Vietnamese.

A board shows the settled 16-level frame. The fast 1-bit frame the device shows first
differs from it only inside image and reading-text rectangles.

The gallery is static HTML at `build/dink/boards/index.html`, opened from disk. It has one
page per board. Each state is shown at device pixels on a paper-toned background, labelled
with its name and contract IDs, with a Light and Night switch, a language switch and a
half-size view. A board that changed since its approval shows the approved image beside
the new one. The gallery has a Copy page listing every entry of the string table in
English and Vietnamese with the states that use it, which is where the owner reviews the
Vietnamese wording of states that have no Vietnamese image.

Across all screens: **offline** is unreachable, because no boarded screen needs the
network and Wi-Fi is off by default. **No SD card** replaces Home, Library and the reader
with the No SD card screen. **Low battery** is a mark in the status strip, and at the
critical level the Low battery screen takes over; the thresholds are E8's.

A state added or changed during review is written back into the tables below in the same
commit as the board's approval.

**Home** (UI-3)

| State | Shows |
|---|---|
| populated | status strip; hero card with cover, title, author, progress bar and percentage, time left in the chapter and Continue reading; the Reading shelf with its count and All; the Recently added shelf; tab bar with Home current |
| first use | empty-state block "No books yet" with the action Add books; no shelves |
| nothing in progress | the hero is replaced by an empty-state block with the action Open library; Recently added stays |
| one book | the hero and the Recently added shelf, which holds the same book; the Reading shelf is hidden when the hero is its only book |
| worst case | a 120-character Vietnamese title wraps to two lines and ends in an ellipsis; a missing author leaves no gap; a missing cover shows the placeholder; Reading (37) shows four tiles and All; progress at 0 % and 100 % |
| loading | covers not decoded yet: placeholders of the same size, all text present, no layout shift |
| indexing | one status line above the tab bar, "Indexing 1,240 of 5,012" |
| error | toast "Couldn't open [title]. The file is missing." |
| undo | toast "Marked as finished" with Undo |
| battery | status strip with low battery, and with charging |
| key focus | the ring on Continue reading, on a shelf tile, on a tab |
| pressed | the 1-bit highlight on a shelf tile |

**Library** (UI-4)

| State | Shows |
|---|---|
| populated, list | heading with Search; the four-way filter on Reading; sort and view controls; book rows with progress; pager; tab bar |
| populated, grid | cover tiles in place of rows |
| filters | Unread with New marks, Finished, All |
| sort | the sort sheet: Recent, Title, Author |
| folders | folder rows and a Back control |
| search | field with keyboard; results for "so do" including "Số Đỏ"; no results with Clear search |
| empty, first use | "No books yet" with Add books |
| empty, filtered | "No finished books yet" with Show all |
| indexing | the status line on its own line above the pager; rows not yet read show the file name as title |
| loading | the first page with placeholder covers |
| worst case | 5,000 books, the pager showing page 1 of the count the view's page size gives; 120-character titles; file-name-only books; mixed languages |
| error | "Couldn't read the library" with Rebuild index |
| key focus, pressed | the ring on a row and on the filter; the highlight on a row |

**Reading page** (UI-5), portrait and landscape

| State | Shows |
|---|---|
| reading | the text block and the footer: chapter, time left in the chapter, percentage |
| footer variants | percentage only; footer hidden |
| text sizes | 28 px, 44 px, 72 px |
| margins | 24 px, 96 px |
| languages | an English page and a Vietnamese page with stacked diacritics |
| chapter start | a chapter heading |
| image | a 16-level image on the page |
| bookmarked | the bookmark mark in the corner |
| worst case | a Vietnamese page at 72 px text and 96 px margins |
| loading | title and inline progress "Opening…" with Cancel (the 3 MB single-chapter book) |
| error | "Couldn't open this book" with Back to library |
| key focus, pressed | unreachable: the page has no focusable element and a page turn replaces the page |

**Reader chrome** (UI-6)

| State | Shows |
|---|---|
| shown | top bar with Back, title, Bookmark, Find; the page between; bottom bar with chapter label, scrubber, percentage, Contents, Text, Light, More |
| long title | the title cut with an ellipsis; the actions keep their size |
| bookmarked | Bookmark shown as set |
| scrubbing | the scrubber mid-drag with its target label, "Ch. 9 · 71%" |
| no chapters | no chapter label; the scrubber spans the book |
| key focus, pressed | the ring on Back, on the scrubber, on Text; the highlight on Contents |

**Quick panel** (UI-7)

| State | Shows |
|---|---|
| open | over Home and over the reading page: brightness, warmth, Wi-Fi, Night, Refresh, Transfer, Sleep, clock |
| sliders | minimum, middle, maximum; light off |
| toggles | Wi-Fi off, connecting (its button disabled), on; Night off and on; Refresh pressed |
| error | Wi-Fi returns to off with the toast "Couldn't connect to [network]" |
| worst case | the error toast with a 32-character network name |
| key focus | the ring on a slider and on a toggle |

**Book sheet** (UI-8)

| State | Shows |
|---|---|
| in progress | cover, title, author, progress, last read; Continue reading, Mark finished, Remove from Reading, Book details, Delete |
| unread | Start in place of Continue reading; no Remove from Reading |
| finished | no Mark finished; an action that does not apply is left out, never disabled |
| details | file name, format, size, date added, folder |
| delete | the confirm dialog: "Delete [title]? The file is removed from the card." with Delete book and Keep book |
| worst case | a 120-character title on three lines; no cover; no author; "Not started" |
| key focus, pressed | the ring on the first action; the highlight on an action |

**Text sheet** (UI-8)

| State | Shows |
|---|---|
| open | over the reading page: font, size, line spacing, margins, alignment, Only this book; the page above the sheet stays visible |
| limits | size at 28 px with decrease disabled; at 72 px with increase disabled |
| worst case | twelve card fonts with long names, paged inside the sheet |
| applying | inline progress in the sheet while the page is laid out again; the settings and the font pager are disabled and Cancel is the only target |
| key focus, pressed | the ring on the size stepper; the highlight on a font |

**Settings** (UI-9)

| State | Shows |
|---|---|
| groups | the six groups; tab bar with Settings current |
| one page per group | Reading: font, text size, line spacing, margins, alignment, footer fields, tap zones, left-handed layout. Display and light: theme, waveform profile, cleaning refresh interval, VCOM, sleep screen. Controls: volume keys, bezel keys, shortcut key, vibration. Library: default sort, default view, rebuild index. Network: Wi-Fi, KOReader sync, OPDS catalogues, Calibre. Device: language, date and time, auto power-off, battery log, storage, firmware update, about |
| changing | a choice sheet (waveform profile), a toggle row, a stepper row |
| worst case | the longest Vietnamese labels; a 32-character network name cut in the value, never in the label |
| key focus, pressed | the ring on a group and on a row; the highlight on a row |

The group pages list a first draft of rows. The board is where the owner settles them. E4
leaves out a row whose feature is not built yet through a board update, and the epic that
builds the feature puts it back.

**System screens** (UI-10)

| Board | States |
|---|---|
| First-run setup | language; reading font with a sample; tap-zone hand with a zone diagram; a step count, Back and Next; the last step's Start reading; key focus |
| Sleep screen | the current book's cover with title and progress; a chosen image; the placeholder for a missing cover; a 120-character title with no cover; no book; low battery line |
| No SD card | no card, with Try again and Power off; an unreadable card, with what to do |
| Low battery | too low to read, with "Plug in to charge"; charging with its percentage |
| Crash report | restarted after a problem, report saved, Continue and Home; the boot-loop variant that opened Home in place of the book |
| Firmware update | update found with versions, Install and Not now; installing with progress and "Do not power off"; updated; failed and still on the old version; invalid file |

**State matrix (UX-12).** Offline, no SD card and low battery are answered once for all
screens above. The other six catalogue states map to the tables as follows; "none"
carries its reason, and behaviour a later epic owns is marked deferred.

- **Home:** loading, populated, worst case, error and indexing are the states of those
  names; empty is first use and nothing in progress.
- **Library:** loading, worst case, error and indexing are the states of those names;
  populated is populated, list and populated, grid; empty is empty, first use and empty,
  filtered.
- **Reading page:** populated is reading; loading and error are the states of those
  names; worst case is a Vietnamese page at 72 px text and 96 px margins; empty (a book
  with no text) is deferred to E6's re-board; indexing is none, because indexing pauses
  while a book is open (UX-7).
- **Reader chrome:** populated is shown; worst case is long title; empty is no chapters;
  loading is none, because the chrome opens only over a page already shown; error is
  none, because the chrome raises actions and shows no result of its own; indexing is
  none (UX-7).
- **Quick panel:** populated is open; loading is Wi-Fi connecting; error is the state of
  that name; worst case is the error toast with a 32-character network name; offline is
  Wi-Fi off, the one exception to the note above; empty is none, because the controls are
  fixed; indexing is none, because the panel shows no library data.
- **Book sheet:** populated is in progress; worst case is the state of that name; loading
  is the worst case's placeholder, which also stands for a cover not decoded yet; empty
  is none, because a sheet always belongs to one book; error (an action that fails) is
  deferred to E5; indexing is the worst case's file-name-only title.
- **Text sheet:** populated is open; worst case is the state of that name; loading is
  applying; empty is none, because the bundled fonts are always listed; error (a card
  font that cannot be loaded) is deferred to E6; indexing is none (UX-7).
- **Settings:** populated is groups and one page per group; worst case is the state of
  that name; loading and empty are none, because the rows are fixed and held in memory;
  error is deferred to the epic that builds each row's action; indexing is none, because
  Rebuild index starts it and the Library shows it.
- **First-run setup, No SD card, Low battery and Crash report:** populated is every state
  listed; worst case is none beyond the Vietnamese render, because the copy is fixed;
  loading, empty, error and indexing are none, because these screens show nothing that
  loads, can be absent or can fail.
- **Sleep screen:** populated is the current book's cover with title and progress; worst
  case is a 120-character title with no cover; loading is the placeholder for a missing
  cover; empty is no book; error and indexing are none, because the screen is drawn once
  from what is already known.
- **Firmware update:** populated is update found; loading is installing; error is failed
  and invalid file; worst case is none beyond the Vietnamese render; empty is none,
  because the screen opens only when an update file exists; indexing is none.

### 3.9 Approval and the binding record

**Owner gates.** The look pick and each board's approval are the owner's decisions and
cannot be automated. Work runs up to a gate and stops there. Boards are shown in this
order: Home, Components, Library, Reading page, Reader chrome, Text sheet, Quick panel,
Book sheet, Settings, then the six system screens.

**Approving.** When the owner approves one or more boards, `bash tools/dink/boards
--approve <board>... --words "<the owner's words>"` copies those boards' images into
`docs/dink/boards/<board>/`, writes a manifest of their SHA-256 values, and writes each
board's row in `docs/dink/boards/approvals.md`: board, state `approved`, date, the owner's
words quoted, and the manifest's hash. The command is run only with words the owner said
in the conversation. The record of consent is the quoted words and the commit; the hash
only shows that the row and the images belong together.

**Line endings.** E1 adds `.gitattributes` files under its own roots:
`docs/dink/boards/.gitattributes` and `test/dink/.gitattributes` hold `* text eol=lf`
followed by `*.png binary` and a `binary` line for the fixture image format, and
`src/dink/.gitattributes` holds `*.ttf binary` and `*.otf binary`. The manifest hash is
taken over the file's bytes, so every platform must check out the same bytes.

**Changing an approved board.** While later boards are built, shared components keep
changing, and every board that uses them changes with them. The commit that causes such a
change also runs `bash tools/dink/boards --update <board>...`, which replaces the
committed images and manifest and sets the row to `pending`, keeping the earlier approval's
date and words beside it. A pending board is honest and green: its committed images equal
a fresh render, and the row says the owner has not seen them yet. The owner clears pending
boards in one sitting. `--update` on an approved board also writes into the row the
commit that HEAD names at that moment, which still holds the approved images; a later
`--update` on a pending board keeps it. The gallery shows each pending state beside the
image last approved, read from that commit with `git show`. If the commit is no longer in
the repository, the gallery says so and shows the pending image alone.

**Checking.** `bash tools/dink/boards --check` renders every board that has a row and
fails, naming the board and the states, when:

- a fresh image's decoded pixels differ from the committed one's, which means a change
  reached the UI without `--update`;
- a catalogued state, theme or language of that board has no committed image;
- a row's hash does not match its manifest;
- a committed image's SHA-256 differs from its manifest entry, the manifest lists an image
  that is absent, or the board's folder holds an image the manifest does not list;
- a row, a folder under `docs/dink/boards/` or a committed image names a board or a state
  the catalogue no longer has.

For each differing state it writes the fresh image and a difference image under
`build/dink/boards/diff/` and prints the count of differing pixels and their bounding box.
This check is a test of the `test/dink` project, so it runs inside the `host-tests` step of
`tools/dink/check` on every change, locally and in CI.

**Closing.** `bash tools/dink/boards --approved` exits 0 only when every catalogued board
has a row in state `approved` and passes `--check`. E1's last task adds it to
`docs/dforge/gates.md` as a third gate, applying to changes under `src/dink/`,
`lib/Dink*/`, `test/dink/`, `tools/dink/simulator/` and `docs/dink/boards/`, and to a
change of the `freeink-sdk` commit. It is evaluated when a change is closed for merge,
not at each commit: commits with pending boards land on the working branch, as the
paragraph above allows. The gate declares no `Tier`, which dforge reads as `branch`: it
runs before the final review and before a merge, never as a per-task check. From then on a later epic that adds or changes a screen or a state
cannot merge with a board pending or missing, which is the product spec's design-first
rule made checkable.

**Size.** One full set is about 300 images. A 4-bit PNG of a mostly flat screen is an
estimated 10 to 30 KB and one with covers up to about 100 KB, so a full set is an
estimated 5 to 15 MB, and an update commits only the images that changed. They stay in
plain git. If `docs/dink/boards/` passes 200 MB of history, moving it to Git LFS is
raised with the owner.

### 3.10 Checks, toolchain and documents

- **Host tests.** The `host-tests` step of `tools/dink/check` also configures, builds and
  runs the CMake project at `test/dink` when it exists. The step count and the six result
  lines do not change. In `--measure` mode against an upstream tree the project is absent
  and is skipped.
- **Static analysis and format.** `src/dink/` is covered by the existing `format` and
  `static` steps and must pass them with no baseline entry.
- **Toolchain.** `tools/dink/setup` installs SDL2 from MSYS2 on Windows with the other
  host packages and verifies that SDL2 2.x is present, as it does for zlib and expat. No
  exact version is pinned: the window is outside the pixel path. On Linux SDL2 is
  optional: the window is built only where SDL2 is found, and the board runner never
  needs it.
- **CI.** `dink-ci.yml` uploads `build/dink/boards/` when the check job fails, so a
  difference that appears only on Linux can be looked at.
- **Documents.** `docs/dink/development.md` gains the two commands and their green
  criteria. `docs/dink/design-system.md` is new. The UI profile's Harness and UI test
  runner lines are updated to the simulator and `bash tools/dink/boards --check`.

### 3.11 Errors

| Situation | Behaviour |
|---|---|
| Unknown screen, state, theme or language | exit non-zero, list the valid names, write nothing |
| A font file is missing or unreadable | exit non-zero, name the file |
| SDL2 is not installed and the window is asked for | exit non-zero, say that `tools/dink/setup` installs it |
| A fixed label does not fit | the render succeeds and records it; the truncation test fails and names the label, state and language |
| A target is smaller than 104×104 px or closer than 16 px to another (keyboard keys are measured against 3.5's exception) | the render succeeds and records it; the ergonomics test fails and names the target |
| A committed image differs from a fresh render | `--check` fails, names the board and states, prints the pixel count and bounding box, and writes the fresh and difference images |
| A board with a row gains a state that has no committed image | `--check` fails and names the state |
| `--approve` names a board with a failing truncation or ergonomics record | refused, nothing is copied |

### 3.12 Handed to later epics

- **Fonts on the device.** The bundled TTF files do not fit the app slot's headroom. E4
  decides where the device loads them from (the `spiffs` partition or the card) before it
  wires the first screen.
- **16 levels on the device.** E4 adds the hook that sets `-DFREEINK_UI_GRAY16=1` for
  `metalio_eink4_plus` in `platformio.ini` and lists it in `docs/upstream-hooks.md`. The
  SDK notes that this path is covered by host tests only, so E4's first screen is also its
  first proof on the panel.
- **Glyph cost.** First-use rasterisation time on the S31 is unmeasured; E4 measures it
  against S5. If E4 finds run-time rasterisation too slow, glyphs cached or pre-baked from
  the same engine and options give the same pixels, so the choice can be reversed without
  touching the boards.
- **The reading page.** E6 re-boards it from the real EPUB engine and gets the new board
  approved before building the reader. The boards that show the page behind them (Reader
  chrome, Text sheet, Quick panel) go pending with it and are approved in the same
  sitting. E6 also boards chrome and sheets over a landscape page.
- **Edge dead band and the keyboard.** E4 decides whether the 24 px dead band applies
  outside the reading page. If it does, the first and last key of each keyboard row lose
  24 of their 68 px, so E4 exempts the keyboard rows or re-boards the keyboard.

## UI/UX contract

**UI/UX depth:** product — the design system, harness and state boards for a new surface family

IDs are the product spec's (section 8.6) and keep their numbers. E1 delivers the items
below; every other item belongs to the epic the product spec's section 10 names.

### UI

- **UI-1** — Design tokens: `src/dink/ui/DinkTokens.h` defines the sizes of product spec
  8.2, the type weights, the chrome smoothing switch and the focus ring style. The black
  and white chrome colours are ink and paper (`Tone` in `src/dink/ui/Theme.h`), black on
  white in Light and swapped in Night; the font roles for the two bundled families are
  `FontRole` in `src/dink/ui/Fonts.h`. No view or component holds a raw size or colour
  (3.4).
- **UI-2** — Component set: the seventeen components and four basics of 3.5, each
  rendered on the Components board, a component in every control state 3.5 lists for it.
  Every screen is built only from them. Board: `docs/dink/boards/components/`.
- **UI-12** — State boards: one board for each of the fourteen screens of UI-3 to UI-10,
  showing every state of 3.8, rendered by the simulator from the real views at 684×1216.
  Boards: `docs/dink/boards/<screen>/`.

### UX

- **UX-12** — State matrix: for each boarded screen, every state of the product
  catalogue (loading, empty, populated, worst case, error, offline, low battery, no SD
  card, indexing) is a state in 3.8, or is recorded in 3.8's state matrix as none or as
  deferred to a named epic, with its reason.

### Output promise

| ID | Promise |
|---|---|
| OP-1 | The boards are binding. A later epic's built screen matches its board in components, tokens, hierarchy and copy; because the board is rendered from the same view, a pixel difference is a failed check until the owner approves it |
| OP-2 | Every board is proven at 684×1216 in Light and Night; the Reading page also at 1216×684. Landscape for any other screen is out of scope in E1 |
| OP-3 | Boards are proven with the worst-case dataset of 3.6 |
| OP-6 | Declared deviation: no animation and no scrolling anywhere. Lists page. A view has no time input |

Not proven in E1, by design: OP-4 (flows by touch only and keys only) and OP-5 (device
budgets). E1 builds no flow and nothing runs on the device.

## 4. Out of scope

- The input model, navigation, the edge dead band and tap zones (E4, E6).
- Data services, the library index and cover decoding (E5).
- The real EPUB text block, vector reader fonts on the device and text selection (E6).
- Running anything on the device, and where fonts live in flash (E3, E4).
- Boards for Stats, Transfer, the reader's sub-screens, whatever the chrome's Light
  control opens, and the power sheet (their own epics).
- Night as a setting the user can switch (E4); E1 only renders both themes.
- Completing the string tables across the product (E4).
- A whole-firmware simulator.

## Acceptance

A1. [test, high] After `tools/dink/setup`, `bash tools/dink/boards` exits 0 on Windows and on `ubuntu-latest` and writes one 4-bit grayscale PNG for each catalogued combination of state, theme, language and orientation to `build/dink/boards/`, each 684×1216, with the Reading page's landscape states at 1216×684.
A2. [demo, high] `bash tools/dink/sim home` opens a window showing Home at 684×1216; pressing the mouse on a shelf tile shows its pressed highlight, the mapped keys move the focus ring in reading order, and the state, theme and language keys switch what is shown.
A3. [test, neg, high] The simulator exits non-zero, lists the valid names and writes no image when given an unknown screen, state, theme or language; it exits non-zero and names the file when a bundled font is missing; on a build without SDL2 the window command exits non-zero and names `tools/dink/setup`.
A4. [test, high] Rendering is deterministic: two renders of the same state, theme, language, orientation and input script are pixel-identical, and the images rendered on `ubuntu-latest` are pixel-identical to those rendered on Windows.
A5. [test, high] UI-1: `DinkTokens.h` holds the values of product spec 8.2: touch target 104 px, target gap 16 px, text sizes 26, 34, 44 and 56 px, screen margin 32 px, reader text 28 to 72 px in steps of 2 with 44 as default, reader margins 24 to 96 px, edge dead band 24 px.
A6. [test, neg, high] UI-1: the raw-value lint fails for a view or component file that holds an integer literal above 2 or names a toolkit colour, and passes on the finished tree.
A7. [test, high] UI-1: every board state rendered with chrome smoothing off holds, in Light and in Night, level 0 or level 15 at each pixel outside the recorded image and reading-text rectangles, and its record equals that of the board image; in the board image a recorded image rectangle holds the same levels in Light and in Night; and Home's board image, rendered with smoothing on as every board is (owner, 2026-12-04), holds at least one chrome pixel from level 1 to level 14.
A8. [test, neg, high] No file under `src/dink/ui/` or `src/dink/screens/` includes an Arduino, ESP-IDF, hardware-layer or upstream `src/` header, defines a global object with dynamic initialisation, declares a `float` or `double`, or defines `FREEINK_UI_GRAY16`. No file under `tools/dink/simulator/` or `test/dink/` that takes part in rendering declares a `float` or `double` either.
A9. [test, high] UI-2: the Components board holds an image, in Light and Night, of each of the seventeen components in each control state 3.5's table lists for it.
A10. [test, neg, high] UI-2: no file under `src/dink/screens/` calls a drawing primitive of the canvas or the toolkit; views call components, layout helpers and the four basics of 3.5 only.
A11. [test, neg, high] UI-12: in every catalogued state and both languages, each interactive target's hit area is at least 104×104 px and no two hit areas of the same layer are closer than 16 px; keyboard keys are checked against 3.5's exception instead.
A12. [test, high] UI-12: the catalogue holds the Components board and one board for each of the fourteen screens, with every state named in 3.8.
A13. [test, high] UX-12: for each boarded screen, each of the nine catalogue states is a rendered state, or is recorded in 3.8's state matrix as none or as deferred to a named epic, with a reason; the gallery shows the matrix.
A14. [test, high] OP-3: the seeded generator yields the same 5,000 book records on every run, including a 120-character title, Vietnamese and English titles, a book with no cover, a book with no metadata, the record of a 3 MB single-chapter book, a title with a character outside both fonts, one Vietnamese title in decomposed form (base letters followed by combining marks), and an empty card; each state the matrix names as a worst case that shows book data is built from it and renders without error, and the title holding a character outside both fonts draws the missing-glyph box.
A15. [test, neg, high] UI-12: no fixed UI label is truncated in any catalogued state, in English or in Vietnamese, including the states that have no Vietnamese image; book titles, authors and network names may be.
A16. [test, high] OP-2: every catalogued state has a 684×1216 image in Light and in Night, and every Reading page state also has a 1216×684 image in both themes.
A17. [test, neg, high] OP-6: every list state with more items than fit shows a pager and no scroll indicator, and no view takes a time input.
A18. [demo, high] UI-12: `build/dink/boards/index.html` opens from disk and shows one page per board, each state at 684×1216 labelled with its name and contract IDs, with the Light and Night switch and the language switch working, the Reading page's text block labelled as a stand-in, a Copy page listing every string in English and Vietnamese, and a state that differs from its approved image shown beside that image.
A19. [test, confirmed] UI-2: the component set is the thirteen components UI-2 names plus Button, Header bar, Confirm dialog, and Search field and keyboard.
A20. [demo, high] The look round shows Home in three looks at 684×1216 in 16 grays, the owner's pick is recorded in the UI profile with the owner's words, `DinkTokens.h` holds the picked look, and the other variants are gone from the tree.
A21. [demo, high] OP-1: the owner has approved every board, and `docs/dink/boards/approvals.md` holds one row per board in state `approved` with the date, the owner's words and the manifest hash.
A22. [test, high] OP-1: `bash tools/dink/boards --approved` exits 0 on the finished branch, and exits non-zero naming the board when a catalogued board has no row or a row in state `pending`.
A23. [test, neg, high] OP-1: with one token changed in a scratch copy of the tree, `bash tools/dink/boards --check` exits non-zero, names the boards and states that changed, prints each one's differing pixel count and bounding box, and writes its fresh and difference images; it also exits non-zero when a row's hash does not match its manifest, and when a board with a row has a catalogued state with no committed image; it also exits non-zero when a committed image's hash differs from its manifest entry, and when an image is committed for a state the catalogue does not have.
A24. [test, neg, high] `bash tools/dink/boards --approve` refuses a board that has a truncation or ergonomics failure, and copies nothing.
A25. [test, high] `tools/dink/check` exits 0 on the finished branch on Windows and on `ubuntu-latest`, still prints six result lines, and its `host-tests` step runs the `test/dink` project, the board check included.
A26. [test, high] `tools/dink/build` exits 0 on the finished branch and `firmware.bin` is at most 4,096 bytes larger than the build of `a2ce5312`; `tools/dink/hooks-audit` passes with no new hook and the `freeink-sdk` commit is unchanged.
A27. [test, confirmed] UI-1: the chrome has one fixed text scale, the four sizes of product spec 8.2, and no UI text-size setting; UX-13's "largest UI text size" is read as the 56 px heading size.
A28. [demo, high] `docs/dink/development.md` documents `tools/dink/boards` and `tools/dink/sim` with their green criteria, `docs/dink/design-system.md` describes the tokens, the components and how to add a screen with its board, and `docs/dforge/gates.md` declares the boards gate, `dink-ci.yml` uploads `build/dink/boards/` when the check job fails, and the UI profile's Harness and UI test runner lines name the simulator and `bash tools/dink/boards --check`.
A29. [test, high] UI-12: the states the state matrix names as populated or worst case are also rendered in Vietnamese, and every string a boarded view uses has an English and a Vietnamese entry.
A30. [test, confirmed] UI-2: the on-screen keyboard is QWERTY with ten keys per row across the full 684 px width of the screen, each key's hit area at least 64 px wide and 104 px tall with no gap between keys, and it has no diacritic keys.
A31. [test, high] OP-1: in a scratch copy, after a token change and `bash tools/dink/boards --update` for the affected boards, `--check` exits 0, those boards' rows read `pending` with the earlier approval's date, words and commit kept, and `--approved` exits non-zero naming them.
A32. [test, high] The `FREEINK_FONT_*` definitions the simulator and `test/dink` compile the font engine with equal those `pio project config` reports for `metalio_eink4_plus`, and the host build fails when they differ.
A33. [test, high] `src/dink/assets/fonts/` holds only font files a font role names, `Bitter-wght.ttf` and `Literata-Regular.ttf`, and each family's Open Font License text.

## Riskiest assumption

That the SDK's UI toolkit and font engine, unmodified and built with the installed host
compiler (MSYS2 UCRT64 GCC 16.2.0 on 2026-12-04; `tools/dink/setup` checks only that g++
accepts C++20), can render Crossdink's screens on this Windows machine in 1-bit and 16
levels with Vietnamese text. If they could not, approach A would not exist and the simulator
would have to stub the hardware layer.

Evidence, all run on 2026-12-04 with MSYS2 UCRT64 GCC 16.2.0 from `tools/dink/env.sh`,
building into the session scratchpad:

- `c++ -std=c++17 -I<FreeInkUI>/include <FreeInkUI>/src/FreeInkUI.cpp
  <FreeInkUI>/tools/render_gallery.cpp` compiled and ran in about 4 s and wrote the
  toolkit's seven gallery pages and 37 component images.
- The toolkit's host test built with `-DFREEINK_UI_GRAY16=1` reported
  `322491 checks, 0 failed`.
- A throwaway program against `TtfFont` rasterised U+1EC7 (ệ) and U+01B0 (ư) at 44 px
  from the SDK's DejaVu Sans fixture.
- The seventeen FreeType sources and `FtFont.cpp` compiled and linked with auto-hinting
  and monochrome on; `FtFontMinimalTest` loaded the face and rasterised (5 of 7 checks; the
  two that failed assert that those options are absent, and they were compiled in). The
  design itself uses the firmware's option set, which has monochrome off (3.3).

Still unverified, and not able to sink the design:

- Pixel identity between Windows and `ubuntu-latest` (A4). The render path is integer-only
  by rule (3.2), so it should not depend on the compiler, and the plan's first task
  verifies it on both platforms before any board is approved. If it fails all the same,
  the comparison of committed images runs on Windows only and Linux runs every other test;
  that rewrites A4 and A25 and needs the owner's yes.
- How legible Bitter is at 26 px with smoothed edges. The look round showed it, and the
  owner approved it on 2026-12-04.
- The design's own parts joined end to end: a bundled face through `FtFont` built with the
  firmware's option set, the cut to solid ink, and `DisplayTarget` with the 16-level
  frame. The evidence above shows each part alone. The plan's first task renders "Số Đỏ"
  in the interface face at 26 px and at 56 px this way and writes the PNG before anything
  else is built.

## Critic findings

One round by `dforge:judge-opus` on 2026-12-04; the report is
`.dforge/critic-2026-12-04-e1-ui-design-system-design-report.md`.

- **Blocker, fixed — a QWERTY keyboard cannot meet the 104 px target rule at 684 px.**
  3.5 now states the keyboard exception with its key size, 3.4 and A11 name it, search is
  stated to need no diacritic keys, and A30 puts the exception to the owner with the
  five-column grid as the alternative.
- **High, fixed — the toolkit's 16-level path is not compiled in the firmware build.** 3.3
  now puts the canvas's 16-level branch behind `#if FREEINK_UI_GRAY16`, bans defining the
  macro under `src/dink/` (A8), and 3.12 names the `platformio.ini` hook and E4 as the epic
  that adds it. The claim that the device already runs the boards' drawing code is gone.
- Medium, fixed — pixel-exact checks forced an owner round-trip per shared change: 3.9 adds
  the `pending` state and `--update`, and `--approve` takes several boards (A31).
- Medium, fixed — a state with no approved image, and the gate's paths: `--check` fails on
  it, and the gate covers `test/dink/`, `tools/dink/simulator/` and the SDK commit.
- Medium, fixed in part — the Linux compiler is not pinned: the render path is integer-only
  by rule (3.2, A8) and the fallback is now defined; the runner image is not pinned.
- Medium, fixed — a failed board check left no images in CI: `--check` writes fresh and
  difference images and CI uploads them.
- Medium, fixed — focus and pressed states were not render inputs: a board state carries
  an input script (3.2, A4).
- Medium, fixed — FreeType options were not tied to the firmware's: 3.3 reads them from
  `platformio.ini` and thresholds without the monochrome rasteriser.
- Medium, fixed — a committed 3 MB book and dataset: the generator is committed, not its
  output, and no book file exists in E1 (3.6, A14).
- Medium, fixed — image weight in git was not estimated: 3.9 gives the estimate and the
  point at which Git LFS is raised.
- Medium, fixed — how the 16 px gap is measured: 3.4 defines the hit area.
- Nit, fixed — large chrome glyphs kept gray edges: Crossdink's glyph source thresholds
  any size (3.3).
- Nit, fixed — the raw-value lint's file set: `src/dink/screens/` and
  `src/dink/ui/components/` (3.4).
- Nit, fixed — no 4-bit PNG writer exists in the repository: 3.2 names the chunk writer
  over the vendored miniz source (corrected by a review ruling below).
- Nit, fixed — what the manifest hash proves: 3.9 describes it as a consistency check.

## Review rulings

One round by `dforge:judge-fable` on 2026-12-04; the report is
`.dforge/spec-review-2026-12-04-e1-ui-design-system-design-1-report.md`. It left no
Blocker or High finding open, so no second round ran. Every ruling below is applied.

- Keyboard exception: sufficient with one fix; the keyboard runs the full 684 px width for 68 px keys, 3.11 names the exception, and 3.12 hands the edge dead band question to E4.
- 16-level path not compiled in the firmware: sufficient; 3.1 now excepts the canvas 16-level branch from the compiles-for-the-device claim.
- Critic Medium and Nit answers: spot-checked and present; three incomplete ones are ruled separately (PNG writer, FreeType option tie, pending board image).
- UX-12 state matrix was missing: 3.8 gains the matrix and three worst-case rows; A13, A14, A29 and the contract line are reworded to it.
- Component set could not draw the boards under A10: 3.5 adds four basics (label, rule, icon, image) placed by layout helpers; A10 and the UI-2 line name them.
- Toolkit components paint grays that A7 forbids: 3.5 states that a component uses the toolkit only where it paints 1-bit; the disabled treatment joins the look round.
- The check did not tie committed images to the manifest: 3.9 and A23 add the image hash, missing image, unlisted image and stale name failures.
- Line endings could break hashes across platforms: 3.9 adds gitattributes files under the Crossdink roots.
- Vietnamese was checked in fewer states than claimed: every state is laid out and tested in both languages, and the gallery gains a Copy page (3.8, A11, A15, A18).
- OP-1 is tightened against the product spec: recorded in Decisions as a strict reading, with the product spec amended on approval.
- A9 could not be proven: the table in 3.5 lists the control states of each component.
- PNG writer cannot use the firmware miniz build: the simulator compiles the vendored miniz source with deflate, and the check compares decoded pixels through a matching reader.
- What builds the simulator was unstated: a CMake project built with Ninja and shared with the tests; the dataset is generated at run time.
- Boards gate missed the boards folder and its timing: the gate covers the boards folder and is a branch-tier gate, run before the final review and before a merge.
- Read from git history gave no way to find the approved image: an update records the commit that holds the approved images (3.9, A31).
- Library worst case named an impossible pager count: the pager shows the count the page size gives.
- SDL2 and compiler pin wording did not match the setup script: SDL2 2.x is verified without an exact pin, and the compiler is called installed, not pinned.
- Integer-only rule missed render code outside the source tree: A8 covers the simulator and test code, and the generator uses its own integer generator.
- Design promises without acceptance: A32 (font option tie) and A33 (bundled fonts) are added, and A3, A7, A14, A18 and A28 are extended.
- A1 implied every state in every language: reworded to each catalogued combination.
- Riskiest assumption: right, with one gap; the end-to-end chain is listed as unverified and is the first task of the plan.
- Firmware size budget measured only at the end: the first commit under the source root and each board approval measure it.
- Two surfaces were in neither list: the Light control and the power sheet are named out of scope.
- Chrome hinting mode and threshold were unstated: both are tokens fixed by the look round, starting from Light auto-hinting and a half-coverage cut.
- No decomposed Vietnamese title in the dataset: one is added (3.6, A14).
- Missing-glyph rule above U+FFFF: such a character draws the toolkit question mark.
- Three subcommands were never named: the phrase is removed.
- What a board depicts: the settled 16-level frame (3.8).
- Font slots: the reading role is assigned to one of the eight slots per render.
- Boards that show the page behind them go pending with the reading page in E6.
- A26 tag: the neg tag is removed.
- Settings rows for features not built yet: E4 leaves them out through a board update.
- Binary files under the tools root need a binary line in its gitattributes file.
- A30 question now gives the key width in millimetres; A19 and A27 are well posed.
- Run-time chrome text from the bundled fonts: stands; reversible through cached or pre-baked glyphs from the same engine.
- 16-gray images in a Crossdink layer beside the toolkit: stands.
- Approved images committed in plain git: stands.
- Light and Night for every state, Vietnamese for populated and worst case: stands as amended by the state matrix and Vietnamese coverage rulings.
- Crossdink string table under the source root: stands.
- SDL2 for the window and no window in CI: stands.
- No landscape boards for chrome and sheets in E1: stands.
- Decisions, requirements and scope: confirmed with no change.

Undecided, asked at the spec review: the on-screen keyboard (the same question as A30).
The owner chose QWERTY (see Decisions).

Two unknowns the review named are settled: `a2ce5312` is the commit E1 started from
(`git log`), and a gate with no `Tier` is a branch gate (dforge's running-gates skill).
