//---------------------------------------------------------------------------
// Filename: SideBarTests.cpp
// Author: Charles Bassani
// Description: Sidebar navigation, favorites and scrolling
//---------------------------------------------------------------------------

#include <QtTest>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlExpression>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QWheelEvent>
#include <QNetworkProxy>
#include <QStandardPaths>
#include <algorithm>

#include "src/core/Bootstrapper.h"
#include "src/core/SettingsManager.h"
#include "src/server/ServerManager.h"
#include "tests/support/QmlTestUtils.h"

class SideBarTests : public QObject
{
    Q_OBJECT
private slots:
    void navigationAndScrolling()
    {
        const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        QVERIFY(!QFileInfo::exists(dataPath));
        QVERIFY(QDir().mkpath(dataPath));
        struct Cleanup
        {
            QString path;
            ~Cleanup() { QDir(path).removeRecursively(); }
        } cleanup{dataPath};

        Bootstrapper bootstrapper;
        bootstrapper.registerQmlTypes();
        bootstrapper.boot();
        QTRY_VERIFY_WITH_TIMEOUT(bootstrapper.ready(), 10000);
        const bool initialFavorites = qEnvironmentVariable("HOPPER_SIDEBAR_SCENARIO") == "initial";
        auto model = ServerManager::instance().serverListModel();
        QImage icon(64, 64, QImage::Format_RGB32);
        icon.fill(QColor("#35b7ee"));
        QVERIFY(icon.save(QDir(dataPath).filePath("icon.png")));
        if(initialFavorites)
        {
            for(int i = 0; i < 2; ++i)
            {
                auto server = new Server(model);
                server->setName(i == 0 ? "Test Server" : "Test Server Iconless");
                server->setStatus(Server::BROKEN);
                server->setServerDir(QDir(dataPath));
                server->setHasIcon(i == 0);
                server->setFavorited(true);
                model->addServer(server);
            }
        }
        QQmlApplicationEngine engine;
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadFromModule("Hopper", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(window);
        if(!qEnvironmentVariable("HOPPER_TEST_SCREENSHOT_DIR").isEmpty())
        {
            window->hide();
            window->show();
        }
        QTRY_VERIFY(window->property("sideBar").value<QObject*>());
        auto sidebar = window->property("sideBar").value<QObject*>();
        QQmlContext* context = nullptr;
        for(auto child : sidebar->findChildren<QObject*>())
        {
            auto candidate = qmlContext(child);
            if(candidate && candidate->objectForName("homeButton"))
            {
                context = candidate;
                break;
            }
        }
        QVERIFY(context);
        const auto evaluate = [sidebar, context](const QString& code) {
            QQmlExpression expression(context, sidebar, code);
            const QVariant result = expression.evaluate();
            if(expression.hasError())
                QTest::qFail(qPrintable(expression.error().toString()), __FILE__, __LINE__);
            return result;
        };
        const auto click = [window, &evaluate](const QString& id) {
            auto item = qobject_cast<QQuickItem*>(evaluate(id).value<QObject*>());
            QVERIFY(item);
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
        };
        const auto snapshot = [window, &evaluate, initialFavorites](const QString& name, const QString& buttonExpression) {
            const QString directory = qEnvironmentVariable("HOPPER_TEST_SCREENSHOT_DIR");
            if(directory.isEmpty() && !initialFavorites) return;
            QTest::qWait(300);
            const QImage frame = window->grabWindow();
            QVERIFY(!frame.isNull());
            if(!directory.isEmpty()) QVERIFY(frame.save(QDir(directory).filePath(name + ".png")));
            auto button = qobject_cast<QQuickItem*>(evaluate(buttonExpression).value<QObject*>());
            QVERIFY(button);
            QQuickItem* serverIcon = nullptr;
            for(auto child : button->childItems())
                if(child->property("serverName").isValid()) serverIcon = child;
            QVERIFY(serverIcon);
            QVERIFY(serverIcon->width() > 0);
            QCOMPARE(serverIcon->width(), serverIcon->height());
            QVERIFY(serverIcon->x() >= 0);
            QVERIFY(serverIcon->x() + serverIcon->width() <= button->width());
            if(button->property("collapsed").toBool())
                QCOMPARE(serverIcon->x() + serverIcon->width() / 2, button->width() / 2);
            QObject* image = nullptr;
            for(auto child : serverIcon->findChildren<QObject*>())
                if(child->inherits("QQuickImage")) image = child;
            QVERIFY(image);
            QCOMPARE(image->property("status").toInt(), 1); // Image.Ready
            // Qt's software renderer does not support MultiEffect. The native
            // rendering test checks the pixels as well as loading and geometry.
            if(qEnvironmentVariable("QT_QUICK_BACKEND") == "rhi")
            {
                const QPointF center = serverIcon->mapToScene(
                    QPointF(serverIcon->width() / 2, serverIcon->height() / 2));
                const QPoint pixel(qRound(center.x() * frame.width() / window->width()),
                    qRound(center.y() * frame.height() / window->height()));
                QCOMPARE(frame.pixelColor(pixel), QColor("#35b7ee"));
            }
        };

        QTRY_VERIFY(evaluate("homeButton.checked").toBool());
        if(initialFavorites)
        {
            QTRY_COMPARE(evaluate("favoritedListView.count").toInt(), 2);
            snapshot("initial-favorites", "favoritedListView.itemAtIndex(0)");
            QCOMPARE(warnings.count(), 0);
            bootstrapper.shutdown();
            return;
        }
        QVERIFY(!evaluate("favoritesHeader.visible").toBool());
        QVERIFY(!evaluate("recentServerLoader.active").toBool());
        const double collapseY = evaluate("collapseButton.y").toDouble();
        click("settingsButton");
        QTRY_VERIFY(evaluate("settingsButton.checked").toBool());
        QVERIFY(!evaluate("homeButton.checked").toBool());

        // Leaving with unsaved edits asks first, and Cancel stays put.
        const auto dirty = [&evaluate]() { return evaluate("stackView.currentItem.edits.dirty").toBool(); };
        const auto answer = [window](const char* name) {
            auto button = findObject(window, name);
            QVERIFY(button);
            QMetaObject::invokeMethod(button, "click");
        };
        const auto edit = [window, &evaluate](const char* value) {
            auto field = evaluate("stackView.currentItem").value<QObject*>()->findChild<QObject*>("settingsConcurrency");
            QVERIFY(field);
            field->setProperty("text", value);
        };
        const auto asking = [&evaluate]() { return evaluate("unsavedChanges.opened").toBool(); };
        edit("9");
        QVERIFY(dirty());
        click("homeButton");
        QTRY_VERIFY(asking());
        if(!qEnvironmentVariable("HOPPER_TEST_SCREENSHOT_DIR").isEmpty())
            QVERIFY(window->grabWindow().save(qEnvironmentVariable("HOPPER_TEST_SCREENSHOT_DIR") + "/unsaved-changes.png"));
        answer("unsavedCancelButton");
        QTRY_VERIFY(!evaluate("unsavedChanges.visible").toBool());
        QVERIFY(evaluate("settingsButton.checked && !homeButton.checked").toBool());
        QVERIFY(dirty());

        // Closing the window asks too.
        window->close();
        QVERIFY(window->isVisible());
        QTRY_VERIFY(asking());
        answer("unsavedCancelButton");
        QTRY_VERIFY(!evaluate("unsavedChanges.visible").toBool());

        click("homeButton");
        QTRY_VERIFY(asking());
        answer("unsavedDiscardButton");
        QTRY_VERIFY(evaluate("homeButton.checked").toBool());
        QTRY_VERIFY(!evaluate("unsavedChanges.visible").toBool());
        QVERIFY(SettingsManager::instance().networkSettings()->concurrentOperations() != 9);

        click("settingsButton");
        edit("9");
        click("homeButton");
        QTRY_VERIFY(asking());
        answer("unsavedSaveButton");
        QTRY_VERIFY(evaluate("homeButton.checked").toBool());
        QTRY_VERIFY(!evaluate("unsavedChanges.visible").toBool());
        QCOMPARE(SettingsManager::instance().networkSettings()->concurrentOperations(), 9);

        evaluate("openPage('../pages/HomePage.qml')");
        QTRY_VERIFY(evaluate("homeButton.checked").toBool());

        QList<Server*> servers;
        for(int i = 0; i < 60; ++i)
        {
            auto server = new Server(model);
            server->setName(QString("Favorite %1").arg(i, 2, 10, QLatin1Char('0')));
            server->setStatus(Server::BROKEN);
            server->setServerDir(QDir(dataPath));
            server->setHasIcon(i % 2 != 0);
            server->setFavorited(true);
            model->addServer(server);
            servers.append(server);
        }
        QTRY_COMPARE(evaluate("favoritedListView.count").toInt(), 60);
        QTRY_VERIFY(evaluate("favoritesHeader.visible").toBool());
        QTRY_VERIFY(evaluate("favoritesScrollView.effectiveScrollBarWidth > 0").toBool());
        QVERIFY(evaluate("favoritedListView.contentHeight > favoritedListView.height").toBool());
        QVERIFY(evaluate("favoritedListView.clip && favoritesScrollView.clip").toBool());
        QTRY_COMPARE(evaluate("collapseButton.y").toDouble(), collapseY);
        auto list = qobject_cast<QQuickItem*>(evaluate("favoritedListView").value<QObject*>());
        QVERIFY(list);
        const QPointF wheelPosition = list->mapToScene(QPointF(list->width() / 2, list->height() / 2));
        QWheelEvent wheel(wheelPosition, window->mapToGlobal(wheelPosition.toPoint()),
            QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(window, &wheel);
        QTRY_VERIFY(evaluate("favoritedListView.contentY > 0").toBool());

        auto proxy = qobject_cast<QAbstractItemModel*>(evaluate("serverFilterModel").value<QObject*>());
        QVERIFY(proxy);
        auto last = proxy->data(proxy->index(59, 0), ServerListModel::MODEL_DATA_ROLE).value<Server*>();
        QVERIFY(last);
        QVERIFY(evaluate("favoritedListView.itemAtIndex(59) === null").toBool());
        QVERIFY(QMetaObject::invokeMethod(sidebar, "openServerDashboard", Q_ARG(QVariant, QVariant::fromValue(last))));
        QTRY_COMPARE(sidebar->property("_activeServer").value<Server*>(), last);
        QVERIFY(!evaluate("homeButton.checked || settingsButton.checked").toBool());
        evaluate("favoritedListView.positionViewAtEnd()");
        QTRY_VERIFY(evaluate("favoritedListView.itemAtIndex(59) !== null && favoritedListView.itemAtIndex(59).checked").toBool());
        QVERIFY(evaluate("favoritedListView.contentY > 0").toBool());
        snapshot("favorites-expanded", "favoritedListView.itemAtIndex(59)");

        // Selection survives destruction and recreation of an off-screen delegate.
        evaluate("favoritedListView.positionViewAtBeginning()");
        QTRY_VERIFY(evaluate("favoritedListView.itemAtIndex(59) === null").toBool());
        evaluate("favoritedListView.positionViewAtEnd()");
        QTRY_VERIFY(evaluate("favoritedListView.itemAtIndex(59) !== null && favoritedListView.itemAtIndex(59).checked").toBool());

        auto favoritesHeader = qobject_cast<QQuickItem*>(evaluate("favoritesHeader").value<QObject*>());
        QVERIFY(favoritesHeader);
        QList<qreal> sectionPositions;
        const auto positionConnection = connect(favoritesHeader, &QQuickItem::yChanged, this,
            [&]() { sectionPositions.append(favoritesHeader->y()); });
        const qreal closedY = favoritesHeader->y();
        last->setFavorited(false);
        QTRY_VERIFY(evaluate("recentServerLoader.active && recentServerLoader.item.checked").toBool());
        QCOMPARE(sidebar->property("_recentServer").value<Server*>(), last);
        QTRY_COMPARE(evaluate("recentSection.reveal").toDouble(), 1.0);
        QTRY_VERIFY(favoritesHeader->y() > closedY);
        const qreal openY = favoritesHeader->y();
        QVERIFY(std::any_of(sectionPositions.begin(), sectionPositions.end(),
            [=](qreal y) { return y > closedY && y < openY; }));
        QCOMPARE(evaluate("recentServerLoader.item.height").toDouble(),
            evaluate("recentServerLoader.item.implicitHeight").toDouble());
        snapshot("recent-expanded", "recentServerLoader.item");
        sectionPositions.clear();
        last->setFavorited(true);
        QTRY_VERIFY(!evaluate("recentServerLoader.active").toBool());
        QTRY_COMPARE(favoritesHeader->y(), closedY);
        QVERIFY(std::any_of(sectionPositions.begin(), sectionPositions.end(),
            [=](qreal y) { return y > closedY && y < openY; }));
        disconnect(positionConnection);
        evaluate("favoritedListView.positionViewAtEnd()");
        QTRY_VERIFY(evaluate("favoritedListView.itemAtIndex(59) !== null && favoritedListView.itemAtIndex(59).checked").toBool());

        click("collapseButton");
        QTRY_VERIFY(sidebar->property("collapsed").toBool());
        QTRY_VERIFY(evaluate("favoritedListView.width < 75").toBool());
        QVERIFY(evaluate("favoritedListView.itemAtIndex(59).width > 0").toBool());
        QTRY_COMPARE(evaluate("favoritedListView.itemAtIndex(59).width").toDouble(),
            evaluate("homeButton.width").toDouble());
        snapshot("favorites-collapsed", "favoritedListView.itemAtIndex(59)");
        click("homeButton");
        QTRY_VERIFY(evaluate("homeButton.checked").toBool());
        QVERIFY(!evaluate("iconTransition.active").toBool());
        QVERIFY(!evaluate("favoritedListView.itemAtIndex(59).checked").toBool());

        for(auto server : servers) server->setFavorited(false);
        QTRY_COMPARE(evaluate("favoritedListView.count").toInt(), 0);
        QTRY_VERIFY(!evaluate("favoritesHeader.visible").toBool());
        QTRY_VERIFY(evaluate("recentServerLoader.active && !recentServerLoader.item.checked").toBool());
        QTRY_COMPARE(evaluate("recentSection.reveal").toDouble(), 1.0);
        QTest::qWait(30); // Allow layout polish before clicking the revealed button.
        click("recentServerLoader.item");
        QTRY_COMPARE(sidebar->property("_activeServer").value<Server*>(), last);
        QVERIFY(evaluate("recentServerLoader.item.checked").toBool());
        QTRY_VERIFY(evaluate("iconTransition.active").toBool());
        QCOMPARE(evaluate("iconTransition.duration").toInt(), evaluate("ThemeManager.transitionTime * 2").toInt());
        QVERIFY(evaluate("stackView.currentItem.headerIconHidden").toBool());
        QCOMPARE(evaluate("stackView.currentItem.headerIcon.opacity").toDouble(), 0.0);
        QTRY_VERIFY(!evaluate("iconTransition.active").toBool());
        QVERIFY(!evaluate("stackView.currentItem.headerIconHidden").toBool());
        QCOMPARE(evaluate("stackView.currentItem.headerIcon.opacity").toDouble(), 1.0);
        evaluate("openServerDashboard(null)");
        QCOMPARE(sidebar->property("_activeServer").value<Server*>(), last);
        // Settings currently passes a QStringList to StyledCombo's model signal
        // Connections. Allow only those existing warnings; sidebar warnings fail.
        for(const auto& emission : warnings)
        {
            for(const auto& warning : qvariant_cast<QList<QQmlError>>(emission.first()))
            {
                const QString description = warning.description();
                const bool knownComboWarning = warning.url().path().endsWith("/StyledCombo.qml")
                    && (description == "Unable to assign QStringList to QObject*"
                        || description.startsWith("QML Connections: Detected function \"onModelReset\"")
                        || description.startsWith("QML Connections: Detected function \"onRowsInserted\"")
                        || description.startsWith("QML Connections: Detected function \"onRowsRemoved\"")
                        || description.startsWith("QML Connections: Detected function \"onLayoutChanged\""));
                QVERIFY2(knownComboWarning, qPrintable(warning.toString()));
            }
        }
        bootstrapper.shutdown();
    }
};

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    app.setOrganizationName("HopperSideBarTests");
    app.setApplicationName(QUuid::createUuid().toString(QUuid::WithoutBraces));
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
    SideBarTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "SideBarTests.moc"
