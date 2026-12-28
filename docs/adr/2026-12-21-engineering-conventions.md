# ADR: Adopt engineering conventions and split the large files

- **Date:** 2026-12-21
- **Status:** Proposed
- **Scope:** whole repository

## Context

`CONVENTIONS.md` and `CODE_REVIEW.md` were written for Coryll, a multi-service web project. Hopper is a single Qt desktop app, so they needed adapting. Eighteen handwritten files were over 400 lines, the largest being `ModManager.cpp` (1930), `ServerModsTab.qml` (1696) and `ServerInfoTab.qml` (1231).

## Decision

Adopt the rules in Hopper terms and apply them everywhere in one pass:

- Files over 400 lines are split by responsibility. `ModManager`, `ModBrowserModel` and `ServerManager` stay as the QML-facing classes and delegate to smaller ones. Tabs arrange card and view components.
- `CMakeLists.txt` keeps the app target; source lists, tests, warnings and Windows resources live in `cmake/`.
- `HOPPER_WARNINGS_AS_ERRORS` is available but off by default, so a new compiler can't break a release build.
- Bugs found on the way are fixed where the fix was small and certain. The rest are in [the review report](../CODE_REVIEW_2026-12-21.md).

Left out, because Hopper has nothing for them to apply to: Makefile targets, Docker images, service health checks, Go, TypeScript and Python rules, the zero-egress rule (Hopper has to download servers and mods), `.env` files, and the separate `SECURITY_AUDIT.md`, which was referenced but not supplied. Hopper's security checks are section D of `CODE_REVIEW.md`.

### Accepted exception

`installer/build-windows.ps1` (498 lines) stays whole. It is one linear script that runs only when cutting a release, and a split couldn't be tested outside a Windows release run.

## Consequences & Risks

- Many files moved, so `git blame` needs `-C`. Open branches will conflict.
- Server names of `.`, `..`, only blanks, or ending in a dot are now rejected.
- HTML in mod names shows literally, mod pages load only http(s) images, and their links open only as http(s) or mailto.
- Unused networking code (`NetworkBatch`, `sendData`, the rate limiter) is gone; it is in history before this change.
- Settings, themes and `metadata.json` keep their formats.

## Verification

See [the review report](../CODE_REVIEW_2026-12-21.md).
