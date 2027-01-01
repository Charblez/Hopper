//---------------------------------------------------------------------------
// Filename: LiveClientTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LiveClientTests.h"
//---------------------------------------------------------------------------

#include <QNetworkProxy>
#include <QtTest>

#include "src/account/AccountManager.h"
#include "src/client/ClientManager.h"
#include "src/client/GamePaths.h"
#include "src/core/SettingsManager.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Setup
//---------------------------------------------------------------------------
void LiveClientTests::initTestCase()
{
    if(!qEnvironmentVariableIsSet("HOPPER_TEST_LIVE")) QSKIP("Set HOPPER_TEST_LIVE=1 to start real Minecraft clients.");
    QNetworkProxyFactory::setUseSystemConfiguration(true);
    GamePaths::setRoot(m_folder.filePath("minecraft"));
    SettingsManager::instance().appSettings()->setClientsDir(m_folder.filePath("clients"));
    ClientManager::instance().reset();
    AccountManager::instance().useDeveloperAccount("Tester");
}

void LiveClientTests::cleanupTestCase()
{
    GamePaths::setRoot({});
    AccountManager::instance().signOut();
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void LiveClientTests::liveClients_data()
{
    QTest::addColumn<FlavorInfo::eFlavors>("flavor");
    QTest::addColumn<QString>("version");
    QTest::newRow("Vanilla 1.21.4") << FlavorInfo::VANILLA << QString("1.21.4");
    QTest::newRow("Vanilla 1.16.5") << FlavorInfo::VANILLA << QString("1.16.5");
    QTest::newRow("Vanilla 1.12.2") << FlavorInfo::VANILLA << QString("1.12.2");
    QTest::newRow("Vanilla 1.8.9") << FlavorInfo::VANILLA << QString("1.8.9");
    QTest::newRow("Fabric 1.21.4") << FlavorInfo::FABRIC << QString("1.21.4");
    QTest::newRow("NeoForge 1.21.1") << FlavorInfo::NEOFORGE << QString("1.21.1");
    QTest::newRow("Forge 1.21.4") << FlavorInfo::FORGE << QString("1.21.4");
    QTest::newRow("Forge 1.20.1") << FlavorInfo::FORGE << QString("1.20.1");
}

//Needs a display; HOPPER_TEST_JOIN=host:port also joins a server in offline mode
void LiveClientTests::liveClients()
{
    QFETCH(FlavorInfo::eFlavors, flavor);
    QFETCH(QString, version);
    ClientManager& manager = ClientManager::instance();
    VersionInfo info;
    info.version = version;
    manager.createClient(QTest::currentDataTag(), info, flavor, {}, {}, 512, 2048);
    GameInstanceListModel* model = manager.clientListModel();
    auto* client = model->data(model->index(model->rowCount() - 1), GameInstanceListModel::MODEL_DATA_ROLE).value<Client*>();
    QVERIFY(client);
    QTRY_VERIFY_WITH_TIMEOUT(!client->busy(), 15 * 60 * 1000);
    QVERIFY2(client->statusMessage().isEmpty(), qPrintable(client->statusMessage()));

    //The last thing every version logs before its title screen
    const QString log = client->dir().filePath("logs/latest.log");

    //Minecraft asks about the narrator before it joins for the first time
    writeFile(client->dir().filePath("options.txt"), "onboardAccessibility:false\n");
    manager.launchClient(client->id(), qEnvironmentVariable("HOPPER_TEST_JOIN"));
    QTRY_VERIFY_WITH_TIMEOUT(readFile(log).contains("textures-atlas") || readFile(log).contains("textures/atlas/blocks")
                             || (client->status() != Client::RUNNING && !client->busy()), 5 * 60 * 1000);
    QTest::qWait(qEnvironmentVariableIntValue("HOPPER_TEST_LIVE_WAIT_MS"));
    const bool running = client->status() == Client::RUNNING;
    QVERIFY2(running, readFile(client->dir().filePath("logs/launcher.log")).right(4000).constData());
    QVERIFY(readFile(log).contains("Setting user: Tester"));

    manager.stopClient(client->id());
    QTRY_COMPARE_WITH_TIMEOUT(client->status(), Client::STOPPED, 30000);
}
