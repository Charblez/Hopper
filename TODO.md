# TODO
- Fix `ServerManager` dangling pointer issues
- Create `ServerListModel` to store the server list
- Create `ServerDeletionHandler` to handle safely deleting servers
- Create `ServerManager` to handle server operations

# Non MVP Features
- Create `ServerInstanceUpdateHandler` to handle updating servers to new builds or versions
- Create `ServerInstanceModManager` and `ServerInstancePluginManager` to handle mods and plugins
- Prompt to install a missing java version (incompatible runtimes are already flagged)
- Server file system tree w/ editor (folder shortcuts exist in the Files tab)
- `ServerInfoFetcher` attempts to regenerate metadata on `metadata.json` missing
- Bukkit flavor through BuildTools `--compile craftbukkit`

# Done
- Create Manifest Handlers and Jar Downloaders for Paper, Purpur, Spigot, Fabric, Forge and NeoForge
- Detect installed java versions and match them to mc versions
- Properties tab with MOTD editor, Files tab, Logs tab
- Console command suggestions from mc's data generator
- Create `ServerProcessHandler` to handle server instance processes
- Create `tests` folder in FS and start making tests
- Create `ServerInfoFetcher` to probe server folders and generate a `ServerInfo` object
- Create `JsonServerMetadataHandler` to store and load server metadata to and from server objects
- Refactor `ServerInfo` to `Server` and make it a qobject -> becoming central control from qml
- Refactor FS to have `version` folder
- Fix `ServerCreationHandler` to retrieve and store version and flavor information
- Update `ServerCreationHandler` to return a `Server` object on start of creation
- Add icon to `ServerCreationHandler` `create` function
- Add java, custom args, and ram reqs to metadata file in `ServerCreationHandler` `create` function
- Create `ServerValidator` to probe server instance folders for validity and generate reports
- Fix bug in `ServerCreationHandler` on cancel
- Create `ServerCreationHandler` to handle server instance creation
- Create `VersionListModel` and `VersionListFilterProxyModel`
- Write method in `DatabaseManager` to fetch version list based on flavor
- Write method in `VersionManifestManager` to load and store version list for flavor
- Create `FlavorJarDownloader_Base` to handle downloading of jar files
- Create `VanillaJarDownloader` to download vanilla jar files
