cmake_minimum_required(VERSION 3.16)

project(Hopper VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Network Sql Svg)

qt_standard_project_setup(REQUIRES 6.8)



set(sources
    #core
        src/core/_Formatting_h.txt
        src/core/_Formatting_cpp.txt
        src/core/_Formatting_qml.txt
        src/core/AppSettings.h
        src/core/SettingsManager.h
        src/core/SettingsManager.cpp
        src/core/FileSystemStager.h
        src/core/FileSystemStager.cpp
        src/core/JsonSettingsHandler.h
        src/core/JsonSettingsHandler.cpp
        src/core/Logging.h
        src/core/Logging.cpp
        src/core/main.cpp
        src/core/DefaultsSettings.h
        src/core/HomePageSettings.h
        src/core/NetworkSettings.h
        src/core/JsonUtils.h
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
        src/server/ServerManager.h
        src/server/ServerManager.cpp
        src/server/ServerListModel.h
        src/server/ServerListModel.cpp
        src/server/ServerListProxyModel.h
        src/server/ServerListProxyModel.cpp
    #version
        src/version/VersionInfo.h
        src/version/VersionManifestManager.h
        src/version/VersionManifestManager.cpp
        src/version/VersionListModel.h
        src/version/VersionListModel.cpp
        src/version/VersionListFilterProxyModel.h
        src/version/VersionListFilterProxyModel.cpp
    #network
        src/network/NetworkConnectionManager.h
        src/network/NetworkConnectionManager.cpp
        src/network/NetworkAccessManager.h
        src/network/NetworkAccessManager.cpp
        src/network/NetworkTicket.h
        src/network/NetworkTicket.cpp
        src/network/NetworkBatch.h
        src/network/NetworkBatch.cpp
    #database
        src/database/DatabaseManager.h
        src/database/DatabaseManager.cpp
    #flavor
        src/flavor/FlavorInfo.h
        src/flavor/FlavorManifestHandler_Base.h
        src/flavor/FlavorJarDownloader_Base.h
    #vanilla
        src/vanilla/VanillaJarDownloader.h
        src/vanilla/VanillaJarDownloader.cpp
        src/vanilla/VanillaManifestHandler.h
        src/vanilla/VanillaManifestHandler.cpp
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
    #core
        qml/core/Main.qml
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
        qml/widgets/PageSelectorButton.qml
        qml/widgets/StartStopButton.qml
    #tabs
        qml/tabs/AppSettingsTab.qml
        qml/tabs/DefaultsSettingsTab.qml
        qml/tabs/ServerInfoTab.qml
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
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appHopper
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appHopper PRIVATE
    Qt6::Quick
    Qt6::Sql
    Qt6::Svg
)

include(GNUInstallDirs)
install(TARGETS appHopper
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
