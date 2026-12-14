#include <QtTest>
#include <QApplication>
#include <QIcon>
#include <QMenu>
#include <QQmlEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QSystemTrayIcon>
#include <QTemporaryDir>
#include <QJsonDocument>
#include <QJsonObject>
#include "src/core/Bootstrapper.h"
#include "src/core/DesktopSettingsHandler.h"
#include "src/core/SettingsManager.h"
#include "src/core/JsonSettingsHandler.h"
#include "src/network/NetworkAccessManager.h"
#include "src/server/ServerManager.h"
#include "src/theme/ThemeManager.h"
#include "src/theme/JsonThemeHandler.h"

class SettingsTests : public QObject
{
    Q_OBJECT
private slots:
    void consoleBuffer()
    {
        ConsoleBufferHandler buffer;
        buffer.setLimit(2);
        buffer.append("one\ntwo\nthree\n");
        QCOMPARE(buffer.text(), "two\nthree\n");
        buffer.append("four");
        QCOMPARE(buffer.text(), "three\nfour");
        buffer.setLimit(1);
        QCOMPARE(buffer.text(), "four");
        ConsoleBufferHandler blank;
        blank.append("\n\n");
        QCOMPARE(blank.text(), "\n\n");
        ConsoleBufferHandler utf8;
        const auto bytes = QString::fromUtf8("café").toUtf8();
        utf8.append(bytes.first(bytes.size() - 1));
        utf8.append(bytes.last(1));
        QCOMPARE(utf8.text(), QString::fromUtf8("café"));
    }

    void detachedProcessSurvivesParent()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QProcess probe;
        probe.start(QCoreApplication::applicationFilePath(), {"--detach-probe", directory.path()});
        QVERIFY(probe.waitForFinished(5000));
        QCOMPARE(probe.exitCode(), 0);
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(directory.filePath("survived")), 5000);
    }

    void launchArgumentsAndStop()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Server server;
        server.setStatus(Server::CRASHED); // Retry must be possible after a failed launch.
        server.setServerDir(QDir(directory.path()));
        QVERIFY(QFile(directory.filePath("server.jar")).open(QIODevice::WriteOnly));
        server.setJavaBinary(QCoreApplication::applicationFilePath());
        server.setJavaXms(512);
        server.setJavaXmx(2048);
        server.setJavaArgs({"", "-Dlabel=two words", "   ", ""});
        ServerProcessHandler handler(server);
        handler.start();
        QTRY_VERIFY(QFileInfo::exists(directory.filePath("ready")));
        QFile arguments(directory.filePath("arguments.json"));
        QVERIFY(arguments.open(QIODevice::ReadOnly));
        const auto actual = QJsonDocument::fromJson(arguments.readAll()).array();
        QCOMPARE(actual, QJsonArray({"-Xms512M", "-Xmx2048M", "-Dlabel=two words", "-jar", "server.jar", "nogui"}));
        handler.stop();
        QTRY_COMPARE(server.status(), Server::STOPPED);
    }

    void failedLaunchReportsDiagnostics()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Server server;
        server.setStatus(Server::STOPPED);
        server.setServerDir(QDir(directory.path()));
        QVERIFY(QFile(directory.filePath("server.jar")).open(QIODevice::WriteOnly));
        server.setJavaBinary(QCoreApplication::applicationFilePath());
        server.setJavaXms(512);
        server.setJavaXmx(1024);
        server.setJavaArgs({"--fail-startup"});
        ServerProcessHandler handler(server);
        QSignalSpy crashed(&handler, &ServerProcessHandler::serverCrashed);
        QSignalSpy stopped(&handler, &ServerProcessHandler::serverStopped);
        QByteArray errors;
        connect(&handler, &ServerProcessHandler::stdErrReady, this,
                [&errors](const QByteArray& data) { errors += data; });
        handler.start();
        QTRY_COMPARE(crashed.count(), 1);
        QCOMPARE(stopped.count(), 0);
        QCOMPARE(server.status(), Server::CRASHED);
        QVERIFY(errors.contains("Test startup failure"));
        QVERIFY(errors.contains("code 7"));
    }

    void settingsPage()
    {
        Bootstrapper bootstrapper;
        bootstrapper.registerQmlTypes();
        auto& manager = SettingsManager::instance();
        QVERIFY(manager.init());
        QVERIFY(ThemeManager::instance().init());
        const auto dataPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        manager.appSettings()->setServersDir(dataPath + "/servers");
        QVERIFY(manager.saveAppSettings());
        ServerManager::instance().init();
        NetworkAccessManager::instance().init();

        QQmlEngine engine;
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        QQmlComponent component(&engine, QUrl("qrc:/qt/qml/Hopper/qml/pages/SettingsPage.qml"));
        QScopedPointer<QObject> page(component.create());
        QVERIFY2(page, qPrintable(component.errorString()));
        QQuickWindow window;
        window.resize(780, 680);
        auto* item = qobject_cast<QQuickItem*>(page.data());
        QVERIFY(item);
        item->setParentItem(window.contentItem());
        item->setSize(window.size());
        window.show();
        QTest::qWait(100);

        auto* appTab = page->findChild<QObject*>("appSettingsTab");
        auto* defaultsTab = page->findChild<QObject*>("defaultsSettingsTab");
        auto* networkTab = page->findChild<QObject*>("networkSettingsTab");
        auto* tabs = page->findChild<QObject*>("settingsTabs");
        auto* concurrency = page->findChild<QObject*>("settingsConcurrency");
        auto* limit = page->findChild<QObject*>("settingsConsoleLimit");
        QVERIFY(appTab && defaultsTab && networkTab && tabs && concurrency && limit);
        QVERIFY(!appTab->property("dirty").toBool());
        QVERIFY(!defaultsTab->property("dirty").toBool());
        QVERIFY(!networkTab->property("dirty").toBool());

        // Tab navigation retains drafts and doesn't apply them prematurely.
        concurrency->setProperty("text", "3");
        QVERIFY(networkTab->property("dirty").toBool());
        tabs->setProperty("currentIndex", 2);
        tabs->setProperty("currentIndex", 0);
        QCOMPARE(concurrency->property("text").toString(), "3");
        QCOMPARE(NetworkAccessManager::instance().concurrentOperations(), 6u);
        QVERIFY(QMetaObject::invokeMethod(networkTab, "saveRequested"));
        QCOMPARE(NetworkAccessManager::instance().concurrentOperations(), 3u);
        NetworkSettings loaded;
        QVERIFY(JsonSettingsHandler::loadNetworkSettings(loaded));
        QCOMPARE(loaded.concurrentOperations(), 3);
        QVERIFY(!networkTab->property("dirty").toBool());

        concurrency->setProperty("text", "0");
        QVERIFY(!networkTab->property("valid").toBool());
        manager.networkSettings()->setConcurrentOperations(0);
        QCOMPARE(manager.networkSettings()->concurrentOperations(), 3);
        QVERIFY(QMetaObject::invokeMethod(networkTab, "revertRequested"));
        QCOMPARE(concurrency->property("text").toString(), "3");

        // Failed persistence rolls back runtime values and keeps the draft to retry.
        const QString file = JsonSettingsHandler::settingsFilePath("network_settings");
        QVERIFY(QFile::rename(file, file + ".backup"));
        QVERIFY(QDir().mkpath(file));
        concurrency->setProperty("text", "4");
        QVERIFY(QMetaObject::invokeMethod(networkTab, "saveRequested"));
        QVERIFY(networkTab->property("saveFailed").toBool());
        QCOMPARE(manager.networkSettings()->concurrentOperations(), 3);
        QCOMPARE(concurrency->property("text").toString(), "4");
        QVERIFY(QDir().rmdir(file));
        QVERIFY(QFile::rename(file + ".backup", file));
        QVERIFY(QMetaObject::invokeMethod(networkTab, "saveRequested"));
        QVERIFY(!networkTab->property("saveFailed").toBool());
        QCOMPARE(NetworkAccessManager::instance().concurrentOperations(), 4u);

        QSignalSpy resets(ServerManager::instance().serverListModel(), &QAbstractItemModel::modelReset);
        limit->setProperty("text", "250");
        QVERIFY(QMetaObject::invokeMethod(appTab, "saveRequested"));
        QCOMPARE(manager.appSettings()->consoleLinesBufferLimit(), 250);
        QCOMPARE(resets.count(), 0);
        AppSettings appLoaded;
        QVERIFY(JsonSettingsHandler::loadAppSettings(appLoaded));
        QCOMPARE(appLoaded.consoleLinesBufferLimit(), 250);

        Theme alternate;
        QVERIFY(JsonThemeHandler::loadTheme(alternate, "default"));
        alternate.name = "alternate";
        QVERIFY(JsonThemeHandler::saveTheme(alternate));
        ThemeManager::instance().refreshThemes();
        auto* theme = page->findChild<QObject*>("settingsTheme");
        theme->setProperty("currentIndex", ThemeManager::instance().themes().indexOf("alternate"));
        QVERIFY(QMetaObject::invokeMethod(appTab, "saveRequested"));
        QCOMPARE(ThemeManager::instance().themeName(), "alternate");
        QVERIFY(JsonSettingsHandler::loadAppSettings(appLoaded));
        QCOMPARE(appLoaded.activeTheme(), "alternate");
        QCOMPARE(resets.count(), 0);

        auto* minimum = page->findChild<QObject*>("settingsMinRam");
        auto* maximum = page->findChild<QObject*>("settingsMaxRam");
        minimum->setProperty("text", "2048");
        maximum->setProperty("text", "2048");
        QVERIFY(defaultsTab->property("valid").toBool());
        QVERIFY(QMetaObject::invokeMethod(defaultsTab, "saveRequested"));
        QCOMPARE(manager.defaultsSettings()->javaXms(), 2048);
        maximum->setProperty("text", "1024");
        QVERIFY(!defaultsTab->property("valid").toBool());

        const QString screenshots = qEnvironmentVariable("HOPPER_TEST_SCREENSHOT_DIR");
        if(!screenshots.isEmpty()) {
            QTest::qWait(100);
            QVERIFY(window.grabWindow().save(screenshots + "/settings-app.png"));
            tabs->setProperty("currentIndex", 2);
            QTest::qWait(100);
            QVERIFY(window.grabWindow().save(screenshots + "/settings-network.png"));
        }
        for(const auto& emission : warnings)
            for(const auto& warning : qvariant_cast<QList<QQmlError>>(emission.first()))
                QFAIL(qPrintable(warning.toString()));

        // Exercise the real QML click -> manager -> process path, including
        // synchronous button binding changes during the start signal.
        const QDir fixture(manager.appSettings()->serversDir() + "/ButtonFixture");
        QVERIFY(QDir().mkpath(fixture.path()));
        const QString realJar = qEnvironmentVariable("HOPPER_TEST_SERVER_JAR");
        const QString javaBinary = qEnvironmentVariable("HOPPER_TEST_JAVA_BINARY");
        if(!realJar.isEmpty()) {
            QVERIFY(!javaBinary.isEmpty());
            QVERIFY(QFile::copy(realJar, fixture.filePath("server.jar")));
            QFile eula(fixture.filePath("eula.txt"));
            QVERIFY(eula.open(QIODevice::WriteOnly));
            eula.write("eula=true\n");
            eula.close();
            QFile properties(fixture.filePath("server.properties"));
            QVERIFY(properties.open(QIODevice::WriteOnly));
            properties.write("server-ip=127.0.0.1\nserver-port=0\nlevel-name=world\nview-distance=2\nsimulation-distance=2\n");
            properties.close();
        }
        else QVERIFY(QFile(fixture.filePath("server.jar")).open(QIODevice::WriteOnly)); // Launch target placeholder.
        QFile metadata(fixture.filePath("metadata.json"));
        QVERIFY(metadata.open(QIODevice::WriteOnly));
        metadata.write(QJsonDocument(QJsonObject{
            {"server_name", "ButtonFixture"}, {"version", "test"}, {"release_type", 0},
            {"release_time", ""}, {"flavor", 0}, {"build", -1}, {"loader", ""},
            {"installer", ""}, {"created_at", ""}, {"java_binary", realJar.isEmpty() ? QCoreApplication::applicationFilePath() : javaBinary},
            {"java_args", realJar.isEmpty() ? QJsonArray{"--wait-for-stop"} : QJsonArray{""}}, {"java_xms", 512},
            {"java_xmx", 2048}, {"favorited", false}
        }).toJson());
        metadata.close();
        auto& servers = ServerManager::instance();
        servers.reset();
        auto* model = servers.serverListModel();
        QCOMPARE(model->rowCount(), 1);
        auto* server = model->data(model->index(0, 0), model->roleNames().key("modelData")).value<Server*>();
        QVERIFY(server);
        server->setStatus(Server::STOPPED);

        // General-tab backend actions validate input, update metadata/icons,
        // and enforce typed-name confirmation for destructive operations.
        QVERIFY(!servers.renameServer(server->id(), ""));
        QVERIFY(servers.renameServer(server->id(), "Renamed Fixture"));
        QCOMPARE(server->name(), "Renamed Fixture");
        QVERIFY(model->containsName("renamed fixture"));
        QVERIFY(!model->containsName("ButtonFixture"));
        QFile savedMetadata(fixture.filePath("metadata.json"));
        QVERIFY(savedMetadata.open(QIODevice::ReadOnly));
        QCOMPARE(QJsonDocument::fromJson(savedMetadata.readAll()).object().value("server_name").toString(),
                 "Renamed Fixture");
        savedMetadata.close();

        if(!QFileInfo::exists(fixture.filePath("server.properties")))
        {
            QFile properties(fixture.filePath("server.properties"));
            QVERIFY(properties.open(QIODevice::WriteOnly));
            properties.write("server-port=25565\nlevel-name=world\n");
        }

        QImage replacementIcon(96, 48, QImage::Format_RGB32);
        replacementIcon.fill(QColor("#7d5cff"));
        const QString replacementPath = fixture.filePath("replacement.jpg");
        QVERIFY(replacementIcon.save(replacementPath));
        QVERIFY(servers.changeServerIcon(server->id(), QUrl::fromLocalFile(replacementPath)));
        QCOMPARE(QImage(fixture.filePath("server-icon.png")).size(), QSize(64, 64));
        QCOMPARE(QImage(fixture.filePath("icon.png")).size(), QSize(48, 48));

        const QDir world(fixture.filePath("world"));
        QVERIFY(QDir().mkpath(world.path()));
        QFile worldData(world.filePath("level.dat"));
        QVERIFY(worldData.open(QIODevice::WriteOnly));
        worldData.write("fixture");
        worldData.close();
        QVERIFY(!servers.resetWorld(server->id(), "wrong name"));
        QVERIFY(world.exists());
        QVERIFY(servers.resetWorld(server->id(), "Renamed Fixture"));
        QVERIFY(!world.exists());

        engine.rootContext()->setContextProperty("buttonTestServer", server);
        QQmlComponent buttonComponent(&engine);
        buttonComponent.setData(R"(
            import QtQuick
            import Hopper 1.0
            StartStopButton {
                width: 64; height: 64
                startable: buttonTestServer.status === Server.STOPPED
                stoppable: buttonTestServer.status === Server.STARTING || buttonTestServer.status === Server.RUNNING
                onStart: ServerManager.startServer(buttonTestServer.id)
                onStop: ServerManager.stopServer(buttonTestServer.id)
            }
        )", QUrl());
        QScopedPointer<QObject> button(buttonComponent.create());
        QVERIFY2(button, qPrintable(buttonComponent.errorString()));
        item->setVisible(false);
        qobject_cast<QQuickItem*>(button.data())->setParentItem(window.contentItem());
        QSignalSpy starts(button.data(), SIGNAL(start()));
        QSignalSpy stops(button.data(), SIGNAL(stop()));
        QTest::qWait(50);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, QPoint(32, 32));
        QCOMPARE(starts.count(), 1);
        QCOMPARE(stops.count(), 0);
        QCOMPARE(servers.activeServers(), 1);
        QTRY_VERIFY_WITH_TIMEOUT(server->status() == Server::RUNNING || server->status() == Server::CRASHED, 60000);
        QVERIFY2(server->status() == Server::RUNNING, qPrintable(servers.consoleText(server->id())));
        QVERIFY(servers.consoleText(server->id()).contains("Done ("));
        QElapsedTimer clickTime;
        clickTime.start();
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, QPoint(32, 32));
        QVERIFY(clickTime.elapsed() < 500);
        QCOMPARE(stops.count(), 1);
        QTRY_COMPARE_WITH_TIMEOUT(server->status(), Server::STOPPED, 35000);
        QCOMPARE(servers.activeServers(), 0);
        button.reset();
        QVERIFY(!servers.deleteServer(server->id(), "wrong name"));
        QVERIFY(fixture.exists());
        QVERIFY(servers.deleteServer(server->id(), "Renamed Fixture"));
        QVERIFY(!fixture.exists());
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }

    void hopperIconsAndTray()
    {
        const QIcon pngIcon(QStringLiteral(":/qt/qml/Hopper/rsc/icons/hopper.png"));
        QVERIFY(!pngIcon.isNull());
        QVERIFY(!pngIcon.pixmap(64, 64).isNull());

        const QIcon svgIcon(QStringLiteral(":/qt/qml/Hopper/rsc/icons/hopper.svg"));
        QVERIFY(!svgIcon.isNull());

        QWindow window;
        DesktopSettingsHandler handler(nullptr);
        handler.attachWindow(&window);

        auto* tray = handler.findChild<QSystemTrayIcon*>();
        QVERIFY(tray);
        QVERIFY(!tray->icon().isNull());
        QVERIFY(!tray->icon().pixmap(32, 32).isNull());
        QCOMPARE(tray->toolTip(), QStringLiteral("Hopper Server Manager"));
        QVERIFY(tray->contextMenu());
        const auto actions = tray->contextMenu()->actions();
        QVERIFY(actions.size() >= 2);
        QCOMPARE(actions.first()->text(), QStringLiteral("Open Hopper"));
        QCOMPARE(actions.last()->text(), QStringLiteral("Quit Hopper"));
    }
};

int main(int argc, char** argv)
{
    // A harmless stand-in for Java, used only by the detached lifetime test.
    if(argc > 1 && QByteArray(argv[1]).startsWith("-Xms")) {
        QCoreApplication app(argc, argv);
        if(app.arguments().contains("--wait-for-stop")) {
            QTextStream output(stdout);
            output << "Done (0.1s)! For help, type \"help\"\n" << Qt::flush;
            QTextStream input(stdin);
            while(!input.atEnd()) {
                if(input.readLine() == "stop") { QThread::msleep(750); return 0; }
            }
            return 1;
        }
        if(app.arguments().contains("--fail-startup")) {
            QFile error;
            error.open(stderr, QIODevice::WriteOnly);
            error.write("Test startup failure\n");
            error.flush();
            return 7;
        }
        QFile arguments("arguments.json");
        arguments.open(QIODevice::WriteOnly);
        arguments.write(QJsonDocument(QJsonArray::fromStringList(app.arguments().mid(1))).toJson());
        arguments.close();
        QFile ready("ready"); ready.open(QIODevice::WriteOnly); ready.close();
        QThread::msleep(1000);
        QFile survived("survived"); survived.open(QIODevice::WriteOnly); survived.close();
        return 0;
    }
    if(argc > 2 && QByteArray(argv[1]) == "--detach-probe") {
        QCoreApplication app(argc, argv);
        Server server;
        server.setStatus(Server::STOPPED);
        server.setServerDir(QDir(QString::fromLocal8Bit(argv[2])));
        QFile(server.serverDir().filePath("server.jar")).open(QIODevice::WriteOnly); // Launch target placeholder.
        server.setJavaBinary(app.applicationFilePath());
        ServerProcessHandler handler(server);
        handler.start();
        QElapsedTimer timer; timer.start();
        while(!QFileInfo::exists(server.serverDir().filePath("ready")) && timer.elapsed() < 3000)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        handler.detachOnExit();
        return QFileInfo::exists(server.serverDir().filePath("ready")) ? 0 : 1;
    }
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    app.setOrganizationName("HopperSettingsTests");
    app.setApplicationName(QUuid::createUuid().toString(QUuid::WithoutBraces));
    SettingsTests tests;
    const int result = QTest::qExec(&tests, argc, argv);
    ServerManager::instance().shutdown();
    QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).removeRecursively();
    return result;
}

#include "SettingsTests.moc"
