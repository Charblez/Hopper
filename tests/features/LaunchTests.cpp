//---------------------------------------------------------------------------
// Filename: LaunchTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LaunchTests.h"
//---------------------------------------------------------------------------

#include <QTemporaryDir>
#include <QtTest>

#include "src/java/JavaRuntimeDiscovery.h"
#include "src/java/JavaRuntimeManager.h"
#include "src/server/Server.h"
#include "src/server/ServerLaunchResolver.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void LaunchTests::launchResolver()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    QVERIFY(ServerLaunchResolver::targetArguments(dir, FlavorInfo::VANILLA).isEmpty());

    writeFile(dir.filePath("server.jar"), "jar");
    QCOMPARE(ServerLaunchResolver::targetArguments(dir, FlavorInfo::PAPER), QStringList({"-jar", "server.jar"}));

    //Old forge: its own jar beats server.jar, installers are skipped
    writeFile(dir.filePath("forge-1.16.5-36.2.39-installer.jar"), "x");
    writeFile(dir.filePath("forge-1.16.5-36.2.39.jar"), "x");
    QCOMPARE(ServerLaunchResolver::targetArguments(dir, FlavorInfo::FORGE),
             QStringList({"-jar", "forge-1.16.5-36.2.39.jar"}));

#ifdef Q_OS_WIN
    const QString argsName = "win_args.txt";
#else
    const QString argsName = "unix_args.txt";
#endif
    //Modern forge: newest args file wins
    writeFile(dir.filePath("libraries/net/minecraftforge/forge/1.20.1-47.2.0/" + argsName), "x");
    writeFile(dir.filePath("libraries/net/minecraftforge/forge/1.20.1-47.10.1/" + argsName), "x");
    QCOMPARE(ServerLaunchResolver::targetArguments(dir, FlavorInfo::FORGE),
             QStringList({"@libraries/net/minecraftforge/forge/1.20.1-47.10.1/" + argsName}));

    Server server;
    server.setServerDir(dir);
    server.setFlavorInfo({FlavorInfo::FORGE});
    server.setJavaXms(512);
    server.setJavaXmx(1024);
    server.setJavaArgs({"", "-Dx=y"});
    const ServerLaunchCommand command = ServerLaunchResolver::resolve(server);
    QVERIFY(command.isValid());
    QCOMPARE(command.program, QString("java"));
    QCOMPARE(command.arguments, QStringList({"-Xms512M", "-Xmx1024M", "-Dx=y",
                                             "@libraries/net/minecraftforge/forge/1.20.1-47.10.1/" + argsName, "nogui"}));
}

void LaunchTests::javaRequirements()
{
    QCOMPARE(JavaRuntimeManager::requiredJavaMajor("1.16.5"), 8);
    QCOMPARE(JavaRuntimeManager::requiredJavaMajor("1.17.1"), 16);
    QCOMPARE(JavaRuntimeManager::requiredJavaMajor("1.20.4"), 17);
    QCOMPARE(JavaRuntimeManager::requiredJavaMajor("1.20.5"), 21);
    QCOMPARE(JavaRuntimeManager::requiredJavaMajor("1.21.11"), 21);
    QCOMPARE(JavaRuntimeManager::requiredJavaMajor("26.3"), 25);
    QCOMPARE(JavaRuntimeManager::requiredJavaMajor("24w14a"), -1);
    QCOMPARE(JavaRuntimeDiscovery::majorVersionOf("1.8.0_402"), 8);
    QCOMPARE(JavaRuntimeDiscovery::majorVersionOf("21.0.4"), 21);
    QCOMPARE(JavaRuntimeDiscovery::majorVersionOf("25"), 25);
    QCOMPARE(JavaRuntimeDiscovery::majorVersionOf(""), -1);
}
