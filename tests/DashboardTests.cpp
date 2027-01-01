//---------------------------------------------------------------------------
// Filename: DashboardTests.cpp
// Author: Charles Bassani
// Description: Runs the server dashboard and New Server popup tests
//---------------------------------------------------------------------------

#include <QApplication>
#include <QDir>
#include <QStandardPaths>
#include <QUuid>

#include "src/server/ServerManager.h"
#include "tests/dashboard/ClientPageTests.h"
#include "tests/dashboard/ConsoleTabTests.h"
#include "tests/dashboard/DashboardTabsTests.h"
#include "tests/dashboard/ModsTests.h"
#include "tests/dashboard/NewInstancePopupTests.h"
#include "tests/dashboard/PlayersTabTests.h"
#include "tests/dashboard/SignInPopupTests.h"
#include "tests/dashboard/StyleTests.h"
#include "tests/support/DashboardFixture.h"
#include "tests/support/TestRunner.h"

//---------------------------------------------------------------------------
// Main
//---------------------------------------------------------------------------
int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    app.setOrganizationName("HopperDashboardTests");
    app.setApplicationName(QUuid::createUuid().toString(QUuid::WithoutBraces));

    DashboardFixture fixture;
    DashboardTabsTests dashboardTabsTests(fixture);
    ConsoleTabTests consoleTabTests(fixture);
    NewInstancePopupTests newInstancePopupTests(fixture);
    ClientPageTests clientPageTests(fixture);
    PlayersTabTests playersTabTests(fixture);
    ModsTests modsTests(fixture);
    SignInPopupTests signInPopupTests(fixture);
    StyleTests styleTests;
    const int result = runTestClasses({&dashboardTabsTests,
                                      &consoleTabTests,
                                      &newInstancePopupTests,
                                      &clientPageTests,
                                      &playersTabTests,
                                      &modsTests,
                                      &signInPopupTests,
                                      &styleTests}, argc, argv);
    ServerManager::instance().shutdown();
    QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).removeRecursively();
    return result;
}
