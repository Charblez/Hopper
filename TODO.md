# TODO
- Create `ServerValidator` to probe server instance folders for validity and generate reports
- Create `ServerInfoFetcher` to prove server folders and generate a `ServerInfo` object
- Create `ServerProcessHandler` to handle server instance processes
- Create `ServerDeletionHandler` to handle safely deleting servers
- Create `ServerManager` to handle server operations

# Non MVP Features
- Create `ServerInstanceUpdateHandler` to handle updating servers to new builds or versions
- Create `ServerInstanceModManager` and `ServerInstancePluginManager` to handle mods and plugins
- Create Manifest Handlers for all other flavors
- Create Jar Downloaders for all other flavors
- Detect installed java versions
- Prompt for missing java installations

# Done
- Fix bug in `ServerCreationHandler` on cancel
- Create `ServerCreationHandler` to handle server instance creation
- Create `VersionListModel` and `VersionListFilterProxyModel`
- Write method in `DatabaseManager` to fetch version list based on flavor
- Write method in `VersionManifestManager` to load and store version list for flavor
- Create `FlavorJarDownloader_Base` to handle downloading of jar files
- Create `VanillaJarDownloader` to download vanilla jar files