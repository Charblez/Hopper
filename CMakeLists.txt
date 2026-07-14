cmake_minimum_required(VERSION 3.16)

project(appHopper_Rewrite VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Network Sql)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appHopper_Rewrite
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

    src/server/FlavorInfo.h
    src/server/ServerInfo.h
    src/server/VersionInfo.h
    src/server/VersionManifestManager.h
    src/server/VersionManifestManager.cpp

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
)

qt_add_qml_module(appHopper_Rewrite
    URI Hopper_Rewrite
    VERSION 1.0
    QML_FILES
        qml/core/Main.qml

        qml/primitives/StyledButton.qml
        qml/primitives/StyledCheckBox.qml
        SOURCES src/server/VanillaManifestHandler.h src/server/VanillaManifestHandler.cpp
        SOURCES src/server/FlavorManifestHandler_Base.h

)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appHopper_Rewrite PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appHopper_Rewrite
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appHopper_Rewrite PRIVATE
    Qt6::Quick
    Qt6::Sql
)

include(GNUInstallDirs)
install(TARGETS appHopper_Rewrite
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
