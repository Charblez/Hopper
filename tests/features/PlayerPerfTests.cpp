//---------------------------------------------------------------------------
// Filename: PlayerPerfTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerPerfTests.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "src/players/PlayerActivity.h"
#include "src/players/PlayerIdentity.h"
#include "src/players/PlayerLogLine.h"
#include "src/players/PlayerManager.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString makeUuid(int arg_index)
    {
        return QStringLiteral("%1-0000-4000-8000-000000000000")
            .arg(arg_index, 8, 16, QLatin1Char('0'));
    }

    QByteArray makeUsercache(int arg_count, const QString& arg_prefix = QStringLiteral("Player"))
    {
        QJsonArray array;
        for(int i = 0; i < arg_count; ++i)
        {
            array.append(QJsonObject{
                {"uuid", makeUuid(i + 1)},
                {"name", arg_prefix + QString::number(i)}
            });
        }
        return QJsonDocument(array).toJson(QJsonDocument::Indented);
    }
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void PlayerPerfTests::chatUpdatesDoNotRebuildPlayerList()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    writeFile(dir.filePath("usercache.json"), makeUsercache(200));

    Server server;
    server.setServerDir(dir);
    server.setStatus(Server::RUNNING);

    PlayerManager manager;
    manager.setServer(&server);
    QTRY_COMPARE(manager.players()->rowCount(), 200);

    server.setOnlinePlayers({"Player0", "Player1"});
    const QString key0 = PlayerIdentity::normalizedUuid(makeUuid(1));
    manager.setSelectedKey(key0);

    QSignalSpy dataChanged(manager.players(), &QAbstractItemModel::dataChanged);
    QSignalSpy rowsInserted(manager.players(), &QAbstractItemModel::rowsInserted);
    QSignalSpy rowsRemoved(manager.players(), &QAbstractItemModel::rowsRemoved);
    QSignalSpy modelReset(manager.players(), &QAbstractItemModel::modelReset);
    QSignalSpy selectedChanged(&manager, &PlayerManager::selectedChanged);

    //Chat from an unselected player triggers neither a list rebuild nor selectedChanged
    for(int i = 0; i < 50; ++i)
    {
        server.playerActivity()->processLine(
            PlayerLogLine::parse(QString("[12:00:00] [Server thread/INFO]: <Player1> msg %1").arg(i)));
    }
    QCOMPARE(dataChanged.count(), 0);
    QCOMPARE(rowsInserted.count(), 0);
    QCOMPARE(rowsRemoved.count(), 0);
    QCOMPARE(modelReset.count(), 0);
    QCOMPARE(selectedChanged.count(), 0);

    //Chat from the selected player updates only selected() without touching the list model
    server.playerActivity()->processLine(
        PlayerLogLine::parse("[12:00:01] [Server thread/INFO]: <Player0> hello"));
    QCOMPARE(selectedChanged.count(), 1);
    QCOMPARE(manager.selected()["chat"].toList().size(), 1);
    QCOMPARE(dataChanged.count(), 0);
    QCOMPARE(rowsInserted.count(), 0);
    QCOMPARE(rowsRemoved.count(), 0);
    QCOMPARE(modelReset.count(), 0);
}

void PlayerPerfTests::skinReadyUpdatesSingleRow()
{
    QList<PlayerRecord> records;
    records.reserve(2000);
    for(int i = 0; i < 2000; ++i)
    {
        PlayerRecord record;
        record.uuid = PlayerIdentity::normalizedUuid(makeUuid(i + 1));
        record.name = QStringLiteral("P%1").arg(i);
        records.append(record);
    }

    PlayerListModel model;
    model.setPlayers(records);
    QSignalSpy dataChanged(&model, &QAbstractItemModel::dataChanged);
    const QString target = PlayerIdentity::normalizedUuid(makeUuid(1234));
    QVERIFY(model.updateSkin(target, QUrl("file:///skin.png"), true));
    QCOMPARE(dataChanged.count(), 1);
    QCOMPARE(dataChanged.first()[0].toModelIndex().row(), 1233);
    QCOMPARE(dataChanged.first()[1].toModelIndex().row(), 1233);
    QVERIFY(model.find(target));
    QCOMPARE(model.findByName("p1233")->uuid, target);
    QVERIFY(model.updateSkin(target, QUrl("file:///skin.png"), true));
    QCOMPARE(dataChanged.count(), 1);
}

void PlayerPerfTests::onlineDeltaUpdatesIncrementally()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    writeFile(dir.filePath("usercache.json"), makeUsercache(500));

    Server server;
    server.setServerDir(dir);
    server.setStatus(Server::RUNNING);

    PlayerManager manager;
    manager.setServer(&server);
    QTRY_COMPARE(manager.players()->rowCount(), 500);

    QSignalSpy dataChanged(manager.players(), &QAbstractItemModel::dataChanged);
    QSignalSpy modelReset(manager.players(), &QAbstractItemModel::modelReset);
    server.setOnlinePlayers({"Player42"});
    QCOMPARE(modelReset.count(), 0);
    QCOMPARE(dataChanged.count(), 1);
    QCOMPARE(dataChanged.first()[0].toModelIndex().row(), 42);
    QVERIFY(manager.players()->findByName("Player42")->online);
}

void PlayerPerfTests::largeFileChangeReloadsOffUiThread()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    const QByteArray largeCache = makeUsercache(4000);
    QVERIFY(largeCache.size() > 256 * 1024);
    writeFile(dir.filePath("usercache.json"), largeCache);

    Server server;
    server.setServerDir(dir);
    server.setStatus(Server::STOPPED);

    PlayerManager manager;
    manager.setServer(&server);
    //Large file (>256 KB) loads asynchronously instead of blocking setServer()
    QCOMPARE(manager.players()->rowCount(), 0);
    QTRY_COMPARE_WITH_TIMEOUT(manager.players()->rowCount(), 4000, 10000);

    const QString opUuid = makeUuid(10);
    writeFile(dir.filePath("ops.json"),
              QByteArray("[{\"uuid\":\"") + opUuid.toUtf8() + "\",\"name\":\"Player9\",\"level\":4}]");
    QTRY_VERIFY_WITH_TIMEOUT(manager.players()->findByName("Player9")
                             && manager.players()->findByName("Player9")->op, 5000);
}

void PlayerPerfTests::serverSwitchingCancelsStaleRead()
{
    QTemporaryDir dirA, dirB;
    writeFile(dirA.filePath("usercache.json"), makeUsercache(4000, "Large"));
    writeFile(dirB.filePath("usercache.json"), makeUsercache(2, "Small"));

    Server serverA, serverB;
    serverA.setServerDir(QDir(dirA.path()));
    serverB.setServerDir(QDir(dirB.path()));
    serverA.setStatus(Server::STOPPED);
    serverB.setStatus(Server::STOPPED);

    PlayerManager manager;
    manager.setServer(&serverA);
    manager.setServer(&serverB);
    QCOMPARE(manager.players()->rowCount(), 2);
    QTest::qWait(300);
    QCOMPARE(manager.players()->rowCount(), 2);
    QVERIFY(manager.players()->findByName("Small0"));
    QVERIFY(!manager.players()->findByName("Large0"));

    //Inactive server's activity signal must be disconnected after switching
    QSignalSpy selectedChanged(&manager, &PlayerManager::selectedChanged);
    emit serverA.playerActivity()->changed();
    QTest::qWait(200);
    QCOMPARE(selectedChanged.count(), 0);
}
