//---------------------------------------------------------------------------
// Filename: ClientInstallTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientInstallTests.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QSignalSpy>
#include <QtTest>

#include "src/client/AssetIndex.h"
#include "src/client/ClientInstaller.h"
#include "src/client/GamePaths.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QByteArray sha1(const QByteArray& data)
    {
        return QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex();
    }

    struct Outcome
    {
        ClientInstallation installation;
        QString error;
    };

    Outcome install(const ClientInstallRequest& request)
    {
        ClientInstaller installer;
        Outcome outcome{{}, "timed out"};
        QEventLoop loop;
        QObject::connect(&installer, &ClientInstaller::finished, &loop, [&](const ClientInstallation& installation)
        {
            outcome = {installation, {}};
            loop.quit();
        });
        QObject::connect(&installer, &ClientInstaller::failed, &loop, [&](const QString& reason)
        {
            outcome.error = reason;
            loop.quit();
        });
        QTimer::singleShot(15000, &loop, &QEventLoop::quit);
        QTimer::singleShot(0, &installer, [&]() { installer.start(request); });
        loop.exec();
        return outcome;
    }

    ClientInstallRequest request(FlavorInfo::eFlavors flavor = FlavorInfo::VANILLA, const QString& loader = {})
    {
        FlavorInfo info{flavor};
        info.loader = loader;
        return {"9.9", info, "/some/java"};
    }
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QJsonObject ClientInstallTests::mf_serve(const QString& path, const QByteArray& body)
{
    mp_server->serve(path, body);
    return {{"url", mp_server->url(path)}, {"sha1", QString(sha1(body))}, {"size", body.size()}};
}

void ClientInstallTests::mf_serveVersion(const QJsonObject& changes, const QJsonObject& indexChanges)
{
    const QString hash = sha1("sound");
    mf_serve("/assets/" + hash.first(2) + '/' + hash, "sound");
    QJsonObject index{{"objects", QJsonObject{{"sounds/a.ogg", QJsonObject{{"hash", hash}, {"size", 5}}},
                                              {"lang/copy.ogg", QJsonObject{{"hash", hash}, {"size", 5}}}}}};
    for(auto it = indexChanges.begin(); it != indexChanges.end(); ++it) index.insert(it.key(), it.value());

    QJsonObject assetIndex = mf_serve("/index.json", QJsonDocument(index).toJson());
    assetIndex.insert("id", "9");
    QJsonObject library = mf_serve("/lib.jar", "library");
    library.insert("path", "a/lib.jar");
    QJsonObject logConfig = mf_serve("/log.xml", "<xml/>");
    logConfig.insert("id", "client.xml");

    QJsonObject version{{"id", "9.9"}, {"type", "release"}, {"mainClass", "Main"},
                        {"arguments", QJsonObject{{"game", QJsonArray{"--demo"}}}},
                        {"downloads", QJsonObject{{"client", mf_serve("/client.jar", "client")}}},
                        {"assetIndex", assetIndex},
                        {"logging", QJsonObject{{"client", QJsonObject{{"argument", "${path}"}, {"file", logConfig}}}}},
                        {"libraries", QJsonArray{QJsonObject{{"name", "a:lib:1"},
                                                             {"downloads", QJsonObject{{"artifact", library}}}}}}};
    for(auto it = changes.begin(); it != changes.end(); ++it) version.insert(it.key(), it.value());

    QJsonObject entry = mf_serve("/9.9.json", QJsonDocument(version).toJson());
    entry.insert("id", "9.9");
    mf_serve("/manifest.json", QJsonDocument(QJsonObject{{"versions", QJsonArray{entry}}}).toJson());
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ClientInstallTests::init()
{
    mp_folder.reset(new QTemporaryDir);
    mp_server.reset(new FakeHttpServer);
    GamePaths::setRoot(mp_folder->path());
    ClientInstaller::setSources(mp_server->url("/manifest.json"), mp_server->url("/assets/"));
}

void ClientInstallTests::cleanup()
{
    GamePaths::setRoot({});
    ClientInstaller::setSources({}, {});
}

void ClientInstallTests::installsAndWorksOffline()
{
    mf_serveVersion();
    const Outcome first = install(request());
    QCOMPARE(first.error, QString());
    QCOMPARE(first.installation.javaPath, QString("/some/java"));
    QCOMPARE(first.installation.profile.mainClass, QString("Main"));
    QCOMPARE(readFile(first.installation.clientJarPath), QByteArray("client"));
    QCOMPARE(readFile(GamePaths::libraries().filePath("a/lib.jar")), QByteArray("library"));
    QCOMPARE(readFile(GamePaths::assets().filePath("log_configs/client.xml")), QByteArray("<xml/>"));
    const QString hash = sha1("sound");
    QCOMPARE(readFile(GamePaths::assets().filePath("objects/" + hash.first(2) + '/' + hash)), QByteArray("sound"));
    QCOMPARE(mp_server->count("/assets/" + hash.first(2) + '/' + hash), 1);
    QCOMPARE(AssetIndex::gameAssetsPath("9"), GamePaths::assets().path());

    //Nothing to download means no requests, so it also works unplugged
    mp_server->close();
    const qsizetype requests = mp_server->requests.size();
    QCOMPARE(install(request()).error, QString());
    QCOMPARE(mp_server->requests.size(), requests);

    //Something missing says what
    QFile::remove(GamePaths::libraries().filePath("a/lib.jar"));
    const QString error = install(request()).error;
    QVERIFY2(error.contains("lib.jar"), qPrintable(error));
}

void ClientInstallTests::legacyAssets()
{
    mf_serveVersion({}, {{"map_to_resources", true}});
    QCOMPARE(install(request()).error, QString());
    QCOMPARE(AssetIndex::gameAssetsPath("9"), GamePaths::assets().filePath("virtual/9"));
    QCOMPARE(readFile(GamePaths::assets().filePath("virtual/9/sounds/a.ogg")), QByteArray("sound"));
    QCOMPARE(readFile(GamePaths::assets().filePath("virtual/9/lang/copy.ogg")), QByteArray("sound"));
}

void ClientInstallTests::reusesLoaderProfile()
{
    mf_serveVersion();
    mp_server->serve("/maven/net/loader/1/loader-1.jar", "loader");
    const QJsonObject library{{"name", "net:loader:1"}, {"url", mp_server->url("/maven/")}};
    const QJsonObject loader{{"id", "fabric-9.9"}, {"inheritsFrom", "9.9"}, {"mainClass", "Knot"},
                             {"libraries", QJsonArray{library}}};
    writeFile(GamePaths::versions().filePath("9.9/fabric-1.json"), QJsonDocument(loader).toJson());

    const Outcome outcome = install(request(FlavorInfo::FABRIC, "1"));
    QCOMPARE(outcome.error, QString());
    QCOMPARE(outcome.installation.profile.mainClass, QString("Knot"));
    QCOMPARE(outcome.installation.profile.libraries.size(), 2);
    QCOMPARE(outcome.installation.flavorInfo.loader, QString("1"));
    QCOMPARE(readFile(GamePaths::libraries().filePath("net/loader/1/loader-1.jar")), QByteArray("loader"));

    const QString error = install(request(FlavorInfo::PAPER)).error;
    QVERIFY2(error.contains("Paper"), qPrintable(error));
}

void ClientInstallTests::unknownVersion()
{
    mf_serve("/manifest.json", R"({"versions": [{"id": "1.0"}]})");
    const QString error = install(request()).error;
    QVERIFY2(error.contains("9.9"), qPrintable(error));

    ClientInstallRequest unsafe = request();
    unsafe.gameVersion = "../../evil";
    QVERIFY(!install(unsafe).error.isEmpty());
}

void ClientInstallTests::unsafeLibraryPath()
{
    const QJsonObject artifact{{"path", "../../evil.jar"}, {"url", mp_server->url("/client.jar")}};
    mf_serveVersion({{"libraries", QJsonArray{QJsonObject{{"name", "a:b:1"},
                                                          {"downloads", QJsonObject{{"artifact", artifact}}}}}}});
    const QString error = install(request()).error;
    QVERIFY2(error.contains("unsafe path"), qPrintable(error));
}

void ClientInstallTests::cancelAtEveryStage()
{
    const QString hash = sha1("sound");
    for(const QString& stage : {QString("/manifest.json"), QString("/9.9.json"), QString("/client.jar"),
                                "/assets/" + hash.first(2) + '/' + hash})
    {
        init();
        mf_serveVersion();
        ClientInstaller installer;
        QSignalSpy finished(&installer, &ClientInstaller::finished);
        QSignalSpy failed(&installer, &ClientInstaller::failed);
        bool reached = false;
        mp_server->route(stage, [&](const FakeHttpRequest&)
        {
            reached = true;
            installer.cancel();
            return FakeHttpReply{};
        });
        installer.start(request());
        QTRY_VERIFY2(reached, qPrintable(stage));
        QTest::qWait(100);
        QVERIFY(finished.isEmpty() && failed.isEmpty());

        //The same object can start over
        mf_serveVersion();
        installer.start(request());
        QTRY_COMPARE(finished.count(), 1);
        QVERIFY(failed.isEmpty());
    }
}
