//---------------------------------------------------------------------------
// Filename: NetSecurityTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetSecurityTests.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxy>
#include <QSemaphore>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUuid>
#include <QtTest>

#include "src/core/AppSettings.h"
#include "src/core/JsonSettingsHandler.h"
#include "src/core/SecretStore.h"
#include "src/core/SettingsManager.h"
#include "src/network/UpnpDiscovery.h"
#include "src/network/UpnpHandler.h"
#include "src/network/UpnpHttp.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    struct BackendResetGuard
    {
        ~BackendResetGuard() { SecretStore::resetBackendForTesting(); }
    };

    struct TestSettingsDirGuard
    {
        QString dir;
        TestSettingsDirGuard()
            : dir(QFileInfo(JsonSettingsHandler::settingsFilePath("app_settings")).absolutePath())
        {
            QDir(dir).removeRecursively();
            QDir().mkpath(dir);
        }
        ~TestSettingsDirGuard()
        {
            SecretStore::resetBackendForTesting();
            QDir(dir).removeRecursively();
        }
    };

    void sf_installMemoryBackend(QHash<QString, QString>& arg_store, bool arg_available = true)
    {
        SecretStore::Backend backend;
        backend.isAvailable = [arg_available]() { return arg_available; };
        backend.read = [&arg_store, arg_available](const QString& arg_key, QString& arg_val, QString* argp_err)
        {
            if(!arg_available)
            {
                if(argp_err) *argp_err = QStringLiteral("Keychain unavailable");
                return false;
            }
            arg_val = arg_store.value(arg_key);
            return true;
        };
        backend.write = [&arg_store, arg_available](const QString& arg_key, const QString& arg_val, QString* argp_err)
        {
            if(!arg_available)
            {
                if(argp_err) *argp_err = QStringLiteral("Keychain unavailable");
                return false;
            }
            arg_store.insert(arg_key, arg_val);
            return true;
        };
        backend.remove = [&arg_store, arg_available](const QString& arg_key, QString* argp_err)
        {
            if(!arg_available)
            {
                if(argp_err) *argp_err = QStringLiteral("Keychain unavailable");
                return false;
            }
            arg_store.remove(arg_key);
            return true;
        };
        SecretStore::setBackendForTesting(std::move(backend));
    }
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void NetSecurityTests::settingsBackupOnCorrupt()
{
    TestSettingsDirGuard guard;
    QHash<QString, QString> store;
    sf_installMemoryBackend(store, true);

    const QString path = JsonSettingsHandler::settingsFilePath("app_settings");
    const QByteArray corrupt = "{broken \"curseforge_api_key\": \"precious-key\"";
    writeFile(path, corrupt);

    auto& manager = SettingsManager::instance();
    QSignalSpy recovered(&manager, &SettingsManager::settingsRecovered);
    QVERIFY(manager.init());
    QVERIFY(!manager.recoveryWarnings().isEmpty());
    QCOMPARE(recovered.count(), 1);

    const QStringList backups = QDir(guard.dir).entryList({"app_settings.json.*.corrupt.bak"}, QDir::Files);
    QCOMPARE(backups.size(), 1);
    QCOMPARE(readFile(QDir(guard.dir).filePath(backups.first())), corrupt);
    QCOMPARE(manager.appSettings()->activeTheme(), QStringLiteral("default"));

    //Missing required key also creates a backup before regenerating defaults
    writeFile(path, R"({"active_theme":"custom"})");
    QVERIFY(manager.init());
    QCOMPARE(QDir(guard.dir).entryList({"app_settings.json.*.corrupt.bak"}, QDir::Files).size(), 2);
}

void NetSecurityTests::secretStoreAndMigration()
{
    TestSettingsDirGuard guard;
    QHash<QString, QString> store;
    sf_installMemoryBackend(store, true);

    const QString path = JsonSettingsHandler::settingsFilePath("app_settings");
    writeFile(path, QJsonDocument(QJsonObject{
        {"active_theme", "default"},
        {"servers_dir", guard.dir},
        {"minimize_to_tray", false},
        {"detach_server_on_close", false},
        {"launch_on_system_boot", false},
        {"console_lines_buffer_limit", 500},
        {"curseforge_api_key", "legacy-cf-secret"}
    }).toJson());

    AppSettings loaded;
    QVERIFY(JsonSettingsHandler::loadAppSettings(loaded));
    QCOMPARE(loaded.curseForgeApiKey(), QStringLiteral("legacy-cf-secret"));
    QCOMPARE(store.value("curseforge_api_key"), QStringLiteral("legacy-cf-secret"));
    const QByteArray migratedDisk = readFile(path);
    QVERIFY(!migratedDisk.contains("curseforge_api_key"));
    QVERIFY(!migratedDisk.contains("legacy-cf-secret"));

    //Saving a new secret persists only to SecretStore, never to app_settings.json
    loaded.setCurseForgeApiKey("new-cf-secret");
    QVERIFY(JsonSettingsHandler::saveAppSettings(loaded));
    QCOMPARE(store.value("curseforge_api_key"), QStringLiteral("new-cf-secret"));
    const QByteArray savedDisk = readFile(path);
    QVERIFY(!savedDisk.contains("curseforge_api_key"));
    QVERIFY(!savedDisk.contains("new-cf-secret"));

    //When keychain is unavailable, saving a non-empty secret fails without plaintext fallback
    sf_installMemoryBackend(store, false);
    loaded.setCurseForgeApiKey("refused-plaintext-secret");
    QVERIFY(!JsonSettingsHandler::saveAppSettings(loaded));
    QVERIFY(!readFile(path).contains("refused-plaintext-secret"));

    //When keychain is unavailable, saving an empty secret still works (e.g. changing theme)
    loaded.setCurseForgeApiKey("");
    loaded.setActiveTheme("alternate");
    QVERIFY(JsonSettingsHandler::saveAppSettings(loaded));
    QVERIFY(!readFile(path).contains("curseforge_api_key"));

    //Failed migration leaves legacy entry on disk rather than losing the user's key
    writeFile(path, QJsonDocument(QJsonObject{
        {"active_theme", "default"},
        {"servers_dir", guard.dir},
        {"minimize_to_tray", false},
        {"detach_server_on_close", false},
        {"launch_on_system_boot", false},
        {"console_lines_buffer_limit", 500},
        {"curseforge_api_key", "keep-until-migrated"}
    }).toJson());
    AppSettings unmigrated;
    QVERIFY(JsonSettingsHandler::loadAppSettings(unmigrated));
    QCOMPARE(unmigrated.curseForgeApiKey(), QStringLiteral("keep-until-migrated"));
    QVERIFY(readFile(path).contains("keep-until-migrated"));

    //Exercise the native platform keychain when available (uses test-scoped unique key)
    SecretStore::resetBackendForTesting();
    if(SecretStore::isAvailable())
    {
        const QString uniqueKey = QStringLiteral("test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
        struct CredCleanup
        {
            QString key;
            ~CredCleanup() { SecretStore::removeSecret(key); }
        } cleanup{uniqueKey};

        QString error;
        QString value;
        QVERIFY2(SecretStore::writeSecret(uniqueKey, QStringLiteral("roundtrip-secret"), &error), qPrintable(error));
        QVERIFY2(SecretStore::readSecret(uniqueKey, value, &error), qPrintable(error));
        QCOMPARE(value, QStringLiteral("roundtrip-secret"));
        QVERIFY2(SecretStore::removeSecret(uniqueKey, &error), qPrintable(error));
        QVERIFY2(SecretStore::readSecret(uniqueKey, value, &error), qPrintable(error));
        QVERIFY(value.isEmpty());
    }
}

void NetSecurityTests::upnpUrlValidation()
{
    QVERIFY(UpnpDiscovery::isPrivateLanAddress(QHostAddress("10.0.0.1")));
    QVERIFY(UpnpDiscovery::isPrivateLanAddress(QHostAddress("172.16.0.1")));
    QVERIFY(UpnpDiscovery::isPrivateLanAddress(QHostAddress("172.31.255.254")));
    QVERIFY(UpnpDiscovery::isPrivateLanAddress(QHostAddress("192.168.1.1")));
    QVERIFY(UpnpDiscovery::isPrivateLanAddress(QHostAddress("169.254.10.20")));
    QVERIFY(UpnpDiscovery::isPrivateLanAddress(QHostAddress("::ffff:192.168.1.1")));

    QVERIFY(!UpnpDiscovery::isPrivateLanAddress(QHostAddress("8.8.8.8")));
    QVERIFY(!UpnpDiscovery::isPrivateLanAddress(QHostAddress("172.15.0.1")));
    QVERIFY(!UpnpDiscovery::isPrivateLanAddress(QHostAddress("172.32.0.1")));
    QVERIFY(!UpnpDiscovery::isPrivateLanAddress(QHostAddress("169.254.169.254")));
    QVERIFY(!UpnpDiscovery::isPrivateLanAddress(QHostAddress("127.0.0.1")));

    const QHostAddress router("192.168.1.1");
    QVERIFY(UpnpDiscovery::isValidUrl(QUrl("http://192.168.1.1:5000/desc.xml"), router));
    QVERIFY(!UpnpDiscovery::isValidUrl(QUrl("http://192.168.1.2:5000/desc.xml"), router));
    QVERIFY(!UpnpDiscovery::isValidUrl(QUrl("https://192.168.1.1:5000/desc.xml"), router));
    QVERIFY(!UpnpDiscovery::isValidUrl(QUrl("file:///etc/passwd"), router));
    QVERIFY(!UpnpDiscovery::isValidUrl(QUrl("http://example.com/desc.xml"), router));
    QVERIFY(!UpnpDiscovery::isValidUrl(QUrl("http://192.168.1.1@evil.com/desc.xml"), router));
    QVERIFY(!UpnpDiscovery::isValidUrl(QUrl("http://127.0.0.1:5000/desc.xml"), QHostAddress("127.0.0.1"), false));
    QVERIFY(UpnpDiscovery::isValidUrl(QUrl("http://127.0.0.1:5000/desc.xml"), QHostAddress("127.0.0.1"), true));

    const QByteArray validXml =
        "<root><device><serviceList><service>"
        "<serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>"
        "<controlURL>/ctl/IPConn</controlURL>"
        "</service></serviceList></device></root>";
    const auto services = UpnpDiscovery::parseServices(validXml, QUrl("http://192.168.1.1:5000/rootDesc.xml"),
                                                       router, "192.168.1.50");
    QCOMPARE(services.size(), 1);
    QCOMPARE(services.first().controlUrl, QUrl("http://192.168.1.1:5000/ctl/IPConn"));

    const QByteArray hijackBaseXml =
        "<root><URLBase>http://8.8.8.8:80/</URLBase><device><serviceList><service>"
        "<serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>"
        "<controlURL>/ctl/IPConn</controlURL>"
        "</service></serviceList></device></root>";
    QVERIFY(UpnpDiscovery::parseServices(hijackBaseXml, QUrl("http://192.168.1.1:5000/rootDesc.xml"),
                                         router, "192.168.1.50").isEmpty());

    const QByteArray hijackControlXml =
        "<root><device><serviceList><service>"
        "<serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>"
        "<controlURL>http://192.168.1.99/admin</controlURL>"
        "</service></serviceList></device></root>";
    QVERIFY(UpnpDiscovery::parseServices(hijackControlXml, QUrl("http://192.168.1.1:5000/rootDesc.xml"),
                                         router, "192.168.1.50").isEmpty());

    //UpnpHttp refuses redirects, https, and oversized replies
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    QVERIFY(!UpnpHttp::send(QUrl("https://192.168.1.1/desc.xml"), "GET").error.isEmpty());

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    bool sendBig = false;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&server, &sendBig]()
    {
        QTcpSocket* p_socket = server.nextPendingConnection();
        QObject::connect(p_socket, &QTcpSocket::readyRead, p_socket, [p_socket, &sendBig]()
        {
            if(!p_socket->readAll().contains("\r\n\r\n")) return;
            if(!sendBig)
            {
                p_socket->write("HTTP/1.1 302 Found\r\nLocation: http://127.0.0.1/other\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
            }
            else
            {
                const QByteArray big(UpnpHttp::MAX_RESPONSE_BYTES + 4096, 'Z');
                p_socket->write("HTTP/1.1 200 OK\r\nContent-Length: " + QByteArray::number(big.size())
                                + "\r\nConnection: close\r\n\r\n" + big);
            }
            p_socket->disconnectFromHost();
        });
        QObject::connect(p_socket, &QTcpSocket::disconnected, p_socket, &QObject::deleteLater);
    });

    const QUrl testUrl(QStringLiteral("http://127.0.0.1:%1/desc.xml").arg(server.serverPort()));
    const UpnpHttpResponse redirectResp = UpnpHttp::send(testUrl, "GET");
    QVERIFY(redirectResp.error.contains("redirected"));

    sendBig = true;
    const UpnpHttpResponse bigResp = UpnpHttp::send(testUrl, "GET");
    QVERIFY(bigResp.error.contains("large"));
}

void NetSecurityTests::upnpHandlerNonBlockingShutdown()
{
    QSemaphore started;
    QElapsedTimer elapsed;

    //Cooperative worker stops promptly on shutdown
    {
        UpnpHandler handler;
        handler.setTaskRunnerForTesting([&started](bool, quint16, const QString&, const std::atomic_bool* argp_cancel)
        {
            started.release();
            while(!argp_cancel->load()) QThread::msleep(10);
            return UpnpResult{};
        });
        handler.addPortMapping("req1", 25565, "test");
        QVERIFY(started.tryAcquire(1, 1000));
        elapsed.start();
    }
    QVERIFY(elapsed.elapsed() < 500);

    //Unresponsive worker does not block destructor past the short join window
    QSemaphore releaseBlocked;
    QSemaphore finished;
    {
        UpnpHandler handler;
        handler.setTaskRunnerForTesting([&started, &releaseBlocked, &finished](bool, quint16, const QString&, const std::atomic_bool*)
        {
            started.release();
            releaseBlocked.tryAcquire(1, 3000);
            finished.release();
            return UpnpResult{};
        });
        handler.addPortMapping("req2", 25565, "test");
        QVERIFY(started.tryAcquire(1, 1000));
        elapsed.start();
    }
    QVERIFY(elapsed.elapsed() < 1000);
    releaseBlocked.release();
    QVERIFY(finished.tryAcquire(1, 2000));
    QCoreApplication::processEvents();
}
