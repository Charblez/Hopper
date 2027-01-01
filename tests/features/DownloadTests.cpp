//---------------------------------------------------------------------------
// Filename: DownloadTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "DownloadTests.h"
//---------------------------------------------------------------------------

#include <QBuffer>
#include <QCoreApplication>
#include <QDateTime>
#include <QHash>
#include <QNetworkProxy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "src/flavor/ChecksumUtils.h"
#include "src/flavor/FlavorJarDownloader_Base.h"
#include "src/flavor/MavenInstallerJarDownloader_Base.h"
#include "src/network/NetworkAccessManager.h"
#include "src/network/NetworkHttpPolicy.h"
#include "src/network/NetworkTicket.h"
#include "tests/support/StaticHttpServer.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    class TestDownloader : public FlavorJarDownloader_Base
    {
    public:
        QString url;
        QByteArray expectedHash;
        eHashPolicy policy = eHashPolicy::Required;
        int downloadTimeoutMs = DEFAULT_DOWNLOAD_TIMEOUT_MS;
        int processTimeoutMs = DEFAULT_PROCESS_TIMEOUT_MS;
        QStringList javaArgs;

    protected:
        void mf_start() override
        {
            mf_setDownloadTimeoutMs(downloadTimeoutMs);
            mf_setProcessTimeoutMs(processTimeoutMs);
            if(!javaArgs.isEmpty())
            {
                mf_runJava(javaArgs, m_request.serverDir.absolutePath(),
                           [this](int arg_exitCode) { mf_fail("Exited unexpectedly: " + QString::number(arg_exitCode)); });
                return;
            }
            mf_downloadFile(url, mf_jarPath(), [this]() { mf_finish(); },
                            expectedHash, QCryptographicHash::Sha256, policy);
        }
    };

    class TestMavenDownloader : public MavenInstallerJarDownloader_Base
    {
    public:
        QString baseUrl;

    protected:
        QString mf_displayName() const override { return QStringLiteral("TestMaven"); }
        QString mf_mavenBaseUrl() const override { return baseUrl; }
        QString mf_artifactName() const override { return QStringLiteral("testmod"); }
        QString mf_latestArtifactFor(const QStringList& arg_artifacts, const QString&) const override
        {
            return arg_artifacts.value(0);
        }
    };

    struct RouteReply
    {
        QByteArray statusLine = "HTTP/1.1 200 OK";
        QList<QPair<QByteArray, QByteArray>> headers;
        QByteArray body;
    };

    class RouteHttpServer : public QTcpServer
    {
    public:
        QHash<QString, RouteReply> routes;
        QList<QByteArray> rawRequests;
        RouteHttpServer()
        {
            connect(this, &QTcpServer::newConnection, this, [this]()
            {
                QTcpSocket* p_socket = nextPendingConnection();
                auto buf = std::make_shared<QByteArray>();
                auto responded = std::make_shared<bool>(false);
                connect(p_socket, &QTcpSocket::readyRead, p_socket, [this, p_socket, buf, responded]()
                {
                    if(*responded) return;
                    buf->append(p_socket->readAll());
                    const qsizetype headerEnd = buf->indexOf("\r\n\r\n");
                    if(headerEnd < 0) return;
                    *responded = true;
                    rawRequests.append(buf->left(headerEnd));
                    const QList<QByteArray> parts = buf->left(buf->indexOf("\r\n")).split(' ');
                    const QString path = parts.size() >= 2 ? QString::fromLatin1(parts[1]) : QStringLiteral("/");
                    const RouteReply reply = routes.value(path, {"HTTP/1.1 404 Not Found", {}, "not found"});
                    QByteArray out = reply.statusLine + "\r\n";
                    bool hasLength = false;
                    for(const auto& h : reply.headers)
                    {
                        if(h.first.compare("Content-Length", Qt::CaseInsensitive) == 0) hasLength = true;
                        out += h.first + ": " + h.second + "\r\n";
                    }
                    if(!hasLength) out += "Content-Length: " + QByteArray::number(reply.body.size()) + "\r\n";
                    out += "Connection: close\r\n\r\n" + reply.body;
                    p_socket->write(out);
                    p_socket->flush();
                    p_socket->disconnectFromHost();
                });
                connect(p_socket, &QTcpSocket::disconnected, p_socket, &QObject::deleteLater);
            });
            listen(QHostAddress::LocalHost);
        }
        QString url(const QString& arg_path) const { return QStringLiteral("http://127.0.0.1:%1%2").arg(serverPort()).arg(arg_path); }
    };
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void DownloadTests::downloadIntegrity()
{
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    const QByteArray body = "pretend jar contents";
    StaticHttpServer http(body);
    QVERIFY(http.isListening());

    QTemporaryDir directory;
    const QDir dir(directory.path());

    TestDownloader good;
    good.url = http.url("server.jar");
    good.expectedHash = QCryptographicHash::hash(body, QCryptographicHash::Sha256).toHex().toUpper();
    QSignalSpy goodDone(&good, &FlavorJarDownloader_Base::jarDownloaded);
    good.download({"1.21.4", dir, {}, {}});
    QTRY_COMPARE(goodDone.count(), 1);
    QCOMPARE(readFile(dir.filePath("server.jar")), body);
    QVERIFY(!QFile::exists(dir.filePath("server.jar.part")));

    //A mismatched hash leaves no new jar behind
    TestDownloader bad;
    bad.url = http.url("server.jar");
    bad.expectedHash = QByteArray(64, 'a');
    QSignalSpy badFailed(&bad, &FlavorJarDownloader_Base::jarDownloadFailed);
    QFile::remove(dir.filePath("server.jar"));
    bad.download({"1.21.4", dir, {}, {}});
    QTRY_COMPARE(badFailed.count(), 1);
    QVERIFY(badFailed.first().first().toString().contains("integrity"));
    QVERIFY(!QFile::exists(dir.filePath("server.jar")));
    QVERIFY(!QFile::exists(dir.filePath("server.jar.part")));

    //Required policy refuses a missing expected checksum
    TestDownloader missing;
    missing.url = http.url("server.jar");
    missing.policy = FlavorJarDownloader_Base::eHashPolicy::Required;
    QSignalSpy missingFailed(&missing, &FlavorJarDownloader_Base::jarDownloadFailed);
    missing.download({"1.21.4", dir, {}, {}});
    QCOMPARE(missingFailed.count(), 1);
    QVERIFY(missingFailed.first().first().toString().contains("Missing expected checksum"));
    QVERIFY(!QFile::exists(dir.filePath("server.jar")));

    //Malformed checksum fails closed even with AllowUnverified
    TestDownloader malformed;
    malformed.url = http.url("server.jar");
    malformed.expectedHash = "not-a-hash";
    malformed.policy = FlavorJarDownloader_Base::eHashPolicy::AllowUnverified;
    QSignalSpy malformedFailed(&malformed, &FlavorJarDownloader_Base::jarDownloadFailed);
    malformed.download({"1.21.4", dir, {}, {}});
    QCOMPARE(malformedFailed.count(), 1);
    QVERIFY(malformedFailed.first().first().toString().contains("Invalid expected checksum"));

    //Explicit AllowUnverified permits an empty checksum (for upstreams publishing none)
    TestDownloader unverified;
    unverified.url = http.url("server.jar");
    unverified.policy = FlavorJarDownloader_Base::eHashPolicy::AllowUnverified;
    QSignalSpy unverifiedDone(&unverified, &FlavorJarDownloader_Base::jarDownloaded);
    unverified.download({"1.21.4", dir, {}, {}});
    QTRY_COMPARE(unverifiedDone.count(), 1);
    QCOMPARE(readFile(dir.filePath("server.jar")), body);
}

void DownloadTests::mavenSidecarVerification()
{
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    QByteArray parsed;
    const QByteArray validSha256 = QByteArray(64, 'a');
    QVERIFY(ChecksumUtils::parseSidecar(validSha256 + "  installer.jar\n", QCryptographicHash::Sha256, parsed));
    QCOMPARE(parsed, validSha256);
    QVERIFY(!ChecksumUtils::parseSidecar("bad-hash  installer.jar", QCryptographicHash::Sha256, parsed));
    QVERIFY(!ChecksumUtils::parseSidecar(QByteArray(40, 'b'), QCryptographicHash::Sha256, parsed));

    RouteHttpServer server;
    QVERIFY(server.isListening());
    const QByteArray jarBody = "fake maven installer bytes";
    const QByteArray sha256 = QCryptographicHash::hash(jarBody, QCryptographicHash::Sha256).toHex();
    const QByteArray sha1 = QCryptographicHash::hash(jarBody, QCryptographicHash::Sha1).toHex();
    const QString jarPath = QStringLiteral("/1.0/testmod-1.0-installer.jar");

    server.routes.insert(jarPath, {"HTTP/1.1 200 OK", {}, jarBody});
    server.routes.insert(jarPath + ".sha256", {"HTTP/1.1 200 OK", {}, sha256 + "  testmod-1.0-installer.jar\n"});

    QTemporaryDir dir;
    //Use a non-existent Java binary so success reaches the installer launch step (post-verification)
    const QString fakeJava = dir.filePath("missing-java-sentinel");
    auto runCase = [&](const QString& arg_expectSubstr)
    {
        TestMavenDownloader downloader;
        downloader.baseUrl = server.url("/");
        QSignalSpy failed(&downloader, &FlavorJarDownloader_Base::jarDownloadFailed);
        downloader.download({"1.21.4", QDir(dir.path()), FlavorInfo{FlavorInfo::FORGE, -1, "1.0", ""}, fakeJava});
        QTRY_COMPARE(failed.count(), 1);
        QVERIFY2(failed.first().first().toString().contains(arg_expectSubstr),
                 qPrintable(failed.first().first().toString()));
    };

    //Valid SHA-256 passes verification and reaches Java launch
    runCase(QStringLiteral("Couldn't start Java"));

    //Corrupt SHA-256 sidecar fails closed without falling back to SHA-1
    server.routes.insert(jarPath + ".sha1", {"HTTP/1.1 200 OK", {}, sha1});
    server.routes.insert(jarPath + ".sha256", {"HTTP/1.1 200 OK", {}, "not-hex"});
    runCase(QStringLiteral("invalid SHA-256"));

    //Server error on .sha256 fails closed without falling back to SHA-1
    server.routes.insert(jarPath + ".sha256", {"HTTP/1.1 500 Internal Server Error", {}, "err"});
    runCase(QStringLiteral("SHA-256 checksum"));

    //Mismatched SHA-256 fails integrity check
    server.routes.insert(jarPath + ".sha256", {"HTTP/1.1 200 OK", {}, QByteArray(64, '0')});
    runCase(QStringLiteral("integrity check"));

    //404 on .sha256 falls back to valid .sha1
    server.routes.remove(jarPath + ".sha256");
    runCase(QStringLiteral("Couldn't start Java"));

    //404 on both .sha256 and .sha1 fails closed
    server.routes.remove(jarPath + ".sha1");
    runCase(QStringLiteral("Couldn't retrieve checksum"));
}

void DownloadTests::crossOriginRedirectStripsSensitiveHeaders()
{
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    RouteHttpServer originA;
    RouteHttpServer originB;
    QVERIFY(originA.isListening() && originB.isListening());

    originB.routes.insert("/target", {"HTTP/1.1 200 OK", {}, "cross-origin-ok"});
    originA.routes.insert("/bounce", {"HTTP/1.1 302 Found", {{"Location", originB.url("/target").toUtf8()}}, "redirecting"});
    originA.routes.insert("/same", {"HTTP/1.1 302 Found", {{"Location", "/final"}}, "same-origin"});
    originA.routes.insert("/final", {"HTTP/1.1 200 OK", {}, "same-origin-ok"});
    originA.routes.insert("/bad-scheme", {"HTTP/1.1 302 Found", {{"Location", "file:///etc/passwd"}}, ""});
    originA.routes.insert("/loop", {"HTTP/1.1 302 Found", {{"Location", "/loop"}}, ""});

    const NetworkAccessManager::HeaderList headers = {
        {"x-api-key", "super-secret-cf-key"},
        {"Authorization", "Bearer top-secret"},
        {"Cookie", "sid=xyz"},
        {"Accept", "application/json"}
    };

    NetworkTicket* p_cross = NetworkAccessManager::instance().fetchDataWithHeaders(originA.url("/bounce"), headers);
    p_cross->setMaxRetries(0);
    QSignalSpy crossDone(p_cross, &NetworkTicket::done);
    QSignalSpy crossFailed(p_cross, &NetworkTicket::failed);
    QTRY_VERIFY_WITH_TIMEOUT(crossDone.count() == 1 || crossFailed.count() == 1, 5000);
    QVERIFY2(crossDone.count() == 1,
             crossFailed.isEmpty() ? "no signal" : qPrintable(crossFailed.first().first().toString()));
    QCOMPARE(crossDone.first().first().toByteArray(), QByteArray("cross-origin-ok"));
    QCOMPARE(originA.rawRequests.size(), 1);
    QVERIFY(originA.rawRequests.first().contains("super-secret-cf-key"));
    QCOMPARE(originB.rawRequests.size(), 1);
    const QByteArray bReq = originB.rawRequests.first().toLower();
    QVERIFY(!bReq.contains("x-api-key"));
    QVERIFY(!bReq.contains("super-secret-cf-key"));
    QVERIFY(!bReq.contains("authorization:"));
    QVERIFY(!bReq.contains("cookie:"));
    QVERIFY(bReq.contains("accept: application/json"));

    originA.rawRequests.clear();
    NetworkTicket* p_same = NetworkAccessManager::instance().fetchDataWithHeaders(originA.url("/same"), headers);
    p_same->setMaxRetries(0);
    QSignalSpy sameDone(p_same, &NetworkTicket::done);
    QTRY_COMPARE(sameDone.count(), 1);
    QCOMPARE(originA.rawRequests.size(), 2);
    QVERIFY(originA.rawRequests.at(1).contains("super-secret-cf-key"));

    NetworkTicket* p_badScheme = NetworkAccessManager::instance().fetchData(originA.url("/bad-scheme"));
    p_badScheme->setMaxRetries(0);
    QSignalSpy badSchemeFailed(p_badScheme, &NetworkTicket::failed);
    QTRY_COMPARE(badSchemeFailed.count(), 1);
    QVERIFY(badSchemeFailed.first().first().toString().contains("scheme"));

    NetworkTicket* p_loop = NetworkAccessManager::instance().fetchData(originA.url("/loop"));
    p_loop->setMaxRetries(0);
    QSignalSpy loopFailed(p_loop, &NetworkTicket::failed);
    QTRY_COMPARE(loopFailed.count(), 1);
    QVERIFY(loopFailed.first().first().toString().contains("Too many redirects"));
}

void DownloadTests::replySizeLimit()
{
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    const QByteArray bigBody(4096, 'X');
    StaticHttpServer http(bigBody);
    QVERIFY(http.isListening());

    //In-memory reply exceeding limit fails cleanly (not cancelled)
    NetworkTicket* p_mem = NetworkAccessManager::instance().fetchData(http.url("big"));
    p_mem->setMaxRetries(0);
    p_mem->setMaxResponseBytes(1024);
    QSignalSpy memFailed(p_mem, &NetworkTicket::failed);
    QSignalSpy memCancelled(p_mem, &NetworkTicket::cancelled);
    QTRY_COMPARE(memFailed.count(), 1);
    QCOMPARE(memCancelled.count(), 0);
    QVERIFY(memFailed.first().first().toString().contains("maximum allowed size"));

    //Streaming to QIODevice with explicit limit succeeds when body fits
    QBuffer okBuf;
    NetworkTicket* p_streamOk = NetworkAccessManager::instance().fetchData(http.url("big"), &okBuf);
    p_streamOk->setMaxRetries(0);
    p_streamOk->setMaxResponseBytes(8192);
    QSignalSpy streamDone(p_streamOk, &NetworkTicket::written);
    QTRY_COMPARE(streamDone.count(), 1);
    QCOMPARE(okBuf.data(), bigBody);

    //Streaming to QIODevice exceeding explicit limit fails cleanly
    QBuffer smallBuf;
    NetworkTicket* p_streamFail = NetworkAccessManager::instance().fetchData(http.url("big"), &smallBuf);
    p_streamFail->setMaxRetries(0);
    p_streamFail->setMaxResponseBytes(512);
    QSignalSpy streamFailed(p_streamFail, &NetworkTicket::failed);
    QTRY_COMPARE(streamFailed.count(), 1);
    QVERIFY(streamFailed.first().first().toString().contains("maximum allowed size"));
}

void DownloadTests::retryAfterCap()
{
    const QDateTime now(QDate(2026, 12, 21), QTime(12, 0, 0), QTimeZone::UTC);
    QCOMPARE(NetworkHttpPolicy::parseRetryAfterMs("0", now), 0);
    QCOMPARE(NetworkHttpPolicy::parseRetryAfterMs("5", now), 5000);
    QCOMPARE(NetworkHttpPolicy::parseRetryAfterMs("60", now), 60000);
    QCOMPARE(NetworkHttpPolicy::parseRetryAfterMs("86400", now), 60000);
    QCOMPARE(NetworkHttpPolicy::parseRetryAfterMs("999999999999999", now), 60000);
    QCOMPARE(NetworkHttpPolicy::parseRetryAfterMs("-5", now), -1);
    QCOMPARE(NetworkHttpPolicy::parseRetryAfterMs("invalid", now), -1);
    QCOMPARE(NetworkHttpPolicy::parseRetryAfterMs(now.addSecs(-10).toString(Qt::RFC2822Date).toLatin1(), now), 0);
    QCOMPARE(NetworkHttpPolicy::parseRetryAfterMs(now.addDays(10).toString(Qt::RFC2822Date).toLatin1(), now), 60000);

    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    RouteHttpServer server;
    server.routes.insert("/busy", {"HTTP/1.1 503 Service Unavailable", {{"Retry-After", "86400"}}, "busy"});
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(server.url("/busy"));
    p_ticket->setAutoDelete(false);
    p_ticket->setMaxRetries(0);
    QSignalSpy failed(p_ticket, &NetworkTicket::failed);
    QTRY_COMPARE(failed.count(), 1);
    QCOMPARE(p_ticket->httpStatus(), 503);
    QCOMPARE(p_ticket->retryAfterMs(), 60000);
    p_ticket->deleteLater();
}

void DownloadTests::downloaderTimeouts()
{
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    QTcpServer silentServer;
    QVERIFY(silentServer.listen(QHostAddress::LocalHost));

    QTemporaryDir dir;
    TestDownloader slowDownload;
    slowDownload.url = QStringLiteral("http://127.0.0.1:%1/hang").arg(silentServer.serverPort());
    slowDownload.expectedHash = QByteArray(64, 'a');
    slowDownload.downloadTimeoutMs = 150;
    QSignalSpy dlFailed(&slowDownload, &FlavorJarDownloader_Base::jarDownloadFailed);
    slowDownload.download({"1.21.4", QDir(dir.path()), {}, {}});
    QTRY_COMPARE_WITH_TIMEOUT(dlFailed.count(), 1, 3000);
    QVERIFY(dlFailed.first().first().toString().contains("timed out"));
    QVERIFY(!QFile::exists(dir.filePath("server.jar.part")));

    TestDownloader slowProcess;
    slowProcess.processTimeoutMs = 200;
#ifdef Q_OS_WIN
    slowProcess.javaArgs = {"/c", "ping -n 10 127.0.0.1 >nul"};
    const QString sleeper = QStringLiteral("cmd.exe");
#else
    slowProcess.javaArgs = {"10"};
    const QString sleeper = QStringLiteral("sleep");
#endif
    QSignalSpy procFailed(&slowProcess, &FlavorJarDownloader_Base::jarDownloadFailed);
    slowProcess.download({"1.21.4", QDir(dir.path()), {}, sleeper});
    QTRY_COMPARE_WITH_TIMEOUT(procFailed.count(), 1, 5000);
    QVERIFY(procFailed.first().first().toString().contains("timed out"));
}
