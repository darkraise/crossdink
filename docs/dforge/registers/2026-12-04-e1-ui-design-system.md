# E1 UI design system, simulator and state boards

**Source:** product spec section 9, requirements R1 to R3 (roadmap epic E1)
**Covers:** docs/dforge/specs/2026-12-04-e1-ui-design-system-design.md

| # | Item | Assigned | Acceptance | State | Note |
|---|---|---|---|---|---|
| 1 | R1. A host simulator builds on Windows and renders any screen at 684×1216 to a window and to PNG. | docs/dforge/plans/2026-12-04-e1-ui-design-system.md | A1, A2, A3, A4, A25 | done | - |
| 2 | R2. The design tokens and component set (UI-1, UI-2) exist and render in the simulator. | docs/dforge/plans/2026-12-04-e1-ui-design-system.md | A5, A6, A7, A8, A9, A10, A19, A26, A27, A30, A32, A33 | done | - |
| 3 | R3. State boards exist for every screen in UI-3 to UI-10 and the owner has approved them. | docs/dforge/plans/2026-12-04-e1-ui-design-system.md | A11, A12, A13, A14, A15, A16, A17, A18, A20, A21, A22, A23, A24, A28, A29, A31 | done | - |
| 4 | Text sheet: the steppers and switches stay live while a change is being applied (TextSheet.cpp) | - | - | done | fixed at finishing in 5382cc24 (owner, 2026-12-07: Fix before merge): the settings and the font pager are disabled while a change is applied |
| 5 | Quick panel: Wi-Fi shows no pending look while connecting, so the toggle can be tapped again (QuickPanel.cpp) | - | - | done | fixed at finishing in 5382cc24 (owner, 2026-12-07: Fix before merge): the Wi-Fi button is disabled while connecting |
| 6 | Book sheet: the delete question names the book by its first 24 characters only (BookSheet.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 7 | Confirm dialog: the destructive answer is the filled primary button (ConfirmDialog.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 8 | Copy: several error messages say what failed but not why or what to do (Strings.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 9 | Icon button: a disabled one drops its icon and is drawn as an empty box (Button.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 10 | Icon button: set and pressed look the same (Button.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 11 | Quick panel: warmth is disabled with no value and no reason when the light is off (QuickPanel.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 12 | Book sheet board: the unread and finished states stand over a Library page that could not list those books (BookSheetBoard.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05); needs --update book-sheet and a new approval |
| 13 | Sheets: no sheet shows or declares how it closes (Sheet.cpp); the product spec does not say | - | - | deferred | final review of E1: for E4, which owns input and decides between a Close target, a tap outside and the HOME key |
| 14 | Copy page: settle the Vietnamese strings, which are the run's own drafts, and the five strings no boarded state draws (Sort: Title, Sort: Author, No unread books, %1 min left, Last read %1) | - | - | open | - |
| 15 | Reader chrome: the button row has no touch-target floor and meets the ergonomics rule only because its labels are wide enough today (ReaderChrome.cpp; the Quick panel's row has the floor) | - | - | open | - |
| 16 | test/dink/CanvasTest.cpp keeps its own copy of the Scene fixture that test/dink/support/Scene.h provides | - | - | open | - |
| 17 | docs/dink/development.md gives the closing-test command without source tools/dink/env.sh; plain python then fails on import yaml since PyYAML was pinned in the toolchain | - | - | open | - |
| 18 | CLAUDE.md calls the fork private, but darkraise/crossdink is public on GitHub: correct the sentence or the repository's visibility | - | - | open | - |
| 19 | Device: smoothed chrome needs the 16-level frame, which the firmware does not compile today (it builds the 1-bit branch only) | - | - | deferred | for E7 Display quality, which must turn the 16-level frame on and pay its memory (found in Task 10) |
| 20 | Reading text is not composed: a book stored with combining marks would draw them apart (Canvas::readingText); chrome text is composed | - | - | deferred | for E6 Reading experience, which lays out book text; no E1 board draws decomposed reading text (UI proof, Observations) |
| 21 | Quick panel: a toast over a page of reading text leaves the cut lower half of a text line in the 16 px above the panel (states error and worst-case); a pressed plain button looks the same as a toggle that is on | - | - | deferred | found in Task 18: a change to an approved board's look, left for the owner's polish pass (owner, 2026-12-05: polish the UI later, completeness and features first) |
| 22 | Settings board: no state shows the choice sheet in Vietnamese, and the second page of Reading is shown only by changing-toggle | - | - | deferred | found in Task 20: new states of an approved board, left for the owner's polish pass (owner, 2026-12-05: polish the UI later, completeness and features first) |
| 23 | Pressed looks differ between components: rows, buttons and keys invert, the tab bar and the segmented filter show an outline | - | - | deferred | UI proof, Observations: spec 3.5 does not fix the pressed look and the owner approved the Components board; left for the owner's polish pass (owner, 2026-12-05: polish the UI later, completeness and features first) |
