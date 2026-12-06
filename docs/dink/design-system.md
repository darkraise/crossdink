# Crossdink design system

Crossdink's interface is drawn by views under `src/dink/`, built from tokens,
four basics and seventeen components on the SDK's UI toolkit. The same source
serves the firmware, the host tests and the simulator, so a view includes only
the C++ standard library and the toolkit, reads no clock, file or global, and
takes everything it shows from the state struct it is given.

## Tokens

Every size, count and look value is a constant of `src/dink/ui/DinkTokens.h`
(namespace `dink::tokens`). Chrome has two colours, `Tone::Ink` and
`Tone::Paper` of `src/dink/ui/Theme.h`, and the font roles are `FontRole` of
`src/dink/ui/Fonts.h`. A file under `src/dink/screens/` or
`src/dink/ui/components/` holds no integer literal above 2 and names no
toolkit colour; `test/dink/lint/source_rules.py` fails the host tests when one
does.

| Token | Value |
|---|---|
| `kTouchTarget` | 104 px, the least width and height of a touch target |
| `kTargetGap` | 16 px between two targets of one layer |
| `kKeyMinWidth` | 64 px, the keyboard's keys, the one exception to the touch target |
| `kTextCaption`, `kTextBody`, `kTextTitle`, `kTextHeading` | 26, 34, 44 and 56 px |
| `kScreenMargin` | 32 px |
| `kReaderTextMin` to `kReaderTextMax` | 28 to 72 px in steps of 2, 44 by default |
| `kReaderMarginMin` to `kReaderMarginMax` | 24 to 96 px, 48 by default |
| `kEdgeDeadBand` | 24 px at the screen's edges that take no touch |

The panel is 684x1216 upright and 1216x684 on its side, which only the Reading
page uses. There is no animation and no scrolling: a list with more items than
fit shows a pager.

Chrome is ink on paper, `Tone::Ink` and `Tone::Paper`, which the Night theme
swaps; an image and reading text keep their gray levels. The interface face is
Bitter at two weights and the reading face Literata, both under
`src/dink/assets/fonts/`; a view names a `FontRole` (`Caption`, `Body`,
`Title`, `Heading`, each with a `Strong` form, and `Reading`), never a font.

## Basics

The four basics of `src/dink/ui/Basics.h` are the only way a component puts
something on the screen:

- `label` draws a string of the table by its `StringId`; `labelFormatted`
  draws a pattern filled in, and `labelText` draws text that is data (a title,
  a file name) on up to a given number of lines, ending in an ellipsis.
- `rule` draws a line.
- `icon` draws one `IconId`.
- `image` draws a cover at 1:1, never inverted.

## Components

Each component is one function `<name>(Canvas&, UiFrame&, Rect, const <Name>Props&)`
in `src/dink/ui/components/<Name>.h`:

`BookRow`, `Button`, `ConfirmDialog`, `CoverTile`, `EmptyState`, `HeaderBar`,
`HeroBookCard`, `InlineProgress`, `Pager`, `SearchKeyboard`, `SegmentedFilter`,
`SettingRow`, `Sheet`, `SliderRow`, `StatusStrip`, `TabBar`, `Toast`.

The Components board shows every one of them in each of its states.

## Views, targets and strings

A view is `void draw<Screen>(Canvas&, UiFrame&, const <Screen>State&)`, declared
in `src/dink/screens/<Screen>.h`. It lays out components and calls no drawing
primitive itself.

- **Targets.** Whatever can be touched or focused is declared with `target`
  (or `targetWithHit`, `dragTarget`, `keyTarget`) from `Basics.h`, with an
  `Action` of `src/dink/ui/Actions.h`, a value and a layer. The view raises the
  action and never handles it. Focus order is the order of the calls. The
  pressed and focused looks come from the frame's `stateFor(action, value)`.
- **Strings.** Fixed copy is an entry of `src/dink/ui/Strings.h` with an
  English and a Vietnamese text, drawn by its `StringId`. A view holds no
  string literal that the reader sees.
- **The record.** Every target, label, image and reading-text rectangle is
  written to a `Record`, which the tests and the board rules read: a label
  that was cut, a target under 104x104 or closer than 16 px to another fail
  the board.

## Adding a screen and getting its board approved

1. Add the state struct and the view under `src/dink/screens/`, new strings to
   `Strings.h` in both languages, and new actions to `Actions.h` and to
   `actionName` in `tools/dink/simulator/BoardRunner.cpp`.
2. Add `test/dink/catalogue/<Screen>Board.cpp`: one `StateDef` per state, with
   the matrix bits it fills (`kLoading`, `kEmpty`, `kPopulated`, `kWorstCase`,
   `kError`, `kOffline`, `kIndexing`), an input script for a focused or pressed
   state, and one `MatrixNote` for each catalogue state the screen does not
   show, saying why or which epic it is deferred to. Register the board in
   `test/dink/catalogue/Catalogue.cpp`. Worst cases draw from the dataset of
   `test/dink/dataset/`.
3. Write the view's tests under `test/dink/` first; they read the record, never
   the fixture they passed in.
4. Look at it: `bash tools/dink/sim <board>` for the window, `bash
   tools/dink/boards` for the gallery at `build/dink/boards/index.html`.
5. The owner looks at the board's page. With the owner's approval, run
   `bash tools/dink/boards --approve <board> --words "<the owner's own words>"`
   and commit the images, the manifest and the row it writes under
   `docs/dink/boards/`.
6. A later change that alters an approved image fails `bash tools/dink/boards
   --check`. When the change is intended, run `--update <board>`; the row
   reads `pending` and the boards gate, `bash tools/dink/boards --approved`,
   stays red until the owner approves the board again.
