//---------------------------------------------------------------------------
// Filename: ServerSafetyTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerSafetyTests.h"
//---------------------------------------------------------------------------

#include <QtTest>

#include "src/core/SettingsManager.h"
#include "src/server/JsonServerMetadataHandler.h"
#include "src/server/Server.h"
#include "src/server/ServerFilesGenerator.h"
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
    GameInstanceListModel* p_model = ServerManager::instance().serverListModel();
    return p_model->data(p_model->index(p_model->rowCount() - 1), GameInstanceListModel::MODEL_DATA_ROLE).value<Server*>();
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
