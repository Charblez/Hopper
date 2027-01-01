//---------------------------------------------------------------------------
// Filename: ClientTests.cpp
// Author: Charles Bassani
// Description: Runs the client and account tests that need no window
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QStandardPaths>

#include "tests/client/ClientInstallTests.h"
#include "tests/client/ClientLaunchTests.h"
#include "tests/client/ClientModelTests.h"
#include "tests/client/GameFileTests.h"
#include "tests/client/VersionProfileTests.h"
#include "tests/support/TestRunner.h"

//---------------------------------------------------------------------------
// Main
//---------------------------------------------------------------------------
int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);

    ClientModelTests clientModelTests;
    VersionProfileTests versionProfileTests;
    GameFileTests gameFileTests;
    ClientInstallTests clientInstallTests;
    ClientLaunchTests clientLaunchTests;
    return runTestClasses({&clientModelTests, &versionProfileTests, &gameFileTests, &clientInstallTests,
                           &clientLaunchTests}, argc, argv);
}
