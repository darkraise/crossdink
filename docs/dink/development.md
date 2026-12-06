# Developing Crossdink

Everything here runs from Git Bash on Windows, or a normal shell on Linux.
Do not use PowerShell: the scripts need Git's `bash`.

## Clone

```bash
git clone -c core.autocrlf=false -c core.longpaths=true --branch feat/crossdink https://github.com/darkraise/crossdink.git
cd crossdink
```

- Do not pass `--recursive`. `setup` initialises the submodules itself, after
  any URL rewrite it needs.
- A clone always needs `--branch`: `feat/crossdink` now, `main` once the
  programme branch has merged. Without it, a clone checks out `upstream`, the
  repository's default branch, which stays the untouched upstream mirror.

## Setup

```bash
bash tools/dink/setup
```

Installs the pinned toolchain and verifies it: Python 3.13, pioarduino Core
6.2.0, the platform `61.04.00-RC1` and its packages, clang-format 21, CMake,
Ninja and a host compiler (MSYS2 UCRT64 on Windows), and on Windows SDL2 for
the simulator window.

Green: one line `setup: <item> <version> ok` per item and exit 0. A line
`setup: <item> <found> — expected <requirement>` names what is wrong.
`bash tools/dink/setup --check` verifies without installing anything.

`setup` installs what is missing and removes nothing. When a line reads
`setup: requirements <package> — expected not installed`, `.venv` holds a
package `tools/dink/requirements.txt` does not list: delete `.venv` and run
`setup` again.

## Build

```bash
bash tools/dink/build
```

Builds the upstream `metalio_eink4_plus` environment unchanged and writes the
flash set to `build/dink/firmware/`: `bootloader.bin`, `partitions.bin`,
`boot_app0.bin`, `firmware.bin` and `manifest.json` (hashes, offsets, flash
settings, commits and tool versions).

Green: exit 0 and `build/dink/firmware/manifest.json` exists. A failed build
leaves no manifest. The script refuses to run while `platformio.local.ini`
exists, and it never uploads: flashing belongs to E3.

## Check

```bash
bash tools/dink/check
```

Runs six steps and stops at the first failure: `tools`, `format`, `static`,
`host-tests`, `audit`, `script-tests`.

Green: six lines `check: <step> ok` and exit 0. A failure prints
`check: <step> FAILED — see build/dink/logs/<step>.log`; every step's full
output is in `build/dink/logs/`.

One script test is opt-in, because it builds the simulator a second time in a
scratch tree: `Closing.test_token_change_is_caught` proves that a changed
token fails the boards check. It is skipped unless `DINK_ACCEPTANCE_BUILT=1`
is set and is run when an epic closes:
`DINK_ACCEPTANCE_BUILT=1 python -m unittest tools.dink.tests.test_e1_closing`.

Failures that upstream itself has are listed in `tools/dink/baseline.txt`,
one per platform, each with a note in `docs/upstream-hooks.md`. Nothing under
an additive root may be listed there.

## Boards

```bash
bash tools/dink/boards
```

Builds the host simulator into `build/dink/sim/`, renders every state of the
board catalogue into `build/dink/boards/` and writes a gallery there:
`index.html`, one page per board, `matrix.html` (which catalogue state each
screen shows, or why it shows none) and `copy.html` (every string in both
languages and the states that draw it). `--no-build` uses the simulator as it
is built.

The approved images are committed under `docs/dink/boards/`, one folder per
board with a `manifest.sha256`, and `docs/dink/boards/approvals.md` holds one
row per board.

- `--check` compares the committed images with the fresh render. Green: exit 0.
  A failure names the board and the image, for example
  `boards: home: populated.light.en.png: 412 pixels differ, box 32,96 620x48`,
  and leaves the fresh and the difference images in `build/dink/boards/diff/`.
- `--approve <board>... --words "<words>"` records the owner's approval with
  the owner's own words. It refuses a board whose records hold a truncated
  label or a target that is too small or too close to another.
- `--update <board>...` replaces a board's images after an intended change
  and sets its row to `pending` until the owner approves it again.
- `--approved` is the boards gate. Green: exit 0, which needs every board to
  have an `approved` row and `--check` to pass; otherwise it prints
  `boards: <board>: <no-row|pending>`.

The record is a convention, not a signature. Nothing binds a row to the
owner: whoever can commit can write one, and `--approved` checks the images
against the row, not who wrote it. The owner reading `approvals.md` at the
boards gate is the check.

`docs/dink/design-system.md` describes the tokens, the components and how a
screen gets its board.

## Simulator window

```bash
bash tools/dink/sim <board> [--state NAME] [--theme light|night] [--lang en|vi] [--landscape]
bash tools/dink/sim --list
```

Builds the simulator and opens one board in a window at device pixels, scaled
down by a whole factor on a display shorter than the panel. `--list` prints
every `<board>/<state>`. The window needs SDL2, which `tools/dink/setup`
installs and verifies on Windows; without it the command prints
`dink-sim: built without SDL2; run tools/dink/setup` and exits 2.

The mouse is one finger. Left and Right are the PREV and NEXT keys, Up, Down
and the page keys the volume buttons, Enter and Space BOOT, Escape HOME and P
the power key; a key or a press held for half a second is a long press. `[`
and `]` show the previous and the next state, T changes the theme, L the
language, and S saves the frame as a PNG into `build/dink/boards/`. Each
action a view raises is printed as `action: <name> <value>`.

## Branches

| Branch | Use |
|---|---|
| `main` | Crossdink. |
| `upstream` | A mirror of upstream's `feat-metalio-eink4plus`. Never committed to. |
| `feat/*` | Work in progress, merged into `main`. |
| `merge/upstream-<date>` | One upstream merge, checked before it reaches `main`. |

`upstream` stays the repository's default branch on GitHub. GitHub keeps
upstream's six workflows registered, and therefore disabled, only while the
default branch holds their files. Switching the default branch deletes their
records and their disabled state, and they would run again.

Merging a new upstream tip follows the merge checklist in
[`docs/upstream-hooks.md`](../upstream-hooks.md#merge-checklist).

## Toolchain archive

A copy of the pinned toolchain is kept outside the repository, so the
firmware can still be built when a download source disappears:

- Folder: `D:/Archives/crossdink/crossdink-toolchain-2026-12-03`
- Size: 6.3 GB

Its inventory is in [`toolchain-archive.md`](toolchain-archive.md).
