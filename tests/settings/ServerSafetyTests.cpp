//---------------------------------------------------------------------------
// Filename: ServerSafetyTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerSafetyTests.h"
//---------------------------------------------------------------------------

#include <QtTest>

#include "src/core/HomePageSettings.h"
#include "src/core/SettingsManager.h"
#include "src/server/JsonServerMetadataHandler.h"
#include "src/server/Server.h"
#include "src/server/ServerFileActions.h"
#include "src/server/ServerFilesGenerator.h"
#include "src/server/ServerListProxyModel.h"
#include "src/server/ServerManager.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    VersionInfo release()
    {
        VersionInfo version;
        version.version = "1.21.4";
        version.releaseType = VersionInfo::RELEASE;
        return version;
    }
}

QString ServerSafetyTests::mf_path(const QString& arg_relative) const
{
    return m_root.filePath("servers/" + arg_relative);
}

Server* ServerSafetyTests::mf_lastServer()
{
    ServerListModel* p_model = ServerManager::instance().serverListModel();
    return p_model->data(p_model->index(p_model->rowCount() - 1), ServerListModel::MODEL_DATA_ROLE).value<Server*>();
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ServerSafetyTests::initTestCase()
{
    QVERIFY(m_root.isValid());
    QVERIFY(SettingsManager::instance().init());
    SettingsManager::instance().appSettings()->setServersDir(m_root.filePath("servers"));
    ServerManager::instance().reset();
    writeFile(mf_path("a_b/keep"), "someone else's world");
}

void ServerSafetyTests::unsafeNamesNeverTouchOtherServers()
{
    ServerManager& manager = ServerManager::instance();
    QSignalSpy failed(&manager, &ServerManager::serverCreationFailed);

    //The first and last share a_b's folder, the rest resolve outside their own
    const QStringList names = {"a b", "..", ".", "   ", "../x", "a_b.", "A B"};
    for(const QString& name : names)
    {
        const qsizetype before = failed.count();
        manager.createServer(name, release(), FlavorInfo::VANILLA);
        QTRY_COMPARE(failed.count(), before + 1);

        Server* p_server = mf_lastServer();
        QCOMPARE(p_server->status(), Server::BROKEN);
        manager.startServer(p_server->id());
        QCOMPARE(manager.activeServers(), 0);
        manager.updateServerMetadata(p_server->id());
        QVERIFY(manager.deleteServer(p_server->id(), p_server->name()));
        QVERIFY(QFileInfo::exists(mf_path("a_b/keep")));
        QVERIFY(!QFileInfo::exists(mf_path("a_b/metadata.json")));
    }
}

void ServerSafetyTests::cancelAndDeleteDuringCreation()
{
    ServerManager& manager = ServerManager::instance();

    //Cancelled before the first step has claimed a folder
    manager.createServer("a b", release(), FlavorInfo::VANILLA);
    manager.cancelServerCreation(mf_lastServer()->id());
    QTest::qWait(50);
    QVERIFY(QFileInfo::exists(mf_path("a_b/keep")));

    manager.createServer("fresh", release(), FlavorInfo::VANILLA);
    QTRY_VERIFY(QFileInfo::exists(mf_path("fresh")));
    const QString id = mf_lastServer()->id();
    QVERIFY(!manager.resetWorld(id, "fresh"));
    QVERIFY(manager.deleteServer(id, "fresh"));
    QVERIFY(!QFileInfo::exists(mf_path("fresh")));
    QTest::qWait(300);
    QCOMPARE(manager.serverListModel()->rowCount(), 0);
    QVERIFY(manager.canChangeServersDirectory());
    manager.updateServerMetadata("unknown id");
}

void ServerSafetyTests::metadataSurvivesReload()
{
    ServerManager& manager = ServerManager::instance();
    const QString world = mf_path(QString::fromUtf8("w/caf\u00e9"));
    QVERIFY(QDir().mkpath(world));

    Server saved;
    saved.setName("w");
    saved.setServerDir(QDir(mf_path("w")));
    saved.setVersionInfo(release());
    saved.setCreatedAt(QDateTime(QDate(2025, 1, 2), QTime(3, 4)));
    QVERIFY(JsonServerMetadataHandler::saveMetadata(saved));
    writeFile(mf_path("w/eula.txt"), "eula=true");
    writeFile(mf_path("w/server.jar"), "jar");
    writeFile(mf_path("w/server.properties"), "server-port=1234\nlevel-name=caf\\u00E9\n");

    manager.reset();
    QCOMPARE(manager.serverListModel()->rowCount(), 1);
    Server* p_server = mf_lastServer();
    QCOMPARE(p_server->status(), Server::STOPPED);
    QCOMPARE(p_server->createdAt(), saved.createdAt());
    QCOMPARE(manager.serverPort(p_server->id()), 1234);
    QVERIFY(manager.resetWorld(p_server->id(), "w"));
    QVERIFY(!QFileInfo::exists(world));
    QVERIFY(manager.deleteServer(p_server->id(), "w"));
    QVERIFY(QFileInfo::exists(mf_path("a_b/keep")));
}

void ServerSafetyTests::firstRunRecognisesSplitOutput()
{
#ifdef Q_OS_WIN
    QSKIP("The stand-in server is a shell script");
#else
    QTemporaryDir directory;
    writeFile(directory.filePath("server.jar"), "jar");
    const QString script = directory.filePath("java");
    writeFile(script, "#!/bin/sh\nprintf 'x: Done (1.'; sleep 0.5; printf '2s)! For help, type \"help\"\\n'\n"
                      "read line; [ \"$line\" = stop ]\n");
    QVERIFY(QFile::setPermissions(script, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));

    Server server;
    server.setServerDir(QDir(directory.path()));
    server.setJavaBinary(script);
    ServerFilesGenerator generator;
    QSignalSpy generated(&generator, &ServerFilesGenerator::generated);
    QSignalSpy failed(&generator, &ServerFilesGenerator::failed);
    generator.start(server);
    QTRY_COMPARE(generated.count(), 1);
    QCOMPARE(failed.count(), 0);

    server.setJavaBinary("/nonexistent/java");
    generator.start(server);
    QTRY_COMPARE(failed.count(), 1);
#endif
}

void ServerSafetyTests::resetWorldRemovesDimensionsAndBlocksUnsafeNames()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QDir dir(directory.path());

    //Removes overworld plus Paper/Spigot Nether and End folders
    writeFile(dir.filePath("server.properties"), "level-name=myworld\n");
    writeFile(dir.filePath("myworld/level.dat"), "overworld");
    writeFile(dir.filePath("myworld_nether/level.dat"), "nether");
    writeFile(dir.filePath("myworld_the_end/level.dat"), "end");
    writeFile(dir.filePath("plugins/keep.txt"), "plugin");
    QString error;
    QVERIFY(ServerFileActions::resetWorld(dir, error));
    QVERIFY(!QFileInfo::exists(dir.filePath("myworld")));
    QVERIFY(!QFileInfo::exists(dir.filePath("myworld_nether")));
    QVERIFY(!QFileInfo::exists(dir.filePath("myworld_the_end")));
    QVERIFY(QFileInfo::exists(dir.filePath("plugins/keep.txt")));

    //Partial reset (only _nether present) still succeeds; none present fails
    writeFile(dir.filePath("myworld_nether/level.dat"), "nether2");
    QVERIFY(ServerFileActions::resetWorld(dir, error));
    QVERIFY(!QFileInfo::exists(dir.filePath("myworld_nether")));
    QVERIFY(!ServerFileActions::resetWorld(dir, error));

    //Protected folders and path tricks must all be refused without deleting anything
    const QStringList protectedFolders = {"plugins", "mods", "config", "logs", "libraries",
                                          "versions", "cache", "crash-reports", "debug", "bundler"};
    for(const QString& folder : protectedFolders) writeFile(dir.filePath(folder + "/keep.txt"), "keep");
    writeFile(dir.filePath("sub/world/keep.txt"), "keep");
    writeFile(dir.filePath("regularfile"), "keep");

    QStringList unsafeNames = {"", ".", "..", "../escape", "sub/world", "sub\\world",
                               "/abs", "C:\\abs", "world:stream", "CON", "CON .foo", "NUL",
                               "PLUGINS", "plugins.", "plugins ", "regularfile"};
    unsafeNames.append(protectedFolders);
    for(const QString& unsafe : unsafeNames)
    {
        writeFile(dir.filePath("server.properties"), ("level-name=" + unsafe + "\n").toUtf8());
        error.clear();
        QVERIFY2(!ServerFileActions::resetWorld(dir, error), qPrintable("Expected refusal for: " + unsafe));
        QVERIFY(!error.isEmpty());
    }
    for(const QString& folder : protectedFolders)
        QVERIFY(QFileInfo::exists(dir.filePath(folder + "/keep.txt")));
    QVERIFY(QFileInfo::exists(dir.filePath("sub/world/keep.txt")));
    QVERIFY(QFileInfo::exists(dir.filePath("regularfile")));
}

void ServerSafetyTests::firstRunTimesOut()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    writeFile(directory.filePath("server.jar"), "jar");

    Server server;
    server.setServerDir(QDir(directory.path()));
    server.setJavaBinary(QCoreApplication::applicationFilePath());
    server.setJavaXms(512);
    server.setJavaXmx(512);
    server.setJavaArgs({"--hang"});

    ServerFilesGenerator generator;
    QSignalSpy generated(&generator, &ServerFilesGenerator::generated);
    QSignalSpy failed(&generator, &ServerFilesGenerator::failed);
    generator.start(server, 300);
    QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 4000);
    QCOMPARE(generated.count(), 0);
    QVERIFY(failed.first().first().toString().contains("timed out", Qt::CaseInsensitive));

    //Also times out if the server prints Done but ignores stop
    server.setJavaArgs({"--ignore-stop"});
    generator.start(server, 300);
    QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 2, 4000);
    QCOMPARE(generated.count(), 0);
    QVERIFY(failed.last().first().toString().contains("timed out", Qt::CaseInsensitive));
}

void ServerSafetyTests::shutdownCancelsCreationAndCleansPartialFolder()
{
    ServerManager& manager = ServerManager::instance();
    manager.createServer("interrupted", release(), FlavorInfo::VANILLA);
    QTRY_VERIFY(QFileInfo::exists(mf_path("interrupted")));
    const QString id = mf_lastServer()->id();

    manager.shutdown();
    QVERIFY(!QFileInfo::exists(mf_path("interrupted")));

    QString error;
    QVERIFY(ServerFileActions::createServerFolder(QDir(mf_path("")), "interrupted", error));
    QVERIFY(QDir(mf_path("interrupted")).removeRecursively());
    QVERIFY(manager.deleteServer(id, "interrupted"));
}

void ServerSafetyTests::incompleteMarkerAllowsRecreatingFolder()
{
    const QDir serversDir(mf_path(""));
    QVERIFY(serversDir.mkpath("stale"));
    writeFile(mf_path("stale/" + QString::fromLatin1(ServerFileActions::INCOMPLETE_MARKER)), "");
    QString error;
    QVERIFY(ServerFileActions::createServerFolder(serversDir, "stale", error));
    QVERIFY(!QFileInfo::exists(mf_path("stale/" + QString::fromLatin1(ServerFileActions::INCOMPLETE_MARKER))));
    QVERIFY(QDir(mf_path("stale")).removeRecursively());

    //Never reclaim a folder that has metadata.json even if the marker is present
    QVERIFY(serversDir.mkpath("protected"));
    writeFile(mf_path("protected/" + QString::fromLatin1(ServerFileActions::INCOMPLETE_MARKER)), "");
    writeFile(mf_path("protected/metadata.json"), "{}");
    QVERIFY(!ServerFileActions::createServerFolder(serversDir, "protected", error));
    QVERIFY(QFileInfo::exists(mf_path("protected/metadata.json")));
    QVERIFY(QDir(mf_path("protected")).removeRecursively());
}

void ServerSafetyTests::proxyPreservesPersistentIndexesRegisteredInLayoutAboutToBeChanged()
{
    Server* p_first = new Server;
    p_first->setName("Alpha");
    Server* p_second = new Server;
    p_second->setName("Beta");

    ServerListModel source;
    source.setServers(new QList<Server*>({p_first, p_second}));
    ServerListProxyModel proxy;
    proxy.setSourceModel(&source);

    auto* p_settings = SettingsManager::instance().homePageSettings();
    const auto originalMode = p_settings->sortMode();
    const auto originalDir = p_settings->sortDirection();
    p_settings->setSortMode(HomePageSettings::ALPHABETICAL);
    p_settings->setSortDirection(HomePageSettings::ASCENDING);
    QCOMPARE(proxy.data(proxy.index(0, 0), ServerListModel::MODEL_DATA_ROLE).value<Server*>(), p_first);

    QPersistentModelIndex tracked;
    int layoutSignals = 0;
    QObject::connect(&proxy, &QAbstractItemModel::layoutAboutToBeChanged, &proxy, [&]()
    {
        ++layoutSignals;
        tracked = proxy.index(0, 0);
    });

    p_settings->setSortDirection(HomePageSettings::DESCENDING);
    QCOMPARE(layoutSignals, 1);
    QVERIFY(tracked.isValid());
    QCOMPARE(tracked.row(), 1);
    QCOMPARE(proxy.data(tracked, ServerListModel::MODEL_DATA_ROLE).value<Server*>(), p_first);

    p_settings->setSortMode(originalMode);
    p_settings->setSortDirection(originalDir);
    source.setServers(nullptr);
}

void ServerSafetyTests::modpackInstallBlocksStartResetDeleteAndDirChange()
{
    ServerManager& manager = ServerManager::instance();
    const QString world = mf_path("mp/world");
    QVERIFY(QDir().mkpath(world));

    Server saved;
    saved.setName("mp");
    saved.setServerDir(QDir(mf_path("mp")));
    saved.setVersionInfo(release());
    QVERIFY(JsonServerMetadataHandler::saveMetadata(saved));
    writeFile(mf_path("mp/eula.txt"), "eula=true");
    writeFile(mf_path("mp/server.jar"), "jar");
    writeFile(mf_path("mp/server.properties"), "level-name=world\n");

    manager.reset();
    Server* p_server = mf_lastServer();
    QVERIFY(p_server);
    QSignalSpy actionFinished(&manager, &ServerManager::serverActionFinished);
    QSignalSpy installingChanged(p_server, &Server::modpackInstallingChanged);

    p_server->setModpackInstalling(true);
    QCOMPARE(installingChanged.count(), 1);
    p_server->setModpackInstalling(true);
    QCOMPARE(installingChanged.count(), 1);
    QVERIFY(!manager.canChangeServersDirectory());

    manager.startServer(p_server->id());
    QCOMPARE(manager.activeServers(), 0);
    QCOMPARE(p_server->status(), Server::STOPPED);
    QCOMPARE(actionFinished.count(), 1);
    QCOMPARE(actionFinished.last()[1].toString(), QStringLiteral("start"));
    QVERIFY(!actionFinished.last()[2].toBool());

    QVERIFY(!manager.resetWorld(p_server->id(), "mp"));
    QVERIFY(QFileInfo::exists(world));
    QVERIFY(!manager.deleteServer(p_server->id(), "mp"));
    QVERIFY(QFileInfo::exists(mf_path("mp")));

    p_server->setModpackInstalling(false);
    QCOMPARE(installingChanged.count(), 2);
    QVERIFY(manager.canChangeServersDirectory());
    QVERIFY(manager.resetWorld(p_server->id(), "mp"));
    QVERIFY(manager.deleteServer(p_server->id(), "mp"));
}
