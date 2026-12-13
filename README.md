# Hopper

A fast, native **C++ / Qt 6** desktop manager for local Minecraft servers.

Hopper gives you a clean, lightweight interface for creating, configuring, and running local Minecraft servers without Docker setups or heavy web panels.

## Features

- **7 Server Flavors** — Vanilla, Paper, Purpur, Spigot (BuildTools), Fabric, Forge, and NeoForge, with automatic version manifest syncing and verified JAR downloads.
- **Java Runtime Discovery** — Detects installed Java runtimes on your machine and flags version incompatibilities for the chosen Minecraft version.
- **Server Dashboard**
  - **General** — Live Minecraft server-list MOTD preview & color-code editor, server icon/name management, Java/memory configuration, UPnP port forwarding, and world reset / server deletion with confirmation safeguards.
  - **Console** — Interactive server console with command suggestions generated from Minecraft's own command tree.
  - **Properties** — Searchable, categorized `server.properties` editor with typed inputs, descriptions, staging/revert, and external-change detection.
  - **Files** — Quick-access shortcuts to server folders (`world`, `mods`/`plugins`, `logs`, `config`, etc.).
  - **Logs** — Browse and filter both active `.log` and rotated `.log.gz` files by severity level.
- **Networking & Desktop Integration** — Automatic UPnP port mapping, one-click LAN/Public share address copying, system tray minimize, optional detached servers on quit, and launch-at-sign-in (Windows).
- **Custom JSON Themes** — Themeable UI via JSON theme files managed by `ThemeManager`.

## Requirements

- **Qt 6.8+** (`Quick`, `Network`, `Sql`, `Svg`, `Widgets`, `ZlibPrivate`; `Test` if building tests)
- **CMake 3.16+** and a **C++17/20** compiler (MinGW, MSVC, GCC, or Clang)
- **Java** (required at runtime to run Minecraft servers)

## Building

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/6.x/kit"
cmake --build build
```

### Running Tests

Configure with `-DHOPPER_BUILD_TESTS=ON` (see [tests/README.md](tests/README.md) for full details and live-API test flags):

```sh
cmake -S . -B build-tests -DHOPPER_BUILD_TESTS=ON -DCMAKE_PREFIX_PATH="/path/to/Qt/6.x/kit"
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

## License

Hopper is licensed under the **GNU General Public License v3.0 (GPL-3.0)** — see [LICENSE](LICENSE).

GPLv3 is chosen intentionally so Hopper can be **statically linked** against open-source Qt 6 and distributed as standalone binaries while keeping the full source openly available.

---

*Not an official Minecraft product. Not approved by or associated with Mojang or Microsoft.*
