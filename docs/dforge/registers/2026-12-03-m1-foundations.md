# M1 Foundations and design

**Source:** roadmap
**Covers:** docs/dforge/specs/2026-12-03-crossdink-design.md

| # | Item | Assigned | Acceptance | State | Note |
|---|---|---|---|---|---|
| 1 | E1 UI design system, simulator and state boards | docs/dforge/specs/2026-12-04-e1-ui-design-system-design.md | R1, R2, R3 | doing | - |
| 2 | E2 Fork, build and gates | docs/dforge/specs/2026-12-03-e2-fork-build-gates-design.md | R4, R5, R6, R7 | doing | - |
| 3 | E3 Safe flashing and device baseline | E3 Safe flashing and device baseline | R8, R9, R10, R11 | open | E3 spec must cover, from the 2026-12-03 three-model consultation: dump the full vendor flash before the first write; prove download-mode recovery; flash bootloader and application as a matched pair (SDK notes record a slowdown from a mismatched bootloader); vendor boots DIO while this build is QIO; check that a battery-only boot does not stall on CROSSPOINT_WAIT_FOR_USB_SERIAL; about 200 KB headroom per app slot |
