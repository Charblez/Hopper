# Coryll Code Review & Check Guide

Checklist and workflow for reviewing pull requests, AI-generated diffs, and whole-folder refactoring passes in Coryll.

Companion documents:
- [`CONVENTIONS.md`](CONVENTIONS.md) — modularity, 400-line rule, header separation, root folder contract, ADRs, SBOM, no-shortcuts discipline.
- [`SECURITY_AUDIT.md`](SECURITY_AUDIT.md) — zero-egress invariant, per-component cybersecurity rules, and escalation workflow.
- [`docs/README.md`](docs/README.md) — checklist report format (`docs/CODE_REVIEW_<YYYY-MM-DD>.md`) and archive rule.

---

## 1. Review Scope Modes

State which mode you are running at the top of the report:

1. **Diff mode (default for PRs / single tasks):** Inspect every changed/added/deleted line and its immediate callers/contracts. Put unrelated pre-existing issues in a separate **Follow-ups / Tech Debt** checklist section rather than conflating them with PR blockers.
2. **Whole-folder mode (refactoring / cleanup passes):** Inspect an entire root folder or `node/<part>/` against every check below, plus [`CONVENTIONS.md`](CONVENTIONS.md) and [`node/docs/CLEANUP.md`](node/docs/CLEANUP.md).

---

## 2. Mandatory Check Categories

### A. Conventions Compliance ([`CONVENTIONS.md`](CONVENTIONS.md))
- [ ] **Modularity / no monofiles:** Flag every handwritten source file **> 400 lines** (including web/frontend `.ts`, `.tsx`, `.js`, `.jsx`, `.css`, `.html`) unless explicitly justified as an exception.
- [ ] **Header/implementation split:** C/C++ declarations in `.hpp`/`.h`, definitions in `.cpp`/`.cc`, clean include guards, minimal includes, `CMakeLists.txt` updated.
- [ ] **Root folder contract:** New root folders include `README.md`, `Makefile` (`help`, `build`, `test`, `docs`, `image`, `image-test`, `health`, `clean`, `sbom` as applicable), `docs/`, and SBOM coverage.
- [ ] **ADR / rationale:** New systems, sections, or notable changes include an ADR explaining *why*, alternatives, impacts, and verification.
- [ ] **SBOM:** Any dependency, linked library, child-process binary, or base image change updates `node/security/sbom/` (or flags missing coverage).

### B. Correctness & Edge Cases
- [ ] Logic matches stated requirements; no silent stubs, placeholder returns, or mock fallbacks.
- [ ] Null/empty/malformed inputs, integer overflow/bounds, off-by-one, encoding, and Windows/Linux path differences handled explicitly.
- [ ] Errors are propagated with actionable context — never swallowed silently.
- [ ] Wait-with-reason behavior preserved (`waiting for <dependency> at <address>: <why>` every ~10 s; permanent errors like wrong passwords fail immediately).

### C. Concurrency, Cancellation & Resource Limits
- [ ] Thread/goroutine/coroutine safety (check locks, shared state, lifetime/use-after-free, `go test -race`).
- [ ] Context/request cancellation and clean shutdown without leaked goroutines, threads, sockets, temp files, or child processes.
- [ ] Bounded memory, decompression, request body, queue, open-file, and subprocess timeout limits.

### D. Security Handoff Triggers
Escalate immediately to [`SECURITY_AUDIT.md`](SECURITY_AUDIT.md) (and log a security checklist item) whenever a change touches:
- any outbound network call, URL/host parsing, DNS, redirect, proxy, or STUN/TURN config (**egress invariant**),
- auth, sessions, MFA/WebAuthn, tokens, keys, TLS, `X-Forwarded-For`, or secret loading,
- RBAC, clearances, compartments, releasability, two-person rule, revocation, or audit logging,
- HTML/Markdown/SVG rendering, CSP, Electron IPC/fuses, subprocess execution, archive/PDF parsing, or sandbox/seccomp/Podman flags,
- dependencies, Dockerfiles, or SBOMs.

### E. API, Schema, Config & Docs Drift
- [ ] Component `README.md`, `docs/`, API/schema docs, and `.env.example` match actual code (regenerate with `make docs` where available).
- [ ] Breaking changes to HTTP routes, CLI flags, env vars, or DB migrations are documented and backward-compatible or explicitly called out.
- [ ] Cross-cutting docs (`node/security/README.md`, root `Makefile`) reflect structural changes.

### F. Test Quality
- [ ] Bug fixes include regression tests that **fail before the fix and pass after**.
- [ ] Tests assert meaningful behavior and edge/error cases, not just happy paths or mocks of the unit under test.
- [ ] Integration paths (real DB, real binary, real container/fake upstream) run where relevant.
- [ ] No skipped/weakened/deleted tests used to hide failures.

### G. Dead Code, Duplication & Maintainability
- [ ] Unused functions, imports, types, flags, env vars, files, and stale comments/doc links removed.
- [ ] Shared helpers reused (e.g., `node/settings`, `coryll_core`, `coryll_totp`, `coryll_ldap`) instead of copy-pasted logic.
- [ ] No unnecessary new dependencies; formatting/lint configs respected (no raised warning limits).

### H. CI, Container & Build Parity
- [ ] `Makefile` targets run cleanly with no warnings (`-Werror` for C++, zero npm/Vite warnings).
- [ ] `.github/workflows/ci.yml` path filters, jobs, and image tests updated when files move or new parts are added.
- [ ] `Dockerfile` stays multi-stage, pinned, non-root, with `HEALTHCHECK` and `NAME_FILE` secret support.

---

## 3. Severity & Verdict Rubric

### Severity levels
- **Blocker** — Correctness bug, regression, data-loss risk, unapproved shortcut/stub, security issue, broken test/build, missing required ADR/SBOM/docs, or `CONVENTIONS.md` **MUST** violation in changed scope. Prevents merge.
- **Warning** — Maintainability risk, > 400-line file needing a split plan, weak test coverage, edge-case gap, minor doc drift, or missing non-blocking target. Should be fixed or explicitly deferred with a checkbox.
- **Nit** — Style, naming, clarity, or small cleanup suggestion. Non-blocking.

### Verdict rule
- **PASS** — Zero **Blockers**, required verification passed (or explicit environmental blockers noted), hand-test plan provided.
- **PASS WITH WARNINGS** — Zero **Blockers**; open **Warnings** tracked as checkboxes for follow-up.
- **CHANGES REQUIRED** — One or more **Blockers** remain open (or required checks failed / were skipped without justification).

---

## 4. Required Output & Report File

Post the review to repo-root `docs/CODE_REVIEW_<YYYY-MM-DD>.md` (see [`docs/README.md`](docs/README.md)) using this structure:

```markdown
# Code Review Report — <Scope> (YYYY-MM-DD)

- **Mode:** Diff (`<branch/range>`) | Whole-folder (`<path>`)
- **Verdict:** PASS | PASS WITH WARNINGS | CHANGES REQUIRED
- **Security Escalation:** None | See `docs/SECURITY_AUDIT_<YYYY-MM-DD>.md`

## Findings (Checklist)

### Blockers
- [ ] **[B1]** `path/to/file:line` — Issue, impact, and concrete fix.

### Warnings
- [ ] **[W1]** `path/to/file:line` — Issue and recommendation.

### Nits
- [ ] **[N1]** `path/to/file:line` — Suggestion.

### Follow-ups / Tech Debt (Outside Diff)
- [ ] **[T1]** `path/to/file:line` — Pre-existing issue (e.g., backfill item or >400-line legacy file).

## Conventions Checklist
- [x] / [ ] No handwritten files > 400 lines (list any flagged files)
- [x] / [ ] C/C++ header/implementation split
- [x] / [ ] Root folder `README.md` / `Makefile` / `docs/` contract
- [x] / [ ] Docs & generated lists updated; dead code removed
- [x] / [ ] ADR added/updated
- [x] / [ ] SBOM updated
- [x] / [ ] CI / Dockerfile parity checked

## Verification Run
- Command: `<exact command>` — PASS | FAIL | NOT RUN (`<reason>`)

## Manual Hand-Test Plan
- [ ] Step 1 — command/action and expected result
- [ ] Step 2 — cleanup command and expected state
```

Move the report to `docs/archive/` **only** after every checkbox (`- [ ]`) in the file is checked (`[x]`).
