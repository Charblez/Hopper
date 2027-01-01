cmake_minimum_required(VERSION 3.16)

project(Hopper VERSION 0.1.2 LANGUAGES CXX)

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

include(cmake/HopperSources.cmake)
include(cmake/HopperQml.cmake)
include(cmake/HopperWarnings.cmake)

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
    include(cmake/HopperWindowsResources.cmake)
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

set(HOPPER_PLATFORM_LIBS)
if(WIN32)
    list(APPEND HOPPER_PLATFORM_LIBS advapi32)
elseif(APPLE)
    list(APPEND HOPPER_PLATFORM_LIBS "-framework Security" "-framework CoreFoundation")
endif()

target_link_libraries(appHopper PRIVATE
    Qt6::Quick
    Qt6::Sql
    Qt6::Svg
    Qt6::Widgets
    ${HOPPER_ZLIB_TARGET}
    ${HOPPER_PLATFORM_LIBS}
)
hopper_enable_warnings(appHopper)

option(HOPPER_BUILD_TESTS "Build integration tests" OFF)
if(HOPPER_BUILD_TESTS)
    include(cmake/HopperTests.cmake)
endif()

include(GNUInstallDirs)
install(TARGETS appHopper
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
