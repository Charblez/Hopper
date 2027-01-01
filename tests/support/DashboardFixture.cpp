//---------------------------------------------------------------------------
// Filename: DashboardFixture.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "DashboardFixture.h"
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxy>
#include <QtTest>

#include "src/core/SettingsManager.h"
#include "src/database/DatabaseManager.h"
#include "src/java/JavaRuntimeManager.h"
#include "src/server/Server.h"
#include "src/server/ServerManager.h"
#include "src/theme/ThemeManager.h"
#include "src/version/VersionManifestManager.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void DashboardFixture::setUp()
{
    if(m_ready) return;

    //Nothing in these tests may reach real servers
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 9));

    m_bootstrapper.registerQmlTypes();
    QVERIFY(SettingsManager::instance().init());
    QVERIFY(ThemeManager::instance().init());
    QVERIFY(DatabaseManager::instance().init());

    //Test-mode app data can be virtualized on Windows, which breaks atomic
    //saves, so servers live in a real temporary folder
    QVERIFY(m_serversDir.isValid());
    QVERIFY(m_clientsDir.isValid());
    SettingsManager::instance().appSettings()->setServersDir(m_serversDir.path());
    SettingsManager::instance().appSettings()->setClientsDir(m_clientsDir.path());
    QVERIFY(SettingsManager::instance().saveAppSettings());

    //Versions for the new server popup
    const QDateTime now = QDateTime::currentDateTimeUtc();
    QVERIFY(DatabaseManager::instance().replaceVersionList(FlavorInfo::VANILLA,
        {{"26.3", VersionInfo::RELEASE, now}, {"26.4-snapshot-3", VersionInfo::SNAPSHOT, now.addDays(1)},
         {"1.21.4", VersionInfo::RELEASE, now.addYears(-1)}}));
    QVERIFY(DatabaseManager::instance().replaceVersionList(FlavorInfo::PAPER,
        {{"26.3", VersionInfo::RELEASE, {}}, {"1.21.4", VersionInfo::RELEASE, {}}}));
    VersionManifestManager::instance().loadCachedVersions();

    //A realistic server folder
    const QDir server(m_serversDir.filePath("Survival_World"));
    writeFile(server.filePath("server.jar"), "jar");
    writeFile(server.filePath("eula.txt"), "eula=true\n");
    writeFile(server.filePath("world/level.dat"), "x");
    writeFile(server.filePath("server.properties"),
              "#Minecraft server properties\n"
              "motd=\\u00A7aSurvival \\u00A77World\\n\\u00A76Since 2024\n"
              "difficulty=normal\ngamemode=survival\npvp=true\nmax-players=20\n"
              "view-distance=10\nsimulation-distance=10\nserver-port=25565\n"
              "level-name=world\nlevel-type=minecraft\\:normal\nwhite-list=false\n"
              "online-mode=true\nspawn-protection=16\nenable-rcon=false\n");
    const QByteArray log = "[12:00:00] [Server thread/INFO]: Starting minecraft server version 1.21.4\n"
                           "[12:00:01] [Server thread/WARN]: Can't keep up! Is the server overloaded?\n"
                           "[12:00:02] [Server thread/ERROR]: Encountered an unexpected exception\n"
                           "\tat net.minecraft.server.Main(Main.java:1)\n"
                           "[12:00:03] [Server thread/INFO]: Done (3.2s)! For help, type \"help\"\n";
    writeFile(server.filePath("logs/latest.log"), log);
    writeFile(server.filePath("logs/2026-10-01-1.log.gz"), gzip(log));
    writeFile(server.filePath("metadata.json"), QJsonDocument(QJsonObject{
        {"server_name", "Survival World"}, {"version", "1.21.4"}, {"release_type", 0},
        {"release_time", ""}, {"flavor", FlavorInfo::PAPER}, {"build", 232}, {"loader", ""},
        {"installer", ""}, {"created_at", ""}, {"java_binary", ""},
        {"java_args", QJsonArray{"-XX:+UseG1GC"}}, {"java_xms", 1024},
        {"java_xmx", 4096}, {"favorited", false}}).toJson());

    ServerManager::instance().init();
    auto* model = ServerManager::instance().serverListModel();
    QCOMPARE(model->rowCount(), 1);
    mp_server = model->data(model->index(0, 0), model->roleNames().key("modelData")).value<Server*>();
    QVERIFY(mp_server);

    //Real detection keeps the Java pickers representative
    JavaRuntimeManager::instance().rescan();
    QTRY_VERIFY_WITH_TIMEOUT(!JavaRuntimeManager::instance().scanning(), 30000);

    m_ready = true;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QQmlEngine& DashboardFixture::engine()
{
    return m_engine;
}

Server* DashboardFixture::server() const
{
    return mp_server;
}
