cmake_minimum_required(VERSION 3.16)

project(Hopper VERSION 0.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Network Sql Svg Widgets)
# Use Qt's bundled zlib where provided (e.g. Windows), otherwise system zlib (Linux/macOS)
find_package(Qt6ZlibPrivate QUIET)
if(TARGET Qt6::ZlibPrivate)
    set(HOPPER_ZLIB_TARGET Qt6::ZlibPrivate)
else()
    find_package(ZLIB REQUIRED)
    set(HOPPER_ZLIB_TARGET ZLIB::ZLIB)
endif()

qt_standard_project_setup(REQUIRES 6.8)

add_compile_definitions(HOPPER_VERSION="${PROJECT_VERSION}")



set(sources
    #core
        src/core/_Formatting_h.txt
        src/core/_Formatting_cpp.txt
        src/core/_Formatting_qml.txt
        src/core/AppSettings.h
        src/core/SettingsManager.h
        src/core/SettingsManager.cpp
        src/core/DesktopSettingsHandler.h
        src/core/DesktopSettingsHandler.cpp
        src/server/ConsoleBufferHandler.h
        src/core/FileSystemStager.h
        src/core/FileSystemStager.cpp
        src/core/JsonSettingsHandler.h
        src/core/JsonSettingsHandler.cpp
        src/core/Logging.h
        src/core/Logging.cpp
        src/core/main.cpp
        src/core/Bootstrapper.h
        src/core/Bootstrapper.cpp
        src/core/DefaultsSettings.h
        src/core/HomePageSettings.h
        src/core/NetworkSettings.h
        src/core/JsonUtils.h
        src/core/NotificationManager.h
        src/core/NotificationManager.cpp
    #theme
        src/theme/JsonThemeHandler.h
        src/theme/JsonThemeHandler.cpp
        src/theme/Theme.h
        src/theme/ThemeManager.h
        src/theme/ThemeManager.cpp
    #server
        src/server/Server.h
        src/server/ServerCreationHandler.h
        src/server/ServerCreationHandler.cpp
        src/server/ServerValidator.h
        src/server/ServerValidator.cpp
        src/server/ServerValidationReport.h
        src/server/ServerFetcher.h
        src/server/ServerFetcher.cpp
        src/server/Server.cpp
        src/server/JsonServerMetadataHandler.h
        src/server/JsonServerMetadataHandler.cpp
        src/server/ServerProcessHandler.h
        src/server/ServerProcessHandler.cpp
        src/server/ServerPlayerTracker.h
        src/server/ServerPlayerTracker.cpp
        src/server/ServerManager.h
        src/server/ServerManager.cpp
        src/server/ServerListModel.h
        src/server/ServerListModel.cpp
        src/server/ServerListProxyModel.h
        src/server/ServerListProxyModel.cpp
        src/server/ServerLaunchResolver.h
        src/server/ServerLaunchResolver.cpp
    #version
        src/version/VersionInfo.h
        src/version/VersionUtils.h
        src/version/VersionManifestManager.h
        src/version/VersionManifestManager.cpp
        src/version/VersionListModel.h
        src/version/VersionListModel.cpp
        src/version/VersionListFilterProxyModel.h
        src/version/VersionListFilterProxyModel.cpp
    #network
        src/network/NetworkConnectionManager.h
        src/network/NetworkConnectionManager.cpp
        src/network/UpnpHandler.h
        src/network/UpnpHandler.cpp
        src/network/UpnpPortMapper.h
        src/network/UpnpPortMapper.cpp
        src/network/NetworkAccessManager.h
        src/network/NetworkAccessManager.cpp
        src/network/NetworkTicket.h
        src/network/NetworkTicket.cpp
        src/network/NetworkBatch.h
        src/network/NetworkBatch.cpp
        src/network/HashingFile.h
    #database
        src/database/DatabaseManager.h
        src/database/DatabaseManager.cpp
    #flavor
        src/flavor/FlavorInfo.h
        src/flavor/FlavorRegistry.h
        src/flavor/FlavorRegistry.cpp
        src/flavor/FlavorManifestHandler_Base.h
        src/flavor/FlavorManifestHandler_Base.cpp
        src/flavor/FlavorJarDownloader_Base.h
        src/flavor/FlavorJarDownloader_Base.cpp
        src/flavor/MavenInstallerJarDownloader_Base.h
        src/flavor/MavenInstallerJarDownloader_Base.cpp
        src/flavor/MavenMetadata.h
    #vanilla
        src/vanilla/VanillaJarDownloader.h
        src/vanilla/VanillaJarDownloader.cpp
        src/vanilla/VanillaManifestHandler.h
        src/vanilla/VanillaManifestHandler.cpp
    #paper
        src/paper/PaperManifestHandler.h
        src/paper/PaperManifestHandler.cpp
        src/paper/PaperJarDownloader.h
        src/paper/PaperJarDownloader.cpp
    #purpur
        src/purpur/PurpurManifestHandler.h
        src/purpur/PurpurManifestHandler.cpp
        src/purpur/PurpurJarDownloader.h
        src/purpur/PurpurJarDownloader.cpp
    #spigot
        src/spigot/SpigotManifestHandler.h
        src/spigot/SpigotManifestHandler.cpp
        src/spigot/SpigotJarDownloader.h
        src/spigot/SpigotJarDownloader.cpp
    #fabric
        src/fabric/FabricManifestHandler.h
        src/fabric/FabricManifestHandler.cpp
        src/fabric/FabricJarDownloader.h
        src/fabric/FabricJarDownloader.cpp
    #forge
        src/forge/ForgeManifestHandler.h
        src/forge/ForgeManifestHandler.cpp
        src/forge/ForgeJarDownloader.h
        src/forge/ForgeJarDownloader.cpp
    #neoforge
        src/neoforge/NeoForgeManifestHandler.h
        src/neoforge/NeoForgeManifestHandler.cpp
        src/neoforge/NeoForgeJarDownloader.h
        src/neoforge/NeoForgeJarDownloader.cpp
    #java
        src/java/JavaRuntimeInfo.h
        src/java/JavaRuntimeDiscovery.h
        src/java/JavaRuntimeDiscovery.cpp
        src/java/JavaRuntimeListModel.h
        src/java/JavaRuntimeListModel.cpp
        src/java/JavaRuntimeManager.h
        src/java/JavaRuntimeManager.cpp
    #properties
        src/properties/ServerPropertiesFile.h
        src/properties/ServerPropertiesFile.cpp
        src/properties/ServerPropertySchema.h
        src/properties/ServerPropertySchema.cpp
        src/properties/ServerPropertiesModel.h
        src/properties/ServerPropertiesModel.cpp
        src/properties/ServerPropertiesFilterProxyModel.h
        src/properties/ServerPropertiesFilterProxyModel.cpp
        src/properties/MotdFormatter.h
        src/properties/MotdFormatter.cpp
    #files
        src/files/ServerFileLocationsModel.h
        src/files/ServerFileLocationsModel.cpp
    #mods
        src/mods/ModrinthApi.h
        src/mods/CurseForgeApi.h
        src/mods/CurseForgeApi.cpp
        src/mods/ZipArchive.h
        src/mods/ZipArchive.cpp
        src/mods/InstalledModsModel.h
        src/mods/InstalledModsModel.cpp
        src/mods/ModBrowserModel.h
        src/mods/ModBrowserModel.cpp
        src/mods/ModManager.h
        src/mods/ModManager.cpp
    #logs
        src/logs/LogFileReader.h
        src/logs/LogFileReader.cpp
        src/logs/ServerLogFilesModel.h
        src/logs/ServerLogFilesModel.cpp
        src/logs/ServerLogDocument.h
        src/logs/ServerLogDocument.cpp
    #console
        src/console/CommandTree.h
        src/console/CommandTree.cpp
        src/console/CommandDataGenerator.h
        src/console/CommandDataGenerator.cpp
        src/console/CommandDataManager.h
        src/console/CommandDataManager.cpp
        src/console/ConsoleCompleter.h
        src/console/ConsoleCompleter.cpp
        src/console/ConsoleDocument.h
        src/console/ConsoleDocument.cpp
        src/console/ConsoleSyntaxHighlighter.h
        src/console/ConsoleSyntaxHighlighter.cpp
    #tests
        tests/Tests.h
    #qrc
        resources.qrc
)

set(qml_sources
    #pages
        qml/pages/HomePage.qml
        qml/pages/SettingsPage.qml
        qml/pages/ServerDashboardPage.qml
        qml/pages/LoadingPage.qml
    #core
        qml/core/Main.qml
        qml/core/AppContent.qml
    #primitives
        qml/primitives/StyledButton.qml
        qml/primitives/StyledCheckBox.qml
        qml/primitives/HorizontalSpacer.qml
        qml/primitives/StyledRadioButton.qml
        qml/primitives/SectionHeader.qml
        qml/primitives/StyledPopup.qml
        qml/primitives/StyledTextField.qml
        qml/primitives/VerticalSpacer.qml
        qml/primitives/ActiveFocusCatcher.qml
        qml/primitives/StyledCombo.qml
        qml/primitives/StyledComboItem.qml
        qml/primitives/StyledToolTip.qml
        qml/primitives/SvgIcon.qml
        qml/primitives/ExpandableSection.qml
        qml/primitives/StyledText.qml
        qml/primitives/StyledColorAnimation.qml
        qml/primitives/StyledNumberAnimation.qml
        qml/primitives/StyledRowLayout.qml
        qml/primitives/StyledColumnLayout.qml
        qml/primitives/ContainerRect.qml
        qml/primitives/Separator.qml
    #popups
        qml/popups/NewServerPopup.qml
        qml/popups/SignEulaPopup.qml
        qml/popups/HomePageSortPopup.qml
        qml/popups/ModConflictPopup.qml
        qml/popups/ModpackPopup.qml
    #widgets
        qml/widgets/FlavorRadioButton.qml
        qml/widgets/VersionComboItem.qml
        qml/widgets/ServerCard.qml
        qml/widgets/ServerIcon.qml
        qml/widgets/ServerStatusPill.qml
        qml/widgets/SortOptionsRadioButton.qml
        qml/widgets/SideBar.qml
        qml/widgets/PageSelectorRadioButton.qml
        qml/widgets/SideBarServerButton.qml
        qml/widgets/TabSelectorRadioButton.qml
        qml/widgets/SettingsTabFrame.qml
        qml/widgets/SettingsField.qml
        qml/widgets/PageSelectorButton.qml
        qml/widgets/StartStopButton.qml
        qml/widgets/JavaRuntimePicker.qml
        qml/widgets/TabHeader.qml
        qml/widgets/FeedbackBanner.qml
        qml/widgets/NotificationOverlay.qml
        qml/widgets/DashboardCard.qml
        qml/widgets/PropertyEditorRow.qml
        qml/widgets/MotdPreview.qml
        qml/widgets/MotdEditor.qml
        qml/widgets/LogTextView.qml
        qml/widgets/ConsoleSuggestionPopup.qml
        qml/widgets/LevelFilterButton.qml
        qml/widgets/ModBrowserCard.qml
        qml/widgets/InstalledModRow.qml
        qml/widgets/ModDownloadProgress.qml
        qml/widgets/IconButton.qml
        qml/widgets/CategoryFilterButton.qml
    #tabs
        qml/tabs/AppSettingsTab.qml
        qml/tabs/DefaultsSettingsTab.qml
        qml/tabs/NetworkSettingsTab.qml
        qml/tabs/ServerConsoleTab.qml
        qml/tabs/ServerInfoTab.qml
        qml/tabs/ServerPropertiesTab.qml
        qml/tabs/ServerFilesTab.qml
        qml/tabs/ServerModsTab.qml
)

set(resources
    #icons
        rsc/icons/cross.svg
        rsc/icons/search.svg
        rsc/icons/check.svg
        rsc/icons/downArrow.svg
        rsc/icons/play.svg
        rsc/icons/stop.svg
        rsc/icons/tune.svg
        rsc/icons/home.svg
        rsc/icons/settings.svg
        rsc/icons/chevron.svg
        rsc/icons/star.svg
        rsc/icons/copy.svg
        rsc/icons/window.svg
        rsc/icons/sliders.svg
        rsc/icons/globe.svg
        rsc/icons/edit.svg
        rsc/icons/image.svg
        rsc/icons/gamepad.svg
        rsc/icons/shield.svg
        rsc/icons/users.svg
        rsc/icons/lock.svg
        rsc/icons/calendar.svg
        rsc/icons/cpu.svg
        rsc/icons/plug.svg
        rsc/icons/refresh.svg
        rsc/icons/trash.svg
        rsc/icons/alert.svg
        rsc/icons/mc_dirt.svg
        rsc/icons/add.svg
        rsc/icons/book.svg
        rsc/icons/undo.svg
        rsc/icons/upArrow.svg
        rsc/icons/folder.svg
        rsc/icons/terminal.svg
        rsc/icons/fileText.svg
        rsc/icons/enter.svg
        rsc/icons/box.svg
        rsc/icons/boxChecked.svg
        rsc/icons/puzzle.svg
        rsc/icons/download.svg
        rsc/icons/plus.svg
        rsc/icons/externalLink.svg
        rsc/icons/filter.svg
        rsc/icons/eyeOff.svg
        rsc/icons/tag.svg
        rsc/icons/arrowUpCircle.svg
        rsc/icons/layers.svg
        rsc/icons/hopper.png
        rsc/icons/hopper.svg
)

qt_add_executable(appHopper
    ${sources}
)

qt_add_qml_module(appHopper
    URI Hopper
    VERSION 1.0
    QML_FILES
        ${qml_sources}
    RESOURCES
        ${resources}
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appHopper PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER com.hopper.servermanager
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

if(WIN32)
    if(MINGW)
        # GNU windres fails when CMake passes target -I include paths containing
        # spaces (e.g. a build or source directory with spaces). Compile the icon
        # resource directly from rsc/windows with no -I flags instead.
        get_filename_component(HOPPER_CXX_COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        find_program(HOPPER_WINDRES
            NAMES windres llvm-windres x86_64-w64-mingw32-windres
            HINTS "${HOPPER_CXX_COMPILER_DIR}"
            NO_DEFAULT_PATH
        )
        if(NOT HOPPER_WINDRES AND CMAKE_RC_COMPILER)
            set(HOPPER_WINDRES "${CMAKE_RC_COMPILER}")
        endif()
        if(NOT HOPPER_WINDRES)
            find_program(HOPPER_WINDRES
                NAMES windres llvm-windres x86_64-w64-mingw32-windres
            )
        endif()
        if(NOT HOPPER_WINDRES)
            message(FATAL_ERROR "Could not locate windres alongside ${CMAKE_CXX_COMPILER} or in PATH.")
        endif()

        set(HOPPER_ICON_RESOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/rsc/windows")
        set(HOPPER_ICON_OBJ "${CMAKE_CURRENT_BINARY_DIR}/app_icon_res.obj")
        get_filename_component(HOPPER_WINDRES_DIR "${HOPPER_WINDRES}" DIRECTORY)
        file(TO_NATIVE_PATH "${HOPPER_WINDRES_DIR}" HOPPER_WINDRES_DIR_NATIVE)

        if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.25")
            set(HOPPER_WINDRES_CMD
                "${CMAKE_COMMAND}" -E env --modify "PATH=path_list_prepend:${HOPPER_WINDRES_DIR_NATIVE}" --
                "${HOPPER_WINDRES}"
            )
        else()
            set(HOPPER_WINDRES_CMD "${HOPPER_WINDRES}")
        endif()

        add_custom_command(
            OUTPUT "${HOPPER_ICON_OBJ}"
            COMMAND ${HOPPER_WINDRES_CMD} -O coff -i app_icon.rc -o "${HOPPER_ICON_OBJ}"
            DEPENDS
                "${HOPPER_ICON_RESOURCE_DIR}/app_icon.rc"
                "${HOPPER_ICON_RESOURCE_DIR}/hopper.ico"
                "${HOPPER_ICON_RESOURCE_DIR}/hopper.manifest"
            WORKING_DIRECTORY "${HOPPER_ICON_RESOURCE_DIR}"
            COMMENT "Compiling Windows application resources"
            VERBATIM
        )
        set_source_files_properties("${HOPPER_ICON_OBJ}" PROPERTIES
            GENERATED TRUE
            EXTERNAL_OBJECT TRUE
        )
        target_sources(appHopper PRIVATE "${HOPPER_ICON_OBJ}")
    else()
        enable_language(RC)
        set_source_files_properties(rsc/windows/app_icon.rc PROPERTIES
            OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/rsc/windows/hopper.ico"
        )
        target_sources(appHopper PRIVATE
            rsc/windows/app_icon.rc
            rsc/windows/hopper.manifest
        )
        target_include_directories(appHopper PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/rsc/windows")
    endif()
elseif(APPLE)
    set(APP_ICON_MACOS "${CMAKE_CURRENT_SOURCE_DIR}/rsc/macos/hopper.icns")
    set_source_files_properties("${APP_ICON_MACOS}" PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources"
    )
    target_sources(appHopper PRIVATE "${APP_ICON_MACOS}")
    set_target_properties(appHopper PROPERTIES
        MACOSX_BUNDLE_ICON_FILE "hopper.icns"
    )
endif()

target_link_libraries(appHopper PRIVATE
    Qt6::Quick
    Qt6::Sql
    Qt6::Svg
    Qt6::Widgets
    ${HOPPER_ZLIB_TARGET}
)


option(HOPPER_BUILD_TESTS "Build integration tests" OFF)
if(HOPPER_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    set(test_sources ${sources})
    list(REMOVE_ITEM test_sources src/core/main.cpp)
    qt_add_executable(bootstrapTests ${test_sources} tests/BootstrapperTests.cpp)
    qt_add_executable(sideBarTests ${test_sources} tests/SideBarTests.cpp)
    qt_add_executable(settingsTests ${test_sources} tests/SettingsTests.cpp)
    qt_add_executable(featureTests ${test_sources} tests/FeatureTests.cpp)
    qt_add_executable(dashboardTests ${test_sources} tests/DashboardTests.cpp)
    # Reuse the app's module description without generating a second Hopper
    # module (which would overwrite the app's generated registration resources).
    get_target_property(app_qml_dir appHopper QT_QML_MODULE_OUTPUT_DIRECTORY)
    set_source_files_properties(${app_qml_dir}/qmldir PROPERTIES QT_RESOURCE_ALIAS qmldir)
    foreach(test_target bootstrapTests sideBarTests settingsTests featureTests dashboardTests)
        target_include_directories(${test_target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
        set_target_properties(${test_target} PROPERTIES WIN32_EXECUTABLE FALSE)
        qt_add_resources(${test_target} ${test_target}_qml
            PREFIX /qt/qml/Hopper
            FILES ${qml_sources} ${resources} ${app_qml_dir}/qmldir
        )
        target_link_libraries(${test_target} PRIVATE Qt6::Quick Qt6::Sql Qt6::Svg Qt6::Widgets ${HOPPER_ZLIB_TARGET} Qt6::Test)
    endforeach()
    add_test(NAME sidebar COMMAND sideBarTests)
    add_test(NAME settings COMMAND settingsTests)
    add_test(NAME features COMMAND featureTests)
    add_test(NAME dashboard COMMAND dashboardTests)
    set_tests_properties(features dashboard PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
        TIMEOUT 60
    )
    set_tests_properties(settings PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
        TIMEOUT 30
    )
    add_test(NAME sidebar_initial_favorites COMMAND sideBarTests)
    set_tests_properties(sidebar_initial_favorites PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;HOPPER_SIDEBAR_SCENARIO=initial"
        TIMEOUT 30
    )
    option(HOPPER_TEST_NATIVE_RENDERING "Test image effects using a visible native Qt window" OFF)
    if(WIN32 AND HOPPER_TEST_NATIVE_RENDERING)
        add_test(NAME sidebar_initial_favorites_native COMMAND sideBarTests)
        set_tests_properties(sidebar_initial_favorites_native PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=windows;QT_QUICK_BACKEND=rhi;QSG_RHI_BACKEND=d3d11;HOPPER_SIDEBAR_SCENARIO=initial;HOPPER_TEST_SCREENSHOT_DIR=${CMAKE_CURRENT_BINARY_DIR}"
            TIMEOUT 30
        )
    endif()
    set_tests_properties(sidebar PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
        TIMEOUT 30
    )
    foreach(scenario fresh populated settings_failure database_failure shutdown)
        add_test(NAME bootstrap_${scenario} COMMAND bootstrapTests)
        set_tests_properties(bootstrap_${scenario} PROPERTIES
            ENVIRONMENT "HOPPER_TEST_SCENARIO=${scenario};QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
            TIMEOUT 30
        )
    endforeach()
endif()

include(GNUInstallDirs)
install(TARGETS appHopper
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
