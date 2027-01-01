//---------------------------------------------------------------------------
// Filename: PlayerDataTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerDataTests.h"
//---------------------------------------------------------------------------

#include <QBuffer>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "src/players/PlayerActivity.h"
#include "src/players/PlayerCommands.h"
#include "src/players/PlayerFilterProxyModel.h"
#include "src/players/PlayerIdentity.h"
#include "src/players/PlayerLogLine.h"
#include "src/players/PlayerManager.h"
#include "tests/support/StaticHttpServer.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    const QString STEVE_ID = "069a79f444e94726a5befca90e38aaf5";
    const QString STEVE_DASHED = "069a79f4-44e9-4726-a5be-fca90e38aaf5";
    const QString ALEX_ID = "853c80ef3c3749fdaa49938b674adae6";
    const QString ALEX_DASHED = "853c80ef-3c37-49fd-aa49-938b674adae6";

    QJsonArray jsonArray(const QString& path)
    {
        return QJsonDocument::fromJson(readFile(path)).array();
    }

    QByteArray skinPng(const QSize& size, bool slim)
    {
        QImage image(size, QImage::Format_ARGB32);
        image.fill(Qt::red);
        if(slim) image.setPixelColor(54, 25, Qt::transparent);
        QByteArray png;
        QBuffer buffer(&png);
        buffer.open(QIODevice::WriteOnly);
        image.save(&buffer, "PNG");
        return png;
    }
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void PlayerDataTests::logLines_data()
{
    QTest::addColumn<QString>("line");
    QTest::addColumn<int>("type");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("text");
    QTest::addColumn<QStringList>("names");

    const QString vanilla = "[12:00:00] [Server thread/INFO]: ";
    QTest::newRow("join") << vanilla + "Steve joined the game" << int(PlayerLogLine::JOINED) << "Steve" << "" << QStringList();
    QTest::newRow("bedrock join") << vanilla + ".Steve_1 joined the game" << int(PlayerLogLine::JOINED) << ".Steve_1" << "" << QStringList();
    QTest::newRow("forge join") << "[12:00:00] [Server thread/INFO] [minecraft/MinecraftServer]: Steve joined the game"
                                << int(PlayerLogLine::JOINED) << "Steve" << "" << QStringList();
    QTest::newRow("system chat join") << "[21:02:18] [Server thread/INFO]: System chat: Strix05 joined the game"
                                      << int(PlayerLogLine::JOINED) << "Strix05" << "" << QStringList();
    QTest::newRow("system chat join period") << "[10:01:33 INFO]: System chat: Steve joined the game."
                                             << int(PlayerLogLine::JOINED) << "Steve" << "" << QStringList();
    QTest::newRow("leave") << "[12:00:00 INFO]: Steve left the game" << int(PlayerLogLine::LEFT) << "Steve" << "" << QStringList();
    QTest::newRow("system chat leave") << "[21:04:08] [Server thread/INFO]: System chat: Strix05 left the game"
                                       << int(PlayerLogLine::LEFT) << "Strix05" << "" << QStringList();
    QTest::newRow("system chat list") << vanilla + "System chat: There are 2 of a max of 20 players online: Steve, Alex"
                                      << int(PlayerLogLine::ONLINE_LIST) << "" << "" << QStringList{"Steve", "Alex"};
    QTest::newRow("chat") << vanilla + "<Steve> hello there" << int(PlayerLogLine::CHAT) << "Steve" << "hello there" << QStringList();
    QTest::newRow("unsigned chat") << "[12:00:00] [Async Chat Thread - #0/INFO]: [Not Secure] <Steve> hi"
                                   << int(PlayerLogLine::CHAT) << "Steve" << "hi" << QStringList();
    QTest::newRow("id") << "[12:00:00] [User Authenticator #1/INFO]: UUID of player Steve is " + STEVE_DASHED
                        << int(PlayerLogLine::UUID) << "Steve" << STEVE_DASHED << QStringList();

    //Players can't fake events by quoting them
    QTest::newRow("chat quoting a leave") << vanilla + "<Steve> note: Alex left the game"
                                          << int(PlayerLogLine::CHAT) << "Steve" << "note: Alex left the game" << QStringList();
    QTest::newRow("chat quoting system chat") << vanilla + "<Steve> System chat: Alex left the game"
                                              << int(PlayerLogLine::CHAT) << "Steve" << "System chat: Alex left the game" << QStringList();
    QTest::newRow("plugin chat quoting a leave") << vanilla + "[Admin] Steve: Alex left the game"
                                                 << int(PlayerLogLine::NONE) << "" << "" << QStringList();
    QTest::newRow("no prefix") << "Steve joined the game" << int(PlayerLogLine::NONE) << "" << "" << QStringList();
}

void PlayerDataTests::logLines()
{
    QFETCH(QString, line);
    const PlayerLogLine parsed = PlayerLogLine::parse(line);
    QTEST(int(parsed.type), "type");
    QTEST(parsed.name, "name");
    QTEST(parsed.text, "text");
    QTEST(parsed.names, "names");
}

void PlayerDataTests::commandsStayOnOneLine()
{
    QCOMPARE(PlayerCommands::ban("Steve", " griefing\nop Alex\r\n"), "ban Steve griefing op Alex");
    QCOMPARE(PlayerCommands::kick("Steve", "\n"), "kick Steve");
    QCOMPARE(PlayerCommands::kick("Steve", QString("a") + QChar(0x2028) + "b"), "kick Steve a b");
    QVERIFY(PlayerCommands::cleanReason(QString(1000, 'x')).size() <= 200);

    QVERIFY(PlayerIdentity::isCommandSafe("Steve_1"));
    QVERIFY(PlayerIdentity::isCommandSafe(".Steve"));
    for(const char* name : {"", "@a", "Steve Alex", "Steve\n", "../x"}) QVERIFY(!PlayerIdentity::isCommandSafe(name));

    QCOMPARE(PlayerIdentity::normalizedUuid(STEVE_DASHED), STEVE_ID);
    QCOMPARE(PlayerIdentity::dashedUuid(STEVE_ID), STEVE_DASHED);
    QVERIFY(PlayerIdentity::normalizedUuid("../../evil").isEmpty());
    QVERIFY(!PlayerIdentity::isMojangAccount("00000000-0000-0000-0009-01f5df0a1b2c"));
}

void PlayerDataTests::listFilesKeepOtherEntries()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    const QString path = dir.filePath("ops.json");
    writeFile(path, "[{\"uuid\":\"" + ALEX_DASHED.toUtf8() + "\",\"name\":\"Alex\",\"level\":2,"
                    "\"bypassesPlayerLimit\":true,\"custom\":\"kept\"}]");

    QString error;
    QVERIFY(PlayerListFile::add(dir, PlayerListFile::OPS, STEVE_ID, "Steve", PlayerListFile::opDetails(3), &error));
    QJsonArray ops = jsonArray(path);
    QCOMPARE(ops.size(), 2);
    QCOMPARE(ops[0].toObject()["custom"].toString(), "kept");
    QCOMPARE(ops[0].toObject()["level"].toInt(), 2);
    QCOMPARE(ops[1].toObject()["uuid"].toString(), STEVE_DASHED);
    QCOMPARE(ops[1].toObject()["level"].toInt(), 3);

    //Someone else can hold a name now that another id used before
    QVERIFY(PlayerListFile::remove(dir, PlayerListFile::OPS, STEVE_ID, "Alex", &error));
    ops = jsonArray(path);
    QCOMPARE(ops.size(), 1);
    QCOMPARE(ops[0].toObject()["name"].toString(), "Alex");

    //Never write over a list that can't be read
    writeFile(path, "[{\"uuid\":");
    QVERIFY(!PlayerListFile::add(dir, PlayerListFile::OPS, STEVE_ID, "Steve", {}, &error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(readFile(path), "[{\"uuid\":");

    //Ban dates carry their own time zone
    writeFile(dir.filePath("banned-players.json"),
              "[{\"uuid\":\"" + STEVE_DASHED.toUtf8() + "\",\"name\":\"Steve\",\"expires\":\"2030-01-02 03:04:05 -0500\","
              "\"reason\":\"why\"},{\"name\":\"Alex\",\"expires\":\"forever\"}]");
    QList<PlayerListFile::Entry> bans;
    QVERIFY(PlayerListFile::read(dir, PlayerListFile::BANS, bans));
    QCOMPARE(bans[0].expires.toUTC(), QDateTime(QDate(2030, 1, 2), QTime(8, 4, 5), QTimeZone::UTC));
    QCOMPARE(bans[0].reason, "why");
    QVERIFY(!bans[1].expires.isValid());

    //Both places Minecraft has kept its player files
    writeFile(dir.filePath("server.properties"), "level-name=My World\n");
    writeFile(dir.filePath("My World/playerdata/" + STEVE_DASHED + ".dat"), "x");
    writeFile(dir.filePath("My World/players/data/" + ALEX_DASHED + ".dat"), "x");
    writeFile(dir.filePath("My World/playerdata/notes.dat"), "x");
    const QHash<QString, QDateTime> played = PlayerListFile::lastPlayed(dir);
    QCOMPARE(played.size(), 2);
    QVERIFY(played.value(STEVE_ID).isValid() && played.value(ALEX_ID).isValid());
}

void PlayerDataTests::historyCountsSessions()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    const QDateTime start = QDateTime(QDate(2026, 12, 1), QTime(12, 0), QTimeZone::UTC);

    PlayerHistory history;
    QVERIFY(history.load(dir));
    history.record({}, "Steve", start);
    history.record(STEVE_ID, "Steve", start.addSecs(60), 60);
    history.record(STEVE_ID, "Steve_Renamed", start.addSecs(100), 40);
    history.record(ALEX_ID, "Steve", start.addSecs(100));    //Took the old name
    QVERIFY(history.save(dir));

    PlayerHistory loaded;
    QVERIFY(loaded.load(dir));
    QCOMPARE(loaded.entries().size(), 2);
    const PlayerHistory::Entry steve = loaded.entries()[0];
    QCOMPARE(steve.uuid, STEVE_ID);
    QCOMPARE(steve.name, "Steve_Renamed");
    QCOMPARE(steve.playSeconds, 100);
    QCOMPARE(steve.firstSeen, start);
    QCOMPARE(steve.lastSeen, start.addSecs(100));
}

void PlayerDataTests::unreadableHistoryIsMovedAside()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    writeFile(dir.filePath(PlayerHistory::FILE_NAME), "not json");
    PlayerHistory history;
    QVERIFY(history.load(dir));
    QVERIFY(history.entries().isEmpty());
    QCOMPARE(readFile(dir.filePath("hopper_players.json.broken")), "not json");
}

void PlayerDataTests::playersAreMergedOnce()
{
    QTemporaryDir directory;
    Server server;
    server.setServerDir(QDir(directory.path()));
    server.setStatus(Server::STARTING);
    server.setStatus(Server::RUNNING);
    PlayerActivity* activity = server.playerActivity();
    activity->processLine(PlayerLogLine::parse("[12:00:00 INFO]: UUID of player Steve is " + STEVE_DASHED));
    server.setOnlinePlayers({"Steve"});
    activity->processLine(PlayerLogLine::parse("[12:00:00 INFO]: <Steve> hi"));
    activity->processLine(PlayerLogLine::parse("[12:00:00 INFO]: <Nobody> hi"));
    QCOMPARE(activity->chatOf("steve").size(), 1);
    QVERIFY(activity->chatOf("Nobody").isEmpty());

    const QDateTime past = QDateTime::currentDateTime().addDays(-1);
    PlayerRecord::Lists lists;
    lists.cached = {{STEVE_ID, "Steve", {}, {}}, {ALEX_ID, "Alex", {}, {}}};
    lists.lastPlayed = {{STEVE_ID, past}, {ALEX_ID, past}};
    lists.ops = {{STEVE_ID, "OldSteve", {}, {}}};
    lists.whitelisted = {{{}, "alex", {}, {}}};
    lists.banned = {{ALEX_ID, "Alex", "expired", past}, {{}, "Griefer", "bad", {}}};

    const QList<PlayerRecord> players = PlayerRecord::collect(lists, server.onlinePlayers(), activity);
    QCOMPARE(players.size(), 3);
    QCOMPARE(players[0].name, "Steve");
    QVERIFY(players[0].online && players[0].op && !players[0].whitelisted);
    QVERIFY(players[0].sessionStart.isValid());
    QVERIFY(players[0].firstSeen.isValid());
    QVERIFY(players[1].whitelisted && !players[1].banned && !players[1].online);
    QVERIFY(players[0].lastSeen > past);
    QCOMPARE(players[1].lastSeen, past);
    QVERIFY(players[2].banned);
    QCOMPARE(players[2].banReason, "bad");
    QCOMPARE(players[2].key(), "name:griefer");

    //Stopping writes the history straight away
    server.setOnlinePlayers({});
    server.setStatus(Server::STOPPED);
    QVERIFY(readFile(directory.filePath(PlayerHistory::FILE_NAME)).contains(STEVE_DASHED.toUtf8()));
    QVERIFY(!readFile(directory.filePath(PlayerHistory::FILE_NAME)).contains("hi"));
}

void PlayerDataTests::sortingAndFilters()
{
    PlayerRecord online, op, banned, listed;
    online.name = "Zed";
    online.online = true;
    op.name = "bob";
    op.op = true;
    banned.name = "Al";
    banned.banned = true;
    listed.name = "Cat";
    listed.whitelisted = true;

    PlayerListModel model;
    PlayerFilterProxyModel proxy;
    proxy.setSourceModel(&model);
    const auto names = [&proxy]()
    {
        QStringList result;
        for(int row = 0; row < proxy.count(); ++row)
            result << proxy.index(row, 0).data(PlayerListModel::NAME_ROLE).toString();
        return result;
    };

    model.setPlayers({banned, listed, op, online});
    QCOMPARE(names(), QStringList({"Zed", "bob", "Cat", "Al"}));
    proxy.setSearchText("B");
    QCOMPARE(names(), QStringList({"bob"}));
    proxy.setSearchText("");
    proxy.setFilter(PlayerFilterProxyModel::BANNED);
    QCOMPARE(names(), QStringList({"Al"}));

    //Updates move rows between filters without resetting the list
    QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
    proxy.setFilter(PlayerFilterProxyModel::ONLINE);
    op.online = true;
    model.setPlayers({op, online});
    QCOMPARE(names(), QStringList({"bob", "Zed"}));
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(reset.count(), 0);
}

void PlayerDataTests::editingStoppedServer()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    writeFile(dir.filePath("usercache.json"), "[{\"uuid\":\"" + STEVE_DASHED.toUtf8() + "\",\"name\":\"Steve\"}]");
    writeFile(dir.filePath("server.properties"), "op-permission-level=2\nwhite-list=false\n");
    Server server;
    server.setServerDir(dir);
    server.setStatus(Server::STOPPED);

    PlayerManager manager;
    QSignalSpy finished(&manager, &PlayerManager::actionFinished);
    manager.setServer(&server);
    manager.setSelectedKey(STEVE_ID);
    QCOMPARE(manager.selected()["name"].toString(), "Steve");

    manager.setOp(STEVE_ID, true);
    QVERIFY(finished.last()[0].toBool());
    QVERIFY(manager.selected()["op"].toBool());
    QCOMPARE(jsonArray(dir.filePath("ops.json"))[0].toObject()["level"].toInt(), 2);
    manager.setOp(STEVE_ID, false);
    QVERIFY(!manager.selected()["op"].toBool());

    manager.ban(STEVE_ID, "spam\nmore");
    QCOMPARE(manager.selected()["banReason"].toString(), "spam more");
    const QJsonObject ban = jsonArray(dir.filePath("banned-players.json"))[0].toObject();
    QCOMPARE(ban["expires"].toString(), "forever");
    manager.unban(STEVE_ID);
    QVERIFY(!manager.selected()["banned"].toBool());

    manager.whitelistName("steve");
    QVERIFY(manager.selected()["whitelisted"].toBool());
    manager.turnWhitelistOn();
    QVERIFY(manager.whitelistOn());

    //Without a running server nobody can be looked up or kicked
    manager.whitelistName("Stranger");
    QVERIFY(!finished.last()[0].toBool());
    manager.kick(STEVE_ID, {});
    QVERIFY(!finished.last()[0].toBool());
    manager.whitelistName("@a");
    QVERIFY(!finished.last()[0].toBool());

    //Changes from outside show up, and a half-written file changes nothing
    writeFile(dir.filePath("ops.json"), "[{\"uuid\":\"" + STEVE_DASHED.toUtf8() + "\",\"name\":\"Steve\"}]");
    QTRY_VERIFY(manager.selected()["op"].toBool());
    writeFile(dir.filePath("ops.json"), "[{");
    QTRY_VERIFY(!manager.problem().isEmpty());
    QVERIFY(manager.selected()["op"].toBool());
    manager.setOp(STEVE_ID, false);
    QVERIFY(!finished.last()[0].toBool());
    QCOMPARE(readFile(dir.filePath("ops.json")), "[{");

    //The files are the server's while it starts
    server.setStatus(Server::STARTING);
    QVERIFY(!manager.editable());
    manager.setWhitelisted(STEVE_ID, false);
    QVERIFY(!finished.last()[0].toBool());
    QVERIFY(manager.selected()["whitelisted"].toBool());
}

void PlayerDataTests::skinDownloads()
{
    QTemporaryDir directory;
    StaticHttpServer good(skinPng({64, 64}, true));
    PlayerSkins skins(good.url("skin/"), directory.filePath("good"));
    QSignalSpy ready(&skins, &PlayerSkins::ready);
    skins.request(STEVE_DASHED);
    QTRY_COMPARE(ready.count(), 1);
    QVERIFY(skins.skin(STEVE_ID).url.isLocalFile());
    QVERIFY(skins.skin(STEVE_ID).slim);
    QVERIFY(QFileInfo::exists(directory.filePath("good/" + STEVE_ID + ".png")));

    //Offline-mode ids belong to nobody at Mojang
    skins.request("a01e3843-e521-3998-958a-f459800e4d11");
    QTest::qWait(100);
    QCOMPARE(ready.count(), 1);

    //Nothing but a skin of the right size ends up in the cache
    StaticHttpServer wrongSize(skinPng({640, 640}, false));
    StaticHttpServer tooLarge(skinPng({64, 32}, false) + QByteArray(PlayerSkins::MAX_BYTES, 'x'));
    for(StaticHttpServer* server : {&wrongSize, &tooLarge})
    {
        PlayerSkins rejecting(server->url("skin/"), directory.filePath("bad"));
        rejecting.request(ALEX_ID);
        QTest::qWait(300);
        QVERIFY(rejecting.skin(ALEX_ID).url.isEmpty());
        QVERIFY(!QFileInfo::exists(directory.filePath("bad/" + ALEX_ID + ".png")));
    }
}
