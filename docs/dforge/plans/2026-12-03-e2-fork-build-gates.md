# E2 Fork, Build and Gates Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: dforge:executing-plans. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turn this docs-only repository into a Crossdink fork whose Plus firmware builds and whose checks run with one command each, locally on Windows and in CI on Linux.

**Architecture:** Upstream's Plus branch is merged in with its history and left untouched; everything Crossdink adds lives under `tools/dink/`, `docs/dink/` and `docs/dforge/`. Three bash scripts (`setup`, `build`, `check`) wrap upstream's own commands, with Python helpers for the parts that need parsing, and a hook audit enforces the additive rule against a recorded upstream base commit.

**Tech Stack:** git, bash (Git Bash on Windows), Python 3.13 (`unittest`), pioarduino Core 6.2.0 with platform 61.04.00-RC1, CMake, Ninja, MSYS2 UCRT64, clang-format 21, GitHub CLI, GitHub Actions.

**Spec:** docs/dforge/specs/2026-12-03-e2-fork-build-gates-design.md

**Execution:** inline — `claude --model opus --effort high` — the hardest task totals 8 and Task 8 carries risk 3

**Parallelism:** sequential — inline execution

**Task check:** `python -m unittest discover -s tools/dink/tests -t .` — rule 3: the script tests are the fast, change-relevant subset; the full check needs a firmware-scale toolchain

**Integration check:** `bash tools/dink/check`

**CI:** none

**Worktree setup:** none

**Plan review:** 2026-12-03 — dforge:judge-opus — executability 12 / coherence 12 / coverage 15 / assumptions 13 (round 2)

## Global Constraints

- Nothing in this plan writes to the device. No script may invoke an upload, erase or flash-write command.
- Upstream files are never edited except the hooks the spec lists: `.gitattributes` (content), `CLAUDE.md` (type), `.gitmodules` (content). Upstream code is never edited to make a check pass.
- New files go only under the additive roots: `src/dink/`, `lib/Dink*/`, `test/dink/`, `tools/dink/`, `docs/dforge/`, `docs/dink/`, `docs/upstream-hooks.md`, `.github/workflows/dink-*.yml`, `.dforge/`.
- Pinned versions: Python 3.13.x, pioarduino Core 6.2.0 (also inside `~/.platformio/penv`), clang-format 21, platform `61.04.00-RC1`, PlatformIO environment `metalio_eink4_plus`. A fix that needs any other pin, or any build invocation other than `pio run -e metalio_eink4_plus`, is not made silently: stop and ask the owner.
- Upstream base: `crosspoint-reader/crosspoint-reader` branch `feat-metalio-eink4plus`. The spec read it at `11825be` with the SDK at `4af0c3c`; Task 1 records the full hashes of the tip it actually merges.
- Repository names: `crossdink` and `crossdink-freeink-sdk`, both private, on the owner's GitHub account, called `<owner>` below (read it with `gh api user --jq .login`). The `.gitmodules` URL is exactly `https://github.com/<owner>/crossdink-freeink-sdk.git`.
- Scripts are bash with a `#!/usr/bin/env bash` first line (Python helpers: `#!/usr/bin/env python3`) and run unchanged in Git Bash on Windows and on `ubuntu-latest`. This machine has `core.filemode=false`, so every entry point (`setup`, `build`, `check`, `hooks-audit`, `archive-toolchain`) is staged with `git update-index --chmod=+x` and must show index mode `100755`. Scripts call each other as `bash "$DINK_ROOT/tools/dink/<name>"` or `python "$DINK_ROOT/tools/dink/<name>"`.
- On Windows, run every script and test from Git Bash, not PowerShell, so `bash` resolves to Git's.
- `core.autocrlf=false` and `core.longpaths=true` are set in this repository before upstream is fetched.
- No existing commit is rewritten: no rebase, no force-push to `main` or `feat/crossdink`.
- Every long-running command gets an explicit bound: 60 minutes for a firmware build or `pio check`, 30 minutes for a toolchain install step, host-test build or CTest run, 120 minutes for a whole `check` run, 45 minutes for `gh run watch`, 10 minutes for a fetch, push or submodule update. On a timeout, kill the process tree and report; never leave a build or watcher running.
- The owner's consent (spec 3.1) covers exactly: creating the two private repositories and pushing to them; one SSH key pair used as a read-only deploy key and an Actions secret, its private half deleted from this machine afterwards; switching Actions off and on and disabling six workflows; installing Python 3.13 and MSYS2 with winget; downloading PlatformIO's package store. Anything beyond that is asked first.
- Commits follow `<type>(<scope>): <subject>`, subject at most 50 characters, no attribution lines.
- Windows Git Bash: a native program given a path built from `$PWD` or `$(pwd)` gets a POSIX form it cannot open; convert with `cygpath -m` first.
- Windows Git Bash: native program output ends lines with `\r`; pipe through `tr -d '\r'` before comparing or parsing.

## Contracts

**C1. `tools/dink/env.sh`** — sourced by every `tools/dink` bash script. Sets `DINK_ROOT` (repository top level, forward slashes) and `DINK_PLATFORM` (`windows` when `uname -s` starts with `MINGW` or `MSYS`, `linux` when it is `Linux`), and prepends the project `.venv` and, on Windows, MSYS2's `ucrt64/bin` to `PATH`. When `DINK_NO_ENV=1` it leaves `PATH` alone and keeps a `DINK_PLATFORM` and a `DINK_ROOT` already present in the environment; this is how tests choose the platform, the root and the tools.

**C2. `tools/dink/setup [--check]`** — exit 0 or 1. One line per verified item: `setup: <item> <version> ok`, or `setup: <item> <found version or "missing"> — expected <requirement>`. With `--check` it installs nothing. When `build` or `check` find it failing they print `run tools/dink/setup` and exit 1.

**C3. `docs/upstream-hooks.md`** — H2 sections in this order:
- `## Base`: three lines, `upstream: <40 hex>`, `sdk: <40 hex>`, `pre-merge-main: <40 hex>`.
- `## Additive roots`: a bullet list, one backticked root per bullet. Matching is by path component: a root ending in `/` matches every path below that directory; `*` matches inside one component only, never across `/`; a root with neither matches that exact path.
- `## Hooks`: a table `| Path | Kind | Reason |`, Kind one of `content`, `type`, `deleted`.
- `## Baseline notes`: a table `| Platform | Kind | Name | Failure |`.
- `## Merge checklist`: the five numbered steps written out in Task 4.

**C4. `python tools/dink/hooks-audit [--repo DIR] [--record FILE]`** — by default it reads the record from the index (`git show :docs/upstream-hooks.md`), never from the working tree; `--record FILE` reads that file instead (test fixtures). Exit 0 prints `hooks-audit: ok (<n> hooks, base <7 hex>)`. Exit 1 prints one line per problem, `hooks-audit: <code>: <path or detail>`, with codes `unlisted-change`, `unlisted-delete`, `stale-hook`, `outside-roots`, `kind-mismatch`, `bad-base`.

**C5. `tools/dink/baseline.txt`** — one entry per line, `<windows|linux> <build-target|test|cppcheck-file> <name>`; blank lines and lines starting with `#` are ignored. A `build-target` name is a host-test executable's name without extension; a `test` name is a CTest test name; a `cppcheck-file` name is a repository-relative path.
`python tools/dink/baseline.py list --platform <p> --kind <k>` prints the matching names, one per line.
`python tools/dink/baseline.py validate --record FILE --platform <p> [--targets FILE] [--tests FILE]` exits 0, or exits 1 printing `baseline: <code>: <entry>` with codes `malformed`, `additive-root`, `no-note`, `no-entry`, `unknown-name`. `--targets` and `--tests` are the current inventories for platform `<p>` (one name per line); `unknown-name` is judged for that platform's entries only, and only for a kind whose inventory was given, except `cppcheck-file`, which must be a tracked path.

**C6. `tools/dink/build`** — exit 0 leaves `build/dink/firmware/` holding `bootloader.bin`, `partitions.bin`, `boot_app0.bin`, `firmware.bin` and `manifest.json`. Manifest keys: `images` (a list of `{name, offset, sha256, prebuilt, package_version}`; `package_version` is null except on a prebuilt image), `flash` (`{mode, freq, size}`), `commits` (`{crossdink, upstream, sdk}`), `platform`, `tools` (item to version, from `setup --check`'s lines). Any exit 1 leaves no `manifest.json`: the old one is removed before any other action. When `platformio.local.ini` exists it prints `build: platformio.local.ini is present; remove it or move the override under tools/dink/` and exits 1 without building.

**C7. `tools/dink/check [--measure --tree DIR --report FILE]`** — steps, in order: `tools`, `format`, `static`, `host-tests`, `audit`, `script-tests`. Each prints `check: <step> ok`, or `check: <step> FAILED — see build/dink/logs/<step>.log` and exits 1 (after `tools` fails it also prints `run tools/dink/setup`). Every step's full output goes to `build/dink/logs/<step>.log`. `script-tests` runs `python -m unittest discover -s "${DINK_TESTS_DIR:-$DINK_ROOT/tools/dink/tests}" -t "$DINK_ROOT"`, so the start directory is a package (it holds `__init__.py`) below `DINK_ROOT`, and test modules import helpers by their full name (`from tools.dink.tests import stubs`), the form the Task check and the dotted-module runs also need. `DINK_CHECK_FLAGS_MODE` (`replace` or `append`, default set in the script from C8) selects how `static` passes flags.
With `--measure` it runs `format`, `static`, `host-tests` and a firmware build against the tree `DIR`, applies no baseline (its `static` step uses the same mode-dependent invocation as a normal run, with no suppression entries), never stops at a failure, and writes `FILE`: per step the command, pass or fail, duration in seconds; for `static` the defect count and each defect's repository-relative file and message; for `host-tests` the name of every executable that failed to build and every failing test. It exits 0 when the report was written.

**C8. Baseline record** — `docs/dink/baseline/2026-12-windows.md` and, from Task 8, `docs/dink/baseline/2026-12-linux.md`. Each holds: the commit measured; the commands run; per step pass or fail and duration; the cppcheck defect count with each defect's repository-relative file and message; every host-test executable that failed to build; every failing test. The Windows file also holds the install commands with versions, the `pip freeze` of both Python environments, `pio pkg list -e metalio_eink4_plus`, whether any nested SDK submodule URL is relative, the line `check-flags-mode: replace` or `check-flags-mode: append`, the metadata field names, the prebuilt `boot_app0.bin` package folder with the path of the `package.json` that holds its version, one sample `ninja -t targets all` line for a host-test executable, and whether `test/` registers tests with `add_test` or `gtest_discover_tests`. `docs/dink/baseline/metadata-metalio_eink4_plus.json` is the output of `pio project metadata -e metalio_eink4_plus --json-output`.

**C9. `tools/dink/tests/stubs.py`** — `make_env(stubs: dict[str, str], *, platform: str = "linux", root: str | None = None, tools: dict[str, str] | None = None) -> tuple[dict, pathlib.Path]`. It writes each `name -> bash script body` as an executable stub in a new temporary directory and returns an environment and that directory. Each `tools` entry is written the same way to `<root>/tools/dink/<name>` instead (it needs `root`): this is how a test replaces `setup`, which `build` and `check` reach through `$DINK_ROOT/tools/dink/setup` and never through `PATH`. The environment's `PATH` is the stub directory followed only by the directories holding `bash` and its core utilities and `git`. The running Python's directory is not on it: unless the test stubs `python` itself, the stub directory gets a `python` launcher that execs `sys.executable`. So no real `cmake`, `pio`, `ninja`, `clang-format`, `winget`, `pacman` or `pip` is reachable; it sets `DINK_NO_ENV=1`, `DINK_PLATFORM=<platform>` and, when given, `DINK_ROOT=<root>`. `calls(directory, name) -> list[str]` returns the argument lines a stub was called with (every stub, a `tools` one included, appends its arguments to `<directory>/<name>.calls`; the environment carries the directory as `DINK_STUB_DIR`). Test modules import it as `from tools.dink.tests import stubs`.

**C10. Toolchain archive receipt** — `docs/dink/toolchain-archive.md`, written by Task 5: the archive folder's absolute path, its size, the date, and its inventory counts. Task 7 links it.

## Assumptions (evidence)

- The Plus firmware builds on native Windows: unverified — Task 1 verifies it.
- PlatformIO's project metadata reports the path and offset of every flash image, including the prebuilt `boot_app0.bin` and the application offset: unverified — Task 1 verifies it and saves the JSON (C8). A missing field is a stop condition there.
- Whether `pio check --flags` replaces or adds to the configured `check_flags`: unverified — Task 1 verifies it from the effective cppcheck command line and records the mode (C8).
- Whether GitHub lists a repository's workflows while Actions is disabled: unverified — Task 2 verifies it and has a defined order for either answer.
- MSYS2 UCRT64 lacks `mkdtemp`, so about seven host test directories will not compile on Windows: inference from `test/ScopedTempDir.h:13` read on 2026-12-03; Task 1 measures it.
- Upstream's `.gitignore` has the bare pattern `build`, which would ignore `tools/dink/build`: read on 2026-12-03 (`.gitignore` line 17 of upstream `11825be`).
- This machine's git has `core.symlinks=false`, `core.autocrlf=true` and `core.filemode=false`: `git config` run on 2026-12-03 (the last reported by the plan review's `git config --get core.filemode`).
- The local `main` branch (`ce2dd02` on 2026-12-03) holds no workflow file, so pushing it triggers and registers nothing: `git ls-tree -r --name-only main` on 2026-12-03.
- `gh auth login` has been run by the owner and DNS resolution works before Task 1 starts: the owner was asked on 2026-12-03; Task 1's first step checks both and stops if either fails.
- CI line is `none` because no workflow of this project exists until Task 8 creates `dink-ci.yml`; upstream's six workflows arrive with the merge and are disabled in Task 2.
- The Task check applies from Task 3 on, when `tools/dink/tests` first exists; Tasks 1 and 2 are verified by the commands their steps name. The Integration check applies from Task 6 on, when `tools/dink/check` exists.
- The work branch is `feat/crossdink`: `git branch --show-current` on 2026-12-03 (HEAD `7b40d59`); Task 1 checks it again before merging.
- PlatformIO keeps a package's version in the `package.json` of its folder under `~/.platformio/packages`: unverified — Task 1 verifies it for the package holding `boot_app0.bin` and records the path (C8).
- `ninja -t targets all` prints `<output path>: <rule>` with a rule containing `EXECUTABLE_LINKER` for each executable, and `ctest --show-only=json-v1` gives each test's executable as `command[0]`: unverified — Task 1 verifies both and records a sample (C8).
- `pio check -v` prints the cppcheck command line: unverified — Task 1 verifies it; if it prints none, the mode is read from the defect counts of two runs, one with `--flags` holding only the probe and one plain, and that fallback is noted in the baseline file.
- None of upstream's six workflows is triggered by a push to a branch named `upstream`: read in upstream `11825be` on 2026-12-03; Task 2 reads each file's `on:` block again before the first push and stops if one would run.
- Plan review round 1 (Codex, 2026-12-03) scored executability 8, coherence 9, coverage 13, assumptions 10; every Critical and Important finding was applied. Round 2 (dforge:judge-opus) found no Critical finding and scored 12 / 12 / 15 / 13; its eight Important findings were applied in this revision. Decision on the borderline scores: proceed to execution, since the cap of 2 rounds is reached and no finding is open.

## Task index

1. Join upstream locally and prove the Windows build
2. Create the private repositories and the SDK fork
3. The setup script
4. The upstream record and the hook audit
5. The build script and the toolchain archive
6. The check script and the baseline list
7. Agent rules, developer guide and gates
8. The CI workflow and the epic's proof

---

### Task 1: Join upstream locally and prove the Windows build

**Files:**
- Modify: `.gitattributes` (merge conflict: keep both sides' lines)
- Create: `.gitmodules` (arrives with the upstream merge; Task 2 modifies it)
- Create: `CLAUDE.md` (arrives with the upstream merge; Task 7 replaces it)
- Create: `tools/dink/.gitattributes`, `tools/dink/.gitignore`
- Create: `docs/dink/baseline/2026-12-windows.md`, `docs/dink/baseline/metadata-metalio_eink4_plus.json`

**Interfaces:**
- Consumes: nothing.
- Produces: the merged tree, the local `upstream` branch, and the Windows half of C8.

**Items:** 1, 2
**Depends on:** none
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 2 = 7

- [ ] **Step 1: No new test, because this task measures upstream's untouched code and adds no Crossdink behaviour; its result is the recorded baseline (C8), which Tasks 3, 5 and 6 turn into tested scripts**

- [ ] **Step 2: Check the prerequisites**

Run `gh auth status` and `git ls-remote --heads https://github.com/crosspoint-reader/crosspoint-reader.git feat-metalio-eink4plus`.
Expected: `gh` reports a logged-in account and the second command prints one line. If either fails, stop and tell the owner which one; do not continue.

- [ ] **Step 3: Join upstream**

1. Confirm `git branch --show-current` prints `feat/crossdink`; if it prints anything else, stop and report. Then run `git config core.autocrlf false` and `git config core.longpaths true`.
2. Note three hashes for later: `git rev-parse main` (the pre-merge `main`), and after the fetch below, the upstream tip and the SDK gitlink it pins (`git ls-tree <tip> freeink-sdk`).
3. Add the remote `upstream` with the URL in Global Constraints and fetch `feat-metalio-eink4plus` with full history. Create the local branch `upstream` at the fetched tip without checking it out.
4. Merge `upstream` into the current branch with `--allow-unrelated-histories --no-ff`. The only expected conflict is `.gitattributes`: keep upstream's lines and this repository's line `docs/dforge/plans/completed.md merge=union`. Any other conflict means the assumptions are wrong: stop and report.
5. Create `tools/dink/.gitattributes` containing `* text eol=lf` and `tools/dink/.gitignore` containing `!/build`. Commit the merge and the two dotfiles as `chore(dink): merge upstream Plus branch`.
6. Verify, in this order: `git status --short` is empty; `git merge-base --is-ancestor upstream HEAD` exits 0; `git merge-base --is-ancestor <pre-merge main> HEAD` exits 0; `git check-ignore tools/dink/build` prints nothing; `git diff --stat upstream HEAD -- src lib test scripts platformio.ini partitions.csv boards` prints nothing (the build inputs equal the upstream base).
7. Run `git submodule update --init --recursive`. Start `docs/dink/baseline/2026-12-windows.md` with the measured commit (`git rev-parse HEAD`), the three hashes of item 2, and whether any URL in `freeink-sdk/.gitmodules` is relative.

- [ ] **Step 4: Install the toolchain by hand, recording every command**

Install, in this order, writing each command and the version it produced into the baseline file: Python 3.13 with winget; MSYS2 with winget, then with pacman the UCRT64 packages for gcc, zlib, expat, CMake and Ninja; a project `.venv` on Python 3.13 holding pioarduino Core 6.2.0 (the tag archive upstream's `ci.yml` installs), the Python packages that file lists, and clang-format 21; then `pio pkg install -e metalio_eink4_plus` and `pioarduino==6.2.0` inside `~/.platformio/penv`, as upstream's `docs/contributing/getting-started.md` describes for Windows. Save into the baseline file the `pip freeze` of `.venv`, the `pip freeze` of the penv, and `pio pkg list -e metalio_eink4_plus`.

- [ ] **Step 5: Prove the build**

Run `pio run -e metalio_eink4_plus` with output saved to a log under `build/`, a 60-minute bound, and no device connected.
Expected: exit 0 and `.pio/build/metalio_eink4_plus/firmware.bin` exists.
Then run `pio project metadata -e metalio_eink4_plus --json-output` and save it as C8's JSON file. It must give a path and an offset for the bootloader, the partition table and `boot_app0.bin`, and the application's path and offset. Record the exact field names in the baseline file, and the folder of the package that holds `boot_app0.bin` with the path and `version` value of its `package.json`.

Stop conditions, each written into the baseline file and committed before asking the owner:
- The build fails and the cause is not a missing install step: ask the owner to choose between WSL2 for builds and waiting for upstream (spec, Riskiest assumption).
- The build needs another pin or another invocation: ask, as Global Constraints say.
- The metadata lacks any of the four paths or offsets: report which, and name any other build-produced source that has them; Task 5 cannot start until the owner accepts a source.

- [ ] **Step 6: Measure the checks on untouched upstream**

Run each independently, logged and timed, and record in the baseline file what C8 lists:
1. Formatting: clang-format 21 with `--dry-run -Werror` over the files `bin/clang-format-fix` would format. `bash bin/clang-format-fix` itself is not run: it rewrites files.
2. Static analysis: `pio check -e metalio_eink4_plus --fail-on-defect low --fail-on-defect medium --fail-on-defect high`. Record the defect count and each defect's file and message.
3. Flags mode: run `pio check -e metalio_eink4_plus -v --flags "--suppress=dinkProbe"` and read the cppcheck command line PlatformIO prints. If the configured flags (for example `--check-level=exhaustive`) are still on it, record `check-flags-mode: append`; if only the probe flag is, record `check-flags-mode: replace`. If no command line is printed, use the fallback the Assumptions name.
4. Host tests: configure `test/` with CMake and Ninja into `build/test`, build with `-k 0`, run CTest. Record every executable that failed to build (the CMake executable targets whose output file is absent), with the first compiler error of each, and every failing test. Also record one `ninja -t targets all` line of a host-test executable, whether `ctest --show-only=json-v1` gives each test's executable as `command[0]`, and whether `test/` uses `add_test` or `gtest_discover_tests`.

Expected: a complete baseline file. Failures here are upstream's and are recorded, not fixed.

- [ ] **Step 7: Commit**

```bash
git add docs/dink/baseline
git commit -m "docs(dink): record the Windows baseline"
```

Report to the owner the build result, the failing targets and tests, the defect count and the durations.

### Task 2: Create the private repositories and the SDK fork

**Files:**
- Modify: `.gitmodules` (the `freeink-sdk` URL)

**Interfaces:**
- Consumes: the merged tree, the `upstream` branch and the SDK gitlink hash from Task 1.
- Produces: `origin` (private `crossdink`, default branch `main`) carrying `main`, `upstream` and `feat/crossdink`; the private `crossdink-freeink-sdk`; upstream's six workflows registered and disabled.

**Items:** 1
**Depends on:** Task 1
**Evaluation:** files 0 - spec 2 - coupling 1 - risk 2 = 5

- [ ] **Step 1: No new test, because the result is remote repository state; Task 6's tests `test_check.py::test_audit_step_fails_when_sdk_commit_not_on_origin` and `::test_audit_step_fails_on_another_owners_sdk` catch a wrong submodule URL or an unpushed SDK commit, and the steps below verify the rest by command**

- [ ] **Step 2: Create the SDK fork**

1. Create the private repository: `gh repo create <owner>/crossdink-freeink-sdk --private`.
2. In the `freeink-sdk` checkout: rename the remote `origin` to `upstream` and drop its symbolic head with `git remote set-head upstream -d`, so no branch named `HEAD` is pushed; add `https://github.com/<owner>/crossdink-freeink-sdk.git` as `origin`; `git fetch upstream '+refs/heads/*:refs/remotes/upstream/*' --tags`; then push with the explicit refspecs `git push origin 'refs/remotes/upstream/*:refs/heads/*' 'refs/tags/*:refs/tags/*'`.
3. In the superproject, set the `freeink-sdk` URL in `.gitmodules` to the exact URL in Global Constraints and run `git submodule sync`.

Verify: `git ls-remote --heads origin` in the submodule lists the same branch names and hashes as `git for-each-ref refs/remotes/upstream`; after `git fetch origin`, `git branch -r --contains <SDK gitlink hash>` lists at least one `origin/` ref; `git submodule status` still shows that hash.

- [ ] **Step 3: Create the main repository and neutralise upstream's workflows**

The six workflow files exist only on the `upstream` and `feat/crossdink` branches, and GitHub registers the workflows of the default branch. Before the first push, read the `on:` block of each of the six files and stop if any would run on a push to a branch named `upstream`. None of the six is triggered by a push to a branch named `upstream` (their triggers are a push to `develop`, pull requests, a published release, manual dispatch and another workflow's completion), so `upstream` is pushed first and made the default branch until they are disabled.

1. `gh repo create <owner>/crossdink --private`, without pushing. Disable Actions: `gh api -X PUT repos/<owner>/crossdink/actions/permissions -F enabled=false`.
2. Add it as `origin` and push only `upstream`. Confirm it is the default branch (`gh repo view --json defaultBranchRef`).
3. Run `gh api repos/<owner>/crossdink/actions/workflows`. If it lists the six paths (`ci.yml`, `pr-firmware-links.yml`, `pr-formatting-check.yml`, `release.yml`, `release_candidate.yml`, `release-fonts.yml`), disable each with `gh workflow disable <file>` and then enable Actions. If it lists fewer than six while Actions is off, enable Actions, list again, and disable all six at once.
4. If, with Actions on and `upstream` as the default branch, any of the six still cannot be listed or disabled: stop. Push nothing else, open no pull request, and report to the owner which ones are missing.
5. Verify `gh workflow list --all -R <owner>/crossdink` shows exactly six workflows, all disabled, and `gh run list -R <owner>/crossdink` is empty.
6. Commit the `.gitmodules` change as `chore(dink): point the SDK submodule at the fork`. Push `main`, then `feat/crossdink`. Set the default branch to `main`: `gh repo edit <owner>/crossdink --default-branch main`.

Verify: `gh repo view <owner>/crossdink --json visibility,defaultBranchRef` prints `PRIVATE` and `main`, and the SDK repository prints `PRIVATE`; `git ls-remote --heads origin` lists `main`, `upstream` and `feat/crossdink`; `gh workflow list --all` still shows six disabled workflows; `gh run list` is still empty.

- [ ] **Step 4: Commit**

The `.gitmodules` commit of Step 3 is this task's commit.

### Task 3: The setup script

**Files:**
- Create: `tools/dink/env.sh`
- Create: `tools/dink/setup`
- Create: `tools/dink/requirements.txt`
- Create: `tools/dink/platform-packages.txt`
- Test: `tools/dink/tests/__init__.py`, `tools/dink/tests/stubs.py`, `tools/dink/tests/test_setup.py`

**Interfaces:**
- Consumes: the commands, freezes and package list recorded in C8.
- Produces: C1, C2 and C9.

**Items:** 2
**Depends on:** Task 1
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 1 = 6

- [ ] **Step 1: Write the failing test**

Every test uses `stubs.make_env` (C9) and a temporary git repository with `core.autocrlf=false`, a fake `.venv` and a fake `freeink-sdk` gitlink. The **complete passing fixture** has stubs for `python` (3.13.1), `pio` (`--version` 6.2.0; `pkg list` printing the lines of the fixture's `platform-packages.txt`), a penv `pip` reporting `pioarduino==6.2.0`, a venv `pip` whose `freeze` prints the fixture's `requirements.txt` lines, `clang-format` (21.1.0), `cmake` (3.31.2; its find-package probe for zlib and expat succeeds), `ninja` (1.12.1) and `g++` (accepts `-std=c++20`), and the submodule checked out at the pinned commit. Each negative test changes exactly one of these.

- `tools/dink/tests/test_setup.py::test_check_passes_on_the_complete_fixture` (integration): asserts `setup --check` exits 0 and prints one `setup: <item> <version> ok` line for each of python, pioarduino-core, pioarduino-core-penv, clang-format, platform-packages, requirements, cmake, ninja, c++20, zlib, expat, autocrlf, line-endings, submodule; fails today because `tools/dink/setup` does not exist.
- `::test_check_names_a_missing_tool` (integration): the fixture without the `cmake` stub; asserts exit 1 and the line `setup: cmake missing — expected 3.16 or newer`; fails today because the script does not exist.
- `::test_check_rejects_another_pinned_version` (integration): `clang-format` printing 19.1.0; asserts exit 1 and a line starting `setup: clang-format 19.1.0 — expected 21`; fails today because the script does not exist.
- `::test_check_rejects_a_transitive_package_mismatch` (integration): the venv `pip freeze` prints `urllib3==1.26.19` where the fixture's `requirements.txt` has `urllib3==1.26.20`; asserts exit 1 and a line starting `setup: requirements urllib3==1.26.19 — expected urllib3==1.26.20`; fails today because the script does not exist.
- `::test_check_rejects_a_platform_package_mismatch` (integration): `pio pkg list` prints one package at another version than `platform-packages.txt`; asserts exit 1 and a line starting `setup: platform-packages`; fails today because the script does not exist.
- `::test_check_accepts_host_tool_versions_above_the_floor` (integration): `cmake` 3.99.0 and `ninja` 1.99.0; asserts exit 0 and that both versions are printed; fails today because the script does not exist.
- `::test_check_rejects_autocrlf_true` (integration): the repository with `core.autocrlf=true`; asserts exit 1 and the line `setup: autocrlf true — expected false`; fails today because the script does not exist.
- `::test_check_rejects_a_submodule_off_its_pin` (integration): the submodule checked out one commit away; asserts exit 1 and a line starting `setup: submodule`; fails today because the script does not exist.
- `::test_check_mutates_nothing` (integration): on the complete fixture, asserts that after `setup --check` the recorded calls (C9) of `winget`, `pacman` and `apt-get` are empty and that no `pip` call has `install`, `download` or `wheel` as its first argument; fails today because the script does not exist.
- `::test_second_setup_run_installs_nothing` (integration): with stateful stubs (an install call creates a marker file that makes the matching verification pass afterwards) starting from nothing installed, runs `setup` twice; asserts the first run made install calls and exited 0, and the second run made no `winget`, `pacman`, `apt-get` call and no `pip install` call and exited 0; fails today because the script does not exist.
- `::test_stub_path_hides_real_tools` (unit): with `make_env({})`, runs `bash -c 'command -v pip pio clang-format cmake ninja'` in that environment; asserts it prints nothing and exits non-zero, and that `python -c "print(1)"` still prints `1` through the launcher; fails today because `stubs.py` does not exist.
- `::test_entry_points_are_executable_in_the_index` (unit): for each of `setup`, `build`, `check`, `hooks-audit`, `archive-toolchain` that `git ls-files -s tools/dink` lists in the real repository, asserts its mode is `100755` and its first line starts with `#!/usr/bin/env `, and asserts `setup` is among them; fails today because `setup` is not tracked.

- [ ] **Step 2: Run test to verify it fails**

Run: `python -m unittest tools.dink.tests.test_setup -v` from the repository top level.
Expected: FAIL, the script is missing.

- [ ] **Step 3: Implement**

1. `tools/dink/tests/stubs.py`: as C9.
2. `tools/dink/env.sh`: as C1.
3. `tools/dink/requirements.txt`: every line of C8's `.venv` freeze as an exact `==` pin, with the tagged archive URL for pioarduino Core 6.2.0. It is Windows-verified here; Task 8 adds `; sys_platform` markers from the Linux freeze.
4. `tools/dink/platform-packages.txt`: the name and version lines of C8's `pio pkg list -e metalio_eink4_plus`.
5. `tools/dink/setup`: without `--check`, perform the installs Task 1 recorded, each skipped when its item already verifies: on Windows, winget for Python 3.13 and MSYS2, then pacman; on Linux, `apt-get` for the compiler, zlib, expat, CMake, Ninja and `libpcre3`, with the checksum-verified fallback download from upstream's `ci.yml` when apt has no `libpcre3`. Then on both: create `.venv`, `pip install -r tools/dink/requirements.txt`, `pio pkg install -e metalio_eink4_plus`, pin `pioarduino==6.2.0` in `~/.platformio/penv`, set `core.autocrlf=false` and `core.longpaths=true`, apply the `url.<base>.insteadOf` rewrite first if C8 says a nested SDK URL is relative, and run `git submodule update --init --recursive`.
6. Verification, shared by both modes, prints C2's lines for the fourteen items the first test names. Pinned class, where any other version fails: python 3.13.x; pioarduino-core 6.2.0 in `.venv` and in the penv; clang-format 21; `requirements` (every distribution `pip freeze` reports equals its line in `requirements.txt` for this platform, none missing, none extra); `platform-packages` (every line of `platform-packages.txt` appears in `pio pkg list`). Host class, presence and a floor with the version printed: cmake 3.16 or newer, ninja, a compiler accepting `-std=c++20`, zlib and expat found by a CMake `find_package` probe. Repository state: `autocrlf` is `false`; `line-endings` (no tracked file with LF in the index and CRLF in the working tree, from `git ls-files --eol`); `submodule` (`freeink-sdk` is checked out at the commit the index pins).
7. Stage `setup` with `git update-index --chmod=+x`.

- [ ] **Step 4: Run test to verify it passes**

Run: `python -m unittest tools.dink.tests.test_setup -v`
Expected: PASS, twelve tests.
Then, each bounded at 30 minutes, run `bash tools/dink/setup` twice on this machine. Expected: both exit 0 and the second prints only `ok` lines.

- [ ] **Step 5: Commit**

```bash
git add tools/dink/env.sh tools/dink/setup tools/dink/requirements.txt tools/dink/platform-packages.txt tools/dink/tests
git update-index --chmod=+x tools/dink/setup
git commit -m "feat(dink): add the toolchain setup script"
```

### Task 4: The upstream record and the hook audit

**Files:**
- Create: `docs/upstream-hooks.md`
- Create: `tools/dink/hooks-audit`
- Test: `tools/dink/tests/test_hooks_audit.py`

**Interfaces:**
- Consumes: the three hashes Task 1 recorded.
- Produces: C3 and C4.

**Items:** 1
**Depends on:** Task 1
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 1 = 6

- [ ] **Step 1: Write the failing test**

Every test builds a temporary git repository: a base commit holding `a.txt`, `b.txt` and a symbolic-link entry `link` (mode 120000, written with `git update-index --cacheinfo`), then later commits, and a record in C3's form whose `upstream:` is the base commit. Unless a test says otherwise the record is passed with `--record`.

- `tools/dink/tests/test_hooks_audit.py::test_clean_fork_passes` (integration): `a.txt` modified and listed as `content`, a new file `tools/dink/x/y.py`, roots `tools/dink/`; asserts exit 0 and the exact line `hooks-audit: ok (1 hooks, base <first 7 hex of the base>)`; fails today because `tools/dink/hooks-audit` does not exist.
- `::test_unlisted_change` (integration): `a.txt` modified, not listed; asserts exit 1 and `hooks-audit: unlisted-change: a.txt`; fails today because the script does not exist.
- `::test_unlisted_delete` (integration): `b.txt` removed, not listed; asserts exit 1 and `hooks-audit: unlisted-delete: b.txt`; and listed as `deleted`, asserts exit 0; fails today because the script does not exist.
- `::test_stale_hook` (integration): `a.txt` listed as `content` and unchanged; asserts exit 1 and `hooks-audit: stale-hook: a.txt`; fails today because the script does not exist.
- `::test_root_matching_is_by_component` (integration): roots `tools/dink/`, `lib/Dink*/`, `docs/upstream-hooks.md`, `.github/workflows/dink-*.yml`. Asserts exit 0 for the added files `tools/dink/a/b/c.py`, `lib/DinkLibrary/src/x.cpp`, `docs/upstream-hooks.md`, `.github/workflows/dink-ci.yml`; and asserts `hooks-audit: outside-roots: <path>` for each of `tools/dinky/x`, `lib/Other/x.cpp`, `lib/DinkLibrary.cpp`, `docs/upstream-hooks.md.bak`, `.github/workflows/dink-a/b.yml`, `src/new.cpp`; fails today because the script does not exist.
- `::test_kind_mismatch` (integration): `link` replaced by a regular file (mode 100644) and listed as `content`; asserts exit 1 and `hooks-audit: kind-mismatch: link`; listed as `type`, asserts exit 0; fails today because the script does not exist.
- `::test_bad_base_malformed` (integration): a record whose `upstream:` value is `xyz`, and one with no `upstream:` line; asserts exit 1 and a line starting `hooks-audit: bad-base:` each time; fails today because the script does not exist.
- `::test_bad_base_unavailable_object` (integration): `upstream:` is forty hex digits naming no object; asserts exit 1 and a line starting `hooks-audit: bad-base:`; fails today because the script does not exist.
- `::test_bad_base_not_an_ancestor` (integration): `upstream:` names an existing commit on an unrelated root that is not an ancestor of `HEAD`; asserts exit 1 and a line starting `hooks-audit: bad-base:`; fails today because the script does not exist.
- `::test_reads_the_index_not_the_working_tree` (integration): `a.txt` edited in the working tree but not staged, plus an untracked file outside the roots; asserts exit 0; fails today because the script does not exist.
- `::test_default_record_is_read_from_the_index` (integration): without `--record`; the staged `docs/upstream-hooks.md` does not list a staged change to `a.txt`, while the working-tree copy of the record does; asserts exit 1 and `hooks-audit: unlisted-change: a.txt`; fails today because the script does not exist.

- [ ] **Step 2: Run test to verify it fails**

Run: `python -m unittest tools.dink.tests.test_hooks_audit -v`
Expected: FAIL, the script is missing.

- [ ] **Step 3: Implement**

1. `tools/dink/hooks-audit`: a Python script with the CLI of C4. Read the record from the index unless `--record` is given. Validate the base before anything else: forty hex digits, `git cat-file -e <base>^{commit}`, and `git merge-base --is-ancestor <base> HEAD`; any failure is `bad-base` and ends the run. Then read `git ls-files -s` and `git diff --cached --raw --no-renames <base>` only. A differing path that exists at the base is `deleted` when absent from the index, `type` when its mode differs, otherwise `content`; it must be listed with that kind. A listed path that does not differ is `stale-hook`. A path absent at the base is an addition and must match a root by C3's component rule. Report every problem, then exit 1.
2. `docs/upstream-hooks.md` in C3's form: the three real hashes; the additive roots of Global Constraints; the hooks made so far (`.gitattributes` content, `.gitmodules` content); an empty Baseline notes table; and this merge checklist:
   1. Fetch the SDK's upstream and push it to `crossdink-freeink-sdk`, so every commit the new upstream tip can pin exists there.
   2. Fetch upstream. If the update is not a fast-forward, reset the `upstream` mirror branch to the new tip; never merge into the mirror.
   3. Merge the new tip into a `merge/upstream-<date>` branch, never directly into `main`.
   4. Before pushing the merge branch, list the workflow files the new tip adds; if there are any, register and disable them before any pull request exists.
   5. Update the recorded base, re-run the baseline measurement on the new base and prune entries that now pass, run both gates, and merge into `main` only when both are green. A merge that has reached `main` is never reverted there; a bad merge is fixed forward.
3. Stage `hooks-audit` with `git update-index --chmod=+x`.

- [ ] **Step 4: Run test to verify it passes**

Run: `python -m unittest tools.dink.tests.test_hooks_audit -v`
Expected: PASS, eleven tests.
Then stage everything and run `python tools/dink/hooks-audit`. Expected: `hooks-audit: ok (2 hooks, base <7 hex>)`.

- [ ] **Step 5: Commit**

```bash
git add docs/upstream-hooks.md tools/dink/hooks-audit tools/dink/tests/test_hooks_audit.py
git update-index --chmod=+x tools/dink/hooks-audit
git commit -m "feat(dink): add the upstream hook audit"
```

### Task 5: The build script and the toolchain archive

**Files:**
- Create: `tools/dink/build`
- Create: `tools/dink/flashset.py`
- Create: `tools/dink/archive-toolchain`
- Create: `docs/dink/toolchain-archive.md`
- Test: `tools/dink/tests/test_build.py`

**Interfaces:**
- Consumes: C1, C2, C3 (the `## Base` hashes), C9, and the metadata field names in C8.
- Produces: C6 and C10.

**Items:** 2
**Depends on:** Task 1, Task 3, Task 4
**Evaluation:** files 2 - spec 2 - coupling 1 - risk 1 = 6

- [ ] **Step 1: Write the failing test**

The fixture is a temporary git repository (passed as `DINK_ROOT`, C9) holding: one commit; a record in C3's form with distinct `upstream:` and `sdk:` hashes; a `freeink-sdk` directory that is its own git repository with one commit; copies of `build`, `flashset.py` and `env.sh` under `tools/dink/`; a `setup` stub placed at `tools/dink/setup` through `make_env`'s `tools` argument (C9), printing `setup: python 3.13.1 ok` and `setup: cmake 3.31.2 ok`; and a `pio` stub whose `run` writes `bootloader.bin`, `partitions.bin` and `firmware.bin` with distinct contents into the build directory, and whose `project metadata` prints JSON shaped like C8's file: those three paths with offsets 8192, 32768 and 65536, a prebuilt `boot_app0.bin` in a fake package folder `framework-x` whose `package.json` holds `"version": "4.0.0-rc1"`, at offset 57344, flash mode `qio`, frequency `80m`, size `16MB`, and platform `61.04.00-RC1`.

- `tools/dink/tests/test_build.py::test_success_writes_the_exact_manifest` (integration): asserts exit 0, that `build/dink/firmware/` holds exactly the four images and `manifest.json`, and that the parsed manifest equals the expected object in full: four `images` with the names, the four offsets above, each file's real SHA-256, `prebuilt` true only for `boot_app0.bin` with `package_version` `4.0.0-rc1` and null for the others; `flash` `{mode: qio, freq: 80m, size: 16MB}`; `commits` holding the fixture's HEAD, the record's `upstream:` and the submodule's HEAD; `platform` `61.04.00-RC1`; `tools` `{python: 3.13.1, cmake: 3.31.2}`; fails today because `tools/dink/build` does not exist.
- `::test_local_override_is_refused_and_clears_the_old_set` (integration): the output folder pre-filled with four images and a `manifest.json`, plus a `platformio.local.ini`; asserts exit 1, the exact message of C6, no `manifest.json` afterwards, and no recorded `pio` call; fails today because the script does not exist.
- `::test_failed_setup_check_clears_the_old_set` (integration): the same pre-filled folder and a `setup` stub that exits 1; asserts exit 1, the line `run tools/dink/setup`, no `manifest.json`, and no recorded `pio` call; fails today because the script does not exist.
- `::test_failed_build_leaves_no_stale_set` (integration): the pre-filled folder and a `pio` stub whose `run` exits 1; asserts exit 1 and that the folder holds no `manifest.json` and none of the planted images; fails today because the script does not exist.
- `::test_generated_images_must_be_regenerated` (integration): stale `bootloader.bin`, `partitions.bin` and `firmware.bin` already in the build directory and a `pio` stub whose `run` exits 0 without writing them; asserts exit 1 and no `manifest.json`; fails today because the script does not exist.
- `::test_missing_offset_fails` (integration): metadata without the application offset; asserts exit 1 and no `manifest.json`; fails today because the script does not exist.
- `::test_device_write_guard` (unit): a function `device_write_lines(text) -> list[str]` in the test module returns the lines that invoke `pio` or `platformio` with `-t upload`, `--target upload`, `-t erase` or `--target erase`, or invoke `esptool` (any spelling ending in `esptool` or `esptool.py`) with `write_flash`, `write-flash`, `erase_flash`, `erase-flash` or `erase_region`. Asserts it returns one line for each of five forbidden sample commands (the samples are assembled from string pieces so the test file does not match itself), returns nothing for the harmless lines `# never upload from here` and `echo "no upload step"`, and returns nothing for every file `git ls-files tools/dink` lists in the real repository, tests included; fails today because the function does not exist.

- [ ] **Step 2: Run test to verify it fails**

Run: `python -m unittest tools.dink.tests.test_build -v`
Expected: FAIL, the script is missing.

- [ ] **Step 3: Implement**

1. `tools/dink/build` (bash), in this order: source `env.sh`; delete `build/dink/firmware/manifest.json`; refuse `platformio.local.ini` as C6; run `setup --check` and on failure print `run tools/dink/setup` and exit 1; empty `build/dink/firmware/`; delete the build directory's `bootloader.bin`, `partitions.bin` and `firmware.bin`; run `pio run -e metalio_eink4_plus` with output to `build/dink/logs/build.log`; on exit 0 run `flashset.py`. It has no upload step.
2. `tools/dink/flashset.py`: read `pio project metadata -e metalio_eink4_plus --json-output` using the field names C8 records; resolve the four image paths and offsets; fail when any is missing or a generated image does not exist; copy the four into the output folder; compute SHA-256; take the prebuilt image's `package_version` from the `version` field of the `package.json` in its package folder (the nearest ancestor directory of the image that holds one; C8 records the real path), failing when there is none; write C6's manifest to a temporary file in the output folder and rename it to `manifest.json` as the last action. `commits` come from `git rev-parse HEAD`, the staged record's `upstream:` line, and `git -C freeink-sdk rev-parse HEAD`; `tools` from the lines `setup --check` printed.
3. `tools/dink/archive-toolchain <destination>` (bash): refuse a destination inside the repository. Into `<destination>/crossdink-toolchain-<YYYY-MM-DD>/` copy the platform folder and every package folder `platform-packages.txt` names from `~/.platformio`; a wheel for every line of `requirements.txt` on this platform and of the penv's freeze, using `pip download` and, for a distribution that arrives as a source archive, `pip wheel`; and a copy of the current manifest's `platform` and `tools` values. Then verify the inventory: one wheel per frozen distribution in each environment and one folder per platform package, failing with the missing names otherwise. Print the folder, its size and the two counts.
4. Stage `build` and `archive-toolchain` with `git update-index --chmod=+x`.

- [ ] **Step 4: Run test to verify it passes**

Run: `python -m unittest tools.dink.tests.test_build tools.dink.tests.test_setup -v`
Expected: PASS (seven and twelve tests).
Then, with no device connected and a 60-minute bound, run `bash tools/dink/build`. Expected: exit 0 and a manifest whose four hashes match the files.
Then ask the owner for a destination outside the repository if none is recorded, run `bash tools/dink/archive-toolchain <destination>` bounded at 30 minutes, and write C10's receipt from its output.

- [ ] **Step 5: Commit**

```bash
git add tools/dink/build tools/dink/flashset.py tools/dink/archive-toolchain tools/dink/tests/test_build.py docs/dink/toolchain-archive.md
git update-index --chmod=+x tools/dink/build tools/dink/archive-toolchain
git commit -m "feat(dink): add the firmware build script"
```

### Task 6: The check script and the baseline list

**Files:**
- Create: `tools/dink/check`
- Create: `tools/dink/baseline.py`
- Create: `tools/dink/baseline.txt`
- Modify: `docs/upstream-hooks.md` (the Baseline notes table)
- Modify: `docs/dink/baseline/2026-12-windows.md` (the measured results, regenerated by `check --measure`)
- Test: `tools/dink/tests/test_baseline.py`, `tools/dink/tests/test_check.py`

**Interfaces:**
- Consumes: C1, C2, C3, C4, C9, and the `check-flags-mode` line in C8.
- Produces: C5 and C7.

**Items:** 3
**Depends on:** Task 1, Task 3, Task 4
**Evaluation:** files 2 - spec 2 - coupling 1 - risk 1 = 6

- [ ] **Step 1: Write the failing test**

`test_baseline.py` uses temporary files only. The record fixture has the root `tools/dink/` and Baseline notes rows as each test states.

- `tools/dink/tests/test_baseline.py::test_list_filters_by_platform_and_kind` (unit): a file with `windows build-target css_parser_test`, `linux test Foo.Bar` and a comment line; asserts `list --platform windows --kind build-target` prints exactly `css_parser_test` and `list --platform linux --kind build-target` prints nothing; fails today because `baseline.py` does not exist.
- `::test_validate_rejects_a_malformed_line` (unit): the line `windows css_parser_test`; asserts exit 1 and `baseline: malformed: windows css_parser_test`; fails today because the module does not exist.
- `::test_validate_rejects_an_additive_root` (unit): `windows cppcheck-file tools/dink/x.cpp` with a matching note; asserts exit 1 and `baseline: additive-root: windows cppcheck-file tools/dink/x.cpp`; fails today because the module does not exist.
- `::test_validate_requires_a_note_and_an_entry` (unit): an entry with no note row asserts a line starting `baseline: no-note:`; a note row with no entry asserts a line starting `baseline: no-entry:`; fails today because the module does not exist.
- `::test_validate_unknown_name_uses_the_platform_inventory` (unit): entries `windows build-target gone_test` and `linux build-target other_test`, both with notes, `--platform windows --targets` listing only `css_parser_test`; asserts exit 1 and exactly one problem line, `baseline: unknown-name: windows build-target gone_test` (the Linux entry is not judged); with `--targets` listing `gone_test`, asserts exit 0; fails today because the module does not exist.

`test_check.py` builds a temporary git repository as `DINK_ROOT`, everything committed, in two commits. The base commit holds `test/CMakeLists.txt`, a `.gitignore` containing `/build/`, a `.gitmodules` naming `freeink-sdk` with the URL `https://github.com/alice/crossdink-freeink-sdk.git`, and the `freeink-sdk` gitlink. The second commit adds, all under the root `tools/dink/`, copies of `check`, `baseline.py`, `env.sh` and `hooks-audit`, a `baseline.txt`, and a sentinel package `tools/dink/sentinel/` (`__init__.py` and one passing `unittest` file that writes a marker file when it runs), plus `docs/upstream-hooks.md`: a record whose `upstream:` is the base commit, whose roots are `tools/dink/`, `src/dink/` and `docs/upstream-hooks.md`, and whose Hooks table is empty. `freeink-sdk/` is its own git repository with one commit, the gitlink's; its `remote.origin.url` is the `.gitmodules` URL, and its local config rewrites that URL with `url.<path>.insteadOf` to a bare repository in the temporary directory that holds the commit, so the audit's `git fetch origin` works offline. The superproject's `remote.origin.url` is `https://github.com/alice/crossdink.git` and is never fetched. Every test sets `DINK_TESTS_DIR` to the sentinel package. `setup` (exit 0) is a `tools` stub at `tools/dink/setup` (C9), left untracked and matched by the roots. Default `PATH` stubs: `clang-format` (exit 0), `pio` (`project config` prints two `check_flags`, `--a` and `--b`; `check` exits 0), `cmake` (configure and build exit 0), `ninja` (`-t targets all` prints `parser/alpha_test: CXX_EXECUTABLE_LINKER__alpha_test_` and `zip/beta_test: CXX_EXECUTABLE_LINKER__beta_test_` among lines for other rules), and `ctest` (`--show-only=json-v1` prints two tests, `Parser.One` whose `command[0]` is the absolute path of `build/test/parser/alpha_test` and `Zip.One` whose `command[0]` is that of `build/test/zip/beta_test`; a run exits 0). The fixture creates the executables `build/test/parser/alpha_test` and `build/test/zip/beta_test`, which the `cmake --build` stub leaves in place. Test names deliberately share no prefix with their executable, and the paths are nested, so only the mapping below can pass.

- `tools/dink/tests/test_check.py::test_all_steps_pass` (integration): asserts exit 0, exactly the six lines `check: <step> ok` in C7's order, a log file per step, the sentinel's marker file present, and `git status --porcelain` identical before and after; fails today because `tools/dink/check` does not exist.
- `::test_failing_setup_reports_both_lines` (integration): a `setup` stub that exits 1; asserts exit 1, the lines `check: tools FAILED — see build/dink/logs/tools.log` and `run tools/dink/setup`, and no recorded `clang-format` call; fails today because the script does not exist.
- `::test_misformatted_untracked_file_fails_format` (integration): an untracked `src/dink/bad.cpp` and a `clang-format` stub that exits 1 when its arguments include that path; asserts exit 1, `check: format FAILED — see build/dink/logs/format.log`, and no recorded `pio check` call; fails today because the script does not exist.
- `::test_failing_host_test_fails_host_tests` (integration): a `ctest` run that exits 8; asserts exit 1 and `check: host-tests FAILED — see build/dink/logs/host-tests.log`; fails today because the script does not exist.
- `::test_platform_entries_apply_to_their_platform_only` (integration): the entry `windows test Parser.One` with its note. With `platform="linux"` asserts the recorded `ctest` run has no exclusion naming `Parser.One`; with `platform="windows"` asserts it has one; fails today because the script does not exist.
- `::test_unbuilt_executable_must_be_listed` (integration): the `cmake --build` stub exits 1 and removes `build/test/zip/beta_test`. Asserts exit 1 at `host-tests` with `beta_test` named in the log. With the entry `<platform> build-target beta_test` and its note, asserts the step passes and the `ctest` run's exclusion names `Zip.One` and not `Parser.One`; with that entry present but `alpha_test` also removed, asserts exit 1 with `alpha_test` named; fails today because the script does not exist.
- `::test_audit_step_fails_when_sdk_commit_not_on_origin` (integration): a submodule whose `HEAD` is contained in no ref under `refs/remotes/origin/`; asserts exit 1 and `check: audit FAILED — see build/dink/logs/audit.log`; fails today because the script does not exist.
- `::test_audit_step_fails_on_another_owners_sdk` (integration): the superproject's `origin` is `https://github.com/alice/crossdink.git` and `.gitmodules` names `https://github.com/mallory/crossdink-freeink-sdk.git`; asserts exit 1 at `audit`; and with `.gitmodules` correct but the submodule's own `remote.origin.url` pointing elsewhere, asserts exit 1 at `audit`; and asserts the default fixture, whose `insteadOf` rewrite makes `git remote get-url origin` print a local path, still passes `audit`; fails today because the script does not exist.
- `::test_static_flags_in_replace_mode` (integration): `DINK_CHECK_FLAGS_MODE=replace` and one `cppcheck-file` entry `src/x.cpp` for the platform; asserts the recorded `pio check` call's `--flags` value is exactly `--a --b --suppress=*:src/x.cpp`; fails today because the script does not exist.
- `::test_static_flags_in_append_mode` (integration): `DINK_CHECK_FLAGS_MODE=append` and the same entry; asserts the `--flags` value is exactly `--suppress=*:src/x.cpp`, and that with no entry the call has no `--flags` at all; fails today because the script does not exist.
- `::test_script_tests_step_propagates_failure` (integration): the sentinel test changed to fail; asserts exit 1 and `check: script-tests FAILED — see build/dink/logs/script-tests.log`, and that the log holds the sentinel's failure text; fails today because the script does not exist.
- `::test_measure_runs_every_step_and_writes_the_report` (integration): `--measure --tree <a second temporary tree> --report <file>`, with `clang-format` exiting 1, `pio check` printing two defect lines and exiting 1, and `beta_test` removed by the build stub; asserts exit 0, that `pio check`, `cmake`, `ctest` and `pio run` were all still called with the second tree as their project directory, and that the report holds a result and a duration for `format`, `static`, `host-tests` and `build`, the defect count 2 with both files, and `beta_test` under failed executables; fails today because the script does not exist.

- [ ] **Step 2: Run test to verify it fails**

Run: `python -m unittest tools.dink.tests.test_baseline tools.dink.tests.test_check -v`
Expected: FAIL, the files are missing.

- [ ] **Step 3: Implement**

1. `tools/dink/baseline.py`: the two subcommands of C5. `validate` reads the additive roots and the Baseline notes from the record it is given, and matches roots by C3's component rule.
2. `tools/dink/check` (bash): source `env.sh`; set the default `DINK_CHECK_FLAGS_MODE` to the mode C8 records; run the steps of C7 in order, each with output to its log, stopping at the first failure.
   - `tools`: `setup --check`.
   - `format`: `clang-format --dry-run -Werror` over `git ls-files --cached --others --exclude-standard` filtered to `.c`, `.cpp`, `.h`, `.hpp`, minus the four exclusions in `bin/clang-format-fix`.
   - `static`: `pio check -e metalio_eink4_plus` failing on any defect, with flags per the mode: in `replace` mode `--flags` holds the configured `check_flags` (read with `pio project config`) followed by one `--suppress=*:<file>` per `cppcheck-file` entry for this platform; in `append` mode `--flags` holds only those suppressions and is omitted when there are none.
   - `host-tests`: configure `test/` into `build/test` with Ninja; list the executables from `ninja -C build/test -t targets all`: every line `<output path>: <rule>` whose rule contains `EXECUTABLE_LINKER` is one, its output file is `build/test/<output path>` and its name is that path's basename without `.exe`; build with `-k 0`; an executable whose output file is absent afterwards has failed, and the step fails unless every failed executable is a `build-target` entry for this platform. Read the tests from `ctest --show-only=json-v1`: a test belongs to the executable whose output file equals its `command[0]` (compared as normalised absolute paths), and a test named `<name>_NOT_BUILT` belongs to the executable `<name>`. Write the inventories to `build/dink/logs/targets.txt` (executable names) and `tests.txt` (test names); run CTest excluding, by exact name, the tests that belong to failed executables and the `test` entries for this platform.
   - `audit`: `baseline.py validate --record docs/upstream-hooks.md --platform <platform> --targets build/dink/logs/targets.txt --tests build/dink/logs/tests.txt`; `hooks-audit`; the `freeink-sdk` URL in `.gitmodules` equals `https://github.com/<owner>/crossdink-freeink-sdk.git` with `<owner>` taken from the superproject's `origin` URL, and the submodule's own `remote.origin.url` is the same, both read with `git config --get` and never with `git remote get-url`, which applies `insteadOf` rewrites (CI and the test fixture both use one); after `git fetch origin` in the submodule, the gitlink commit in the index is contained in a ref under `refs/remotes/origin/`.
   - `script-tests`: as C7.
   - `--measure`: as C7, each step run independently against `--tree`, with timings, into `--report`.
3. Measure the base with the script: `git worktree add <temporary directory> <the upstream: hash of the record>`, initialise its submodule, run `bash tools/dink/check --measure --tree <that directory> --report docs/dink/baseline/2026-12-windows-measured.md` bounded at 120 minutes, then remove the worktree. Replace the results section of `docs/dink/baseline/2026-12-windows.md` with that report and delete the temporary report file. If it disagrees with Task 1's hand measurement, the script's result stands and the difference is noted in the file, with one exception: the report's `static` defect count must equal the count Task 1 recorded for plain `pio check -e metalio_eink4_plus`. An unequal count means `check` passes the configured flags wrongly: fix `check` and its test, and measure again, before writing any entry.
4. `tools/dink/baseline.txt` and the record's Baseline notes: one `windows` entry and one note for each failure that measured report lists, and nothing else. A failure under an additive root is a defect to fix, never an entry.
5. Stage `check` with `git update-index --chmod=+x`.

- [ ] **Step 4: Run test to verify it passes**

Run: `python -m unittest discover -s tools/dink/tests -t . -v`
Expected: PASS, all suites (seventeen new tests in this task).
Then stage everything and, bounded at 120 minutes, run `bash tools/dink/check`. Expected: six `ok` lines, exit 0, and `git status --short` unchanged by the run.

- [ ] **Step 5: Commit**

```bash
git add tools/dink/check tools/dink/baseline.py tools/dink/baseline.txt docs/upstream-hooks.md docs/dink/baseline tools/dink/tests
git update-index --chmod=+x tools/dink/check
git commit -m "feat(dink): add the check script and baseline"
```

### Task 7: Agent rules, developer guide and gates

**Files:**
- Modify: `CLAUDE.md` (symbolic link replaced by a regular file)
- Modify: `docs/upstream-hooks.md` (the Hooks table)
- Create: `docs/dink/development.md`, `docs/dforge/gates.md`

**Interfaces:**
- Consumes: C2, C4, C6, C7 and C10.
- Produces: nothing a later task consumes.

**Items:** 1, 2, 4
**Depends on:** Task 4, Task 5, Task 6
**Evaluation:** files 1 - spec 2 - coupling 1 - risk 1 = 5

- [ ] **Step 1: No new test, because the documents' wording is read by no script, and the one fault a script can see, `CLAUDE.md` committed again as a symbolic link, is caught by the index-mode command in Step 2 and by the staged `hooks-audit` run in Step 4 (`tools/dink/tests/test_hooks_audit.py::test_kind_mismatch` pins that audit behaviour)**

- [ ] **Step 2: Replace `CLAUDE.md`**

1. Run `git rm --cached CLAUDE.md`, delete the working file, and write a regular `CLAUDE.md` with: what Crossdink is (one paragraph); where the product spec, the roadmap and `docs/dforge/gates.md` live; the additive rule and a pointer to `docs/upstream-hooks.md`; the three commands; that upstream's `AGENTS.md` and `.agents/rules/` are technical reference for hardware, memory and coding conventions, and that their process rules (human ownership, firmware-handoff, git-workflow, the `develop` target) do not apply here; and that the device is never flashed outside the procedure E3 defines.
2. Add it, and add the row `CLAUDE.md | type | Crossdink's own agent rules` to the record's Hooks table.

Verify: `git ls-files -s CLAUDE.md` starts with `100644`; `git diff --cached --stat <base> -- AGENTS.md .agents` prints nothing.

- [ ] **Step 3: Write the guide and the gates**

1. `docs/dink/development.md`: the clone command `git clone -c core.autocrlf=false -c core.longpaths=true <url>` (no `--recursive`: `setup` initialises the submodules after any URL rewrite), with the note that until the programme branch reaches `main` the branch to clone is `feat/crossdink` (`--branch feat/crossdink`); setup, build and check, each with what green looks like; the branches (`main`, `upstream`, `feat/*`, `merge/upstream-<date>`); where the flash set and logs are written; a link to `docs/dink/toolchain-archive.md`; a pointer to the merge checklist.
2. `docs/dforge/gates.md`, in the running-gates format:

```markdown
# Gates

## 1. Checks
Command: `bash tools/dink/check`
Green: six lines `check: <step> ok` and exit 0
Evidence: output
Applies: always
Why: formatting, static analysis, host tests and the upstream hook audit are the only proof that a change kept the fork mergeable and the code sound

## 2. Firmware build
Command: `bash tools/dink/build`
Green: exit 0 and `build/dink/firmware/manifest.json` exists
Evidence: output
Applies: always, except changes confined to `docs/` and `.dforge/`
Why: host tests cannot see a firmware that no longer links, and the bootloader and application must come from one build
```

- [ ] **Step 4: Verify**

Stage everything. Run `python tools/dink/hooks-audit`. Expected: `hooks-audit: ok (3 hooks, base <7 hex>)`.
Run, bounded at 120 minutes, `bash tools/dink/check`. Expected: six `ok` lines.

- [ ] **Step 5: Commit**

```bash
git add CLAUDE.md docs/upstream-hooks.md docs/dink/development.md docs/dforge/gates.md
git commit -m "docs(dink): add agent rules, guide and gates"
```

### Task 8: The CI workflow and the epic's proof

**Files:**
- Create: `.github/workflows/dink-ci.yml`
- Create: `docs/dink/baseline/2026-12-linux.md`
- Modify: `tools/dink/requirements.txt` (platform markers)
- Modify: `tools/dink/baseline.txt` (Linux entries, if any)
- Modify: `docs/upstream-hooks.md` (Linux baseline notes, if any)

**Interfaces:**
- Consumes: C2, C5, C6, C7, C8, the repositories from Task 2 and `docs/dforge/gates.md` from Task 7.
- Produces: the Linux half of C8.

**Items:** 1, 2, 3, 4
**Depends on:** Task 2, Task 6, Task 7
**Evaluation:** files 1 - spec 2 - coupling 2 - risk 3 = 8
**Lenses:** security

- [ ] **Step 1: No new test, because a workflow file is exercised only by GitHub running it; the proof is the runs in Steps 4 and 5, and `tools/dink/tests/test_build.py::test_device_write_guard` already guards every script the workflow calls**

- [ ] **Step 2: Install the deploy key**

1. First reconcile an earlier attempt: if `gh repo deploy-key list -R <owner>/crossdink-freeink-sdk` shows a key titled `dink-ci`, delete it, and delete the secret `SDK_DEPLOY_KEY` if `gh secret list -R <owner>/crossdink` shows it.
2. Create a temporary directory outside the repository with `mktemp -d` and, before generating anything, set a shell `trap` that removes it on every exit. In one shell invocation, so the trap covers every step: generate one ed25519 key pair with no passphrase into it; add the public half read-only with `gh repo deploy-key add <pub> -R <owner>/crossdink-freeink-sdk --title dink-ci` (no `--allow-write`); store the private half with `gh secret set SDK_DEPLOY_KEY -R <owner>/crossdink < <private key file>`.
3. Confirm the temporary directory no longer exists. The private key is never printed, committed or left on disk.

Verify: the deploy-key list shows `dink-ci` as read-only; the secret list shows `SDK_DEPLOY_KEY`.

- [ ] **Step 3: Write the workflow**

`.github/workflows/dink-ci.yml`:
- `on`: `push` to `main`; `pull_request` (types `opened`, `synchronize`, `reopened`, `labeled`); `workflow_dispatch` with a boolean input `baseline`.
- `permissions: contents: read`. `concurrency`: group on the workflow and ref, `cancel-in-progress: true`.
- Every action is pinned to a full commit hash with its version in a comment. The secret is referenced only in the SSH step and never echoed.
- A shared preamble, used by every job that needs the code: `actions/checkout` with `fetch-depth: 0` and no submodules; start an SSH agent holding `SDK_DEPLOY_KEY`; run `git config --global url."git@github.com:<owner>/crossdink-freeink-sdk".insteadOf "https://github.com/<owner>/crossdink-freeink-sdk"`, so that the rewrite stays in force for `setup`'s submodule update and for the audit's `git fetch origin` inside the submodule, and only that one repository goes over SSH; add the same kind of global rewrite for a nested SDK URL if C8 says one is relative; `actions/setup-python` 3.13; cache `~/.platformio` keyed on `platformio.ini`, `tools/dink/requirements.txt` and `tools/dink/platform-packages.txt`, and `build/test/_deps/googletest-src` keyed on `test/CMakeLists.txt`; `bash tools/dink/setup`.
- Job `changes`: outputs `code` as `true` or `false`. For a pull request it compares `git diff --name-only <base sha>...<head sha>`; for a push, `<before>..<after>`; `code` is `false` only when every changed path is under `docs/` or `.dforge/`. For `workflow_dispatch` it is always `true`.
- Job `check`: preamble, then `bash tools/dink/check`; uploads `build/dink/logs` on failure. Always runs.
- Job `build`: needs `changes`, runs when `code` is `true`: preamble, then `bash tools/dink/build`; uploads `build/dink/firmware` as the artifact `crossdink-firmware`.
- Job `baseline`: runs only when the pull request carries the label `baseline` or the dispatch input is true: preamble; `git worktree add "$RUNNER_TEMP/base" <the record's upstream: hash>`; initialise that tree's submodule; `bash tools/dink/check --measure --tree "$RUNNER_TEMP/base" --report "$RUNNER_TEMP/linux-baseline.md"`; in a step that runs even when an earlier one failed (`if: always()`), write `pip freeze` of `.venv` to `"$RUNNER_TEMP/linux-freeze.txt"`; upload both files as the artifact `linux-baseline`, also with `if: always()`, so a `setup` failure still yields the Linux freeze Step 4 needs.
- Each job has `timeout-minutes: 120`.

- [ ] **Step 4: Measure Linux and settle the lock file**

1. Commit the workflow as `ci(dink): add the Plus check and build workflow` and push `feat/crossdink`. Confirm `gh workflow list --all` shows upstream's six still disabled.
2. Open the draft pull request: `gh pr create --draft --base main --head feat/crossdink` with a factual title and a one-paragraph body, and add the label `baseline` (create the label first).
3. Find the run with `gh run list --workflow dink-ci.yml --branch feat/crossdink --json databaseId,headSha` and watch it with `gh run watch <id> --exit-status`, bounded at 45 minutes per attempt.
4. If `setup` fails on Linux because a Windows-only distribution cannot install, mark that line in `requirements.txt` with `; sys_platform == "win32"`, and add any distribution only the Linux freeze has with `; sys_platform == "linux"`; push and watch again. Only markers change: a version that must differ between platforms is a stop-and-ask.
5. Download the `linux-baseline` artifact (`gh run download <id> -n linux-baseline`) and write `docs/dink/baseline/2026-12-linux.md` from it, with the minutes each job took. Add one `linux` entry to `tools/dink/baseline.txt` and one note for each failure that measured report lists, and nothing else. A `check` failure on Linux that the measured base does not show is a defect in Crossdink's scripts: fix the script and its test.
6. Remove the `baseline` label. Commit as `docs(dink): record the Linux baseline` and push.

- [ ] **Step 5: Prove the epic**

1. Final run: for the pull request's current head (`gh pr view --json headRefOid`), find the `dink-ci` run for that exact hash and watch it to completion. Expected: `check` and `build` green. Confirm the artifact with `gh api repos/<owner>/crossdink/actions/runs/<id>/artifacts --jq '.artifacts[].name'`, which must print `crossdink-firmware`.
2. `gh run list -R <owner>/crossdink --json workflowName --jq '.[].workflowName' | sort -u` prints only `dink-ci`'s name, and `gh workflow list --all` shows upstream's six disabled.
3. Fresh-clone proof on Windows (A5): into a new temporary directory outside the repository, run the documented clone command with `--branch feat/crossdink`; in it run `bash tools/dink/setup` then `bash tools/dink/build`, each bounded as Global Constraints say, with no device connected. Expected: both exit 0, and each `sha256` in the manifest equals `sha256sum` of its file. Delete the clone afterwards.
4. Epic-close state (A3), after `git fetch origin`: the record's `upstream:` hash equals `git rev-parse refs/remotes/origin/upstream`; its `sdk:` hash equals the gitlink `git ls-tree <upstream hash> freeink-sdk` prints; `git merge-base --is-ancestor <pre-merge-main hash> HEAD` exits 0.
5. Gates (A13): invoke dforge:running-gates on the finished branch and keep its output for both gates. Expected: both green.
6. Leave the draft pull request open and unmerged.

- [ ] **Step 6: Commit**

Any file changed in Step 5 is committed as `docs(dink): record the E2 proof` and pushed, and the run for that final hash is confirmed green as in Step 5 item 1. Only then report to the owner the pull request URL, that final run's URL, the minutes per run, and the two baseline lists.
