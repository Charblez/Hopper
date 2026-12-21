# Code Review Report: Hopper (2026-12-21)

- **Mode:** Whole-folder (`src/`, `qml/`, `tests/`, `cmake/`)
- **Verdict:** PASS WITH WARNINGS, pending a Windows build
- **Baseline:** `e43eaf9`

## Fixed in this pass

Data loss and crashes:
- Creating "a b" while `a_b` existed left a broken entry pointing at `a_b`; deleting that entry deleted the other server. Names like `..` had the same effect on the servers folder or its parent. Confirmed on the old code for the `a b` case.
- Deleting a server while it was being created used freed memory.
- Settings, themes and server metadata were truncated before writing, so a crash could lose them. Writes are now atomic.
- A full disk during a download could be reported as success.
- Deleting a server whose process survived being killed is now refused.

Behaviour:
- A server's created date was lost on restart.
- A world with accented characters in its name marked the server Broken.
- The first run could hang when its "Done" line arrived in two pieces.
- Background threads for Java checks and UPnP could outlive their owners.

Security:
- Links on mod pages could open `file:` and other schemes; images could reach network shares.
- Mod names and messages could contain markup that was rendered.
- On Linux, a modpack could overwrite Hopper's `metadata.json`. Archives larger than the free disk space are refused.

## Findings

### Warnings
- [ ] **[W1]** `src/flavor/MavenInstallerJarDownloader_Base.cpp:66`, `src/spigot/SpigotJarDownloader.cpp:37`, `src/fabric/FabricJarDownloader.cpp:83`: Forge, NeoForge, BuildTools and Fabric downloads aren't checked against a checksum. `FlavorJarDownloader_Base.cpp:117` silently accepts a missing one.
- [ ] **[W2]** `src/network/NetworkAccessManager.cpp:35`: redirects may forward the CurseForge key to another host. Not tested; check and strip the header if so.
- [ ] **[W3]** `src/core/SettingsManager.cpp:97`: a settings file that fails to load is replaced with defaults, losing the API key. Keep a backup.
- [ ] **[W4]** `src/mods/ModSidecar.cpp`: an unreadable mod list reads as empty and the next write replaces it.
- [ ] **[W5]** `src/mods/ModpackManifest.cpp:78`: packs may download from any host, including plain http. Consider https only and a host list.
- [ ] **[W6]** `src/mods/ModFileDownloader.cpp:40`, `src/network/NetworkTicket.cpp:84`: no size limit on downloads or in-memory replies. `src/mods/ZipArchive.cpp:140` allows anything smaller than the free disk space.
- [ ] **[W7]** `src/mods/ModpackFiles.cpp`: on Windows, names such as `metadata.json.` may get past the protected-file check.
- [ ] **[W8]** `src/mods/ModInstaller_Modpack.cpp:40,254`: a server started during a modpack install can have files changed under it.
- [ ] **[W9]** `src/server/ServerFileActions.cpp` `resetWorld`: leaves Paper and Spigot's separate Nether and End folders, and would delete any subfolder that `level-name` names, such as `plugins`.
- [ ] **[W10]** `src/server/ServerProcessController.cpp:80`, `src/network/UpnpHandler.cpp:20`: quitting can block the window for many seconds.
- [ ] **[W11]** `src/flavor/FlavorJarDownloader_Base.cpp:200`, `src/server/ServerFilesGenerator.cpp:50`: installers and the first run have no timeout. Quitting mid-creation leaves a partial folder that blocks the name.
- [ ] **[W12]** `src/server/ServerProcessHandler.cpp:195`: any process error, including a failed write, marks a running server as crashed.
- [ ] **[W13]** `qml/widgets/mods/ModInstaller.qml:52`: a failed mod download still shows as installed until the browser is reopened.
- [ ] **[W14]** `src/network/UpnpDiscovery.cpp:134,169`: any device on the LAN can point Hopper at an arbitrary URL during UPnP discovery.
- [ ] **[W15]** `src/network/NetworkTicket.cpp:112`: a server can ask for a retry delay of days.
- [ ] **[W16]** `src/logs/LogFileReader.cpp:33`: compressed logs are read on the UI thread.
- [ ] **[W17]** `src/server/ServerListProxyModel.cpp:227`: reads persistent indexes before `layoutAboutToBeChanged`.
- [ ] **[W18]** `src/core/JsonSettingsHandler.cpp:64`: the CurseForge key is stored in plain text.
- [ ] **[W19]** `src/theme/JsonThemeHandler.cpp:36`: themes with capitals in the file name don't load on Linux.
- [ ] **[W20]** Update checks, metadata matching and CurseForge installs have no automated tests, and the mod page sanitiser has none either.

### Nits
- [ ] **[N1]** `src/mods/ModInstaller.cpp:256`: updating a disabled mod enables it.
- [ ] **[N2]** `src/server/ServerManager.cpp`: a UPnP rule stays on the router after its server is deleted.
- [ ] **[N3]** `src/properties/ServerPropertiesFile.cpp:102`: Latin-1 files are misread as UTF-8.
- [ ] **[N4]** `src/mods/ModpackFiles.cpp:42`: the old file is removed before the new one is moved in.
- [ ] **[N5]** `qml/widgets/ServerShareAddress.qml:29`: a failed address copy gives no feedback.
- [ ] **[N6]** `rsc/icons`: `book`, `boxChecked` and `upArrow` are unused.
- [ ] **[N7]** `NewServerPopup.qml` and its parts, `HomePage.qml` and `SideBar.qml` have strings without `qsTr`.

## Conventions Checklist
- [x] No handwritten file over 400 lines, except `installer/build-windows.ps1` ([why](adr/2026-12-21-engineering-conventions.md#accepted-exception))
- [x] C++ header and source split
- [x] Docs updated, dead code removed
- [x] ADR added
- [x] SBOM added, written by hand
- [x] Installer scripts and release workflow read against the new layout; not run

## Verification Run

Linux container, GCC 13, Qt 6.9.3, `-DHOPPER_BUILD_TESTS=ON -DHOPPER_WARNINGS_AS_ERRORS=ON`:
- `cmake --build`: PASS, no warnings (the baseline had 14)
- `ctest`: PASS, 11 of 11. New tests cover server creation and deletion safety, zip archives and command suggestions
- The real app was started, and Home, Settings, New Server, every dashboard tab, the mod browser and a mod page were opened. This was added after the first version of the branch failed to start: the new `.js` files were listed in the QML module, which the tests at the time couldn't see. `app_startup` now covers it
- Screenshot comparison: the 7 dashboard and console images, 2 new-server images and 3 sidebar images match the baseline exactly. The 2 settings images differ, as they also do between two runs of the old build
- MinGW 13 syntax check against Linux Qt headers: no errors found in Hopper's code. `src/core/main.cpp`, `src/core/Bootstrapper.cpp`, `src/console/ConsoleSyntaxHighlighter.cpp` and the UI tests could not be fully checked this way

NOT RUN: a real Windows or macOS build, GPU rendering (icons and gradients), live downloads, live UPnP, the installer scripts.

## Manual Hand-Test Plan

Use a test servers folder (Settings, App, servers directory) so real servers stay out of it.

- [ ] Build in Qt Creator with `HOPPER_BUILD_TESTS=ON` and run `ctest`: all pass.
- [ ] Open a server and look at each tab, the New Server popup and Settings: same look as before, icons and header gradient included.
- [ ] Create a Vanilla server "a b", sign the EULA, start and stop it: the console fills and the status changes.
- [ ] Restart Hopper: the General tab still shows the created date.
- [ ] Try to create "A B" and "..": both fail with a message. Delete the failed entries: "a b" is still there and starts.
- [ ] On a Fabric server, install a mod, disable it, enable it, delete it, and open a mod page and one of its links.
- [ ] Install a small modpack on a stopped server: files arrive and the server starts.
- [ ] Use Auto Port Forward, then remove the rule.
- [ ] Clean up: delete the test servers in Hopper and set the servers directory back.
