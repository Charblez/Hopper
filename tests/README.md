Startup integration tests use Qt Test and isolated, UUID-named directories in
Qt's test data location. They never read Hopper's normal settings or servers.
Manifest requests use an unreachable local proxy so startup is tested without
depending on internet access.

Configure with your Qt kit and `-DHOPPER_BUILD_TESTS=ON`, build, then run:

```sh
ctest --test-dir build/codex-bootstrap --output-on-failure
```

On Windows, the test executable needs the Qt and MinGW runtime DLLs on PATH or
deployed beside it with `windeployqt --qmldir qml`. The tests use the offscreen
platform plugin; include `plugins/platforms/qoffscreen.dll` in the deployed
`platforms` directory if using a standalone build.

`FeatureTests.cpp`, `ClientTests.cpp`, `SettingsTests.cpp` and `DashboardTests.cpp` only hold `main`.
Their test classes live in `features/`, `client/`, `settings/` and `dashboard/`, and shared
fixtures and helpers in `support/`. Each executable compiles the whole app, so add
a class to an existing one instead of a new executable: create it in the matching
folder, list it in `main` and add its source to `cmake/HopperTests.cmake`.

The executables accept Qt Test's options. Name functions to run only those,
whichever class they are in, such as `settingsTests settingsPage` or
`featureTests "liveFlavors:Paper"`; `-functions` lists them all. Results are
reported per class, so writing them to a file with `-o` only keeps the last
class. Name functions from a single class when using it, or redirect stdout.

Coverage includes first launch, existing servers and cached versions, settings
and database failures, repeated boot requests, UI responsiveness while startup
is blocked, QObject/SQL thread handoff, and shutdown during initialization.
Set `HOPPER_TEST_SCREENSHOT_DIR` to an existing directory to capture the loading
screen during the responsiveness check.

The `sidebar` test uses 60 in-memory servers to check empty favorites, mouse-wheel
scrolling, clipping, fixed collapse-button placement, off-screen selection,
delegate recreation, page navigation, and favorite toggles in expanded and
collapsed layouts, including intermediate positions during Recent's opening and
closing animation. It permits only the existing StyledCombo QStringList model
warnings from the Settings page; other QML warnings fail the test.

The `sidebar_initial_favorites` test loads an image-backed favorite and an iconless
favorite before the UI is created, then checks image loading and geometry.
Configure with `-DHOPPER_TEST_NATIVE_RENDERING=ON` on Windows to also register
`sidebar_initial_favorites_native`, which checks actual rendered image pixels.
The software renderer cannot render the MultiEffect shader used by icons.
Set `HOPPER_SIDEBAR_SCENARIO=initial` to select this scenario when running the
executable directly.

The `sidebar_clients` test switches between servers and clients, and checks that Home
and Favorites follow and that the choice is remembered (`HOPPER_SIDEBAR_SCENARIO=clients`).

Set `HOPPER_TEST_SCREENSHOT_DIR` to capture sidebar snapshots. On Windows, run
`sideBarTests` with `QT_QPA_PLATFORM=windows`, `QT_QUICK_BACKEND=rhi`, and
`QSG_RHI_BACKEND=d3d11` to also check rendered image pixels and icon alignment.
This native rendering check briefly shows the isolated test window.

During startup, the loading page only accesses Bootstrapper. Local managers and
their QObject children temporarily belong to the startup worker. After local
I/O completes, they and the SQL connection return to the UI thread before
AppContent is instantiated. Runtime network requests and server processes keep
using Qt's asynchronous APIs; future blocking runtime actions need their own
worker/result boundary.

The `settings` test checks the three settings tabs, draft retention across tabs,
numeric validation, persistence and failed-save retry, live network concurrency,
theme persistence, and preservation of the server model when unrelated settings
are saved. It also checks bounded UTF-8 console history, JVM argument ordering,
stopping a starting process, and a child process surviving its parent's exit.
The process tests use a short-lived test executable, never a real Java server.
`PlayerCommandTests` starts that executable as a server that answers player
commands, and checks that changes are only reported once its files show them.
Its server safety tests create, cancel, delete and reset servers in a temporary
folder and check that no other server's files are touched.
Set `HOPPER_TEST_SCREENSHOT_DIR` to capture the App and Network tabs.

Desktop integration lives in `DesktopSettingsHandler`, owned by SettingsManager.
The app now links Qt Widgets for the native tray menu; Windows deployments must
include Qt6Widgets.dll. Launch-at-sign-in uses the current user's Windows Run key.
Automated tests do not modify that key; native tray interaction and an actual
Windows sign-in require a manual smoke test.

Detaching happens only on application exit: ServerProcessHandler relinquishes
the running QProcess wrapper so its destructor cannot kill Java. OS teardown
reclaims the wrapper's handles. The detached server continues writing its own
log, but Hopper does not reconnect to its console or process controls on restart.
Console history is held in memory per server, bounded by the selected line limit
and a 4 Mi-character ceiling to handle unusually long output lines.

The settings test also clicks the real StartStopButton through ServerManager,
checking that a Start click never emits Stop after bindings update, that console
output reaches the manager, and that stopping leaves the UI responsive. To run
that scenario with Java, set HOPPER_TEST_SERVER_JAR to an existing server JAR and
HOPPER_TEST_JAVA_BINARY to the Java executable, then run settingsTests settingsPage.
It copies the JAR into the isolated test directory, creates a disposable world,
binds to localhost on an automatically assigned port, and stops and cleans up.
The source server directory and its world are not modified.

The `features` test covers the backend pieces that don't need a window: flavor
manifest parsers (fed the same shapes the live APIs return), NeoForge and Forge
version mapping, launch targets for jar, args-file and legacy Forge servers,
Java version requirements, server.properties escaping and round trips, the
properties model's staging and external-change handling, MOTD formatting,
command suggestions (including malformed command data and ranking), plain and
gzipped log reading, player lists, history and skins, zip archives with unsafe paths or damaged entries, and
download integrity checks against a local HTTP server.

Set `HOPPER_TEST_LIVE=1` to also run `liveFlavors` and `liveCommandData`, which
refresh every flavor's manifest from its real API, install a 1.21.4 server of
each flavor (Forge and NeoForge run their installers), and run Minecraft's data
generator for console suggestions. These need internet access and Java on PATH
and take several minutes. Spigot's BuildTools run is skipped unless
`HOPPER_TEST_LIVE_SPIGOT` is also set, since it needs Git and takes longer still.

The `clients` test covers clients and accounts without a window. `FakeHttpServer` stands in
for Mojang, Microsoft, Fabric and the Forge mavens, an in-memory store for the keychain,
and the test executable itself for the game and for Forge's installer steps. It never
signs in, downloads the game or opens the keychain. One Forge test also runs a real Java
step and is skipped without `java` and `javac`.

With `HOPPER_TEST_LIVE=1`, `liveClients` downloads real games and loaders (about 500 MB
each run) and starts them with the test player, such as `clientTests "liveClients:Fabric 1.21.4"`.
It needs a display; on Linux, xvfb with `LIBGL_ALWAYS_SOFTWARE=1` works, and 1.12.2 needs
`xrandr`. `HOPPER_TEST_JOIN=host:port` also joins a server in offline mode, and
`HOPPER_TEST_LIVE_WAIT_MS` keeps each game open longer.

The `dashboard` test loads every server dashboard tab and the New Server popup
against a fixture Paper server, failing on any QML warning. It checks that
properties decode, save, and keep drafts across tab switches; that logs load;
that the console offers suggestions; that every flavor is offered; that mod
pages turn into safe rich text quickly; and that the Players tab filters, asks before a ban and edits the stopped server's files.
`StyleTests` checks that Inter is bundled and that QML files use the shared text
styles. Network
access is blocked through an unreachable proxy. Its servers live in a real
temporary folder because Windows can virtualize test-mode app data for packaged
parent processes, which makes atomic saves there fail. Set
`HOPPER_TEST_SCREENSHOT_DIR` (and `QT_QPA_FONTDIR`, for readable text on the
offscreen platform) to capture each tab.

The offscreen platform draws no icons, blur or gradients. On Linux without a
display, xvfb and Mesa's software OpenGL draw them:

```sh
HOPPER_TEST_SCREENSHOT_DIR=/tmp/shots QT_QPA_PLATFORM=xcb QT_QUICK_BACKEND=rhi \
QSG_RHI_BACKEND=opengl LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a dashboardTests
```

The `app_startup` test runs the real `appHopper --check-startup`, which loads the
main window and exits before reading settings or servers. The other tests bundle
the QML into their own executables, so they can't catch a broken app module.
