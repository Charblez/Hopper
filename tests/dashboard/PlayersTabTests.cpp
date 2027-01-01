//---------------------------------------------------------------------------
// Filename: PlayersTabTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayersTabTests.h"
//---------------------------------------------------------------------------

#include <QImage>
#include <QPainter>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "src/core/FileSystemStager.h"
#include "src/players/PlayerActivity.h"
#include "src/players/PlayerLogLine.h"
#include "src/server/Server.h"
#include "tests/support/DashboardFixture.h"
#include "tests/support/QmlTestUtils.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    const QString STEVE = "069a79f444e94726a5befca90e38aaf5";
    const QString ALEX = "853c80ef3c3749fdaa49938b674adae6";

    //Flat colors that show whether each body part is cut out correctly
    void writeSkin(const QString& uuid)
    {
        QImage image(64, 64, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        const QColor skin("#b98a6a"), shirt("#2aa5a0"), pants("#4a4a9c"), hair("#3b2516");
        painter.fillRect(8, 8, 8, 8, skin);
        painter.fillRect(8, 8, 8, 2, hair);
        painter.fillRect(9, 12, 2, 1, Qt::white);
        painter.fillRect(13, 12, 2, 1, Qt::white);
        painter.fillRect(20, 20, 8, 12, shirt);
        for(const QPoint& arm : {QPoint(44, 20), QPoint(36, 52)})
        {
            painter.fillRect(arm.x(), arm.y(), 4, 4, shirt);
            painter.fillRect(arm.x(), arm.y() + 4, 4, 8, skin);
        }
        painter.fillRect(54, 20, 2, 12, skin);
        for(const QPoint& leg : {QPoint(4, 20), QPoint(20, 52)}) painter.fillRect(leg.x(), leg.y(), 4, 12, pants);
        painter.end();

        const QDir cache(FileSystemStager::directoryPath("cache") + "/player_skins");
        QVERIFY(cache.mkpath("."));
        QVERIFY(image.save(cache.filePath(uuid + ".png")));
    }

    QByteArray entry(const QString& uuid, const QByteArray& name, const QByteArray& more = {})
    {
        return "{\"uuid\":\"" + uuid.toLatin1() + "\",\"name\":\"" + name + "\"" + more + "}";
    }
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
PlayersTabTests::PlayersTabTests(DashboardFixture& fixture)
    : m_fixture(fixture) {}

//---------------------------------------------------------------------------
// Setup
//---------------------------------------------------------------------------
void PlayersTabTests::initTestCase()
{
    m_fixture.setUp();
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void PlayersTabTests::playersTab()
{
    Server* server = m_fixture.server();
    const QDir dir = server->serverDir();
    writeSkin(STEVE);
    const QString alexData = dir.filePath("world/playerdata/853c80ef-3c37-49fd-aa49-938b674adae6.dat");
    writeFile(alexData, "x");
    QFile alexFile(alexData);
    QVERIFY(alexFile.open(QIODevice::ReadWrite));
    QVERIFY(alexFile.setFileTime(QDateTime::currentDateTime().addDays(-3), QFileDevice::FileModificationTime));
    alexFile.close();
    writeFile(dir.filePath("usercache.json"), "[" + entry(STEVE, "Steve") + ","
              + entry(ALEX, "Alex") + "," + entry({}, "Builder_Bob")
              + "," + entry({}, "xX_Griefer_Xx") + "]");
    writeFile(dir.filePath("ops.json"), "[" + entry(STEVE, "Steve", ",\"level\":4") + "]");
    writeFile(dir.filePath("whitelist.json"), "[" + entry(STEVE, "Steve") + "," + entry(ALEX, "Alex") + "]");
    writeFile(dir.filePath("banned-players.json"),
              "[" + entry({}, "xX_Griefer_Xx", ",\"expires\":\"forever\",\"reason\":\"<b>TNT</b>\"") + "]");

    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/pages/ServerDashboardPage.qml"));
    QScopedPointer<QObject> page(component.createWithInitialProperties({{"server", QVariant::fromValue(server)}}));
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    window.resize(740, 720);    //What the smallest window leaves beside the sidebar
    auto* item = qobject_cast<QQuickItem*>(page.data());
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();

    const auto click = [&page](const QString& name) {
        QObject* button = findObject(page.data(), name);
        QVERIFY2(button, qPrintable(name));
        QMetaObject::invokeMethod(button, "click");
    };
    const auto visible = [&page](const QString& name) {
        auto* target = qobject_cast<QQuickItem*>(findObject(page.data(), name));
        return target && target->isVisible();
    };

    click("dashboardTabPlayers");
    auto* list = findObject(page.data(), "playerList");
    auto* manager = findObject(page.data(), "playerManager");
    QVERIFY(list && manager);
    QTRY_COMPARE(list->property("count").toInt(), 4);
    QVERIFY(!visible("playerDetailsPanel"));

    //Filters and the whitelist hint
    click("playerFilterWhitelisted");
    QCOMPARE(list->property("count").toInt(), 2);
    QVERIFY(visible("playersWhitelistOff"));
    QTest::qWait(250);
    capture(window, "players-whitelisted");
    click("playerFilterBanned");
    QCOMPARE(list->property("count").toInt(), 1);
    QVERIFY(!visible("playersWhitelistOff"));
    click("playerFilterAll");
    findObject(page.data(), "playersSearch")->setProperty("text", "nobody");
    QCOMPARE(list->property("count").toInt(), 0);
    findObject(page.data(), "playersSearch")->setProperty("text", "");

    //Someone online with a chat message
    server->setStatus(Server::STARTING);
    server->setStatus(Server::RUNNING);
    server->playerActivity()->processLine(PlayerLogLine::parse("[12:00:00 INFO]: UUID of player Steve is " + STEVE));
    server->setOnlinePlayers({"Steve"});
    server->playerActivity()->processLine(PlayerLogLine::parse(
        "[12:00:00 INFO]: <Steve> <img src='x'> is anyone near the village by the river?"));
    manager->setProperty("selectedKey", STEVE);
    QVERIFY(visible("playerDetailsPanel"));
    auto* drawer = qobject_cast<QQuickItem*>(findObject(page.data(), "playerDetailsDrawer"));
    QVERIFY(drawer);
    QTRY_COMPARE(drawer->width(), 290.0);
    QVERIFY(findObject(page.data(), "playerKickButton")->property("enabled").toBool());
    QTest::qWait(500);
    capture(window, "players-details");

    //Banning asks first, and Cancel does nothing
    auto* popup = findObject(page.data(), "playerActionPopup");
    QVERIFY(popup);
    click("playerBanButton");
    QTRY_VERIFY(popup->property("opened").toBool());
    capture(window, "players-ban");
    QMetaObject::invokeMethod(popup, "close");
    QTRY_VERIFY(!popup->property("visible").toBool());
    QVERIFY(!manager->property("selected").toMap()["banned"].toBool());

    //Changes wait while the server stops, then go to its files
    server->setStatus(Server::STOPPING);
    QVERIFY(!findObject(page.data(), "playerOpButton")->property("enabled").toBool());
    server->setOnlinePlayers({});
    server->setStatus(Server::STOPPED);
    QVERIFY(!findObject(page.data(), "playerKickButton")->property("enabled").toBool());
    click("playerBanButton");
    QTRY_VERIFY(popup->property("opened").toBool());
    findObject(popup, "playerActionField")->setProperty("text", "Testing");
    QMetaObject::invokeMethod(findObject(popup, "playerActionConfirm"), "click");
    QVERIFY(manager->property("selected").toMap()["banned"].toBool());
    QVERIFY(readFile(dir.filePath("banned-players.json")).contains("Testing"));
    QVERIFY(visible("playerUnbanButton"));
    QVERIFY(!visible("playerBanButton"));
    manager->setProperty("selectedKey", "name:xx_griefer_xx");
    window.resize(1500, 860);
    item->setSize(window.size());
    QTest::qWait(400);
    capture(window, "players-wide");

    click("playerDetailsClose");
    QTRY_VERIFY(!visible("playerDetailsPanel"));
    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}

void PlayersTabTests::playerWording()
{
    QQmlComponent component(&m_fixture.engine());
    component.setData("import QtQuick\nimport \"qrc:/qt/qml/Hopper/qml/widgets/players/PlayerText.js\" as T\n"
                      "QtObject { property var results: { const now = new Date(2026, 11, 21, 12, 0);\n"
                      "return [T.duration(30), T.duration(60), T.duration(7260), T.duration(3600 * 120 + 60),\n"
                      "T.ago(new Date(2026, 11, 21, 11, 59, 50), now), T.ago(new Date(2026, 11, 21, 10, 0), now),\n"
                      "T.ago(new Date(2026, 11, 20, 11, 0), now), T.ago(undefined, now), T.ago(new Date(NaN), now),\n"
                      "String(T.playedSeconds({playSeconds: 10, online: true, sessionStart: new Date(2026, 11, 21, 11, 59)}, now)),\n"
                      "String(T.playedSeconds({playSeconds: 10, online: false}, now))] } }", QUrl("qrc:/PlayerTextTest.qml"));
    QScopedPointer<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    QCOMPARE(object->property("results").toStringList(),
             QStringList({"Under a minute", "1 minute", "2 h 1 min", "120 h", "just now", "2 hours ago", "1 day ago",
                          "Unknown", "Unknown", "70", "10"}));
}
