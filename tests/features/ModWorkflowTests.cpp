//---------------------------------------------------------------------------
// Filename: ModWorkflowTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModWorkflowTests.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "src/mods/CurseForgeApi.h"
#include "src/mods/InstalledMod.h"
#include "src/mods/InstalledModsModel.h"
#include "src/mods/ModInstallTasks.h"
#include "src/mods/ModMetadataEnricher.h"
#include "src/mods/ModSidecar.h"
#include "src/mods/ModUpdateChecker.h"
#include "src/mods/ModpackManifest.h"
#include "src/mods/ModpackReplies.h"
#include "src/server/Server.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QByteArray mf_json(const QJsonObject& arg_obj)
    {
        return QJsonDocument(arg_obj).toJson(QJsonDocument::Compact);
    }

    QByteArray mf_jsonArray(const QJsonArray& arg_arr)
    {
        return QJsonDocument(arg_arr).toJson(QJsonDocument::Compact);
    }
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ModWorkflowTests::updateCheckerEvaluatesReplies()
{
    const QByteArray modrinthReply = mf_jsonArray({
        QJsonObject{{"id", "old"}, {"version_number", "1.0.0"}, {"date_published", "2025-01-01T00:00:00Z"},
                    {"files", QJsonArray{QJsonObject{{"filename", "a.jar"}}}}},
        QJsonObject{{"id", "new"}, {"version_number", "2.0.0"}, {"date_published", "2026-01-01T00:00:00Z"},
                    {"files", QJsonArray{QJsonObject{{"filename", "a-2.jar"}}}}}});
    const auto mrNew = ModUpdateChecker::evaluateReply(modrinthReply, "modrinth", "old");
    QVERIFY(mrNew.ok && mrNew.hasUpdate);
    QCOMPARE(mrNew.latestVersionId, QStringLiteral("new"));
    QCOMPARE(mrNew.latestVersionName, QStringLiteral("2.0.0"));
    QVERIFY(!ModUpdateChecker::evaluateReply(modrinthReply, "modrinth", "new").hasUpdate);
    QVERIFY(!ModUpdateChecker::evaluateReply(modrinthReply, "modrinth", "").hasUpdate);
    QVERIFY(!ModUpdateChecker::evaluateReply("{bad", "modrinth", "old").ok);

    //CurseForge prefers release over newer beta/alpha and skips server packs & unavailable files
    const QByteArray cfReply = mf_json({{"data", QJsonArray{
        QJsonObject{{"id", 10}, {"displayName", "1.0-alpha"}, {"releaseType", 3}, {"fileDate", "2026-12-01T00:00:00Z"}},
        QJsonObject{{"id", 20}, {"displayName", "1.0-server"}, {"releaseType", 1}, {"isServerPack", true}, {"fileDate", "2026-12-02T00:00:00Z"}},
        QJsonObject{{"id", 30}, {"displayName", "1.0-gone"}, {"releaseType", 1}, {"isAvailable", false}, {"fileDate", "2026-12-03T00:00:00Z"}},
        QJsonObject{{"id", 40}, {"displayName", "1.1.0"}, {"releaseType", 1}, {"fileDate", "2026-06-01T00:00:00Z"}}}}});
    const auto cfNew = ModUpdateChecker::evaluateReply(cfReply, "curseforge", "5");
    QVERIFY(cfNew.ok && cfNew.hasUpdate);
    QCOMPARE(cfNew.latestVersionId, QStringLiteral("40"));
    QCOMPARE(cfNew.latestVersionName, QStringLiteral("1.1.0"));
    QVERIFY(!ModUpdateChecker::evaluateReply(cfReply, "curseforge", "40").hasUpdate);
    QVERIFY(!ModUpdateChecker::evaluateReply("[]", "curseforge", "5").ok);
}

void ModWorkflowTests::metadataMatchingAndConflicts()
{
    QTemporaryDir temp;
    Server server;
    server.setServerDir(QDir(temp.path()));
    server.setFlavorInfo(FlavorInfo{FlavorInfo::FABRIC});
    server.setVersionInfo(VersionInfo{"1.21.4", VersionInfo::RELEASE, {}});
    server.setStatus(Server::STOPPED);

    const QDir modsDir(QDir(temp.path()).filePath("mods"));
    writeFile(modsDir.filePath("sodium-fabric-0.5.3+mc1.21.4.jar"), "a");
    writeFile(modsDir.filePath("sodium-copy.jar.disabled"), "b");
    writeFile(modsDir.filePath("cf-mod.jar"), "c");

    QJsonObject files{
        {"sodium-fabric-0.5.3+mc1.21.4.jar", QJsonObject{{"projectId", "AANobbMI"}, {"name", "Sodium"}}},
        {"sodium-copy.jar", QJsonObject{{"projectId", "AANobbMI"}, {"name", "Sodium"}}},
        {"cf-mod.jar", QJsonObject{{"source", "curseforge"}, {"projectId", "1234"}, {"name", "CF Mod"}}}};
    QHash<QString, QJsonObject> versions{
        {"sodium-fabric-0.5.3+mc1.21.4.jar", QJsonObject{{"project_id", "AANobbMI"}, {"id", "v9"}, {"version_number", "0.5.3"}}},
        {"cf-mod.jar", QJsonObject{{"project_id", "WRONG"}, {"id", "v1"}}}};
    QHash<QString, QJsonObject> projects{
        {"AANobbMI", QJsonObject{{"title", "Sodium"}, {"slug", "sodium"}, {"icon_url", "https://cdn.modrinth.com/icon.png"},
                                 {"description", "Fast renderer"}}}};
    QCOMPARE(ModMetadataEnricher::applyMatches(&files, versions, projects), 1);
    QCOMPARE(files.value("cf-mod.jar").toObject().value("source").toString(), QStringLiteral("curseforge"));
    QCOMPARE(files.value("sodium-fabric-0.5.3+mc1.21.4.jar").toObject().value("slug").toString(), QStringLiteral("sodium"));
    QVERIFY(ModSidecar::write(modsDir.path(), files));

    InstalledModsModel model;
    model.setServer(&server);
    QCOMPARE(model.totalCount(), 3);
    QCOMPARE(model.conflictCount(), 1);
    QCOMPARE(model.conflictGroups().size(), 1);
    QVERIFY(model.isProjectInstalled("AANobbMI"));

    //Derived name/version and legacy missing source defaults to modrinth
    const InstalledMod derived = InstalledMod::fromFile(modsDir, "iris-mc1.21.4-1.8.0.jar", QJsonObject());
    QCOMPARE(derived.version, QStringLiteral("1.8.0"));
    const InstalledMod derivedPlus = InstalledMod::fromFile(modsDir, "sodium-fabric-0.5.3+mc1.21.4.jar", QJsonObject());
    QCOMPARE(derivedPlus.version, QStringLiteral("0.5.3+mc1.21.4"));
    const InstalledMod legacy = InstalledMod::fromFile(modsDir, "sodium-fabric-0.5.3+mc1.21.4.jar", files);
    QCOMPARE(legacy.source, QStringLiteral("modrinth"));
}

void ModWorkflowTests::curseForgeTasksAndPackReplies()
{
    FlavorInfo forge{FlavorInfo::FORGE};
    QCOMPARE(CurseForgeApi::modLoaderType(forge), 1);
    QCOMPARE(CurseForgeApi::classId(forge, false), CurseForgeApi::CLASS_MODS);
    QCOMPARE(CurseForgeApi::classId(forge, true), CurseForgeApi::CLASS_MODPACKS);
    QVERIFY(CurseForgeApi::filesUrl("123", forge, "1.21.4").contains("modLoaderType=1"));

    ModResolveTask ctx;
    ctx.source = "curseforge";
    ctx.isProject = false;
    ctx.id = "99";
    ctx.projectId = "123";
    const QJsonObject fileObj{
        {"id", 99}, {"modId", 123}, {"fileName", "../evil/mod.jar"}, {"displayName", "Mod 1.0"},
        {"downloadUrl", "https://edge.forgecdn.net/files/0/99/mod.jar"},
        {"hashes", QJsonArray{QJsonObject{{"algo", CurseForgeApi::HASH_SHA1}, {"value", "deadbeef"}}}},
        {"dependencies", QJsonArray{QJsonObject{{"modId", 456}, {"relationType", CurseForgeApi::RELATION_REQUIRED}},
                                    QJsonObject{{"modId", 789}, {"relationType", 2}}}}};
    QString error;
    const QJsonObject release = ModInstallTasks::release(mf_json({{"data", fileObj}}), ctx, &error);
    QVERIFY(error.isEmpty());
    const ModDownloadTask task = ModInstallTasks::download(release, ctx, &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(task.fileName, QStringLiteral("mod.jar"));
    QCOMPARE(task.sha1, QStringLiteral("deadbeef"));
    const QList<ModResolveTask> deps = ModInstallTasks::dependencies(release, "curseforge");
    QCOMPARE(deps.size(), 1);
    QCOMPARE(deps.first().id, QStringLiteral("456"));

    //Disallowed CurseForge URL and blocked third-party download both fail cleanly
    QJsonObject badUrlFile = fileObj;
    badUrlFile["downloadUrl"] = "http://edge.forgecdn.net/files/0/99/mod.jar";
    error.clear();
    ModInstallTasks::download(badUrlFile, ctx, &error);
    QVERIFY(error.contains("allowed HTTPS host"));
    QJsonObject blockedFile = fileObj;
    blockedFile.remove("downloadUrl");
    error.clear();
    ModInstallTasks::download(blockedFile, ctx, &error);
    QVERIFY(error.contains("downloaded from CurseForge"));

    //CurseForge pack manifest & files reply
    QTemporaryDir temp;
    const QJsonObject cfManifest{
        {"minecraft", QJsonObject{{"version", "1.21.4"}, {"modLoaders", QJsonArray{QJsonObject{{"id", "forge-52.0"}, {"primary", true}}}}}},
        {"overrides", "overrides"},
        {"files", QJsonArray{QJsonObject{{"fileID", 11}, {"required", true}},
                             QJsonObject{{"fileID", 22}, {"required", false}}}}};
    const ModpackManifest pack = ModpackManifest::fromCurseForgeManifest(cfManifest, {temp.path(), "1.21.4", forge});
    QVERIFY2(pack.error.isEmpty(), qPrintable(pack.error));
    QCOMPARE(pack.curseForgeFileIds.size(), 1);

    const QByteArray filesReply = mf_json({{"data", QJsonArray{
        fileObj,
        QJsonObject{{"id", 100}, {"modId", 200}, {"fileName", "manual.jar"}, {"displayName", "Manual"}},
        QJsonObject{{"id", 101}, {"modId", 201}, {"fileName", "shader.zip"}, {"downloadUrl", "https://edge.forgecdn.net/files/0/101/shader.zip"}},
        QJsonObject{{"id", 102}, {"modId", 202}, {"fileName", "evil.jar"}, {"downloadUrl", "https://evil.example/evil.jar"}}}}});
    bool ok = false;
    ModpackFileList list = ModpackReplies::curseForgeFiles(filesReply, temp.path(), &ok);
    QVERIFY(ok);
    QCOMPARE(list.downloads.size(), 1);
    QCOMPARE(list.blocked.size(), 1);
    QVERIFY(ModpackReplies::nameBlockedFiles(
        mf_json({{"data", QJsonArray{QJsonObject{{"id", 200}, {"name", "Manual Mod"},
                                                 {"links", QJsonObject{{"websiteUrl", "https://www.curseforge.com/projects/200"}}}}}}}),
        &list.blocked));
    QCOMPARE(list.blocked.first().toMap().value("name").toString(), QStringLiteral("Manual Mod"));
}
