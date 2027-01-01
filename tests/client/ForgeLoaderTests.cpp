//---------------------------------------------------------------------------
// Filename: ForgeLoaderTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ForgeLoaderTests.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QJsonArray>
#include <QPointer>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QtTest/QTest>
#include <functional>
#include <memory>

#include "src/client/ForgeInstallProfile.h"
#include "src/client/GamePaths.h"
#include "tests/client/ForgeFixture.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    const QString PATCHED = "net/neoforged/neoforge/21.1.77/neoforge-21.1.77-client.jar";
}

#define WAIT_FOR(spy) QTRY_VERIFY2_WITH_TIMEOUT((spy)->count() == 1, qPrintable(fixture.reason()), 15000)

//---------------------------------------------------------------------------
// Setup
//---------------------------------------------------------------------------
void ForgeLoaderTests::cleanup()
{
    GamePaths::setRoot({});
    LoaderInstaller_Base::setBaseUrl({});
}

//---------------------------------------------------------------------------
// Installing
//---------------------------------------------------------------------------
void ForgeLoaderTests::installsOnceThenWorksOffline()
{
    ForgeFixture fixture;
    fixture.publish();
    QSignalSpy progress(fixture.installer.get(), &LoaderInstaller_Base::progress);
    fixture.installer->install(fixture.request());
    WAIT_FOR(fixture.installed);

    QCOMPARE(fixture.installed->first().at(0).toJsonObject(), fixture.version);
    QCOMPARE(fixture.installed->first().at(1).toString(), FORGE_TEST_LOADER);
    QCOMPARE(progress.last().at(0), progress.last().at(1));
    QCOMPARE(readFile(fixture.library(PATCHED)), "patched");
    QCOMPARE(readFile(fixture.library("net/neoforged/neoforge/21.1.77/universal.jar")), "universal");
    QCOMPARE(readFile(fixture.library("org/example/game/3.0/game-3.0.jar")), "game");

    const QStringList steps = fixture.steps();
    QCOMPARE(steps.size(), 2);
    QCOMPARE(steps.first(), "slim client 1.21.1");
    const QStringList values = steps.last().split('|');
    QCOMPARE(values.at(0), fixture.clientJar);
    QVERIFY(values.at(1).endsWith("/installer.jar"));
    QCOMPARE(values.at(2), GamePaths::libraries().absolutePath());
    QVERIFY(values.at(3).endsWith("/data/client.lzma"));
    QCOMPARE(values.at(4), "[a.b:c:1@txt]"); //Only whole arguments name libraries
    QVERIFY(!QFile::exists(values.at(1)));

    fixture.server.close();
    fixture.create(FlavorInfo::NEOFORGE);
    fixture.installer->install(fixture.request());
    WAIT_FOR(fixture.installed);
    QCOMPARE(fixture.installed->first().at(0).toJsonObject(), fixture.version);
    QCOMPARE(fixture.steps().size(), 2);
}

void ForgeLoaderTests::interruptedInstallContinues()
{
    ForgeFixture fixture;
    const QJsonArray processors = fixture.install.value("processors").toArray();
    ForgeFixture::append(fixture.install, "processors", ForgeFixture::step({"fail", "on purpose"}));
    fixture.publish();
    fixture.installer->install(fixture.request());
    WAIT_FOR(fixture.failed);
    QVERIFY2(fixture.reason().contains("net.neoforged.Tool fail on purpose"), qPrintable(fixture.reason()));
    QCOMPARE(fixture.installed->count(), 0);

    //Finished libraries and checked outputs are kept, a damaged one is not
    writeFile(fixture.library("org/example/helper/2.0/helper-2.0.jar"), "damaged");
    fixture.install.insert("processors", processors);
    fixture.publish();
    fixture.installer->install(fixture.request());
    WAIT_FOR(fixture.installed);
    QCOMPARE(fixture.server.count(fixture.libraryUrls.at(0)), 1);
    QCOMPARE(fixture.server.count(fixture.libraryUrls.at(1)), 2);
    QCOMPARE(fixture.steps().filter("slim client").size(), 1);

    //A lost file only the installer makes needs the installer again
    QVERIFY(QFile::remove(fixture.library(PATCHED)));
    fixture.create(FlavorInfo::NEOFORGE);
    fixture.installer->install(fixture.request());
    WAIT_FOR(fixture.installed);
    QVERIFY(QFile::exists(fixture.library(PATCHED)));
}

void ForgeLoaderTests::latestLoaderIsChosen_data()
{
    QTest::addColumn<int>("flavor");
    QTest::addColumn<QString>("expected");
    QTest::newRow("neoforge") << int(FlavorInfo::NEOFORGE) << "21.1.77";
    QTest::newRow("forge") << int(FlavorInfo::FORGE) << "1.21.1-52.0.10";
}

void ForgeLoaderTests::latestLoaderIsChosen()
{
    QFETCH(int, flavor);
    QFETCH(QString, expected);

    ForgeFixture fixture;
    fixture.server.serve("/maven/maven-metadata.xml", "<metadata><versioning><versions>"
        "<version>21.1.9</version><version>21.1.77</version><version>21.1.78-beta</version><version>21.4.1</version>"
        "<version>1.21.1-52.0.9</version><version>1.21.1-52.0.10</version><version>1.21.4-54.0.1</version>"
        "</versions></versioning></metadata>");
    fixture.publish(flavor == FlavorInfo::FORGE ? "forge" : "neoforge", expected);
    fixture.create(FlavorInfo::eFlavors(flavor));
    fixture.installer->install(fixture.request({}));
    WAIT_FOR(fixture.installed);
    QCOMPARE(fixture.installed->first().at(1).toString(), expected);
}

//---------------------------------------------------------------------------
// Refusing and failing
//---------------------------------------------------------------------------
void ForgeLoaderTests::badInstallersAreRefused_data()
{
    using Change = std::function<void(ForgeFixture&)>;
    QTest::addColumn<Change>("change");
    QTest::addColumn<QString>("expected");
    const auto row = [](const char* name, const Change& change, const QString& expected)
    {
        QTest::newRow(name) << change << expected;
    };
    row("bundled path", [](ForgeFixture& f) { f.files.append(ZipBuilderEntry{"maven/../../outside", "x"}); }, "unsafe path");
    row("library path", [](ForgeFixture& f) { f.addOwnLibrary("a:b:1", "../../outside"); }, "unsafe path");
    row("data path", [](ForgeFixture& f) { f.setData("BAD", "/../../outside"); }, "unsafe path");
    row("data artifact", [](ForgeFixture& f) { f.setData("BAD", "[a:b:1/../../../../../outside]"); }, "unsafe path");
    row("output", [](ForgeFixture& f) { f.install.insert("processors", QJsonArray{
        ForgeFixture::step({"fail", "x"}, {{"{ROOT}/../outside", "'00'"}})}); }, "unsafe output");
    row("unknown token", [](ForgeFixture& f) { f.install.insert("processors", QJsonArray{ForgeFixture::step({"{NOPE}"})}); }, "{NOPE}");
    row("newer format", [](ForgeFixture& f) { f.install.insert("spec", 2); }, "format");
    row("another game version", [](ForgeFixture& f) { f.install.insert("minecraft", "1.20.4"); }, "1.20.4");
    row("no version file", [](ForgeFixture& f) { f.install.insert("json", "/missing.json"); }, "missing.json");
}

void ForgeLoaderTests::badInstallersAreRefused()
{
    QFETCH(std::function<void(ForgeFixture&)>, change);
    QFETCH(QString, expected);

    ForgeFixture fixture;
    change(fixture);
    fixture.publish();
    fixture.installer->install(fixture.request());
    WAIT_FOR(fixture.failed);
    QVERIFY2(fixture.reason().contains(expected), qPrintable(fixture.reason()));
    QVERIFY(fixture.steps().isEmpty());
    QCOMPARE(QDir(fixture.folder.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size(), 2);
    QVERIFY(!QFile::exists(GamePaths::root().filePath("outside")));
}

void ForgeLoaderTests::failuresSayWhy_data()
{
    using Change = std::function<void(ForgeFixture&, LoaderInstallRequest&)>;
    QTest::addColumn<Change>("change");     //Applied after publishing
    QTest::addColumn<QString>("expected");
    const auto row = [](const char* name, const Change& change, const QString& expected)
    {
        QTest::newRow(name) << change << expected;
    };
    row("damaged installer", [](ForgeFixture& f, auto&) { f.server.serve(f.installerUrl, "damaged"); }, "integrity");
    row("no checksum", [](ForgeFixture& f, auto&) { f.server.serve(f.installerUrl + ".sha1", "<html>"); }, "checksum");
    row("unknown loader", [](ForgeFixture&, LoaderInstallRequest& r) { r.loaderVersion = "21.1.1"; }, "21.1.1");
    row("unsafe loader", [](ForgeFixture&, LoaderInstallRequest& r) { r.loaderVersion = "../21.1.1"; }, "isn't a loader version");
    row("damaged library", [](ForgeFixture& f, auto&) { f.server.serve(f.libraryUrls.at(1), "damaged"); }, "helper-2.0.jar");
    row("no Java", [](ForgeFixture&, LoaderInstallRequest& r) { r.javaPath = "/no/such/java"; }, "Choose another Java");
    row("wrong output", [](ForgeFixture& f, auto&) { f.setData("SLIM_SHA", "'" + QString(40, '0') + "'"); f.publish(); },
        "client-1.21.1-slim.jar");
    row("library nobody made", [](ForgeFixture& f, auto&) { f.addOwnLibrary("a:b:1", "a/b/1/b-1.jar"); f.publish(); }, "b-1.jar");
    row("missing tool", [](ForgeFixture& f, auto&) { f.install.remove("libraries"); f.publish(); }, "tool-1.0-fatjar.jar");
    row("no loader for the game", [](ForgeFixture& f, LoaderInstallRequest& r)
    {
        r.loaderVersion.clear();
        f.server.serve("/maven/maven-metadata.xml", "<metadata><version>21.4.1</version></metadata>");
    }, "no NeoForge for Minecraft 1.21.1");
}

void ForgeLoaderTests::failuresSayWhy()
{
    using Change = std::function<void(ForgeFixture&, LoaderInstallRequest&)>;
    QFETCH(Change, change);
    QFETCH(QString, expected);

    ForgeFixture fixture;
    fixture.publish();
    LoaderInstallRequest request = fixture.request();
    change(fixture, request);
    fixture.installer->install(request);
    WAIT_FOR(fixture.failed);
    QVERIFY2(fixture.reason().contains(expected), qPrintable(fixture.reason()));
    QCOMPARE(fixture.installed->count(), 0);
}

void ForgeLoaderTests::oldForgeIsRefused()
{
    ForgeFixture fixture;
    fixture.create(FlavorInfo::FORGE);
    LoaderInstallRequest request = fixture.request("1.19.2-43.4.0");
    request.gameVersion = "1.19.2";
    fixture.installer->install(request);
    WAIT_FOR(fixture.failed);
    QVERIFY2(fixture.reason().contains("1.20.1"), qPrintable(fixture.reason()));
    QVERIFY(fixture.server.requests.isEmpty());
}

void ForgeLoaderTests::cancelStopsJava()
{
    ForgeFixture fixture;
    const QString started = fixture.folder.filePath("started");
    fixture.install.insert("processors", QJsonArray{ForgeFixture::step({"hang", started})});
    fixture.publish();
    fixture.installer->install(fixture.request());
    QTRY_VERIFY(QFile::exists(started));

    const QPointer<QProcess> process = fixture.installer->findChild<QProcess*>();
    QVERIFY(process);
    fixture.installer->cancel();
    QVERIFY(!process || process->state() == QProcess::NotRunning);
    QTest::qWait(50);
    QCOMPARE(fixture.installed->count() + fixture.failed->count(), 0);
}

void ForgeLoaderTests::secondInstallWaitsAndReuses()
{
    ForgeFixture fixture;
    fixture.publish();
    const std::unique_ptr<LoaderInstaller_Base> second(LoaderInstaller_Base::create(FlavorInfo::NEOFORGE, nullptr));
    QSignalSpy secondInstalled(second.get(), &LoaderInstaller_Base::installed);
    fixture.installer->install(fixture.request());
    second->install(fixture.request());
    QTRY_COMPARE_WITH_TIMEOUT(secondInstalled.count(), 1, 15000);
    QCOMPARE(fixture.installed->count(), 1);
    QCOMPARE(fixture.server.count(fixture.installerUrl), 1);
    QCOMPARE(fixture.steps().size(), 2);
}

//---------------------------------------------------------------------------
// Formats
//---------------------------------------------------------------------------
void ForgeLoaderTests::mainClassSpansLines()
{
    QCOMPARE(ForgeInstallProfile::mainClass("Manifest-Version: 1.0\r\nMain-Class: net.neoforged.very.\r\n long\r\n .Name\r\nX: y\r\n"),
             "net.neoforged.very.long.Name");
    QCOMPARE(ForgeInstallProfile::mainClass("main-class: a.B"), "a.B");
    QCOMPARE(ForgeInstallProfile::mainClass("X: y\n\nName: a\nMain-Class: a.B\n"), "");
    QCOMPARE(ForgeInstallProfile::mainClass(""), "");
}

void ForgeLoaderTests::tokensFollowTheInstallersRules_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>("valid");
    QTest::addColumn<QString>("expected");
    QTest::newRow("plain") << "--task" << true << "--task";
    QTest::newRow("token") << "{A}" << true << "one {B}";
    QTest::newRow("inline") << "x/{A}/{B}.jar" << true << "x/one {B}/two.jar";
    QTest::newRow("quoted") << "'{A}'" << true << "{A}";
    QTest::newRow("escaped") << "\\{A\\}\\'" << true << "{A}'";
    QTest::newRow("unknown") << "{C}" << false << "";
    QTest::newRow("unclosed") << "{A" << false << "";
    QTest::newRow("bad escape") << "a\\" << false << "";
}

void ForgeLoaderTests::tokensFollowTheInstallersRules()
{
    QFETCH(QString, text);
    QFETCH(bool, valid);
    QFETCH(QString, expected);
    QString result;
    QCOMPARE(ForgeInstallProfile::replaceTokens({{"A", "one {B}"}, {"B", "two"}}, text, result), valid);
    if(valid) QCOMPARE(result, expected);
}

void ForgeLoaderTests::realJavaRunsAStep()
{
    const QString java = QStandardPaths::findExecutable("java");
    const QString javac = QStandardPaths::findExecutable("javac");
    if(java.isEmpty() || javac.isEmpty()) QSKIP("Needs a JDK");

    //The step's main class calls one that only its classpath has
    ForgeFixture fixture;
    const QDir sources(fixture.folder.filePath("sources"));
    writeFile(sources.filePath("net/neoforged/Tool.java"),
              "package net.neoforged; public class Tool { public static void main(String[] a) throws Exception {"
              "java.nio.file.Files.writeString(java.nio.file.Path.of(a[1]), a[0] + org.example.Helper.text()); } }");
    writeFile(sources.filePath("org/example/Helper.java"),
              "package org.example; public class Helper { public static String text() { return \" helped\"; } }");
    QCOMPARE(QProcess::execute(javac, {"-d", sources.path(), sources.filePath("net/neoforged/Tool.java"),
                                       sources.filePath("org/example/Helper.java")}), 0);

    fixture.install.remove("libraries");
    fixture.addLibrary(fixture.install, "net.neoforged:tool:1.0:fatjar", buildZip({
        {"META-INF/MANIFEST.MF", "Manifest-Version: 1.0\nMain-Class: net.neoforged.Tool\n"},
        {"net/neoforged/Tool.class", readFile(sources.filePath("net/neoforged/Tool.class")), true}}));
    fixture.addLibrary(fixture.install, "org.example:helper:2.0", buildZip({
        {"org/example/Helper.class", readFile(sources.filePath("org/example/Helper.class")), true}}));
    fixture.install.insert("processors", QJsonArray{
        ForgeFixture::step({"{SIDE} \"step\"", "{PATCHED}"}, {{"{PATCHED}", "'" + QString(ForgeFixture::sha1("client \"step\" helped")) + "'"}})});
    fixture.publish();

    LoaderInstallRequest request = fixture.request();
    request.javaPath = java;
    fixture.installer->install(request);
    WAIT_FOR(fixture.installed);
    QCOMPARE(readFile(fixture.library(PATCHED)), "client \"step\" helped");
}
