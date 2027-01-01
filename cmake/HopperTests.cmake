# Test executables and their ctest registrations. Included (not add_subdirectory'd)
# because the qmldir resource alias is a directory-scoped source property.

enable_testing()
find_package(Qt6 REQUIRED COMPONENTS Test)
set(test_sources ${sources})
list(REMOVE_ITEM test_sources src/core/main.cpp)
qt_add_executable(bootstrapTests ${test_sources} tests/BootstrapperTests.cpp)
qt_add_executable(sideBarTests ${test_sources}
    tests/SideBarTests.cpp
    tests/sidebar/ClientModeTests.cpp
    tests/support/QmlTestUtils.cpp
)
qt_add_executable(settingsTests ${test_sources}
    tests/SettingsTests.cpp
    tests/settings/DesktopIntegrationTests.cpp
    tests/settings/PlayerCommandTests.cpp
    tests/settings/ServerProcessTests.cpp
    tests/settings/ServerSafetyTests.cpp
    tests/settings/SettingsPageTests.cpp
    tests/support/FakeJava.cpp
    tests/support/TestFiles.cpp
    tests/support/TestRunner.cpp
)
qt_add_executable(featureTests ${test_sources}
    tests/FeatureTests.cpp
    tests/features/CommandTreeTests.cpp
    tests/features/ConsoleLogTests.cpp
    tests/features/DownloadTests.cpp
    tests/features/FlavorTests.cpp
    tests/features/LaunchTests.cpp
    tests/features/LiveTests.cpp
    tests/features/PlayerDataTests.cpp
    tests/features/PropertiesTests.cpp
    tests/features/ZipArchiveTests.cpp
    tests/support/StaticHttpServer.cpp
    tests/support/TestFiles.cpp
    tests/support/TestRunner.cpp
    tests/support/VersionLists.cpp
    tests/support/ZipBuilder.cpp
)
qt_add_executable(clientTests ${test_sources}
    tests/ClientTests.cpp
    tests/client/ClientInstallTests.cpp
    tests/client/ClientLaunchTests.cpp
    tests/client/ClientManagerTests.cpp
    tests/client/ClientModelTests.cpp
    tests/client/GameFileTests.cpp
    tests/client/LiveClientTests.cpp
    tests/client/VersionProfileTests.cpp
    tests/client/FabricLoaderTests.cpp
    tests/client/ForgeFixture.cpp
    tests/client/ForgeLoaderTests.cpp
    tests/client/AccountSessionTests.cpp
    tests/client/AccountSignInTests.cpp
    tests/support/FakeAccount.cpp
    tests/support/FakeHttpServer.cpp
    tests/support/FakeMinecraft.cpp
    tests/support/FakeProcessor.cpp
    tests/support/TestFiles.cpp
    tests/support/TestRunner.cpp
    tests/support/ZipBuilder.cpp
)
qt_add_executable(dashboardTests ${test_sources}
    tests/DashboardTests.cpp
    tests/dashboard/ClientPageTests.cpp
    tests/dashboard/ConsoleTabTests.cpp
    tests/dashboard/DashboardTabsTests.cpp
    tests/dashboard/ModsTests.cpp
    tests/dashboard/NewInstancePopupTests.cpp
    tests/dashboard/PlayersTabTests.cpp
    tests/dashboard/SignInPopupTests.cpp
    tests/dashboard/StyleTests.cpp
    tests/support/DashboardFixture.cpp
    tests/support/FakeAccount.cpp
    tests/support/FakeHttpServer.cpp
    tests/support/QmlTestUtils.cpp
    tests/support/TestFiles.cpp
    tests/support/TestRunner.cpp
)
# Reuse the app's module description without generating a second Hopper
# module (which would overwrite the app's generated registration resources).
get_target_property(app_qml_dir appHopper QT_QML_MODULE_OUTPUT_DIRECTORY)
set_source_files_properties(${app_qml_dir}/qmldir PROPERTIES QT_RESOURCE_ALIAS qmldir)
foreach(test_target bootstrapTests sideBarTests settingsTests featureTests clientTests dashboardTests)
    target_include_directories(${test_target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${test_target} PROPERTIES WIN32_EXECUTABLE FALSE)
    qt_add_resources(${test_target} ${test_target}_qml
        PREFIX /qt/qml/Hopper
        FILES ${qml_sources} ${resources} ${app_qml_dir}/qmldir
    )
    target_link_libraries(${test_target} PRIVATE Qt6::Quick Qt6::Sql Qt6::Svg Qt6::Widgets ${HOPPER_ZLIB_TARGET} qt6keychain Qt6::Test)
    hopper_enable_warnings(${test_target})
endforeach()
# The test executables bundle the QML themselves, so only the app can show that
# its own module loads.
add_test(NAME app_startup COMMAND appHopper --check-startup)
set_tests_properties(app_startup PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 30
)
add_test(NAME sidebar COMMAND sideBarTests)
add_test(NAME settings COMMAND settingsTests)
add_test(NAME features COMMAND featureTests)
add_test(NAME clients COMMAND clientTests)
add_test(NAME dashboard COMMAND dashboardTests)
set_tests_properties(features clients dashboard PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 60
)
set_tests_properties(settings PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 30
)
add_test(NAME sidebar_clients COMMAND sideBarTests)
set_tests_properties(sidebar_clients PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;HOPPER_SIDEBAR_SCENARIO=clients"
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
