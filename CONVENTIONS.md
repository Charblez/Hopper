# Coryll Engineering Conventions

Single source of truth for implementing, refactoring, and documenting code in Coryll. Contributors and AI agents **MUST** read this file before adding, changing, or refactoring code.

Companion documents (at repository root):
- [`SECURITY_AUDIT.md`](SECURITY_AUDIT.md) — security invariants, per-component cybersecurity rules, and audit workflow.
- [`CODE_REVIEW.md`](CODE_REVIEW.md) — diff and whole-folder code-check workflow, severity rubric, and checklist.
- [`docs/README.md`](docs/README.md) — how agents post checklist reports into `docs/` and archive them into `docs/archive/`.

Normative keywords: **MUST** (required; blocks merge), **SHOULD** (default unless justified in an ADR), **MAY** (optional).

---

## 1. Execution, Git Workflow & Verification Discipline (No Shortcuts)

1. **No shortcuts or corner-cutting.** Implement the real behavior end-to-end. **MUST NOT** leave silent stubs, fake fallbacks, disabled checks, swallowed errors, or weakened warnings/compiler flags to make a build or test pass.
2. **Branch from `main`, push when done, never push to `main`.**
   - Always operate on a feature/topic branch derived from `main` (e.g., `feat/...`, `fix/...`, `docs/...`, `refactor/...`).
   - **MUST NOT** commit directly to or push directly to `main`.
   - When finishing a task (after tests pass and changes are committed cleanly), push the working branch to `origin` (`git push -u origin <branch>` if no upstream exists, otherwise `git push`). Do not force-push shared branches unless explicitly instructed.
3. **Test yourself first.** Before finishing, run every relevant build, linter, type check, unit test, integration test, and image test available in the environment. Report exact commands, pass/fail outcomes, and anything that could **not** be executed (and why).
4. **Always return with a hand-test plan.** Every completed change **MUST** end with a concrete, step-by-step manual verification plan for the user covering:
   - prerequisites / setup commands,
   - exact actions to run (CLI commands, UI clicks, HTTP calls, or checks),
   - expected observable results (and failure cases where relevant),
   - cleanup steps to leave the machine clean.
5. **Stay scoped.** Do not silently refactor unrelated modules. Log pre-existing issues or backfill items in a report under [`docs/`](docs/README.md) instead.

---

## 2. Modularity, No Monofiles & Header Separation

1. **400-line monofile threshold.** Any handwritten source file exceeding **400 lines** **MUST** be flagged and split by responsibility (or explicitly justified in an ADR / review report). This applies across **all** languages, **including web/frontend files** (`.ts`, `.tsx`, `.js`, `.jsx`, `.css`, `.html`), C/C++, Go, Python, and shell/Make helpers.
   - Allowed exceptions (still keep readable): generated files, lockfiles, vendored code, pure fixture/data tables, and cohesive table-driven tests where splitting harms clarity.
2. **Header and implementation split (C / C++).**
   - Declarations **MUST** live in header files (`.hpp` / `.h`) and definitions in implementation files (`.cpp` / `.cc`).
   - Headers **MUST** use include guards (`#pragma once` or macro guards), include only what declarations require (prefer forward declarations where appropriate), and avoid non-inline function bodies (templates and small `constexpr`/`inline` helpers excepted).
   - Keep `CMakeLists.txt` source lists in sync when adding/moving files.
3. **Equivalent modularity in other languages.**
   - **Go:** package-scoped files grouped by concern under `cmd/` and `internal/`. Reuse shared packages (e.g., `node/settings`) instead of duplicating config/crypto logic.
   - **TypeScript / React:** separate types/contracts, API/data access, hooks/state, and UI components. Do not combine networking, state machines, formatting, and large JSX trees in one file.
   - **Python:** keep entrypoints thin; extract reusable logic into helper modules instead of growing a single script past 400 lines.
4. **Formatting & warnings.**
   - Follow component tool configs where present (`node/server/.clang-format`, `node/web/.oxlintrc.json`, `gofmt`).
   - C++ builds **MUST** stay warning-free with warnings as errors (`CORYLL_WARNINGS_AS_ERRORS=ON`).
   - npm/Vite builds **MUST** stay free of unexpected warnings; **MUST NOT** raise bundle/warning limits to hide regressions.

---

## 3. Root Folder Layout & Component Contract

A **root folder** is a top-level directory representing a standalone system designed to run either on a completely separate device or on loopback on the same device (currently `node/`, `admin/`, `gateway/`). Non-system asset/meta directories (`brand/`, `docs/`, `.github/`, `.claude/`, `.run/`) are exempt.

Every **new root folder** **MUST** contain:

```text
<system>/
  README.md     # concise index: purpose, dev quickstart, commands, links into docs/
  Makefile      # implements the shared target contract below
  docs/         # architecture, configuration, API/schema, dependencies, adr/
  ...           # modular source, tests, Dockerfile (when containerized)
```

### Makefile target contract
Adopt the target contract established in [`node/docs/CLEANUP.md`](node/docs/CLEANUP.md#L72-L85). `make help` **MUST** list available targets.

| Target | Required | Purpose |
| --- | --- | --- |
| `help` | MUST | List all targets with one-line descriptions |
| `build` | MUST | Build binaries / bundles cleanly |
| `test` | MUST | Run all tests, lint, formatting, and type checks for the system/part |
| `docs` | SHOULD (MUST if docs are generated) | Regenerate docs/config tables from source |
| `image` | MUST (if containerized) | Build the container image from the part's pinned multi-stage `Dockerfile` |
| `image-test` | MUST (if containerized) | Start image before dependencies, verify wait-with-reason, health, and behavior |
| `health` | MUST (for services) | Exit `0` when healthy, `1` when not |
| `clean` | MUST | Remove local build/test artifacts |
| `sbom` | MUST (for shippable parts) | Generate the CycloneDX 1.6 SBOM into `node/security/sbom/` |

Component-specific targets (e.g., `env`, `db`, `run`, `migrate`, `install`, `fuzz`, `dev`, `preview`, `audit`) are encouraged. Do **not** add `start.sh` or ad-hoc `scripts/` directories when a Make target or program subcommand fits.

### Existing backfill backlog
Known gaps from before these conventions are tracked for later backfill (do not silently ignore them; fix when explicitly refactoring that folder or when the user schedules backfill):
- `gateway/`: missing `Makefile` (placeholder for rebuild).
- `node/cli/`, `node/admin/`, `node/sandbox/`: missing `docs/`.
- `node/security/`: missing `Makefile` and `docs/`.
- `node/settings/`, `node/ci/`, `node/demo/`, `node/deploy/`: support/shared folders — add `Makefile`/`docs/` where applicable during backfill.

---

## 4. Documentation & ADRs (Change Reports)

Whenever a new root folder, section, module, or material behavioral change is introduced:

1. **Update component documentation (MUST).** Keep `<component>/README.md` and `<component>/docs/` current (architecture, configuration/env vars, API/schema, dependencies, modules). Prefer generating lists (settings, routes, tables, `.env.example`) from source so they cannot drift.
2. **Update cross-cutting docs when applicable (MUST).** Update `node/security/README.md`, root `Makefile`, and `.github/workflows/ci.yml` path filters/jobs when data flow, trust boundaries, dependencies, or components change.
3. **Write an ADR (MUST).** Record *why* a system, module, or notable change was added/changed using Architecture Decision Record format:
   - System-local change: `<root-folder>/docs/adr/YYYY-MM-DD-<slug>.md` (or `node/<part>/docs/adr/YYYY-MM-DD-<slug>.md`).
   - Cross-system / repo-wide change: `docs/adr/YYYY-MM-DD-<slug>.md`.
   - Keep ADRs short and factual using this template:

```markdown
# ADR: <Short Title>

- **Date:** YYYY-MM-DD
- **Status:** Proposed | Accepted | Superseded by <link>
- **Scope:** <root folder / module / files affected>

## Context
Why this system, feature, or change was needed.

## Decision
What was added, changed, or removed (and key alternatives rejected).

## Consequences & Risks
Security, operational, API/schema, dependency, or breaking-change impacts.

## Verification
Commands/tests run, results, and link to manual hand-test plan or `docs/` report.
```

4. **Remove dead code & stale references (MUST).** Delete obsolete code and remove/update dangling references in docs, Makefiles, and CI.

---

## 5. Software Bill of Materials (SBOM)

1. **Required format & location.** Every shippable system/component **MUST** have a CycloneDX 1.6 JSON SBOM under `node/security/sbom/`, generated offline by [`node/security/sbom.py`](node/security/sbom.py) (and invoked via `make sbom` where wired).
2. **Every-PR rule.** Every PR that adds, upgrades, removes, or changes a dependency, linked system library, base container image, or invoked child-process binary **MUST** update the affected SBOM(s) and dependency docs in the same PR.
   - If a component cannot be resolved completely (e.g., platform-specific `ldd`/`dpkg` metadata on a non-Linux dev machine), record what is known with an explicit note — never omit a dependency — and note the Linux/CI regeneration step in the report and hand-test plan.
3. **Required coverage.** Current `sbom.py` covers `server`, `web`, `harness`, `voice`, `cli`, `admin` (`node/admin`), and `desktop`. Coverage **MUST** also be extended to:
   - `admin/` (top-level `coryll_admin` control plane — distinct from `node/admin/`),
   - `gateway/` (once implemented),
   - `node/connect`,
   - `node/sandbox` (installed packages manifest + pinned base image digest),
   - `node/settings` (or explicitly folded into its Go consumers' SBOMs with note).
4. **Release scanning & pinning.** Pin exact versions/digests (release tags, `go.sum`, `package-lock.json`, `@sha256` base images). Wait ~2 weeks before adopting newly published dependency releases when feasible. Run `npm audit --audit-level=high` / `govulncheck` in CI; release images SHOULD also be scanned with `syft`, `grype`, or `trivy`.

---

## 6. Agent Findings & Report Workflow

When an AI agent audits, checks, or verifies work against `CONVENTIONS.md`:
- Post findings to repo-root `docs/CONVENTIONS_<YYYY-MM-DD>.md` (see [`docs/README.md`](docs/README.md)).
- Include a Markdown checkbox (`- [ ]`) for every finding, violation, TODO, and hand-test verification item.
- Move the file into `docs/archive/` **only** when every checkbox is `[x]`.

---

## 7. Quick Checklist (Pre-Hand-Off)

- [ ] No handwritten source file (including web files) exceeds 400 lines without explicit justification
- [ ] C/C++ code is cleanly split between header and implementation files
- [ ] New root folders include `README.md`, `Makefile` (contract targets), `docs/`, and SBOM coverage
- [ ] Component docs and cross-cutting docs updated; dead code and stale references removed
- [ ] ADR written explaining why the system/change was added or altered
- [ ] SBOM(s) updated in `node/security/sbom/` if any dependency, binary, or base image changed
- [ ] Operating on a branch derived from `main` (never `main`); changes committed and pushed to `origin/<branch>`
- [ ] All relevant builds/tests/linters run by the agent with exact results reported (no shortcuts)
- [ ] Concrete manual hand-test plan provided to the user
- [ ] Any open findings tracked as checkboxes in `docs/CONVENTIONS_<YYYY-MM-DD>.md`
