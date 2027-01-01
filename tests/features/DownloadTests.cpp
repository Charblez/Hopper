//---------------------------------------------------------------------------
// Filename: DownloadTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "DownloadTests.h"
//---------------------------------------------------------------------------

#include <QNetworkProxy>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

#include "src/flavor/FlavorJarDownloader_Base.h"
#include "src/network/NetworkAccessManager.h"
#include "tests/support/StaticHttpServer.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    //Exposes the protected download step for testing
    class TestDownloader : public FlavorJarDownloader_Base
    {
    public:
        QString url;
        QByteArray expectedHash;

    protected:
        void mf_start() override
        {
            mf_downloadFile(url, mf_jarPath(), [this]() { mf_finish(); }, expectedHash, QCryptographicHash::Sha256);
        }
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

    //A mismatched hash leaves the previous jar alone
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
}

void DownloadTests::stalledServer()
{
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    QTcpServer silent;
    QVERIFY(silent.listen(QHostAddress::LocalHost));

    //Takes the transfer timeout; without an answer the caller would wait forever
    NetworkTicket* ticket = NetworkAccessManager::instance().fetchData(
        QString("http://127.0.0.1:%1/").arg(silent.serverPort()));
    ticket->setMaxRetries(0);
    QSignalSpy failed(ticket, &NetworkTicket::failed);
    QSignalSpy cancelled(ticket, &NetworkTicket::cancelled);
    QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 15000);
    QCOMPARE(cancelled.count(), 0);
}
