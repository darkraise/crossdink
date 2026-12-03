# Upstream hooks

Crossdink is a fork of `crosspoint-reader/crosspoint-reader`, branch
`feat-metalio-eink4plus`. This file records the upstream commit the fork is
based on and every place where the fork touches an upstream file.
`python tools/dink/hooks-audit` checks the index against it.

## Base

```text
upstream: 11825be452eb9ec1eab789a0d138104d76d1966c
sdk: 4af0c3c11a47a49537c9d03564df2cc20235c7c0
pre-merge-main: ce2dd027e1a88fd07881bd1d75b30a2d4aad2d8b
```

## Additive roots

A file the fork adds must sit under one of these. Matching is by path
component: a root ending in `/` matches every path below that directory, `*`
matches inside one component only, and a root with neither matches that exact
path.

- `src/dink/`
- `lib/Dink*/`
- `test/dink/`
- `tools/dink/`
- `docs/dforge/`
- `docs/dink/`
- `docs/upstream-hooks.md`
- `.github/workflows/dink-*.yml`
- `.dforge/`

## Hooks

Upstream files the fork changes. Kind is `content` (same mode, other
content), `type` (the mode differs) or `deleted`.

| Path | Kind | Reason |
|---|---|---|
| `.gitattributes` | content | Adds the union merge rule for `docs/dforge/plans/completed.md`. |
| `CLAUDE.md` | type | Crossdink's own agent rules. |
| `.gitmodules` | content | Points the `freeink-sdk` submodule at the private fork `crossdink-freeink-sdk`. |

## Baseline notes

Failures that upstream itself has on the recorded base, one row per entry of
`tools/dink/baseline.txt`.

| Platform | Kind | Name | Failure |
|---|---|---|---|
| windows | format-file | `src/main.cpp` | Two clang-format 21 violations (lines 1144 and 1182 on the base). |
| windows | build-target | `BmpToBmpTest` | `std::filesystem::path::c_str()` is `const wchar_t*` on Windows where the test needs `const char*`. |
| windows | build-target | `BookMetadataCacheTest` | It links, then crashes (exit code 0xc0000374) in the post-link test discovery run, so CMake registers `BookMetadataCacheTest_NOT_BUILT`. |
| windows | build-target | `ChapterHtmlSlimParserTest` | The same `wchar_t` path conversion error. |
| windows | build-target | `GifBmpTest` | The same `wchar_t` path conversion error. |
| windows | build-target | `GifSupportTest` | The same `wchar_t` path conversion error. |
| windows | build-target | `KoreanLineBreakingTest` | The same `wchar_t` path conversion error. |
| windows | build-target | `TextBlockDisplayTest` | The same `wchar_t` path conversion error. |
| windows | test | `TrustedTimeTimezone` | `setenv` and `settimeofday` are not declared, and a narrowing error on `time_t`. |
| windows | test | `RemoteButtonInputIntegration` | `HalDisplay.h: No such file or directory`. |
| windows | test | `SideButtonOrientation` | `HalDisplay.h: No such file or directory`. |
| windows | test | `CssParserTest.FailedPromotionRestoresTheOnlyBackupCache` | `writer.saveToCache(true)` returns true where the test expects false. |
| windows | test | `PatchAnimatedGif` | `AssertionError` in `assertIn(PATCH.PALETTE_NEW, ...)`. |
| linux | format-file | `src/main.cpp` | The same clang-format 21 violations as on Windows. |
| linux | test | `RemoteButtonInputIntegration` | Fails on the untouched base in CI, as it does on Windows; the Linux log was not kept. |
| linux | test | `SideButtonOrientation` | Fails on the untouched base in CI, as it does on Windows; the Linux log was not kept. |

## Merge checklist

1. Fetch the SDK's upstream and push it to `crossdink-freeink-sdk`, so every
   commit the new upstream tip can pin exists there. If no branch holds the
   pinned commit (it may exist only on a pull-request ref), push it to the
   fork as `pinned/<source>`, as `pinned/upstream-pr-166` was.
2. Fetch upstream. If the update is not a fast-forward, reset the `upstream`
   mirror branch to the new tip; never merge into the mirror.
3. Merge the new tip into a `merge/upstream-<date>` branch, never directly
   into `main`.
4. Before pushing the merge branch, list the workflow files the new tip adds
   under `.github/workflows/`. If there are any: switch Actions off
   (`gh api -X PUT repos/<owner>/crossdink/actions/permissions -F enabled=false`);
   push the `upstream` mirror branch, which is the repository's default
   branch and so the branch whose files GitHub registers; list the workflows
   with `gh api repos/<owner>/crossdink/actions/workflows` and disable each
   new one with `gh workflow disable <file>`; then switch Actions on
   (`-F enabled=true`). If a new workflow cannot be listed or disabled while
   Actions is off, switch Actions on and disable it at once. Push the merge
   branch only when `gh workflow list --all` shows every upstream workflow
   disabled, and before any pull request exists.
5. Update the recorded base, re-run the baseline measurement on the new base
   and prune entries that now pass, run both gates, and merge into `main` only
   when both are green. A merge that has reached `main` is never reverted
   there; a bad merge is fixed forward.
