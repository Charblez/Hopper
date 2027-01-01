<div align="center">
  <img src="rsc/icons/hopper.png" alt="Hopper Logo" width="96" height="96" />
  <h1>Hopper</h1>
  <p><strong>A fast, native C++ &amp; Qt 6 desktop manager for Minecraft servers and clients.</strong></p>

  <p>
    <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="License: GPLv3" /></a>
    <img src="https://img.shields.io/badge/Qt-6.9%2B-41CD52.svg" alt="Qt 6.9+" />
    <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey.svg" alt="Platforms: Windows, Linux, macOS" />
  </p>
</div>

Hopper gives you a clean, lightweight native interface for creating, configuring, modding, and running local Minecraft servers, and for playing on them—without Docker setups or heavy web panels.

---

## Key Features

- **7 Server Flavors** — Create and run **Vanilla**, **Fabric**, **Forge**, **NeoForge**, **Paper**, **Spigot** (BuildTools), and **Purpur** servers with automatic version manifest syncing and verified JAR downloads.
- **Minecraft Clients** — Switch the sidebar to **Clients** to create and play **Vanilla**, **Fabric**, **Forge**, and **NeoForge** clients (Forge and NeoForge from 1.20.1), each with its own mods, worlds, and settings. Game files and the right Java are downloaded from Mojang. **Play** on a running server creates a matching client and joins it.
- **Integrated Mod & Plugin Browser** — Browse and install mods, plugins, and modpacks directly from **Modrinth** and **CurseForge** (with an optional user-provided API key), featuring default-on **Server-side** or **Client-side** filtering, category filters, automatic dependency resolution, update checks, and conflict review.
- **Live Syntax-Highlighted Console** — Colorized log stream (`INFO`, `WARN`, `ERROR`, stack traces, player join/leave events, echoed commands) with search, severity filtering, command history, and parameter-aware autocomplete built from Minecraft's own command tree.
- **Visual MOTD & `server.properties` Editor** — Edit two-line MOTDs with a color/formatting palette and live Minecraft server-list preview, plus a searchable, categorized `server.properties` editor with typed inputs, one shared save bar per server, and external-change detection.
- **Player Management** — See who is online, who has played and for how long, and op, whitelist, kick or ban players from a searchable list, whether the server is running or stopped.
- **File & Log Browser** — One-click shortcuts to server folders (`world`, `mods`/`plugins`, `logs`, `config`, etc.) and built-in inspection of both active `.log` and rotated `.log.gz` files.
- **Automatic Java Discovery** — Detects installed Java runtimes, flags version incompatibilities per Minecraft release, and provides per-server heap (`-Xms`/`-Xmx`) sliders, presets, and custom JVM flags.
- **Networking & Desktop Integration** — Automatic UPnP port forwarding, one-click LAN/Public share address copying, close-to-system-tray with a native tray menu, optional detached servers on quit, launch-at-sign-in (Windows), and customizable JSON themes.

---

## Screenshots

### Server Dashboard & MOTD Editor
Manage server identity, live Minecraft server-list MOTD previews, status overview, Java runtime & memory allocation, UPnP port forwarding, and staged save/revert controls from one unified dashboard.

![Hopper Server Dashboard](docs/screenshots/dashboard-info.png)

### Interactive Console & Command Autocomplete
Syntax-highlighted server output with warning/error badges, live search, and smart parameter-aware command suggestions.

![Hopper Live Console](docs/screenshots/console.png)

### Mod & Plugin Browser
Search and install compatible mods, plugins, and modpacks from Modrinth and CurseForge with **Server-side** filtering enabled by default.

![Hopper Mod Browser](docs/screenshots/mods-browser.png)

### Categorized `server.properties` Editor
Browse and filter grouped server properties with typed controls, inline change indicators, and staged **Revert** / **Save** actions.

![Hopper Server Properties](docs/screenshots/properties.png)

### Application Settings
Configure themes, your servers directory, system tray behavior, detached servers on quit, console history retention, and your optional CurseForge API key.

![Hopper Settings](docs/screenshots/settings.png)

---

## Installation

### Prebuilt Installers (GitHub Releases)

Download the latest installer for your operating system from the [GitHub Releases](https://github.com/Charblez/Hopper/releases) page (each release includes `SHA256SUMS.txt` for verification):

| Platform | Installer Artifact | Notes |
| --- | --- | --- |
| **Windows (x64)** | `Hopper-Setup-<version>-windows-x64.exe` | Qt Installer Framework graphical installer |
| **Linux (x64)** | `Hopper-Setup-<version>-linux-x64.run` | Make executable (`chmod +x`) and run |
| **macOS** | `Hopper-Setup-<version>-macos.dmg` | Mount the disk image and run the installer app |

> [!NOTE]
> **Windows SmartScreen & Defender:** Prebuilt Windows binaries are currently unsigned open-source builds, so Windows SmartScreen or Microsoft Defender may show a warning on first run (click **More info → Run anyway** in SmartScreen). You can verify the downloaded installer against `SHA256SUMS.txt` from the GitHub Release:
>
> ```powershell
> Get-FileHash Hopper-Setup-*.exe -Algorithm SHA256
> ```

**Runtime requirement:** A compatible **Java** runtime (e.g. Java 21 for Minecraft 1.20.5+) is required to run Minecraft servers. Hopper automatically detects installed runtimes on startup, and downloads the right one for clients. Playing needs a Microsoft account that owns Minecraft: Java Edition.

### Building Installers Locally

Cross-platform installer build scripts powered by the **Qt Installer Framework (QtIFW)** are included in [`installer/`](installer/):

- **Windows (PowerShell):**
  ```powershell
  .\installer\build-windows.ps1
  # Or pass explicit paths:
  .\installer\build-windows.ps1 -QtDir "C:\Qt\6.9.1\mingw_64" -QtIfwDir "C:\Qt\Tools\QtInstallerFramework\4.10\bin"
  ```
- **Linux (Bash):**
  ```sh
  ./installer/build-linux.sh --qt-dir /path/to/Qt/6.9.1/gcc_64 --qtifw-dir /path/to/QtIFW/bin
  ```
- **macOS (Bash):**
  ```sh
  ./installer/build-macos.sh --qt-dir /path/to/Qt/6.9.1/macos --qtifw-dir /path/to/QtIFW/bin
  ```

Generated installers are placed in `installer/output/`.

---

## Building from Source

### Prerequisites

- **Qt 6.9+** (minimum `6.8` in `CMakeLists.txt`; releases target `6.9.1`) with `Quick`, `Network`, `Sql`, `Svg`, `Widgets`, and `ZlibPrivate` (plus `Test` when building tests)
- **CMake 3.16+** and **Ninja** (recommended)
- A **C++20** compiler (MinGW, MSVC 2022, GCC, or Clang)
- **Java** (at runtime for launching Minecraft servers)
- **Git** and a connection to GitHub, to download [QtKeychain](https://github.com/frankosterfeld/qtkeychain) when configuring
- On Linux, `libsecret-1-dev`, so sign-ins can be saved on GNOME

### Configure & Build

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/6.9.x/kit"
cmake --build build
```

Signing in needs a Microsoft application ID that Mojang has approved: add `-DHOPPER_MICROSOFT_CLIENT_ID=<id>`. Without one, debug builds can play as a test player on servers with `online-mode=false`.

### Running Tests

Configure with `-DHOPPER_BUILD_TESTS=ON` and run the suite via `ctest` (see [tests/README.md](tests/README.md) for full details, offscreen/native rendering notes, and optional live-API flags):

```sh
cmake -S . -B build-tests -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/6.9.x/kit" \
  -DHOPPER_BUILD_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

---

## Contributing

Contributions, bug reports, and feature suggestions are welcome!

1. Read [CONVENTIONS.md](CONVENTIONS.md), then fork the repository and create a feature branch from `main`.
2. Build with `-DHOPPER_BUILD_TESTS=ON` and ensure all `ctest` targets pass cleanly with zero QML warnings. Add `-DHOPPER_WARNINGS_AS_ERRORS=ON` to catch compiler warnings.
3. Open a pull request describing your changes and testing steps.

## License

Hopper is licensed under the **GNU General Public License v3.0 (GPL-3.0)** — see [LICENSE](LICENSE).

GPLv3 is chosen intentionally so Hopper can be linked against open-source Qt 6 and distributed as standalone installers while keeping the full source openly available.

---

*Not an official Minecraft product. Not approved by or associated with Mojang or Microsoft.*
