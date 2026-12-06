# E2 — Fork, build and gates

**Date:** 2026-12-03
**Execution strategy:** sequential — inline execution
**Depth:** full — new-subsystem
**Product spec:** `docs/dforge/specs/2026-12-03-crossdink-design.md` (epic E2, requirements R4 to R7)
**Register:** `docs/dforge/registers/2026-12-03-e2-fork-build-gates.md`

## Decisions

- **Epic order.** Asked how E1's simulator gets the upstream UI and renderer code it needs,
  the owner answered "Do E2 first (Recommended)". E2 runs before E1. This supersedes the
  product spec's section 11 sentence that E1 is the first epic; its rule that no screen is
  implemented before its state board is approved still holds, because E2 builds no screen.
- **Hosting and CI.** Asked where Crossdink and the SDK fork live and where CI runs, the
  owner answered "Private GitHub repos + Actions (Recommended)": two private repositories
  with upstream as a second git remote, not formal GitHub forks.
- **Agent rules.** Asked what governs agent work in the fork, the owner answered
  "Crossdink's own CLAUDE.md (Recommended)": upstream's `AGENTS.md` and `.agents/` stay
  untouched as technical reference.
- **Toolchain.** Asked how the tools get installed, the owner answered "Native Windows,
  setup script (Recommended)": pinned tools installed by a script, run on this machine with
  the owner's go-ahead.
- **Approach.** Asked how the build and checks are packaged, the owner answered "Three thin
  scripts (Recommended)": `tools/dink/setup`, `build` and `check`, called alike by the
  owner, `gates.md` and CI.
- **Decided without asking, stated to the owner on 2026-12-03 with no objection:** upstream
  history is joined by a merge of unrelated histories, so no existing commit is rewritten;
  CI builds only the Plus; upstream's own workflows are disabled, not deleted.
- **Repository names (my choice):** `crossdink` and `crossdink-freeink-sdk`, both private,
  under the owner's GitHub account.
- **Upstream checks failing on Windows.** Asked how upstream checks that fail on Windows
  on untouched code are handled, the owner answered "Skip on Windows only (Recommended)".
- **Toolchain archive.** Asked when the archive the product spec's risk table calls for is
  made, the owner answered "Minimal archive in E2 (Recommended)".
- **Approval, 2026-12-03.** The owner answered "Approve, keep the normal stops" to the
  approval question, which carried the consent wording of 3.1.
- **CI proof.** Asked how E2 proves its CI when the work merges into `feat/crossdink` and
  not `main`, the owner answered "Draft pull request now (Recommended)": a draft pull
  request from `feat/crossdink` to `main` runs both jobs; the push-to-main and
  manual-dispatch runs are deferred until the programme branch reaches `main`.

Early CI: none

Finish: merge

## 1. Goal

Turn this docs-only repository into a working Crossdink fork: upstream code and history in
place, the Plus firmware building from a clean checkout with one command, every check
runnable with one command locally and in CI, and a gates file every later change must
pass. Nothing in this epic touches the device.

## 2. What exists today

Read on 2026-12-03 from upstream `feat-metalio-eink4plus` at commit `11825be` (SDK
submodule pinned at `4af0c3c`) and from this machine.

- Upstream builds the Plus with `pio run -e metalio_eink4_plus`: pioarduino platform
  `61.04.00-RC1`, pioarduino Core 6.2.0, Python 3.13.
- Upstream has 63 CMake test directories (62 under `test/` plus `lib/BlePageTurner/test`)
  and 13 Python tests registered in CTest (googletest 1.17, C++20), which need zlib and
  expat on the host. Ten test files in seven test directories include `test/ScopedTempDir.h`, which
  calls the POSIX function `mkdtemp`; the Windows compiler chosen here is not expected to
  provide it, so those suites will probably not compile on Windows.
- Formatting is clang-format 21 through `bin/clang-format-fix`, which rewrites files in
  place. Static analysis is cppcheck through `pio check`, which upstream runs only on its
  default device, never on the Plus environment.
- Upstream CI (`.github/workflows/ci.yml`) runs on `ubuntu-latest` only and builds ten
  devices. No upstream job builds anything on Windows.
- Upstream's `CLAUDE.md` is a git symbolic link to `AGENTS.md`, whose process rules
  (four-review handoff, per-commit human approval, `develop` as target) do not fit this
  project.
- Upstream's `platformio.ini` loads an ignored `platformio.local.ini` when one exists.
- Both sides have a `.gitattributes`; no other path exists on both sides.
- This machine has Python 3.14 and git, and none of PlatformIO, CMake, a C++ compiler or
  clang-format. Its git has `core.symlinks=false` and `core.autocrlf=true`. The `gh` login
  is invalid. The repository has no remote.

## 3. Design

### 3.1 Repositories and branches

| Thing | Value |
|---|---|
| `origin` | private `crossdink` on the owner's GitHub account |
| `upstream` remote | `https://github.com/crosspoint-reader/crosspoint-reader.git` |
| `upstream` branch | mirrors upstream's `feat-metalio-eink4plus`, never committed to; pushed to `origin` |
| `main` | Crossdink |
| SDK submodule | `freeink-sdk`, HTTPS URL changed to the private `crossdink-freeink-sdk`, which holds upstream's SDK history and has `Free-Ink/freeink-sdk` as its own `upstream` remote. Pinned at the commit upstream pins |

The upstream branch is fetched with full history and merged into the working branch with
`--allow-unrelated-histories`. The one conflict, `.gitattributes`, keeps both sides' lines.

Creating the two repositories and pushing to them needs a valid `gh` login, which only the
owner can provide (`gh auth login`), before the plan starts. The owner's approval of this
spec is the consent for: creating those two private repositories and pushing to them;
generating one SSH key pair, adding its public half as a read-only deploy key on
`crossdink-freeink-sdk` and its private half as an Actions secret on `crossdink`, then
deleting the private half from this machine; switching the repository's Actions setting
off and on and disabling six workflows; installing Python 3.13 and MSYS2 with winget; and
downloading PlatformIO's package store into `~/.platformio`. The spec review asks for it in
those words.

### 3.2 The upstream record and the additive rule

`docs/upstream-hooks.md` is the single record of how Crossdink relates to upstream:

- **Base:** the upstream commit and the SDK commit the fork currently contains. This
  recorded commit, not a computed merge base, is what every check compares against.
- **Hooks:** each upstream file Crossdink changes, with its path, the kind of change
  (`content`, `type`, `deleted`) and one line of reason.
- **Additive roots:** the list below, which the audit reads from this file.
- **Baseline notes:** each upstream check excluded under 3.5, with the failure seen.
- **Merge checklist**, in this order:
  1. Fetch the SDK's upstream and push it to `crossdink-freeink-sdk`, so every commit the
     new upstream tip can pin exists there.
  2. Fetch upstream. If the update is not a fast-forward (upstream rebased or retargeted
     its branch), reset the `upstream` mirror branch to the new tip; never merge it into
     the mirror.
  3. Merge the new tip into a `merge/upstream-<date>` branch, never directly into `main`.
  4. Before pushing the merge branch, list the workflow files the new tip adds; if there
     are any, push and disable them with the sequence of 3.6.
  5. Update the recorded base, re-run the baseline of 3.5 on the new base and prune entries
     that now pass, run both gates, and merge into `main` only when both are green. A merge that has reached `main` is never reverted there: a revert makes git
     treat those upstream commits as already merged and silently drop them next time. A
     bad merge is fixed forward.

`tools/dink/hooks-audit` (Python) reads the git index only, which equals `HEAD` in CI and
on a clean tree: `git ls-files -s` and `git diff --cached --raw --no-renames <base>`,
modes included. It never walks the working tree, so line endings, ignored build output and
untracked files cannot change its result; unstaged edits are not audited, so changes are
staged before Gate 1 is run. The kinds: `content` is the same mode with a different blob;
`type` is a different mode, whether or not the blob differs; `deleted` is absent from the
index. It fails when:

- a file that exists at the base is modified, deleted or changed in type and is not listed
  with that kind of change;
- a listed file does not differ from the base (a stale entry);
- a tracked file Crossdink adds lies outside the additive roots;
- the recorded base commit is missing, unparseable or not an ancestor of `HEAD`.

Additive roots: `src/dink/`, `lib/Dink*/`, `test/dink/`, `tools/dink/`, `docs/dforge/`,
`docs/dink/`, `docs/upstream-hooks.md`, `.github/workflows/dink-*.yml`, `.dforge/`.

Hook edits made by this epic, and no others:

| File | Kind | Reason |
|---|---|---|
| `.gitattributes` | content | the plan ledger's union merge rule |
| `CLAUDE.md` | type | symbolic link replaced by a regular file holding Crossdink's agent rules |
| `.gitmodules` | content | the SDK fork's URL |

Upstream's `.gitignore` already ignores every output this epic produces. Its bare pattern
`build` would also ignore the `tools/dink/build` script, so a tracked
`tools/dink/.gitignore` containing `!/build` re-includes it (additive, no hook).

Because this machine checks symbolic links out as plain files, writing new text into
`CLAUDE.md` and adding it would commit another symbolic link. The link is removed from the
index first (`git rm --cached`), and the result is accepted only at index mode `100644`.

### 3.3 Toolchain

`tools/dink/setup` installs what is missing, verifies what is present and changes nothing
on a second run. `tools/dink/setup --check` only verifies. Tools fall into two classes.
**Pinned** (Python 3.13.x, the `requirements.txt` set, the inner environment's
`pioarduino==6.2.0`, everything `platformio.ini` pins): `setup --check` fails on any other
version. **Host tools** (compiler, zlib, expat, CMake, Ninja, which come from rolling
distributions): `setup --check` requires presence, CMake 3.16 or newer and a C++20
compiler, and prints the version found, which the manifest records.
Setup is the one-time prerequisite; `build` and `check` each begin with `setup --check` and
stop with "run tools/dink/setup" when it fails.

| Tool | Version | Source on Windows | Source in CI |
|---|---|---|---|
| Python | 3.13 | winget | `actions/setup-python` |
| pioarduino Core 6.2.0, clang-format 21 and the Python packages the platform needs | exact, from `tools/dink/requirements.txt`: a full `==` freeze, with environment markers where Windows and Linux differ and a tagged URL where a package is not on the index | project `.venv` | the same file |
| PlatformIO's own inner Python environment | `pioarduino==6.2.0`, pinned and verified by `setup` as upstream CI does | `~/.platformio/penv` | the same |
| C++ compiler, zlib, expat, CMake, Ninja | as installed, version recorded | MSYS2 UCRT64 (winget, then pacman) | apt, plus `libpcre3`, which the Linux cppcheck binary needs |
| Platform, ESP-IDF, compilers, cppcheck | as `platformio.ini` pins | PlatformIO's package store | the same, cached |

**Line endings.** `core.autocrlf=false` and `core.longpaths=true` are set in this
repository before upstream is fetched and merged. `docs/dink/development.md` gives the
clone command `git clone -c core.autocrlf=false -c core.longpaths=true`. A tracked
`tools/dink/.gitattributes` containing `* text eol=lf` keeps the scripts runnable in a
clone made without it. `setup --check` fails when `core.autocrlf` is not `false` or when
`git ls-files --eol` shows a tracked file with LF in the index and CRLF in the working tree.

**Submodule.** `setup` runs `git submodule update --init --recursive`, and `setup --check`
fails when `freeink-sdk` is not checked out at the pinned commit. The plan's first task
reads the SDK's `.gitmodules` at the pinned commit; if a nested URL is relative, `setup`
and the workflow apply a `url.<base>.insteadOf` rewrite, and no commit is made in the SDK
fork.

Nothing is installed system-wide beyond winget's Python and MSYS2. The scripts are bash,
run from Git Bash on Windows and from the runner's shell in CI.

### 3.4 Build

`tools/dink/build` builds the upstream `metalio_eink4_plus` environment unchanged and
produces a complete, self-describing flash set in `build/dink/firmware/`:

- `bootloader.bin`, `partitions.bin`, `boot_app0.bin` and `firmware.bin`;
- `manifest.json`: each image's SHA-256 and flash offset; flash mode, frequency and size;
  the Crossdink, upstream and SDK commits; the platform pin; the versions of both Python
  environments and the host tools.

Bootloader and application must come from the same build, so the script:

1. fails if `platformio.local.ini` exists, because an ignored local override would make
   this build differ from a clean checkout without anyone seeing it. An override the Plus
   build truly needs becomes a tracked file under `tools/dink/` that `build` passes in
   explicitly, or a listed hook;
2. empties the output folder;
3. deletes the build directory's copies of the images the build generates
   (`bootloader.bin`, `partitions.bin`, `firmware.bin`) so this run must regenerate them,
   runs the build, and after exit 0 copies each image from the path, and records the
   offset, that the build itself reports (PlatformIO's project metadata for the
   environment), never from values written in the script. `boot_app0.bin` is shipped
   prebuilt by the platform: it is copied from the reported package path and marked
   `prebuilt` in the manifest with its package version. The script fails if any of the
   four paths or offsets is missing;
4. writes `manifest.json` last, through a temporary file and a rename, so its presence
   means the set is complete.

The script has no upload step; flashing belongs to E3.

`tools/dink/archive-toolchain`, run once after the first green build, copies the platform,
its packages and the Python wheels of both environments to a dated folder outside the
repository and writes the manifest's version list beside them. `docs/dink/development.md`
records the folder's path and size. The restore procedure belongs to E15's runbook.

### 3.5 Checks

`tools/dink/check` runs these steps in order, prints one result line per step, writes each
step's full output to `build/dink/logs/<step>.log`, and stops at the first failure with
the step's name and log path. It never modifies a source file.

1. Tools present at their exact versions (`setup --check`).
2. Formatting: `clang-format --dry-run -Werror` over tracked and untracked, non-ignored
   C and C++ files, with the same exclusions as `bin/clang-format-fix`. Upstream's script
   stays the fixer.
3. Static analysis: `pio check -e metalio_eink4_plus`, failing on any defect.
4. Host tests: the upstream CMake and CTest run over `test/`.
5. Hook audit (3.2); the `freeink-sdk` submodule points at `crossdink-freeink-sdk` and,
   after `git fetch origin` in the submodule, its pinned commit is an ancestor of a ref
   under `refs/remotes/origin/`.
6. The `tools/dink` scripts' own tests (`tools/dink/tests/`, Python `unittest`): the
   audit, the baseline parser and platform filter, and the failure paths of `build`,
   `check` and `setup --check`, run against stub tools on `PATH`.

**Baseline rule.** The plan's first task runs steps 2 to 4 and the build on the untouched
upstream commit, on Windows, and records the result, the run time of each step and the
cppcheck defect count; the first CI run records the same for Linux. A step that fails
there is upstream's failure, not Crossdink's. It is excluded in `tools/dink/baseline.txt`,
one entry per line:

`<windows|linux> <build-target|test|cppcheck-file> <name>`

- `build-target`: a host test target that does not compile on that platform. Host tests
  are built with keep-going, and only a listed target may fail to build.
- `test`: one CTest test, skipped on that platform.
- `cppcheck-file`: one file. `check` reads the environment's configured `check_flags` with
  `pio project config` and passes them, followed by one `--suppress` per entry, through
  `pio check --flags`, so `platformio.ini` is not edited and upstream's own flags are kept.
  The baseline task proves that with no entries the defect count equals plain
  `pio check -e metalio_eink4_plus`.

An entry applies to its platform only, so a suite that cannot compile on Windows still
runs in Linux CI. Upstream code is never edited to make a check pass. An entry is added
only from a run on the recorded base commit with no Crossdink change. `check` fails when
an entry names anything under an additive root, when an entry has no baseline note in
`docs/upstream-hooks.md`, when a note has no entry, or when an entry names a target, test
or file that does not exist.

### 3.6 CI

`.github/workflows/dink-ci.yml` runs on `ubuntu-latest` on a push to `main`, on a pull
request and on manual dispatch, with full history fetched so the recorded base commit is
present. Two jobs: `check` (`tools/dink/check`) and `build` (`tools/dink/build`, uploading
the firmware folder as an artifact). The workflow provides Python with
`actions/setup-python` and then runs `tools/dink/setup`, which installs everything else on
Linux, including `libpcre3` with upstream's checksum-verified fallback download. Local runs
prove Windows and CI proves Linux.

- **Private submodule.** The workflow checks out without submodules, then fetches the SDK
  over SSH with a read-only deploy key scoped to `crossdink-freeink-sdk` and stored as an
  Actions secret; the URL rewrite applies to that one repository, so the SDK's own public
  submodules still fetch over HTTPS.
- **Minutes.** A private repository draws on a monthly Actions quota. The workflow cancels
  a superseded run of the same branch, caches PlatformIO's package store and googletest,
  and skips the `build` job for changes confined to `docs/` and `.dforge/`. The baseline
  task records minutes per run so the cost against the owner's quota is known.
- **Upstream's workflows.** Two of upstream's six workflows fire on pull requests. Actions
  is disabled for the repository before the first push; after the push the six are
  disabled with `gh workflow disable`, and only then is Actions enabled again. If GitHub
  does not list workflows while Actions is off (Unknown; the first attempt settles it),
  Actions is enabled and the six are disabled at once, before any pull request, release or
  branch named `develop` exists. No file changes.

### 3.7 Gates

`docs/dforge/gates.md` declares:

| # | Gate | Command | Applies |
|---|---|---|---|
| 1 | Checks | `tools/dink/check` | always |
| 2 | Firmware build | `tools/dink/build` | always, except changes confined to `docs/` and `.dforge/` |

Each gate carries its `Green` text and a `Why` line.

### 3.8 Documents

- `CLAUDE.md`: what Crossdink is; where the product spec, roadmap and gates live; the
  additive rule and the hook list; the three commands; that upstream's `AGENTS.md` and
  `.agents/rules/` are technical reference whose process rules do not apply; and that the
  device is never flashed outside the procedure E3 defines.
- `docs/dink/development.md`: setup, build, check and branches.

### 3.9 Errors

- A missing or wrong-version tool: `build` and `check` stop at once and name the tool and
  the version found.
- A failed download or network error during `setup` or `build`: the script exits non-zero
  with the failing command; a second run continues from what is already installed.
- A failed or partial build: the output folder holds no `manifest.json`.

## 4. Out of scope

- Flashing, backup and device baselines (E3).
- Any Crossdink firmware code, a Crossdink build environment or version string, and the
  `test/dink/` wiring (E1 adds the first suite and its hook).
- A rehearsed restore from the toolchain archive (E15's runbook).
- Upstream's Git hook, release workflows and the other nine devices.
- The two tests of upstream's CI helper scripts (`test_firmware_stats.py`,
  `firmware_comment.test.js`), which serve only the disabled workflows.

## Acceptance

A1. [test, high] On the finished branch `tools/dink/hooks-audit` exits 0: every file that differs from the recorded base is listed in `docs/upstream-hooks.md` with its kind of change, and every added file lies under an additive root.
A2. [test, neg, high] The audit exits non-zero and names the cause in each of six cases: an upstream file modified but not listed, an upstream file deleted but not listed as `deleted`, a listed file that does not differ from the base, a new tracked file outside the additive roots, a file listed as `content` whose mode changed, and a recorded base that is missing, unparseable or not an ancestor of `HEAD`.
A3. [test, high] At epic close the base commit recorded in `docs/upstream-hooks.md` is an ancestor of `HEAD` and equals `refs/remotes/origin/upstream`, and the commit `main` pointed at before the upstream merge is an ancestor of `HEAD` (no existing commit rewritten); the equality clause is checked once and is not part of `tools/dink/check`. The `freeink-sdk` submodule points at `crossdink-freeink-sdk` at the SDK commit that base pins, and after `git fetch origin` in the submodule that commit is an ancestor of a ref under `refs/remotes/origin/`.
A4. [demo, high] `gh repo view` shows `crossdink` and `crossdink-freeink-sdk` as private, and `origin` carries the `main` and `upstream` branches.
A5. [test, high] In a fresh clone made with the documented clone command, `tools/dink/setup` followed by `tools/dink/build` exits 0 on Windows and on `ubuntu-latest`, and `build/dink/firmware/` holds the four images and a `manifest.json` whose SHA-256 values match the files and which gives an offset for each image.
A6. [test, neg, high] No `tools/dink` script, enumerated with `git ls-files tools/dink`, invokes an upload, erase or flash-write command, and `tools/dink/build` succeeds with no device connected.
A7. [test, neg, high] `tools/dink/build` exits non-zero when `platformio.local.ini` exists; and when images from an earlier build are planted in the output folder and the build then fails, the folder holds no `manifest.json` and none of the planted images.
A8. [test, high] `tools/dink/check` exits 0 on the finished branch, on Windows and on `ubuntu-latest`, prints one result line for each of its six steps, and leaves `git status` unchanged.
A9. [test, neg, high] `tools/dink/check` exits non-zero and names the failing step and its log file when an untracked C++ file under an additive root is mis-formatted, and when a host test fails.
A10. [test, neg, confirmed] A check that fails on the untouched upstream commit is excluded only through `tools/dink/baseline.txt`; each entry names one platform and one target, test or file; an entry for Windows does not remove that suite from the Linux run; and `check` fails if an entry names anything under an additive root, has no baseline note, or names a target, test or file that does not exist, and when a note has no entry.
A11. [test, high] A second run of `tools/dink/setup` installs nothing and exits 0 listing each tool with its version; `tools/dink/setup --check` exits non-zero and names the tool when one is missing or at another version.
A12. [demo, confirmed] A draft pull request from `feat/crossdink` to `main` runs `dink-ci` with the `check` and `build` jobs green and the firmware folder uploaded as an artifact, and all six upstream workflows show as disabled without ever having run.
A13. [demo, high] `docs/dforge/gates.md` declares the two gates of 3.7, each with `Command`, `Green`, `Applies` and `Why`, and the running-gates skill runs both to green on the finished branch.
A14. [test, high] `git ls-files -s CLAUDE.md` reports mode `100644`, and `AGENTS.md` and `.agents/` are identical to the recorded base.
A15. [demo, high] `docs/upstream-hooks.md` carries the base, the hook list, the additive roots, the baseline notes and the five-step merge checklist of 3.2; `CLAUDE.md` carries the content of 3.8; and `docs/dink/development.md` documents the clone command, setup, build, check and branches.
A16. [demo, confirmed] After the first green build a dated folder outside the repository holds the platform, its packages, the Python wheels of both environments and the version list, and `docs/dink/development.md` records its path and size.
A17. deferred — register row 5

A2, A6, A7, A9, A10 and A11 are proven by the `tools/dink/tests/` suite; A5 and A8 by the recorded Windows run and the CI run.

Requirement coverage: R4 — A1, A2, A3, A4, A14, A15. R5 — A5, A6, A7, A11, A15, A16. R6 — A8, A9, A10, A12. R7 — A13.

## Riskiest assumption

That the Plus firmware builds on native Windows. Upstream proves it only on Linux, the
platform is a release candidate, and the build runs fifteen build scripts that upstream
documents for Windows but proves in CI only on Linux.

unverified — the plan's first task verifies it

That task installs the toolchain and builds the untouched upstream commit on this machine
before anything else is built on it. If it fails for a reason a pin or a tracked override
(3.4) cannot fix, the work stops and the owner chooses between WSL2 for builds (the option
not taken on 2026-12-03) and waiting for an upstream fix.

## Critic findings

Architecture critic, 2026-12-03: 0 Blocker, 7 High, 8 Medium, 4 Nit. All seven High
findings were fixed in the spec; none was answered by keeping the design.

- High, fixed: the baseline rule could not express suites that fail to compile on Windows
  and applied one list to both platforms (3.5, A10).
- High, fixed: the merge checklist never synced the SDK fork (3.2 step 1, 3.5 step 5).
- High, fixed: no procedure for an upstream rebase; audit now compares against the recorded
  base (3.2).
- High, fixed: replacing `CLAUDE.md` would have committed another symbolic link (3.2, A14).
- High, fixed: the formatting step rewrote files and missed untracked ones (3.5 step 2, A9).
- High, fixed: the firmware folder could mix images from different builds (3.4, A7).
- High, fixed: an ignored local override escaped the clean-checkout requirement (3.4, A7).
- Medium, fixed: the audit read the working tree (3.2).
- Medium, fixed: the CI checkout lacked the history step 5 needs (3.6).
- Medium, fixed: the deploy-key mechanics were unspecified (3.6).
- Medium, fixed: versions were lower bounds and the inner Python environment was unmanaged (3.3).
- Medium, fixed: Linux static analysis lacked `libpcre3` and was never measured on the Plus (3.3, 3.5).
- Medium, fixed: the Actions minutes cost was unstated (3.6).
- Medium, fixed: the flash set lacked `boot_app0.bin` and offsets (3.4, A5).
- Medium, fixed: upstream merges had no rollback rule (3.2 step 4).
- Nit, fixed: Gate 2's scope is now "always, except docs" (3.7).
- Nit, fixed: `check` keeps each step's log (3.5).
- Nit, fixed: upstream workflows are disabled before the first push (3.6).
- Nit, fixed: `setup` is stated as the one-time prerequisite to R5's one command (3.3).

## Review rulings

Spec review seat, round 1, 2026-12-03: 22 rulings, 2 undecided (A10's question and the
toolchain archive, both asked at the spec review and answered in Decisions). No second round ran: the one High item
left open is an owner decision the seat cannot settle.

- Critic High findings 1 to 7 are present in the spec text; three were completed by the rulings below.
- 3.2, 3.4: upstream's `build` ignore pattern would hide `tools/dink/build`; a tracked `tools/dink/.gitignore` re-includes it and the conditional `.gitignore` hook is dropped.
- 3.4 step 3: the "written after the build started" rule is replaced by deleting generated images first and copying from the paths and offsets the build reports; `boot_app0.bin` is prebuilt.
- 3.3: line-ending settings are applied before upstream is merged, with a clone command and a `tools/dink/.gitattributes`.
- 3.2: the audit reads the index, and the three kinds of change are defined.
- 3.5 step 5, A3: the SDK commit must be an ancestor of a ref under `refs/remotes/origin/`.
- A3: the base-equals-mirror clause holds at epic close only and is not part of `check`.
- 3.3, A11: tools are pinned or host-class; only pinned ones fail on a version difference.
- 3.5: `check` passes upstream's configured cppcheck flags plus the baseline suppressions.
- 3.6: upstream's workflows are disabled after the first push with Actions off.
- 3.2 checklist: new workflows are handled before the merge branch is pushed.
- 3.5: baseline entries need a note, a real target and a run on the untouched base; pruned at each merge.
- 3.5 step 6: every `test` statement has a home in `tools/dink/tests/`.
- 3.1: the consent sentence names every action on the owner's account and machine.
- 3.3: `setup` initialises the submodule; nested relative URLs are rewritten, not committed.
- 3.6: the workflow runs `tools/dink/setup` for everything but Python.
- 3.2, A15: the additive roots live in `docs/upstream-hooks.md`.
- A2: six failure cases.
- A14, A15, R5: the document-content clauses moved to A15, which now also covers R5.
- Section 4: upstream's two CI-helper tests are out of scope.
- Sections 2, A10, Riskiest assumption: test counts and the Windows claim corrected.
- Decisions: the epic-order decision supersedes the product spec's "E1 is the first epic".
