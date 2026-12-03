# E2 Fork, build and gates

**Source:** product spec section 9, requirements R4 to R7 (roadmap epic E2)
**Covers:** docs/dforge/specs/2026-12-03-e2-fork-build-gates-design.md

| # | Item | Assigned | Acceptance | State | Note |
|---|---|---|---|---|---|
| 1 | R4. The repository is a fork of the chosen CrossPoint branch with upstream and main branches, the SDK fork as submodule, and the additive-folder rule documented. | docs/dforge/plans/2026-12-03-e2-fork-build-gates.md | A1, A2, A3, A4, A14, A15 | doing | - |
| 2 | R5. A clean checkout builds the Plus firmware, bootloader included, with one documented command on Windows. | docs/dforge/plans/2026-12-03-e2-fork-build-gates.md | A5, A6, A7, A11, A15, A16 | doing | - |
| 3 | R6. Host tests and static checks run with one command and in continuous integration. | docs/dforge/plans/2026-12-03-e2-fork-build-gates.md | A8, A9, A10, A12 | doing | - |
| 4 | R7. gates.md declares the gates every later change must pass. | docs/dforge/plans/2026-12-03-e2-fork-build-gates.md | A13 | doing | - |
| 5 | A17: A push to main and a manual dispatch each run dink-ci with the check and build jobs green. | - | - | deferred | Q: proven when the programme branch feat/crossdink is merged to main; owner chose the draft pull request for E2 on 2026-12-03 |
| 6 | Delta against spec 3.5: tools/dink/baseline.txt has a fourth entry kind, format-file <repository-relative path>, which removes that one upstream file from the format step of check on its platform. | docs/dforge/plans/2026-12-03-e2-fork-build-gates.md | A10 | done | Ruling 2026-12-03 (blocked-plan-6, amendments A48 and A49): upstream src/main.cpp fails clang-format 21 on the recorded base and the fork never edits upstream files; spec 3.5 names three kinds |
