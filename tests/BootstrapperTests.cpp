//---------------------------------------------------------------------------
// Filename: BootstrapperTests.cpp
// Author: Charles Bassani
// Description: Startup, startup failure and shutdown scenarios
//---------------------------------------------------------------------------

#include <QtTest>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxy>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSemaphore>
#include <atomic>

#include "src/core/Bootstrapper.h"
#include "src/core/SettingsManager.h"
#include "src/database/DatabaseManager.h"
#include "src/server/ServerManager.h"
#include "src/theme/ThemeManager.h"
#include "src/version/VersionManifestManager.h"

class BootstrapperTests : public QObject
{
    Q_OBJECT
private slots:
    void startup()
    {
        QTest::failOnWarning(QRegularExpression(".*(different thread|another thread|Cannot move|Cannot create children|QThread: Destroyed).*"));
        const QString scenario = qEnvironmentVariable("HOPPER_TEST_SCENARIO", "fresh");
        const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        // Each invocation owns a new UUID-named test directory. Never use user data.
        QVERIFY(!QFileInfo::exists(dataPath));
        QVERIFY(QDir().mkpath(dataPath));
        struct Cleanup
        {
            QString path;
            ~Cleanup() { QDir(path).removeRecursively(); }
        } cleanup{QFileInfo(dataPath).absoluteFilePath()};
        QDir dataDir(dataPath);

        if(scenario == "settings_failure")
            QVERIFY(dataDir.mkpath("settings/app_settings.json"));
        if(scenario == "database_failure")
            QVERIFY(dataDir.mkpath("database/hopper.db"));
        if(scenario == "populated")
        {
            QVERIFY(dataDir.mkpath("settings"));
            QVERIFY(dataDir.mkpath("servers/Test Server"));
            QFile settings(dataDir.filePath("settings/app_settings.json"));
            QVERIFY(settings.open(QIODevice::WriteOnly));
            settings.write(QJsonDocument(QJsonObject{
                {"active_theme", "missing-theme"}, {"servers_dir", dataDir.filePath("servers")},
                {"minimize_to_tray", false}, {"detach_server_on_close", false},
                {"launch_on_system_boot", false}, {"console_lines_buffer_limit", 500}
            }).toJson());
            settings.close();
            QFile metadata(dataDir.filePath("servers/Test Server/metadata.json"));
            QVERIFY(metadata.open(QIODevice::WriteOnly));
            metadata.write(R"({"server_name":"Test Server","version":"1.21","release_type":0,
                "release_time":"2024-06-13T00:00:00Z","flavor":0,"build":-1,"loader":"",
                "installer":"","created_at":"2024-06-13T00:00:00Z","java_binary":"java",
                "java_args":[],"java_xms":1024,"java_xmx":2048,"favorited":false})");
            metadata.close();
            QVERIFY(dataDir.mkpath("database"));
            {
                auto db = QSqlDatabase::addDatabase("QSQLITE", "fixture");
                db.setDatabaseName(dataDir.filePath("database/hopper.db"));
                QVERIFY(db.open());
                QSqlQuery query(db);
                QVERIFY(query.exec("CREATE TABLE versions (version_id INTEGER PRIMARY KEY, version TEXT, flavor INT, release_type INT, release_time TEXT, UNIQUE(version, flavor))"));
                QVERIFY(query.exec("INSERT INTO versions VALUES (1, '1.21', 0, 0, '2024-06-13T00:00:00Z')"));
            }
            QSqlDatabase::removeDatabase("fixture");
        }

        Bootstrapper bootstrapper;
        bootstrapper.registerQmlTypes();
        QSignalSpy finished(&bootstrapper, &Bootstrapper::finished);
        QSignalSpy failed(&bootstrapper, &Bootstrapper::failed);
        QSignalSpy progress(&bootstrapper, &Bootstrapper::progress);
        QQmlApplicationEngine engine;
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadFromModule("Hopper", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(!bootstrapper.ready());
        QVERIFY(!window->property("mainContent").value<QObject*>());
        QVERIFY(window->findChild<QObject*>("startupProgress"));

        // Hold a real initialization operation until the UI timer responds.
        // This proves boot is asynchronous without relying on disk speed.
        std::atomic_bool workerWaiting = false;
        QSemaphore resumeWorker;
        bool uiResponded = false;
        bool initializedOnWorker = false;
        const auto loadingConnection = QObject::connect(
            SettingsManager::instance().appSettings(), &AppSettings::activeThemeChanged,
            &bootstrapper, [&]() {
                if(workerWaiting.exchange(true)) return;
                initializedOnWorker = QThread::currentThread() != qApp->thread();
                resumeWorker.tryAcquire(1, 2000);
            }, Qt::DirectConnection);
        QTimer uiHeartbeat;
        QObject::connect(&uiHeartbeat, &QTimer::timeout, &bootstrapper, [&]() {
            if(!workerWaiting || uiResponded) return;
            uiResponded = !bootstrapper.ready();
            const QString screenshots = qEnvironmentVariable("HOPPER_TEST_SCREENSHOT_DIR");
            if(!screenshots.isEmpty())
                window->grabWindow().save(QDir(screenshots).filePath("loading.png"));
            resumeWorker.release();
        });
        if(scenario != "shutdown") uiHeartbeat.start(10);
        struct JoinStartup
        {
            Bootstrapper& bootstrapper;
            ~JoinStartup() { bootstrapper.shutdown(); }
        } joinStartup{bootstrapper};

        if(scenario == "shutdown")
        {
            bootstrapper.boot();
            QTRY_VERIFY_WITH_TIMEOUT(workerWaiting.load(), 1000);
            resumeWorker.release();
            bootstrapper.shutdown();
            QCoreApplication::processEvents();
            QCOMPARE(finished.count(), 0);
            QVERIFY(!bootstrapper.ready());
        }
        else
        {
            QTRY_VERIFY_WITH_TIMEOUT(!finished.isEmpty() || !failed.isEmpty(), 10000);
            bootstrapper.boot(); // A second request must never restart initialization.
            if(scenario.endsWith("failure"))
            {
                QCOMPARE(failed.count(), 1);
                QCOMPARE(finished.count(), 0);
                QVERIFY(!bootstrapper.ready());
                QVERIFY(!bootstrapper.errorText().isEmpty());
                QVERIFY(!window->property("mainContent").value<QObject*>());
            }
            else
            {
                QCOMPARE(finished.count(), 1);
                QCOMPARE(failed.count(), 0);
                QCOMPARE(bootstrapper.percentage(), 100);
                QTRY_VERIFY_WITH_TIMEOUT(window->property("mainContent").value<QObject*>(), 10000);
                QVERIFY(window->property("sideBar").value<QObject*>());
                QVERIFY(uiResponded);
                QVERIFY(initializedOnWorker);
                QCOMPARE(SettingsManager::instance().appSettings()->activeTheme(), QString("default"));
                QCOMPARE(ServerManager::instance().totalServers(), scenario == "populated" ? 1 : 0);
                if(scenario == "populated")
                {
                    auto model = ServerManager::instance().serverListModel();
                    auto server = model->data(model->index(0), GameInstanceListModel::MODEL_DATA_ROLE).value<Server*>();
                    QVERIFY(server);
                    QCOMPARE(server->thread(), QThread::currentThread());
                    QCOMPARE(server->status(), Server::BROKEN);
                    auto versionsModel = VersionManifestManager::instance().property("versionListModel").value<VersionListModel*>();
                    QVERIFY(versionsModel);
                    QCOMPARE(versionsModel->rowCount(), 1);
                    QList<VersionInfo> versions;
                    QVERIFY(DatabaseManager::instance().getVersionList(versions, FlavorInfo::VANILLA));
                    QCOMPARE(versions.size(), 1);
                }
                int previous = -1;
                for(const auto& update : progress)
                {
                    QVERIFY(update.first().toInt() >= previous);
                    previous = update.first().toInt();
                }
            }
        }

        bootstrapper.shutdown();
        QObject::disconnect(loadingConnection);
        const QList<QObject*> managers = {&SettingsManager::instance(), &ThemeManager::instance(),
            &ServerManager::instance(), &VersionManifestManager::instance(), &DatabaseManager::instance()};
        for(QObject* manager : managers)
        {
            QCOMPARE(manager->thread(), QThread::currentThread());
            for(QObject* child : manager->findChildren<QObject*>())
                QCOMPARE(child->thread(), QThread::currentThread());
        }
        QCOMPARE(warnings.count(), 0);
    }
};

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    app.setOrganizationName("HopperBootstrapTests");
    app.setApplicationName(QUuid::createUuid().toString(QUuid::WithoutBraces));
    // Exercise local startup while manifest requests cannot reach the internet.
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
    BootstrapperTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "BootstrapperTests.moc"
