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
Ninja and a host compiler (MSYS2 UCRT64 on Windows).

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

Failures that upstream itself has are listed in `tools/dink/baseline.txt`,
one per platform, each with a note in `docs/upstream-hooks.md`. Nothing under
an additive root may be listed there.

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
