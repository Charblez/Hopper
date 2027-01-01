//---------------------------------------------------------------------------
// Filename: FeatureTests.cpp
// Author: Charles Bassani
// Description: Runs the backend tests that need no window
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QStandardPaths>

#include "tests/features/CommandTreeTests.h"
#include "tests/features/ConsoleLogTests.h"
#include "tests/features/DownloadTests.h"
#include "tests/features/FlavorTests.h"
#include "tests/features/LaunchTests.h"
#include "tests/features/LiveTests.h"
#include "tests/features/ModSafetyTests.h"
#include "tests/features/ModWebTests.h"
#include "tests/features/ModWorkflowTests.h"
#include "tests/features/NetSecurityTests.h"
#include "tests/features/PlayerDataTests.h"
#include "tests/features/PlayerPerfTests.h"
#include "tests/features/PropertiesTests.h"
#include "tests/features/RamPerfTests.h"
#include "tests/features/ZipArchiveTests.h"
#include "tests/support/TestRunner.h"

//---------------------------------------------------------------------------
// Main
//---------------------------------------------------------------------------
int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);

    FlavorTests flavorTests;
    LaunchTests launchTests;
    PropertiesTests propertiesTests;
    CommandTreeTests commandTreeTests;
    ConsoleLogTests consoleLogTests;
    ZipArchiveTests zipArchiveTests;
    ModSafetyTests modSafetyTests;
    ModWebTests modWebTests;
    ModWorkflowTests modWorkflowTests;
    LiveTests liveTests;
    PlayerDataTests playerDataTests;
    PlayerPerfTests playerPerfTests;
    RamPerfTests ramPerfTests;
    DownloadTests downloadTests;
    NetSecurityTests netSecurityTests;
    return runTestClasses({&flavorTests,
                           &launchTests,
                           &propertiesTests,
                           &commandTreeTests,
                           &consoleLogTests,
                           &zipArchiveTests,
                           &modSafetyTests,
                           &modWebTests,
                           &modWorkflowTests,
                           &liveTests,
                           &playerDataTests,
                           &playerPerfTests,
                           &ramPerfTests,
                           &downloadTests,
                           &netSecurityTests}, argc, argv);
}
