//---------------------------------------------------------------------------
// Filename: ClientModelTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientModelTests.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QTest>

#include "src/client/Client.h"
#include "src/files/FileLocationsModel.h"
#include "src/mods/ModpackManifest.h"
#include "src/mods/ModpackReplies.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ClientModelTests::statusDecidesBusy()
{
    Client client;
    QSignalSpy changed(&client, &GameInstance::statusChanged);
    QVERIFY(client.isClient());
    client.setStatus(Client::STOPPED);
    QVERIFY(!client.busy());
    client.setStatus(Client::PREPARING);
    QVERIFY(client.busy());
    client.setStatus(Client::RUNNING);
    QVERIFY(client.busy());
    client.setStatus(Client::CRASHED);
    QVERIFY(!client.busy());
    QCOMPARE(changed.count(), 4);
}

void ClientModelTests::fileLocations()
{
    QTemporaryDir folder;
    Client client;
    client.setDir(QDir(folder.path()));
    client.setFlavorInfo({.flavor = FlavorInfo::FABRIC, .build = -1, .loader = {}, .installer = {}});
    FileLocationsModel model;
    model.setInstance(&client);

    QStringList keys;
    for(int row = 0; row < model.rowCount(); ++row)
        keys.append(model.data(model.index(row), FileLocationsModel::KEY_ROLE).toString());
    for(const QString key : {"saves", "resourcePacks", "screenshots", "content"}) QVERIFY2(keys.contains(key), qPrintable(key));
    QVERIFY(!keys.contains("world"));
}

void ClientModelTests::modpackSides()
{
    const QByteArray index = R"({"formatVersion": 1, "game": "minecraft", "dependencies": {"minecraft": "1.21.4", "fabric-loader": "1"},
        "files": [{"path": "mods/map.jar", "env": {"client": "required", "server": "unsupported"},
                   "hashes": {"sha512": "a"}, "downloads": ["https://cdn.modrinth.com/map.jar"]},
                  {"path": "mods/backup.jar", "env": {"client": "unsupported", "server": "required"},
                   "hashes": {"sha512": "b"}, "downloads": ["https://cdn.modrinth.com/backup.jar"]}]})";
    const QJsonObject json = QJsonDocument::fromJson(index).object();
    const FlavorInfo fabric{.flavor = FlavorInfo::FABRIC, .build = -1, .loader = {}, .installer = {}};

    const ModpackManifest client = ModpackManifest::fromModrinthIndex(json, {"/pack", "1.21.4", fabric, true});
    QCOMPARE(client.error, QString());
    QCOMPARE(client.downloads.size(), 1);
    QVERIFY(client.downloads.first().url.endsWith("map.jar"));
    QCOMPARE(client.overrideDirs, QStringList({"overrides", "client-overrides"}));

    const ModpackManifest server = ModpackManifest::fromModrinthIndex(json, {"/pack", "1.21.4", fabric, false});
    QCOMPARE(server.downloads.size(), 1);
    QVERIFY(server.downloads.first().url.endsWith("backup.jar"));
    QCOMPARE(server.overrideDirs, QStringList({"overrides", "server-overrides"}));
}

void ClientModelTests::curseForgeResourcePacks()
{
    const QByteArray files = R"({"data": [
        {"id": 1, "modId": 1, "fileName": "a.jar", "downloadUrl": "https://x/a.jar", "modules": [{"name": "META-INF"}]},
        {"id": 2, "modId": 2, "fileName": "b.zip", "downloadUrl": "https://x/b.zip", "modules": [{"name": "assets"}, {"name": "pack.mcmeta"}]},
        {"id": 3, "modId": 3, "fileName": "c.zip", "downloadUrl": "https://x/c.zip", "modules": [{"name": "shaders"}]}]})";
    const auto folders = [&files](bool client) {
        bool ok = false;
        QStringList result;
        for(const ModDownloadTask& task : ModpackReplies::curseForgeFiles(files, "/pack", client, &ok).downloads)
            result.append(QDir("/pack").relativeFilePath(task.destPath).section("/", 0, 0));
        return ok ? result : QStringList{"not read"};
    };
    QCOMPARE(folders(true), QStringList({"mods", "resourcepacks", "shaderpacks"}));
    QCOMPARE(folders(false), QStringList({"mods"}));
}
