# Crossdink — product design

**Date:** 2026-12-03
**Status:** approved by the owner on 2026-12-03. Asked "Do you approve the spec and roadmap, or what should change?", the owner answered "1. Yes"
**Device:** Metalio E-Ink 4 Plus (one unit, the owner's)

## 1. Problem

The owner reads daily on a Metalio E-Ink 4 Plus running CrossPink, a closed-source
CrossPoint derivative (`ttakashinn/crosspink-releases` publishes binaries only; its README
states the source is not published). The owner cannot fix or change it, and it has these
problems in daily use:

- Library indexing of about 5 GB of EPUBs on the SD card takes "forever".
- Touch is unreliable.
- The UI is not visually appealing, and it is hard to manage the books currently being read.
- Ghosting and flashing on the display.
- Battery drain.

The goal is a firmware the owner controls completely: maintainable mostly by directing
Claude, customisable at will, and at least as reliable, stable and fast as what it replaces.
It is a reader first, so the UI and UX are designed before anything else is built.

## 2. Research summary

### 2.1 The device

| Part | Detail |
|---|---|
| SoC | ESP32-S31, RISC-V, 16 MB flash, 16 MB octal PSRAM at 200 MHz. A preview target in ESP-IDF 6.1 |
| Panel | 4.7 inch parallel e-paper, 1216×684 native, 684×1216 portrait, 297 PPI, 16 gray levels, EPDiy-style driver, TPS65185 supply |
| Touch | FT6336U capacitive, two-point; three touch "bezel keys" below the glass (HOME, PREV, NEXT) |
| Keys | Volume +, Volume −, Power, BOOT (used as a shortcut key) |
| Light | Cool and warm frontlight channels |
| Sensors | SC7A20H accelerometer, PCF8563 clock, BQ27220 fuel gauge, CX25601N charger |
| Audio | BH1098G Bluetooth-audio module on UART plus I²S, speaker amplifier, microphone |
| Other | Vibration motor, microSD on SDMMC, USB-C (serial/JTAG and mass storage), about 1870 mAh usable battery (vendor measurement) |

### 2.2 Firmware landscape (read on 2026-12-03)

| Firmware | Source | Assessment |
|---|---|---|
| Vendor stock (`CloudZao/Metalio-E-INK4-Plus`, v2.0.86) | Open, MIT, ESP-IDF 6.1 + LVGL | Complete hardware support and the best board documentation. Built around cloud AI and to-do apps; the reader is one app of six. Reference for power policy, waveforms, charger and audio protocol |
| CrossPoint upstream, branch `feat-metalio-eink4plus` | Open, MIT (binary is GPLv3 through wolfSSL) | Official Plus support in progress, 88 commits in the last month, beta firmware released. Board code lives in the shared FreeInk SDK. **Chosen base** |
| CrossMux (`0x1abin/crossmux`) | Open | Plus in the nightly channel. About 467,000 lines, many China-market features. Has an SDL host simulator worth borrowing |
| bartiprime `metalio-crosspoint-public` | Open snapshot | One-person port needing a vendor ESP-IDF tree and a Windows-only build. Valuable engineering notes on standby and wake |
| CrossPink (current) | Closed | Cannot be forked. Feature reference only |
| TingQuS1, dpReader | Community stock build; repository gone | Not usable as a base |

### 2.3 What the research says about each complaint

| Complaint | Cause found in the open base (CrossPink's own code cannot be read, so this is inference for CrossPink and fact for the base) | Fix direction |
|---|---|---|
| Slow indexing | The index is one synchronous walk of the whole card on the UI thread behind a "Rebuilding" popup. It opens each new EPUB to read title and author. Any transfer marks the whole index dirty. It silently stops at 4,096 books | Background, incremental, resumable index with no practical cap; the shelf is usable while it runs |
| Unreliable touch | Tap highlight after 240 ms, a gray UI frame takes about 0.4 s, touch is polled from the main loop and taps are lost during stalls, the reader menu sits in a centre tap zone | 1-bit UI chrome for instant feedback, touch sampled on its own task, dead bands and explicit tap zones |
| Poor look, small text | Built-in reader fonts stop at 18 pt rasterised for 150 DPI, about 9 pt on this panel. Home shows one to three recent covers. Several screens are hand-drawn outside the UI toolkit | New visual system sized for 297 PPI, vector fonts with Vietnamese coverage, a Home built around the books in progress |
| Ghosting and flashing | Fast mode is reinforced GC16 on changed pixels, full refresh every 15 pages, VCOM hardcoded at 1200 mV instead of the unit's calibrated value, every non-reader screen drawn in 16 grays | Refresh policy per screen type, the unit's own VCOM, waveform profiles as the vendor has (Clear, Balanced, Fast), flash only when it buys something |
| Battery drain | About 59 mA awake and idle; no light sleep (it corrupts PSRAM without vendor fixes); CPU never below 80 MHz; touch polled every 10 ms; charger never configured; power-off current never measured | Measured power budget, idle states between page turns, standby then power-off, charger setup ported from the vendor |

### 2.4 Gaps in the base against the owner's must-haves

Present: EPUB, TXT, Markdown, KOReader sync, OPDS, Calibre wireless, Wi-Fi web transfer with
WebDAV, StarDict dictionary, bookmarks, clippings, Bluetooth page-turner, frontlight panel,
clock, Vietnamese UI translation and Vietnamese glyph coverage.

Absent: reading statistics, any audio, text-to-speech, Vietnamese hyphenation (not needed:
Vietnamese breaks at spaces), PDF, a host simulator.

## 3. Users and top tasks

One user: the owner, reading English and Vietnamese EPUB and TXT, on one device, holding it
in one hand, switching freely between touch and keys.

1. Pick up the device and continue the current book within seconds.
2. See every book in progress and switch between them.
3. Find a book among several thousand and start it.
4. Read comfortably for hours: good type, clean pages, no accidental page turns.
5. Mark books finished, remove them from the reading shelf, delete them.
6. Adjust light and text without leaving the page.
7. Send books to the device and keep progress in sync (later milestone).
8. See reading statistics (later milestone).
9. Listen: audiobooks and read-aloud (later milestone).

## 4. Success measures

Baselines are unknown until milestone M1 measures them on the device, so each target below is
a proposal that M1 either confirms or revises with the owner.

| # | Measure | Target |
|---|---|---|
| S1 | Library screen usable after opening it, at any library size | under 1 s |
| S2 | First index of 5,000 EPUBs | runs in the background; reading is never blocked |
| S3 | Adding one book by any transfer route | appears in the shelf in under 5 s, no full re-walk |
| S4 | Books supported | 20,000, with no silent truncation |
| S5 | Visible acknowledgement of a tap or key press | under 200 ms |
| S6 | Accidental page turns in a one-hour reading session | zero in the owner's acceptance session |
| S7 | Power key press to the reading page after overnight sleep | under 4 s |
| S8 | Charge lost while asleep | under 2 % per 24 h |
| S9 | Reading time per charge, light at 30 %, one page per 45 s | 40 h or more |
| S10 | Unplanned restarts or hangs | zero in a 14-day daily-use soak |
| S11 | Full flash to white while reading | only on the configured interval or on request |
| S12 | Upstream merge | a monthly upstream merge passes all gates within one working session |

## 5. Non-goals

- Devices other than the Metalio E-Ink 4 Plus.
- Public distribution, a web installer, or an over-the-air update service. (Binaries stay
  private, so the GPLv3 source-offer duty that comes with wolfSSL is not triggered.)
- PDF, comics and manga. Revisit after the release milestone.
- Cloud AI, voice assistant, to-do lists, weather, camera, 4G modem, app store, games.
- UI languages other than English and Vietnamese.
- Rewriting the EPUB engine or the panel driver. Both are reused and tracked upstream.

## 6. Constraints

- **Base:** CrossPoint `feat-metalio-eink4plus` with the FreeInk SDK submodule (owner's
  decision). PlatformIO Core 6.2+, pioarduino 61.04.00-RC1, ESP-IDF 6.1, on Windows 11.
- **Toolchain coupling:** the bootloader must come from the same ESP-IDF build as the app,
  otherwise the panel stream fails. Bootloader and app are always built and flashed as a pair.
- **One device, no spare:** every flash must be recoverable. A verified full 16 MiB backup
  and a rehearsed restore come before the first write.
- **Partition layout:** the base uses two 6.25 MB app slots; CrossPink and stock use others.
  Moving is a one-time full-flash migration.
- **Maintainer:** the owner directs, Claude implements. The code must stay small, layered and
  covered by host tests so that changes are safe without deep embedded expertise.
- **Licences:** CrossPoint and FreeInk SDK are MIT; the EPDiy fork is LGPL-3.0; gray8
  waveforms are Apache-2.0; the vendor touch firmware blob is not redistributable. Fonts
  added must be under the Open Font License.

## 7. Architecture direction

### 7.1 Repository and upstream strategy

- This repository becomes a fork of `crosspoint-reader/crosspoint-reader`, started from
  `feat-metalio-eink4plus`. `freeink-sdk` becomes a fork of `Free-Ink/freeink-sdk`, kept as
  the submodule.
- Branches: `upstream` mirrors upstream untouched; `main` is Crossdink. Upstream is merged
  into `main` on a monthly cadence, and sooner for a fix that matters. When the Plus branch
  lands in upstream's main line, `upstream` follows that instead.
- **Additive rule:** Crossdink code goes in new folders (`src/dink/` for screens and policy,
  `lib/Dink*/` for libraries, `test/dink/` for host tests). Upstream files get the smallest
  possible hook edits, each marked and listed in `docs/upstream-hooks.md`, so a merge
  conflict is always small and expected. Upstream code for other devices is left in place
  and simply not built.
- Hardware work that upstream wants (charger setup, standby, audio profile) is written in
  the SDK fork behind the Plus device flag and offered upstream, which shrinks the fork.

### 7.2 Layers

```
 Screens and flows        src/dink/screens      Home, Library, Reader chrome, Quick panel, Settings, Stats
 Design system            src/dink/ui           tokens, components, focus and gesture rules (on FreeInkUI)
 Services                 lib/DinkLibrary       background index, shelves, search
                          lib/DinkStats         reading sessions and aggregates
                          src/dink/power        idle, standby, power-off policy
                          src/dink/refresh      refresh policy per screen type
 Reused from upstream     lib/Epub, lib/Txt, lib/GfxRenderer, lib/EpdFont, KOReaderSync, web server, OPDS
 Hardware                 freeink-sdk (fork)    panel, touch, keys, SD, power, light, audio
```

Each service has a plain C++ interface with no hardware includes, so it runs under host
tests and in the simulator.

### 7.3 Host simulator

A desktop build renders the real screens at 684×1216 to a window and to PNG files, with
mouse as touch and keyboard as the device keys. It is the development loop for UI work, the
harness for UI proof, and the way the owner reviews screens without flashing. CrossMux's SDL
simulator is the reference.

### 7.4 Key technical decisions

| Area | Decision |
|---|---|
| Library index | A background task builds an append-friendly index: folder listing first (titles from filenames, shown immediately), then metadata and covers filled in batches. Unchanged folders are skipped by modification time and entry count. A transfer inserts one record. Counts are 32-bit. An interrupted build resumes |
| SD card | Keep 4-bit at 40 MHz, add automatic fallback to 20 MHz then 1-bit on CRC or timeout errors, and a write-verify soak test before trusting it (the vendor runs 20 MHz; CrossMux saw 4-bit write failures) |
| Rendering | UI chrome is black and white with anti-aliased edges (owner, 2026-12-04): a screen shows its 1-bit frame first on the fastest waveform, then settles to 16 levels (about 0.4 s on the stock firmware), where chrome text and rounded corners keep the gray of their edges; gray as a fill stays reserved for covers, images and reader text anti-aliasing |
| Refresh | A policy table per screen type decides fast, cleaning or full refresh. The unit's VCOM is read and used. Waveform profiles follow the vendor's Clear, Balanced and Fast |
| Touch | Sampled on its own task with timestamps; gestures are recognised in one place; a screen change drops queued input |
| Power | Three states: awake-idle (lowest safe clock, slow touch polling between interactions), standby (light sleep with rails parked, instant wake, only after the vendor's S31 sleep fixes are ported and proven), power-off after a timeout (cold boot straight to the page). Charger configured as the vendor does |
| Fonts | Vector fonts rendered at true size for 297 PPI. Bundled: Literata (serif) and Bitter (interface, owner 2026-12-04), both Open Font License with Vietnamese coverage. User fonts from SD stay supported |
| Audio (later) | Port the SDK's existing audio driver from the S3 Metalio to the Plus pins. Text-to-speech starts with a feasibility spike, because no offline engine exists in any firmware studied |
| Crash safety | Keep the crash report screen, enable the unused coredump partition, add a task watchdog on the UI and index tasks, and a boot-loop guard that falls back to Home |

## 8. UI/UX design

**UI/UX depth:** product — a new UI surface family for the device.

### 8.1 Design principles

1. **The page is the product.** While reading, nothing is on screen but the text and one
   quiet footer line. Chrome appears only when asked for.
2. **Books in progress come first.** Home is the reading shelf, not a menu.
3. **Two complete input paths.** Every action works by touch alone and by keys alone, with
   the same result. Nothing is touch-only or key-only.
4. **Instant, honest feedback.** Every press is acknowledged in under 200 ms. Anything
   slower than 300 ms shows progress in place and can be cancelled. No blocking popups.
5. **One way to go back.** Back and Home behave identically on every screen.
6. **Ink-aware.** Black and white chrome, no animation, no scrolling: lists page. A full
   flash happens only when it removes visible ghosting.
7. **Few levels.** Any setting is at most two levels deep; the common ones are on the
   page itself.

### 8.2 Physical ergonomics

At 297 PPI, 1 mm is 11.7 px and 1 pt is 4.1 px.

- Minimum touch target 104×104 px (about 9 mm); 16 px minimum gap between targets.
- A 24 px dead band at the left, right and bottom glass edges ignores taps, to stop
  grip-induced page turns.
- Text sizes: caption 26 px, body 34 px, title 44 px, screen heading 56 px. Reader body text
  ranges from 28 px to 72 px in 2 px steps, default 44 px (about 10.7 pt).
- Screen margins 32 px; reader margins user-set from 24 to 96 px.

### 8.3 Input model

| Control | Everywhere except the reading page | Reading page |
|---|---|---|
| Tap | Activate the target | Zones: left third = previous page, right two thirds = next page, top 15 % = show chrome. Zone layout is configurable, including a left-handed mirror |
| Swipe left / right | Next / previous page of a list | Next / previous page |
| Swipe down from the top edge | Quick panel | Quick panel |
| Long-press | Context sheet for the item | Select text (dictionary, highlight) |
| Volume −, NEXT bezel key | Move focus forward; pages the list at its end | Next page |
| Volume +, PREV bezel key | Move focus backward | Previous page |
| BOOT (shortcut) key | Activate the focused item; long-press opens its context sheet | Show chrome; long-press toggles a bookmark |
| HOME bezel key | Back one level; long-press jumps to Home | Back to where the book was opened from; long-press jumps to Home |
| Power key | Short press sleeps; long-press opens the power sheet (sleep, restart, power off) | Same |

A focus ring is shown as soon as any key is used and hidden after the next touch. Key
assignments can be changed in Settings; these are the defaults.

### 8.4 Screen map

```
 Boot ──► last open book (if one was open at sleep) ──► otherwise Home

 Tab bar (bottom, always the same four):  Home │ Library │ Stats │ Settings

 Home ─────► Reader                       Library ─► Book sheet ─► Reader
   └─ long-press a book ─► Book sheet        ├─ filter, sort, view, search
                                             └─ folders
 Reader ─► chrome ─► Contents │ Text │ Light │ Search │ Bookmarks & highlights │ More
 Anywhere ─► swipe down ─► Quick panel
 Settings ─► group ─► setting            (two levels, never more)
 Transfer (from Library and Quick panel) ─► Wi-Fi web page │ Calibre │ OPDS │ USB drive
 System: First-run setup, Sleep screen, No SD card, Low battery, Crash report, Firmware update
```

### 8.5 Key screens (wireframes, 684×1216 portrait)

```
 HOME                                     LIBRARY
┌──────────────────────────────────┐    ┌──────────────────────────────────┐
│ 21:04                  Wi-Fi 82% │    │ Library                    Search│
│                                  │    │ Reading  Unread  Finished  All   │
│ ┌────────┐ The Left Hand of      │    │ ────────                         │
│ │        │ Darkness              │    │ Sort: Recent ▾        View: List │
│ │ cover  │ Ursula K. Le Guin     │    │ ┌──┐ Dune                        │
│ │        │                       │    │ │  │ Frank Herbert      ▓▓▓░ 62% │
│ │        │ ▓▓▓▓▓▓▓░░░░░░  48 %   │    │ ├──┤ Số Đỏ                       │
│ └────────┘ 12 min left in chapter│    │ │  │ Vũ Trọng Phụng     ▓░░░ 14% │
│            [ Continue reading ]  │    │ ├──┤ Neuromancer                 │
│                                  │    │ │  │ William Gibson         New  │
│ Reading (4)                 All ›│    │ ├──┤ ...                         │
│ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐  │    │                                  │
│ │     │ │     │ │     │ │     │  │    │ Indexing 1,240 of 5,012 ·  ‹ 3/84 ›│
│ │ 62% │ │ 14% │ │  9% │ │  3% │  │    ├──────────────────────────────────┤
│ └─────┘ └─────┘ └─────┘ └─────┘  │    │  Home   LIBRARY   Stats  Settings│
│ Recently added                 › │    └──────────────────────────────────┘
│ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐  │
│ └─────┘ └─────┘ └─────┘ └─────┘  │     READER (chrome shown)
├──────────────────────────────────┤    ┌──────────────────────────────────┐
│  HOME   Library   Stats  Settings│    │ ‹ Back   Dune          Mark  Find│
└──────────────────────────────────┘    ├──────────────────────────────────┤
                                        │                                  │
 READER (reading)                       │   page text stays visible        │
┌──────────────────────────────────┐    │                                  │
│                                  │    ├──────────────────────────────────┤
│   In the week before their       │    │ Ch. 7  ●────────────○────  62 %  │
│   departure to Arrakis, when     │    │ Contents   Aa Text   Light   More│
│   all the final scurrying        │    └──────────────────────────────────┘
│   about had reached a nearly     │
│   unbearable frenzy, an old      │     QUICK PANEL (swipe down, any screen)
│   crone came to visit the        │    ┌──────────────────────────────────┐
│   mother of the boy, Paul.       │    │ Brightness  ○────────●─────      │
│                                  │    │ Warmth      ○───●──────────      │
│ Ch. 7 · 12 min left        62 %  │    │ Wi-Fi  Night  Refresh  Transfer  │
└──────────────────────────────────┘    │ Sleep                    21:04   │
                                        └──────────────────────────────────┘
```

**Book sheet** (long-press or BOOT long-press on any book): cover, title, author, progress,
last read, then actions: Continue / Start, Mark finished, Remove from Reading, Book details,
Delete (asks for confirmation, the only confirming dialog in the product).

**Text sheet** (reader chrome, "Aa Text"): font, size, line spacing, margins, alignment,
with the page behind it re-laid-out live after each change.

### 8.6 UI/UX contract

Item IDs are permanent. Each epic's spec expands the items it delivers into acceptance
statements and state matrices.

#### UI

- **UI-1** — Design tokens: one token file defines sizes (8.2), black and white chrome
  colours, the chrome smoothing switch, the two bundled font families, and focus ring
  style. No screen uses a raw value.
- **UI-2** — Component set on FreeInkUI: status strip, tab bar, hero book card, cover tile,
  book row, segmented filter, pager, sheet, slider row, setting row, toast, inline progress,
  empty-state block, button, header bar, confirm dialog, and search field with keyboard.
  Every screen is built only from these and from four basics that carry no interaction
  (text label, rule, icon, image).
- **UI-3** — Home: status strip, hero card for the current book, Reading shelf, Recently
  added shelf, tab bar, as wireframed in 8.5.
- **UI-4** — Library: heading with search, four-way filter, sort and view controls, paged
  list or cover grid, inline index status, pager, tab bar.
- **UI-5** — Reading page: text block and one footer line (chapter, time left in chapter,
  percentage); footer fields are configurable and can be hidden.
- **UI-6** — Reader chrome: top bar (Back, title, Bookmark, Find), bottom bar (chapter
  scrubber, Contents, Text, Light, More), page stays visible between them.
- **UI-7** — Quick panel: brightness, warmth, Wi-Fi, Night, Refresh, Transfer, Sleep, clock.
- **UI-8** — Book sheet and Text sheet as described in 8.5.
- **UI-9** — Settings: six groups (Reading, Display and light, Controls, Library, Network,
  Device), each one list of setting rows, two levels at most.
- **UI-10** — System screens: first-run setup (language, font, tap-zone hand), sleep screen
  (current cover with progress, or a chosen image), no SD card, low battery, crash report,
  firmware update.
- **UI-11** — Themes: Light and Night (inverted) for every screen; in both, chrome is black
  and white, solid in the 1-bit frame and with smoothed edges in the settled 16-level frame.
- **UI-12** — State boards: one board per screen in UI-3 to UI-10 showing every state,
  rendered by the host simulator at 684×1216.

#### UX

- **UX-1** — Resume flow: power key to the reading page of the last book with no
  intermediate screen; if the book is missing, Home with a toast.
- **UX-2** — Input parity: every action in every flow is reachable by touch alone and by
  keys alone, per the table in 8.3; focus order follows reading order.
- **UX-3** — Back and Home: HOME key and the header Back control go up exactly one level
  on every screen; long-press goes to Home; Back on Home does nothing.
- **UX-4** — Feedback: every press is acknowledged in under 200 ms by a 1-bit highlight;
  operations over 300 ms show inline progress and a way to cancel; no modal wait popups.
- **UX-5** — Reading-shelf management: a book joins Reading when opened past its first
  page; Mark finished and Remove from Reading move it out; each change shows an Undo toast
  for 5 s.
- **UX-6** — Library browsing: lists page, never scroll; filter, sort and view choices are
  remembered; search matches title, author and filename with Vietnamese diacritics folded.
- **UX-7** — Non-blocking index: the Library is usable during indexing; new books appear as
  they are indexed; status is one line; indexing pauses while a book is open.
- **UX-8** — Page turning: tap zones, swipes and keys per 8.3; 24 px edge dead band; a
  second tap within 150 ms of a page turn is ignored; zone layout and left-hand mirror are
  settings.
- **UX-9** — Text settings apply live to the page behind the sheet and are remembered
  globally, with a per-book override.
- **UX-10** — Light: brightness and warmth are reachable in one gesture from any screen
  and by keys from the reader chrome.
- **UX-11** — Refresh behaviour: page turns use the fast waveform; a cleaning refresh runs
  on the configured interval, on chapter change and when chrome closes; Refresh in the
  quick panel forces one.
- **UX-12** — State matrix for every surface: loading, empty, populated, worst case, error,
  offline, low battery, no SD card, indexing, each defined in the epic spec.
- **UX-13** — Copy: plain, sentence case, verbs on buttons, complete English and Vietnamese
  string tables; no truncated labels at the largest UI text size.
- **UX-14** — Sleep and wake: sleep shows the sleep screen within 2 s; wake returns to the
  exact page; reading position is saved on every page turn so a dead battery loses nothing.
- **UX-15** — Destructive actions: only Delete book asks for confirmation; everything else
  is undoable or harmless.

#### Output promise

| ID | Promise |
|---|---|
| OP-1 | Built screens match their state boards in components, tokens, hierarchy and copy. A board is rendered from the same view as the built screen, so a pixel difference on an approved board is a failed check until the owner approves it |
| OP-2 | Proven at 684×1216 portrait for all screens and 1216×684 landscape for the reading page, in Light and Night |
| OP-3 | Proven with the worst-case dataset: 5,000 books, 120-character titles, Vietnamese and English mixed, books with no cover and no metadata, a 3 MB single-chapter book, an empty SD card |
| OP-4 | Every flow walked by touch only and by keys only, in the simulator and on the device |
| OP-5 | Budgets S1, S5, S6 and S7 from section 4 met on the device |
| OP-6 | Declared deviation: no animation and no scrolling anywhere, by design for e-paper |

## 9. Requirements

Each requirement is checkable by a test or a demonstration and belongs to exactly one epic.

**Design and foundations**

- R1. A host simulator builds on Windows and renders any screen at 684×1216 to a window and to PNG.
- R2. The design tokens and component set (UI-1, UI-2) exist and render in the simulator.
- R3. State boards exist for every screen in UI-3 to UI-10 and the owner has approved them.
- R4. The repository is a fork of the chosen CrossPoint branch with `upstream` and `main` branches, the SDK fork as submodule, and the additive-folder rule documented.
- R5. A clean checkout builds the Plus firmware, bootloader included, with one documented command on Windows.
- R6. Host tests and static checks run with one command and in continuous integration.
- R7. `gates.md` declares the gates every later change must pass.
- R8. A verified full 16 MiB backup of the device exists and a restore from it has been performed successfully.
- R9. The unmodified base firmware is flashed and boots on the owner's device, reads an EPUB, sleeps and wakes.
- R10. Baselines are recorded on the device: index time for the owner's library, tap latency, page-turn time, wake time, awake, standby and power-off current, SD read and write speed with error counts.
- R11. The success targets in section 4 are confirmed or revised with the owner against those baselines.

**Shell and input**

- R12. Home, tab bar and status strip are built to UI-3 and are the boot destination when no book was open.
- R13. The input model of 8.3 is implemented once, for all screens, including focus ring behaviour.
- R14. Back and Home behave per UX-3 on every screen.
- R15. Touch is sampled independently of rendering, and tap acknowledgement meets S5.
- R16. The quick panel (UI-7) opens from every screen by gesture and by key.
- R17. Settings are regrouped to UI-9, at most two levels deep, in English and Vietnamese.
- R18. First-run setup and the system screens of UI-10 exist.

**Library**

- R19. The index builds in the background, resumes after interruption and never blocks reading (S2).
- R20. The Library screen is usable in under 1 s at any size (S1) and lists 20,000 books without truncation (S4).
- R21. A book added by any transfer route appears in under 5 s without a full walk (S3).
- R22. Reading, Unread, Finished and All filters, three sorts, list and grid views, and folder browsing work per UI-4 and UX-6.
- R23. Search matches title, author and filename with diacritics folded.
- R24. The book sheet offers continue, mark finished, remove from Reading, details and delete, with undo per UX-5 and UX-15.
- R25. Covers are generated lazily and cached; a book without a cover gets a typographic placeholder.

**Reading**

- R26. The reading page and footer follow UI-5 with bundled vector fonts at the sizes of 8.2 and correct Vietnamese rendering.
- R27. Reader chrome follows UI-6, including the chapter scrubber, contents, bookmarks, highlights and search in book.
- R28. The text sheet changes font, size, spacing, margins and alignment live, with global and per-book memory (UX-9).
- R29. Page turning follows UX-8, and the acceptance session records zero accidental turns (S6).
- R30. TXT files in UTF-8, UTF-16 and Windows-1258 open with correct Vietnamese text.
- R31. Reading position is saved on every page turn and restored exactly after sleep, power loss or a crash.
- R32. Dictionary lookup and clipping from a long-press selection work by touch and by keys.

**Display**

- R33. A refresh policy table drives every screen type, and reading follows UX-11 and S11.
- R34. The unit's calibrated VCOM is read and applied, with a manual override in Settings.
- R35. Clear, Balanced and Fast waveform profiles are selectable, and the owner has chosen the default on the device.
- R36. A panel stream failure recovers to a clean screen without a restart.

**Power**

- R37. The charger is configured at boot to the vendor's values, and charge state is shown correctly.
- R38. Awake-idle current between page turns is reduced, and reading time meets S9.
- R39. Sleep shows the sleep screen, and charge lost while asleep meets S8.
- R40. Wake to the reading page meets S7.
- R41. A battery log (charge, current, state) is recorded and viewable in Settings.

**Storage reliability**

- R42. SD access falls back to slower modes on errors, and a 1 GB write-verify soak passes with zero errors.

**Connectivity**

- R43. Wi-Fi web transfer, Calibre wireless, OPDS and USB drive are reachable from one Transfer screen built from the component set.
- R44. KOReader progress sync works against the owner's server in both directions.
- R45. Wi-Fi is off unless a transfer or sync is running, and the quick panel shows its state.

**Statistics**

- R46. Reading sessions are recorded per book: start, end, pages, with idle time excluded.
- R47. The Stats tab shows today, this week, streak, time per book and estimated time left, by touch and by keys.
- R48. Statistics survive a firmware update and can be exported to the SD card as CSV.

**Audio**

- R49. The audio module is driven on the Plus: speaker and Bluetooth headphone output, volume, and power-down when idle.
- R50. Audiobook folders (MP3 or M4B) play with resume position, chapter list and sleep timer.
- R51. A text-to-speech feasibility report compares on-device and pre-generated options for English and Vietnamese, and the owner has chosen one.
- R52. Read-aloud of the current chapter works with the chosen approach and follows the page.

**Hardening and release**

- R53. Crash reports, coredumps and a boot-loop guard are in place and demonstrated with an induced fault.
- R54. A 14-day daily-use soak finishes with zero unplanned restarts or hangs (S10).
- R55. An upstream merge is rehearsed end to end within one session, with all gates green (S12).
- R56. Firmware updates install from the SD card with automatic rollback to the previous slot on a failed boot.
- R57. A runbook covers build, flash, backup, restore, update, upstream merge and recovery from a bad flash.
- R58. Releases are versioned and tagged with a changelog.

## 10. Epics

| Epic | Title | Requirements | Contract items |
|---|---|---|---|
| E1 | UI design system, simulator and state boards | R1, R2, R3 | UI-1, UI-2, UI-12 |
| E2 | Fork, build and gates | R4, R5, R6, R7 | — |
| E3 | Safe flashing and device baseline | R8, R9, R10, R11 | — |
| E4 | Shell and input | R12–R18 | UI-3, UI-7, UI-9, UI-10, UI-11, UX-2, UX-3, UX-4, UX-13 |
| E5 | Library | R19–R25 | UI-4, UI-8 (book sheet), UX-5, UX-6, UX-7, UX-15 |
| E6 | Reading experience | R26–R32 | UI-5, UI-6, UI-8 (text sheet), UX-1, UX-8, UX-9, UX-10 |
| E7 | Display quality | R33–R36 | UX-11 |
| E8 | Power and storage reliability | R37–R42 | UX-14 |
| E9 | Transfer and sync | R43–R45 | — |
| E10 | Reading statistics | R46–R48 | — |
| E11 | Audio playback | R49, R50 | — |
| E12 | Read-aloud | R51, R52 | — |
| E13 | Crash safety and soak | R53, R54 | UX-12 |
| E14 | Upstream merge rehearsal | R55 | — |
| E15 | Update, runbook and versioning | R56, R57, R58 | — |

UX-12 (state matrix) and the OP items are proven in every UI epic; E13 audits them across
the whole product.

## 11. Milestones

| M | Name | Epics | Exit criteria |
|---|---|---|---|
| M0 | Discovery | — | Brief, users, non-goals and requirement list approved by the owner |
| M1 | Foundations and design | E1, E2, E3 | State boards approved; simulator renders them; base firmware runs on the device from a clean build; backup and restore proven; baselines recorded and targets confirmed; gates green |
| M2 | Daily reader | E4, E5, E6, E7, E8 | The owner switches from CrossPink: S1–S9 and S11 met on the device, every UI contract item proven |
| M3 | Connected | E9, E10 | Books arrive wirelessly and progress syncs; the Stats tab is live |
| M4 | Audio | E11, E12 | Audiobooks play; read-aloud works with the approach the owner chose |
| M5 | Hardening | E13, E14 | 14-day soak clean; induced-fault recovery shown; upstream merge rehearsed |
| M6 | Release | E15 | Version 1.0 tagged; SD update with rollback proven; runbook complete |

Design leads: E1 is the first epic, and no screen is implemented before its state board is
approved. E2 and E3 run alongside it because they do not depend on the design.

## 12. Risks

| Risk | Mitigation |
|---|---|
| Preview toolchain (pioarduino release candidate, ESP-IDF 6.1 snapshot) breaks or shifts | Pin exact versions; bootloader and app always built as a pair; keep the last good toolchain archived |
| One device, bad flash | Verified backup and rehearsed restore before the first write (E3); never flash without the previous image at hand |
| Light sleep corrupts PSRAM on the S31 | Standby is optional: S8 is met by power-off alone. Standby ships only after the vendor's sleep fixes are ported and soak-tested |
| 4-bit SD at 40 MHz unstable on this unit | Automatic fallback and a write-verify soak (R42) before the library work relies on it |
| Display tuning needs eyes on the glass | Profiles and VCOM are settings; the owner chooses defaults in a guided session (R35) |
| Upstream moves fast and conflicts with the new UI | Additive-folder rule, hook list, monthly merges, a rehearsed merge (E14) |
| Offline text-to-speech may not be feasible in Vietnamese | Feasibility spike with an owner decision (R51) before any build |
| The targets in section 4 are guesses until measured | M1 measures baselines and the owner confirms or revises each target (R11) |
