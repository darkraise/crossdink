# E1 UI design system, simulator and state boards

**Source:** product spec section 9, requirements R1 to R3 (roadmap epic E1)
**Covers:** docs/dforge/specs/2026-12-04-e1-ui-design-system-design.md

| # | Item | Assigned | Acceptance | State | Note |
|---|---|---|---|---|---|
| 1 | R1. A host simulator builds on Windows and renders any screen at 684×1216 to a window and to PNG. | docs/dforge/plans/2026-12-04-e1-ui-design-system.md | A1, A2, A3, A4, A25 | doing | - |
| 2 | R2. The design tokens and component set (UI-1, UI-2) exist and render in the simulator. | docs/dforge/plans/2026-12-04-e1-ui-design-system.md | A5, A6, A7, A8, A9, A10, A19, A26, A27, A30, A32, A33 | doing | - |
| 3 | R3. State boards exist for every screen in UI-3 to UI-10 and the owner has approved them. | docs/dforge/plans/2026-12-04-e1-ui-design-system.md | A11, A12, A13, A14, A15, A16, A17, A18, A20, A21, A22, A23, A24, A28, A29, A31 | doing | - |
| 4 | Text sheet: the steppers and switches stay live while a change is being applied (TextSheet.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05); the handler in E6 must ignore a repeated tap meanwhile |
| 5 | Quick panel: Wi-Fi shows no pending look while connecting, so the toggle can be tapped again (QuickPanel.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05); the handler in E9 must ignore a repeated tap meanwhile |
| 6 | Book sheet: the delete question names the book by its first 24 characters only (BookSheet.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 7 | Confirm dialog: the destructive answer is the filled primary button (ConfirmDialog.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 8 | Copy: several error messages say what failed but not why or what to do (Strings.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 9 | Icon button: a disabled one drops its icon and is drawn as an empty box (Button.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 10 | Icon button: set and pressed look the same (Button.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 11 | Quick panel: warmth is disabled with no value and no reason when the light is off (QuickPanel.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05) |
| 12 | Book sheet board: the unread and finished states stand over a Library page that could not list those books (BookSheetBoard.cpp) | - | - | deferred | final review of E1: a change to an approved board's look or copy, left for the owner's polish pass (owner, 2026-12-05); needs --update book-sheet and a new approval |
| 13 | Sheets: no sheet shows or declares how it closes (Sheet.cpp); the product spec does not say | - | - | deferred | final review of E1: for E4, which owns input and decides between a Close target, a tap outside and the HOME key |
