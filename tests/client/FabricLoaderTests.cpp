//---------------------------------------------------------------------------
// Filename: FabricLoaderTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FabricLoaderTests.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QTest>
#include <memory>

#include "src/client/GamePaths.h"
#include "src/client/LoaderInstaller_Base.h"
#include "tests/support/FakeHttpServer.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    struct Fixture
    {
        Fixture()
        {
            GamePaths::setRoot(folder.path());
            LoaderInstaller_Base::setBaseUrl(server.url("/v2"));
            server.serve("/v2/game", R"([{"version":"1.21.1","stable":true},{"version":"1.14 Pre-Release 1","stable":false}])");
            server.serve("/v2/loader/1.21.1", R"([{"loader":{"version":"0.17.0-beta.1","stable":false}},
                {"loader":{"version":"0.16.10","stable":true}},{"loader":{"version":"0.16.9","stable":false}}])");
            serveProfile("1.21.1", "0.16.10");
            installer.reset(LoaderInstaller_Base::create(FlavorInfo::FABRIC, nullptr));
        }

        void serveProfile(const QString& game, const QString& loader)
        {
            const QJsonObject profile{{"id", "fabric-loader-" + loader + "-" + game}, {"inheritsFrom", game},
                                      {"mainClass", "net.fabricmc.loader.impl.launch.knot.KnotClient"}};
            server.serve("/v2/loader/" + QString(game).replace(' ', "%20") + "/" + loader + "/profile/json",
                         QJsonDocument(profile).toJson());
        }

        QTemporaryDir folder;
        FakeHttpServer server;
        std::unique_ptr<LoaderInstaller_Base> installer;
    };
}

//---------------------------------------------------------------------------
// Setup
//---------------------------------------------------------------------------
void FabricLoaderTests::cleanup()
{
    GamePaths::setRoot({});
    LoaderInstaller_Base::setBaseUrl({});
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void FabricLoaderTests::latestStableLoaderIsInstalledOnce()
{
    Fixture fixture;
    QSignalSpy installed(fixture.installer.get(), &LoaderInstaller_Base::installed);
    fixture.installer->install({"1.21.1", {}, {}, {}});
    QTRY_COMPARE(installed.count(), 1);
    QCOMPARE(installed.first().at(1).toString(), "0.16.10");
    const QJsonObject profile = installed.first().at(0).toJsonObject();
    QCOMPARE(profile.value("inheritsFrom").toString(), "1.21.1");

    fixture.server.close();
    fixture.installer->install({"1.21.1", "0.16.10", {}, {}});
    QTRY_COMPARE(installed.count(), 2);
    QCOMPARE(installed.last().at(0).toJsonObject(), profile);
}

void FabricLoaderTests::chosenLoaderSkipsTheSearch()
{
    Fixture fixture;
    fixture.serveProfile("1.14 Pre-Release 1", "0.16.9");
    QSignalSpy installed(fixture.installer.get(), &LoaderInstaller_Base::installed);
    fixture.installer->install({"1.14 Pre-Release 1", "0.16.9", {}, {}});
    QTRY_COMPARE(installed.count(), 1);
    QCOMPARE(installed.first().at(1).toString(), "0.16.9");
    QCOMPARE(fixture.server.requests.size(), 2);
}

void FabricLoaderTests::failuresSayWhy_data()
{
    QTest::addColumn<QString>("game");
    QTest::addColumn<QString>("loader");
    QTest::addColumn<QString>("path");      //Answered differently, offline when "-"
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("expected");
    QTest::newRow("no Fabric for the game") << "1.7.10" << "" << "" << QByteArray() << "no Fabric for Minecraft 1.7.10";
    QTest::newRow("no stable loader") << "1.21.1" << "" << "/v2/loader/1.21.1" << QByteArray("[]") << "no stable loader";
    QTest::newRow("unknown loader") << "1.21.1" << "9.9.9" << "" << QByteArray() << "9.9.9";
    QTest::newRow("profile for another game") << "1.21.1" << "0.16.10" << "/v2/loader/1.21.1/0.16.10/profile/json"
        << QByteArray(R"({"inheritsFrom":"1.20","mainClass":"a.B"})") << "unusable profile";
    QTest::newRow("bad version list") << "1.21.1" << "" << "/v2/game" << QByteArray("<html>") << "versions list";
    QTest::newRow("offline") << "1.21.1" << "" << "-" << QByteArray() << "Check your connection";
}

void FabricLoaderTests::failuresSayWhy()
{
    QFETCH(QString, game);
    QFETCH(QString, loader);
    QFETCH(QString, path);
    QFETCH(QByteArray, body);
    QFETCH(QString, expected);

    Fixture fixture;
    if(path == "-") fixture.server.close();
    else if(!path.isEmpty()) fixture.server.serve(path, body);

    QSignalSpy installed(fixture.installer.get(), &LoaderInstaller_Base::installed);
    QSignalSpy failed(fixture.installer.get(), &LoaderInstaller_Base::failed);
    fixture.installer->install({game, loader, {}, {}});
    QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 10000);
    QVERIFY2(failed.first().first().toString().contains(expected), qPrintable(failed.first().first().toString()));
    QCOMPARE(installed.count(), 0);
    QVERIFY(GamePaths::versions().isEmpty());
}

void FabricLoaderTests::unsafeVersionsAreRefused_data()
{
    QTest::addColumn<QString>("game");
    QTest::addColumn<QString>("loader");
    QTest::newRow("loader") << "1.21.1" << "0/../../../outside";
    QTest::newRow("game") << "../1.21.1" << "0.16.10";
    QTest::newRow("no game") << "" << "0.16.10";
}

void FabricLoaderTests::unsafeVersionsAreRefused()
{
    QFETCH(QString, game);
    QFETCH(QString, loader);

    Fixture fixture;
    QSignalSpy failed(fixture.installer.get(), &LoaderInstaller_Base::failed);
    fixture.installer->install({game, loader, {}, {}});
    QTRY_COMPARE(failed.count(), 1);
    QVERIFY(fixture.server.requests.isEmpty());
}

void FabricLoaderTests::cancelEndsQuietly()
{
    Fixture fixture;
    QSignalSpy installed(fixture.installer.get(), &LoaderInstaller_Base::installed);
    QSignalSpy failed(fixture.installer.get(), &LoaderInstaller_Base::failed);
    fixture.server.route("/v2/loader/1.21.1", [&fixture](const FakeHttpRequest&)
    {
        fixture.installer->cancel();
        return FakeHttpReply{200, R"([{"loader":{"version":"0.16.10","stable":true}}])"};
    });
    fixture.installer->install({"1.21.1", {}, {}, {}});
    QTRY_COMPARE(fixture.server.requests.size(), 2);
    QTest::qWait(100);
    QCOMPARE(fixture.server.requests.size(), 2);
    QCOMPARE(installed.count() + failed.count(), 0);

    fixture.installer->install({"1.21.1", "0.16.10", {}, {}});
    QTRY_COMPARE(installed.count(), 1);
}
