# Code Review Report: UI cleanup and Players tab (2026-12-21)

- **Mode:** Diff, `203188e` to the end of the Players tab work
- **Verdict:** PASS WITH WARNINGS, pending a Windows build
- **Decisions:** [fonts](adr/2026-12-21-bundled-font-and-text-styles.md), [layout and saving](adr/2026-12-21-shared-page-layout-and-saving.md), [Players tab](adr/2026-12-21-players-tab.md)

## Fixed along the way

- Players stayed listed as online after a server stopped or crashed.
- Chat or plugin messages ending in "Alex left the game" could change the online list.
- Leaving a page with unsaved edits dropped them without asking.
- General and Properties could overwrite each other's view of `server.properties`.
- The mod browser's search field sat in the middle of its row (a slip in the new toolbar).
- Mod pages showed HTML tags as text, split wrapped paragraphs and stretched badges to 720 pixels. `ModMarkdown.js` now reads the Markdown, and `ModHtml.js` rebuilds every tag from a fixed list.

## Findings

### Warnings
- [ ] **[W1]** `src/mods/ModpackFiles.cpp:93`: a modpack can still ship its own `ops.json`, which would make a stranger an operator. This was already so. Suggested fix: refuse Minecraft's player lists in packs.
- [ ] **[W2]** `src/players/PlayerManager.cpp`: with thousands of players, every file change and chat line rebuilds the list on the UI thread. Not measured on a large server.

### Nits
- [ ] **[N1]** `docs/screenshots/`: the README images show the old layout and no Players tab. They need a real setup to retake.

## Conventions Checklist
- [x] No handwritten file over 400 lines
- [x] C++ header and source split, `cmake/` lists updated
- [x] ADRs, README and `tests/README.md` updated; SBOM lists Inter
- [x] Unused files removed (`TabHeader`, `ModCountBadge`, `FlavorRadioButton`)
- [x] Remote and player-written text is shown as plain text

## Verification Run

Linux container, GCC, Qt 6.9.3, `-DHOPPER_BUILD_TESTS=ON -DHOPPER_WARNINGS_AS_ERRORS=ON`:
- `cmake --build`: PASS, no warnings
- `ctest -j4`: PASS, 11 of 11
- Screenshots drawn with OpenGL and looked at: every dashboard tab, Settings, New Server, the save prompt, and the Players tab at 740 and 1500 pixels wide

NOT RUN: a Windows or macOS build, a real Minecraft server, live skin downloads, Bedrock players, the tray's Quit.

## Manual Hand-Test Plan

Use a test servers folder so real servers stay out of it.

- [ ] Build in Qt Creator with `HOPPER_BUILD_TESTS=ON` and run `ctest`: all pass.
- [ ] Look at Home, Settings and each dashboard tab: text is Inter, search bars sit on the page.
- [ ] Change the MOTD on General and the difficulty on Properties: one bar names both, and Save stores both.
- [ ] Change something and click another server, close the window, and use Quit in the tray: each asks first, and Cancel stays.
- [ ] Create a Paper and a Fabric server: pick the type, then the flavor, open Advanced and drag the memory slider.
- [ ] Open a few Modrinth and CurseForge pages in the mod browser: headings, lists, tables and badges look like the website.
- [ ] Start a server and join it: you appear online with your skin, and your chat shows in the panel.
- [ ] Op, whitelist, kick and ban a second account: each is confirmed. Unban it.
- [ ] Stop the server and op someone: `ops.json` has them, and they are still op after a start.
- [ ] Restart Hopper: playtime and "Tracked since" are still there.
- [ ] Clean up: delete the test servers in Hopper and set the servers directory back.
