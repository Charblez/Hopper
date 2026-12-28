# ADR: One page layout, one save bar

- **Date:** 2026-12-21
- **Status:** Proposed
- **Scope:** Home, Settings, the server dashboard and the New Server popup

## Context

Search fields sat above, inside or beside cards depending on the page, with different heights and columns. General, Properties and each Settings tab had its own save controls that looked and behaved differently, and leaving a page silently threw edits away. General and Properties each held their own copy of `server.properties`, so saving one made the other report an outside change. The New Server popup put seven flavors in one row and typed memory in as text.

## Decision

- **Layout.** `PageToolbar` (search, result count, actions) sits on the page above its content everywhere. `PageColumn` is the centred 1040px column of the dashboard and Settings; Home stays full width. `PageTabBar` is the tab row of both. Settings are grouped in cards.
- **Saving.** A page declares one `UnsavedEdits` listing its editors. An editor is any object with `changes` (names), `valid`, `problem`, `save()` and `revert()`. One `SaveBar` per page appears while something is unsaved, names it, and saves or discards everything. An edit that fails to save stays, and the bar says why.
- **Leaving.** `SideBar`, closing the window and the tray's Quit go through `UnsavedChangesPopup`, which offers Save, Discard and Cancel. Opening the server that is already open does nothing. Deleting a server skips the prompt.
- **One properties model.** `ServerDashboardPage` owns the only `ServerPropertiesModel`; General and Properties both edit it.
- **New Server.** Type (Vanilla, Plugins, Mods) then flavor. Memory uses the same slider as the dashboard and Settings, ending at the computer's installed memory (`SystemMemory`). It opens from an Advanced row together with the Java runtime and JVM arguments, since the defaults suit most servers.

Actions that were instant stay instant: favorite, icon, start and stop, mods and port forwarding.

## Consequences & Risks

- An invalid value on one Settings tab blocks saving the others until it is fixed or discarded. The bar names the problem.
- Memory above what is installed can still be typed in and shows a warning, since the limit is a guide.
- `SystemMemory` has separate code for Windows, macOS and Linux; only Linux runs in the automated tests here.
- A new dashboard tab with editable values must add itself to the page's `UnsavedEdits`.

## Verification

`DashboardTabsTests` covers the shared edits, save and discard across tabs. `SideBarTests` covers the prompt from the sidebar and from closing the window. `SettingsPageTests` covers failed saves. `NewServerPopupTests` covers the grouping, validation and fit at 960×720. The tray's Quit needs a hand test.
