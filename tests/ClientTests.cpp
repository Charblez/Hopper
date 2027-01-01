//---------------------------------------------------------------------------
// Filename: ClientTests.cpp
// Author: Charles Bassani
// Description: Runs the client and account tests that need no window
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QStandardPaths>

#include "tests/client/ClientModelTests.h"
#include "tests/client/FabricLoaderTests.h"
#include "tests/client/ForgeLoaderTests.h"
#include "tests/support/FakeProcessor.h"
#include "tests/support/TestRunner.h"

//---------------------------------------------------------------------------
// Main
//---------------------------------------------------------------------------
int main(int argc, char** argv)
{
    if(const std::optional<int> exitCode = runFakeProcessor(argc, argv)) return *exitCode;

    QCoreApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);

    ClientModelTests clientModelTests;
    FabricLoaderTests fabricLoaderTests;
    ForgeLoaderTests forgeLoaderTests;
    return runTestClasses({&clientModelTests, &fabricLoaderTests, &forgeLoaderTests}, argc, argv);
}
