# Crossdink

Crossdink is the owner's firmware for one device, the Metalio E-Ink 4 Plus
e-reader. It is a private fork of `crosspoint-reader/crosspoint-reader`, branch
`feat-metalio-eink4plus`, kept mergeable with upstream: upstream's code stays
as it is and Crossdink's own work is added beside it. It is a reader first, so
the interface is designed before features are built.

## Where things are

- Product spec: `docs/dforge/specs/2026-12-03-crossdink-design.md`
- Roadmap: `docs/dforge/roadmaps/crossdink.md`
- Gates: `docs/dforge/gates.md`
- Developer guide: `docs/dink/development.md`
- Upstream record: `docs/upstream-hooks.md`

## The additive rule

Everything Crossdink adds goes under an additive root: `src/dink/`,
`lib/Dink*/`, `test/dink/`, `tools/dink/`, `docs/dforge/`, `docs/dink/`,
`docs/upstream-hooks.md`, `.github/workflows/dink-*.yml` and `.dforge/`.
Upstream files are not edited, and never to make a check pass. A failure
upstream itself has is recorded in `tools/dink/baseline.txt` with a note.

An upstream file the fork must change is a hook. The hooks today:

- `.gitattributes` (content)
- `CLAUDE.md` (type: a regular file where upstream has a symbolic link)
- `.gitmodules` (content)

`docs/upstream-hooks.md` is the authoritative record. A new hook is listed
there and here, and `python tools/dink/hooks-audit` fails until it is.

## Commands

Run them from Git Bash on Windows, not PowerShell.

- `bash tools/dink/setup` installs and verifies the pinned toolchain
  (`--check` verifies only).
- `bash tools/dink/build` builds the Plus firmware into
  `build/dink/firmware/`.
- `bash tools/dink/check` runs the tool check, formatting, static analysis,
  host tests, the upstream audit and the script tests.

## Upstream's agent rules

`AGENTS.md` and `.agents/rules/` are upstream's. Read them as technical
reference for the hardware, memory limits and coding conventions. Their
process rules do not apply here: human ownership, firmware-handoff,
git-workflow and the `develop` target branch.

## The device

Never flash, erase or write to the device outside the procedure E3 defines.
No script under `tools/dink/` uploads anything.
