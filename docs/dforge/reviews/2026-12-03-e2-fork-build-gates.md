# Review record: 2026-12-03-e2-fork-build-gates

Plan: docs/dforge/plans/2026-12-03-e2-fork-build-gates.md
Retained: 2026-12-04

Review depth: full (spec,task-risk:8)
Acceptance QA: complete — 10 pass, 0 fail, 0 flaky, 1 cannot-test, 5 demo
final review lens security — 0 Critical, 0 Important, 0 Minor; fixed 0, rejected 0
final review lens silent-failures — 0 Critical, 2 Important, 0 Minor; fixed 2, rejected 0
final review lens test-quality — 0 Critical, 6 Important, 0 Minor; fixed 6, rejected 0
final review lens code-quality — 0 Critical, 2 Important, 0 Minor; fixed 2, rejected 0; parts lang-bash=1,docs-comments=1
Test ratio: 76795 test / 372310 code lines (ce2dd02..f5a3031)
Final review: clean (commits ce2dd02..f5a3031, 4 parked)

## Amendments

## A1 — Task 6
Reason: The audit takes `<owner>` from `origin`, but only one URL form is tested; CI writes another form.
Cost if wrong: One redundant assertion.
### Old
````text
- `::test_audit_step_fails_on_another_owners_sdk` (integration): the superproject's `origin` is `https://github.com/alice/crossdink.git` and `.gitmodules` names `https://github.com/mallory/crossdink-freeink-sdk.git`; asserts exit 1 at `audit`; and with `.gitmodules` correct but the submodule's own `remote.origin.url` pointing elsewhere, asserts exit 1 at `audit`; and asserts the default fixture, whose `insteadOf` rewrite makes `git remote get-url origin` print a local path, still passes `audit`; fails today because the script does not exist.
````
### New
````text
- `::test_audit_step_fails_on_another_owners_sdk` (integration): the superproject's `origin` is `https://github.com/alice/crossdink.git` and `.gitmodules` names `https://github.com/mallory/crossdink-freeink-sdk.git`; asserts exit 1 at `audit`; and with `.gitmodules` correct but the submodule's own `remote.origin.url` pointing elsewhere, asserts exit 1 at `audit`; and asserts the default fixture, whose `insteadOf` rewrite makes `git remote get-url origin` print a local path, still passes `audit`; and asserts the default fixture still passes `audit` with the superproject's `remote.origin.url` set to `https://github.com/alice/crossdink` (the form `actions/checkout` writes, no `.git`) and to `git@github.com:alice/crossdink.git`, because `<owner>` is the path component after `github.com/` or `github.com:`; fails today because the script does not exist.
````

## A2 — Task 5
Reason: On Windows a Python subprocess cannot start C9's bash stubs, so `flashset.py` must not call `pio`.
Cost if wrong: Two helper options and one log file.
### Old
````text
1. `tools/dink/build` (bash), in this order: source `env.sh`; delete `build/dink/firmware/manifest.json`; refuse `platformio.local.ini` as C6; run `setup --check` and on failure print `run tools/dink/setup` and exit 1; empty `build/dink/firmware/`; delete the build directory's `bootloader.bin`, `partitions.bin` and `firmware.bin`; run `pio run -e metalio_eink4_plus` with output to `build/dink/logs/build.log`; on exit 0 run `flashset.py`. It has no upload step.
2. `tools/dink/flashset.py`: read `pio project metadata -e metalio_eink4_plus --json-output` using the field names C8 records; resolve the four image paths and offsets; fail when any is missing or a generated image does not exist; copy the four into the output folder; compute SHA-256; take the prebuilt image's `package_version` from the `version` field of the `package.json` in its package folder (the nearest ancestor directory of the image that holds one; C8 records the real path), failing when there is none; write C6's manifest to a temporary file in the output folder and rename it to `manifest.json` as the last action. `commits` come from `git rev-parse HEAD`, the staged record's `upstream:` line, and `git -C freeink-sdk rev-parse HEAD`; `tools` from the lines `setup --check` printed.
````
### New
````text
1. `tools/dink/build` (bash), in this order: source `env.sh`; delete `build/dink/firmware/manifest.json`; refuse `platformio.local.ini` as C6; run `setup --check` with its output saved to `build/dink/logs/setup.log` and on failure print `run tools/dink/setup` and exit 1; empty `build/dink/firmware/`; delete the build directory's `bootloader.bin`, `partitions.bin` and `firmware.bin`; run `pio run -e metalio_eink4_plus` with output to `build/dink/logs/build.log`; on exit 0 run `pio project metadata -e metalio_eink4_plus --json-output` with its output saved to `build/dink/logs/metadata.json` (exit 1 when it fails), then `python "$DINK_ROOT/tools/dink/flashset.py" --metadata build/dink/logs/metadata.json --setup-log build/dink/logs/setup.log`. It has no upload step.
2. `tools/dink/flashset.py`: start no program other than `git` (on Windows a Python subprocess cannot run the extensionless bash stubs the tests put on `PATH`); read the metadata JSON file given by `--metadata`, using the field names C8 records; resolve the four image paths and offsets; fail when any is missing or a generated image does not exist; copy the four into the output folder; compute SHA-256; take the prebuilt image's `package_version` from the `version` field of the `package.json` in its package folder (the nearest ancestor directory of the image that holds one; C8 records the real path), failing when there is none; write C6's manifest to a temporary file in the output folder and rename it to `manifest.json` as the last action. `commits` come from `git rev-parse HEAD`, the staged record's `upstream:` line, and `git -C freeink-sdk rev-parse HEAD`; `tools` from the `setup: <item> <version> ok` lines of the file given by `--setup-log`.
````

## A3 — Task 3
Reason: Task 8 adds `sys_platform` markers to `requirements.txt`, but no Task 3 test exercises them.
Cost if wrong: One extra fixture line.
### Old
````text
Every test uses `stubs.make_env` (C9) and a temporary git repository with `core.autocrlf=false`, a fake `.venv` and a fake `freeink-sdk` gitlink. The **complete passing fixture** has stubs for `python` (3.13.1), `pio` (`--version` 6.2.0; `pkg list` printing the lines of the fixture's `platform-packages.txt`), a penv `pip` reporting `pioarduino==6.2.0`, a venv `pip` whose `freeze` prints the fixture's `requirements.txt` lines, `clang-format` (21.1.0), `cmake` (3.31.2; its find-package probe for zlib and expat succeeds), `ninja` (1.12.1) and `g++` (accepts `-std=c++20`), and the submodule checked out at the pinned commit. Each negative test changes exactly one of these.
````
### New
````text
Every test uses `stubs.make_env` (C9) and a temporary git repository with `core.autocrlf=false`, a fake `.venv` and a fake `freeink-sdk` gitlink. The **complete passing fixture** has stubs for `python` (3.13.1), `pio` (`--version` 6.2.0; `pkg list` printing the lines of the fixture's `platform-packages.txt`), a penv `pip` reporting `pioarduino==6.2.0`, a venv `pip` whose `freeze` prints the fixture's `requirements.txt` lines, `clang-format` (21.1.0), `cmake` (3.31.2; its find-package probe for zlib and expat succeeds), `ninja` (1.12.1) and `g++` (accepts `-std=c++20`), and the submodule checked out at the pinned commit. Each negative test changes exactly one of these.
The fixture's `requirements.txt` also holds the line `colorama==0.4.6 ; sys_platform == "win32"`, which the venv `pip freeze` stub does not print, and the fixture runs with `platform="linux"`: `setup` evaluates a `; sys_platform == "<value>"` marker against `DINK_PLATFORM` (`windows` is `win32`, `linux` is `linux`), never against the running interpreter, and ignores a line whose marker does not match, so the complete fixture passes only when that line is skipped.
````

## A4 — Task 7
Reason: Spec 3.4 and A16 require `development.md` itself to record the archive's path and size.
Cost if wrong: Two facts duplicated from the receipt.
### Old
````text
1. `docs/dink/development.md`: the clone command `git clone -c core.autocrlf=false -c core.longpaths=true <url>` (no `--recursive`: `setup` initialises the submodules after any URL rewrite), with the note that until the programme branch reaches `main` the branch to clone is `feat/crossdink` (`--branch feat/crossdink`); setup, build and check, each with what green looks like; the branches (`main`, `upstream`, `feat/*`, `merge/upstream-<date>`); where the flash set and logs are written; a link to `docs/dink/toolchain-archive.md`; a pointer to the merge checklist.
````
### New
````text
1. `docs/dink/development.md`: the clone command `git clone -c core.autocrlf=false -c core.longpaths=true <url>` (no `--recursive`: `setup` initialises the submodules after any URL rewrite), with the note that until the programme branch reaches `main` the branch to clone is `feat/crossdink` (`--branch feat/crossdink`); setup, build and check, each with what green looks like; the branches (`main`, `upstream`, `feat/*`, `merge/upstream-<date>`); where the flash set and logs are written; the toolchain archive folder's absolute path and size, copied from `docs/dink/toolchain-archive.md`, with a link to that file; a pointer to the merge checklist.
````

## A5 — Task 6
Reason: A10 names targets, tests and files, but only the `build-target` kind of `unknown-name` is tested.
Cost if wrong: Two more assertions in an existing test.
### Old
````text
- `::test_validate_unknown_name_uses_the_platform_inventory` (unit): entries `windows build-target gone_test` and `linux build-target other_test`, both with notes, `--platform windows --targets` listing only `css_parser_test`; asserts exit 1 and exactly one problem line, `baseline: unknown-name: windows build-target gone_test` (the Linux entry is not judged); with `--targets` listing `gone_test`, asserts exit 0; fails today because the module does not exist.
````
### New
````text
- `::test_validate_unknown_name_uses_the_platform_inventory` (unit): entries `windows build-target gone_test` and `linux build-target other_test`, both with notes, `--platform windows --targets` listing only `css_parser_test`; asserts exit 1 and exactly one problem line, `baseline: unknown-name: windows build-target gone_test` (the Linux entry is not judged); with `--targets` listing `gone_test`, asserts exit 0. Also asserts that `windows test Gone.Case`, with its note and `--tests` listing only `Parser.One`, gives `baseline: unknown-name: windows test Gone.Case`; and that, with the working directory set to a temporary git repository in which only `src/x.cpp` is tracked, `windows cppcheck-file src/missing.cpp` with its note gives `baseline: unknown-name: windows cppcheck-file src/missing.cpp` while `windows cppcheck-file src/x.cpp` gives no problem (a tracked path is judged with `git ls-files` in the working directory); fails today because the module does not exist.
````

## A6 — Task 7
Reason: Spec 3.8 lists "the additive rule and the hook list" as `CLAUDE.md` content, and A15 checks it.
Cost if wrong: Three lines that a later hook must also update in `CLAUDE.md`.
### Old
````text
1. Run `git rm --cached CLAUDE.md`, delete the working file, and write a regular `CLAUDE.md` with: what Crossdink is (one paragraph); where the product spec, the roadmap and `docs/dforge/gates.md` live; the additive rule and a pointer to `docs/upstream-hooks.md`; the three commands; that upstream's `AGENTS.md` and `.agents/rules/` are technical reference for hardware, memory and coding conventions, and that their process rules (human ownership, firmware-handoff, git-workflow, the `develop` target) do not apply here; and that the device is never flashed outside the procedure E3 defines.
````
### New
````text
1. Run `git rm --cached CLAUDE.md`, delete the working file, and write a regular `CLAUDE.md` with: what Crossdink is (one paragraph); where the product spec, the roadmap and `docs/dforge/gates.md` live; the additive rule; the hook list (`.gitattributes` content, `CLAUDE.md` type, `.gitmodules` content), stating that `docs/upstream-hooks.md` is the authoritative record and that a new hook is listed there and here; the three commands; that upstream's `AGENTS.md` and `.agents/rules/` are technical reference for hardware, memory and coding conventions, and that their process rules (human ownership, firmware-handoff, git-workflow, the `develop` target) do not apply here; and that the device is never flashed outside the procedure E3 defines.
````

## A7 — Header
Reason: On `ubuntu-latest`, "the directories holding bash and git" means `/usr/bin`, which exposes real `apt-get`, `g++`, `cmake` and `ninja` to the stubbed tests that CI runs.
Cost if wrong: A small allowlist helper in `stubs.py`.
### Old
````text
**C9. `tools/dink/tests/stubs.py`** — `make_env(stubs: dict[str, str], *, platform: str = "linux", root: str | None = None, tools: dict[str, str] | None = None) -> tuple[dict, pathlib.Path]`. It writes each `name -> bash script body` as an executable stub in a new temporary directory and returns an environment and that directory. Each `tools` entry is written the same way to `<root>/tools/dink/<name>` instead (it needs `root`): this is how a test replaces `setup`, which `build` and `check` reach through `$DINK_ROOT/tools/dink/setup` and never through `PATH`. The environment's `PATH` is the stub directory followed only by the directories holding `bash` and its core utilities and `git`. The running Python's directory is not on it: unless the test stubs `python` itself, the stub directory gets a `python` launcher that execs `sys.executable`. So no real `cmake`, `pio`, `ninja`, `clang-format`, `winget`, `pacman` or `pip` is reachable; it sets `DINK_NO_ENV=1`, `DINK_PLATFORM=<platform>` and, when given, `DINK_ROOT=<root>`. `calls(directory, name) -> list[str]` returns the argument lines a stub was called with (every stub, a `tools` one included, appends its arguments to `<directory>/<name>.calls`; the environment carries the directory as `DINK_STUB_DIR`). Test modules import it as `from tools.dink.tests import stubs`.
````
### New
````text
**C9. `tools/dink/tests/stubs.py`** — `make_env(stubs: dict[str, str], *, platform: str = "linux", root: str | None = None, tools: dict[str, str] | None = None) -> tuple[dict, pathlib.Path]`. It writes each `name -> bash script body` as an executable stub in a new temporary directory and returns an environment and that directory. Each `tools` entry is written the same way to `<root>/tools/dink/<name>` instead (it needs `root`): this is how a test replaces `setup`, which `build` and `check` reach through `$DINK_ROOT/tools/dink/setup` and never through `PATH`. The environment's `PATH` is the stub directory followed only by system commands, chosen by the host the test runs on: on Windows, the directories holding Git for Windows' `bash` and its core utilities and `git` (they hold none of the stubbed tools); on Linux, never a whole system directory, because on `ubuntu-latest` `/usr/bin` also holds `apt-get`, `g++` and, after `setup`, `cmake` and `ninja`, but one directory `make_env` creates beside the stub directory, holding a symbolic link, to the path `shutil.which` finds, for each command on an explicit list in `stubs.py`: `bash`, `sh`, `env`, `git` and every core utility the `tools/dink` scripts and the stub bodies call (a missing one shows as `command not found` and is added to the list). The running Python's directory is not on it: unless the test stubs `python` itself, the stub directory gets a `python` launcher that execs `sys.executable`. So no real `cmake`, `pio`, `ninja`, `clang-format`, `g++`, `apt-get`, `winget`, `pacman` or `pip` is reachable; it sets `DINK_NO_ENV=1`, `DINK_PLATFORM=<platform>` and, when given, `DINK_ROOT=<root>`. `calls(directory, name) -> list[str]` returns the argument lines a stub was called with (every stub, a `tools` one included, appends its arguments to `<directory>/<name>.calls`; the environment carries the directory as `DINK_STUB_DIR`). Test modules import it as `from tools.dink.tests import stubs`.
````

## A8 — Header
Reason: `git update-index --chmod=+x` fails on a path that is not yet in the index, and a first plain `git add` stages mode `100644` under `core.filemode=false`.
Cost if wrong: One extra command per entry point.
### Old
````text
- Scripts are bash with a `#!/usr/bin/env bash` first line (Python helpers: `#!/usr/bin/env python3`) and run unchanged in Git Bash on Windows and on `ubuntu-latest`. This machine has `core.filemode=false`, so every entry point (`setup`, `build`, `check`, `hooks-audit`, `archive-toolchain`) is staged with `git update-index --chmod=+x` and must show index mode `100755`. Scripts call each other as `bash "$DINK_ROOT/tools/dink/<name>"` or `python "$DINK_ROOT/tools/dink/<name>"`.
````
### New
````text
- Scripts are bash with a `#!/usr/bin/env bash` first line (Python helpers: `#!/usr/bin/env python3`) and run unchanged in Git Bash on Windows and on `ubuntu-latest`. This machine has `core.filemode=false`, so every entry point (`setup`, `build`, `check`, `hooks-audit`, `archive-toolchain`) must show index mode `100755`. Wherever a task says to stage an entry point with `git update-index --chmod=+x`, run `git add <path>` and then `git update-index --chmod=+x <path>`, as soon as the file is written and before any test or `check` run that follows: `update-index --chmod` fails on a path not yet in the index, and once the path is at `100755` a later `git add` keeps that mode. Scripts call each other as `bash "$DINK_ROOT/tools/dink/<name>"` or `python "$DINK_ROOT/tools/dink/<name>"`.
````

## A9 — Task 2
Reason: The default branch must keep holding the six files, or GitHub drops their records and their disabled state.
Cost if wrong: Clones made without `--branch` check out the upstream mirror.
### Old
````text
- Produces: `origin` (private `crossdink`, default branch `main`) carrying `main`, `upstream` and `feat/crossdink`; the private `crossdink-freeink-sdk`; upstream's six workflows registered and disabled.
````
### New
````text
- Produces: `origin` (private `crossdink`, default branch `upstream`) carrying `main`, `upstream` and `feat/crossdink`; the private `crossdink-freeink-sdk`; upstream's six workflows registered and disabled.
````

## A10 — Task 2
Reason: The paragraph said `upstream` would be the default branch only until the workflows were disabled; it must stay the default branch.
Cost if wrong: None beyond A1's.
### Old
````text
The six workflow files exist only on the `upstream` and `feat/crossdink` branches, and GitHub registers the workflows of the default branch. Before the first push, read the `on:` block of each of the six files and stop if any would run on a push to a branch named `upstream`. None of the six is triggered by a push to a branch named `upstream` (their triggers are a push to `develop`, pull requests, a published release, manual dispatch and another workflow's completion), so `upstream` is pushed first and made the default branch until they are disabled.
````
### New
````text
The six workflow files exist only on the `upstream` and `feat/crossdink` branches, and GitHub registers the workflows of the default branch. Before the first push, read the `on:` block of each of the six files and stop if any would run on a push to a branch named `upstream`. None of the six is triggered by a push to a branch named `upstream` (their triggers are a push to `develop`, pull requests, a published release, manual dispatch and another workflow's completion), so `upstream` is pushed first and made the default branch, and it stays the default branch: observed on 2026-12-03, when the default branch was `main`, which holds none of the six files, GitHub deleted their records (HTTP 404) and with them their disabled state.
````

## A11 — Task 2
Reason: Step 6 set `main` as the default branch, which deleted the workflow records; the step must restore `upstream` as default and disable the six again.
Cost if wrong: None beyond A1's.
### Old
````text
6. Commit the `.gitmodules` change as `chore(dink): point the SDK submodule at the fork`. Push `main`, then `feat/crossdink`. Set the default branch to `main`: `gh repo edit <owner>/crossdink --default-branch main`.
````
### New
````text
6. Commit the `.gitmodules` change as `chore(dink): point the SDK submodule at the fork`. Push `main`, then `feat/crossdink`. Leave `upstream` as the default branch. If the default branch is anything else, set it back with `gh repo edit <owner>/crossdink --default-branch upstream`, with Actions enabled, then run `gh api repos/<owner>/crossdink/actions/workflows` and disable with `gh workflow disable <file>` each of the six that is not `disabled_manually`. If fewer than six are listed, stop as item 4 says.
````

## A12 — Task 2
Reason: The verification must expect `upstream` as the default branch, which is what keeps the six workflows listed as disabled.
Cost if wrong: None beyond A1's.
### Old
````text
Verify: `gh repo view <owner>/crossdink --json visibility,defaultBranchRef` prints `PRIVATE` and `main`, and the SDK repository prints `PRIVATE`; `git ls-remote --heads origin` lists `main`, `upstream` and `feat/crossdink`; `gh workflow list --all` still shows six disabled workflows; `gh run list` is still empty.
````
### New
````text
Verify: `gh repo view <owner>/crossdink --json visibility,defaultBranchRef` prints `PRIVATE` and `upstream`, and the SDK repository prints `PRIVATE`; `git ls-remote --heads origin` lists `main`, `upstream` and `feat/crossdink`; `gh workflow list --all` shows exactly upstream's six workflows, all disabled; `gh run list` is still empty.
````

## A13 — Task 8
Reason: The pull request must not be opened unless the six workflows are listed as disabled, and any run of an upstream workflow must be caught and cancelled at once.
Cost if wrong: Two extra checks of a few seconds each.
### Old
````text
1. Commit the workflow as `ci(dink): add the Plus check and build workflow` and push `feat/crossdink`. Confirm `gh workflow list --all` shows upstream's six still disabled.
2. Open the draft pull request: `gh pr create --draft --base main --head feat/crossdink` with a factual title and a one-paragraph body, and add the label `baseline` (create the label first).
````
### New
````text
1. Confirm the repository is as Task 2 left it: `gh repo view <owner>/crossdink --json defaultBranchRef` prints `upstream`; `gh workflow list --all -R <owner>/crossdink` shows exactly upstream's six, all `disabled_manually`; `gh run list -R <owner>/crossdink` is empty. If any of these differs, stop and report to the owner, and open no pull request. Commit the workflow as `ci(dink): add the Plus check and build workflow` and push `feat/crossdink`, then confirm the same three things again.
2. Open the draft pull request: `gh pr create --draft --base main --head feat/crossdink` with a factual title and a one-paragraph body, and add the label `baseline` (create the label first). Within two minutes of opening it, and again after adding the label, run `gh run list -R <owner>/crossdink --json databaseId,workflowName,status`. If any run belongs to a workflow other than `dink-ci`, cancel it at once with `gh run cancel <id> -R <owner>/crossdink` and stop: tell the owner which upstream workflow ran, and that A12's "without ever having run" no longer holds.
````

## A14 — Task 7
Reason: Nothing would catch someone later setting the default branch to `main`, and doing so silently deletes the six disabled workflow records.
Cost if wrong: One sentence in the developer guide.
### Old
````text
1. `docs/dink/development.md`: the clone command `git clone -c core.autocrlf=false -c core.longpaths=true <url>` (no `--recursive`: `setup` initialises the submodules after any URL rewrite), with the note that until the programme branch reaches `main` the branch to clone is `feat/crossdink` (`--branch feat/crossdink`); setup, build and check, each with what green looks like; the branches (`main`, `upstream`, `feat/*`, `merge/upstream-<date>`); where the flash set and logs are written; the toolchain archive folder's absolute path and size, copied from `docs/dink/toolchain-archive.md`, with a link to that file; a pointer to the merge checklist.
````
### New
````text
1. `docs/dink/development.md`: the clone command `git clone -c core.autocrlf=false -c core.longpaths=true <url>` (no `--recursive`: `setup` initialises the submodules after any URL rewrite), with the note that until the programme branch reaches `main` the branch to clone is `feat/crossdink` (`--branch feat/crossdink`); setup, build and check, each with what green looks like; the branches (`main`, `upstream`, `feat/*`, `merge/upstream-<date>`), and that `upstream` stays the repository's default branch because GitHub keeps upstream's six workflows registered, and therefore disabled, only while the default branch holds their files (switching the default branch deletes their records and their disabled state); where the flash set and logs are written; the toolchain archive folder's absolute path and size, copied from `docs/dink/toolchain-archive.md`, with a link to that file; a pointer to the merge checklist.
````

## A15 — Task 3
Reason: Task 3 creates the launcher that C1 names.
Cost if wrong: One file-list line.
### Old
````text
- Create: `tools/dink/platform-packages.txt`
````
### New
````text
- Create: `tools/dink/platform-packages.txt`
- Create: `tools/dink/pio_launch.py`
````

## A16 — Task 3
Reason: The fixture needs the launcher and a pass-through `python` for the windows-platform test (launcher item), and a `uv` stub in place of the penv `pip`, which does not exist (penv-pip item).
Cost if wrong: Two fixture details.
### Old
````text
Every test uses `stubs.make_env` (C9) and a temporary git repository with `core.autocrlf=false`, a fake `.venv` and a fake `freeink-sdk` gitlink. The **complete passing fixture** has stubs for `python` (3.13.1), `pio` (`--version` 6.2.0; `pkg list` printing the lines of the fixture's `platform-packages.txt`), a penv `pip` reporting `pioarduino==6.2.0`, a venv `pip` whose `freeze` prints the fixture's `requirements.txt` lines, `clang-format` (21.1.0), `cmake` (3.31.2; its find-package probe for zlib and expat succeeds), `ninja` (1.12.1) and `g++` (accepts `-std=c++20`), and the submodule checked out at the pinned commit. Each negative test changes exactly one of these.
````
### New
````text
Every test uses `stubs.make_env` (C9) and a temporary git repository, passed as `DINK_ROOT`, with `core.autocrlf=false`, a fake `.venv`, a fake `freeink-sdk` gitlink and a copy of the real `tools/dink/pio_launch.py` at `tools/dink/pio_launch.py`. The **complete passing fixture** has stubs for `python` (prints `Python 3.13.1` for `--version`; otherwise execs the running interpreter, `sys.executable`, with its arguments), `pio` (`--version` 6.2.0; `pkg list` printing the lines of the fixture's `platform-packages.txt`), `uv` (`pip freeze --python <penv interpreter>` prints `pioarduino==6.2.0`), a venv `pip` whose `freeze` prints the fixture's `requirements.txt` lines, `clang-format` (21.1.0), `cmake` (3.31.2; its find-package probe for zlib and expat succeeds), `ninja` (1.12.1) and `g++` (accepts `-std=c++20`), and the submodule checked out at the pinned commit. The penv interpreter is `$PLATFORMIO_CORE_DIR/penv/bin/python` on linux and `$PLATFORMIO_CORE_DIR/penv/Scripts/python.exe` on windows, with `PLATFORMIO_CORE_DIR` defaulting to `$HOME/.platformio`; the fixture sets `PLATFORMIO_CORE_DIR` to a temporary directory and creates that file empty. The penv has no `pip`: `setup` reads and pins it only through `uv`. Each negative test changes exactly one of these.
````

## A17 — Task 3
Reason: The launcher's scrub and its use for windows-platform `pio` calls need tests.
Cost if wrong: Two tests.
### Old
````text
- `::test_entry_points_are_executable_in_the_index` (unit): for each of `setup`, `build`, `check`, `hooks-audit`, `archive-toolchain` that `git ls-files -s tools/dink` lists in the real repository, asserts its mode is `100755` and its first line starts with `#!/usr/bin/env `, and asserts `setup` is among them; fails today because `setup` is not tracked.
````
### New
````text
- `::test_entry_points_are_executable_in_the_index` (unit): for each of `setup`, `build`, `check`, `hooks-audit`, `archive-toolchain` that `git ls-files -s tools/dink` lists in the real repository, asserts its mode is `100755` and its first line starts with `#!/usr/bin/env `, and asserts `setup` is among them; fails today because `setup` is not tracked.
- `::test_pio_launch_builds_the_child_environment` (unit): loads `tools/dink/pio_launch.py` with `importlib.util.spec_from_file_location` (its `__main__` guard keeps it from running) and calls `child_env` with `MSYSTEM=MINGW64`, `MSYS2_PATH_TYPE=inherit`, `MINGW_PREFIX=/mingw64`, `Msys_Probe=1`, `PATH=/p` and `HOME=/h`; asserts the result holds none of those four `MSYS`/`MINGW` names, `PATH` and `HOME` unchanged, `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8`; fails today because `pio_launch.py` does not exist.
- `::test_windows_pio_calls_go_through_the_launcher` (integration): the complete fixture with `platform="windows"`, its `pio` stub also appending `$PYTHONUTF8 $PYTHONIOENCODING` as one line to `$DINK_STUB_DIR/pio.env`; asserts `setup --check` exits 0, that the recorded `python` calls whose line contains `tools/dink/pio_launch.py` are as many as the recorded `pio` calls, and that every line of `pio.env` is `1 utf-8`; fails today because `tools/dink/setup` does not exist.
````

## A18 — Task 3
Reason: The implementation steps must name the launcher and the `dink_pio` rule.
Cost if wrong: None beyond A1's.
### Old
````text
2. `tools/dink/env.sh`: as C1.
````
### New
````text
2. `tools/dink/env.sh`: as C1, with `dink_pio`; every `pio` call in `setup` is written `dink_pio ...`. `tools/dink/pio_launch.py`: as C1, a Python helper with a `#!/usr/bin/env python3` first line, a function `child_env(environ) -> dict[str, str]` that builds the child's environment, and a `__main__` guard; it is not an entry point and is not staged with `--chmod=+x`.
````

## A19 — Task 3
Reason: A4 adds two tests.
Cost if wrong: A wrong expected count.
### Old
````text
Expected: PASS, twelve tests.
````
### New
````text
Expected: PASS, fourteen tests.
````

## A20 — Task 3
Reason: The new helper must be committed.
Cost if wrong: An untracked helper that breaks `build` and `check` in a fresh clone.
### Old
````text
git add tools/dink/env.sh tools/dink/setup tools/dink/requirements.txt tools/dink/platform-packages.txt tools/dink/tests
````
### New
````text
git add tools/dink/env.sh tools/dink/setup tools/dink/pio_launch.py tools/dink/requirements.txt tools/dink/platform-packages.txt tools/dink/tests
````

## A21 — Task 6
Reason: `test_platform_entries_apply_to_their_platform_only` runs `check` with `platform="windows"`, so `dink_pio` needs the launcher inside the fixture root.
Cost if wrong: One extra copied file.
### Old
````text
`test_check.py` builds a temporary git repository as `DINK_ROOT`, everything committed, in two commits. The base commit holds `test/CMakeLists.txt`, a `.gitignore` containing `/build/`, a `.gitmodules` naming `freeink-sdk` with the URL `https://github.com/alice/crossdink-freeink-sdk.git`, and the `freeink-sdk` gitlink. The second commit adds, all under the root `tools/dink/`, copies of `check`, `baseline.py`, `env.sh` and `hooks-audit`, a `baseline.txt`, and a sentinel package `tools/dink/sentinel/` (`__init__.py` and one passing `unittest` file that writes a marker file when it runs), plus `docs/upstream-hooks.md`: a record whose `upstream:` is the base commit, whose roots are `tools/dink/`, `src/dink/` and `docs/upstream-hooks.md`, and whose Hooks table is empty. `freeink-sdk/` is its own git repository with one commit, the gitlink's; its `remote.origin.url` is the `.gitmodules` URL, and its local config rewrites that URL with `url.<path>.insteadOf` to a bare repository in the temporary directory that holds the commit, so the audit's `git fetch origin` works offline. The superproject's `remote.origin.url` is `https://github.com/alice/crossdink.git` and is never fetched. Every test sets `DINK_TESTS_DIR` to the sentinel package. `setup` (exit 0) is a `tools` stub at `tools/dink/setup` (C9), left untracked and matched by the roots. Default `PATH` stubs: `clang-format` (exit 0), `pio` (`project config` prints two `check_flags`, `--a` and `--b`; `check` exits 0), `cmake` (configure and build exit 0), `ninja` (`-t targets all` prints `parser/alpha_test: CXX_EXECUTABLE_LINKER__alpha_test_` and `zip/beta_test: CXX_EXECUTABLE_LINKER__beta_test_` among lines for other rules), and `ctest` (`--show-only=json-v1` prints two tests, `Parser.One` whose `command[0]` is the absolute path of `build/test/parser/alpha_test` and `Zip.One` whose `command[0]` is that of `build/test/zip/beta_test`; a run exits 0). The fixture creates the executables `build/test/parser/alpha_test` and `build/test/zip/beta_test`, which the `cmake --build` stub leaves in place. Test names deliberately share no prefix with their executable, and the paths are nested, so only the mapping below can pass.
````
### New
````text
`test_check.py` builds a temporary git repository as `DINK_ROOT`, everything committed, in two commits. The base commit holds `test/CMakeLists.txt`, a `.gitignore` containing `/build/`, a `.gitmodules` naming `freeink-sdk` with the URL `https://github.com/alice/crossdink-freeink-sdk.git`, and the `freeink-sdk` gitlink. The second commit adds, all under the root `tools/dink/`, copies of `check`, `baseline.py`, `env.sh`, `pio_launch.py` and `hooks-audit`, a `baseline.txt`, and a sentinel package `tools/dink/sentinel/` (`__init__.py` and one passing `unittest` file that writes a marker file when it runs), plus `docs/upstream-hooks.md`: a record whose `upstream:` is the base commit, whose roots are `tools/dink/`, `src/dink/` and `docs/upstream-hooks.md`, and whose Hooks table is empty. `freeink-sdk/` is its own git repository with one commit, the gitlink's; its `remote.origin.url` is the `.gitmodules` URL, and its local config rewrites that URL with `url.<path>.insteadOf` to a bare repository in the temporary directory that holds the commit, so the audit's `git fetch origin` works offline. The superproject's `remote.origin.url` is `https://github.com/alice/crossdink.git` and is never fetched. Every test sets `DINK_TESTS_DIR` to the sentinel package. `setup` (exit 0) is a `tools` stub at `tools/dink/setup` (C9), left untracked and matched by the roots. Default `PATH` stubs: `clang-format` (exit 0), `pio` (`project config` prints two `check_flags`, `--a` and `--b`; `check` exits 0), `cmake` (configure and build exit 0), `ninja` (`-t targets all` prints `parser/alpha_test: CXX_EXECUTABLE_LINKER__alpha_test_` and `zip/beta_test: CXX_EXECUTABLE_LINKER__beta_test_` among lines for other rules), and `ctest` (`--show-only=json-v1` prints two tests, `Parser.One` whose `command[0]` is the absolute path of `build/test/parser/alpha_test` and `Zip.One` whose `command[0]` is that of `build/test/zip/beta_test`; a run exits 0). The fixture creates the executables `build/test/parser/alpha_test` and `build/test/zip/beta_test`, which the `cmake --build` stub leaves in place. Test names deliberately share no prefix with their executable, and the paths are nested, so only the mapping below can pass.
````

## A22 — Task 3
Reason: Penv installs now go through `uv`, so the read-only test must forbid them as well.
Cost if wrong: One extra assertion.
### Old
````text
- `::test_check_mutates_nothing` (integration): on the complete fixture, asserts that after `setup --check` the recorded calls (C9) of `winget`, `pacman` and `apt-get` are empty and that no `pip` call has `install`, `download` or `wheel` as its first argument; fails today because the script does not exist.
````
### New
````text
- `::test_check_mutates_nothing` (integration): on the complete fixture, asserts that after `setup --check` the recorded calls (C9) of `winget`, `pacman` and `apt-get` are empty, that no `pip` call has `install`, `download` or `wheel` as its first argument, and that no `uv` call has `pip install` as its first two arguments; fails today because the script does not exist.
````

## A23 — Task 3
Reason: The second run must also make no `uv pip install` call.
Cost if wrong: One extra assertion.
### Old
````text
- `::test_second_setup_run_installs_nothing` (integration): with stateful stubs (an install call creates a marker file that makes the matching verification pass afterwards) starting from nothing installed, runs `setup` twice; asserts the first run made install calls and exited 0, and the second run made no `winget`, `pacman`, `apt-get` call and no `pip install` call and exited 0; fails today because the script does not exist.
````
### New
````text
- `::test_second_setup_run_installs_nothing` (integration): with stateful stubs (an install call, `uv pip install` included, creates a marker file that makes the matching verification pass afterwards) starting from nothing installed, runs `setup` twice; asserts the first run made install calls and exited 0, and the second run made no `winget`, `pacman`, `apt-get` call, no `pip install` call and no `uv pip install` call and exited 0; fails today because the script does not exist.
````

## A24 — Task 3
Reason: The penv has no `pip`. It is pinned with `uv`, as measured and as upstream documents.
Cost if wrong: One command form.
### Old
````text
5. `tools/dink/setup`: without `--check`, perform the installs Task 1 recorded, each skipped when its item already verifies: on Windows, winget for Python 3.13 and MSYS2, then pacman; on Linux, `apt-get` for the compiler, zlib, expat, CMake, Ninja and `libpcre3`, with the checksum-verified fallback download from upstream's `ci.yml` when apt has no `libpcre3`. Then on both: create `.venv`, `pip install -r tools/dink/requirements.txt`, `pio pkg install -e metalio_eink4_plus`, pin `pioarduino==6.2.0` in `~/.platformio/penv`, set `core.autocrlf=false` and `core.longpaths=true`, apply the `url.<base>.insteadOf` rewrite first if C8 says a nested SDK URL is relative, and run `git submodule update --init --recursive`.
````
### New
````text
5. `tools/dink/setup`: without `--check`, perform the installs Task 1 recorded, each skipped when its item already verifies: on Windows, winget for Python 3.13 and MSYS2, then pacman; on Linux, `apt-get` for the compiler, zlib, expat, CMake, Ninja and `libpcre3`, with the checksum-verified fallback download from upstream's `ci.yml` when apt has no `libpcre3`. Then on both: create `.venv`, `pip install -r tools/dink/requirements.txt` (which also installs `uv`, a line of the `.venv` freeze), `dink_pio pkg install -e metalio_eink4_plus`, pin the penv with `uv pip install --python <penv interpreter> "pioarduino==6.2.0"` (the penv has no `pip`; the interpreter path is the one Step 1's fixture text defines), set `core.autocrlf=false` and `core.longpaths=true`, apply the `url.<base>.insteadOf` rewrite first if C8 says a nested SDK URL is relative, and run `git submodule update --init --recursive`.
````

## A25 — Task 3
Reason: The penv check must read the penv through `uv`, and it reports a missing interpreter by name.
Cost if wrong: One verification command.
### Old
````text
6. Verification, shared by both modes, prints C2's lines for the fourteen items the first test names. Pinned class, where any other version fails: python 3.13.x; pioarduino-core 6.2.0 in `.venv` and in the penv; clang-format 21; `requirements` (every distribution `pip freeze` reports equals its line in `requirements.txt` for this platform, none missing, none extra); `platform-packages` (every line of `platform-packages.txt` appears in `pio pkg list`). Host class, presence and a floor with the version printed: cmake 3.16 or newer, ninja, a compiler accepting `-std=c++20`, zlib and expat found by a CMake `find_package` probe. Repository state: `autocrlf` is `false`; `line-endings` (no tracked file with LF in the index and CRLF in the working tree, from `git ls-files --eol`); `submodule` (`freeink-sdk` is checked out at the commit the index pins).
````
### New
````text
6. Verification, shared by both modes, prints C2's lines for the fourteen items the first test names. Pinned class, where any other version fails: python 3.13.x; pioarduino-core 6.2.0 in `.venv` (from `dink_pio --version`); pioarduino-core-penv 6.2.0 (the `pioarduino==6.2.0` line of `uv pip freeze --python <penv interpreter>`, reported as `missing` when that interpreter does not exist); clang-format 21; `requirements` (every distribution `pip freeze` reports equals its line in `requirements.txt` for this platform, none missing, none extra); `platform-packages` (every line of `platform-packages.txt` appears in `dink_pio pkg list`). Host class, presence and a floor with the version printed: cmake 3.16 or newer, ninja, a compiler accepting `-std=c++20`, zlib and expat found by a CMake `find_package` probe. Repository state: `autocrlf` is `false`; `line-endings` (no tracked file with LF in the index and CRLF in the working tree, from `git ls-files --eol`); `submodule` (`freeink-sdk` is checked out at the commit the index pins).
````

## A26 — Task 5
Reason: The archive reads "the penv's freeze", and the penv has no `pip` to produce one.
Cost if wrong: One command form.
### Old
````text
3. `tools/dink/archive-toolchain <destination>` (bash): refuse a destination inside the repository. Into `<destination>/crossdink-toolchain-<YYYY-MM-DD>/` copy the platform folder and every package folder `platform-packages.txt` names from `~/.platformio`; a wheel for every line of `requirements.txt` on this platform and of the penv's freeze, using `pip download` and, for a distribution that arrives as a source archive, `pip wheel`; and a copy of the current manifest's `platform` and `tools` values. Then verify the inventory: one wheel per frozen distribution in each environment and one folder per platform package, failing with the missing names otherwise. Print the folder, its size and the two counts.
````
### New
````text
3. `tools/dink/archive-toolchain <destination>` (bash): refuse a destination inside the repository. Into `<destination>/crossdink-toolchain-<YYYY-MM-DD>/` copy the platform folder and every package folder `platform-packages.txt` names from `~/.platformio`; a wheel for every line of `requirements.txt` on this platform and of the penv's freeze (read with `uv pip freeze --python <penv interpreter>`, the interpreter under `${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/penv` at `bin/python` on linux and `Scripts/python.exe` on windows; the penv has no `pip`), using the `.venv`'s `pip download` and, for a distribution that arrives as a source archive, `pip wheel`; and a copy of the current manifest's `platform` and `tools` values. Then verify the inventory: one wheel per frozen distribution in each environment and one folder per platform package, failing with the missing names otherwise. Print the folder, its size and the two counts.
````

## A27 — Task 6
Reason: The interpreter choice and the UTF-8 environment of the host-test step need a test.
Cost if wrong: Two assertions in an existing test.
### Old
````text
- `tools/dink/tests/test_check.py::test_all_steps_pass` (integration): asserts exit 0, exactly the six lines `check: <step> ok` in C7's order, a log file per step, the sentinel's marker file present, and `git status --porcelain` identical before and after; fails today because `tools/dink/check` does not exist.
````
### New
````text
- `tools/dink/tests/test_check.py::test_all_steps_pass` (integration): asserts exit 0, exactly the six lines `check: <step> ok` in C7's order, a log file per step, the sentinel's marker file present, and `git status --porcelain` identical before and after; also asserts that the recorded `cmake` configure call holds `-DPython3_EXECUTABLE=<sys.executable of the test run, every \ turned into />` and that the `ctest` run saw `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8` (for this test the `ctest` stub appends `$PYTHONUTF8 $PYTHONIOENCODING` to `$DINK_STUB_DIR/ctest.env`, whose lines must all be `1 utf-8`); fails today because `tools/dink/check` does not exist.
````

## A28 — Task 6
Reason: Measured on 2026-12-03, CMake picks the system Python 3.14, and three Python tests fail only under code page 1252.
Cost if wrong: One flag and two exported variables.
### Old
````text
   - `host-tests`: configure `test/` into `build/test` with Ninja; list the executables from `ninja -C build/test -t targets all`: every line `<output path>: <rule>` whose rule contains `EXECUTABLE_LINKER` is one, its output file is `build/test/<output path>` and its name is that path's basename without `.exe`; build with `-k 0`; an executable whose output file is absent afterwards has failed, and the step fails unless every failed executable is a `build-target` entry for this platform. Read the tests from `ctest --show-only=json-v1`: a test belongs to the executable whose output file equals its `command[0]` (compared as normalised absolute paths), and a test named `<name>_NOT_BUILT` belongs to the executable `<name>`. Write the inventories to `build/dink/logs/targets.txt` (executable names) and `tests.txt` (test names); run CTest excluding, by exact name, the tests that belong to failed executables and the `test` entries for this platform.
````
### New
````text
   - `host-tests`, in normal and `--measure` runs alike: export `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8` for every command of the step (three upstream Python tests fail only under code page 1252); configure `test/` into `build/test` with Ninja, passing `-DPython3_EXECUTABLE=<interpreter>`, where `<interpreter>` is what `python -c "import sys; print(sys.executable)"` prints with `\r` removed and every `\` turned into `/` (otherwise CMake picks the system Python 3.14 on Windows, outside the 3.13 pin); list the executables from `ninja -C build/test -t targets all`: every line `<output path>: <rule>` whose rule contains `EXECUTABLE_LINKER` is one, its output file is `build/test/<output path>` and its name is that path's basename without `.exe`; build with `-k 0`; an executable whose output file is absent afterwards has failed, and the step fails unless every failed executable is a `build-target` entry for this platform. Read the tests from `ctest --show-only=json-v1`: a test belongs to the executable whose output file equals its `command[0]` (compared as normalised absolute paths), and a test named `<name>_NOT_BUILT` belongs to the executable `<name>`. Write the inventories to `build/dink/logs/targets.txt` (executable names) and `tests.txt` (test names); run CTest excluding, by exact name, the tests that belong to failed executables and the `test` entries for this platform.
````

## A29 — Task 5
Reason: Measured, the metadata has no application entry. The fixture must give `flashset.py` the owner-chosen sources: a real partition table, a factory image and the metadata's real shape.
Cost if wrong: A fixture rewritten again.
### Old
````text
The fixture is a temporary git repository (passed as `DINK_ROOT`, C9) holding: one commit; a record in C3's form with distinct `upstream:` and `sdk:` hashes; a `freeink-sdk` directory that is its own git repository with one commit; copies of `build`, `flashset.py` and `env.sh` under `tools/dink/`; a `setup` stub placed at `tools/dink/setup` through `make_env`'s `tools` argument (C9), printing `setup: python 3.13.1 ok` and `setup: cmake 3.31.2 ok`; and a `pio` stub whose `run` writes `bootloader.bin`, `partitions.bin` and `firmware.bin` with distinct contents into the build directory, and whose `project metadata` prints JSON shaped like C8's file: those three paths with offsets 8192, 32768 and 65536, a prebuilt `boot_app0.bin` in a fake package folder `framework-x` whose `package.json` holds `"version": "4.0.0-rc1"`, at offset 57344, flash mode `qio`, frequency `80m`, size `16MB`, and platform `61.04.00-RC1`.
````
### New
````text
The fixture is a temporary git repository (passed as `DINK_ROOT`, C9) holding: one commit; a record in C3's form with distinct `upstream:` and `sdk:` hashes; a `freeink-sdk` directory that is its own git repository with one commit; copies of `build`, `flashset.py`, `env.sh` and `pio_launch.py` under `tools/dink/`; a `setup` stub placed at `tools/dink/setup` through `make_env`'s `tools` argument (C9), printing `setup: python 3.13.1 ok` and `setup: cmake 3.31.2 ok`; and a `pio` stub. Its `run` copies four files the test prepared into the build directory `.pio/build/metalio_eink4_plus/`: `bootloader.bin` and `firmware.bin` with distinct contents; a `partitions.bin` that is a real ESP-IDF partition table (32-byte entries, each the bytes `AA 50`, a type byte, a subtype byte, offset and size as little-endian 32-bit values, a 16-byte label and 4 flag bytes, then `0xFF` padding) holding `nvs` (data) at `0x9000` size `0x5000`, `otadata` (data) at `0xe000` size `0x2000`, `app0` (type app `0x00`, subtype `ota_0` = `0x10`) at `0x10000` size `0x640000` and `app1` (app, `ota_1` = `0x11`) at `0x650000` size `0x640000`; and a `firmware.factory.bin` of `0x10000` bytes of `0xFF` followed by `firmware.bin`'s bytes. Its `project metadata` prints JSON shaped like C8's file: under the key `metalio_eink4_plus`, `prog_path` is the absolute path of `firmware.elf` in that build directory (the `.elf` need not exist), and `extra.flash_images` holds `{offset, path}` objects with hexadecimal string offsets for `bootloader.bin` at `0x2000`, `partitions.bin` at `0x8000` and a prebuilt `boot_app0.bin` in a fake package folder `framework-x` whose `package.json` holds `"version": "4.0.0-rc1"`, at `0xe000`; plus flash mode `qio`, frequency `80m`, size `16MB`, and platform `61.04.00-RC1`. No metadata field gives the application's offset (`0x10000`, 65536); it comes only from the `partitions.bin` the build wrote.
````

## A30 — Task 5
Reason: A stale factory image must not pass the comparison, and the replaced "missing offset" test plus three new tests cover the owner's checks.
Cost if wrong: Three extra tests.
### Old
````text
- `::test_generated_images_must_be_regenerated` (integration): stale `bootloader.bin`, `partitions.bin` and `firmware.bin` already in the build directory and a `pio` stub whose `run` exits 0 without writing them; asserts exit 1 and no `manifest.json`; fails today because the script does not exist.
- `::test_missing_offset_fails` (integration): metadata without the application offset; asserts exit 1 and no `manifest.json`; fails today because the script does not exist.
````
### New
````text
- `::test_generated_images_must_be_regenerated` (integration): stale `bootloader.bin`, `partitions.bin`, `firmware.bin` and `firmware.factory.bin` already in the build directory and a `pio` stub whose `run` exits 0 without writing them; asserts exit 1 and no `manifest.json`; fails today because the script does not exist.
- `::test_missing_application_source_fails` (integration): in turn, metadata without `prog_path`, metadata whose `extra.flash_images` has no `partitions.bin` entry, and a `partitions.bin` with no `ota_0` entry; asserts exit 1 and no `manifest.json` each time; fails today because the script does not exist.
- `::test_unexpected_partition_layout_fails` (integration): the fixture's table with an added `factory` app partition (type `0x00`, subtype `0x00`), and in a second run a table with two `ota_0` entries; asserts exit 1, no `manifest.json`, and output containing `unexpected partition layout` each time; fails today because the script does not exist.
- `::test_application_must_fit_its_partition` (integration): the `app0` entry's size set one byte smaller than `firmware.bin`; asserts exit 1 and no `manifest.json`; fails today because the script does not exist.
- `::test_application_must_match_the_factory_image` (integration): a `firmware.factory.bin` with one byte changed inside the application's range, and in a second run no `firmware.factory.bin`; asserts exit 1 and no `manifest.json` each time; fails today because the script does not exist.
````

## A31 — Task 5
Reason: This carries the owner decision of 2026-12-03 on the application image's source and checks, and deletes a stale factory image before the build.
Cost if wrong: None for the source, which the owner chose.
### Old
````text
1. `tools/dink/build` (bash), in this order: source `env.sh`; delete `build/dink/firmware/manifest.json`; refuse `platformio.local.ini` as C6; run `setup --check` with its output saved to `build/dink/logs/setup.log` and on failure print `run tools/dink/setup` and exit 1; empty `build/dink/firmware/`; delete the build directory's `bootloader.bin`, `partitions.bin` and `firmware.bin`; run `pio run -e metalio_eink4_plus` with output to `build/dink/logs/build.log`; on exit 0 run `pio project metadata -e metalio_eink4_plus --json-output` with its output saved to `build/dink/logs/metadata.json` (exit 1 when it fails), then `python "$DINK_ROOT/tools/dink/flashset.py" --metadata build/dink/logs/metadata.json --setup-log build/dink/logs/setup.log`. It has no upload step.
2. `tools/dink/flashset.py`: start no program other than `git` (on Windows a Python subprocess cannot run the extensionless bash stubs the tests put on `PATH`); read the metadata JSON file given by `--metadata`, using the field names C8 records; resolve the four image paths and offsets; fail when any is missing or a generated image does not exist; copy the four into the output folder; compute SHA-256; take the prebuilt image's `package_version` from the `version` field of the `package.json` in its package folder (the nearest ancestor directory of the image that holds one; C8 records the real path), failing when there is none; write C6's manifest to a temporary file in the output folder and rename it to `manifest.json` as the last action. `commits` come from `git rev-parse HEAD`, the staged record's `upstream:` line, and `git -C freeink-sdk rev-parse HEAD`; `tools` from the `setup: <item> <version> ok` lines of the file given by `--setup-log`.
````
### New
````text
1. `tools/dink/build` (bash), in this order: source `env.sh`; delete `build/dink/firmware/manifest.json`; refuse `platformio.local.ini` as C6; run `setup --check` with its output saved to `build/dink/logs/setup.log` and on failure print `run tools/dink/setup` and exit 1; empty `build/dink/firmware/`; delete the build directory's `bootloader.bin`, `partitions.bin`, `firmware.bin` and `firmware.factory.bin`; run `pio run -e metalio_eink4_plus` with output to `build/dink/logs/build.log`; on exit 0 run `pio project metadata -e metalio_eink4_plus --json-output` with its output saved to `build/dink/logs/metadata.json` (exit 1 when it fails), then `python "$DINK_ROOT/tools/dink/flashset.py" --metadata build/dink/logs/metadata.json --setup-log build/dink/logs/setup.log`. Both `pio` calls are made through `dink_pio` (C1). It has no upload step.
2. `tools/dink/flashset.py`: start no program other than `git` (on Windows a Python subprocess cannot run the extensionless bash stubs the tests put on `PATH`); read the metadata JSON file given by `--metadata`, using the field names C8 records. Take the bootloader, the partition table and `boot_app0.bin`, by file name, with their offsets from `extra.flash_images` under the key `metalio_eink4_plus`, offsets parsed as hexadecimal. Take the application as the owner decided on 2026-12-03: the file beside `prog_path` with `.elf` replaced by `.bin`, at the offset of the `ota_0` partition decoded from that `partitions.bin` (32-byte entries starting with the bytes `AA 50`: type byte, subtype byte, little-endian 32-bit offset and size, 16-byte label, 4 flag bytes; decoding stops at the first entry that does not start with `AA 50`). Fail when any of the four paths or offsets is missing or a generated image does not exist. Fail with `flashset: unexpected partition layout: <reason>` when the table holds no `ota_0` entry (type `0x00`, subtype `0x10`), more than one, or any `factory` app partition (type `0x00`, subtype `0x00`). Fail when the application is larger than its `ota_0` partition. Fail unless `firmware.factory.bin` exists beside `prog_path` and its bytes from file position equal to the `ota_0` offset, for the application's length, equal the application (the merged image starts at flash address 0: measured, it is exactly `0x10000` bytes longer than `firmware.bin`). Copy the four into the output folder; compute SHA-256; take the prebuilt image's `package_version` from the `version` field of the `package.json` in its package folder (the nearest ancestor directory of the image that holds one; C8 records the real path), failing when there is none; write C6's manifest to a temporary file in the output folder and rename it to `manifest.json` as the last action. `commits` come from `git rev-parse HEAD`, the staged record's `upstream:` line, and `git -C freeink-sdk rev-parse HEAD`; `tools` from the `setup: <item> <version> ok` lines of the file given by `--setup-log`.
````

## A32 — Task 5
Reason: `test_build` now has ten tests (A17), and `test_setup` has fourteen (A4).
Cost if wrong: A wrong expected count.
### Old
````text
Expected: PASS (seven and twelve tests).
````
### New
````text
Expected: PASS (ten and fourteen tests).
````

## A33 — Header
Reason: The owner-approved launcher must bind `setup`, `build` and `check`. Its blanket conversion exclusion also needs a rule that paths reach `pio` in Windows form.
Cost if wrong: One bash function, one small helper, and one `cygpath -m` call per path argument on windows.
### Old
````text
**C1. `tools/dink/env.sh`** — sourced by every `tools/dink` bash script. Sets `DINK_ROOT` (repository top level, forward slashes) and `DINK_PLATFORM` (`windows` when `uname -s` starts with `MINGW` or `MSYS`, `linux` when it is `Linux`), and prepends the project `.venv` and, on Windows, MSYS2's `ucrt64/bin` to `PATH`. When `DINK_NO_ENV=1` it leaves `PATH` alone and keeps a `DINK_PLATFORM` and a `DINK_ROOT` already present in the environment; this is how tests choose the platform, the root and the tools.
````
### New
````text
**C1. `tools/dink/env.sh`** — sourced by every `tools/dink` bash script. Sets `DINK_ROOT` (repository top level, forward slashes) and `DINK_PLATFORM` (`windows` when `uname -s` starts with `MINGW` or `MSYS`, `linux` when it is `Linux`), and prepends the project `.venv` and, on Windows, MSYS2's `ucrt64/bin` to `PATH`. When `DINK_NO_ENV=1` it leaves `PATH` alone and keeps a `DINK_PLATFORM` and a `DINK_ROOT` already present in the environment; this is how tests choose the platform, the root and the tools.
It also defines the bash function `dink_pio`, and every `pio` call in a `tools/dink` bash script is written `dink_pio <arguments>`, never a bare `pio`. With `DINK_PLATFORM=linux` it runs `pio "$@"`. With `DINK_PLATFORM=windows` it runs `MSYS2_ARG_CONV_EXCL='*' python "$DINK_ROOT/tools/dink/pio_launch.py" "$@"`, which the owner accepted on 2026-12-03 as the pinned invocation (the `pio` arguments are unchanged; only the environment differs): ESP-IDF's `idf_tools.py` exits when `MSYSTEM` is set, Git Bash adds `MSYSTEM` to every native child, and piped `pio` output fails under code page 1252. Because that exclusion turns off Git Bash's path conversion for every argument, a script never passes `dink_pio` a POSIX-form path: with `DINK_PLATFORM=windows` every path argument (a project directory such as `check --measure`'s `--tree`, or a file) is converted with `cygpath -m` first; with `DINK_PLATFORM=linux` it is passed as it is. `tools/dink/pio_launch.py` (Task 3) starts `pio` with its own arguments, stdout and stderr inherited, and exits with `pio`'s exit code. The child's environment is the parent's minus every variable whose upper-cased name starts with `MSYS` or `MINGW`, plus `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8`. It finds `pio` by scanning the directories of `PATH` in order, taking in each the first existing `pio` plus a `PATHEXT` extension, else an extensionless file named `pio`, which it starts as `bash <file> <arguments>` with `bash` from `shutil.which("bash")` (this is how C9's extensionless bash stubs run on a Windows host); with no `pio` found it prints `pio_launch: pio not found` and exits 127.
````

## A34 — Task 5
Reason: The metadata has no flash or platform fields; the fixture must supply them where they really come from: the project configuration and the board file.
Cost if wrong: A fixture paragraph rewritten again.
### Old
````text
The fixture is a temporary git repository (passed as `DINK_ROOT`, C9) holding: one commit; a record in C3's form with distinct `upstream:` and `sdk:` hashes; a `freeink-sdk` directory that is its own git repository with one commit; copies of `build`, `flashset.py`, `env.sh` and `pio_launch.py` under `tools/dink/`; a `setup` stub placed at `tools/dink/setup` through `make_env`'s `tools` argument (C9), printing `setup: python 3.13.1 ok` and `setup: cmake 3.31.2 ok`; and a `pio` stub. Its `run` copies four files the test prepared into the build directory `.pio/build/metalio_eink4_plus/`: `bootloader.bin` and `firmware.bin` with distinct contents; a `partitions.bin` that is a real ESP-IDF partition table (32-byte entries, each the bytes `AA 50`, a type byte, a subtype byte, offset and size as little-endian 32-bit values, a 16-byte label and 4 flag bytes, then `0xFF` padding) holding `nvs` (data) at `0x9000` size `0x5000`, `otadata` (data) at `0xe000` size `0x2000`, `app0` (type app `0x00`, subtype `ota_0` = `0x10`) at `0x10000` size `0x640000` and `app1` (app, `ota_1` = `0x11`) at `0x650000` size `0x640000`; and a `firmware.factory.bin` of `0x10000` bytes of `0xFF` followed by `firmware.bin`'s bytes. Its `project metadata` prints JSON shaped like C8's file: under the key `metalio_eink4_plus`, `prog_path` is the absolute path of `firmware.elf` in that build directory (the `.elf` need not exist), and `extra.flash_images` holds `{offset, path}` objects with hexadecimal string offsets for `bootloader.bin` at `0x2000`, `partitions.bin` at `0x8000` and a prebuilt `boot_app0.bin` in a fake package folder `framework-x` whose `package.json` holds `"version": "4.0.0-rc1"`, at `0xe000`; plus flash mode `qio`, frequency `80m`, size `16MB`, and platform `61.04.00-RC1`. No metadata field gives the application's offset (`0x10000`, 65536); it comes only from the `partitions.bin` the build wrote.
````
### New
````text
The fixture is a temporary git repository (passed as `DINK_ROOT`, C9) holding: one commit; a record in C3's form with distinct `upstream:` and `sdk:` hashes; a `freeink-sdk` directory that is its own git repository with one commit; copies of `build`, `flashset.py`, `env.sh` and `pio_launch.py` under `tools/dink/`; a `setup` stub placed at `tools/dink/setup` through `make_env`'s `tools` argument (C9), printing `setup: python 3.13.1 ok` and `setup: cmake 3.31.2 ok`; and a `pio` stub. Its `run` copies four files the test prepared into the build directory `.pio/build/metalio_eink4_plus/`: `bootloader.bin` and `firmware.bin` with distinct contents; a `partitions.bin` that is a real ESP-IDF partition table (32-byte entries, each the bytes `AA 50`, a type byte, a subtype byte, offset and size as little-endian 32-bit values, a 16-byte label and 4 flag bytes, then `0xFF` padding) holding `nvs` (data) at `0x9000` size `0x5000`, `otadata` (data) at `0xe000` size `0x2000`, `app0` (type app `0x00`, subtype `ota_0` = `0x10`) at `0x10000` size `0x640000` and `app1` (app, `ota_1` = `0x11`) at `0x650000` size `0x640000`; and a `firmware.factory.bin` of `0x10000` bytes of `0xFF` followed by `firmware.bin`'s bytes. Its `project metadata` prints JSON shaped like C8's file: under the key `metalio_eink4_plus`, `prog_path` is the absolute path of `firmware.elf` in that build directory (the `.elf` need not exist), and `extra.flash_images` holds `{offset, path}` objects with hexadecimal string offsets for `bootloader.bin` at `0x2000`, `partitions.bin` at `0x8000` and a prebuilt `boot_app0.bin` in a fake package folder `framework-x` whose `package.json` holds `"version": "4.0.0-rc1"`, at `0xe000`; it holds no flash or platform field, as the real metadata holds none. No metadata field gives the application's offset (`0x10000`, 65536); it comes only from the `partitions.bin` the build wrote. Its `project config --json-output` prints the form `pio project config` prints, a JSON list of `[section, [[option, value], ...]]` pairs, holding the section `env:metalio_eink4_plus` with `platform` = `https://github.com/pioarduino/platform-espressif32/releases/download/61.04.00-RC1/platform-espressif32.zip`, `board` = `esp32-s31-coreboard-1`, `board_build.flash_mode` = `qio` and `board_upload.flash_size` = `16MB`, and no `board_build.f_flash`. The test adds `PLATFORMIO_CORE_DIR` to the environment `make_env` returns, naming a fixture directory that holds `platforms/espressif32/boards/esp32-s31-coreboard-1.json` with `build.f_flash` = `80000000L`, `build.flash_mode` = `dio` and `upload.flash_size` = `4MB` (mode and size differ from the configuration's, so the expected manifest proves the configuration wins and the frequency comes from the board file).
````

## A35 — Task 5
Reason: The new flash and platform sources need a test for a missing or ambiguous value.
Cost if wrong: One extra test.
### Old
````text
- `::test_application_must_match_the_factory_image` (integration): a `firmware.factory.bin` with one byte changed inside the application's range, and in a second run no `firmware.factory.bin`; asserts exit 1 and no `manifest.json` each time; fails today because the script does not exist.
````
### New
````text
- `::test_application_must_match_the_factory_image` (integration): a `firmware.factory.bin` with one byte changed inside the application's range, and in a second run no `firmware.factory.bin`; asserts exit 1 and no `manifest.json` each time; fails today because the script does not exist.
- `::test_missing_flash_setting_fails` (integration): in turn, a configuration whose `env:metalio_eink4_plus` section has no `platform`; a `platform` value with no `/releases/download/` component; a board file with no `build.f_flash` (and still no `board_build.f_flash`); and a second folder `platforms/espressif32@other/boards/esp32-s31-coreboard-1.json` beside the first; asserts exit 1, no `manifest.json`, and output containing `flashset: ` each time; fails today because the script does not exist.
````

## A36 — Task 5
Reason: `build` must save the project configuration and pass it and the PlatformIO core directory to `flashset.py`, which may start no program but `git`.
Cost if wrong: One more saved `pio` query.
### Old
````text
1. `tools/dink/build` (bash), in this order: source `env.sh`; delete `build/dink/firmware/manifest.json`; refuse `platformio.local.ini` as C6; run `setup --check` with its output saved to `build/dink/logs/setup.log` and on failure print `run tools/dink/setup` and exit 1; empty `build/dink/firmware/`; delete the build directory's `bootloader.bin`, `partitions.bin`, `firmware.bin` and `firmware.factory.bin`; run `pio run -e metalio_eink4_plus` with output to `build/dink/logs/build.log`; on exit 0 run `pio project metadata -e metalio_eink4_plus --json-output` with its output saved to `build/dink/logs/metadata.json` (exit 1 when it fails), then `python "$DINK_ROOT/tools/dink/flashset.py" --metadata build/dink/logs/metadata.json --setup-log build/dink/logs/setup.log`. Both `pio` calls are made through `dink_pio` (C1). It has no upload step.
````
### New
````text
1. `tools/dink/build` (bash), in this order: source `env.sh`; delete `build/dink/firmware/manifest.json`; refuse `platformio.local.ini` as C6; run `setup --check` with its output saved to `build/dink/logs/setup.log` and on failure print `run tools/dink/setup` and exit 1; empty `build/dink/firmware/`; delete the build directory's `bootloader.bin`, `partitions.bin`, `firmware.bin` and `firmware.factory.bin`; run `pio run -e metalio_eink4_plus` with output to `build/dink/logs/build.log`; on exit 0 run `pio project metadata -e metalio_eink4_plus --json-output` with its output saved to `build/dink/logs/metadata.json` (exit 1 when it fails), then `pio project config --json-output` (it takes no `-e`) with its output saved to `build/dink/logs/project-config.json` (exit 1 when it fails), then `python "$DINK_ROOT/tools/dink/flashset.py" --metadata build/dink/logs/metadata.json --config build/dink/logs/project-config.json --core-dir "$core" --setup-log build/dink/logs/setup.log`, where `core` is `${PLATFORMIO_CORE_DIR:-$HOME/.platformio}`, converted with `cygpath -m` when `DINK_PLATFORM=windows`. All three `pio` calls are made through `dink_pio` (C1). It has no upload step.
````

## A37 — Task 5
Reason: `flashset.py` had no stated source for `flash` or `platform`; this names one per value, with its failure.
Cost if wrong: If pioarduino derives the flash frequency elsewhere, the manifest misstates it; E3 cross-checks against the bootloader header.
### Old
````text
2. `tools/dink/flashset.py`: start no program other than `git` (on Windows a Python subprocess cannot run the extensionless bash stubs the tests put on `PATH`); read the metadata JSON file given by `--metadata`, using the field names C8 records. Take the bootloader, the partition table and `boot_app0.bin`, by file name, with their offsets from `extra.flash_images` under the key `metalio_eink4_plus`, offsets parsed as hexadecimal. Take the application as the owner decided on 2026-12-03: the file beside `prog_path` with `.elf` replaced by `.bin`, at the offset of the `ota_0` partition decoded from that `partitions.bin` (32-byte entries starting with the bytes `AA 50`: type byte, subtype byte, little-endian 32-bit offset and size, 16-byte label, 4 flag bytes; decoding stops at the first entry that does not start with `AA 50`). Fail when any of the four paths or offsets is missing or a generated image does not exist. Fail with `flashset: unexpected partition layout: <reason>` when the table holds no `ota_0` entry (type `0x00`, subtype `0x10`), more than one, or any `factory` app partition (type `0x00`, subtype `0x00`). Fail when the application is larger than its `ota_0` partition. Fail unless `firmware.factory.bin` exists beside `prog_path` and its bytes from file position equal to the `ota_0` offset, for the application's length, equal the application (the merged image starts at flash address 0: measured, it is exactly `0x10000` bytes longer than `firmware.bin`). Copy the four into the output folder; compute SHA-256; take the prebuilt image's `package_version` from the `version` field of the `package.json` in its package folder (the nearest ancestor directory of the image that holds one; C8 records the real path), failing when there is none; write C6's manifest to a temporary file in the output folder and rename it to `manifest.json` as the last action. `commits` come from `git rev-parse HEAD`, the staged record's `upstream:` line, and `git -C freeink-sdk rev-parse HEAD`; `tools` from the `setup: <item> <version> ok` lines of the file given by `--setup-log`.
````
### New
````text
2. `tools/dink/flashset.py`: start no program other than `git` (on Windows a Python subprocess cannot run the extensionless bash stubs the tests put on `PATH`); read the metadata JSON file given by `--metadata`, using the field names C8 records. Take the bootloader, the partition table and `boot_app0.bin`, by file name, with their offsets from `extra.flash_images` under the key `metalio_eink4_plus`, offsets parsed as hexadecimal. Take the application as the owner decided on 2026-12-03: the file beside `prog_path` with `.elf` replaced by `.bin`, at the offset of the `ota_0` partition decoded from that `partitions.bin` (32-byte entries starting with the bytes `AA 50`: type byte, subtype byte, little-endian 32-bit offset and size, 16-byte label, 4 flag bytes; decoding stops at the first entry that does not start with `AA 50`). Fail when any of the four paths or offsets is missing or a generated image does not exist. Fail with `flashset: unexpected partition layout: <reason>` when the table holds no `ota_0` entry (type `0x00`, subtype `0x10`), more than one, or any `factory` app partition (type `0x00`, subtype `0x00`). Fail when the application is larger than its `ota_0` partition. Fail unless `firmware.factory.bin` exists beside `prog_path` and its bytes from file position equal to the `ota_0` offset, for the application's length, equal the application (the merged image starts at flash address 0: measured, it is exactly `0x10000` bytes longer than `firmware.bin`). Take `flash` and `platform` from the section `env:metalio_eink4_plus` of the configuration file given by `--config` (a JSON list of `[section, [[option, value], ...]]` pairs, `extends` already resolved) and, for a flash value that section does not set, from the board file `<core-dir>/platforms/<folder>/boards/<board>.json`, where `<core-dir>` is `--core-dir`, `<board>` is the section's `board`, and `<folder>` is the one directory under `<core-dir>/platforms/` holding that file (fail naming the folders found when there is none or more than one): `flash.mode` is `board_build.flash_mode`, else the board file's `build.flash_mode`; `flash.size` is `board_upload.flash_size`, else the board file's `upload.flash_size`; `flash.freq` is `board_build.f_flash`, else the board file's `build.f_flash`, written as its hertz value with a trailing `L` removed, divided by 1000000, followed by `m` (`80000000L` gives `80m`; fail when it is not a whole number of megahertz); `platform` is the path component following `/releases/download/` in the section's `platform` value (`61.04.00-RC1`; fail when there is none). Each of these failures prints one line starting `flashset: ` that names the missing value or the folders found. Copy the four into the output folder; compute SHA-256; take the prebuilt image's `package_version` from the `version` field of the `package.json` in its package folder (the nearest ancestor directory of the image that holds one; C8 records the real path), failing when there is none; write C6's manifest to a temporary file in the output folder and rename it to `manifest.json` as the last action. `commits` come from `git rev-parse HEAD`, the staged record's `upstream:` line, and `git -C freeink-sdk rev-parse HEAD`; `tools` from the `setup: <item> <version> ok` lines of the file given by `--setup-log`.
````

## A38 — Task 5
Reason: `test_build` now has eleven tests (A2 adds one).
Cost if wrong: A wrong expected count.
### Old
````text
Expected: PASS (ten and fourteen tests).
````
### New
````text
Expected: PASS (eleven and fourteen tests).
````

## A39 — Header
Reason: The metadata carries no flash or platform value, so C6 must name the sources Task 5 now reads and say a missing one fails.
Cost if wrong: One contract sentence reworded.
### Old
````text
**C6. `tools/dink/build`** — exit 0 leaves `build/dink/firmware/` holding `bootloader.bin`, `partitions.bin`, `boot_app0.bin`, `firmware.bin` and `manifest.json`. Manifest keys: `images` (a list of `{name, offset, sha256, prebuilt, package_version}`; `package_version` is null except on a prebuilt image), `flash` (`{mode, freq, size}`), `commits` (`{crossdink, upstream, sdk}`), `platform`, `tools` (item to version, from `setup --check`'s lines). Any exit 1 leaves no `manifest.json`: the old one is removed before any other action. When `platformio.local.ini` exists it prints `build: platformio.local.ini is present; remove it or move the override under tools/dink/` and exits 1 without building.
````
### New
````text
**C6. `tools/dink/build`** — exit 0 leaves `build/dink/firmware/` holding `bootloader.bin`, `partitions.bin`, `boot_app0.bin`, `firmware.bin` and `manifest.json`. Manifest keys: `images` (a list of `{name, offset, sha256, prebuilt, package_version}`; `package_version` is null except on a prebuilt image), `flash` (`{mode, freq, size}`), `commits` (`{crossdink, upstream, sdk}`), `platform`, `tools` (item to version, from `setup --check`'s lines). `flash` and `platform` come from the `env:metalio_eink4_plus` section of `pio project config --json-output`, saved by `build`, and, for a flash value that section does not set (on this pin, the frequency), from the board's JSON file in the one platform folder of PlatformIO's store that holds it; `platform` is the release tag in the section's platform URL (`61.04.00-RC1`); a missing value, or no or several platform folders holding the board file, is an exit 1. Any exit 1 leaves no `manifest.json`: the old one is removed before any other action. When `platformio.local.ini` exists it prints `build: platformio.local.ini is present; remove it or move the override under tools/dink/` and exits 1 without building.
````

## A40 — Task 6
Reason: A10 requires `check` to fail when an entry names a file that does not exist; the new kind is judged as a tracked path, like `cppcheck-file`.
Cost if wrong: one extra assertion in an existing test.
### Old
````text
- `::test_validate_unknown_name_uses_the_platform_inventory` (unit): entries `windows build-target gone_test` and `linux build-target other_test`, both with notes, `--platform windows --targets` listing only `css_parser_test`; asserts exit 1 and exactly one problem line, `baseline: unknown-name: windows build-target gone_test` (the Linux entry is not judged); with `--targets` listing `gone_test`, asserts exit 0. Also asserts that `windows test Gone.Case`, with its note and `--tests` listing only `Parser.One`, gives `baseline: unknown-name: windows test Gone.Case`; and that, with the working directory set to a temporary git repository in which only `src/x.cpp` is tracked, `windows cppcheck-file src/missing.cpp` with its note gives `baseline: unknown-name: windows cppcheck-file src/missing.cpp` while `windows cppcheck-file src/x.cpp` gives no problem (a tracked path is judged with `git ls-files` in the working directory); fails today because the module does not exist.
````
### New
````text
- `::test_validate_unknown_name_uses_the_platform_inventory` (unit): entries `windows build-target gone_test` and `linux build-target other_test`, both with notes, `--platform windows --targets` listing only `css_parser_test`; asserts exit 1 and exactly one problem line, `baseline: unknown-name: windows build-target gone_test` (the Linux entry is not judged); with `--targets` listing `gone_test`, asserts exit 0. Also asserts that `windows test Gone.Case`, with its note and `--tests` listing only `Parser.One`, gives `baseline: unknown-name: windows test Gone.Case`; and that, with the working directory set to a temporary git repository in which only `src/x.cpp` is tracked, `windows cppcheck-file src/missing.cpp` with its note gives `baseline: unknown-name: windows cppcheck-file src/missing.cpp` while `windows cppcheck-file src/x.cpp` gives no problem (a tracked path is judged with `git ls-files` in the working directory), and likewise `windows format-file src/missing.cpp` gives `baseline: unknown-name: windows format-file src/missing.cpp` while `windows format-file src/x.cpp` gives no problem; fails today because the module does not exist.
````

## A41 — Task 6
Reason: the `format-file` exclusion and its platform scope need an integration test.
Cost if wrong: one extra test.
### Old
````text
- `::test_misformatted_untracked_file_fails_format` (integration): an untracked `src/dink/bad.cpp` and a `clang-format` stub that exits 1 when its arguments include that path; asserts exit 1, `check: format FAILED — see build/dink/logs/format.log`, and no recorded `pio check` call; fails today because the script does not exist.
````
### New
````text
- `::test_misformatted_untracked_file_fails_format` (integration): an untracked `src/dink/bad.cpp` and a `clang-format` stub that exits 1 when its arguments include that path; asserts exit 1, `check: format FAILED — see build/dink/logs/format.log`, and no recorded `pio check` call; fails today because the script does not exist.
- `::test_format_file_entry_skips_that_file_on_its_platform` (integration): an untracked `src/x.cpp`, a `clang-format` stub that exits 1 when its arguments include that path, and the entry `linux format-file src/x.cpp` with its note, run with `platform="linux"`; asserts the output holds `check: format ok`, no recorded `clang-format` call includes `src/x.cpp`, and `pio check` was called (the run's later result is not asserted: `audit` judges the untracked path). With the entry changed to `windows format-file src/x.cpp`, asserts exit 1 and `check: format FAILED — see build/dink/logs/format.log`; fails today because the script does not exist.
````

## A42 — Task 6
Reason: the measure test must prove the report lists each file that fails formatting, since the entries are written from it.
Cost if wrong: one stub line and one assertion.
### Old
````text
- `::test_measure_runs_every_step_and_writes_the_report` (integration): `--measure --tree <a second temporary tree> --report <file>`, with `clang-format` exiting 1, `pio check` printing two defect lines and exiting 1, and `beta_test` removed by the build stub; asserts exit 0, that `pio check`, `cmake`, `ctest` and `pio run` were all still called with the second tree as their project directory, and that the report holds a result and a duration for `format`, `static`, `host-tests` and `build`, the defect count 2 with both files, and `beta_test` under failed executables; fails today because the script does not exist.
````
### New
````text
- `::test_measure_runs_every_step_and_writes_the_report` (integration): `--measure --tree <a second temporary tree> --report <file>`, where the second tree holds a tracked `src/x.cpp`, with `clang-format` printing `src/x.cpp:3:1: error: code should be clang-formatted [-Wclang-format-violations]` twice to stderr and exiting 1, `pio check` printing two defect lines and exiting 1, and `beta_test` removed by the build stub; asserts exit 0, that `pio check`, `cmake`, `ctest` and `pio run` were all still called with the second tree as their project directory, and that the report holds a result and a duration for `format`, `static`, `host-tests` and `build`, `src/x.cpp` listed exactly once under `format`, the defect count 2 with both files, and `beta_test` under failed executables; fails today because the script does not exist.
````

## A43 — Task 6
Reason: the `format` step must apply the `format-file` entries in a normal run and name failing files in `--measure`.
Cost if wrong: a parse rule for clang-format's diagnostic line.
### Old
````text
   - `format`: `clang-format --dry-run -Werror` over `git ls-files --cached --others --exclude-standard` filtered to `.c`, `.cpp`, `.h`, `.hpp`, minus the four exclusions in `bin/clang-format-fix`.
````
### New
````text
   - `format`: `clang-format --dry-run -Werror`, run from the top of the tree with the paths exactly as `git ls-files --cached --others --exclude-standard` prints them, filtered to `.c`, `.cpp`, `.h`, `.hpp`, minus the four exclusions in `bin/clang-format-fix`, and, in a normal run only, minus every path that is a `format-file` entry for this platform (exact match on the repository-relative path). In `--measure` the report lists, once each, the `<path>` of every stderr line of the form `<path>:<line>:<column>: error: ... [-Wclang-format-violations]`, after `tr -d '\r'` and with every `\` turned into `/`.
````

## A44 — Task 6
Reason: it says how a `format` failure in the report becomes entries.
Cost if wrong: one sentence.
### Old
````text
4. `tools/dink/baseline.txt` and the record's Baseline notes: one `windows` entry and one note for each failure that measured report lists, and nothing else. A failure under an additive root is a defect to fix, never an entry.
````
### New
````text
4. `tools/dink/baseline.txt` and the record's Baseline notes: one `windows` entry and one note for each failure that measured report lists, and nothing else (each file listed under `format` is one `format-file` entry; Task 1 measured `src/main.cpp`). A failure under an additive root is a defect to fix, never an entry.
````

## A45 — Task 6
Reason: A4 adds one test.
Cost if wrong: a wrong expected count.
### Old
````text
Expected: PASS, all suites (seventeen new tests in this task).
````
### New
````text
Expected: PASS, all suites (eighteen new tests in this task).
````

## A46 — Task 6
Reason: Task 1 measured two more `EXECUTABLE_LINKER` lines per executable, for its generated `_tests.cmake` file. The rule as written lists them as executables, and a suffix rule cannot work on Linux.
Cost if wrong: an output that is not an executable but carries the linker rule fails `host-tests` loudly.
### Old
````text
   - `host-tests`, in normal and `--measure` runs alike: export `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8` for every command of the step (three upstream Python tests fail only under code page 1252); configure `test/` into `build/test` with Ninja, passing `-DPython3_EXECUTABLE=<interpreter>`, where `<interpreter>` is what `python -c "import sys; print(sys.executable)"` prints with `\r` removed and every `\` turned into `/` (otherwise CMake picks the system Python 3.14 on Windows, outside the 3.13 pin); list the executables from `ninja -C build/test -t targets all`: every line `<output path>: <rule>` whose rule contains `EXECUTABLE_LINKER` is one, its output file is `build/test/<output path>` and its name is that path's basename without `.exe`; build with `-k 0`; an executable whose output file is absent afterwards has failed, and the step fails unless every failed executable is a `build-target` entry for this platform. Read the tests from `ctest --show-only=json-v1`: a test belongs to the executable whose output file equals its `command[0]` (compared as normalised absolute paths), and a test named `<name>_NOT_BUILT` belongs to the executable `<name>`. Write the inventories to `build/dink/logs/targets.txt` (executable names) and `tests.txt` (test names); run CTest excluding, by exact name, the tests that belong to failed executables and the `test` entries for this platform.
````
### New
````text
   - `host-tests`, in normal and `--measure` runs alike: export `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8` for every command of the step (three upstream Python tests fail only under code page 1252); configure `test/` into `build/test` with Ninja, passing `-DPython3_EXECUTABLE=<interpreter>`, where `<interpreter>` is what `python -c "import sys; print(sys.executable)"` prints with `\r` removed and every `\` turned into `/` (otherwise CMake picks the system Python 3.14 on Windows, outside the 3.13 pin); list the executables from `ninja -C build/test -t targets all`: every line `<output path>: <rule>` whose rule contains `EXECUTABLE_LINKER` and whose output path does not end in `.cmake` is one (the same rule also names each executable's generated `<name>_<hash>_tests.cmake` file, once by a relative and once by an absolute path), its output file is `build/test/<output path>` and its name is that path's basename without `.exe`, a name seen twice being one executable; build with `-k 0`; an executable whose output file is absent afterwards has failed, and the step fails unless every failed executable is a `build-target` entry for this platform. Read the tests from `ctest --show-only=json-v1`: a test belongs to the executable whose output file equals its `command[0]` (compared as normalised absolute paths), and a test named `<name>_NOT_BUILT` belongs to the executable `<name>`. Write the inventories to `build/dink/logs/targets.txt` (executable names) and `tests.txt` (test names); run CTest excluding, by exact name, the tests that belong to failed executables and the `test` entries for this platform.
````

## A47 — Task 6
Reason: the fixture's `ninja` stub must print the `.cmake` lines Task 1 measured, so that `test_all_steps_pass` fails without the filter.
Cost if wrong: two stub lines.
### Old
````text
`test_check.py` builds a temporary git repository as `DINK_ROOT`, everything committed, in two commits. The base commit holds `test/CMakeLists.txt`, a `.gitignore` containing `/build/`, a `.gitmodules` naming `freeink-sdk` with the URL `https://github.com/alice/crossdink-freeink-sdk.git`, and the `freeink-sdk` gitlink. The second commit adds, all under the root `tools/dink/`, copies of `check`, `baseline.py`, `env.sh`, `pio_launch.py` and `hooks-audit`, a `baseline.txt`, and a sentinel package `tools/dink/sentinel/` (`__init__.py` and one passing `unittest` file that writes a marker file when it runs), plus `docs/upstream-hooks.md`: a record whose `upstream:` is the base commit, whose roots are `tools/dink/`, `src/dink/` and `docs/upstream-hooks.md`, and whose Hooks table is empty. `freeink-sdk/` is its own git repository with one commit, the gitlink's; its `remote.origin.url` is the `.gitmodules` URL, and its local config rewrites that URL with `url.<path>.insteadOf` to a bare repository in the temporary directory that holds the commit, so the audit's `git fetch origin` works offline. The superproject's `remote.origin.url` is `https://github.com/alice/crossdink.git` and is never fetched. Every test sets `DINK_TESTS_DIR` to the sentinel package. `setup` (exit 0) is a `tools` stub at `tools/dink/setup` (C9), left untracked and matched by the roots. Default `PATH` stubs: `clang-format` (exit 0), `pio` (`project config` prints two `check_flags`, `--a` and `--b`; `check` exits 0), `cmake` (configure and build exit 0), `ninja` (`-t targets all` prints `parser/alpha_test: CXX_EXECUTABLE_LINKER__alpha_test_` and `zip/beta_test: CXX_EXECUTABLE_LINKER__beta_test_` among lines for other rules), and `ctest` (`--show-only=json-v1` prints two tests, `Parser.One` whose `command[0]` is the absolute path of `build/test/parser/alpha_test` and `Zip.One` whose `command[0]` is that of `build/test/zip/beta_test`; a run exits 0). The fixture creates the executables `build/test/parser/alpha_test` and `build/test/zip/beta_test`, which the `cmake --build` stub leaves in place. Test names deliberately share no prefix with their executable, and the paths are nested, so only the mapping below can pass.
````
### New
````text
`test_check.py` builds a temporary git repository as `DINK_ROOT`, everything committed, in two commits. The base commit holds `test/CMakeLists.txt`, a `.gitignore` containing `/build/`, a `.gitmodules` naming `freeink-sdk` with the URL `https://github.com/alice/crossdink-freeink-sdk.git`, and the `freeink-sdk` gitlink. The second commit adds, all under the root `tools/dink/`, copies of `check`, `baseline.py`, `env.sh`, `pio_launch.py` and `hooks-audit`, a `baseline.txt`, and a sentinel package `tools/dink/sentinel/` (`__init__.py` and one passing `unittest` file that writes a marker file when it runs), plus `docs/upstream-hooks.md`: a record whose `upstream:` is the base commit, whose roots are `tools/dink/`, `src/dink/` and `docs/upstream-hooks.md`, and whose Hooks table is empty. `freeink-sdk/` is its own git repository with one commit, the gitlink's; its `remote.origin.url` is the `.gitmodules` URL, and its local config rewrites that URL with `url.<path>.insteadOf` to a bare repository in the temporary directory that holds the commit, so the audit's `git fetch origin` works offline. The superproject's `remote.origin.url` is `https://github.com/alice/crossdink.git` and is never fetched. Every test sets `DINK_TESTS_DIR` to the sentinel package. `setup` (exit 0) is a `tools` stub at `tools/dink/setup` (C9), left untracked and matched by the roots. Default `PATH` stubs: `clang-format` (exit 0), `pio` (`project config` prints two `check_flags`, `--a` and `--b`; `check` exits 0), `cmake` (configure and build exit 0), `ninja` (`-t targets all` prints `parser/alpha_test: CXX_EXECUTABLE_LINKER__alpha_test_` and `zip/beta_test: CXX_EXECUTABLE_LINKER__beta_test_`, plus the two lines the same rule gives the generated test file, `parser/alpha_test_abc_tests.cmake: CXX_EXECUTABLE_LINKER__alpha_test_` and `<absolute path of build/test>/parser/alpha_test_abc_tests.cmake: CXX_EXECUTABLE_LINKER__alpha_test_`, among lines for other rules), and `ctest` (`--show-only=json-v1` prints two tests, `Parser.One` whose `command[0]` is the absolute path of `build/test/parser/alpha_test` and `Zip.One` whose `command[0]` is that of `build/test/zip/beta_test`; a run exits 0). The fixture creates the executables `build/test/parser/alpha_test` and `build/test/zip/beta_test`, which the `cmake --build` stub leaves in place, and no `.cmake` file. Test names deliberately share no prefix with their executable, and the paths are nested, so only the mapping below can pass.
````

## A48 — Header
Reason: C5 gains the `format-file` kind, so an upstream format failure on the base can be excluded through `baseline.txt` as spec 3.5 and A10 require.
Cost if wrong: one kind removed again from `baseline.py` and the contract.
### Old
````text
**C5. `tools/dink/baseline.txt`** — one entry per line, `<windows|linux> <build-target|test|cppcheck-file> <name>`; blank lines and lines starting with `#` are ignored. A `build-target` name is a host-test executable's name without extension; a `test` name is a CTest test name; a `cppcheck-file` name is a repository-relative path.
`python tools/dink/baseline.py list --platform <p> --kind <k>` prints the matching names, one per line.
`python tools/dink/baseline.py validate --record FILE --platform <p> [--targets FILE] [--tests FILE]` exits 0, or exits 1 printing `baseline: <code>: <entry>` with codes `malformed`, `additive-root`, `no-note`, `no-entry`, `unknown-name`. `--targets` and `--tests` are the current inventories for platform `<p>` (one name per line); `unknown-name` is judged for that platform's entries only, and only for a kind whose inventory was given, except `cppcheck-file`, which must be a tracked path.
````
### New
````text
**C5. `tools/dink/baseline.txt`** — one entry per line, `<windows|linux> <build-target|test|cppcheck-file|format-file> <name>`; blank lines and lines starting with `#` are ignored. A `build-target` name is a host-test executable's name without extension; a `test` name is a CTest test name; a `cppcheck-file` or `format-file` name is a repository-relative path. A `format-file` entry removes that one file from `check`'s `format` step on that platform (upstream files that fail `clang-format` on the recorded base; the fork never edits them).
`python tools/dink/baseline.py list --platform <p> --kind <k>` prints the matching names, one per line.
`python tools/dink/baseline.py validate --record FILE --platform <p> [--targets FILE] [--tests FILE]` exits 0, or exits 1 printing `baseline: <code>: <entry>` with codes `malformed`, `additive-root`, `no-note`, `no-entry`, `unknown-name`. `--targets` and `--tests` are the current inventories for platform `<p>` (one name per line); `unknown-name` is judged for that platform's entries only, and only for a kind whose inventory was given, except `cppcheck-file` and `format-file`, which must each be a tracked path.
````

## A49 — Header
Reason: the format entries must be written from the measured report (Task 6 Step 3.4, Task 8 step 5), so `--measure` and the baseline record must name each file that fails formatting.
Cost if wrong: one extra report field.
### Old
````text
With `--measure` it runs `format`, `static`, `host-tests` and a firmware build against the tree `DIR`, applies no baseline (its `static` step uses the same mode-dependent invocation as a normal run, with no suppression entries), never stops at a failure, and writes `FILE`: per step the command, pass or fail, duration in seconds; for `static` the defect count and each defect's repository-relative file and message; for `host-tests` the name of every executable that failed to build and every failing test. It exits 0 when the report was written.

**C8. Baseline record** — `docs/dink/baseline/2026-12-windows.md` and, from Task 8, `docs/dink/baseline/2026-12-linux.md`. Each holds: the commit measured; the commands run; per step pass or fail and duration; the cppcheck defect count with each defect's repository-relative file and message; every host-test executable that failed to build; every failing test. The Windows file also holds the install commands with versions, the `pip freeze` of both Python environments, `pio pkg list -e metalio_eink4_plus`, whether any nested SDK submodule URL is relative, the line `check-flags-mode: replace` or `check-flags-mode: append`, the metadata field names, the prebuilt `boot_app0.bin` package folder with the path of the `package.json` that holds its version, one sample `ninja -t targets all` line for a host-test executable, and whether `test/` registers tests with `add_test` or `gtest_discover_tests`. `docs/dink/baseline/metadata-metalio_eink4_plus.json` is the output of `pio project metadata -e metalio_eink4_plus --json-output`.
````
### New
````text
With `--measure` it runs `format`, `static`, `host-tests` and a firmware build against the tree `DIR`, applies no baseline (its `static` step uses the same mode-dependent invocation as a normal run, with no suppression entries, and its `format` step removes no `format-file` entry), never stops at a failure, and writes `FILE`: per step the command, pass or fail, duration in seconds; for `format` every repository-relative file that clang-format reports a violation in, once each; for `static` the defect count and each defect's repository-relative file and message; for `host-tests` the name of every executable that failed to build and every failing test. It exits 0 when the report was written.

**C8. Baseline record** — `docs/dink/baseline/2026-12-windows.md` and, from Task 8, `docs/dink/baseline/2026-12-linux.md`. Each holds: the commit measured; the commands run; per step pass or fail and duration; every file that fails formatting; the cppcheck defect count with each defect's repository-relative file and message; every host-test executable that failed to build; every failing test. The Windows file also holds the install commands with versions, the `pip freeze` of both Python environments, `pio pkg list -e metalio_eink4_plus`, whether any nested SDK submodule URL is relative, the line `check-flags-mode: replace` or `check-flags-mode: append`, the metadata field names, the prebuilt `boot_app0.bin` package folder with the path of the `package.json` that holds its version, one sample `ninja -t targets all` line for a host-test executable, and whether `test/` registers tests with `add_test` or `gtest_discover_tests`. `docs/dink/baseline/metadata-metalio_eink4_plus.json` is the output of `pio project metadata -e metalio_eink4_plus --json-output`.
````

## A50 — Task 6
Reason: The output file can exist after a failed build, because a crash in the post-link `gtest_discover_tests` run fails the link edge but leaves the `.exe` on disk; CMake's `<name>_NOT_BUILT` test is the signal, and a failed build with no failed executable must not pass silently.
Cost if wrong: The owner reads `build-target` as compile-only; the fix is then one `test` entry instead of the `build-target` entry, with no code change.
### Old
````text
   - `host-tests`, in normal and `--measure` runs alike: export `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8` for every command of the step (three upstream Python tests fail only under code page 1252); configure `test/` into `build/test` with Ninja, passing `-DPython3_EXECUTABLE=<interpreter>`, where `<interpreter>` is what `python -c "import sys; print(sys.executable)"` prints with `\r` removed and every `\` turned into `/` (otherwise CMake picks the system Python 3.14 on Windows, outside the 3.13 pin); list the executables from `ninja -C build/test -t targets all`: every line `<output path>: <rule>` whose rule contains `EXECUTABLE_LINKER` and whose output path does not end in `.cmake` is one (the same rule also names each executable's generated `<name>_<hash>_tests.cmake` file, once by a relative and once by an absolute path), its output file is `build/test/<output path>` and its name is that path's basename without `.exe`, a name seen twice being one executable; build with `-k 0`; an executable whose output file is absent afterwards has failed, and the step fails unless every failed executable is a `build-target` entry for this platform. Read the tests from `ctest --show-only=json-v1`: a test belongs to the executable whose output file equals its `command[0]` (compared as normalised absolute paths), and a test named `<name>_NOT_BUILT` belongs to the executable `<name>`. Write the inventories to `build/dink/logs/targets.txt` (executable names) and `tests.txt` (test names); run CTest excluding, by exact name, the tests that belong to failed executables and the `test` entries for this platform.
````
### New
````text
   - `host-tests`, in normal and `--measure` runs alike: export `PYTHONUTF8=1` and `PYTHONIOENCODING=utf-8` for every command of the step (three upstream Python tests fail only under code page 1252); configure `test/` into `build/test` with Ninja, passing `-DPython3_EXECUTABLE=<interpreter>`, where `<interpreter>` is what `python -c "import sys; print(sys.executable)"` prints with `\r` removed and every `\` turned into `/` (otherwise CMake picks the system Python 3.14 on Windows, outside the 3.13 pin); list the executables from `ninja -C build/test -t targets all`: every line `<output path>: <rule>` whose rule contains `EXECUTABLE_LINKER` and whose output path does not end in `.cmake` is one (the same rule also names each executable's generated `<name>_<hash>_tests.cmake` file, once by a relative and once by an absolute path), its output file is `build/test/<output path>` and its name is that path's basename without `.exe`, a name seen twice being one executable; build with `-k 0`. Read the tests from `ctest --show-only=json-v1`: a test belongs to the executable whose output file equals its `command[0]` (compared as normalised absolute paths), and a test named `<name>_NOT_BUILT` belongs to the executable `<name>`. An executable has failed when its output file is absent after the build or the CTest list holds a test named `<name>_NOT_BUILT` for it (CMake registers that test when `gtest_discover_tests` left no test file, which a crash in the post-link discovery run causes while leaving the `.exe` on disk; on Windows upstream's `BookMetadataCacheTest` does this). The step fails when `cmake --build` exits non-zero and no executable has failed, and otherwise unless every failed executable is a `build-target` entry for this platform; `--measure` lists every failed executable, by either signal, under the executables that failed to build. Write the inventories to `build/dink/logs/targets.txt` (executable names) and `tests.txt` (test names); run CTest excluding, by exact name, the tests that belong to failed executables and the `test` entries for this platform.
````

## A51 — Task 6
Reason: The `_NOT_BUILT` signal, the non-zero-build guard and the report listing need a test that the existing absent-file test cannot give.
Cost if wrong: One more fixture variant in `test_check.py`.
### Old
````text
- `::test_unbuilt_executable_must_be_listed` (integration): the `cmake --build` stub exits 1 and removes `build/test/zip/beta_test`. Asserts exit 1 at `host-tests` with `beta_test` named in the log. With the entry `<platform> build-target beta_test` and its note, asserts the step passes and the `ctest` run's exclusion names `Zip.One` and not `Parser.One`; with that entry present but `alpha_test` also removed, asserts exit 1 with `alpha_test` named; fails today because the script does not exist.
````
### New
````text
- `::test_unbuilt_executable_must_be_listed` (integration): the `cmake --build` stub exits 1 and removes `build/test/zip/beta_test`. Asserts exit 1 at `host-tests` with `beta_test` named in the log. With the entry `<platform> build-target beta_test` and its note, asserts the step passes and the `ctest` run's exclusion names `Zip.One` and not `Parser.One`; with that entry present but `alpha_test` also removed, asserts exit 1 with `alpha_test` named; fails today because the script does not exist.
- `::test_discovery_crash_counts_as_unbuilt` (integration): the `cmake --build` stub exits 1 and leaves `build/test/zip/beta_test` in place, and the `ctest --show-only` stub lists `beta_test_NOT_BUILT` (whose `command[0]` is not an executable's path) instead of `Zip.One`. Asserts exit 1 at `host-tests` with `beta_test` named in the log. With the entry `<platform> build-target beta_test` and its note, asserts the step passes and the `ctest` run's exclusion names `beta_test_NOT_BUILT` and not `Parser.One`. With the same stubs, asserts `--measure --tree <a second temporary tree> --report <file>` lists `beta_test` under failed executables. With the build stub exiting 1, both executables left in place and the default `ctest` stub (no `_NOT_BUILT` test), asserts exit 1 at `host-tests`; fails today because the script does not exist.
````

## A52 — Task 6
Reason: A2 adds one test.
Cost if wrong: A wrong expected count.
### Old
````text
Expected: PASS, all suites (eighteen new tests in this task).
````
### New
````text
Expected: PASS, all suites (nineteen new tests in this task).
````
