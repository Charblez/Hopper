//---------------------------------------------------------------------------
// Filename: ForgeFixture.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ForgeFixture.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>

#include "src/client/GamePaths.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QByteArray toJson(const QJsonObject& object) { return QJsonDocument(object).toJson(); }
}

//---------------------------------------------------------------------------
// Fixture
//---------------------------------------------------------------------------
ForgeFixture::ForgeFixture()
{
    GamePaths::setRoot(folder.filePath("game files"));
    LoaderInstaller_Base::setBaseUrl(server.url("/maven/"));
    clientJar = folder.filePath("client.jar");
    writeFile(clientJar, "vanilla");

    const QByteArray tool = buildZip({{"META-INF/MANIFEST.MF", "Manifest-Version: 1.0\r\nMain-Class: net.neo\r\n forged.Tool\r\n\r\n", true}});
    addLibrary(install, "net.neoforged:tool:1.0:fatjar", tool);
    addLibrary(install, "org.example:helper:2.0", "helper");
    addLibrary(version, "org.example:game:3.0", "game");

    install.insert("spec", 1);
    install.insert("minecraft", "1.21.1");
    install.insert("json", "/version.json");
    install.insert("data", QJsonObject{
        {"SLIM", QJsonObject{{"client", "[net.minecraft:client:1.21.1:slim]"}, {"server", "[a:b:1]"}}},
        {"SLIM_SHA", QJsonObject{{"client", "'" + QString(sha1("slim")) + "'"}, {"server", "''"}}},
        {"PATCH", QJsonObject{{"client", "/data/client.lzma"}, {"server", "/data/server.lzma"}}},
        {"PATCHED", QJsonObject{{"client", "[net.neoforged:neoforge:21.1.77:client]"}, {"server", "[a:b:2]"}}}});
    install.insert("processors", QJsonArray{
        step({"write", "{SLIM}", "slim", "log", "{ROOT}/steps", "slim {SIDE} {MINECRAFT_VERSION}"}, {{"{SLIM}", "{SLIM_SHA}"}}),
        step({"fail", "server step"}, {}, {"server"}),
        step({"write", "{PATCHED}", "patched", "log", "{ROOT}/steps",
              "{MINECRAFT_JAR}|{INSTALLER}|{LIBRARY_DIR}|{PATCH}|[a.b:c:1@txt]"}, {}, {"client", "extract"})});

    version.insert("id", "neoforge-21.1.77");
    version.insert("inheritsFrom", "1.21.1");
    version.insert("mainClass", "cpw.mods.bootstraplauncher.BootstrapLauncher");
    addOwnLibrary("net.neoforged:neoforge:21.1.77:client", "net/neoforged/neoforge/21.1.77/neoforge-21.1.77-client.jar");
    addOwnLibrary("net.neoforged:neoforge:21.1.77:universal", "net/neoforged/neoforge/21.1.77/universal.jar");
    files = {{"data/client.lzma", "patch", true},
             {"maven/net/neoforged/neoforge/21.1.77/universal.jar", "universal", true}};
    create(FlavorInfo::NEOFORGE);
}

void ForgeFixture::create(FlavorInfo::eFlavors flavor)
{
    installer.reset(LoaderInstaller_Base::create(flavor, nullptr));
    installed = std::make_unique<QSignalSpy>(installer.get(), &LoaderInstaller_Base::installed);
    failed = std::make_unique<QSignalSpy>(installer.get(), &LoaderInstaller_Base::failed);
}

QJsonObject ForgeFixture::step(const QStringList& arguments, const QJsonObject& outputs, const QStringList& sides)
{
    QJsonObject json{{"jar", "net.neoforged:tool:1.0:fatjar"}, {"classpath", QJsonArray{"org.example:helper:2.0"}},
                     {"args", QJsonArray::fromStringList(arguments)}};
    if(!outputs.isEmpty()) json.insert("outputs", outputs);
    if(!sides.isEmpty()) json.insert("sides", QJsonArray::fromStringList(sides));
    return json;
}

void ForgeFixture::append(QJsonObject& json, const QString& key, const QJsonValue& value)
{
    QJsonArray array = json.value(key).toArray();
    array.append(value);
    json.insert(key, array);
}

void ForgeFixture::addLibrary(QJsonObject& json, const QString& name, const QByteArray& contents)
{
    const QStringList parts = name.split(':');
    const QString path = QString(parts[0]).replace('.', '/') + "/" + parts[1] + "/" + parts[2] + "/"
                         + parts.mid(1).join('-') + ".jar";
    server.serve("/libraries/" + path, contents);
    libraryUrls.append("/libraries/" + path);
    append(json, "libraries", QJsonObject{{"name", name}, {"downloads", QJsonObject{{"artifact", QJsonObject{
        {"path", path}, {"url", server.url("/libraries/" + path)}, {"sha1", QString(sha1(contents))}}}}}});
}

void ForgeFixture::addOwnLibrary(const QString& name, const QString& path)
{
    append(version, "libraries", QJsonObject{{"name", name}, {"downloads", QJsonObject{
        {"artifact", QJsonObject{{"path", path}, {"url", ""}}}}}});
}

void ForgeFixture::setData(const QString& key, const QString& value)
{
    QJsonObject data = install.value("data").toObject();
    data.insert(key, QJsonObject{{"client", value}});
    install.insert("data", data);
}

void ForgeFixture::publish(const QString& artifact, const QString& loader)
{
    QList<ZipBuilderEntry> entries = files;
    entries.append({"install_profile.json", toJson(install), true});
    entries.append({"version.json", toJson(version), true});
    const QByteArray jar = buildZip(entries);
    installerUrl = "/maven/" + loader + "/" + artifact + "-" + loader + "-installer.jar";
    server.serve(installerUrl, jar);
    server.serve(installerUrl + ".sha1", sha1(jar));
}

LoaderInstallRequest ForgeFixture::request(const QString& loader) const
{
    return {"1.21.1", loader, clientJar, QCoreApplication::applicationFilePath()};
}

QString ForgeFixture::library(const QString& path) const { return GamePaths::libraries().filePath(path); }

QStringList ForgeFixture::steps() const
{
    return QString(readFile(GamePaths::root().filePath("steps"))).split('\n', Qt::SkipEmptyParts);
}

QString ForgeFixture::reason() const { return failed->value(0).value(0).toString(); }

QByteArray ForgeFixture::sha1(const QByteArray& data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex();
}
