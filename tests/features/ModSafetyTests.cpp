//---------------------------------------------------------------------------
// Filename: ModSafetyTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModSafetyTests.h"
//---------------------------------------------------------------------------

#include <QCryptographicHash>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "src/mods/InstalledModsModel.h"
#include "src/mods/ModFileDownloader.h"
#include "src/mods/ModInstaller.h"
#include "src/mods/ModManager.h"
#include "src/mods/ModMetadataEnricher.h"
#include "src/mods/ModSidecar.h"
#include "src/mods/ModpackManifest.h"
#include "src/network/NetworkAccessManager.h"
#include "src/server/Server.h"
#include "tests/support/StaticHttpServer.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    void mf_initServer(Server& arg_server, const QString& arg_dir, FlavorInfo::eFlavors arg_flavor, const QString& arg_version)
    {
        arg_server.setServerDir(QDir(arg_dir));
        FlavorInfo info;
        info.flavor = arg_flavor;
        arg_server.setFlavorInfo(info);
        arg_server.setVersionInfo(VersionInfo{arg_version, VersionInfo::RELEASE, {}});
        arg_server.setStatus(Server::STOPPED);
    }
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ModSafetyTests::sidecarPreservesCorruptMetadata()
{
    QTemporaryDir temp;
    const QString contentDir = temp.path();

    QCOMPARE(ModSidecar::readChecked(contentDir).status, ModSidecar::eReadStatus::MISSING);
    QVERIFY(ModSidecar::setEntry(contentDir, "a.jar", QJsonObject{{"projectId", "p1"}}));
    QCOMPARE(ModSidecar::readChecked(contentDir).status, ModSidecar::eReadStatus::OK);
    QCOMPARE(ModSidecar::read(contentDir).value("a.jar").toObject().value("projectId").toString(), QStringLiteral("p1"));
    QVERIFY(ModSidecar::removeEntry(contentDir, "a.jar"));
    QVERIFY(!ModSidecar::read(contentDir).contains("a.jar"));

    //Corrupt JSON must never be overwritten; one backup copy is preserved
    const QByteArray corruptBytes = "{broken json";
    const QString sidecarPath = ModSidecar::path(contentDir);
    writeFile(sidecarPath, corruptBytes);

    QCOMPARE(ModSidecar::readChecked(contentDir).status, ModSidecar::eReadStatus::CORRUPT);
    QString error;
    QVERIFY(!ModSidecar::setEntry(contentDir, "b.jar", QJsonObject{{"projectId", "p2"}}, &error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(readFile(sidecarPath), corruptBytes);

    const QStringList backups = QDir(contentDir).entryList({".hopper_mods.json.corrupt-*"}, QDir::Files | QDir::Hidden);
    QCOMPARE(backups.size(), 1);
    QCOMPARE(readFile(QDir(contentDir).absoluteFilePath(backups.first())), corruptBytes);

    //Repeated mutating calls refuse cleanly and reuse the same backup
    QVERIFY(!ModSidecar::removeEntry(contentDir, "b.jar", &error));
    QVERIFY(!ModSidecar::write(contentDir, QJsonObject{{"x", QJsonObject{}}}, &error));
    QCOMPARE(readFile(sidecarPath), corruptBytes);
    QCOMPARE(QDir(contentDir).entryList({".hopper_mods.json.corrupt-*"}, QDir::Files | QDir::Hidden).size(), 1);

    //Non-object "files" field is also rejected as corrupt
    writeFile(sidecarPath, R"({"files": []})");
    QCOMPARE(ModSidecar::readChecked(contentDir).status, ModSidecar::eReadStatus::CORRUPT);
    QVERIFY(!ModSidecar::setEntry(contentDir, "c.jar", QJsonObject{{"projectId", "p3"}}, &error));
    QCOMPARE(readFile(sidecarPath), QByteArray(R"({"files": []})"));

    //Metadata enrichment must refuse to overwrite a corrupt sidecar
    QJsonObject files;
    QHash<QString, QJsonObject> versions{{"a.jar", QJsonObject{{"project_id", "p1"}, {"id", "v1"}, {"version_number", "1.0"}}}};
    QHash<QString, QJsonObject> projects{{"p1", QJsonObject{{"title", "A"}}}};
    QCOMPARE(ModMetadataEnricher::applyMatches(&files, versions, projects), 1);
    QVERIFY(!ModSidecar::write(contentDir, files, &error));
}

void ModSafetyTests::manifestRestrictsUrlsAndPlayerLists()
{
    for(const char* ok : {"https://cdn.modrinth.com/data/x/mod.jar",
                          "https://github.com/org/repo/releases/download/1/mod.jar",
                          "https://raw.githubusercontent.com/org/repo/main/mod.jar",
                          "https://gitlab.com/org/repo/-/raw/main/mod.jar",
                          "https://edge.forgecdn.net/files/1/2/mod.jar",
                          "https://mediafilez.forgecdn.net/files/1/2/mod.jar",
                          "https://media.forgecdn.net/files/1/2/mod.jar"})
        QVERIFY2(ModpackManifest::isAllowedDownloadUrl(QString::fromLatin1(ok)), ok);

    for(const char* bad : {"http://cdn.modrinth.com/data/x/mod.jar",
                           "https://evil.example/mod.jar",
                           "https://cdn.modrinth.com.evil.example/mod.jar",
                           "https://evil-cdn.modrinth.com/mod.jar",
                           "https://user:pass@cdn.modrinth.com/mod.jar",
                           "https://cdn.modrinth.com:8443/mod.jar",
                           "file:///etc/passwd",
                           "ftp://cdn.modrinth.com/mod.jar",
                           " https://cdn.modrinth.com/mod.jar"})
        QVERIFY2(!ModpackManifest::isAllowedDownloadUrl(QString::fromLatin1(bad)), bad);

    QTemporaryDir temp;
    ModpackTarget target{temp.path(), "1.21.4", FlavorInfo{FlavorInfo::FABRIC}};
    const QJsonObject index{
        {"dependencies", QJsonObject{{"minecraft", "1.21.4"}, {"fabric-loader", "0.16.0"}}},
        {"files", QJsonArray{
            QJsonObject{{"path", "mods/good.jar"},
                        {"hashes", QJsonObject{{"sha1", "abc"}}},
                        {"downloads", QJsonArray{"http://cdn.modrinth.com/a.jar",
                                                 "https://evil.example/a.jar",
                                                 "https://cdn.modrinth.com/a.jar"}}},
            QJsonObject{{"path", "mods/bad.jar"},
                        {"hashes", QJsonObject{{"sha1", "def"}}},
                        {"downloads", QJsonArray{"http://cdn.modrinth.com/b.jar",
                                                 "https://evil.example/b.jar"}}}}}};

    const ModpackManifest manifest = ModpackManifest::fromModrinthIndex(index, target);
    QVERIFY2(manifest.error.isEmpty(), qPrintable(manifest.error));
    QCOMPARE(manifest.downloads.size(), 1);
    QCOMPARE(manifest.downloads.first().url, QStringLiteral("https://cdn.modrinth.com/a.jar"));
    QCOMPARE(manifest.skipped.size(), 1);

    //Explicit test host override accepts custom HTTPS host without weakening default
    const ModpackManifest custom = ModpackManifest::fromModrinthIndex(index, target, {"evil.example"});
    QCOMPARE(custom.downloads.size(), 2);
    QVERIFY(!ModpackManifest::isAllowedDownloadUrl("https://evil.example/a.jar"));

    //Player list file inside modrinth.index.json refuses the entire pack
    const QJsonObject withOps{
        {"dependencies", QJsonObject{{"minecraft", "1.21.4"}, {"fabric-loader", "0.16.0"}}},
        {"files", QJsonArray{
            QJsonObject{{"path", "OPS.JSON."},
                        {"hashes", QJsonObject{{"sha1", "abc"}}},
                        {"downloads", QJsonArray{"https://cdn.modrinth.com/ops.json"}}}}}};
    const ModpackManifest refused = ModpackManifest::fromModrinthIndex(withOps, target);
    QVERIFY(!refused.error.isEmpty());
    QVERIFY(refused.error.contains("player list"));
}

void ModSafetyTests::downloaderEnforcesSizeAndHashLimits()
{
    NetworkAccessManager::instance().init();
    QTemporaryDir temp;
    const QByteArray body = QByteArray("0123456789abcdef").repeated(128);
    const QString sha1 = QString::fromLatin1(QCryptographicHash::hash(body, QCryptographicHash::Sha1).toHex());
    StaticHttpServer server(body);

    //Within limit and matching SHA-1 succeeds
    {
        ModFileDownloader downloader;
        downloader.setMaxDownloadBytes(body.size());
        QSignalSpy finished(&downloader, &ModFileDownloader::finished);
        QSignalSpy failed(&downloader, &ModFileDownloader::failed);
        const QString savePath = QDir(temp.path()).filePath("ok.jar");
        ModDownloadTask task;
        task.fileName = "ok.jar";
        task.url = server.url("ok.jar");
        task.sha1 = sha1;
        downloader.start(task, savePath);
        QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 5000);
        QCOMPARE(failed.count(), 0);
        QCOMPARE(readFile(savePath), body);
    }

    //Exceeding maxDownloadBytes fails cleanly and deletes the partial file
    {
        ModFileDownloader downloader;
        downloader.setMaxDownloadBytes(128);
        QSignalSpy finished(&downloader, &ModFileDownloader::finished);
        QSignalSpy failed(&downloader, &ModFileDownloader::failed);
        const QString savePath = QDir(temp.path()).filePath("too-big.jar");
        ModDownloadTask task;
        task.fileName = "too-big.jar";
        task.url = server.url("too-big.jar");
        task.sha1 = sha1;
        downloader.start(task, savePath);
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 5000);
        QCOMPARE(finished.count(), 0);
        QVERIFY(failed.first().first().toString().contains("maximum download size"));
        QVERIFY(!QFile::exists(savePath));
        QVERIFY(!QFile::exists(savePath + ".part"));
    }

    //Hash mismatch fails cleanly and removes partial file
    {
        ModFileDownloader downloader;
        QSignalSpy failed(&downloader, &ModFileDownloader::failed);
        const QString savePath = QDir(temp.path()).filePath("bad-hash.jar");
        ModDownloadTask task;
        task.fileName = "bad-hash.jar";
        task.url = server.url("bad-hash.jar");
        task.sha1 = QStringLiteral("0000000000000000000000000000000000000000");
        downloader.start(task, savePath);
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 5000);
        QVERIFY(failed.first().first().toString().contains("integrity"));
        QVERIFY(!QFile::exists(savePath));
        QVERIFY(!QFile::exists(savePath + ".part"));
    }
}

void ModSafetyTests::installerBlocksActiveServerMutations()
{
    QTemporaryDir temp;
    Server server;
    mf_initServer(server, temp.path(), FlavorInfo::FABRIC, "1.21.4");
    InstalledModsModel installed;
    installed.setServer(&server);
    ModInstaller installer(&installed);
    installer.setServer(&server);

    QSignalSpy errors(&installer, &ModInstaller::errorOccurred);
    QSignalSpy projectFailed(&installer, &ModInstaller::projectInstallFailed);

    for(const Server::eServerStatus busy : {Server::STARTING, Server::RUNNING, Server::STOPPING, Server::GENERATING})
    {
        errors.clear();
        server.setStatus(busy);
        installer.installModpack("pack-id", "Pack", "modrinth");
        QCOMPARE(errors.count(), 1);
        QVERIFY(!installer.modpackActive());
        QVERIFY(!server.modpackInstalling());
    }

    server.setStatus(Server::RUNNING);
    errors.clear();
    ModResolveTask task;
    task.projectId = "proj-1";
    task.id = "proj-1";
    installer.enqueue(task);
    QCOMPARE(errors.count(), 1);
    QCOMPARE(projectFailed.count(), 1);
    QCOMPARE(projectFailed.first().first().toString(), QStringLiteral("proj-1"));

    //Already locked server refuses a second concurrent modpack install
    server.setStatus(Server::STOPPED);
    server.setModpackInstalling(true);
    errors.clear();
    installer.installModpack("pack-2", "Pack 2", "modrinth");
    QCOMPARE(errors.count(), 1);
    QVERIFY(!installer.modpackActive());

    //ModManager refuses enable/delete/conflict edits while server runs or pack installs
    ModManager manager;
    manager.setServer(&server);
    QSignalSpy mgrErrors(&manager, &ModManager::errorOccurred);
    const QDir modsDir(QDir(temp.path()).filePath("mods"));
    writeFile(modsDir.filePath("a.jar"), "jar");
    manager.setModEnabled("a.jar", false);
    manager.deleteMod("a.jar");
    manager.resolveConflict("a.jar", {"a.jar"}, "delete");
    QCOMPARE(mgrErrors.count(), 3);
    QVERIFY(QFile::exists(modsDir.filePath("a.jar")));
}
