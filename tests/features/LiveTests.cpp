//---------------------------------------------------------------------------
// Filename: LiveTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LiveTests.h"
//---------------------------------------------------------------------------

#include <QNetworkProxy>
#include <QTemporaryDir>
#include <QtTest>

#include "src/console/CommandDataGenerator.h"
#include "src/console/CommandTree.h"
#include "src/database/DatabaseManager.h"
#include "src/flavor/FlavorManifestHandler_Base.h"
#include "src/flavor/FlavorRegistry.h"
#include "src/server/ServerLaunchResolver.h"
#include "src/vanilla/VanillaJarDownloader.h"
#include "tests/support/TestFiles.h"
#include "tests/support/VersionLists.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void LiveTests::liveFlavors_data()
{
    QTest::addColumn<int>("flavor");
    QTest::addColumn<QString>("version");
    for(FlavorInfo::eFlavors flavor : FlavorRegistry::flavors())
    {
        //BuildTools takes several minutes and needs Git
        if(flavor == FlavorInfo::SPIGOT && !qEnvironmentVariableIsSet("HOPPER_TEST_LIVE_SPIGOT")) continue;
        QTest::newRow(qPrintable(FlavorInfo{flavor}.flavorString())) << int(flavor) << QString("1.21.4");
    }
}

//Opt-in: talks to the real flavor APIs and runs real installers
void LiveTests::liveFlavors()
{
    if(!qEnvironmentVariableIsSet("HOPPER_TEST_LIVE")) QSKIP("Set HOPPER_TEST_LIVE=1 to test against the real flavor APIs.");
    QFETCH(int, flavor);
    QFETCH(QString, version);
    const auto eFlavor = static_cast<FlavorInfo::eFlavors>(flavor);
    QNetworkProxy::setApplicationProxy(QNetworkProxy::DefaultProxy);
    QVERIFY(DatabaseManager::instance().init());

    QScopedPointer<FlavorManifestHandler_Base> handler(FlavorRegistry::createManifestHandler(eFlavor));
    QSignalSpy updated(handler.data(), &FlavorManifestHandler_Base::manifestUpdated);
    QSignalSpy failed(handler.data(), &FlavorManifestHandler_Base::manifestUpdateFailed);
    handler->updateManifest();
    QTRY_VERIFY_WITH_TIMEOUT(updated.count() + failed.count() > 0, 60000);
    QVERIFY2(failed.isEmpty(), failed.isEmpty() ? "" : qPrintable(failed.first().first().toString()));

    QList<VersionInfo> versions;
    QVERIFY(DatabaseManager::instance().getVersionList(versions, eFlavor));
    QVERIFY2(versionsOf(versions).contains(version), qPrintable(versionsOf(versions).mid(0, 10).join(", ")));

    if(!FlavorInfo{eFlavor}.secondaryName().isEmpty())
    {
        QSignalSpy secondaries(handler.data(), &FlavorManifestHandler_Base::secondariesFetched);
        handler->fetchSecondaries(version);
        QTRY_VERIFY_WITH_TIMEOUT(secondaries.count() == 1, 60000);
        QVERIFY(!secondaries.first().at(1).toStringList().isEmpty());
    }

    QTemporaryDir directory;
    QScopedPointer<FlavorJarDownloader_Base> downloader(FlavorRegistry::createJarDownloader(eFlavor));
    QSignalSpy done(downloader.data(), &FlavorJarDownloader_Base::jarDownloaded);
    QSignalSpy downloadFailed(downloader.data(), &FlavorJarDownloader_Base::jarDownloadFailed);
    downloader->download({version, QDir(directory.path()), FlavorInfo{eFlavor}, {}});
    QTRY_VERIFY_WITH_TIMEOUT(done.count() + downloadFailed.count() > 0, 15 * 60 * 1000);
    QVERIFY2(downloadFailed.isEmpty(), downloadFailed.isEmpty() ? "" : qPrintable(downloadFailed.first().first().toString()));
    QVERIFY(ServerLaunchResolver::hasLaunchTarget(QDir(directory.path()), eFlavor));
    qInfo() << FlavorInfo{eFlavor}.flavorString() << "installed:" << downloader->resolvedFlavorInfo().build
            << downloader->resolvedFlavorInfo().loader
            << ServerLaunchResolver::targetArguments(QDir(directory.path()), eFlavor);
}

//Opt-in: downloads vanilla and runs Minecraft's data generator
void LiveTests::liveCommandData()
{
    if(!qEnvironmentVariableIsSet("HOPPER_TEST_LIVE")) QSKIP("Set HOPPER_TEST_LIVE=1 to run the real data generator.");
    QNetworkProxy::setApplicationProxy(QNetworkProxy::DefaultProxy);

    QTemporaryDir directory;
    const QDir dir(directory.path());
    QVERIFY(dir.mkpath("jar"));
    VanillaJarDownloader downloader;
    QSignalSpy done(&downloader, &FlavorJarDownloader_Base::jarDownloaded);
    downloader.download({"1.21.4", QDir(dir.filePath("jar")), {}, {}});
    QTRY_VERIFY_WITH_TIMEOUT(done.count() == 1, 5 * 60 * 1000);

    CommandDataGenerator generator;
    QSignalSpy finished(&generator, &CommandDataGenerator::finished);
    QSignalSpy failed(&generator, &CommandDataGenerator::failed);
    generator.generate(dir.filePath("jar/server.jar"), dir.filePath("work"), "java");
    QTRY_VERIFY_WITH_TIMEOUT(finished.count() + failed.count() > 0, 5 * 60 * 1000);
    QVERIFY2(failed.isEmpty(), failed.isEmpty() ? "" : qPrintable(failed.first().first().toString()));

    CommandTree tree;
    QVERIFY(tree.load(readFile(finished.first().at(0).toString()), readFile(finished.first().at(1).toString())));
    QVERIFY(tree.suggest("gamemode ").contains("creative"));
    QVERIFY(tree.suggest("give @p diamond_sw").contains("minecraft:diamond_sword"));
}
