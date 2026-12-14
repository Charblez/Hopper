#include <QtTest>
#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxy>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUrl>
#include <QUrlQuery>
#include <zlib.h>

#include "src/core/Bootstrapper.h"
#include "src/core/SettingsManager.h"
#include "src/database/DatabaseManager.h"
#include "src/java/JavaRuntimeManager.h"
#include "src/mods/ModBrowserModel.h"
#include "src/properties/ServerPropertiesFile.h"
#include "src/server/ServerManager.h"
#include "src/theme/ThemeManager.h"
#include "src/version/VersionManifestManager.h"

namespace
{
    void writeFile(const QString& path, const QByteArray& contents)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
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

    //Saves a frame when HOPPER_TEST_SCREENSHOT_DIR is set
    void capture(QQuickWindow& window, const QString& name)
    {
        const QString dir = qEnvironmentVariable("HOPPER_TEST_SCREENSHOT_DIR");
        if(dir.isEmpty()) return;
        QTest::qWait(250);
        QVERIFY(window.grabWindow().save(QDir(dir).filePath(name + ".png")));
    }

    //Repeater and popup content isn't reachable through QObject children alone
    QObject* findObject(QObject* root, const QString& name)
    {
        QList<QObject*> pending = {root};
        QSet<QObject*> seen;
        while(!pending.isEmpty())
        {
            QObject* object = pending.takeFirst();
            if(!object || seen.contains(object)) continue;
            seen.insert(object);
            if(object->objectName() == name) return object;
            pending += object->children();
            if(auto* item = qobject_cast<QQuickItem*>(object))
                for(QQuickItem* child : item->childItems()) pending.append(child);
            if(auto* content = object->property("contentItem").value<QObject*>()) pending.append(content);
        }
        return nullptr;
    }

    QStringList warningsOf(const QSignalSpy& spy)
    {
        QStringList out;
        for(const auto& emission : spy)
            for(const auto& warning : qvariant_cast<QList<QQmlError>>(emission.first()))
                out << warning.toString();
        return out;
    }
}

class DashboardTests : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        //Nothing in these tests may reach real servers
        QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 9));

        m_bootstrapper.registerQmlTypes();
        QVERIFY(SettingsManager::instance().init());
        QVERIFY(ThemeManager::instance().init());
        QVERIFY(DatabaseManager::instance().init());

        //Test-mode app data can be virtualized on Windows, which breaks atomic
        //saves, so servers live in a real temporary folder
        QVERIFY(m_serversDir.isValid());
        SettingsManager::instance().appSettings()->setServersDir(m_serversDir.path());
        QVERIFY(SettingsManager::instance().saveAppSettings());

        //Versions for the new server popup
        const QDateTime now = QDateTime::currentDateTimeUtc();
        QVERIFY(DatabaseManager::instance().replaceVersionList(FlavorInfo::VANILLA,
            {{"26.3", VersionInfo::RELEASE, now}, {"26.4-snapshot-3", VersionInfo::SNAPSHOT, now.addDays(1)},
             {"1.21.4", VersionInfo::RELEASE, now.addYears(-1)}}));
        QVERIFY(DatabaseManager::instance().replaceVersionList(FlavorInfo::PAPER,
            {{"26.3", VersionInfo::RELEASE, {}}, {"1.21.4", VersionInfo::RELEASE, {}}}));
        VersionManifestManager::instance().loadCachedVersions();

        //A realistic server folder
        const QDir server(m_serversDir.filePath("Survival_World"));
        writeFile(server.filePath("server.jar"), "jar");
        writeFile(server.filePath("eula.txt"), "eula=true\n");
        writeFile(server.filePath("world/level.dat"), "x");
        writeFile(server.filePath("server.properties"),
                  "#Minecraft server properties\n"
                  "motd=\\u00A7aSurvival \\u00A77World\\n\\u00A76Since 2024\n"
                  "difficulty=normal\ngamemode=survival\npvp=true\nmax-players=20\n"
                  "view-distance=10\nsimulation-distance=10\nserver-port=25565\n"
                  "level-name=world\nlevel-type=minecraft\\:normal\nwhite-list=false\n"
                  "online-mode=true\nspawn-protection=16\nenable-rcon=false\n");
        const QByteArray log = "[12:00:00] [Server thread/INFO]: Starting minecraft server version 1.21.4\n"
                               "[12:00:01] [Server thread/WARN]: Can't keep up! Is the server overloaded?\n"
                               "[12:00:02] [Server thread/ERROR]: Encountered an unexpected exception\n"
                               "\tat net.minecraft.server.Main(Main.java:1)\n"
                               "[12:00:03] [Server thread/INFO]: Done (3.2s)! For help, type \"help\"\n";
        writeFile(server.filePath("logs/latest.log"), log);
        writeFile(server.filePath("logs/2026-10-01-1.log.gz"), gzip(log));
        writeFile(server.filePath("metadata.json"), QJsonDocument(QJsonObject{
            {"server_name", "Survival World"}, {"version", "1.21.4"}, {"release_type", 0},
            {"release_time", ""}, {"flavor", FlavorInfo::PAPER}, {"build", 232}, {"loader", ""},
            {"installer", ""}, {"created_at", ""}, {"java_binary", ""},
            {"java_args", QJsonArray{"-XX:+UseG1GC"}}, {"java_xms", 1024},
            {"java_xmx", 4096}, {"favorited", false}}).toJson());

        ServerManager::instance().init();
        auto* model = ServerManager::instance().serverListModel();
        QCOMPARE(model->rowCount(), 1);
        m_server = model->data(model->index(0, 0), model->roleNames().key("modelData")).value<Server*>();
        QVERIFY(m_server);

        //Real detection keeps the Java pickers representative
        JavaRuntimeManager::instance().rescan();
        QTRY_VERIFY_WITH_TIMEOUT(!JavaRuntimeManager::instance().scanning(), 30000);
    }

    void dashboardTabs()
    {
        QSignalSpy warnings(&m_engine, &QQmlEngine::warnings);
        QQmlComponent component(&m_engine, QUrl("qrc:/qt/qml/Hopper/qml/pages/ServerDashboardPage.qml"));
        QScopedPointer<QObject> page(component.createWithInitialProperties({{"server", QVariant::fromValue(m_server)}}));
        QVERIFY2(page, qPrintable(component.errorString()));

        QQuickWindow window;
        window.resize(1100, 780);
        auto* item = qobject_cast<QQuickItem*>(page.data());
        item->setParentItem(window.contentItem());
        item->setSize(window.size());
        window.show();
        QTest::qWait(150);
        capture(window, "dashboard-general");

        const auto openTab = [&](const QString& name) {
            QObject* button = findObject(page.data(), "dashboardTab" + name);
            QVERIFY2(button, qPrintable(name));
            QMetaObject::invokeMethod(button, "click");
            QTest::qWait(150);
        };

        //General: MOTD shows in editable form and saves on its own
        const QString propertiesPath = m_server->serverDir().filePath("server.properties");
        auto* motdLine = findObject(page.data(), "motdLineOne");
        auto* motdProperties = findObject(page.data(), "motdProperties");
        QVERIFY(motdLine && motdProperties);
        QCOMPARE(motdLine->property("text").toString(), QString("&aSurvival &7World"));
        motdLine->setProperty("text", "&bWelcome");
        QVERIFY(motdProperties->property("dirty").toBool());
        QVERIFY(QMetaObject::invokeMethod(motdProperties, "save"));
        QVERIFY(!motdProperties->property("dirty").toBool());
        QCOMPARE(ServerPropertiesFile::value(propertiesPath, "motd"),
                 QString(QChar(0x00A7)) + "bWelcome\n" + QChar(0x00A7) + "6Since 2024");

        //Properties: values decoded, MOTD left to General, edits stage and save
        openTab("Properties");
        auto* propertiesTab = findObject(page.data(), "serverPropertiesTab");
        QVERIFY(propertiesTab);
        auto* difficulty = findObject(page.data(), "property_difficulty");
        QVERIFY(difficulty);
        QVERIFY(findObject(page.data(), "property_level-type"));
        QVERIFY(!findObject(page.data(), "property_motd"));
        QVERIFY(!propertiesTab->property("dirty").toBool());
        capture(window, "dashboard-properties");

        QVERIFY(QMetaObject::invokeMethod(difficulty, "edit", Q_ARG(QVariant, "hard")));
        QVERIFY(propertiesTab->property("dirty").toBool());
        QVERIFY(QMetaObject::invokeMethod(propertiesTab, "save"));
        QVERIFY(!propertiesTab->property("dirty").toBool());
        QCOMPARE(ServerPropertiesFile::value(propertiesPath, "difficulty"), QString("hard"));
        QCOMPARE(ServerPropertiesFile::value(propertiesPath, "motd"),
                 QString(QChar(0x00A7)) + "bWelcome\n" + QChar(0x00A7) + "6Since 2024");

        //Switching tabs keeps drafts
        QVERIFY(QMetaObject::invokeMethod(difficulty, "edit", Q_ARG(QVariant, "peaceful")));
        openTab("Files");
        QVERIFY(findObject(page.data(), "serverFilesTab"));
        capture(window, "dashboard-files");
        openTab("Properties");
        QVERIFY(propertiesTab->property("dirty").toBool());
        QVERIFY(QMetaObject::invokeMethod(propertiesTab, "revert"));
        QVERIFY(!propertiesTab->property("dirty").toBool());

        //Files: log viewer shows the newest file, levels filter
        openTab("Files");
        auto* filesTab = findObject(page.data(), "serverFilesTab");
        QVERIFY(filesTab);
        auto* logsTab = findObject(filesTab, "serverLogsTab");
        QVERIFY(logsTab);
        auto* logOutput = findObject(logsTab, "logTextViewOutput");
        QVERIFY(logOutput);
        QTRY_VERIFY(logOutput->property("text").toString().contains("Starting minecraft server"));
        capture(window, "dashboard-logs");

        //Console: disabled while stopped, basic suggestions available
        openTab("Console");
        auto* consoleTab = findObject(page.data(), "serverConsoleTab");
        QVERIFY(consoleTab);
        auto* commandField = findObject(consoleTab, "consoleCommandField");
        QVERIFY(commandField);
        QVERIFY(!commandField->property("enabled").toBool());
        capture(window, "dashboard-console");

        openTab("General");
        QVERIFY(findObject(page.data(), "serverJavaRuntime"));

        QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
    }

    void consoleSuggestions()
    {
        //Suggestions show while typing in a running server's console
        QSignalSpy warnings(&m_engine, &QQmlEngine::warnings);
        QQmlComponent component(&m_engine, QUrl("qrc:/qt/qml/Hopper/qml/tabs/ServerConsoleTab.qml"));
        m_server->setStatus(Server::RUNNING);
        QScopedPointer<QObject> tab(component.createWithInitialProperties({{"server", QVariant::fromValue(m_server)}}));
        QVERIFY2(tab, qPrintable(component.errorString()));

        QQuickWindow window;
        window.resize(900, 600);
        auto* item = qobject_cast<QQuickItem*>(tab.data());
        item->setParentItem(window.contentItem());
        item->setSize(window.size());
        window.show();
        QTest::qWait(100);

        auto* field = qobject_cast<QQuickItem*>(findObject(tab.data(), "consoleCommandField"));
        QVERIFY(field && field->property("enabled").toBool());
        field->forceActiveFocus();
        auto* popup = findObject(tab.data(), "consoleSuggestions");
        QVERIFY(popup);
        //Must start typing first before initial autofill opens
        QVERIFY(!popup->property("opened").toBool());

        for(const char key : QByteArray("wea")) QTest::keyClick(&window, key);
        QTRY_VERIFY(tab->property("_suggestions").toStringList().contains("weather"));
        QTRY_VERIFY(popup->property("opened").toBool());
        capture(window, "console-suggestions");

        //Accepting advances into the parameter slot and shows general options immediately
        QTest::keyClick(&window, Qt::Key_Tab);
        QCOMPARE(field->property("text").toString(), QString("weather "));
        QTRY_COMPARE(tab->property("_suggestions").toStringList(), QStringList({"clear", "rain", "thunder"}));
        QTRY_VERIFY(popup->property("opened").toBool());

        //Connected players and offline known players appear automatically for player parameters
        writeFile(m_server->serverDir().filePath("usercache.json"), R"([{"name":"Herobrine","uuid":"1"}])");
        m_server->setOnlinePlayers({"Steve"});
        field->setProperty("text", "kick ");
        QTRY_VERIFY(tab->property("_suggestions").toStringList().contains("Steve"));
        const QStringList kickSuggestions = tab->property("_suggestions").toStringList();
        QCOMPARE(kickSuggestions.first(), QString("Steve"));
        QVERIFY(kickSuggestions.contains("Herobrine"));
        QVERIFY(kickSuggestions.contains("@a"));
        QVERIFY(!kickSuggestions.contains("@e"));

        m_server->setOnlinePlayers({});
        m_server->setStatus(Server::STOPPED);

        QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
    }

    void newServerPopup()
    {
        QSignalSpy warnings(&m_engine, &QQmlEngine::warnings);
        QQmlComponent component(&m_engine, QUrl("qrc:/qt/qml/Hopper/qml/popups/NewServerPopup.qml"));
        QQuickWindow window;
        window.resize(900, 760);
        window.show();
        QScopedPointer<QObject> popup(component.createWithInitialProperties({{"parent", QVariant::fromValue(window.contentItem())}}));
        QVERIFY2(popup, qPrintable(component.errorString()));

        //Defaults changed after the popup exists still apply when it opens
        auto* defaults = SettingsManager::instance().defaultsSettings();
        const int previousXmx = defaults->javaXmx();
        defaults->setJavaXmx(3072);
        QMetaObject::invokeMethod(popup.data(), "open");
        QTRY_VERIFY(popup->property("opened").toBool());
        auto* maxRam = findObject(popup.data(), "newServerMaxRam");
        QVERIFY(maxRam);
        QCOMPARE(maxRam->property("text").toString(), QString("3072"));
        defaults->setJavaXmx(previousXmx);

        for(const QString& flavor : {"Vanilla", "Paper", "Purpur", "Spigot", "Fabric", "Forge", "NeoForge"})
            QVERIFY2(findObject(popup.data(), "flavorButton" + flavor), qPrintable(flavor));

        auto* versionCombo = findObject(popup.data(), "newServerVersionCombo");
        QVERIFY(versionCombo);
        QTRY_COMPARE(versionCombo->property("count").toInt(), 2); //Snapshots hidden
        capture(window, "new-server-vanilla");

        QMetaObject::invokeMethod(findObject(popup.data(), "flavorButtonPaper"), "click");
        QTRY_COMPARE(popup->property("_flavor").toInt(), int(FlavorInfo::PAPER));
        auto* secondaryCombo = qobject_cast<QQuickItem*>(findObject(popup.data(), "newServerSecondaryCombo"));
        QVERIFY(secondaryCombo);
        QTRY_VERIFY(secondaryCombo->isVisible());
        popup->setProperty("_advancedSectionOpen", true);
        capture(window, "new-server-paper");

        QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
    }

    void modsTab()
    {
        //The add-on tab follows the flavor: Plugins for Paper, Mods for Fabric, none for Vanilla
        QSignalSpy warnings(&m_engine, &QQmlEngine::warnings);
        const FlavorInfo original = m_server->flavorInfo();
        QQmlComponent component(&m_engine, QUrl("qrc:/qt/qml/Hopper/qml/pages/ServerDashboardPage.qml"));

        const auto createPage = [&](FlavorInfo::eFlavors flavor) {
            FlavorInfo info = original;
            info.flavor = flavor;
            m_server->setFlavorInfo(info);
            return component.createWithInitialProperties({{"server", QVariant::fromValue(m_server)}});
        };

        {
            QScopedPointer<QObject> page(createPage(FlavorInfo::FABRIC));
            QVERIFY2(page, qPrintable(component.errorString()));
            QVERIFY(findObject(page.data(), "dashboardTabMods"));
            QVERIFY(!findObject(page.data(), "dashboardTabPlugins"));
        }
        {
            QScopedPointer<QObject> page(createPage(FlavorInfo::VANILLA));
            QVERIFY2(page, qPrintable(component.errorString()));
            QVERIFY(!findObject(page.data(), "dashboardTabMods"));
            QVERIFY(!findObject(page.data(), "dashboardTabPlugins"));
            QVERIFY(findObject(page.data(), "dashboardTabFiles"));
        }

        //A managed plugin with complete metadata, so nothing is looked up online
        const QDir plugins(m_server->serverDir().filePath("plugins"));
        const QString jarName = "LuckPerms-Bukkit-5.4.102.jar";
        writeFile(plugins.filePath(jarName), "jar");
        writeFile(plugins.filePath(".hopper_mods.json"), QJsonDocument(QJsonObject{{"files", QJsonObject{
            {jarName, QJsonObject{{"projectId", "Vebnzrzj"}, {"versionId", "v1"}, {"name", "LuckPerms"},
                                  {"version", "5.4.102"}, {"author", "Luck"}, {"slug", "luckperms"},
                                  {"description", "A permissions plugin"},
                                  {"iconUrl", "qrc:/qt/qml/Hopper/rsc/icons/puzzle.svg"}}}}}}).toJson());

        QScopedPointer<QObject> page(createPage(FlavorInfo::PAPER));
        QVERIFY2(page, qPrintable(component.errorString()));
        QVERIFY(!findObject(page.data(), "dashboardTabMods"));

        QQuickWindow window;
        window.resize(1100, 780);
        auto* item = qobject_cast<QQuickItem*>(page.data());
        item->setParentItem(window.contentItem());
        item->setSize(window.size());
        window.show();

        QObject* pluginsButton = findObject(page.data(), "dashboardTabPlugins");
        QVERIFY(pluginsButton);
        QMetaObject::invokeMethod(pluginsButton, "click");
        QTest::qWait(150);
        QVERIFY(findObject(page.data(), "serverModsTab"));
        capture(window, "dashboard-plugins");

        //Installed plugins can be disabled and enabled again
        QObject* manager = findObject(page.data(), "modManager");
        QVERIFY(manager);
        auto* installed = manager->property("installedModel").value<QObject*>();
        QVERIFY(installed);
        QTRY_COMPARE(installed->property("totalCount").toInt(), 1);
        QVERIFY(QMetaObject::invokeMethod(manager, "setModEnabled", Q_ARG(QString, jarName), Q_ARG(bool, false)));
        QVERIFY(QFile::exists(plugins.filePath(jarName + ".disabled")));
        QCOMPARE(installed->property("totalCount").toInt(), 1);
        QVERIFY(QMetaObject::invokeMethod(manager, "setModEnabled", Q_ARG(QString, jarName + ".disabled"), Q_ARG(bool, true)));
        QVERIFY(QFile::exists(plugins.filePath(jarName)));

        //Server-side filter chip is present on the Plugins tab, defaults ON, and reflects source changes
        auto* browser = manager->property("browserModel").value<QObject*>();
        QVERIFY(browser);
        QCOMPARE(browser->property("serverSideOnly").toBool(), true);
        auto* hideInstalledChip = qobject_cast<QQuickItem*>(findObject(page.data(), "modsHideInstalledChip"));
        auto* serverSideChip = qobject_cast<QQuickItem*>(findObject(page.data(), "modsServerSideChip"));
        auto* serverSideToolTip = findObject(page.data(), "modsServerSideToolTip");
        QVERIFY(hideInstalledChip);
        QVERIFY(serverSideChip);
        QVERIFY(serverSideToolTip);
        QCOMPARE(serverSideChip->property("visible").toBool(), true);
        QCOMPARE(serverSideChip->property("active").toBool(), true);
        QCOMPARE(serverSideChip->property("enabled").toBool(), hideInstalledChip->property("enabled").toBool());
        QVERIFY(serverSideToolTip->property("text").toString().contains("plugins"));
        browser->setProperty("serverSideOnly", false);
        QCOMPARE(serverSideChip->property("active").toBool(), false);
        browser->setProperty("serverSideOnly", true);
        QCOMPARE(serverSideChip->property("active").toBool(), true);
        browser->setProperty("source", "curseforge");
        QCOMPARE(serverSideChip->property("enabled").toBool(), false);
        QCOMPARE(serverSideChip->property("active").toBool(), false);
        QVERIFY(serverSideToolTip->property("text").toString().contains("Modrinth"));
        browser->setProperty("source", "modrinth");
        QCOMPARE(serverSideChip->property("enabled").toBool(), hideInstalledChip->property("enabled").toBool());
        QCOMPARE(serverSideChip->property("active").toBool(), true);
        QMetaObject::invokeMethod(browser, "clear");

        page.reset();

        //Server-side filter chip also appears on the Mods tab and hides when browsing modpacks
        {
            QScopedPointer<QObject> fabricPage(createPage(FlavorInfo::FABRIC));
            QVERIFY2(fabricPage, qPrintable(component.errorString()));
            auto* fabricItem = qobject_cast<QQuickItem*>(fabricPage.data());
            fabricItem->setParentItem(window.contentItem());
            fabricItem->setSize(window.size());
            QObject* modsButton = findObject(fabricPage.data(), "dashboardTabMods");
            QVERIFY(modsButton);
            QMetaObject::invokeMethod(modsButton, "click");
            QTest::qWait(100);
            QObject* fabricManager = findObject(fabricPage.data(), "modManager");
            QVERIFY(fabricManager);
            auto* fabricBrowser = fabricManager->property("browserModel").value<QObject*>();
            QVERIFY(fabricBrowser);
            auto* fabricChip = qobject_cast<QQuickItem*>(findObject(fabricPage.data(), "modsServerSideChip"));
            auto* fabricToolTip = findObject(fabricPage.data(), "modsServerSideToolTip");
            QVERIFY(fabricChip);
            QVERIFY(fabricToolTip);
            QCOMPARE(fabricBrowser->property("serverSideOnly").toBool(), true);
            QCOMPARE(fabricChip->property("active").toBool(), true);
            QCOMPARE(fabricChip->property("visible").toBool(), true);
            QVERIFY(fabricToolTip->property("text").toString().contains("mods"));
            fabricBrowser->setProperty("modpacks", true);
            QCOMPARE(fabricChip->property("visible").toBool(), false);
            fabricBrowser->setProperty("modpacks", false);
            QCOMPARE(fabricChip->property("visible").toBool(), true);
            QMetaObject::invokeMethod(fabricBrowser, "clear");
        }

        m_server->setFlavorInfo(original);

        QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
    }

    void modBrowserServerSideFilter()
    {
        const auto facetsOf = [](const QString& urlString) -> QString {
            const QUrlQuery query(QUrl(urlString).query(QUrl::FullyEncoded));
            return query.queryItemValue(QStringLiteral("facets"), QUrl::FullyDecoded);
        };
        const QString serverSideFacet = QStringLiteral("[\"server_side:required\",\"server_side:optional\"]");

        ModBrowserModel model;
        QCOMPARE(model.serverSideOnly(), true);

        QSignalSpy spy(&model, &ModBrowserModel::serverSideOnlyChanged);
        model.setServerSideOnly(true);
        QCOMPARE(spy.count(), 0);
        model.setServerSideOnly(false);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(model.serverSideOnly(), false);
        model.setServerSideOnly(false);
        QCOMPARE(spy.count(), 1);
        model.setServerSideOnly(true);
        QCOMPARE(spy.count(), 2);
        QCOMPARE(model.serverSideOnly(), true);

        //Mod flavor (Fabric)
        Server fabricServer;
        fabricServer.setFlavorInfo(FlavorInfo{FlavorInfo::FABRIC});
        fabricServer.setVersionInfo(VersionInfo{"1.21.4", VersionInfo::RELEASE, {}});
        model.setServer(&fabricServer);

        const QString fabricOnFacets = facetsOf(model.modrinthSearchUrl());
        QVERIFY2(fabricOnFacets.contains(QStringLiteral("[\"project_type:mod\"]")), qPrintable(fabricOnFacets));
        QVERIFY2(fabricOnFacets.contains(QStringLiteral("[\"categories:fabric\"]")), qPrintable(fabricOnFacets));
        QVERIFY2(fabricOnFacets.contains(serverSideFacet), qPrintable(fabricOnFacets));

        model.setServerSideOnly(false);
        QVERIFY(model.loading());
        const QString fabricOffFacets = facetsOf(model.modrinthSearchUrl());
        QVERIFY2(!fabricOffFacets.contains(QStringLiteral("server_side:")), qPrintable(fabricOffFacets));

        //Modpacks omit server_side facet even when serverSideOnly is enabled
        model.setServerSideOnly(true);
        model.setModpacks(true);
        const QString modpackFacets = facetsOf(model.modrinthSearchUrl());
        QVERIFY2(modpackFacets.contains(QStringLiteral("[\"project_type:modpack\"]")), qPrintable(modpackFacets));
        QVERIFY2(!modpackFacets.contains(QStringLiteral("server_side:")), qPrintable(modpackFacets));
        model.setModpacks(false);

        //Plugin flavor (Paper); switching servers also resets serverSideOnly to default ON
        model.setServerSideOnly(false);
        spy.clear();
        Server paperServer;
        paperServer.setFlavorInfo(FlavorInfo{FlavorInfo::PAPER});
        paperServer.setVersionInfo(VersionInfo{"1.21.4", VersionInfo::RELEASE, {}});
        model.setServer(&paperServer);
        QCOMPARE(model.serverSideOnly(), true);
        QCOMPARE(spy.count(), 1);

        const QString paperOnFacets = facetsOf(model.modrinthSearchUrl());
        QVERIFY2(paperOnFacets.contains(QStringLiteral("[\"project_type:plugin\"]")), qPrintable(paperOnFacets));
        QVERIFY2(paperOnFacets.contains(QStringLiteral("\"categories:paper\"")), qPrintable(paperOnFacets));
        QVERIFY2(paperOnFacets.contains(serverSideFacet), qPrintable(paperOnFacets));

        model.setServerSideOnly(false);
        QVERIFY(model.loading());
        const QString paperOffFacets = facetsOf(model.modrinthSearchUrl());
        QVERIFY2(!paperOffFacets.contains(QStringLiteral("server_side:")), qPrintable(paperOffFacets));

        model.clear();
    }

private:
    //Instance singletons can only serve one engine
    QQmlEngine m_engine;
    Bootstrapper m_bootstrapper;
    Server* m_server = nullptr;
    QTemporaryDir m_serversDir;
};

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    app.setOrganizationName("HopperDashboardTests");
    app.setApplicationName(QUuid::createUuid().toString(QUuid::WithoutBraces));
    DashboardTests tests;
    const int result = QTest::qExec(&tests, argc, argv);
    ServerManager::instance().shutdown();
    QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).removeRecursively();
    return result;
}

#include "DashboardTests.moc"
