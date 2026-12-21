//---------------------------------------------------------------------------
// Filename: ModsTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModsTests.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>
#include <QUrlQuery>

#include "src/mods/ModBrowserModel.h"
#include "src/server/Server.h"
#include "tests/support/DashboardFixture.h"
#include "tests/support/QmlTestUtils.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModsTests::ModsTests(DashboardFixture& fixture)
    : m_fixture(fixture) {}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ModsTests::initTestCase()
{
    m_fixture.setUp();
}

void ModsTests::modsTab()
{
    //The add-on tab follows the flavor: Plugins for Paper, Mods for Fabric, none for Vanilla
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    const FlavorInfo original = m_fixture.server()->flavorInfo();
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/pages/ServerDashboardPage.qml"));

    const auto createPage = [&](FlavorInfo::eFlavors flavor) {
        FlavorInfo info = original;
        info.flavor = flavor;
        m_fixture.server()->setFlavorInfo(info);
        return component.createWithInitialProperties({{"server", QVariant::fromValue(m_fixture.server())}});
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
    const QDir plugins(m_fixture.server()->serverDir().filePath("plugins"));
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

    m_fixture.server()->setFlavorInfo(original);

    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}

void ModsTests::modBrowserServerSideFilter()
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
