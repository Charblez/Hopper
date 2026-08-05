cmake_minimum_required(VERSION 3.16)

project(Hopper VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Network Sql)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appHopper
    src/core/_Formatting_h.txt
    src/core/_Formatting_cpp.txt
    src/core/_Formatting_qml.txt
    src/core/AppConfig.h
    src/core/AppConfigManager.h
    src/core/AppConfigManager.cpp
    src/core/FileSystemStager.h
    src/core/FileSystemStager.cpp
    src/core/JsonAppConfigHandler.h
    src/core/JsonAppConfigHandler.cpp
    src/core/Logging.h
    src/core/Logging.cpp
    src/core/main.cpp

    src/theme/JsonThemeHandler.h
    src/theme/JsonThemeHandler.cpp
    src/theme/Theme.h
    src/theme/ThemeManager.h
    src/theme/ThemeManager.cpp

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

    src/version/VersionInfo.h
    src/version/VersionManifestManager.h
    src/version/VersionManifestManager.cpp
    src/version/VersionListModel.h
    src/version/VersionListModel.cpp
    src/version/VersionListFilterProxyModel.h
    src/version/VersionListFilterProxyModel.cpp

    src/network/NetworkConnectionManager.h
    src/network/NetworkConnectionManager.cpp
    src/network/NetworkAccessManager.h
    src/network/NetworkAccessManager.cpp
    src/network/NetworkTicket.h
    src/network/NetworkTicket.cpp
    src/network/NetworkBatch.h
    src/network/NetworkBatch.cpp

    src/database/DatabaseManager.h
    src/database/DatabaseManager.cpp

    src/flavor/FlavorInfo.h
    src/flavor/FlavorManifestHandler_Base.h
    src/flavor/FlavorJarDownloader_Base.h

    src/vanilla/VanillaJarDownloader.h
    src/vanilla/VanillaJarDownloader.cpp
    src/vanilla/VanillaManifestHandler.h
    src/vanilla/VanillaManifestHandler.cpp

    tests/Tests.h
)

qt_add_qml_module(appHopper
    URI Hopper
    VERSION 1.0
    QML_FILES
        qml/core/Main.qml

        qml/primitives/StyledButton.qml
        qml/primitives/StyledCheckBox.qml

        qml/pages/HomePage.qml
        QML_FILES qml/primitives/HorizontalSpacer.qml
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
)

include(GNUInstallDirs)
install(TARGETS appHopper
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
