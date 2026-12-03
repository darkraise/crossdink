# Toolchain archive

A copy of the pinned toolchain, kept outside the repository so the Plus
firmware can still be built when a download source disappears. It was written
by `bash tools/dink/archive-toolchain D:/Archives/crossdink`.

- Folder: `D:/Archives/crossdink/crossdink-toolchain-2026-12-03`
- Size: 6.3 GB
- Date: 2026-12-03
- Platform: `61.04.00-RC1`

## Inventory

| Part | Count | Where |
|---|---|---|
| Platform folder | 1 (`espressif32`) | `platforms/` |
| Platform packages | 6 | `packages/` |
| Wheels for the project `.venv` | 49 | `wheels/venv/` |
| Wheels for PlatformIO's own environment | 48 | `wheels/penv/` |

`toolchain.json` holds the `platform` and `tools` values of the build manifest
the archive was taken beside. `wheels/venv-requirements.txt` and
`wheels/penv-requirements.txt` are the lines the wheels were collected from.

## Not in the archive

The script copies the packages that `tools/dink/platform-packages.txt` lists
under the names `framework-`, `tool-`, `toolchain-` and `contrib-`. Three
folders of PlatformIO's package store are not listed there and were not
copied: `tool-scons`, `tool-esp_install` and `tool-esptoolpy`. The last is
covered as the `esptool` wheel in `wheels/penv/`, built from that folder.
