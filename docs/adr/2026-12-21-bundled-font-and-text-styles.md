# ADR: Bundle Inter and use five text styles

- **Date:** 2026-12-21
- **Status:** Proposed
- **Scope:** every QML file, `ThemeManager`, startup

## Context

The default theme names Inter, but Hopper never shipped it, so computers without it fell back to a system font. QML files also chose their own sizes: sixteen different ones, with mixed weights.

## Decision

- Embed Inter 4.1 Regular, Medium and SemiBold with its licence (SIL OFL 1.1). `BundledFonts::install()` registers them before the first page loads.
- `ThemeManager` offers the only text styles: `titleFont` (24 SemiBold), `headingFont` (18 SemiBold), `subheadingFont` (15 SemiBold), `bodyFont` (13 Medium), `captionFont` (12 Regular), plus `consoleFont` for the console and logs.
- The styles follow the theme's font family but are not theme file keys, because a theme file missing a key is rejected and existing custom themes would stop loading.
- Three files keep their own sizes: the loading page (it runs before the theme exists), the MOTD preview (it imitates Minecraft) and server icon initials (they scale with the icon).

## Consequences & Risks

- The executable grows by about 1.2 MB.
- A custom theme naming another font still works if that font is installed.
- Addresses and ports are no longer monospace.

## Verification

`StyleTests` checks that the three weights load from the executable and that no other QML file sets its own font size, weight or family.
