//---------------------------------------------------------------------------
// Filename: ClientLaunchTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientLaunchTests.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QtTest>

#include "src/client/Client.h"
#include "src/client/ClientLaunchResolver.h"
#include "src/client/GamePaths.h"
#include "tests/support/TestFiles.h"
#include "tests/support/ZipBuilder.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    const PlayerSession session{"Steve", "0123abcd", "s3cret", "2535", "client-id"};

    VersionProfile profile(const QByteArray& json)
    {
        return VersionProfile::fromJson(QJsonDocument::fromJson(json).object());
    }

    ClientInstallation installation(const VersionProfile& profile)
    {
        return {profile, {}, GamePaths::versions().filePath(profile.clientJar.path), "/java"};
    }

    VersionProfile newProfile()
    {
        return profile(R"({"id": "1.21", "type": "release", "mainClass": "Main",
            "downloads": {"client": {"url": "x"}}, "assetIndex": {"id": "17", "url": "x"},
            "arguments": {
                "game": ["--username", "${auth_player_name}", "--version", "${version_name}", "--gameDir", "${game_directory}",
                         "--accessToken", "${auth_access_token}", "--xuid", "${auth_xuid}", "--userType", "${user_type}",
                         "--versionType", "${version_type}",
                         {"rules": [{"action": "allow", "features": {"is_demo_user": true}}], "value": "--demo"},
                         {"rules": [{"action": "allow", "features": {"is_quick_play_multiplayer": true}}],
                          "value": ["--quickPlayMultiplayer", "${quickPlayMultiplayer}"]}],
                "jvm": ["-Dnatives=${natives_directory}", "-Dbrand=${launcher_name}", "-cp", "${classpath}"]},
            "logging": {"client": {"argument": "-Dlog=${path}", "file": {"id": "log.xml", "url": "x"}}},
            "libraries": [{"name": "a:b:1"}]})");
    }

    VersionProfile oldProfile()
    {
        return profile(R"({"id": "1.7.2", "mainClass": "Main", "downloads": {"client": {"url": "x"}},
            "assetIndex": {"id": "legacy", "url": "x"},
            "minecraftArguments": "${auth_player_name} ${auth_session} --assetsDir ${game_assets} --userProperties ${user_properties}",
            "libraries": [{"name": "a:b:1"}, {"name": "a:n:1", "natives": {"linux": "n", "windows": "n", "osx": "n"}}]})");
    }

    QString native(const QString& path) { return QDir::toNativeSeparators(path); }
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ClientLaunchTests::init()
{
    mp_folder.reset(new QTemporaryDir);
    GamePaths::setRoot(mp_folder->path());
    writeFile(GamePaths::libraries().filePath("a/n/1/n-1-n.jar"),
              buildZip({{"liblwjgl.so", "native"}, {"META-INF/MANIFEST.MF", "x"}}));
}

void ClientLaunchTests::cleanup() { GamePaths::setRoot({}); }

void ClientLaunchTests::newVersion()
{
    Client client;
    client.setDir(QDir("/games/my client"));
    client.setJavaXms(512);
    client.setJavaXmx(2048);
    client.setJavaArgs({"", "-XX:+UseZGC"});
    const ClientLaunchCommand command = ClientLaunchResolver::resolve(client, installation(newProfile()), session);
    QVERIFY2(command.isValid(), qPrintable(command.error));
    QCOMPARE(command.program, QString("/java"));

    const QString natives = GamePaths::versions().filePath("1.21/natives");
    const QString classpath = native(GamePaths::libraries().filePath("a/b/1/b-1.jar")) + QDir::listSeparator()
                              + native(GamePaths::versions().filePath("1.21/1.21.jar"));
    QCOMPARE(command.arguments, QStringList({"-Xms512M", "-Xmx2048M", "-XX:+UseZGC",
        "-Dnatives=" + native(natives), "-Dbrand=Hopper", "-cp", classpath,
        "-Dlog=" + native(GamePaths::assets().filePath("log_configs/log.xml")), "Main",
        "--username", "Steve", "--version", "1.21", "--gameDir", native("/games/my client"), "--accessToken", "s3cret",
        "--xuid", "2535", "--userType", "msa", "--versionType", "release"}));
    QVERIFY(QFileInfo(natives).isDir());
}

void ClientLaunchTests::oldVersion()
{
    const QString assets = GamePaths::assets().filePath("virtual/legacy");
    QVERIFY(QDir().mkpath(assets));
    const Client client;
    const ClientInstallation old = installation(oldProfile());
    const ClientLaunchCommand command = ClientLaunchResolver::resolve(client, old, session);
    QVERIFY2(command.isValid(), qPrintable(command.error));

    const QString natives = GamePaths::versions().filePath("1.7.2/natives");
    QCOMPARE(command.arguments.first(), "-Djava.library.path=" + native(natives));
    QVERIFY(!command.arguments.value(2).contains("n-1-n.jar"));
    QCOMPARE(command.arguments.mid(3), QStringList({"Main", "Steve", "token:s3cret:0123abcd", "--assetsDir", native(assets),
                                                    "--userProperties", "{}"}));
    QCOMPARE(readFile(natives + "/liblwjgl.so"), QByteArray("native"));
    QVERIFY(!QFileInfo::exists(natives + "/META-INF"));

    //A game using them isn't disturbed by launching another
    writeFile(natives + "/liblwjgl.so", "in use");
    QVERIFY(ClientLaunchResolver::resolve(client, old, session).isValid());
    QCOMPARE(readFile(natives + "/liblwjgl.so"), QByteArray("in use"));
}

void ClientLaunchTests::joinsServer_data()
{
    QTest::addColumn<bool>("quickPlay");
    QTest::addColumn<QString>("address");
    QTest::addColumn<QStringList>("expected");
    QTest::newRow("new") << true << "localhost:25570" << QStringList{"--quickPlayMultiplayer", "localhost:25570"};
    QTest::newRow("new without port") << true << "play.example.net"
                                      << QStringList{"--quickPlayMultiplayer", "play.example.net"};
    QTest::newRow("old") << false << "localhost:25570" << QStringList{"--server", "localhost", "--port", "25570"};
    QTest::newRow("old without port") << false << "my_server.lan"
                                      << QStringList{"--server", "my_server.lan", "--port", "25565"};
    QTest::newRow("old IPv6") << false << "[::1]:25570" << QStringList{"--server", "::1", "--port", "25570"};
}

void ClientLaunchTests::joinsServer()
{
    QFETCH(bool, quickPlay);
    QFETCH(QString, address);
    QFETCH(QStringList, expected);
    const ClientInstallation target = installation(quickPlay ? newProfile() : oldProfile());
    const ClientLaunchCommand command = ClientLaunchResolver::resolve(Client(), target, session, address);
    QVERIFY2(command.isValid(), qPrintable(command.error));
    QCOMPARE(command.arguments.last(expected.size()), expected);
    QVERIFY(!ClientLaunchResolver::resolve(Client(), target, session, ":25565").isValid());
}

void ClientLaunchTests::forgeIgnoresGameJar()
{
    const VersionProfile forge = profile(R"({"id": "1.21-forge-51", "inheritsFrom": "1.21", "mainClass": "Bootstrap",
        "arguments": {"jvm": ["-DignoreList=asm,${version_name}.jar",
                              "-p", "${library_directory}/x.jar${classpath_separator}y.jar"], "game": ["--fml"]}})");
    const VersionProfile merged = VersionProfile::merged(newProfile(), forge);
    const ClientLaunchCommand command = ClientLaunchResolver::resolve(Client(), installation(merged), session);
    QVERIFY2(command.isValid(), qPrintable(command.error));
    QVERIFY(command.arguments.contains("-DignoreList=asm,1.21.jar"));
    QVERIFY(command.arguments.contains(native(GamePaths::libraries().absolutePath()) + "/x.jar"
                                       + QDir::listSeparator() + "y.jar"));
    QCOMPARE(command.arguments.value(command.arguments.indexOf("--version") + 1), QString("1.21-forge-51"));
    QCOMPARE(command.arguments.last(), QString("--fml"));
}

void ClientLaunchTests::hidesToken()
{
    for(const VersionProfile& version : {newProfile(), oldProfile()})
    {
        const ClientLaunchCommand command = ClientLaunchResolver::resolve(Client(), installation(version), session);
        QVERIFY(command.arguments.join(' ').contains("s3cret"));
        QVERIFY(!command.redacted().contains("s3cret"));
        QVERIFY(command.redacted().contains("<token>"));
        QVERIFY(command.redacted().contains("Steve"));
    }
}

void ClientLaunchTests::refusesIncompleteInstall()
{
    QVERIFY(!ClientLaunchResolver::resolve(Client(), {}, session).isValid());

    writeFile(GamePaths::libraries().filePath("a/n/1/n-1-n.jar"), "not a zip");
    const ClientLaunchCommand command = ClientLaunchResolver::resolve(Client(), installation(oldProfile()), session);
    QVERIFY(!command.isValid());
    QVERIFY2(command.error.contains("n-1-n.jar"), qPrintable(command.error));
}
