//---------------------------------------------------------------------------
// Filename: ModsTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModsTests.h"
//---------------------------------------------------------------------------

#include <QElapsedTimer>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStyleHints>
#include <QtTest>
#include <QUrlQuery>
#include <QWheelEvent>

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

    //The search field starts at the edge of the list below it
    auto* search = qobject_cast<QQuickItem*>(findObject(page.data(), "modsBrowserSearch"));
    auto* results = qobject_cast<QQuickItem*>(findObject(page.data(), "modsBrowserList"));
    QVERIFY(search && results);
    QTRY_COMPARE(search->mapToScene({}).x(), results->mapToScene({}).x());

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

void ModsTests::modBrowserToolbarAndScrolling()
{
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    const FlavorInfo original = m_fixture.server()->flavorInfo();
    FlavorInfo fabric = original; fabric.flavor = FlavorInfo::FABRIC;
    m_fixture.server()->setFlavorInfo(fabric);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/pages/ServerDashboardPage.qml"));
    QScopedPointer<QObject> page(component.createWithInitialProperties({{"server", QVariant::fromValue(m_fixture.server())}}));
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window; window.resize(1100, 780);
    auto* item = qobject_cast<QQuickItem*>(page.data());
    item->setParentItem(window.contentItem()); item->setSize(window.size());
    window.show();
    QMetaObject::invokeMethod(findObject(page.data(), "dashboardTabMods"), "click");
    QTest::qWait(100);

    //The result count text stays persistent even with zero hits
    const auto allItems = findObject(page.data(), "modsBrowserView")->findChildren<QQuickItem*>();
    QVERIFY(std::any_of(allItems.cbegin(), allItems.cend(), [](QQuickItem* c) {
        return c->property("text").toString() == QStringLiteral("0 results");
    }));

    //Toggling modpacks smoothly animates the search bar width instead of snapping
    auto* search = qobject_cast<QQuickItem*>(findObject(page.data(), "modsBrowserSearch"));
    auto* browser = findObject(page.data(), "modManager")->property("browserModel").value<QObject*>();
    QVERIFY(search && browser);
    const qreal modsWidth = search->width();
    browser->setProperty("modpacks", true);
    QCOMPARE(search->width(), modsWidth);    //Must not snap synchronously
    QElapsedTimer animTimer; animTimer.start();
    qreal midWidth = modsWidth;
    while(animTimer.elapsed() < 250 && midWidth <= modsWidth)
    {
        QTest::qWait(10);
        midWidth = search->width();
    }
    QVERIFY2(midWidth > modsWidth, qPrintable(QString("mid=%1 mods=%2").arg(midWidth).arg(modsWidth)));
    QTest::qWait(250);
    QVERIFY2(search->width() > midWidth, qPrintable(QString("final=%1 mid=%2").arg(search->width()).arg(midWidth)));
    browser->setProperty("modpacks", false);
    QMetaObject::invokeMethod(browser, "clear");

    //RowListView scrolls 1.5x farther per wheel notch and touchpad delta when wheelSpeed is 1.5
    QQmlComponent listComp(&m_fixture.engine());
    listComp.setData("import QtQuick\nimport Hopper 1.0\n"
                     "RowListView { width: 300; height: 200; model: 40; delegate: Item { width: 300; height: 50 } }",
                     QUrl());
    QScopedPointer<QQuickItem> fastList(qobject_cast<QQuickItem*>(listComp.create()));
    QScopedPointer<QQuickItem> normalList(qobject_cast<QQuickItem*>(listComp.create()));
    QVERIFY2(fastList && normalList, qPrintable(listComp.errorString()));
    fastList->setProperty("wheelSpeed", 1.5);
    const auto scrollOnce = [](QQuickItem* list, const QPoint& pixelDelta, const QPoint& angleDelta) {
        QQuickWindow w; w.resize(300, 200); list->setParentItem(w.contentItem()); w.show(); QTest::qWait(20);
        const QPointF pos(150, 100);
        QWheelEvent ev(pos, w.mapToGlobal(pos), pixelDelta, angleDelta, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&w, &ev);
        QTest::qWait(450);
        const qreal y = list->property("contentY").toReal(); list->setParentItem(nullptr); return y;
    };
    const qreal normalDelta = scrollOnce(normalList.data(), {}, QPoint(0, -120));
    const qreal fastDelta = scrollOnce(fastList.data(), {}, QPoint(0, -120));
    QVERIFY2(normalDelta > 0.0 && fastDelta >= normalDelta * 1.3 && fastDelta <= normalDelta * 1.7,
             qPrintable(QString("normal=%1 fast=%2 lines=%3")
                        .arg(normalDelta).arg(fastDelta).arg(QGuiApplication::styleHints()->wheelScrollLines())));
    fastList->setProperty("contentY", 0);
    QCOMPARE(scrollOnce(fastList.data(), QPoint(0, -40), {}), 60.0);
    m_fixture.server()->setFlavorInfo(original);
    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}

void ModsTests::modPageText_data()
{
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QString>("expected");

    QTest::newRow("wrapped lines") << "one **bold\nrun** _it_ a_b_c 2 * 3 * 4"
                                   << "<p>one <b>bold\nrun</b> <i>it</i> a_b_c 2 * 3 * 4</p>";
    QTest::newRow("headings") << "# Big #\nSmall\n---\n***" << "<h1>Big</h1>\n<h2>Small</h2>\n<hr>";
    QTest::newRow("html") << "<center>\n\n**Hi**\n\n</center>" << "<center>\n<p><b>Hi</b></p>\n</center>";
    QTest::newRow("html block") << "<p align=\"center\" class=\"x\">A<br>B</p>" << "<p align=\"center\">A<br>B</p>";
    QTest::newRow("nested list") << "- a\n  more\n  - b\n- c" << "<ul><li>a\nmore\n<ul><li>b</li></ul></li><li>c</li></ul>";
    QTest::newRow("numbered from 3") << "3. x\n4. y" << "<ol start=\"3\"><li>x</li><li>y</li></ol>";
    QTest::newRow("quote") << "> a\n> b" << "<blockquote><p>a\nb</p></blockquote>";
    QTest::newRow("code") << "```\n<b>**x**\n```" << "<pre>&lt;b&gt;**x**</pre>";
    QTest::newRow("code span") << "`<a>` &copy; A & B \\*x\\*" << "<p><code>&lt;a&gt;</code> &copy; A &amp; B *x*</p>";
    QTest::newRow("table") << "| A | B |\n|---|--:|\n| `x` | y\\|z |"
        << "<table border=\"1\" cellspacing=\"0\" cellpadding=\"6\"><tr><th>A</th><th align=\"right\">B</th></tr>"
           "<tr><td><code>x</code></td><td align=\"right\">y|z</td></tr></table>";
    QTest::newRow("links") << "[a](https://a.example/x_(y)) [b][ref] https://c.example/a_b_.\n\n[ref]: https://b.example"
        << "<p><a href=\"https://a.example/x_(y)\">a</a> <a href=\"https://b.example\">b</a> "
           "<a href=\"https://c.example/a_b\">https://c.example/a_b</a>_.</p>";
}

void ModsTests::modPageText()
{
    QFETCH(QString, markdown);
    QFETCH(QString, expected);
    QCOMPARE(mf_modHtml("fromMarkdown", markdown), expected);
}

void ModsTests::hostileModPages()
{
    //Badges keep their size, large images shrink to the page
    const QString badge = mf_modHtml("fromMarkdown", "[![Badge](https://a.example/b.png)](https://a.example)");
    QVERIFY2(badge.contains("<a href=\"https://a.example\">") && badge.contains("max-width: 400px")
             && !badge.contains(" width="), qPrintable(badge));
    QVERIFY(mf_modHtml("clean", "<img src='https://a.example/b.png' width=9000>").contains(" width=\"400\""));

    //Nothing local, scripted or styled gets through, in HTML or Markdown
    const QString hostile = "<script>x()</script><style>a{}</style><iframe src='https://a.example'>f</iframe>"
                            "<img src='file:///etc/passwd'><img src=\"\\\\host\\share\"><img/src='file:///a'>"
                            "<table background='file:///b'><tr><td style='background:url(file:///c)'>cell</td></tr></table>"
                            "<a href='javascript:x()'>a</a><a href='file:///d'>b</a>< img src='file:///e'><body background='file:///f'>";
    for(const char* function : {"clean", "fromMarkdown"})
    {
        const QString html = mf_modHtml(function, hostile);
        QVERIFY(html.contains("cell"));
        for(const char* bad : {"script", "url(", "background", "javascript", "<img", "href", "<body", "style="})
            QVERIFY2(!html.contains(bad), qPrintable(QString(bad) + " in " + html));
    }
    QVERIFY(!mf_modHtml("fromMarkdown", "![x](file:///a) [y](file:///b)").contains("file:"));

    //Pages made to be slow still open quickly
    for(const QString part : {"<a ", "<a \"", "`x ", "[", "![", "**a ", "_a ", "> ", "- ", "|-", "<!--", "<script>", "***"})
    {
        QElapsedTimer timer;
        timer.start();
        mf_modHtml("fromMarkdown", part.repeated(65536 / part.size()));
        QVERIFY2(timer.elapsed() < 3000, qPrintable(QString("%1: %2 ms").arg(part).arg(timer.elapsed())));
    }
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QString ModsTests::mf_modHtml(const char* function, const QString& page)
{
    QQmlComponent component(&m_fixture.engine());
    component.setData("import QtQml\nimport \"qrc:/qt/qml/Hopper/qml/widgets/mods/ModHtml.js\" as ModHtml\n"
                      "QtObject { function run(name, page) { return ModHtml[name](page, 400) } }", QUrl());
    QScopedPointer<QObject> object(component.create());
    if(!object) return component.errorString();

    QVariant result;
    QMetaObject::invokeMethod(object.data(), "run", Q_RETURN_ARG(QVariant, result),
                              Q_ARG(QVariant, QString::fromLatin1(function)), Q_ARG(QVariant, page));
    return result.toString();
}
