# TODO
- Create `ServerInstanceValidator` to probe server instance folders for validity and generate reports
- Create `ServerInstanceProcessHandler` to handle server instance processes
- Create `ServerInstanceDeletionHandler` to handle safely deleting servers
- Create `ServerManager` to handle server operations

# Non MVP Features
- Create `ServerInstanceUpdateHandler` to handle updating servers to new builds or versions
- Create `ServerInstanceModManager` and `ServerInstancePluginManager` to handle mods and plugins
- Create Manifest Handlers for all other flavors
- Create Jar Downloaders for all other flavors

# Done
- Create `ServerCreationHandler` to handle server instance creation
- Create `VersionListModel` and `VersionListFilterProxyModel`
- Write method in `DatabaseManager` to fetch version list based on flavor
- Write method in `VersionManifestManager` to load and store version list for flavor
- Create `FlavorJarDownloader_Base` to handle downloading of jar files
- Create `VanillaJarDownloader` to download vanilla jar files