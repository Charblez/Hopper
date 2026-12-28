# Hopper Engineering Conventions

Read this before adding, changing or refactoring code. Adapted from the Coryll conventions; what was left out and why is in [the ADR](docs/adr/2026-12-21-engineering-conventions.md).

Companions: [`CODE_REVIEW.md`](CODE_REVIEW.md) (review workflow and checklist), [`docs/README.md`](docs/README.md) (where reports and decisions go), [`tests/README.md`](tests/README.md) (running the tests).

**MUST** blocks a merge. **SHOULD** is the default unless an ADR says otherwise. **MAY** is optional.

---

## 1. Workflow

1. **No shortcuts.** Implement the real behaviour. **MUST NOT** leave silent stubs, fake fallbacks, swallowed errors, or weakened tests and warnings to make a build pass.
2. **Branch from `main`.** Use `feat/...`, `fix/...`, `docs/...` or `refactor/...`. **MUST NOT** commit or push directly to `main`. Push the branch when the task is done and tests pass.
3. **Test first, then hand over.** Run every relevant build and test. Report the exact commands, the results, and anything that could not be run and why.
4. **End with a hand-test plan:** setup, exact steps, expected results, cleanup.
5. **Stay scoped.** Put unrelated issues in a report under `docs/` instead of fixing them silently.

## 2. Modularity

1. **400 lines.** A handwritten source file (C++, QML, JS, CMake, scripts) over 400 lines **MUST** be split by responsibility or justified in an ADR or review report. Generated files, vendored files and pure data tables are exempt.
2. **C++ header and source split.** Declarations in `.h`, definitions in `.cpp`. Headers use `#pragma once`, include only what the declarations need, and contain no function bodies except templates and small `inline`/`constexpr` helpers.
3. **QML.** A page or tab arranges components; each card, form or view is its own file in `qml/widgets`. Components take explicit properties and signals and don't reach for ids in other files. Pure logic goes in a `.pragma library` JS file or in C++.
4. **File lists.** New C++ files go in `cmake/HopperSources.cmake`; QML, JS and icons go in `cmake/HopperQml.cmake`; test files go in `cmake/HopperTests.cmake`.
5. **Style.** Follow the templates in `src/core/_Formatting_*.txt`: file banner, section dividers, `arg_`/`argp_` parameters, `m_`/`mp_` members, `mf_` private functions, `ms_` private slots.
6. **Warnings.** Code **MUST** build without warnings. Check with `-DHOPPER_WARNINGS_AS_ERRORS=ON`. The tests fail on QML warnings.

## 3. Documentation and decisions

1. Keep `README.md`, `tests/README.md` and `docs/` in step with the code.
2. A new module, a notable behaviour change or a new dependency **MUST** come with an ADR in `docs/adr/YYYY-MM-DD-<slug>.md`: context, decision, consequences and risks, verification.
3. Remove dead code and stale references. QML calls C++ by name, so search `qml/` before deleting an invokable, property, role or signal.

## 4. Dependencies

1. A change to a linked library, bundled runtime or launched program **MUST** update [`sbom/hopper.cdx.json`](sbom/hopper.cdx.json) (CycloneDX 1.6) in the same pull request.
2. Pin exact versions in the release workflow. Avoid new dependencies when Qt already covers the need.

## 5. Before handing over

- [ ] No handwritten file over 400 lines without a justification
- [ ] C++ split between header and source; file lists in `cmake/` updated
- [ ] Builds without warnings and `ctest` passes; exact results reported
- [ ] Bug fixes have a regression test that fails without the fix
- [ ] Docs, ADR and SBOM updated where they apply; dead code removed
- [ ] On a branch, never `main`
- [ ] Hand-test plan included
- [ ] Open findings tracked as checkboxes in `docs/`
