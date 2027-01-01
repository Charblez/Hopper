# ADR: One base for servers and clients

- **Date:** 2027-01-01
- **Status:** Proposed
- **Scope:** new `src/instance/`, `src/server/Server`, `src/mods/`, `src/files/`, `src/logs/`, the tabs that use them

## Context

Hopper is going to run Minecraft clients as well as servers. Both are a folder with a name, icon, Minecraft version, loader and Java settings, and both need the mod browser, file shortcuts, log viewer, search, sorting and favorites. All of those took a `Server`.

## Decision

- `GameInstance` holds what both have in common. `Server` derives from it and keeps its status, players and `serverDir`, so server code is unchanged. Each type reports `isClient` and `busy`.
- The list model, sort and filter proxy, mod manager, file locations and log files take a `GameInstance`. Their names lost the "Server" prefix, as did the Mods and Files tabs.
- The mod browser's "Server-side" filter became `sideOnly` and follows the instance: client-side for clients.
- Modpack installs skip the files made only for the other side and apply `client-overrides` or `server-overrides`. CurseForge resource packs and shaders are installed for clients and still skipped for servers.

## Consequences & Risks

- Nothing changes for servers apart from the wording of a few messages.
- `GameInstanceListModel` owns its instances by value instead of through a list allocated by the caller.

## Verification

The existing tests pass. Client behaviour is covered by the client tests.
