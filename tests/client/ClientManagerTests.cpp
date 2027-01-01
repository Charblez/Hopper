//---------------------------------------------------------------------------
// Filename: ClientManagerTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientManagerTests.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QtTest/QTest>

#include "src/account/AccountManager.h"
#include "src/client/ClientInstaller.h"
#include "src/client/ClientLauncher.h"
#include "src/client/ClientLaunchResolver.h"
#include "src/client/ClientManager.h"
#include "src/client/GamePaths.h"
#include "src/core/SettingsManager.h"
#include "src/server/Server.h"
#include "tests/support/FakeHttpServer.h"
#include "tests/support/TestFiles.h"
#include "tests/support/ZipBuilder.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    ClientManager& manager() { return ClientManager::instance(); }

    Client* clientAt(int row)
    {
        GameInstanceListModel* model = manager().clientListModel();
        return model->data(model->index(row), GameInstanceListModel::MODEL_DATA_ROLE).value<Client*>();
    }

    QJsonObject download(const QString& url, const QByteArray& body)
    {
        return {{"url", url}, {"size", body.size()},
                {"sha1", QString(QCryptographicHash::hash(body, QCryptographicHash::Sha1).toHex())}};
    }

    QByteArray fabricMod(const QByteArray& environment)
    {
        return buildZip({{.name = "fabric.mod.json", .contents = R"({"environment":")" + environment + R"("})"}});
    }

    QString log(const Client* client)
    {
        return QString::fromUtf8(readFile(client->dir().filePath("logs/launcher.log")));
    }
}

//---------------------------------------------------------------------------
// Setup
//---------------------------------------------------------------------------
void ClientManagerTests::init()
{
    mp_folder = std::make_unique<QTemporaryDir>();
    mp_server = std::make_unique<FakeHttpServer>();
    GamePaths::setRoot(mp_folder->filePath("minecraft"));
    ClientInstaller::setSources(mp_server->url("/manifest.json"), mp_server->url("/assets/"));

    mp_server->serve("/client.jar", "client");
    const QJsonObject version{{"id", "9.9"}, {"type", "release"}, {"mainClass", "FakeMinecraft"},
        {"arguments", QJsonObject{{"game", QJsonArray{"--username", "${auth_player_name}",
                                                      "--accessToken", "${auth_access_token}"}}}},
        {"downloads", QJsonObject{{"client", download(mp_server->url("/client.jar"), "client")}}},
        {"libraries", QJsonArray()}};
    const QByteArray json = QJsonDocument(version).toJson();
    mp_server->serve("/9.9.json", json);
    QJsonObject entry = download(mp_server->url("/9.9.json"), json);
    entry.insert("id", "9.9");
    mp_server->serve("/manifest.json", QJsonDocument(QJsonObject{{"versions", QJsonArray{entry}}}).toJson());

    SettingsManager::instance().appSettings()->setClientsDir(mp_folder->filePath("clients"));
    manager().reset();
    mp_actions = std::make_unique<QSignalSpy>(&manager(), &ClientManager::clientActionFinished);
    AccountManager::instance().useDeveloperAccount("Tester");
}

void ClientManagerTests::cleanup()
{
    for(int row = 0; row < manager().totalClients(); ++row)
        manager().stopClient(clientAt(row)->id());
    QTRY_VERIFY(manager().canChangeClientsDirectory());
    AccountManager::instance().signOut();
    GamePaths::setRoot({});
    ClientInstaller::setSources({}, {});
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
Client* ClientManagerTests::mf_create(const QString& name, const QString& javaArgs)
{
    const int before = manager().totalClients();
    VersionInfo version;
    version.version = "9.9";
    manager().createClient(name, version, FlavorInfo::VANILLA, {}, {}, 256, 512, javaArgs,
                           QCoreApplication::applicationFilePath());
    if(manager().totalClients() == before) return nullptr;
    return clientAt(before);
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ClientManagerTests::createsAndReloads()
{
    Client* client = mf_create("My game");
    QVERIFY(client);
    QCOMPARE(client->status(), Client::PREPARING);
    QTRY_COMPARE(client->status(), Client::STOPPED);
    QCOMPARE(client->statusMessage(), QString());
    QVERIFY(QFile::exists(mp_folder->filePath("minecraft/versions/9.9/9.9.jar")));
    QCOMPARE(client->dir().dirName(), QString("My_game"));

    //Taken names and names that leave the folder are refused
    QVERIFY(!mf_create("my GAME"));
    QCOMPARE(mp_actions->last().at(1).toString(), QString("create"));
    QVERIFY(!mf_create(".."));

    client->setFavorited(true);
    client->setLinkedServer("survival");
    manager().updateClientMetadata(client->id());
    writeFile(mp_folder->filePath("clients/not a client/file"), "");
    manager().reset();
    QCOMPARE(manager().totalClients(), 1);
    client = clientAt(0);
    QCOMPARE(client->name(), QString("My game"));
    QCOMPARE(client->versionInfo().version, QString("9.9"));
    QCOMPARE(client->javaXmx(), 512);
    QCOMPARE(client->linkedServer(), QString("survival"));
    QCOMPARE(client->status(), Client::STOPPED);
    QVERIFY(client->favorited());
}

void ClientManagerTests::editsAndDeletes()
{
    Client* client = mf_create("One");
    Client* other = mf_create("Two");
    QTRY_VERIFY(!client->busy() && !other->busy());
    client->setLinkedServer("survival");

    QVERIFY(!manager().renameClient(client->id(), "two"));
    QVERIFY(manager().renameClient(client->id(), "Three"));
    QVERIFY(!manager().updateJavaSettings(client->id(), "", 512, 256, ""));
    QVERIFY(manager().updateJavaSettings(client->id(), "", 512, 1024, "-Da=b -Dc=d"));
    manager().reset();
    client = clientAt(0);
    QCOMPARE(client->name(), QString("Three"));
    QCOMPARE(client->linkedServer(), QString("survival"));
    QCOMPARE(client->javaArgs(), QStringList({"-Da=b", "-Dc=d"}));

    const QString path = client->dir().path();
    QVERIFY(!manager().deleteClient(client->id(), "One"));
    QVERIFY(QFile::exists(path));
    QVERIFY(manager().deleteClient(client->id(), "Three"));
    QVERIFY(!QFile::exists(path));
    QCOMPARE(manager().totalClients(), 1);
}

void ClientManagerTests::needsSignIn()
{
    AccountManager::instance().signOut();
    Client* client = mf_create("Signed out");
    QTRY_COMPARE(client->status(), Client::STOPPED);
    QSignalSpy needed(&manager(), &ClientManager::signInRequired);
    manager().launchClient(client->id());
    QCOMPARE(needed.count(), 1);
    QCOMPARE(client->status(), Client::STOPPED);
}

void ClientManagerTests::launchesAndCloses()
{
    Client* client = mf_create("Plays", "-Dfake=hang");
    QTRY_COMPARE(client->status(), Client::STOPPED);
    manager().launchClient(client->id());
    QTRY_COMPARE(client->status(), Client::RUNNING);
    QCOMPARE(manager().activeClients(), 1);
    QVERIFY(!manager().canChangeClientsDirectory());
    QTRY_VERIFY(log(client).count("--username Tester") == 2);    //Hopper's own line and the game's

    manager().stopClient(client->id());
    QTRY_COMPARE(client->status(), Client::STOPPED);
    QCOMPARE(manager().activeClients(), 0);
    QVERIFY(mp_actions->isEmpty());

    //Deleting closes a running game first
    manager().launchClient(client->id());
    QTRY_COMPARE(client->status(), Client::RUNNING);
    const QString path = client->dir().path();
    QVERIFY(manager().deleteClient(client->id(), "Plays"));
    QVERIFY(!QFile::exists(path));
}

void ClientManagerTests::reportsCrash()
{
    Client* client = mf_create("Crashes", "-Dfake=crash");
    QTRY_COMPARE(client->status(), Client::STOPPED);
    manager().launchClient(client->id());
    QTRY_COMPARE(client->status(), Client::CRASHED);
    QVERIFY(client->statusMessage().contains('7'));
    QCOMPARE(mp_actions->count(), 1);

    QVERIFY(manager().updateJavaSettings(client->id(), "/no/such/java", 256, 512, ""));
    manager().launchClient(client->id());
    QTRY_COMPARE(client->status(), Client::STOPPED);
    QVERIFY2(client->statusMessage().contains("Java"), qPrintable(client->statusMessage()));
}

void ClientManagerTests::reportsMissingFiles()
{
    mp_server->route("/client.jar", [](const FakeHttpRequest&) { return FakeHttpReply{404, {}}; });
    Client* client = mf_create("No jar");
    QTRY_COMPARE(client->status(), Client::STOPPED);
    QVERIFY2(client->statusMessage().contains("9.9.jar"), qPrintable(client->statusMessage()));

    //Playing downloads what was missing
    mp_server->serve("/client.jar", "client");
    manager().launchClient(client->id());
    QTRY_VERIFY(log(client).contains("FakeMinecraft"));
    QTRY_COMPARE(client->status(), Client::STOPPED);
    QCOMPARE(client->statusMessage(), QString());
}

void ClientManagerTests::cancelsPreparing()
{
    Client* client = mf_create("Cancelled");
    QCOMPARE(client->status(), Client::PREPARING);
    manager().stopClient(client->id());
    QCOMPARE(client->status(), Client::STOPPED);
    QTest::qWait(100);
    QCOMPARE(client->status(), Client::STOPPED);
    QVERIFY(mp_actions->isEmpty());
}

void ClientManagerTests::playsOnServer()
{
    Server server;
    VersionInfo version;
    version.version = "9.9";
    server.setName("Survival");
    server.setServerDir(QDir(mp_folder->filePath("servers/survival")));
    server.setVersionInfo(version);
    server.setFlavorInfo({.flavor = FlavorInfo::FABRIC, .build = -1, .loader = "1", .installer = "2"});
    writeFile(server.serverDir().filePath("server.properties"), "server-port=25570\nserver-ip=\n");
    writeFile(server.serverDir().filePath("mods/both.jar"), fabricMod("*"));
    writeFile(server.serverDir().filePath("mods/only-server.jar"), fabricMod("server"));
    writeFile(server.serverDir().filePath("mods/.hopper_mods.json"), "{}");
    writeFile(mp_folder->filePath("minecraft/versions/9.9/fabric-1.json"),
              R"({"id": "fabric", "inheritsFrom": "9.9", "mainClass": "FakeMinecraft", "libraries": []})");

    Client* existing = mf_create("Survival");
    QVERIFY(existing);
    QVERIFY(!manager().clientForServer(&server));
    manager().createClientForServer(&server);
    Client* client = manager().clientForServer(&server);
    QVERIFY(client);
    QCOMPARE(client->name(), QString("Survival 2"));
    QCOMPARE(client->flavorInfo().flavor, FlavorInfo::FABRIC);

    //Mojang's Java isn't on the fake server, so use the stand-in from here on
    client->setJavaBinary(QCoreApplication::applicationFilePath());
    QTRY_COMPARE_WITH_TIMEOUT(client->status(), Client::STOPPED, 15000);
    QCOMPARE(client->statusMessage(), QString());
    QVERIFY(QFile::exists(client->dir().filePath("mods/both.jar")));
    QVERIFY(QFile::exists(client->dir().filePath("mods/.hopper_mods.json")));
    QVERIFY(!QFile::exists(client->dir().filePath("mods/only-server.jar")));

    //Older Forge can't be installed, which is said before making a client
    Server oldForge;
    oldForge.setServerDir(QDir(mp_folder->filePath("servers/old")));
    version.version = "1.12.2";
    oldForge.setVersionInfo(version);
    oldForge.setFlavorInfo({.flavor = FlavorInfo::FORGE, .build = -1, .loader = {}, .installer = {}});
    manager().createClientForServer(&oldForge);
    QVERIFY(!manager().clientForServer(&oldForge));
    QVERIFY(mp_actions->last().at(3).toString().contains("1.20.1"));

    manager().playServer(&server);
    QTRY_VERIFY(log(client).contains("--server 127.0.0.1 --port 25570"));
    QTRY_COMPARE(client->status(), Client::STOPPED);
}

void ClientManagerTests::tokenStaysOutOfLog()
{
    const QString token = "a-long-secret-token-of-a-player";
    ClientLaunchCommand command;
    command.program = "java";
    command.arguments = {"--accessToken", token};
    command.secret = token;
    QVERIFY(!command.redacted().contains(token));
    QCOMPARE(command.redacted("Session ID is " + token.toUtf8()), QByteArray("Session ID is <token>"));

    //An offline player's token is in every other number too
    command.secret = "0";
    QCOMPARE(command.redacted("100"), QByteArray("100"));
}
