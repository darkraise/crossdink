# UI proof: E1 UI design system, simulator and state boards

**Contract:** docs/dforge/specs/2026-12-04-e1-ui-design-system-design.md
**Fingerprint:** aa27f03b46df479a
**Judge:** ship aa27f03b46df479a — docs/dforge/ui-ux/proofs/2026-12-06-e1-ui-design-system.judge.md
**Platform:** embedded e-paper firmware, proven through the host simulator (`tools/dink/boards`, `tools/dink/sim`), which draws the real views
**Viewports:** 684x1216 (every board), 1216x684 (Reading page only)
**Themes:** light, night
**Evidence:** local

First proven at commit `b782ca39`, and proven again at `2bdc3280` after the final
review's fix wave and the two fixes the owner asked for at finishing changed UI files
(the last two items under Observations). The evidence is under
`.dforge/ui-ux/e1-ui-design-system/` and was collected again at `2bdc3280`.
A file named `<id>-<viewport>-<theme>-<state>.png` is one state at full size, copied from
the simulator's render in `build/dink/boards/`. A file named `*-sheet-*.png` is a contact
sheet: every upright English state of one board at one third size, in the order
`contact-sheets.txt` lists. The binding record of every state at full size is the
committed images under `docs/dink/boards/<board>/`, which `dink-boards-check` compares
with a fresh render pixel by pixel.

E1 builds no flow and nothing runs on the device, so there is no flow to walk by touch
or by keys (the contract leaves OP-4 and OP-5 to later epics). Control states (focus,
pressed, disabled) are forced through the simulator's input script and are board states.

## Results

| ID | Verdict | Evidence | Note |
|---|---|---|---|
| UI-1 | pass | .dforge/ui-ux/e1-ui-design-system/ui-1-684x1216-light-basics.png, .dforge/ui-ux/e1-ui-design-system/ui-1-684x1216-night-basics.png, `Tokens.ProductValues`, `Tokens.ThemeMapsTouchSize`, `BoardRules.ChromeIsOneBit`, `BoardRules.ProbeHoldsGrayOnlyWhereItIsRecorded`, `Smooth.HomeChromeIsSmoothed`, `Canvas.RoleSizes`, `Canvas.NightInvertsChromeNotImages`, `ctest dink-source-rules` | The basics image shows the four text sizes 26, 34, 44 and 56 in both weights, the rule, the icon set and a cover image, black on white in Light and white on black in Night. `dink-source-rules` is the raw-value lint over `src/dink`. The contract sentence was amended on 2026-12-07 (owner: "Amend the wording (Recommended)") to say what is built: `DinkTokens.h` holds the sizes, the type weights, the smoothing switch and the focus ring; ink and paper are `Tone` in `Theme.h`; the font roles are `FontRole` in `Fonts.h`. `Canvas.RoleSizes` draws the eight chrome roles at their sizes and `Canvas.NightInvertsChromeNotImages` shows Night swapping ink and paper |
| UI-2 | pass | .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-button-primary-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-button-primary-disabled.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-button-primary-focus.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-button-primary-pressed.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-confirm-dialog-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-pager-disabled-last.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-search-keyboard-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-slider-row-pressed-mid-drag.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-setting-row-disabled.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-night-setting-row-disabled.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-night-button-primary-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-night-search-keyboard-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-light-components-1.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-light-components-2.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-light-components-3.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-night-components-1.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-night-components-2.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-night-components-3.png, `Components.SetIsSeventeen`, `Components.BoardListsTheStatesOfSpecTable`, `Components.DisabledIsNotGray`, `Components.DisabledSettingRowDeclaresNoTarget`, `Components.KeyboardKeysMeetTheException`, `ctest dink-source-rules` | The Components board has 72 states of the seventeen components and the basics, each in Light and Night; the six sheets show all of them. `dink-source-rules` also proves no view calls a drawing primitive |
| UI-12 | deviation | .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-home-one-book.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-reader-chrome-scrubbing.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-library-indexing.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-book-sheet-in-progress.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-text-sheet-applying.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-quick-panel-wifi-connecting.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-crash-report-restarted.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-firmware-update-found.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-first-run-setup-language.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-home-populated.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-library-populated-grid.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-low-battery-too-low.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-no-sd-card-unreadable.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-quick-panel-open-reading.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-reader-chrome-shown.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-reading-page-reading.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-settings-groups.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-sleep-screen-cover.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-text-sheet-open.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-book-sheet.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-crash-report.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-firmware-update.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-first-run-setup.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-home.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-library.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-low-battery.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-no-sd-card.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-quick-panel.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-reader-chrome.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-reading-page.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-settings.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-sleep-screen.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-text-sheet.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-home.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-library.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-quick-panel.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-reading-page.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-settings.png, `Completeness.EveryCatalogueStateIsAnswered`, `Gallery.OnePagePerBoard`, `BoardRules.TargetsMeetTheErgonomics`, `BoardRules.NoFixedLabelIsTruncated`, `TextSheet.ApplyingLeavesOnlyCancelLive`, `QuickPanel.WifiCannotBeTappedWhileConnecting`, `ctest dink-boards-check` | cites: five owner decisions of review, each written back into the tables of spec 3.8 (in the commit after the approval; 3.8 asks for the same commit). (1) Owner answer 2026-12-06, "Keep as built (Recommended)": Home `one-book` shows the hero and a Recently added shelf holding the same book, where 3.8 read "the hero only"; the Reading shelf is hidden. (2) Owner answer 2026-12-06, "'14%' everywhere (Recommended)": Reader chrome `scrubbing` reads "Ch. 9 · 71%", where 3.8 read "Ch. 9 · 71 %". (3) Owner approval of the Library board, 2026-12-06, "approve": the `indexing` status line stands on its own line above the pager, where 3.8 read "beside the pager", because the pager's label fills the width between its two buttons. (4) Owner approval of the Book sheet board, 2026-12-06, "approve": the first action reads "Continue reading", where 3.8 read "Continue". (5) Owner answer 2026-12-07, "Fix before merge", and approval of the three re-rendered boards the same day, "Approve all three": Text sheet `applying` shows its settings disabled with Cancel the only target, and Quick panel `wifi-connecting` shows the Wi-Fi button disabled, where 3.8 named neither. Fourteen screen boards: one full-size image per screen, every state of every screen on its light sheet, and night sheets for five screens. `dink-boards-check` proves the 546 committed images equal a fresh render |
| UX-12 | pass | .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-home-battery-low.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-library-empty-first-use.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-library-error.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-library-indexing.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-library-loading.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-no-sd-card.png, .dforge/ui-ux/e1-ui-design-system/ux-12-matrix.html, `Completeness.EveryCatalogueStateIsAnswered`, `Gallery.MatrixAndCopyPages` | Each of the nine catalogue states is a rendered state for a screen, or its matrix cell reads none or deferred to a named epic with the reason; the matrix page has 14 screen rows and no empty cell |
| OP-1 | pass | .dforge/ui-ux/e1-ui-design-system/op-1-approvals.md, .dforge/ui-ux/e1-ui-design-system/op-1-boards-check.txt, .dforge/ui-ux/e1-ui-design-system/op-1-closing-test.txt, `tools.dink.tests.test_e1_closing.Closing.test_token_change_is_caught`, `tools.dink.tests.test_boards`, `ctest dink-boards-check` | Fifteen approval rows, all `approved`; the owner approved Library and Reader chrome again on 2026-12-06 after the two fixes re-rendered them, and Components, Text sheet and Quick panel again on 2026-12-07 ("Approve all three") after the finishing fixes. `boards --check` exits 0 on 546 images and `boards --approved` exits 0 (`op-1-boards-check.txt`). The closing test, run with `DINK_ACCEPTANCE_BUILT=1`, changes a token in a scratch tree and sees `--check` fail naming boards and states |
| OP-2 | pass | .dforge/ui-ux/e1-ui-design-system/op-2-1216x684-light-reading.png, .dforge/ui-ux/e1-ui-design-system/op-2-1216x684-night-reading.png, .dforge/ui-ux/e1-ui-design-system/op-2-684x1216-night-home-populated.png, .dforge/ui-ux/e1-ui-design-system/op-2-dimension-scan.txt, `Completeness.EveryStateHasBothThemes` | 510 images are 684x1216 and 36 are 1216x684, all 36 on the Reading page; no image has another size and every state exists in both themes |
| OP-3 | pass | .dforge/ui-ux/e1-ui-design-system/op-3-684x1216-light-home-worst-case.png, .dforge/ui-ux/e1-ui-design-system/op-3-684x1216-light-library-worst-case-vi.png, .dforge/ui-ux/e1-ui-design-system/op-3-684x1216-light-library-worst-case.png, .dforge/ui-ux/e1-ui-design-system/op-3-684x1216-light-reading-page-worst-case.png, `Dataset.SameSeedSameRecords`, `Dataset.HoldsEveryWorstCase`, `Completeness.WorstCaseStatesUseTheDataset`, `Basics.DecomposedTextDrawsAsComposed`, `Compose.JoinsEveryVietnameseLetter` | The Library worst case shows page 1 of 1,250 (5,000 books), a 120-character title ellipsised, a file-name-only book, a character outside both fonts drawn as a box, and the title stored with combining marks drawn whole and composed, "Tiếng Việt cho người đọc", in English and Vietnamese. The first proof showed that title with its marks on the wrong letters and cut short; commit `60212564` composes a letter and its marks before chrome text is measured and drawn, and the two named tests hold it |
| OP-6 | pass | .dforge/ui-ux/e1-ui-design-system/op-6-684x1216-light-library-populated-list.png, .dforge/ui-ux/e1-ui-design-system/op-6-684x1216-light-settings-page-reading.png, `BoardRules.ListsPageAndNeverScroll`, `Components.ListAndDialogDrawNoScrollTrack` | The promise is itself the declared deviation from the product catalogue: no animation and no scrolling. Lists show a pager reading Page 1 of N and no scroll track |

## Observations

- **The decomposed Vietnamese title is fixed.** The first judge disputed OP-3: the
  worst-case record `kBookDecomposed` (`Dataset.cpp`) drew its marks beside the wrong
  letters and was cut with an ellipsis on the approved Library board. Chrome text is
  now composed before it is measured and drawn (`src/dink/ui/Compose.cpp`, commit
  `60212564`). `Basics.DecomposedTextDrawsAsComposed` asserts that the decomposed
  title draws the same pixels as its composed form and is not ellipsised, and
  `Compose.JoinsEveryVietnameseLetter` covers every Vietnamese letter. The owner
  approved the re-rendered Library board on 2026-12-06.
- **One way of writing a percentage.** The reader chrome wrote "14 %" where every
  other screen wrote "14%". The owner chose "'14%' everywhere (Recommended)" on
  2026-12-06; commit `3898ab57` removes the spaced form, the Reader chrome board was
  re-rendered and the owner approved it again the same day
  (`ui-12-684x1216-light-reader-chrome-shown.png`,
  `ui-2-684x1216-light-slider-row-pressed-mid-drag.png`).
- **Home "one book" is kept as built.** Spec 3.8 read "the hero only"; the approved
  board shows the hero and Recently added. The owner chose "Keep as built
  (Recommended)" on 2026-12-06, which the UI-12 row cites.
- **The contract tables are written back.** Spec 3.8 asks that a state changed during
  review be written back into its tables. Four rows now read as the approved boards
  show them: Home `one book`, Library `indexing`, Reader chrome `scrubbing` and the
  Book sheet's first action. The UI-12 row names each with the owner's words. The plan
  still holds the old wording in two places ("beside the pager" and the spaced
  "Ch. 9 · 71 %" of `ReaderChrome.ScrubbingShowsItsTarget`), and the product spec's
  wireframe still draws the indexing line on the pager's line; the tests assert what
  the boards show.
- **Pressed looks differ between components.** Rows, buttons and keys invert when
  pressed; the tab bar and the segmented filter show an outline. Section 3.5 does not
  fix the pressed look and the owner approved the Components board; it is noted for
  the owner's polish pass.
- **Reading text is not composed.** The body text of a book goes through
  `Canvas::readingText`, a different path from chrome labels, and a book whose text
  is stored with combining marks would still draw them apart. E1 lays out no book
  text (the Reading page board draws stand-in prose in composed form), so no board
  shows it; it is recorded for the reader epic.
- The first-page pager button is an empty outlined box (`pager-disabled-first`). That is
  the approved disabled style of the Components board, not a missing icon. A disabled
  Button keeps its label instead; the owner approved both on the Components board.
- **Proven again after the final review's fix wave.** Commits `188084c7` to `82f1a06d`
  changed seventeen files under `src/dink` and no rendered pixel: at `82f1a06d`,
  `bash tools/dink/boards --check` finds all 544 committed images equal to a fresh
  render, and no file under `docs/dink/boards/` changed in the wave. What changed
  behind the pixels: the notices record their fixed copy under its string id through
  the new `labelWrapped`, so a cut title or message now counts as a truncated label; a
  target the frame has no room for is counted in the record (`droppedTargets`) and
  fails `--approve`; the reader chrome clears its two bars through the `overlayBand`
  component instead of calling the canvas itself; a quoted title is composed before it
  is counted and cut; `formatProgress` stops at 100%; `tr()` and `icon()` refuse an id
  past the end of their tables; the Book sheet's last-read text has the larger buffer;
  and the font provenance record moved out of the fonts folder to
  `src/dink/assets/FONT-SOURCES.md`.
- **Two look findings fixed at finishing.** The final review left two Important findings
  for the owner: the Text sheet kept every setting live while a change was applied, and
  the Quick panel drew Wi-Fi as off while it was connecting. The owner answered "Fix
  before merge" on 2026-12-07. Commit `5382cc24` gives the setting row a `disabled`
  state (no target; stepper buttons in the disabled outline, no chevron on a value row,
  a toggle as a thin unfilled track whose knob still shows on or off) and the pager an
  enabled flag; the Text sheet disables its settings and the font pager while applying,
  and the Quick panel disables the Wi-Fi button while connecting. Six images changed:
  Components gained `setting-row-disabled`, and `applying` and `wifi-connecting` were
  re-rendered, each in Light and Night. Spec 3.5 and 3.8 read as the boards show, and
  the owner approved the three boards with the words "Approve all three". Every
  evidence image was copied again from the render of `2bdc3280`.

## Automated checks

- host tests (`test/dink`, ctest) at `2bdc3280`: 193 tests, all passed, including `dink-boards-check`, `dink-source-rules` and `dink-font-options`; the log is `.dforge/ui-ux/e1-ui-design-system/host-tests.txt`
- `bash tools/dink/boards --check` at `2bdc3280`: exit 0, 546 images equal the committed ones (`op-1-boards-check.txt`)
- `bash tools/dink/boards --approved` at `2bdc3280`: exit 0, fifteen boards approved (`op-1-boards-check.txt`)
- closing test, `DINK_ACCEPTANCE_BUILT=1 python -m unittest tools.dink.tests.test_e1_closing -v` at `2bdc3280`, after `source tools/dink/env.sh`: 4 tests OK, none skipped; a token changed in a scratch tree fails `boards --check` (`op-1-closing-test.txt`)
- truncation: `BoardRules.NoFixedLabelIsTruncated` passes for every state in English and Vietnamese
- touch ergonomics: `BoardRules.TargetsMeetTheErgonomics` passes (104 px targets, 16 px gaps, the keyboard's recorded exception)
- chrome levels: `BoardRules.ChromeIsOneBit` passes with smoothing off in Light and Night
- image sizes: 546 of 546 as the Output promise names (`op-2-dimension-scan.txt`)
- `bash tools/dink/check` passed at `2bdc3280` (six `check: <step> ok` lines) and `bash tools/dink/build` passed there with the firmware budget at +0 bytes of 4096; `dink-ci` on `ubuntu-latest` last passed at `bfe3d742` (run 47617303988), before the fix wave and the finishing fixes, and runs again on the push that opens the pull request
