//---------------------------------------------------------------------------
// Filename: RamPerfTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "RamPerfTests.h"
//---------------------------------------------------------------------------

#include <QBuffer>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

#include "src/mods/InstalledModsModel.h"
#include "src/mods/ModBrowserModel.h"
#include "src/mods/ModMetadataEnricher.h"
#include "src/mods/ModSearchLoader.h"
#include "src/mods/ModSidecar.h"
#include "src/network/NetworkAccessManager.h"
#include "src/network/NetworkHttpPolicy.h"
#include "src/players/PlayerActivity.h"
#include "src/players/PlayerHistory.h"
#include "src/players/PlayerIdentity.h"
#include "src/players/PlayerListFile.h"
#include "src/players/PlayerLogLine.h"
#include "src/players/PlayerManager.h"
#include "src/players/PlayerSkins.h"
#include "src/properties/ServerPropertiesModel.h"
#include "src/server/Server.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString makeUuidV4(int arg_index)
    {
        return QStringLiteral("%1-0000-4000-8000-000000000000")
            .arg(arg_index, 8, 16, QLatin1Char('0'));
    }

    QByteArray makeSkinPng()
    {
        QImage img(64, 32, QImage::Format_ARGB32);
        img.fill(Qt::red);
        QByteArray bytes;
        QBuffer buffer(&bytes);
        buffer.open(QIODevice::WriteOnly);
        img.save(&buffer, "PNG");
        return bytes;
    }

    struct DiskCacheGuard
    {
        explicit DiskCacheGuard(const QString& arg_dir)
        {
            NetworkAccessManager::instance().setDiskCacheDirectory(arg_dir, 4 * 1024 * 1024);
        }
        ~DiskCacheGuard() { NetworkAccessManager::instance().disableDiskCache(); }
    };
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void RamPerfTests::playerActivityBoundsChatAndUuids()
{
    QTemporaryDir temp;
    Server server;
    server.setServerDir(QDir(temp.path()));
    server.setStatus(Server::STARTING);
    server.setStatus(Server::RUNNING);
    PlayerActivity* p_activity = server.playerActivity();

    QStringList online;
    const int chatPlayers = PlayerActivity::MAX_CHAT_PLAYERS + 20;
    for(int i = 0; i < chatPlayers; ++i) online.append(QStringLiteral("P%1").arg(i));
    server.setOnlinePlayers(online);

    for(int i = 0; i < chatPlayers; ++i)
    {
        p_activity->processLine(PlayerLogLine::parse(
            QStringLiteral("[12:00:00 INFO]: <P%1> hello").arg(i)));
    }
    //Oldest 20 chat buckets evicted, newest retained
    QVERIFY(p_activity->chatOf(QStringLiteral("P0")).isEmpty());
    QVERIFY(p_activity->chatOf(QStringLiteral("P19")).isEmpty());
    QCOMPARE(p_activity->chatOf(QStringLiteral("P20")).size(), 1);
    QCOMPARE(p_activity->chatOf(QStringLiteral("P%1").arg(chatPlayers - 1)).size(), 1);

    //Online player's UUID stays pinned while oldest offline UUIDs are evicted
    p_activity->processLine(PlayerLogLine::parse(
        QStringLiteral("[12:00:00 INFO]: UUID of player P0 is %1").arg(makeUuidV4(99999))));
    const int uuidCount = PlayerActivity::MAX_CACHED_UUIDS + 20;
    for(int i = 0; i < uuidCount; ++i)
    {
        p_activity->processLine(PlayerLogLine::parse(
            QStringLiteral("[12:00:00 INFO]: UUID of player Off%1 is %2").arg(i).arg(makeUuidV4(i + 1))));
    }
    QVERIFY(!p_activity->uuidOf(QStringLiteral("P0")).isEmpty());
    QVERIFY(p_activity->uuidOf(QStringLiteral("Off0")).isEmpty());
    QVERIFY(!p_activity->uuidOf(QStringLiteral("Off%1").arg(uuidCount - 1)).isEmpty());
}

void RamPerfTests::playerHistoryEnforcesCapAndIndexes()
{
    QTemporaryDir temp;
    const QDir dir(temp.path());
    const QDateTime base(QDate(2026, 12, 1), QTime(0, 0), QTimeZone::UTC);

    PlayerHistory history;
    const int total = PlayerHistory::MAX_ENTRIES + 50;
    for(int i = 0; i < total; ++i)
        history.record(makeUuidV4(i + 1), QStringLiteral("User%1").arg(i), base.addSecs(i));

    //Cap enforced in memory before save()
    QCOMPARE(history.entries().size(), PlayerHistory::MAX_ENTRIES);
    QVERIFY(!history.find(makeUuidV4(1), QStringLiteral("User0")));
    QVERIFY(!history.find(makeUuidV4(50), QStringLiteral("User49")));
    QVERIFY(history.find(makeUuidV4(51), QStringLiteral("User50")));
    QVERIFY(history.find(makeUuidV4(total), QStringLiteral("User%1").arg(total - 1)));

    //An entry older than the entire resident set is dropped
    history.record(makeUuidV4(total + 1), QStringLiteral("Ancient"), base.addSecs(-100));
    QCOMPARE(history.entries().size(), PlayerHistory::MAX_ENTRIES);
    QVERIFY(!history.find(makeUuidV4(total + 1), QStringLiteral("Ancient")));

    //Rename keeps UUID/name lookup indexes consistent
    const QString targetUuid = makeUuidV4(total);
    history.record(targetUuid, QStringLiteral("RenamedLast"), base.addSecs(total + 10), 42);
    const PlayerHistory::Entry* p_found = history.find(targetUuid, QStringLiteral("RenamedLast"));
    QVERIFY(p_found);
    QCOMPARE(p_found->playSeconds, 42);
    QCOMPARE(history.entries().size(), PlayerHistory::MAX_ENTRIES);

    //load() enforces MAX_ENTRIES too
    QJsonArray array;
    for(int i = 0; i < total; ++i)
    {
        array.append(QJsonObject{
            {"uuid", makeUuidV4(i + 1)},
            {"name", QStringLiteral("Disk%1").arg(i)},
            {"first_seen", base.addSecs(i).toString(Qt::ISODate)},
            {"last_seen", base.addSecs(i).toString(Qt::ISODate)},
            {"play_seconds", 1}});
    }
    writeFile(dir.filePath(PlayerHistory::FILE_NAME),
              QJsonDocument(QJsonObject{{"players", array}}).toJson(QJsonDocument::Compact));
    PlayerHistory loaded;
    QVERIFY(loaded.load(dir));
    QCOMPARE(loaded.entries().size(), PlayerHistory::MAX_ENTRIES);
    QVERIFY(!loaded.find(makeUuidV4(1), QStringLiteral("Disk0")));
    QVERIFY(loaded.find(makeUuidV4(total), QStringLiteral("Disk%1").arg(total - 1)));
}

void RamPerfTests::playerSkinsSharedAndBounded()
{
    QCOMPARE(&PlayerSkins::shared(), &PlayerSkins::shared());

    QTemporaryDir temp;
    const QDir cacheDir(temp.path());
    const QByteArray png = makeSkinPng();
    const int count = PlayerSkins::MAX_SKINS + 10;
    for(int i = 0; i < count; ++i)
    {
        const QString id = PlayerIdentity::normalizedUuid(makeUuidV4(i + 1));
        writeFile(cacheDir.filePath(id + QStringLiteral(".png")), png);
    }

    PlayerSkins skins(QStringLiteral("http://127.0.0.1:1/skin/"), cacheDir.path());
    QSignalSpy ready(&skins, &PlayerSkins::ready);
    for(int i = 0; i < count; ++i) skins.request(makeUuidV4(i + 1));
    QTRY_COMPARE_WITH_TIMEOUT(ready.count(), count, 10000);
    QCOMPARE(skins.cachedCount(), PlayerSkins::MAX_SKINS);
    QVERIFY(skins.skin(PlayerIdentity::normalizedUuid(makeUuidV4(1))).url.isEmpty());
    QVERIFY(!skins.skin(PlayerIdentity::normalizedUuid(makeUuidV4(count))).url.isEmpty());
}

void RamPerfTests::playerListFileRejectsOver4MiB()
{
    QTemporaryDir temp;
    const QDir dir(temp.path());
    writeFile(dir.filePath(PlayerListFile::fileName(PlayerListFile::NAME_CACHE)),
              QByteArray(4 * 1024 * 1024 + 1, ' '));
    QList<PlayerListFile::Entry> entries;
    QString error;
    QVERIFY(!PlayerListFile::read(dir, PlayerListFile::NAME_CACHE, entries, &error));
    QVERIFY(!error.isEmpty());
}

void RamPerfTests::watchersIgnoreUnrelatedDirectoryChanges()
{
    QTemporaryDir temp;
    const QDir dir(temp.path());
    writeFile(dir.filePath("usercache.json"), "[{\"uuid\":\"" + makeUuidV4(1).toUtf8() + "\",\"name\":\"Steve\"}]");
    writeFile(dir.filePath("server.properties"), "difficulty=easy\npvp=true\n");

    Server server;
    server.setServerDir(dir);
    server.setStatus(Server::STOPPED);

    PlayerManager players;
    players.setServer(&server);
    ServerPropertiesModel props;
    props.setServer(&server);
    QTRY_COMPARE(players.players()->rowCount(), 1);
    QCOMPARE(props.rowCount(), 2);

    QSignalSpy playerReset(players.players(), &QAbstractItemModel::modelReset);
    QSignalSpy propsLoaded(&props, &ServerPropertiesModel::loaded);

    writeFile(dir.filePath("unrelated.log"), "noise 1");
    writeFile(dir.filePath("other.tmp"), "noise 2");
    QTest::qWait(350);
    QCOMPARE(playerReset.count(), 0);
    QCOMPARE(propsLoaded.count(), 0);

    //Actual changes to watched files still reload
    writeFile(dir.filePath("ops.json"), "[{\"uuid\":\"" + makeUuidV4(1).toUtf8() + "\",\"name\":\"Steve\",\"level\":4}]");
    writeFile(dir.filePath("server.properties"), "difficulty=hard\npvp=true\n");
    QTRY_VERIFY(players.players()->findByName("Steve") && players.players()->findByName("Steve")->op);
    QTRY_COMPARE(props.value("difficulty"), QStringLiteral("hard"));
}

void RamPerfTests::installedModsModelBatchesFilter()
{
    QTemporaryDir temp;
    Server server;
    server.setServerDir(QDir(temp.path()));
    server.setFlavorInfo(FlavorInfo{FlavorInfo::FABRIC});
    const QDir mods(QDir(temp.path()).filePath("mods"));
    for(int i = 0; i < 30; ++i)
        writeFile(mods.filePath(QStringLiteral("mod-%1.jar").arg(i, 2, 10, QLatin1Char('0'))), "x");

    InstalledModsModel model;
    model.setServer(&server);
    QCOMPARE(model.rowCount(), 30);

    QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
    QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
    QSignalSpy reset(&model, &QAbstractItemModel::modelReset);

    model.setSearchText(QStringLiteral("mod-1"));
    QCOMPARE(reset.count(), 1);
    QCOMPARE(removed.count(), 0);
    QCOMPARE(inserted.count(), 0);
    QCOMPARE(model.rowCount(), 10);
}

void RamPerfTests::modBrowserCapsHitsAndProjectIdAt()
{
    ModBrowserModel model;
    QVERIFY(model.projectIdAt(-1).isEmpty());
    QVERIFY(model.projectIdAt(0).isEmpty());

    ModSearchLoader* p_loader = model.findChild<ModSearchLoader*>();
    QVERIFY(p_loader);

    ModSearchPage page1;
    page1.totalHits = 1000;
    for(int i = 0; i < 400; ++i)
    {
        ModHit hit;
        hit.projectId = QStringLiteral("id-%1").arg(i);
        page1.hits.append(hit);
    }
    emit p_loader->pageReady(page1, 0);
    QCOMPARE(model.rowCount(), 400);
    QCOMPARE(model.projectIdAt(0), QStringLiteral("id-0"));
    QCOMPARE(model.projectIdAt(399), QStringLiteral("id-399"));
    QVERIFY(model.hasMore());

    ModSearchPage page2;
    page2.totalHits = 1000;
    for(int i = 400; i < 650; ++i)
    {
        ModHit hit;
        hit.projectId = QStringLiteral("id-%1").arg(i);
        page2.hits.append(hit);
    }
    emit p_loader->pageReady(page2, 400);
    QCOMPARE(model.rowCount(), ModBrowserModel::MAX_HITS);
    QCOMPARE(model.projectIdAt(ModBrowserModel::MAX_HITS - 1), QStringLiteral("id-499"));
    QVERIFY(model.projectIdAt(ModBrowserModel::MAX_HITS).isEmpty());
    QVERIFY(!model.hasMore());
}

void RamPerfTests::modSidecarRoundTripAndEnricherShutdown()
{
    QTemporaryDir temp;
    Server server;
    server.setServerDir(QDir(temp.path()));
    server.setFlavorInfo(FlavorInfo{FlavorInfo::FABRIC});
    const QDir mods(QDir(temp.path()).filePath("mods"));
    QVERIFY(mods.mkpath("."));

    //setEntry / removeEntry round-trip cleanly without double-read issues
    QString error;
    QVERIFY2(ModSidecar::setEntry(mods.path(), "a.jar", {{"projectId", "p1"}}, &error), qPrintable(error));
    QCOMPARE(ModSidecar::read(mods.path()).value("a.jar").toObject().value("projectId").toString(), QStringLiteral("p1"));
    QVERIFY2(ModSidecar::removeEntry(mods.path(), "a.jar", &error), qPrintable(error));
    QVERIFY(!ModSidecar::read(mods.path()).contains("a.jar"));

    //Destructor cancels and waits cleanly on an active hash worker
    const QByteArray payload(1024 * 1024, 'M');
    for(int i = 0; i < 5; ++i)
        writeFile(mods.filePath(QStringLiteral("big-%1.jar").arg(i)), payload);

    InstalledModsModel model;
    model.setServer(&server);
    QElapsedTimer elapsed;
    {
        ModMetadataEnricher enricher(&model);
        enricher.schedule();
        QCoreApplication::processEvents();
        elapsed.start();
    }
    QVERIFY(elapsed.elapsed() < 2000);
}

void RamPerfTests::networkDiskCacheSkipsSensitiveHeaders()
{
    QTemporaryDir cacheTemp;
    DiskCacheGuard guard(cacheTemp.path());

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    QHash<QByteArray, int> hits;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&server, &hits]()
    {
        QTcpSocket* p_sock = server.nextPendingConnection();
        QObject::connect(p_sock, &QTcpSocket::readyRead, p_sock, [p_sock, &hits]()
        {
            const QByteArray req = p_sock->readAll();
            const qsizetype sp1 = req.indexOf(' ');
            const qsizetype sp2 = req.indexOf(' ', sp1 + 1);
            const QByteArray path = (sp1 > 0 && sp2 > sp1) ? req.mid(sp1 + 1, sp2 - sp1 - 1) : QByteArray("/");
            hits[path] += 1;
            const QByteArray body = (path == "/public") ? QByteArray("public-body") : QByteArray("secret-body-xyz");
            p_sock->write("HTTP/1.1 200 OK\r\nCache-Control: public, max-age=3600\r\nContent-Length: "
                          + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
            p_sock->disconnectFromHost();
        });
        QObject::connect(p_sock, &QTcpSocket::disconnected, p_sock, &QObject::deleteLater);
    });

    const QString base = QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort());
    auto fetch = [](const QString& arg_url, const NetworkAccessManager::HeaderList& arg_headers) -> QByteArray
    {
        NetworkTicket* p_ticket = arg_headers.isEmpty()
                                      ? NetworkAccessManager::instance().fetchData(arg_url)
                                      : NetworkAccessManager::instance().fetchDataWithHeaders(arg_url, arg_headers);
        QByteArray out;
        bool done = false;
        QObject::connect(p_ticket, &NetworkTicket::done, p_ticket, [&out, &done](const QByteArray& arg_data)
        {
            out = arg_data;
            done = true;
        });
        QObject::connect(p_ticket, &NetworkTicket::failed, p_ticket, [&done](const QString&) { done = true; });
        QTest::qWait(0);
        QElapsedTimer timer;
        timer.start();
        while(!done && timer.elapsed() < 3000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        return out;
    };

    QCOMPARE(fetch(base + "/public", {}), QByteArray("public-body"));
    QCOMPARE(fetch(base + "/public", {}), QByteArray("public-body"));
    QCOMPARE(hits.value("/public"), 1);

    QNetworkRequest sensitiveReq(QUrl(base + "/secret"));
    sensitiveReq.setRawHeader("X-Api-Key", "top-secret");
    QVERIFY(NetworkHttpPolicy::hasSensitiveHeaders(sensitiveReq));

    QCOMPARE(fetch(base + "/secret", {{"X-Api-Key", "top-secret"}}), QByteArray("secret-body-xyz"));
    QCOMPARE(fetch(base + "/secret", {{"X-Api-Key", "top-secret"}}), QByteArray("secret-body-xyz"));
    QCOMPARE(hits.value("/secret"), 2);

    QCOMPARE(fetch(base + "/auth", {{"Authorization", "Bearer tok"}}), QByteArray("secret-body-xyz"));
    QCOMPARE(fetch(base + "/auth", {{"Authorization", "Bearer tok"}}), QByteArray("secret-body-xyz"));
    QCOMPARE(hits.value("/auth"), 2);

    QDirIterator it(cacheTemp.path(), QDir::Files, QDirIterator::Subdirectories);
    while(it.hasNext())
    {
        QFile file(it.next());
        if(file.open(QIODevice::ReadOnly))
            QVERIFY(!file.readAll().contains("secret-body-xyz"));
    }
}
