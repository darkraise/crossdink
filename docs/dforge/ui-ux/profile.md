# UI profile

**Platform:** embedded e-paper firmware (Metalio E-Ink 4 Plus), 16-level grayscale, no animation, no scrolling
**Harness:** the host simulator: `bash tools/dink/sim <board>` shows the real views in a window, and `bash tools/dink/boards` renders every state to PNG with a gallery at `build/dink/boards/index.html`; the device itself for final proof
**UI test runner:** `bash tools/dink/boards --check` (the committed board images against a fresh render); the view tests under `test/dink/` run in the `host-tests` step of `bash tools/dink/check`
**UI paths:** `src/dink/*` `lib/Dink*/*`
**Design system:** Crossdink tokens and components on FreeInkUI, token file `src/dink/ui/DinkTokens.h`, described in `docs/dink/design-system.md`
**Viewports:** 684x1216 portrait (all screens), 1216x684 landscape (reading page only)
**Themes:** light, night
**Users:** one owner reading English and Vietnamese EPUB and TXT, one-handed, switching between touch and keys
**Voice:** plain, sentence case, verbs on buttons, English and Vietnamese
**Screenshots:** local

## Decisions

- 2026-12-03 — Touch and keys are equal: every action works by either alone (owner).
- 2026-12-03 — UI chrome is 1-bit black and white; gray is reserved for covers, images and reader text.
- 2026-12-03 — Lists page, never scroll; no animation.
- 2026-12-03 — Only Delete book asks for confirmation; other changes use an Undo toast.
- 2026-12-03 — Epic order: E2 (fork, build, gates) runs before E1, because E1's simulator needs the fork's FreeInkUI and renderer code (owner chose "Do E2 first").
- 2026-12-03 — E1 opens with a visual direction round: Home rendered at 684x1216 in two or three looks, as e-ink-like images in 16 grays rather than ASCII wireframes, and the owner picks one before the component set is locked (owner: "pick from 2-3 looks, but can you create a eink-like visual instead of ASCII wireframes?").
- 2026-12-03 — State boards are reviewed as an HTML gallery, one screen at a time as each is ready (owner chose "HTML gallery, screen by screen").
- 2026-12-03 — State boards are binding: they must show the actual UI rendered from the real components, the implementation must strictly follow them, and the owner reviews every board before its screen is built (owner: "the state boards must show the actual UI that will be implemented, and the implementation after that must strictly follow the UI boards. I will review the UI boards").
- 2026-12-04 — Look: rounded — "1. Make the component design rounded, lean to shadcn/ui but flat 2. Use font bitter for UI, anti-alias for smoothness. The rounded path on UI still look tearing/jagging." and, on seeing it rendered, "approve, let continue" (owner, 2026-12-04). Rounded flat components with 16 px corners and 2 px strokes, the hero in an outlined card, the tabs in one outlined track with the current tab a filled pill, Bitter at weights 400 and 600 for the interface.
- 2026-12-04 — UI chrome is anti-aliased: interface text and rounded corners keep the gray of their edges. This replaces the 1-bit chrome decision of 2026-12-03. The owner asked for it ("anti-alias for smoothness") and approved it after being told that it adds a 16-level pass after the fast frame on every screen, about 0.4 s on the stock firmware, and that it is the costliest part of the look to reverse (owner: "approve, let continue").
