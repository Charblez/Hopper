# Code Review Report: Minecraft clients (2027-01-01)

- **Mode:** Diff, `00e603b` to the end of the client work
- **Verdict:** PASS WITH WARNINGS, pending a Windows build and a real sign-in
- **Decisions:** [shared instances](adr/2027-01-01-shared-game-instance.md), [clients](adr/2027-01-01-minecraft-clients.md), [sign-in](adr/2027-01-01-microsoft-sign-in.md)

## Fixed along the way

- A stalled download counted as cancelled, so server downloads, mod installs and sign-in could wait forever. It now fails and is retried.

## Findings

### Warnings
- [ ] **[W1]** Not seen past its graphics check: Minecraft 26.4.1, whose window needs a better graphics driver than the build machine has. 1.8.9 couldn't be downloaded there because its host was blocked.
- [ ] **[W2]** Sign-in can't be tried until Hopper has a Microsoft application ID that Mojang has approved.
- [ ] **[W3]** `src/client/ServerModsCopier.cpp`: mods added to a server after its client was created aren't copied. Suggested follow-up: offer to sync them on Play.

### Nits
- [ ] **[N1]** `src/client/LoaderInstallSteps.cpp`: reuses the server jar downloader, so failures are logged under SERVER.
- [ ] **[N2]** `src/client/ClientLauncher.cpp`: with Mojang's logging setup the game prints XML, so `launcher.log` is harder to read than `latest.log`.

## Conventions Checklist
- [x] No handwritten file over 400 lines
- [x] C++ header and source split, `cmake/` lists updated
- [x] ADRs, README and `tests/README.md` updated; SBOM lists QtKeychain
- [x] Tokens are only kept in the credential store, and are removed from logs
- [x] Paths from downloaded archives and profiles can't leave Hopper's folders

## Verification Run

Linux container, GCC, Qt 6.9.3, `-DHOPPER_BUILD_TESTS=ON -DHOPPER_WARNINGS_AS_ERRORS=ON`:
- `cmake --build`: PASS, no warnings
- `ctest -j3`: PASS, 13 of 13
- Screenshots drawn with OpenGL and looked at: Home and the sidebar in both modes, New client, every client tab, sign-in, and Play on a server
- `liveClients`, real downloads and real games on Linux: PASS for vanilla 1.21.4, 1.16.5 and 1.12.2, Fabric 1.21.4, NeoForge 1.21.1, Forge 1.21.4 and 1.20.1
- Fabric 1.21.4 launched straight into a real 1.21.4 server in offline mode: joined

NOT RUN: a Windows or macOS build, a real sign-in, mods in a real game, hiding to the tray.

## Manual Hand-Test Plan

Use a debug build and test folders for servers and clients (Settings), so real ones stay out of it.

- [ ] Build in Qt Creator with `HOPPER_BUILD_TESTS=ON` and run `ctest`: all pass. Configuring needs Git and a connection.
- [ ] Click Clients under Settings in the sidebar: Home and Favorites change. Restart Hopper: it opens on Clients.
- [ ] Create a vanilla client of the newest version: progress shows, then Ready.
- [ ] Click Sign in, choose the test player and a name, then Play: Minecraft opens with that name.
- [ ] Make a world, press Stop: the game closes and the world is still there on the next Play.
- [ ] Turn off the internet and press Play: the game starts.
- [ ] Do the same with 1.16.5, 1.12.2 and 1.8.9, which use other Java versions.
- [ ] Create Fabric, NeoForge (1.21.1) and Forge (1.20.1) clients, install a mod in each and check it is listed in the game.
- [ ] Install a Modrinth modpack on a Fabric client and play it.
- [ ] Create a server with `online-mode=false`, start it and press its Play button: Hopper offers a client, creates it and joins. Minecraft asks about the narrator first; press Continue.
- [ ] Quit Hopper while a game runs: the game stays open.
- [ ] Turn on "Hide Hopper while playing": the window goes to the tray and comes back when the game closes.
- [ ] Delete a client: its folder is gone, and other clients still start.
- [ ] Once the application ID is approved: configure with `-DHOPPER_MICROSOFT_CLIENT_ID=<id>`, sign in, join an `online-mode=true` server, restart Hopper (still signed in), sign out.
- [ ] Clean up: delete the test clients and servers, and set the folders back.
