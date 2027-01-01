//---------------------------------------------------------------------------
// Filename: PlayerCommandTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerCommandTests.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "src/core/SettingsManager.h"
#include "src/players/PlayerManager.h"
#include "src/server/ServerManager.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void PlayerCommandTests::commandsAreConfirmedByTheServer()
{
    const QDir dir(m_root.filePath("servers/Players"));
    writeFile(dir.filePath("server.jar"), "jar");
    writeFile(dir.filePath("eula.txt"), "eula=true\n");
    writeFile(dir.filePath("world/level.dat"), "x");
    writeFile(dir.filePath("server.properties"), "level-name=world\nwhite-list=false\n");
    writeFile(dir.filePath("metadata.json"), QJsonDocument(QJsonObject{
        {"server_name", "Players"}, {"version", "1.21.4"}, {"release_type", 0}, {"release_time", ""},
        {"flavor", FlavorInfo::VANILLA}, {"build", -1}, {"loader", ""}, {"installer", ""}, {"created_at", ""},
        {"java_binary", QCoreApplication::applicationFilePath()}, {"java_args", QJsonArray{"--player-server"}},
        {"java_xms", 512}, {"java_xmx", 512}, {"favorited", false}}).toJson());

    QVERIFY(SettingsManager::instance().init());
    SettingsManager::instance().appSettings()->setServersDir(m_root.filePath("servers"));
    ServerManager& servers = ServerManager::instance();
    servers.reset();
    auto* p_list = servers.serverListModel();
    QCOMPARE(p_list->rowCount(), 1);
    Server* server = p_list->data(p_list->index(0), GameInstanceListModel::MODEL_DATA_ROLE).value<Server*>();

    PlayerManager manager;
    manager.setServer(server);
    QSignalSpy finished(&manager, &PlayerManager::actionFinished);
    servers.startServer(server->id());
    QTRY_COMPARE(server->status(), Server::RUNNING);
    QTRY_COMPARE(server->onlinePlayers(), QStringList({"Steve"}));

    const QString key = "069a79f444e94726a5befca90e38aaf5";
    manager.setSelectedKey(key);
    QCOMPARE(manager.selected()["chat"].toList().size(), 1);

    //The stand-in writes ops.json like a real server does
    manager.setOp(key, true);
    QVERIFY(manager.busy());
    QTRY_COMPARE(finished.count(), 1);
    QVERIFY(finished.last()[0].toBool());
    QVERIFY(manager.selected()["op"].toBool());
    QVERIFY(!manager.busy());

    manager.kick(key, "bye\nstop");
    QTRY_COMPARE(finished.count(), 2);
    QVERIFY(finished.last()[0].toBool());
    QCOMPARE(server->status(), Server::RUNNING);    //The reason stayed a reason
    QVERIFY(servers.consoleText(server->id()).contains("> kick Steve bye stop"));

    //It ignores bans, as a server with its own ban plugin would
    manager.ban(key, {});
    QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 3, 8000);
    QVERIFY(!finished.last()[0].toBool());
    QVERIFY(!manager.busy());

    servers.writeToProcess(server->id(), "join");
    QTRY_COMPARE(server->onlinePlayerCount(), 1);
    servers.stopServer(server->id());
    QTRY_COMPARE(server->status(), Server::STOPPED);
    QCOMPARE(server->onlinePlayerCount(), 0);
    QVERIFY(readFile(dir.filePath("hopper_players.json")).contains("Steve"));
}
