#include <QtTest>
#include <QCoreApplication>
#include <QNetworkProxy>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <zlib.h>

#include "src/console/CommandDataGenerator.h"
#include "src/console/CommandTree.h"
#include "src/console/ConsoleDocument.h"
#include "src/server/ServerPlayerTracker.h"
#include "src/database/DatabaseManager.h"
#include "src/flavor/FlavorRegistry.h"
#include "src/fabric/FabricManifestHandler.h"
#include "src/forge/ForgeManifestHandler.h"
#include "src/java/JavaRuntimeDiscovery.h"
#include "src/java/JavaRuntimeManager.h"
#include "src/logs/LogFileReader.h"
#include "src/logs/ServerLogDocument.h"
#include "src/neoforge/NeoForgeManifestHandler.h"
#include "src/paper/PaperManifestHandler.h"
#include "src/properties/MotdFormatter.h"
#include "src/properties/ServerPropertiesFile.h"
#include "src/properties/ServerPropertiesModel.h"
#include "src/purpur/PurpurManifestHandler.h"
#include "src/server/Server.h"
#include "src/server/ServerLaunchResolver.h"
#include "src/spigot/SpigotManifestHandler.h"
#include "src/vanilla/VanillaJarDownloader.h"
#include "src/version/VersionUtils.h"

namespace
{
    QStringList versionsOf(const QList<VersionInfo>& infos)
    {
        QStringList versions;
        for(const VersionInfo& info : infos) versions.append(info.version);
        return versions;
    }

    void writeFile(const QString& path, const QByteArray& contents)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }

    QByteArray readFile(const QString& path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    QByteArray gzip(const QByteArray& data)
    {
        z_stream stream = {};
        deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, 16 + MAX_WBITS, 8, Z_DEFAULT_STRATEGY);
        QByteArray out(int(deflateBound(&stream, data.size())), Qt::Uninitialized);
        stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(data.constData()));
        stream.avail_in = uInt(data.size());
        stream.next_out = reinterpret_cast<Bytef*>(out.data());
        stream.avail_out = uInt(out.size());
        deflate(&stream, Z_FINISH);
        out.resize(int(stream.total_out));
        deflateEnd(&stream);
        return out;
    }

    //Serves one fixed body to every request, enough for download tests
    class StaticHttpServer : public QTcpServer
    {
    public:
        explicit StaticHttpServer(const QByteArray& body) : m_body(body)
        {
            connect(this, &QTcpServer::newConnection, this, [this]()
            {
                QTcpSocket* socket = nextPendingConnection();
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket]()
                {
                    if(!socket->readAll().contains("\r\n\r\n")) return;
                    socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: "
                                  + QByteArray::number(m_body.size()) + "\r\nConnection: close\r\n\r\n" + m_body);
                    socket->disconnectFromHost();
                });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            });
            listen(QHostAddress::LocalHost);
        }
        QString url(const QString& path) const { return QString("http://127.0.0.1:%1/%2").arg(serverPort()).arg(path); }

    private:
        QByteArray m_body;
    };

    //Exposes the protected download step for testing
    class TestDownloader : public FlavorJarDownloader_Base
    {
    public:
        QString url;
        QByteArray expectedHash;

    protected:
        void mf_start() override
        {
            mf_downloadFile(url, mf_jarPath(), [this]() { mf_finish(); }, expectedHash, QCryptographicHash::Sha256);
        }
    };
}

class FeatureTests : public QObject
{
    Q_OBJECT
private slots:
    void versionUtils()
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

    void manifestParsers()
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

    void neoForgeVersionMapping()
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

    void launchResolver()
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

    void javaRequirements()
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

    void propertiesFile()
    {
        QTemporaryDir directory;
        const QString path = QDir(directory.path()).filePath("server.properties");
        writeFile(path, "#Minecraft server properties\r\n"
                        "level-type=minecraft\\:normal\r\n"
                        "motd=\\u00A7aHello\\nWorld\r\n"
                        "long-key = first \\\r\n    second\r\n"
                        "max-players=20\r\n");

        QList<ServerPropertiesFile::Entry> entries;
        QVERIFY(ServerPropertiesFile::read(path, entries));
        QCOMPARE(entries.size(), 4);
        QCOMPARE(entries[0].value, QString("minecraft:normal"));
        QCOMPARE(entries[1].value, QString(QChar(0x00A7)) + "aHello\nWorld");
        QCOMPARE(entries[2].key, QString("long-key"));
        QCOMPARE(entries[2].value, QString("first second"));

        QVERIFY(ServerPropertiesFile::write(path, {{"max-players", "50"},
                                                   {"motd", QString(QChar(0x00A7)) + "cRed"},
                                                   {"new-key", "a=b"}}));
        const QByteArray written = readFile(path);
        QVERIFY(written.startsWith("#Minecraft server properties\r\n"));
        QVERIFY(written.contains("level-type=minecraft\\:normal\r\n"));
        QVERIFY(written.contains("motd=\\u00A7cRed\r\n"));
        QVERIFY(written.contains("max-players=50\r\n"));
        QVERIFY(written.endsWith("new-key=a\\=b\r\n"));
        QCOMPARE(ServerPropertiesFile::value(path, "new-key"), QString("a=b"));
        QCOMPARE(ServerPropertiesFile::value(path, "missing", "fallback"), QString("fallback"));
    }

    void propertiesModel()
    {
        QTemporaryDir directory;
        const QDir dir(directory.path());
        writeFile(dir.filePath("server.properties"), "difficulty=easy\npvp=true\nview-distance=10\nmystery-option=x\n");

        Server server;
        server.setServerDir(dir);
        ServerPropertiesModel model;
        model.setServer(&server);
        QVERIFY(model.exists());
        QCOMPARE(model.rowCount(), 4);

        //Grouped by category, unknown keys last
        QCOMPARE(model.data(model.index(0), ServerPropertiesModel::KEY_ROLE).toString(), QString("difficulty"));
        QCOMPARE(model.data(model.index(3), ServerPropertiesModel::KEY_ROLE).toString(), QString("mystery-option"));
        QCOMPARE(model.data(model.index(0), ServerPropertiesModel::TYPE_ROLE).toString(), QString("enum"));

        model.setValue("difficulty", "hard");
        QVERIFY(model.dirty());
        model.setValue("difficulty", "easy");
        QVERIFY(!model.dirty());

        model.setValue("pvp", "false");
        model.revert();
        QCOMPARE(model.value("pvp"), QString("true"));

        model.setValue("view-distance", "6");
        QVERIFY(model.save());
        QVERIFY(!model.dirty());
        QCOMPARE(ServerPropertiesFile::value(dir.filePath("server.properties"), "view-distance"), QString("6"));

        //Outside changes reload when there are no edits, and are flagged when there are
        QTest::qWait(50);
        QVERIFY(ServerPropertiesFile::write(dir.filePath("server.properties"), {{"pvp", "false"}}));
        QTRY_COMPARE(model.value("pvp"), QString("false"));
        model.setValue("difficulty", "normal");
        QVERIFY(ServerPropertiesFile::write(dir.filePath("server.properties"), {{"pvp", "true"}}));
        QTRY_VERIFY(model.changedOnDisk());
        QCOMPARE(model.value("difficulty"), QString("normal"));
    }

    void motdFormatter()
    {
        const QString section(QChar(0x00A7));
        QCOMPARE(MotdFormatter::toEditable(section + "aHi " + section + "z"), "&aHi " + section + "z");
        QCOMPARE(MotdFormatter::fromEditable("&lBold &qno"), section + "lBold &qno");
        QCOMPARE(MotdFormatter::plainText(section + "6Gold" + section + "r!"), QString("Gold!"));

        const QString html = MotdFormatter::toHtml(section + "aGreen <b>\n" + section + "lBold");
        QVERIFY(html.contains("color:#55FF55"));
        QVERIFY(html.contains("&lt;b&gt;"));
        QVERIFY(html.contains("<br>"));
        QVERIFY(html.contains("font-weight:bold"));
    }

    void commandTree()
    {
        const QByteArray commands = R"({"type":"root","children":{
            "gamemode":{"type":"literal","children":{"mode":{"type":"argument","parser":"minecraft:gamemode",
                "children":{"target":{"type":"argument","parser":"minecraft:entity"}}}}},
            "give":{"type":"literal","children":{"targets":{"type":"argument","parser":"minecraft:entity",
                "children":{"item":{"type":"argument","parser":"minecraft:item_stack"}}}}},
            "tell":{"type":"literal","children":{"targets":{"type":"argument","parser":"minecraft:entity"}}},
            "msg":{"type":"literal","redirect":["tell"]},
            "gamerule":{"type":"literal","children":{"keep_inventory":{"type":"literal",
                "children":{"value":{"type":"argument","parser":"brigadier:bool"}}}}}}})";
        const QByteArray registries = R"({"minecraft:item":{"entries":{"minecraft:stone":{},"minecraft:diamond_sword":{}}}})";

        CommandTree tree;
        QVERIFY(tree.load(commands, registries));
        QCOMPARE(tree.suggest("game"), QStringList({"gamemode", "gamerule"}));
        //Prefix matches rank ahead of other matches
        QCOMPARE(tree.suggest("/gamemode c"), QStringList({"creative", "spectator"}));
        QCOMPARE(tree.suggest("gamemode creative ", {"Steve"}), QStringList({"Steve", "@a", "@p", "@r", "@s", "@e"}));
        QCOMPARE(tree.suggest("give @p sword"), QStringList({"minecraft:diamond_sword"}));
        QCOMPARE(tree.suggest("msg ", {"Alex"}).first(), QString("Alex"));
        QCOMPARE(tree.suggest("gamerule keepInv"), QStringList({"keepInventory"}));
        QCOMPARE(tree.suggest("gamerule keepInventory "), QStringList({"true", "false"}));
        QVERIFY(tree.suggest("unknown thing").isEmpty());

        QCOMPARE(CommandTree::complete("/gamemode cr", "creative"), QString("/gamemode creative "));
        QCOMPARE(CommandTree::complete("/gam", "gamemode"), QString("/gamemode "));
        QCOMPARE(CommandTree::fallbackSuggestions("weat"), QStringList({"weather"}));
        QVERIFY(CommandTree::fallbackSuggestions("say ").isEmpty());
        QVERIFY(!tree.load("not json", {}));

        //Built-in fallback offers general options immediately when a param starts
        QCOMPARE(CommandTree::fallbackSuggestions("weather "), QStringList({"clear", "rain", "thunder"}));
        QCOMPARE(CommandTree::fallbackSuggestions("gamemode "), QStringList({"survival", "creative", "adventure", "spectator"}));
        QCOMPARE(CommandTree::fallbackSuggestions("give Steve minecraft:diamond "), QStringList({"1", "16", "64"}));

        //Online players rank ahead of offline known players and selectors; player-only omits @e
        const auto kickRich = CommandTree::fallbackTree().suggestRich("kick ", {"Steve"}, {"Alex", "Steve"});
        QVERIFY(kickRich.size() >= 3);
        QCOMPARE(kickRich[0].text, QString("Steve"));
        QCOMPARE(kickRich[0].kind, QString("player"));
        QCOMPARE(kickRich[1].text, QString("Alex"));
        QCOMPARE(kickRich[1].kind, QString("offline"));
        QStringList kickNames;
        for(const auto& item : kickRich) kickNames << item.text;
        QVERIFY(kickNames.contains("@a"));
        QVERIFY(!kickNames.contains("@e"));

        //Modern minecraft:resource registry parser + parameter hints + ghost suffix
        const QByteArray modernCommands = R"({"type":"root","children":{
            "effect":{"type":"literal","children":{"give":{"type":"literal","children":{
                "targets":{"type":"argument","parser":"minecraft:entity","properties":{"amount":"multiple","type":"entities"},
                    "children":{"effect":{"type":"argument","parser":"minecraft:resource","properties":{"registry":"minecraft:mob_effect"}}}}}}}}}})";
        const QByteArray modernRegistries = R"({"minecraft:mob_effect":{"entries":{"minecraft:speed":{},"minecraft:night_vision":{}}}})";
        CommandTree modernTree;
        QVERIFY(modernTree.load(modernCommands, modernRegistries));
        QCOMPARE(modernTree.suggest("effect give Steve "), QStringList({"minecraft:speed", "minecraft:night_vision"}));

        const auto hint = CommandTree::fallbackTree().parameterHint("give Steve ");
        QCOMPARE(hint.command, QString("give"));
        QCOMPARE(hint.activeName, QString("<item>"));
        QCOMPARE(CommandTree::ghostSuffix("gamemode cr", "creative"), QString("eative"));
        QCOMPARE(CommandTree::ghostSuffix("gamemode ", "creative"), QString());
    }

    void playerTrackerAndConsoleDocument()
    {
        ServerPlayerTracker tracker;
        QVERIFY(tracker.processLine("\x1b[32m[12:00:00] [Server thread/INFO]: Steve joined the game\x1b[0m"));
        QCOMPARE(tracker.onlinePlayers(), QStringList({"Steve"}));
        QVERIFY(tracker.processLine("[12:00:05 INFO]: Alex (formerly known as OldAlex) joined the game"));
        QCOMPARE(tracker.onlinePlayers(), QStringList({"Steve", "Alex"}));
        QVERIFY(!tracker.processLine("[12:00:06 INFO]: <Steve> hello world"));
        QVERIFY(tracker.processLine("[12:00:10] [Server thread/INFO]: Steve left the game"));
        QCOMPARE(tracker.onlinePlayers(), QStringList({"Alex"}));
        QVERIFY(tracker.processLine("[12:00:15] [Server thread/INFO]: There are 2 of a max of 20 players online: Alex (00000000-0000-0000-0000-000000000001), Notch"));
        QCOMPARE(tracker.onlinePlayers(), QStringList({"Alex", "Notch"}));

        QTemporaryDir directory;
        const QDir dir(directory.path());
        writeFile(dir.filePath("usercache.json"), R"([{"name":"Notch","uuid":"1"},{"name":"Herobrine","uuid":"2"}])");
        writeFile(dir.filePath("ops.json"), R"([{"name":"Alex","uuid":"3"},{"name":"notch","uuid":"1"}])");
        QCOMPARE(ServerPlayerTracker::knownPlayers(dir), QStringList({"Alex", "Herobrine", "Notch"}));

        ConsoleDocument doc;
        doc.setSourceText("\x1b[36m[12:00:00] [Server thread/INFO]: Ready\x1b[0m\n"
                          "> list\n"
                          "[12:00:01] [Server thread/WARN]: Slow tick\n"
                          "[12:00:02] [Server thread/ERROR]: Boom\n"
                          "\tat net.mc.Main(Main.java:1)\n");
        QCOMPARE(doc.totalLines(), 5);
        QCOMPARE(doc.warnCount(), 1);
        QCOMPARE(doc.errorCount(), 1);
        QVERIFY(!doc.text().contains("\x1b"));

        doc.setLevels(ConsoleDocument::LEVEL_ERROR);
        QCOMPARE(doc.shownLines(), 2);
        QVERIFY(doc.text().contains("Boom"));
        QVERIFY(doc.text().contains("Main.java:1"));

        doc.setLevels(ConsoleDocument::LEVEL_ALL);
        doc.setSearchText("slow");
        QCOMPARE(doc.matchCount(), 1);
        QCOMPARE(doc.shownLines(), 1);
    }

    void logReading()
    {
        QTemporaryDir directory;
        const QDir dir(directory.path());
        const QByteArray log = "[12:00:00] [Server thread/INFO]: Starting\n"
                               "[12:00:01] [Server thread/WARN]: Careful\n"
                               "[12:00:02] [Server thread/ERROR]: Broke\n"
                               "\tat some.Trace(Trace.java:1)\n"
                               "[12:00:03] [Server thread/INFO]: Done\n";
        writeFile(dir.filePath("latest.log"), log);
        writeFile(dir.filePath("old.log.gz"), gzip(log));

        QCOMPARE(LogFileReader::readTail(dir.filePath("old.log.gz"), 1 << 20).text, QString::fromUtf8(log));
        const LogFileReader::Result tail = LogFileReader::readTail(dir.filePath("latest.log"), 60);
        QVERIFY(tail.truncated);
        QCOMPARE(tail.text, QString("[12:00:03] [Server thread/INFO]: Done\n"));

        ServerLogDocument document;
        document.setFilePath(dir.filePath("old.log.gz"));
        QCOMPARE(document.totalLines(), 5);
        document.setLevels(ServerLogDocument::LEVEL_ERROR);
        QCOMPARE(document.text(), QString("[12:00:02] [Server thread/ERROR]: Broke\n\tat some.Trace(Trace.java:1)"));
        document.setLevels(ServerLogDocument::LEVEL_ALL);
        document.setSearchText("careful");
        QCOMPARE(document.shownLines(), 1);
    }

    void liveFlavors_data()
    {
        QTest::addColumn<int>("flavor");
        QTest::addColumn<QString>("version");
        for(FlavorInfo::eFlavors flavor : FlavorRegistry::flavors())
        {
            //BuildTools takes several minutes and needs Git
            if(flavor == FlavorInfo::SPIGOT && !qEnvironmentVariableIsSet("HOPPER_TEST_LIVE_SPIGOT")) continue;
            QTest::newRow(qPrintable(FlavorInfo{flavor}.flavorString())) << int(flavor) << QString("1.21.4");
        }
    }

    //Opt-in: talks to the real flavor APIs and runs real installers
    void liveFlavors()
    {
        if(!qEnvironmentVariableIsSet("HOPPER_TEST_LIVE")) QSKIP("Set HOPPER_TEST_LIVE=1 to test against the real flavor APIs.");
        QFETCH(int, flavor);
        QFETCH(QString, version);
        const auto eFlavor = static_cast<FlavorInfo::eFlavors>(flavor);
        QNetworkProxy::setApplicationProxy(QNetworkProxy::DefaultProxy);
        QVERIFY(DatabaseManager::instance().init());

        QScopedPointer<FlavorManifestHandler_Base> handler(FlavorRegistry::createManifestHandler(eFlavor));
        QSignalSpy updated(handler.data(), &FlavorManifestHandler_Base::manifestUpdated);
        QSignalSpy failed(handler.data(), &FlavorManifestHandler_Base::manifestUpdateFailed);
        handler->updateManifest();
        QTRY_VERIFY_WITH_TIMEOUT(updated.count() + failed.count() > 0, 60000);
        QVERIFY2(failed.isEmpty(), failed.isEmpty() ? "" : qPrintable(failed.first().first().toString()));

        QList<VersionInfo> versions;
        QVERIFY(DatabaseManager::instance().getVersionList(versions, eFlavor));
        QVERIFY2(versionsOf(versions).contains(version), qPrintable(versionsOf(versions).mid(0, 10).join(", ")));

        if(!FlavorInfo{eFlavor}.secondaryName().isEmpty())
        {
            QSignalSpy secondaries(handler.data(), &FlavorManifestHandler_Base::secondariesFetched);
            handler->fetchSecondaries(version);
            QTRY_VERIFY_WITH_TIMEOUT(secondaries.count() == 1, 60000);
            QVERIFY(!secondaries.first().at(1).toStringList().isEmpty());
        }

        QTemporaryDir directory;
        QScopedPointer<FlavorJarDownloader_Base> downloader(FlavorRegistry::createJarDownloader(eFlavor));
        QSignalSpy done(downloader.data(), &FlavorJarDownloader_Base::jarDownloaded);
        QSignalSpy downloadFailed(downloader.data(), &FlavorJarDownloader_Base::jarDownloadFailed);
        downloader->download({version, QDir(directory.path()), FlavorInfo{eFlavor}, {}});
        QTRY_VERIFY_WITH_TIMEOUT(done.count() + downloadFailed.count() > 0, 15 * 60 * 1000);
        QVERIFY2(downloadFailed.isEmpty(), downloadFailed.isEmpty() ? "" : qPrintable(downloadFailed.first().first().toString()));
        QVERIFY(ServerLaunchResolver::hasLaunchTarget(QDir(directory.path()), eFlavor));
        qInfo() << FlavorInfo{eFlavor}.flavorString() << "installed:" << downloader->resolvedFlavorInfo().build
                << downloader->resolvedFlavorInfo().loader
                << ServerLaunchResolver::targetArguments(QDir(directory.path()), eFlavor);
    }

    //Opt-in: downloads vanilla and runs Minecraft's data generator
    void liveCommandData()
    {
        if(!qEnvironmentVariableIsSet("HOPPER_TEST_LIVE")) QSKIP("Set HOPPER_TEST_LIVE=1 to run the real data generator.");
        QNetworkProxy::setApplicationProxy(QNetworkProxy::DefaultProxy);

        QTemporaryDir directory;
        const QDir dir(directory.path());
        QVERIFY(dir.mkpath("jar"));
        VanillaJarDownloader downloader;
        QSignalSpy done(&downloader, &FlavorJarDownloader_Base::jarDownloaded);
        downloader.download({"1.21.4", QDir(dir.filePath("jar")), {}, {}});
        QTRY_VERIFY_WITH_TIMEOUT(done.count() == 1, 5 * 60 * 1000);

        CommandDataGenerator generator;
        QSignalSpy finished(&generator, &CommandDataGenerator::finished);
        QSignalSpy failed(&generator, &CommandDataGenerator::failed);
        generator.generate(dir.filePath("jar/server.jar"), dir.filePath("work"), "java");
        QTRY_VERIFY_WITH_TIMEOUT(finished.count() + failed.count() > 0, 5 * 60 * 1000);
        QVERIFY2(failed.isEmpty(), failed.isEmpty() ? "" : qPrintable(failed.first().first().toString()));

        CommandTree tree;
        QVERIFY(tree.load(readFile(finished.first().at(0).toString()), readFile(finished.first().at(1).toString())));
        QVERIFY(tree.suggest("gamemode ").contains("creative"));
        QVERIFY(tree.suggest("give @p diamond_sw").contains("minecraft:diamond_sword"));
    }

    void downloadIntegrity()
    {
        QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
        const QByteArray body = "pretend jar contents";
        StaticHttpServer http(body);
        QVERIFY(http.isListening());

        QTemporaryDir directory;
        const QDir dir(directory.path());

        TestDownloader good;
        good.url = http.url("server.jar");
        good.expectedHash = QCryptographicHash::hash(body, QCryptographicHash::Sha256).toHex().toUpper();
        QSignalSpy goodDone(&good, &FlavorJarDownloader_Base::jarDownloaded);
        good.download({"1.21.4", dir, {}, {}});
        QTRY_COMPARE(goodDone.count(), 1);
        QCOMPARE(readFile(dir.filePath("server.jar")), body);
        QVERIFY(!QFile::exists(dir.filePath("server.jar.part")));

        //A mismatched hash leaves the previous jar alone
        TestDownloader bad;
        bad.url = http.url("server.jar");
        bad.expectedHash = QByteArray(64, 'a');
        QSignalSpy badFailed(&bad, &FlavorJarDownloader_Base::jarDownloadFailed);
        QFile::remove(dir.filePath("server.jar"));
        bad.download({"1.21.4", dir, {}, {}});
        QTRY_COMPARE(badFailed.count(), 1);
        QVERIFY(badFailed.first().first().toString().contains("integrity"));
        QVERIFY(!QFile::exists(dir.filePath("server.jar")));
        QVERIFY(!QFile::exists(dir.filePath("server.jar.part")));
    }
};

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    FeatureTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "FeatureTests.moc"
