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

## 3. Boards
Command: `bash tools/dink/boards --approved`
Green: exit 0
Evidence: exit
Applies: changes under `src/dink/`, `lib/Dink*/`, `test/dink/`, `tools/dink/simulator/` or `docs/dink/boards/`, and a change of the `freeink-sdk` commit
Why: a screen or state changed after its board was approved must be seen by the owner before it merges
