# Hopper Code Review Guide

For reviewing pull requests, AI-generated diffs and whole-folder passes. Rules live in [`CONVENTIONS.md`](CONVENTIONS.md).

## 1. Modes

State the mode at the top of the report.

1. **Diff (default):** every changed line plus its callers. Existing problems outside the diff go under Follow-ups.
2. **Whole-folder:** a whole directory against every check below.

## 2. Checks

### A. Conventions
- [ ] No handwritten file over 400 lines without a justification
- [ ] C++ header and source split; `cmake/` file lists updated
- [ ] ADR for new modules, notable changes and dependencies; SBOM updated

### B. Correctness
- [ ] Matches the request; no stubs or placeholder returns
- [ ] Empty, malformed and huge inputs, encodings, and Windows/Linux/macOS path differences handled
- [ ] Errors reach the user or the log with enough context to act on

### C. Lifetime, threads and limits
- [ ] No use-after-free across queued calls, worker threads or `deleteLater`; `QPointer` where the target can go away
- [ ] Cancelling and quitting leave no threads, sockets, temp files or child processes behind
- [ ] Downloads, decompression, replies, logs and subprocesses have limits
- [ ] Nothing slow on the UI thread

### D. Security and data safety
Any finding here is at least a Warning.
- [ ] Deleting or overwriting stays inside the one server's folder, whatever the name or path contains
- [ ] Archive entries and pack manifests can't write outside their target or replace Hopper's own files
- [ ] Downloads are checked against a published hash; a missing hash is logged
- [ ] Remote text is shown as `Text.PlainText`, or sanitised first; links open only as http(s) or mailto
- [ ] The CurseForge key goes only to CurseForge and never into logs
- [ ] Changes to UPnP, launch arguments and subprocess calls get a close look

### E. Docs
- [ ] `README.md`, `tests/README.md` and `docs/` match the code
- [ ] Changes to settings or `metadata.json` still read files written by older versions

### F. Tests
- [ ] A bug fix has a test that fails before it and passes after
- [ ] Error and edge cases covered, not only the happy path
- [ ] No test skipped, weakened or deleted to hide a failure

### G. Maintainability
- [ ] No unused functions, imports, properties, files or stale comments
- [ ] Shared helpers reused; no unneeded dependency

### H. Build and release
- [ ] Builds without warnings with `-DHOPPER_WARNINGS_AS_ERRORS=ON`
- [ ] `installer/` scripts and `.github/workflows/release.yml` still match the project layout

## 3. Severity and verdict

- **Blocker:** bug, regression, data loss, security issue, broken build or test, or a **MUST** violation in the changed code.
- **Warning:** maintainability risk, weak coverage, edge-case gap. Fix it or defer it with a checkbox.
- **Nit:** style or small cleanup.

**PASS** has no Blockers and all required checks run. **PASS WITH WARNINGS** has open Warnings tracked as checkboxes. **CHANGES REQUIRED** has an open Blocker, or a required check that failed or was skipped without a reason.

## 4. Report

Write `docs/CODE_REVIEW_<YYYY-MM-DD>.md` with: mode, verdict, findings as checkboxes (`[B1]`, `[W1]`, `[N1]` with `path:line`, impact and fix), follow-ups, exact commands run with their results, and a hand-test plan. Move it to `docs/archive/` only when every box is ticked.
