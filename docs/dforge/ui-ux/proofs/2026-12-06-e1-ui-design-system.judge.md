## Verdict
verdict: ship a535e0d9a9553ebb
scores: coverage 19 / fidelity 17 / states 18 / deviations 16

## What was checked

- **Inputs read:** the criteria (`ui-ux-proof.md`); the working-tree contract (spec sections 3.4, 3.5, 3.6, 3.8 and "## UI/UX contract"); the working-tree proof report; and both earlier judge reports (round 1 and round 2).
- **Evidence opened:** every file the report cites under `.dforge/ui-ux/e1-ui-design-system/`:
  - all 38 full-size PNGs and all 21 contact sheets;
  - `contact-sheets.txt`, `ux-12-matrix.html`, `op-1-boards-check.txt`, `op-1-closing-test.txt`, `op-2-dimension-scan.txt` and `host-tests.txt`.
- **Committed boards:** `docs/dink/boards/approvals.md` has fifteen rows, all `approved`. I also opened four committed images directly, because the evidence folder has no Night sheet for three of these screens:
  - `reader-chrome/scrubbing.night.en.png`
  - `book-sheet/in-progress.night.en.png`
  - `library/indexing.night.en.png`
  - `home/one-book.light.en.png`
- **Tests read:**
  - the `skipUnless(DINK_ACCEPTANCE_BUILT)` gate and `test_token_change_is_caught` in `tools/dink/tests/test_e1_closing.py`;
  - `ReaderChrome.ScrubbingShowsItsTarget`, which asserts "Ch. 9 · 71%" both drawn and absent at rest;
  - `Home.OneBookHidesTheReadingShelf` and `Home.IndexingLineStandsAboveTheTabBar`.
  - The host-test log shows all 179 tests passing, including those tests, `dink-boards-check` and `dink-source-rules`.
- **Limit of this seat:** I have no shell, so I could not run `git diff` on the spec. Instead I compared each 3.8 row in the working tree directly with the approved boards. I also searched `docs/` for the old wording ("71 %", "hero only", "beside the pager").

## The changes since round 2, verified

| Claim | Holds? | What shows it |
|---|---|---|
| Spec 3.8 Home `one book` rewritten to match the board | yes | Line 449 now reads "the hero and the Recently added shelf, which holds the same book; the Reading shelf is hidden when the hero is its only book". `ui-12-…-home-one-book.png` and the committed `home/one-book.light.en.png` show exactly that. |
| Spec 3.8 Library `indexing` rewritten | yes | Line 471 now reads "the status line on its own line above the pager; rows not yet read show the file name as title". The light evidence image and the committed Night image both show "Indexing 1,240 of 5,012" on its own line above "Page 1 of 310", and two file-name rows. |
| Spec 3.8 Reader chrome `scrubbing` rewritten | yes | Line 501 now reads "Ch. 9 · 71%". The light evidence image, the committed Night image and the Components slider image all show the unspaced form. No "71 %" is left anywhere in the spec. |
| Spec 3.8 Book sheet first action rewritten | yes | Line 520 now reads "Continue reading" (and line 521 "Start in place of Continue reading"). The light and Night in-progress images show "Continue reading". |
| UI-12 row cites all four differences with the owner's words | yes | It quotes (1) "Keep as built (Recommended)" and (2) "'14%' everywhere (Recommended)", both dated 2026-12-06. It cites (3) and (4) as the owner's 2026-12-06 "approve" of the Library and Book sheet boards. The approval record has library and book-sheet rows dated 2026-12-06 with the words "approve", and a reader-chrome row dated 2026-12-06. Answers (1) and (2) appear only in the report's own quotes, which the criteria accept as a citation of the user's answer. No other file in the repository carries them. |
| The old overclaim ("every other state is as 3.8 lists it") is gone | yes | The note no longer claims it. I compared every state on the fourteen light sheets against its 3.8 row and found no further uncited difference in components, hierarchy or copy. |
| Log of the gated closing test | yes | `op-1-closing-test.txt` shows `DINK_ACCEPTANCE_BUILT=1`, four tests run (including `test_token_change_is_caught`), "OK" and `exit=0`. The run is stamped "b782ca39 plus the uncommitted spec write-back", so the only change from the proven commit is the spec text. |

## Per-item findings

| ID | Evidence shows it? | Note |
|---|---|---|
| UI-1 | yes | The Basics images show caption 26, body 34, title 44 and heading 56 in regular and strong weights, plus the rule, fourteen icons and a cover image. Chrome is black on white in Light and the inverse in Night; the cover is not inverted, as 3.3 says. `ChromeIsOneBit` and `dink-source-rules` pass in the log. |
| UI-2 | yes | The six sheets show all 71 Components states in `contact-sheets.txt` order, in Light and Night, covering every control state in the 3.5 table. No disabled state is gray. The keyboard is QWERTY, ten keys per row across the full width, with no diacritic keys. |
| UI-12 | yes; deviation cited | Fourteen screen boards. Every state in 3.8 is on a light sheet, and five screens also have Night sheets. The committed Night images I opened match. The four differences from the pre-edit spec are cited and written back. |
| UX-12 | yes | The matrix has 14 screen rows and 9 columns with no empty cell. Every "none" or "deferred" cell carries a reason, and each deferred cell names an epic (E5, E6, or "each row's epic"). |
| OP-1 | yes | Fifteen `approved` rows. `--check` and `--approved` both exit 0 on 544 images. The gated closing test is now logged as passing. |
| OP-2 | yes | The scan finds 508 images at 684x1216 and 36 at 1216x684, all landscape ones on the Reading page, and reports "wrong size or missing theme: none". I opened the landscape images in Light and Night. |
| OP-3 | yes | Every worst case is shown:<br>• Library: "Page 1 of 1,250" for 5,000 books, a 120-character title ellipsised, a file-name-only row, the missing-glyph box, and "Tiếng Việt cho người đọc" drawn composed and whole in English and Vietnamese<br>• Home: Reading (37), 0% and 100%, and a two-line ellipsised title<br>• Reading page: a Vietnamese page at 72 px with 96 px margins |
| OP-6 | yes | The lists show pagers ("Page 1 of 1,039", "Page 1 of 2") and no scroll track. This is the contract's own declared deviation. |

## Disputed items

None.

## Other findings (not disputed)

- **Minor, confidence medium: decisions (3) and (4) rest on a board-level "approve", not on a question about the spec text.**
  - The Library indexing placement and the Book sheet label were not put to the owner as differences from 3.8. The owner approved the boards that show them.
  - Under 3.9 and OP-1, board approval is the defined consent and the boards are binding, so I count these as cited.
  - The reason the report gives for (3), that the pager label fills the width, is the implementer's reason, not the owner's.
- **Minor, confidence high: "as 3.8 asks" overstates the process.**
  - 3.8 asks that a change be written back "in the same commit as the board's approval".
  - The approvals landed in `b782ca39` and earlier commits. The write-back is uncommitted and will land in a later commit.
  - The tables are now right, so nothing downstream breaks; only the wording overclaims.
- **Minor, confidence high: old wording survives outside the contract.**
  - The plan, line 915, still names "Ch. 9 · 71 %". The report notes this one.
  - The plan, line 833, still says the indexing line sits "beside the pager". The report does not mention it.
  - The product spec wireframe (`2026-12-03-crossdink-design.md`, line 266) still draws "Indexing 1,240 of 5,012 · ‹ 3/84 ›" on the pager's line.
  - E5 builds the Library. Spec 3.8 and the binding board both say "above the pager", so E5 should follow them, but the product wireframe disagrees.
- **Minor, confidence medium: two state looks can be confused.**
  - Reader chrome `bookmarked` shows "set" as an inverted square around the bookmark icon. That is the same look as the header bar's pressed action on the Components board.
  - Pressed feedback also differs between components. Rows, buttons and keys invert; the tab bar and the segmented filter show only an outline close to their focus ring. The report notes this second point.
  - Contract 3.5 fixes neither look, and the owner approved both boards.
- **Minor, confidence high: gaps the report states itself.**
  - `tools/dink/check` and CI last passed at `fe1c24bb`, before the two fixes. The host-test log at `b782ca39` covers the ctest part.
  - Reading text does not go through composition. No E1 board shows decomposed book text, and the gap is handed to the reader epic.

## Criteria scoring

- **Every Item Has Evidence (coverage), 19.**
  - Every contract item has a row, and every cited file exists, opens and shows its item.
  - The host-test log and the gated closing-test log are both present.
  - One point off because the full `tools/dink/check` and CI runs predate the fixes.
- **Built Matches Promised (fidelity), 17.**
  - Components, tokens, hierarchy and copy match 3.5 and the written-back 3.8 across fifteen boards, in both themes and in Vietnamese where the matrix asks.
  - Points off for the uneven pressed treatment and the bookmark-set look that matches pressed. Both are approved and outside what 3.5 fixes.
- **Every State Is Shown (states), 18.**
  - Every data state is on a board in Light and Night: loading, empty, error, indexing, worst case, battery and the others 3.8 lists.
  - Every control state from 3.5 is shown: focus, pressed, disabled and checked.
  - Hover and invalid are unreachable according to 3.5, and the contract excludes the keyboard-only walk (OP-4).
  - Night is shown as sheets for five screens and the Components board. For the rest, the committed images and `EveryStateHasBothThemes` cover it.
- **Deviations Are Cited (deviations), 16.**
  - All four differences carry the owner's dated words and are written back into 3.8.
  - OP-6 is the contract's own declaration.
  - Points off because two of the four citations rest on a generic board "approve", because the "as 3.8 asks" claim does not fit the same-commit rule, and because the plan's line 833 is left unmentioned.

Verdict: ship a535e0d9a9553ebb
