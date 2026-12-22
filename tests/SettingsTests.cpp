//---------------------------------------------------------------------------
// Filename: SettingsTests.cpp
// Author: Charles Bassani
// Description: Runs the settings, server process and desktop tests
//---------------------------------------------------------------------------

#include <QApplication>
#include <QDir>
#include <QStandardPaths>
#include <QUuid>

#include "src/server/ServerManager.h"
#include "tests/settings/DesktopIntegrationTests.h"
#include "tests/settings/PlayerCommandTests.h"
#include "tests/settings/ServerProcessTests.h"
#include "tests/settings/ServerSafetyTests.h"
#include "tests/settings/SettingsPageTests.h"
#include "tests/support/FakeJava.h"
#include "tests/support/TestRunner.h"

//---------------------------------------------------------------------------
// Main
//---------------------------------------------------------------------------
int main(int argc, char** argv)
{
    if(const auto exitCode = runFakeJava(argc, argv)) return *exitCode;

    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    app.setOrganizationName("HopperSettingsTests");
    app.setApplicationName(QUuid::createUuid().toString(QUuid::WithoutBraces));

    ServerProcessTests serverProcessTests;
    SettingsPageTests settingsPageTests;
    DesktopIntegrationTests desktopIntegrationTests;
    ServerSafetyTests serverSafetyTests;
    PlayerCommandTests playerCommandTests;
    const int result = runTestClasses({&serverProcessTests,
                                      &settingsPageTests,
                                      &desktopIntegrationTests,
                                      &serverSafetyTests,
                                      &playerCommandTests}, argc, argv);
    ServerManager::instance().shutdown();
    QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).removeRecursively();
    return result;
}
