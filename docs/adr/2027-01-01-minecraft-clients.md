# ADR: Minecraft clients

- **Date:** 2027-01-01
- **Status:** Proposed
- **Scope:** new `src/client/`, the sidebar, Home, the client page, app settings

## Context

Hopper should also launch the game, in the same light C++ and QML app. Servers and clients should stay separate in the interface while sharing the code described in [the shared instance ADR](2027-01-01-shared-game-instance.md).

## Decision

- **Interface:** a Servers / Clients switcher under Settings in the sidebar swaps Home and Favorites. The choice is remembered in `show_clients`. `InstanceControls.qml` picks the right manager, so cards, headers and settings cards are shared.
- **Folders:** each client has a folder in `clients/` with its `metadata.json`, mods, worlds and settings. Versions, libraries, assets and Java live once in `<app data>/minecraft` and can always be downloaded again.
- **Files:** nothing is bundled. `ClientInstaller` downloads from Mojang, checks sizes and SHA-1 on every launch, and needs no connection once everything is there. A failed or cancelled download leaves the client as it was, and Play continues it.
- **Java:** "Automatic" is the exact runtime Mojang names for the version, downloaded from Mojang. Old versions break on newer Java. Systems without one (Linux on ARM) use an installed Java of that exact version.
- **Loaders:** Fabric gives a launch profile. For Forge and NeoForge, Hopper reads the installer jar and runs its client steps itself, because the official installers expect Mojang's launcher. Supported from Minecraft 1.20.1. The installed loader version is saved with the client.
- **Process:** `ClientLauncher` prepares, signs in, starts and watches one client. Its output goes to `logs/launcher.log` with the player's token removed. Stop closes the window, which saves the world, and kills the game after 20 seconds. Closing Hopper leaves games open.
- **Play on a server:** creates a client with the server's version, loader and mods the first time, then launches it into the running server. Fabric mods marked server-only are left out. Plugin servers get a vanilla client.

## Consequences & Risks

- Forge and NeoForge installs run downloaded Java programs with the user's rights, as their own installers do. The installer is checked against the SHA-1 from the same host, so the trust is in that host. Paths from archives and profiles can't leave Hopper's folders, except in the arguments handed to those programs.
- A stalled transfer used to be reported as cancelled, which most callers ignored. It is now a failure that is retried. This also affects server downloads and the mod browser.
- Mods added to a server later aren't copied to its client.
- Minecraft 1.5 and older may have no sound, since those versions read sounds from the game folder.
- On Linux, Minecraft 1.12.2 and older crash at startup when `xrandr` isn't installed, in any launcher.
- Minecraft asks a new client about the narrator before it joins a server for the first time.
- Linux on ARM probably can't run the game: Mojang has no native libraries for it.

## Verification

`clientTests` covers profiles, downloads, Java, loaders, launch commands and the manager against a local web server and a stand-in for the game. `sidebar_clients` and `dashboardTests` cover the interface. `liveClients` is opt-in and starts real games of each loader; it passed on Linux. Windows and macOS need a hand test.
