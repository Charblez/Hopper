//---------------------------------------------------------------------------
// Filename: ClientTests.cpp
// Author: Charles Bassani
// Description: Runs the client and account tests that need no window
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QStandardPaths>

#include "tests/client/ClientInstallTests.h"
#include "tests/client/ClientLaunchTests.h"
#include "tests/client/AccountSessionTests.h"
#include "tests/client/AccountSignInTests.h"
#include "tests/client/ClientManagerTests.h"
#include "tests/client/ClientModelTests.h"
#include "tests/client/GameFileTests.h"
#include "tests/client/LiveClientTests.h"
#include "tests/client/VersionProfileTests.h"
#include "tests/client/FabricLoaderTests.h"
#include "tests/client/ForgeLoaderTests.h"
#include "tests/support/FakeMinecraft.h"
#include "tests/support/FakeProcessor.h"
#include "tests/support/TestRunner.h"

//---------------------------------------------------------------------------
// Main
//---------------------------------------------------------------------------
int main(int argc, char** argv)
{
    if(const std::optional<int> exitCode = runFakeMinecraft(argc, argv)) return *exitCode;
    if(const std::optional<int> exitCode = runFakeProcessor(argc, argv)) return *exitCode;

    QCoreApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);

    AccountSignInTests accountSignInTests;
    AccountSessionTests accountSessionTests;
    LiveClientTests liveClientTests;
    ClientManagerTests clientManagerTests;
    ClientModelTests clientModelTests;
    VersionProfileTests versionProfileTests;
    GameFileTests gameFileTests;
    ClientInstallTests clientInstallTests;
    ClientLaunchTests clientLaunchTests;
    FabricLoaderTests fabricLoaderTests;
    ForgeLoaderTests forgeLoaderTests;
    return runTestClasses({&clientManagerTests,
                           &clientModelTests,
                           &versionProfileTests,
                           &gameFileTests,
                           &clientInstallTests,
                           &clientLaunchTests,
                           &fabricLoaderTests,
                           &forgeLoaderTests,
                           &accountSignInTests,
                           &accountSessionTests,
                           &liveClientTests}, argc, argv);
}
