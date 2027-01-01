//---------------------------------------------------------------------------
// Filename: ClientPageTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientPageTests.h"
//---------------------------------------------------------------------------

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "src/client/ClientManager.h"
#include "src/database/DatabaseManager.h"
#include "src/server/Server.h"
#include "tests/support/DashboardFixture.h"
#include "tests/support/QmlTestUtils.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ClientPageTests::ClientPageTests(DashboardFixture& fixture)
    : m_fixture(fixture) {}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ClientPageTests::initTestCase()
{
    m_fixture.setUp();
    QVERIFY(DatabaseManager::instance().replaceVersionList(FlavorInfo::FORGE,
        {{"1.21.4", VersionInfo::RELEASE, {}}, {"1.20.1", VersionInfo::RELEASE, {}},
         {"1.19.2", VersionInfo::RELEASE, {}}, {"1.12.2", VersionInfo::RELEASE, {}}}));
}

void ClientPageTests::newClientPopup()
{
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/popups/NewInstancePopup.qml"));
    QQuickWindow window;
    window.resize(960, 720);
    window.show();
    QScopedPointer<QObject> popup(component.createWithInitialProperties({
        {"parent", QVariant::fromValue(window.contentItem())}, {"forClient", true}}));
    QVERIFY2(popup, qPrintable(component.errorString()));
    QMetaObject::invokeMethod(popup.data(), "open");
    QTRY_VERIFY(popup->property("opened").toBool());

    const auto visible = [&](const QString& name) {
        auto* item = qobject_cast<QQuickItem*>(findObject(popup.data(), name));
        return item && item->isVisible();
    };
    const auto click = [&](const char* name) { QMetaObject::invokeMethod(findObject(popup.data(), name), "click"); };

    //Plugins run on servers only
    QVERIFY(visible("serverTypeVanilla") && visible("serverTypeMods"));
    QVERIFY(!findObject(popup.data(), "serverTypePlugins"));
    click("serverTypeMods");
    QTRY_VERIFY(visible("flavorButtonFabric"));
    QVERIFY(visible("flavorButtonNeoForge") && visible("flavorButtonForge"));
    QVERIFY(!visible("flavorButtonPaper"));

    //Forge before 1.20.1 isn't offered
    click("flavorButtonForge");
    auto* versions = findObject(popup.data(), "newInstanceVersionCombo");
    QVERIFY(versions);
    QTRY_COMPARE(versions->property("count").toInt(), 2);
    capture(window, "new-client-forge");

    //Java is chosen automatically until the user picks one
    popup->setProperty("_advancedSectionOpen", true);
    QTRY_VERIFY(visible("javaRuntimeCombo"));
    QVERIFY(!visible("javaAutomaticButton"));
    QCOMPARE(findObject(popup.data(), "javaRuntimeCombo")->property("currentIndex").toInt(), -1);
    QTest::qWait(400);
    QVERIFY2(popup->property("implicitHeight").toDouble() <= window.height() - 24,
             qPrintable(popup->property("implicitHeight").toString()));
    capture(window, "new-client-advanced");
    popup->setProperty("_advancedSectionOpen", false);

    //A server's name is free for a client, another client's isn't
    click("serverTypeVanilla");
    auto* name = findObject(popup.data(), "newInstanceName");
    auto* create = findObject(popup.data(), "newInstanceCreateButton");
    QVERIFY(name && create);
    name->setProperty("text", "Survival World");
    QTRY_VERIFY(create->property("enabled").toBool());
    auto& manager = ClientManager::instance();
    const int before = manager.totalClients();
    QMetaObject::invokeMethod(create, "click");
    QCOMPARE(manager.totalClients(), before + 1);
    QVERIFY(manager.clientListModel()->containsName("survival world"));
    QTRY_VERIFY(!popup->property("visible").toBool());

    QMetaObject::invokeMethod(popup.data(), "open");
    QTRY_VERIFY(popup->property("opened").toBool());
    name->setProperty("text", "survival world");
    QVERIFY(visible("newInstanceNameProblem"));
    QVERIFY(!create->property("enabled").toBool());

    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}

void ClientPageTests::clientPage()
{
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    Client client;
    client.setName("Cobblemon");
    client.setVersionInfo({"1.21.4", VersionInfo::RELEASE, {}});
    client.setFlavorInfo({.flavor = FlavorInfo::FABRIC, .build = -1, .loader = "0.16.9", .installer = {}});
    client.setDir(m_fixture.server()->dir());
    client.setJavaXms(1024);
    client.setJavaXmx(4096);
    client.setStatus(Client::STOPPED);

    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/pages/ClientPage.qml"));
    QScopedPointer<QObject> page(component.createWithInitialProperties({{"client", QVariant::fromValue(&client)}}));
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    window.resize(1100, 780);
    auto* item = qobject_cast<QQuickItem*>(page.data());
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    QTest::qWait(150);
    capture(window, "client-general");

    auto* edits = findObject(page.data(), "clientEdits");
    auto* startStop = findObject(page.data(), "startStopButton");
    auto* java = findObject(page.data(), "javaRuntimeCombo");
    auto* progress = qobject_cast<QQuickItem*>(findObject(page.data(), "clientProgress"));
    QVERIFY(edits && startStop && java && progress);
    QVERIFY(!edits->property("dirty").toBool());
    QCOMPARE(java->property("currentIndex").toInt(), -1); //Automatic

    //Start turns into Stop and Java locks while the client is in use
    QVERIFY(startStop->property("startable").toBool());
    QVERIFY(!progress->isVisible());
    client.setStatusMessage("Downloading assets");
    client.setProgress(0.42);
    client.setStatus(Client::PREPARING);
    QVERIFY(progress->isVisible());
    QCOMPARE(progress->property("value").toDouble(), 0.42);
    QVERIFY(startStop->property("stoppable").toBool() && !startStop->property("startable").toBool());
    QVERIFY(!java->property("enabled").toBool());
    capture(window, "client-preparing");
    client.setProgress(-1);
    QTest::qWait(50);
    client.setStatus(Client::RUNNING);
    QVERIFY(!progress->isVisible());
    QVERIFY(startStop->property("stoppable").toBool());
    client.setStatusMessage("The game closed with exit code 1.");
    client.setStatus(Client::CRASHED);
    QVERIFY(startStop->property("startable").toBool());
    capture(window, "client-crashed");
    client.setStatus(Client::BROKEN);
    QVERIFY(!startStop->property("startable").toBool() && !startStop->property("stoppable").toBool());
    client.setStatus(Client::STOPPED);
    client.setStatusMessage({});

    //Name edits go through the shared save bar
    auto* name = findObject(page.data(), "clientName");
    QVERIFY(name);
    name->setProperty("text", "");
    QVERIFY(edits->property("dirty").toBool() && !edits->property("valid").toBool());
    QVERIFY(QMetaObject::invokeMethod(findObject(page.data(), "discardButton"), "click"));
    QCOMPARE(name->property("text").toString(), QString("Cobblemon"));

    const auto openTab = [&](const QString& tab) {
        QObject* button = findObject(page.data(), "dashboardTab" + tab);
        if(button) QMetaObject::invokeMethod(button, "click");
        QTest::qWait(150);
        return button != nullptr;
    };
    QVERIFY(openTab("Mods"));
    capture(window, "client-mods");
    QVERIFY(openTab("Files"));
    QVERIFY(findObject(page.data(), "instanceFilesTab"));
    capture(window, "client-files");

    //Without a mod loader there are no mods to manage
    Client vanilla;
    vanilla.setDir(m_fixture.server()->dir());
    vanilla.setStatus(Client::STOPPED);
    QScopedPointer<QObject> vanillaPage(component.createWithInitialProperties({{"client", QVariant::fromValue(&vanilla)}}));
    QVERIFY(vanillaPage);
    QVERIFY(!findObject(vanillaPage.data(), "dashboardTabMods"));
    QVERIFY(findObject(vanillaPage.data(), "dashboardTabFiles"));
    vanillaPage.reset();
    page.reset();

    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}

void ClientPageTests::playServerButton()
{
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/pages/ServerDashboardPage.qml"));
    Server& server = *m_fixture.server();
    QScopedPointer<QObject> page(component.createWithInitialProperties({{"server", QVariant::fromValue(&server)}}));
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    window.resize(1100, 780);
    auto* item = qobject_cast<QQuickItem*>(page.data());
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();

    auto* button = findObject(page.data(), "playServerButton");
    QVERIFY(button);
    QVERIFY(!button->property("enabled").toBool());
    server.setStatus(Server::RUNNING);
    QVERIFY(button->property("enabled").toBool());
    capture(window, "server-play");

    //Without a client yet, it offers to create one instead of playing
    QVERIFY(!ClientManager::instance().clientForServer(&server));
    QMetaObject::invokeMethod(button, "click");
    auto* popup = page->findChild<QObject*>("createServerClientPopup");
    QVERIFY(popup);
    QTRY_VERIFY(popup->property("opened").toBool());
    capture(window, "server-create-client");
    QMetaObject::invokeMethod(popup, "close");
    QTRY_VERIFY(!popup->property("visible").toBool());
    server.setStatus(Server::STOPPED);
    QVERIFY(!button->property("enabled").toBool());

    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}
