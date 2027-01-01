//---------------------------------------------------------------------------
// Filename: ClientModeTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientModeTests.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QtTest>

#include "src/client/ClientManager.h"
#include "src/core/Bootstrapper.h"
#include "src/core/JsonSettingsHandler.h"
#include "src/core/SettingsManager.h"
#include "src/server/Server.h"
#include "src/server/ServerManager.h"
#include "tests/support/QmlTestUtils.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ClientModeTests::switchesAndRemembers()
{
    const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QVERIFY(QDir().mkpath(dataPath));
    const auto cleanup = qScopeGuard([&dataPath]() { QDir(dataPath).removeRecursively(); });

    Bootstrapper bootstrapper;
    bootstrapper.registerQmlTypes();
    bootstrapper.boot();
    QTRY_VERIFY_WITH_TIMEOUT(bootstrapper.ready(), 10000);
    AppSettings& settings = *SettingsManager::instance().appSettings();
    settings.setClientsDir(dataPath + "/clients");
    QVERIFY(!settings.showClients());

    auto* servers = ServerManager::instance().serverListModel();
    for(const char* name : {"Survival", "Creative"})
    {
        auto* server = new Server(servers);
        server->setName(name);
        server->setVersionInfo({"1.21.4", VersionInfo::RELEASE, {}});
        server->setFlavorInfo({FlavorInfo::PAPER});
        server->setStatus(Server::STOPPED);
        server->setFavorited(true);
        servers->addInstance(server);
    }
    auto* clients = ClientManager::instance().clientListModel();
    QList<Client*> added;
    const QList<Client::eClientStatus> statuses = {Client::STOPPED, Client::PREPARING, Client::RUNNING};
    const QStringList names = {"Skyblock", "Cobblemon", "Vanilla"};
    for(int i = 0; i < names.size(); ++i)
    {
        auto* client = new Client(clients);
        client->setName(names[i]);
        client->setVersionInfo({"1.21.4", VersionInfo::RELEASE, {}});
        client->setFlavorInfo({i == 2 ? FlavorInfo::VANILLA : FlavorInfo::FABRIC});
        client->setDir(QDir(dataPath));
        client->setStatus(statuses[i]);
        client->setFavorited(i == 0);
        clients->addInstance(client);
        added.append(client);
    }
    added[1]->setStatusMessage("Downloading assets");
    added[1]->setProgress(0.42);

    QQmlApplicationEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    engine.loadFromModule("Hopper", "Main");
    QCOMPARE(engine.rootObjects().size(), 1);
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    QVERIFY(window);
    if(!qEnvironmentVariable("HOPPER_TEST_SCREENSHOT_DIR").isEmpty())
    {
        window->hide();
        window->show();
    }
    QTRY_VERIFY(window->property("sideBar").value<QObject*>());
    auto* sideBar = window->property("sideBar").value<QObject*>();

    const auto count = [window](const char* name) {
        const QObject* list = findObject(window, name);
        return list ? list->property("count").toInt() : -1;
    };
    const auto click = [window](const char* name) {
        auto* item = qobject_cast<QQuickItem*>(findObject(window, name));
        QVERIFY2(item, name);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                          item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
    };
    const auto savedChoice = []() {
        AppSettings saved;
        return JsonSettingsHandler::loadAppSettings(saved) && saved.showClients();
    };

    //Servers first, then the switch swaps the page and the favorites
    QTRY_COMPARE(count("instanceGrid"), 2);
    QTRY_COMPARE(count("favoritesList"), 2);
    QCOMPARE(findObject(window, "newInstanceButton")->property("text").toString(), QString("New Server"));
    capture(*window, "home-servers");
    QTest::qWait(50); //Layout polish
    click("modeClients");
    QTRY_COMPARE(count("instanceGrid"), 3);
    QTRY_COMPARE(count("favoritesList"), 1);
    QCOMPARE(findObject(window, "newInstanceButton")->property("text").toString(), QString("New Client"));
    QVERIFY(savedChoice());
    QTest::qWait(400);
    capture(*window, "home-clients");

    //A client opens its own page and turns up under Recent
    QVERIFY(QMetaObject::invokeMethod(sideBar, "openInstance", Q_ARG(QVariant, QVariant::fromValue(added[1]))));
    QCOMPARE(sideBar->property("_activeInstance").value<Client*>(), added[1]);
    QCOMPARE(sideBar->property("_recentInstance").value<Client*>(), added[1]);
    QVERIFY(findObject(window, "clientInfoTab"));
    capture(*window, "client-page-preparing");

    //Unsaved edits on that page are asked about before switching
    auto* name = findObject(window, "clientName");
    QVERIFY(name);
    name->setProperty("text", "Renamed");
    auto* prompt = findObject(window, "unsavedChangesPopup");
    if(!prompt) prompt = window->findChild<QObject*>("unsavedChangesPopup");
    QVERIFY(prompt);
    click("modeServers");
    QTRY_VERIFY(prompt->property("opened").toBool());
    QVERIFY(savedChoice());
    QMetaObject::invokeMethod(prompt->findChild<QObject*>("unsavedCancelButton"), "click");
    QTRY_VERIFY(!prompt->property("visible").toBool());
    QVERIFY(settings.showClients());
    QCOMPARE(name->property("text").toString(), QString("Renamed"));
    click("modeServers");
    QTRY_VERIFY(prompt->property("opened").toBool());
    QMetaObject::invokeMethod(prompt->findChild<QObject*>("unsavedDiscardButton"), "click");
    QTRY_COMPARE(count("instanceGrid"), 2);
    QVERIFY(!savedChoice());
    QTRY_VERIFY(!prompt->property("visible").toBool());
    QVERIFY(!sideBar->property("_recentInstance").value<QObject*>());

    //Saving the choice leaves edits on the settings page alone
    QVERIFY(QMetaObject::invokeMethod(sideBar, "openPage", Q_ARG(QVariant, "../pages/SettingsPage.qml")));
    auto* limit = findObject(window, "settingsConsoleLimit");
    QVERIFY(limit);
    limit->setProperty("text", "4321");
    QVERIFY(SettingsManager::instance().saveShowClients(true));
    QCOMPARE(limit->property("text").toString(), QString("4321"));
    QCOMPARE(settings.consoleLinesBufferLimit(), 1000);
    QMetaObject::invokeMethod(findObject(window, "discardButton"), "click");
    QVERIFY(SettingsManager::instance().saveShowClients(false));

    //The collapsed side bar keeps both, one above the other
    sideBar->setProperty("collapsed", true);
    QTest::qWait(400);
    auto* first = qobject_cast<QQuickItem*>(findObject(window, "modeServers"));
    auto* second = qobject_cast<QQuickItem*>(findObject(window, "modeClients"));
    QVERIFY(first && second);
    QVERIFY(second->y() > first->y());
    click("modeClients");
    QTRY_COMPARE(count("instanceGrid"), 3);
    QTest::qWait(400);
    capture(*window, "home-clients-collapsed");

    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
    bootstrapper.shutdown();
}
