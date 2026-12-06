# UI proof: E1 UI design system, simulator and state boards

**Contract:** docs/dforge/specs/2026-12-04-e1-ui-design-system-design.md
**Fingerprint:** c74a6c65ce43f7fc
**Platform:** embedded e-paper firmware, proven through the host simulator (`tools/dink/boards`, `tools/dink/sim`), which draws the real views
**Viewports:** 684x1216 (every board), 1216x684 (Reading page only)
**Themes:** light, night
**Evidence:** local

Proven at commit `fe1c24bb`. The evidence is under `.dforge/ui-ux/e1-ui-design-system/`.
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
| UI-1 | pass | .dforge/ui-ux/e1-ui-design-system/ui-1-684x1216-light-basics.png, .dforge/ui-ux/e1-ui-design-system/ui-1-684x1216-night-basics.png, `Tokens.ProductValues`, `Tokens.ThemeMapsTouchSize`, `BoardRules.ChromeIsOneBit`, `BoardRules.ProbeHoldsGrayOnlyWhereItIsRecorded`, `Smooth.HomeChromeIsSmoothed`, `ctest dink-source-rules` | The basics image shows the four text sizes 26, 34, 44 and 56 in both weights, the rule, the icon set and a cover image, black on white in Light and white on black in Night. `dink-source-rules` is the raw-value lint over `src/dink` |
| UI-2 | pass | .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-button-primary-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-button-primary-disabled.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-button-primary-focus.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-button-primary-pressed.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-confirm-dialog-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-pager-disabled-last.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-search-keyboard-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-light-slider-row-pressed-mid-drag.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-night-button-primary-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-684x1216-night-search-keyboard-default.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-light-components-1.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-light-components-2.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-light-components-3.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-night-components-1.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-night-components-2.png, .dforge/ui-ux/e1-ui-design-system/ui-2-sheet-night-components-3.png, `Components.SetIsSeventeen`, `Components.BoardListsTheStatesOfSpecTable`, `Components.DisabledIsNotGray`, `Components.KeyboardKeysMeetTheException`, `ctest dink-source-rules` | The Components board has 71 states of the seventeen components and the basics, each in Light and Night; the six sheets show all of them. `dink-source-rules` also proves no view calls a drawing primitive |
| UI-12 | pass | .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-book-sheet-in-progress.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-crash-report-restarted.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-firmware-update-found.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-first-run-setup-language.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-home-populated.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-library-populated-grid.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-low-battery-too-low.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-no-sd-card-unreadable.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-quick-panel-open-reading.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-reader-chrome-shown.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-reading-page-reading.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-settings-groups.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-sleep-screen-cover.png, .dforge/ui-ux/e1-ui-design-system/ui-12-684x1216-light-text-sheet-open.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-book-sheet.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-crash-report.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-firmware-update.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-first-run-setup.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-home.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-library.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-low-battery.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-no-sd-card.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-quick-panel.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-reader-chrome.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-reading-page.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-settings.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-sleep-screen.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-light-text-sheet.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-home.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-library.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-quick-panel.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-reading-page.png, .dforge/ui-ux/e1-ui-design-system/ui-12-sheet-night-settings.png, `Completeness.EveryCatalogueStateIsAnswered`, `Gallery.OnePagePerBoard`, `BoardRules.TargetsMeetTheErgonomics`, `BoardRules.NoFixedLabelIsTruncated`, `ctest dink-boards-check` | Fourteen screen boards: one full-size image per screen, every state of every screen on its light sheet, and night sheets for five screens. `dink-boards-check` proves the 544 committed images equal a fresh render |
| UX-12 | pass | .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-home-battery-low.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-library-empty-first-use.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-library-error.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-library-indexing.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-library-loading.png, .dforge/ui-ux/e1-ui-design-system/ux-12-684x1216-light-no-sd-card.png, .dforge/ui-ux/e1-ui-design-system/ux-12-matrix.html, `Completeness.EveryCatalogueStateIsAnswered`, `Gallery.MatrixAndCopyPages` | Each of the nine catalogue states is a rendered state for a screen, or its matrix cell reads none or deferred to a named epic with the reason; the matrix page has 14 screen rows and no empty cell |
| OP-1 | pass | .dforge/ui-ux/e1-ui-design-system/op-1-approvals.md, .dforge/ui-ux/e1-ui-design-system/op-1-boards-check.txt, `tools.dink.tests.test_e1_closing.Closing.test_token_change_is_caught`, `tools.dink.tests.test_boards`, `ctest dink-boards-check` | Fifteen approval rows, all `approved`; `boards --check` exits 0 on 544 images and `boards --approved` exits 0. The closing test, run with `DINK_ACCEPTANCE_BUILT=1`, changes a token in a scratch tree and sees `--check` fail naming boards and states |
| OP-2 | pass | .dforge/ui-ux/e1-ui-design-system/op-2-1216x684-light-reading.png, .dforge/ui-ux/e1-ui-design-system/op-2-1216x684-night-reading.png, .dforge/ui-ux/e1-ui-design-system/op-2-684x1216-night-home-populated.png, .dforge/ui-ux/e1-ui-design-system/op-2-dimension-scan.txt, `Completeness.EveryStateHasBothThemes` | 508 images are 684x1216 and 36 are 1216x684, all 36 on the Reading page; no image has another size and every state exists in both themes |
| OP-3 | pass | .dforge/ui-ux/e1-ui-design-system/op-3-684x1216-light-home-worst-case.png, .dforge/ui-ux/e1-ui-design-system/op-3-684x1216-light-library-worst-case-vi.png, .dforge/ui-ux/e1-ui-design-system/op-3-684x1216-light-library-worst-case.png, .dforge/ui-ux/e1-ui-design-system/op-3-684x1216-light-reading-page-worst-case.png, `Dataset.SameSeedSameRecords`, `Dataset.HoldsEveryWorstCase`, `Completeness.WorstCaseStatesUseTheDataset` | The Library worst case shows page 1 of 1,250 (5,000 books), a 120-character title ellipsised, a file-name-only book, a character outside both fonts drawn as a box, and the title written with combining marks, whose marks are out of place: see Observations |
| OP-6 | pass | .dforge/ui-ux/e1-ui-design-system/op-6-684x1216-light-library-populated-list.png, .dforge/ui-ux/e1-ui-design-system/op-6-684x1216-light-settings-page-reading.png, `BoardRules.ListsPageAndNeverScroll`, `Components.ListAndDialogDrawNoScrollTrack` | The promise is itself the declared deviation from the product catalogue: no animation and no scrolling. Lists show a pager reading Page 1 of N and no scroll track |

## Observations

- **Vietnamese written with combining marks is drawn with its marks out of place.** The
  worst-case dataset holds one title in decomposed form (`Dataset.cpp`,
  `kBookDecomposed`). On `op-3-684x1216-light-library-worst-case.png` its fourth row
  reads roughly "Tieng̃ Vieṭ cho ngươì đo…": each mark sits beside or over the letter
  after the one it belongs to, where the same words in composed form (the first row's
  "Những mùa thu…") draw correctly. The contract asks that the boards be proven with
  the worst-case data (OP-3), which they are; it does not say how a decomposed title
  must look, and no acceptance statement covers it. It is recorded here as a defect the
  dataset exposed, for the owner to place in an epic.
- The first-page pager button is an empty outlined box (`pager-disabled-first`). That is
  the approved disabled style of the Components board, not a missing icon.

## Automated checks

- `bash tools/dink/check` at `fe1c24bb`: six `ok` lines (tools, format, static, host-tests, audit, script-tests)
- host tests (`test/dink`, ctest): 173 tests, all passed, including `dink-boards-check`, `dink-source-rules` and `dink-font-options`
- `bash tools/dink/boards --check`: exit 0, 544 images equal the committed ones
- `bash tools/dink/boards --approved`: exit 0, fifteen boards approved
- truncation: `BoardRules.NoFixedLabelIsTruncated` passes for every state in English and Vietnamese
- touch ergonomics: `BoardRules.TargetsMeetTheErgonomics` passes (104 px targets, 16 px gaps, the keyboard's recorded exception)
- chrome levels: `BoardRules.ChromeIsOneBit` passes with smoothing off in Light and Night
- image sizes: 544 of 544 as the Output promise names (`op-2-dimension-scan.txt`)
- `dink-ci` on `ubuntu-latest`, run 47595201079 at `fe1c24bb`: `check` and `build` passed, so the renders are pixel-identical on Linux
