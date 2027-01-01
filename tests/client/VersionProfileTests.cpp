//---------------------------------------------------------------------------
// Filename: VersionProfileTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VersionProfileTests.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QtTest>

#include "src/client/VersionProfile.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#if defined(Q_OS_WIN)
#define THIS_OS "windows"
#elif defined(Q_OS_MACOS)
#define THIS_OS "osx"
#else
#define THIS_OS "linux"
#endif

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QJsonObject json(QByteArray text)
    {
        QJsonParseError error;
        const QJsonObject object = QJsonDocument::fromJson(text.replace("THIS_OS", THIS_OS), &error).object();
        if(error.error != QJsonParseError::NoError) qFatal("Bad test JSON: %s", qPrintable(error.errorString()));
        return object;
    }

    QStringList paths(const VersionProfile& profile)
    {
        QStringList result;
        for(const VersionProfile::Library& library : profile.libraries) result.append(library.file.path);
        return result;
    }
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void VersionProfileTests::mavenPaths()
{
    QCOMPARE(VersionProfile::mavenPath("net.fabricmc:fabric-loader:0.16.9"),
             QString("net/fabricmc/fabric-loader/0.16.9/fabric-loader-0.16.9.jar"));
    QCOMPARE(VersionProfile::mavenPath("org.lwjgl:lwjgl:3.3.3:natives-linux"),
             QString("org/lwjgl/lwjgl/3.3.3/lwjgl-3.3.3-natives-linux.jar"));
    QCOMPARE(VersionProfile::mavenPath("de.oceanlabs.mcp:mcp_config:1.20.1:mappings@txt"),
             QString("de/oceanlabs/mcp/mcp_config/1.20.1/mcp_config-1.20.1-mappings.txt"));
    QCOMPARE(VersionProfile::mavenPath("group:artifact"), QString());
    QCOMPARE(VersionProfile::mavenPath("group::1.0"), QString());
}

void VersionProfileTests::rules()
{
    auto allows = [](const QByteArray& text, const QStringList& features = {})
    {
        return VersionProfile::rulesAllow(json(R"({"rules":)" + text + "}").value("rules").toArray(), features);
    };
    QVERIFY(allows("[]"));
    QVERIFY(allows(R"([{"action":"allow","os":{"name":"THIS_OS"}}])"));
    QVERIFY(!allows(R"([{"action":"allow","os":{"name":"beos"}}])"));
    QVERIFY(allows(R"([{"action":"allow"},{"action":"disallow","os":{"name":"beos"}}])"));
    QVERIFY(!allows(R"([{"action":"allow"},{"action":"disallow","os":{"name":"THIS_OS"}}])"));
    QVERIFY(!allows(R"([{"action":"allow","os":{"arch":"pdp11"}}])"));
    QVERIFY(allows(R"([{"action":"allow","os":{"name":"THIS_OS","version":"^\\d+\\."}}])"));
    QVERIFY(!allows(R"([{"action":"allow","os":{"name":"THIS_OS","version":"^never"}}])"));

    const QByteArray demo = R"([{"action":"allow","features":{"is_demo_user":true}}])";
    QVERIFY(!allows(demo));
    QVERIFY(allows(demo, {"is_demo_user"}));
    QVERIFY(allows(R"([{"action":"allow","features":{"is_demo_user":false}}])"));
}

void VersionProfileTests::newFormat()
{
    const VersionProfile profile = VersionProfile::fromJson(json(R"({
        "id": "1.21.4", "type": "release", "mainClass": "net.minecraft.client.main.Main",
        "arguments": {"game": ["--username", {"rules": [], "value": "x"}], "jvm": ["-cp", "${classpath}"]},
        "assetIndex": {"id": "19", "sha1": "aa", "size": 5, "url": "http://x/19.json"},
        "downloads": {"client": {"sha1": "bb", "size": 6, "url": "http://x/client.jar"}},
        "javaVersion": {"component": "java-runtime-delta", "majorVersion": 21},
        "logging": {"client": {"argument": "-Dlog4j.configurationFile=${path}",
                               "file": {"id": "client-1.21.2.xml", "sha1": "cc", "size": 7, "url": "http://x/log"}}},
        "libraries": [
            {"name": "org.lwjgl:lwjgl:3.3.3", "downloads": {"artifact": {"path": "org/lwjgl.jar", "url": "http://x/l", "sha1": "dd", "size": 8}}},
            {"name": "org.lwjgl:lwjgl:3.3.3:natives-THIS_OS", "rules": [{"action": "allow", "os": {"name": "THIS_OS"}}],
             "downloads": {"artifact": {"path": "org/lwjgl-natives.jar", "url": "http://x/n"}}},
            {"name": "org.lwjgl:lwjgl:3.3.3:natives-beos", "rules": [{"action": "allow", "os": {"name": "beos"}}],
             "downloads": {"artifact": {"path": "org/lwjgl-beos.jar", "url": "http://x/b"}}}
        ]})"));
    QVERIFY(profile.isValid());
    QCOMPARE(profile.type, QString("release"));
    QCOMPARE(profile.gameArguments.size(), 2);
    QCOMPARE(profile.jvmArguments.size(), 2);
    QCOMPARE(profile.clientJar.path, QString("1.21.4/1.21.4.jar"));
    QCOMPARE(profile.clientJar.sha1, QByteArray("bb"));
    QCOMPARE(profile.assetIndexId, QString("19"));
    QCOMPARE(profile.assetIndex.path, QString("indexes/19.json"));
    QCOMPARE(profile.loggingConfig.path, QString("log_configs/client-1.21.2.xml"));
    QCOMPARE(profile.javaComponent, QString("java-runtime-delta"));
    QCOMPARE(profile.javaMajor, 21);
    QCOMPARE(paths(profile), QStringList({"org/lwjgl.jar", "org/lwjgl-natives.jar"}));
    QCOMPARE(profile.libraries.first().file.size, 8);

    //New natives are ordinary classpath jars
    QVERIFY(!profile.libraries.last().natives);
    QVERIFY(!VersionProfile::fromJson({}).isValid());
}

void VersionProfileTests::oldFormat()
{
    const QByteArray bits = QByteArray::number(QSysInfo::WordSize);
    const VersionProfile profile = VersionProfile::fromJson(json(R"({
        "id": "1.7.2", "mainClass": "net.minecraft.client.main.Main", "assets": "legacy",
        "minecraftArguments": "--username ${auth_player_name}  --version ${version_name}",
        "libraries": [
            {"name": "org.lwjgl.lwjgl:lwjgl-platform:2.9.0", "extract": {"exclude": ["META-INF/"]},
             "natives": {"THIS_OS": "natives-THIS_OS-${arch}"},
             "downloads": {"classifiers": {"natives-THIS_OS-)" + bits + R"(": {"path": "natives.jar", "url": "http://x/n"}}}},
            {"name": "tv.twitch:twitch-platform:5.16", "natives": {"beos": "natives-beos"},
             "downloads": {"classifiers": {"natives-beos": {"path": "beos.jar", "url": "http://x/b"}}}}
        ]})"));
    QCOMPARE(profile.gameArguments, QJsonArray({"--username", "${auth_player_name}", "--version", "${version_name}"}));
    QCOMPARE(profile.jvmArguments, QJsonArray({"-Djava.library.path=${natives_directory}", "-cp", "${classpath}"}));
    QCOMPARE(profile.javaComponent, QString("jre-legacy"));
    QCOMPARE(profile.javaMajor, 8);
    QCOMPARE(profile.assetIndexId, QString("legacy"));
    QCOMPARE(paths(profile), QStringList({"natives.jar"}));
    QVERIFY(profile.libraries.first().natives);
}

void VersionProfileTests::librariesWithoutDownloads()
{
    const VersionProfile profile = VersionProfile::fromJson(json(R"({"id": "x", "mainClass": "y", "libraries": [
        {"name": "net.fabricmc:fabric-loader:0.16.9", "url": "https://maven.fabricmc.net", "sha1": "ab", "size": 3},
        {"name": "com.mojang:authlib:1.0"},
        {"name": "org.lwjgl.lwjgl:lwjgl-platform:2.9.0", "natives": {"THIS_OS": "natives-THIS_OS"}}
    ]})"));
    QCOMPARE(profile.libraries.size(), 3);
    QCOMPARE(profile.libraries[0].file.url,
             QString("https://maven.fabricmc.net/net/fabricmc/fabric-loader/0.16.9/fabric-loader-0.16.9.jar"));
    QCOMPARE(profile.libraries[0].file.sha1, QByteArray("ab"));
    QCOMPARE(profile.libraries[0].file.size, 3);
    QCOMPARE(profile.libraries[1].file.url,
             QString("https://libraries.minecraft.net/com/mojang/authlib/1.0/authlib-1.0.jar"));
    QCOMPARE(profile.libraries[1].file.size, -1);
    QVERIFY(profile.libraries[2].natives);
    QVERIFY(profile.libraries[2].file.path.endsWith("lwjgl-platform-2.9.0-natives-" THIS_OS ".jar"));
}

void VersionProfileTests::addsLoader()
{
    const VersionProfile base = VersionProfile::fromJson(json(R"({"id": "1.21", "mainClass": "Main", "type": "release",
        "arguments": {"game": ["--demo"], "jvm": ["-cp"]}, "assetIndex": {"id": "17", "url": "http://x"},
        "downloads": {"client": {"url": "http://x/c"}},
        "javaVersion": {"component": "java-runtime-delta", "majorVersion": 21},
        "libraries": [{"name": "org.ow2.asm:asm:9.3"}, {"name": "org.lwjgl:lwjgl:3.3.3"},
                      {"name": "org.lwjgl:lwjgl:3.3.3:natives-linux"}]})"));
    const VersionProfile loader = VersionProfile::fromJson(json(R"({"id": "fabric-1.21", "inheritsFrom": "1.21",
        "mainClass": "Knot", "arguments": {"game": ["--fabric"], "jvm": ["-Dfabric=1"]},
        "libraries": [{"name": "org.ow2.asm:asm:9.7"}, {"name": "org.lwjgl:lwjgl:3.3.4"}]})"));
    QCOMPARE(loader.javaMajor, -1);

    const VersionProfile merged = VersionProfile::merged(base, loader);
    QCOMPARE(merged.id, QString("fabric-1.21"));
    QCOMPARE(merged.mainClass, QString("Knot"));
    QCOMPARE(merged.type, QString("release"));
    QCOMPARE(merged.gameArguments, QJsonArray({"--demo", "--fabric"}));
    QCOMPARE(merged.jvmArguments, QJsonArray({"-cp", "-Dfabric=1"}));
    QCOMPARE(merged.clientJar.path, QString("1.21/1.21.jar"));
    QCOMPARE(merged.assetIndexId, QString("17"));
    QCOMPARE(merged.javaMajor, 21);

    QStringList names;
    for(const VersionProfile::Library& library : merged.libraries) names.append(library.name);
    QCOMPARE(names, QStringList({"org.ow2.asm:asm:9.7", "org.lwjgl:lwjgl:3.3.4", "org.lwjgl:lwjgl:3.3.3:natives-linux"}));
}

void VersionProfileTests::oldLoaderReplacesArguments()
{
    const VersionProfile base = VersionProfile::fromJson(json(R"({"id": "1.12.2", "mainClass": "Main",
        "minecraftArguments": "--username ${auth_player_name}"})"));
    const VersionProfile forge = VersionProfile::fromJson(json(R"({"id": "1.12.2-forge", "inheritsFrom": "1.12.2",
        "mainClass": "Launch", "minecraftArguments": "--username ${auth_player_name} --tweakClass FML"})"));

    //Adding them would pass --username twice, which the game refuses
    const VersionProfile merged = VersionProfile::merged(base, forge);
    QCOMPARE(merged.gameArguments, QJsonArray({"--username", "${auth_player_name}", "--tweakClass", "FML"}));
    QCOMPARE(merged.jvmArguments, base.jvmArguments);
    QCOMPARE(merged.javaMajor, 8);
}
