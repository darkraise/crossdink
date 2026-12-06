## Verdict
verdict: ship aa27f03b46df479a
scores: Every Item Has Evidence 18 / Built Matches Promised 18 / Every State Is Shown 18 / Deviations Are Cited 17

# UI proof judgement: E1 UI design system, simulator and state boards

Judged afresh on 2026-12-07 against the contract as it now reads
(`docs/dforge/specs/2026-12-04-e1-ui-design-system-design.md`, "## UI/UX contract" and
sections 3.4, 3.5 and 3.8), at branch `auto/e1-ui-design-system`, HEAD `2bdc3280`.
No earlier judge report was read. No command was run; everything below comes from
files opened with Read, Grep and Glob.

## What was opened

- Criteria, the whole spec (all 957 lines) and the proof report.
- Every one of the 77 PNG files under `.dforge/ui-ux/e1-ui-design-system/`: 46
  full-size states and 31 contact sheets (the three light and three night Components
  sheets, fourteen light screen sheets, five night screen sheets), read against
  `contact-sheets.txt`.
- The text evidence: `host-tests.txt`, `op-1-boards-check.txt`, `op-1-closing-test.txt`,
  `op-2-dimension-scan.txt`, `op-1-approvals.md`, `ux-12-matrix.html` (all fourteen rows).
- The binding record: `docs/dink/boards/approvals.md` (identical to the evidence copy),
  the file lists of the `home`, `text-sheet` and `components` board folders, and nine
  committed board images opened at full size as a cross-check: `settings/worst-case.light.vi`,
  `text-sheet/worst-case.light.en`, `text-sheet/applying.light.en` and `.night.en`,
  `home/indexing.light.en`, `home/worst-case.light.vi`, `reader-chrome/shown.night.en`,
  `book-sheet/in-progress.night.en`, `firmware-update/installing.night.en`.
- Test sources: `TokensTest.cpp`, `CompletenessTest.cpp` and `BoardRulesTest.cpp` in
  full; the named tests in `ComponentsTest.cpp`, `TextSheetTest.cpp`, `QuickPanelTest.cpp`,
  `CanvasTest.cpp`, `BasicsTest.cpp`, `DatasetTest.cpp`, `SmoothTest.cpp` and
  `GalleryTest.cpp`; `tools/dink/tests/test_e1_closing.py` in full; the test list of
  `test_boards.py`; the `dink-source-rules` and `dink-boards-check` definitions in
  `test/dink/CMakeLists.txt` and the rule list of `test/dink/lint/source_rules.py`.
- Source the UI-1 sentence names: `src/dink/ui/DinkTokens.h` in full, `Tone` in
  `Theme.h`, `FontRole` in `Fonts.h`, `toThemeTokens()` in `Theme.cpp`.

Not opened: the remaining committed board images (546 in all). Their equality with a
fresh render rests on `dink-boards-check` (passed, test 193 of 193) and on
`op-1-boards-check.txt` (exit 0 for `--check` and `--approved`).

## Item by item

| ID | Finding | What I saw |
|---|---|---|
| UI-1 | holds | `DinkTokens.h` holds the product sizes (104, 16, 26/34/44/56, 32, 28 to 72 step 2 default 44, 24 to 96, 24), the weights 400 and 600, `kChromeSmooth`, and the focus ring gap and width. `Tone { Ink, Paper }` is in `Theme.h`; `FontRole` with four regular, four strong and Reading is in `Fonts.h`. `Tokens.ProductValues` asserts each product value. The basics image shows the four sizes in both weights, the rule, thirteen icons and a cover, black on white in Light and white on black in Night with the cover unchanged. `source_rules.py` carries the toolkit-colour and literal rules; `dink-source-rules` passed |
| UI-2 | holds | The three Components sheets show 72 states in each theme; I matched each against the 3.5 table and all seventeen components appear in every control state listed, including the new `setting-row-disabled`. The basics page shows label, rule, icon and image. `Components.BoardListsTheStatesOfSpecTable` and `SetIsSeventeen` pin the list; `DisabledIsNotGray` and `DisabledSettingRowDeclaresNoTarget` hold the disabled treatment; the keyboard is ten keys across the full width with no diacritic keys |
| UI-12 | holds | Fourteen light screen sheets, each matched state by state against its 3.8 table: Home 15, Library 18, Reading page 16, Reader chrome 9, Text sheet 7, Quick panel 16, Book sheet 8, Settings 14, First-run setup 5, Sleep screen 6, No SD card 2, Low battery 2, Crash report 2, Firmware update 5. Every state 3.8 names is present and shows what its row says, including the four rows written back (Home one book, Library indexing, Reader chrome scrubbing "Ch. 9 · 71%", Book sheet "Continue reading") and the two finishing fixes (Text sheet applying with settings disabled and Cancel live; Quick panel Wi-Fi disabled with "Connecting…") |
| UX-12 | holds | The matrix page has fourteen rows and nine columns with no empty cell; each cell is a linked state, a "none" with its reason, or "deferred to" a named epic with its reason, and it agrees with the 3.8 matrix line for line. `Completeness.EveryCatalogueStateIsAnswered` enforces one state or one reasoned note per cell |
| OP-1 | holds | Fifteen rows in `approvals.md`, all `approved`, with date, quoted words and manifest hash. `--check` and `--approved` exit 0 on 546 images. `test_token_change_is_caught` ran unskipped (4 tests OK in 217 s) and I read it: it changes `kScreenMargin` in a scratch tree and asserts exit 1 with board, image, pixel count and box, then `--update`, `pending` rows and a failing `--approved` |
| OP-2 | holds | The dimension scan reports 510 images at 684x1216 and 36 at 1216x684, all 36 on the Reading page, 197 upright English images per theme, none of another size. The two landscape images and the Night Home image open at the stated sizes. `Completeness.EveryStateHasBothThemes` reads each PNG and asserts its size in both themes |
| OP-3 | holds | Home worst case: 120-character Vietnamese title on two lines ending in an ellipsis, no author and no gap, placeholder cover, Reading (37) with four tiles and All, 0% and 100%. Library worst case: Page 1 of 1,250, an ellipsised title, a file-name-only row, the missing-glyph box, and "Tiếng Việt cho người đọc" drawn whole, in English and in Vietnamese. Reading page worst case: Vietnamese at 72 px with 96 px margins. `Dataset.HoldsEveryWorstCase` and `Basics.DecomposedTextDrawsAsComposed` back it |
| OP-6 | holds | Library and Settings lists show "Page 1 of N" pagers and no scroll track; `BoardRules.ListsPageAndNeverScroll` sweeps every state in both languages |

## Scores

**Every Item Has Evidence: 18.** Each of the eight items has a row, and every file a
row cites exists and shows that item. Two limits keep it off 20. Night evidence in the
proof folder covers Components and five of the fourteen screens; the other nine rest on
the test I read and on the committed boards, of which I spot-checked four in Night.
Vietnamese has one image in the proof folder; I opened two more committed ones.

**Built Matches Promised: 18.** Components, tokens, hierarchy and copy match the 3.8
tables and the 3.5 table as they now read. Chrome is ink and paper only, covers keep
their grays in Night, type is Bitter for chrome and Literata for reading text. The
evidence copies of `text-sheet/applying` match the committed board. Points off for the
loose fits listed under Findings (none changes a promised element or its copy).

**Every State Is Shown: 18.** Every data state and every control state the contract
lists is rendered, and the forced focus, pressed and disabled states are on the boards
in both themes. Hover, invalid and read-only are declared unreachable in 3.5. The
keyboard-only walk is out of this contract by design (OP-4 is "Not proven in E1");
focus order is held by `Home.FocusOrderIsReadingOrder` and the focus states are shown.

**Deviations Are Cited: 17.** The one row marked deviation, UI-12, names five
differences from the earlier wording, each with the owner's words and a date, and OP-6
is the contract's own declared deviation. I found no uncited difference between the
build and the contract as it now reads. Points off for the three citation weaknesses
under Findings.

## Disputed items

None.

## Findings

Each is something the owner may want to act on; none disputes an item.

1. **Two owner answers are recorded only in the proof report.** Severity: Important.
   Confidence: high. "Keep as built (Recommended)" and "'14%' everywhere (Recommended)"
   appear nowhere under `docs/` except the proof (and an earlier judge file a search hit
   listed). The spec's Decisions section quotes only the 2026-12-07 finishing answers,
   yet 3.8's Home `one book` and Reader chrome `scrubbing` rows were rewritten on those
   two answers. A later reader of the spec cannot tell why those rows changed. Adding
   both quotes to Decisions would close it.
2. **Write-back landed one commit late.** Severity: Minor. Confidence: medium (I cannot
   read git history; this is the report's own statement). Section 3.8 asks that a changed
   state be written back in the same commit as the board's approval; the UI-12 row says it
   was the commit after. Disclosed, but nothing cites a reason.
3. **Items (3) and (4) cite a board approval, not an answer about the change.**
   Severity: Minor. Confidence: high. The Library indexing line and the Book sheet's
   "Continue reading" rest on the owner's "approve" of the whole board. That is the
   mechanism 3.9 defines, so I accept it, but the owner was not asked about either
   difference by name.
4. **Text sheet worst case pages one font at a time.** Severity: Minor. Confidence:
   medium. 3.8 reads "twelve card fonts with long names, paged inside the sheet". The
   board shows a single Font row ("Noto Serif Displ…") with a pager reading "Page 3 of
   12", so only one long name is visible and it is cut. It fits the wording loosely and
   the owner approved the board; a reader expecting a paged list of fonts will be
   surprised.
5. **Home indexing line is tight.** Severity: Minor. Confidence: high. On
   `home/indexing.light.en` the line "Indexing 1,240 of 5,012" sits in roughly 30 px
   between the bottom of the Recently added covers and the tab bar, with no visible rule
   above it, where the Library gives the same line its own row. No overlap.
6. **Overlays cut reading text mid-glyph.** Severity: Minor. Confidence: high. Under the
   reader chrome bars, the Quick panel, the Text sheet and the toasts, the line of page
   text at the overlay's edge is drawn half-height. `TextSheet.PageStaysVisibleAboveTheSheet`
   describes the cut as intended, and E6 re-boards the page.
7. **Some control states look the same as others.** Severity: Minor. Confidence: high.
   A toggle button looks identical checked and pressed; a pressed primary button looks
   like a default secondary button; a disabled pager or stepper button is an empty box
   with its icon gone, while a disabled Button keeps its label. The report notes the
   pressed and pager cases for the owner's polish pass.
8. **Copy and fixture oddities.** Severity: Minor. Confidence: medium. A finished book's
   sheet still offers "Continue reading"; Library `empty, first use` shows the Search
   icon with no book to search; the Night Settings renders show "Theme: Light" because
   the fixture value is fixed.
9. **The proof report is an uncommitted change.** Severity: Minor. Confidence: medium
   (from the session's git status snapshot, not re-read). It should be committed with
   the merge so the record matches what was judged.
10. **Evidence timestamps read one day earlier than the approvals.** Severity: Minor.
    Confidence: medium. The logs are stamped 2026-12-06T19:24Z to 19:25Z "at 2bdc3280",
    while that commit approves boards dated 2026-12-07. This is consistent with a local
    date east of UTC; that is my inference, not something I could confirm.
11. **Linux pixel identity is not re-proven at this commit.** Severity: Minor.
    Confidence: high. The report says `dink-ci` last passed at `bfe3d742`, before the fix
    wave and the finishing fixes. This belongs to acceptance item A4, not to a contract
    item, and the report says so plainly.

Verdict: ship aa27f03b46df479a
