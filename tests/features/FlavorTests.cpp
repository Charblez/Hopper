//---------------------------------------------------------------------------
// Filename: FlavorTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FlavorTests.h"
//---------------------------------------------------------------------------

#include <QtTest>

#include "src/fabric/FabricManifestHandler.h"
#include "src/forge/ForgeManifestHandler.h"
#include "src/neoforge/NeoForgeManifestHandler.h"
#include "src/paper/PaperManifestHandler.h"
#include "src/purpur/PurpurManifestHandler.h"
#include "src/spigot/SpigotManifestHandler.h"
#include "src/version/VersionUtils.h"
#include "tests/support/VersionLists.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void FlavorTests::versionUtils()
{
    QCOMPARE(VersionUtils::numericParts("1.20.4-pre1"), QList<int>({1, 20, 4}));
    QVERIFY(VersionUtils::numericParts("24w14a").isEmpty());
    QVERIFY(VersionUtils::compare("1.21", "1.21.0") == 0);
    QVERIFY(VersionUtils::compare("26.1", "1.21.11") > 0);
    QVERIFY(VersionUtils::isAtLeast("1.8.9", "1.8"));
    QVERIFY(!VersionUtils::isAtLeast("1.7.10", "1.8"));
    QCOMPARE(VersionUtils::guessReleaseType("1.21.4"), VersionInfo::RELEASE);
    QCOMPARE(VersionUtils::guessReleaseType("1.21.11-rc3"), VersionInfo::SNAPSHOT);
    QStringList versions = {"1.9", "1.21.4", "26.1", "1.10.2"};
    VersionUtils::sortNewestFirst(versions);
    QCOMPARE(versions, QStringList({"26.1", "1.21.4", "1.10.2", "1.9"}));
}

void FlavorTests::manifestParsers()
{
    QList<VersionInfo> versions;
    QString error;

    //Shapes match the live APIs
    QVERIFY(PaperManifestHandler().parseManifest(
        R"({"project":{"id":"paper"},"versions":{"26.1":["26.1.2"],"1.21":["1.21.11","1.21.11-rc3","1.21.4"]}})",
        versions, error));
    QCOMPARE(versionsOf(versions), QStringList({"1.21.11", "1.21.11-rc3", "1.21.4", "26.1.2"}));
    QCOMPARE(versions[1].releaseType, VersionInfo::SNAPSHOT);

    QStringList builds;
    QVERIFY(PaperManifestHandler().parseSecondaries(R"([{"id":231},{"id":232}])", "1.21.4", builds, error));
    QCOMPARE(builds, QStringList({"232", "231"}));

    QVERIFY(PurpurManifestHandler().parseManifest(R"({"versions":["1.14.1","1.21.4","26.2","bad"]})", versions, error));
    QCOMPARE(versionsOf(versions), QStringList({"1.14.1", "1.21.4", "26.2"}));
    QVERIFY(PurpurManifestHandler().parseSecondaries(R"({"builds":{"latest":"3","all":["1","2","3"]}})", "1.21.4", builds, error));
    QCOMPARE(builds, QStringList({"3", "2", "1"}));

    QVERIFY(FabricManifestHandler().parseManifest(
        R"([{"version":"26.4-snapshot-3","stable":false},{"version":"26.3","stable":true}])", versions, error));
    QCOMPARE(versions[0].releaseType, VersionInfo::SNAPSHOT);
    QCOMPARE(versions[1].releaseType, VersionInfo::RELEASE);
    QVERIFY(FabricManifestHandler().parseSecondaries(
        R"([{"loader":{"version":"0.19.5","stable":true}},{"loader":{"version":"0.19.5-beta","stable":false}},{"loader":{"version":"0.19.4","stable":true}}])",
        "1.21.4", builds, error));
    QCOMPARE(builds, QStringList({"0.19.5", "0.19.4"}));

    const QByteArray forgeXml = "<metadata><versioning><versions>"
                                "<version>1.20.1-47.2.0</version><version>1.20.1-47.10.1</version>"
                                "<version>26.3-66.0.10</version><version>1.7.10-10.13.4.1614-1.7.10</version>"
                                "</versions></versioning></metadata>";
    QVERIFY(ForgeManifestHandler().parseManifest(forgeXml, versions, error));
    QCOMPARE(versionsOf(versions), QStringList({"1.20.1", "26.3", "1.7.10"}));
    QVERIFY(ForgeManifestHandler().parseSecondaries(forgeXml, "1.20.1", builds, error));
    QCOMPARE(builds, QStringList({"1.20.1-47.10.1", "1.20.1-47.2.0"}));
    QVERIFY(!ForgeManifestHandler().parseManifest("<metadata><unclosed>", versions, error));

    QVERIFY(SpigotManifestHandler().parseManifest(
        R"({"versions":[{"id":"26.3","type":"release","releaseTime":"2026-09-01T00:00:00+00:00"},
                        {"id":"26.4-snapshot-1","type":"snapshot","releaseTime":""},
                        {"id":"1.7.10","type":"release","releaseTime":""}]})", versions, error));
    QCOMPARE(versionsOf(versions), QStringList({"26.3"}));
}

void FlavorTests::neoForgeVersionMapping()
{
    QCOMPARE(NeoForgeManifestHandler::minecraftVersionFor("20.2.88"), QString("1.20.2"));
    QCOMPARE(NeoForgeManifestHandler::minecraftVersionFor("21.0.167"), QString("1.21"));
    QCOMPARE(NeoForgeManifestHandler::minecraftVersionFor("21.1.259"), QString("1.21.1"));
    QCOMPARE(NeoForgeManifestHandler::minecraftVersionFor("26.1.2.115"), QString("26.1.2"));
    QCOMPARE(NeoForgeManifestHandler::minecraftVersionFor("26.3.0.69-beta"), QString("26.3"));
    QCOMPARE(NeoForgeManifestHandler::minecraftVersionFor("47.1.3"), QString("47.1.3"));
    QCOMPARE(NeoForgeManifestHandler::minecraftVersionFor("junk"), QString());
    QCOMPARE(NeoForgeManifestHandler::loadersFor({"21.1.77", "21.1.259", "21.0.1", "21.1.100"}, "1.21.1"),
             QStringList({"21.1.259", "21.1.100", "21.1.77"}));
}
