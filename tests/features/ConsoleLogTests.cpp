//---------------------------------------------------------------------------
// Filename: ConsoleLogTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleLogTests.h"
//---------------------------------------------------------------------------

#include <QClipboard>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QtTest>

#include "src/console/ConsoleCompleter.h"
#include "src/console/ConsoleDocument.h"
#include "src/console/ConsoleSyntaxHighlighter.h"
#include "src/logs/LogFileReader.h"
#include "src/logs/ServerLogDocument.h"
#include "src/logs/ServerLogFilesModel.h"
#include "src/players/PlayerLogLine.h"
#include "src/server/Server.h"
#include "src/server/ServerPlayerTracker.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ConsoleLogTests::playerTrackerAndConsoleDocument()
{
    ServerPlayerTracker tracker;
    QVERIFY(tracker.processLine(PlayerLogLine::parse("\x1b[32m[12:00:00] [Server thread/INFO]: Steve joined the game\x1b[0m")));
    QCOMPARE(tracker.onlinePlayers(), QStringList({"Steve"}));
    QVERIFY(tracker.processLine(PlayerLogLine::parse("[12:00:05 INFO]: Alex (formerly known as OldAlex) joined the game")));
    QCOMPARE(tracker.onlinePlayers(), QStringList({"Steve", "Alex"}));
    QVERIFY(!tracker.processLine(PlayerLogLine::parse("[12:00:06 INFO]: <Steve> hello world")));
    QVERIFY(tracker.processLine(PlayerLogLine::parse("[12:00:10] [Server thread/INFO]: Steve left the game")));
    QCOMPARE(tracker.onlinePlayers(), QStringList({"Alex"}));
    QVERIFY(tracker.processLine(PlayerLogLine::parse("[12:00:15] [Server thread/INFO]: There are 2 of a max of 20 players online: Alex (00000000-0000-0000-0000-000000000001), Notch")));
    QCOMPARE(tracker.onlinePlayers(), QStringList({"Alex", "Notch"}));

    QTemporaryDir directory;
    const QDir dir(directory.path());
    writeFile(dir.filePath("usercache.json"), R"([{"name":"Notch","uuid":"1"},{"name":"Herobrine","uuid":"2"}])");
    writeFile(dir.filePath("ops.json"), R"([{"name":"Alex","uuid":"3"},{"name":"notch","uuid":"1"}])");
    QCOMPARE(ServerPlayerTracker::knownPlayers(dir), QStringList({"Alex", "Herobrine", "Notch"}));

    ConsoleDocument doc;
    doc.setSourceText("\x1b[36m[12:00:00] [Server thread/INFO]: Ready\x1b[0m\n"
                      "> list\n"
                      "[12:00:01] [Server thread/WARN]: Slow tick\n"
                      "[12:00:02] [Server thread/ERROR]: Boom\n"
                      "\tat net.mc.Main(Main.java:1)\n");
    QCOMPARE(doc.totalLines(), 5);
    QCOMPARE(doc.warnCount(), 1);
    QCOMPARE(doc.errorCount(), 1);
    QVERIFY(!doc.text().contains("\x1b"));

    doc.setLevels(ConsoleDocument::LEVEL_ERROR);
    QCOMPARE(doc.shownLines(), 2);
    QVERIFY(doc.text().contains("Boom"));
    QVERIFY(doc.text().contains("Main.java:1"));

    doc.setLevels(ConsoleDocument::LEVEL_ALL);
    doc.setSearchText("slow");
    QCOMPARE(doc.matchCount(), 1);
    QCOMPARE(doc.shownLines(), 1);
}

void ConsoleLogTests::consoleDocumentIncrementalAndActive()
{
    ConsoleDocument doc;
    QSignalSpy inserted(&doc, &QAbstractItemModel::rowsInserted);
    QSignalSpy removed(&doc, &QAbstractItemModel::rowsRemoved);

    doc.applyDelta("\x1b[33m[12:00:00] [Server thread/WARN]: Fir", 0, true);
    QCOMPARE(doc.totalLines(), 1);
    QCOMPARE(doc.warnCount(), 1);
    QVERIFY(!doc.text().contains("\x1b"));

    //Complete partial line + append error + continuation trace without full reset
    doc.applyDelta("st\x1b[0m\n[12:00:01] [Server thread/ERROR]: Oops <tag> & \"q\"\n\tat Foo(Foo.java:2)\n", 0, false);
    QCOMPARE(doc.totalLines(), 3);
    QCOMPARE(doc.warnCount(), 1);
    QCOMPARE(doc.errorCount(), 1);
    QCOMPARE(doc.data(doc.index(0), ConsoleDocument::TEXT_ROLE).toString(),
             QString("[12:00:00] [Server thread/WARN]: First"));
    QVERIFY(inserted.count() >= 1);

    //Trim front warning line and verify counts adjust incrementally
    doc.applyDelta("[12:00:02] [Server thread/INFO]: Ok\n", 1, false);
    QCOMPARE(doc.totalLines(), 3);
    QCOMPARE(doc.warnCount(), 0);
    QCOMPARE(doc.errorCount(), 1);
    QVERIFY(removed.count() >= 1);

    //rangeText returns selected lines; copyRange safely no-ops without QGuiApplication
    QCOMPARE(doc.rangeText(0, 1),
             QString("[12:00:01] [Server thread/ERROR]: Oops <tag> & \"q\"\n\tat Foo(Foo.java:2)"));
    QVERIFY(!doc.copyRange(0, 1));

    //HTML formatting escapes markup, preserves indentation, and highlights matches
    const QString html = ConsoleSyntaxHighlighter::formatLineHtml("\tat Foo<Bar> & \"x\"", "foo");
    QVERIFY(html.contains("&nbsp;&nbsp;&nbsp;&nbsp;"));
    QVERIFY(html.contains("&lt;Bar&gt;"));
    QVERIFY(html.contains("&amp;"));
    QVERIFY(html.contains("background-color:"));

    //Deferred filter updates while inactive
    doc.setActive(false);
    doc.setSearchText("oops");
    QCOMPARE(doc.shownLines(), 3);
    doc.setActive(true);
    QCOMPARE(doc.shownLines(), 1);
    QCOMPARE(doc.matchCount(), 1);
}

void ConsoleLogTests::logReading()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    const QByteArray log = "[12:00:00] [Server thread/INFO]: Starting\n"
                           "[12:00:01] [Server thread/WARN]: Careful\n"
                           "[12:00:02] [Server thread/ERROR]: Broke\n"
                           "\tat some.Trace(Trace.java:1)\n"
                           "[12:00:03] [Server thread/INFO]: Done\n";
    writeFile(dir.filePath("latest.log"), log);
    writeFile(dir.filePath("old.log.gz"), gzip(log));

    QCOMPARE(LogFileReader::readTail(dir.filePath("old.log.gz"), 1 << 20).text, QString::fromUtf8(log));
    const LogFileReader::Result tail = LogFileReader::readTail(dir.filePath("latest.log"), 60);
    QVERIFY(tail.truncated);
    QCOMPARE(tail.text, QString("[12:00:03] [Server thread/INFO]: Done\n"));

    ServerLogDocument document;
    QSignalSpy loadingChanged(&document, &ServerLogDocument::loadingChanged);
    document.setFilePath(dir.filePath("old.log.gz"));
    QTRY_COMPARE(document.totalLines(), 5);
    QVERIFY(!document.loading());
    QVERIFY(loadingChanged.count() >= 2);
    document.setLevels(ServerLogDocument::LEVEL_ERROR);
    QCOMPARE(document.text(), QString("[12:00:02] [Server thread/ERROR]: Broke\n\tat some.Trace(Trace.java:1)"));
    document.setLevels(ServerLogDocument::LEVEL_ALL);
    document.setSearchText("careful");
    QCOMPARE(document.shownLines(), 1);
}

void ConsoleLogTests::liveLogIncrementalTailingAndFilesModel()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    QVERIFY(dir.mkpath("logs"));
    const QString logPath = dir.filePath("logs/latest.log");
    const QByteArray initial = "[12:00:00] [Server thread/INFO]: Line one\n"
                               "[12:00:01] [Server thread/WARN]: Partial";
    writeFile(logPath, initial);

    ServerLogDocument doc;
    doc.setFilePath(logPath);
    QTRY_VERIFY_WITH_TIMEOUT(!doc.loading(), 5000);
    QCOMPARE(doc.totalLines(), 2);
    QCOMPARE(doc.lastBytesRead(), qint64(initial.size()));

    //Reload with no new bytes reads 0 bytes and emits no textChanged
    QSignalSpy textChanged(&doc, &ServerLogDocument::textChanged);
    doc.reload();
    QTRY_VERIFY_WITH_TIMEOUT(!doc.loading(), 5000);
    QCOMPARE(doc.lastBytesRead(), qint64(0));
    QCOMPARE(textChanged.count(), 0);

    //Appending completes partial line and reads ONLY the newly appended bytes
    const QByteArray appended = " end\n[12:00:02] [Server thread/ERROR]: Boom\n";
    QFile f(logPath);
    QVERIFY(f.open(QIODevice::Append));
    QCOMPARE(f.write(appended), qint64(appended.size()));
    f.close();
    doc.reload();
    QTRY_VERIFY_WITH_TIMEOUT(!doc.loading(), 5000);
    QCOMPARE(doc.lastBytesRead(), qint64(appended.size()));
    QCOMPARE(doc.totalLines(), 3);
    QVERIFY(doc.text().contains("Partial end"));
    QVERIFY(doc.text().contains("Boom"));

    //Rotation (shrinking file) resets cleanly
    const QByteArray rotated = "[12:05:00] [Server thread/INFO]: Fresh\n";
    writeFile(logPath, rotated);
    doc.reload();
    QTRY_VERIFY_WITH_TIMEOUT(!doc.loading(), 5000);
    QCOMPARE(doc.totalLines(), 1);
    QCOMPARE(doc.text(), QString("[12:05:00] [Server thread/INFO]: Fresh"));

    //Inactive pauses reload until reactivated
    doc.setActive(false);
    QFile f2(logPath);
    QVERIFY(f2.open(QIODevice::Append));
    const QByteArray whileHidden = "[12:05:01] [Server thread/INFO]: HiddenWrite\n";
    QCOMPARE(f2.write(whileHidden), qint64(whileHidden.size()));
    f2.close();
    doc.reload();
    QTest::qWait(80);
    QCOMPARE(doc.totalLines(), 1);
    doc.setActive(true);
    QTRY_COMPARE_WITH_TIMEOUT(doc.totalLines(), 2, 5000);
    QVERIFY(doc.text().contains("HiddenWrite"));

    //ServerLogFilesModel avoids full modelReset when unchanged or only size grows
    Server server;
    server.setServerDir(dir);
    ServerLogFilesModel filesModel;
    filesModel.setServer(&server);
    QCOMPARE(filesModel.rowCount(), 1);
    QSignalSpy resets(&filesModel, &QAbstractItemModel::modelReset);
    QSignalSpy dataUpdates(&filesModel, &QAbstractItemModel::dataChanged);
    filesModel.refresh();
    QCOMPARE(resets.count(), 0);
    QCOMPARE(dataUpdates.count(), 0);
    QFile f3(logPath);
    QVERIFY(f3.open(QIODevice::Append));
    f3.write("more bytes to grow size\n");
    f3.close();
    filesModel.refresh();
    QCOMPARE(resets.count(), 0);
    QCOMPARE(dataUpdates.count(), 1);

    //ConsoleCompleter picks up usercache.json updates via stamp cache
    writeFile(dir.filePath("usercache.json"), R"([{"name":"Herobrine","uuid":"1"}])");
    ConsoleCompleter completer;
    completer.setServer(&server);
    QCOMPARE(completer.offlinePlayers(), QStringList({"Herobrine"}));
    server.setOnlinePlayers({"Steve"});
    QCOMPARE(completer.offlinePlayers(), QStringList({"Herobrine"}));
    writeFile(dir.filePath("usercache.json"), R"([{"name":"Herobrine","uuid":"1"},{"name":"AlexPlayer","uuid":"2"}])");
    completer.refreshKnownPlayers();
    QCOMPARE(completer.offlinePlayers(), QStringList({"AlexPlayer", "Herobrine"}));
}

void ConsoleLogTests::asyncGzipLogLoadingAndCancellation()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());

    //Build a ~4 MB log compressed with gzip so streaming tail truncation is exercised
    QByteArray bigLog;
    bigLog.reserve(4 * 1024 * 1024 + 1024);
    for(int i = 0; bigLog.size() < 4 * 1024 * 1024; ++i)
        bigLog += QByteArray("[12:00:00] [Server thread/INFO]: line ") + QByteArray::number(i) + " padding-text-0123456789\n";
    bigLog += "[12:00:59] [Server thread/INFO]: FINAL_SENTINEL\n";

    writeFile(dir.filePath("big.log.gz"), gzip(bigLog));
    writeFile(dir.filePath("small.log"), "[12:01:00] [Server thread/INFO]: SMALL_ONLY\n");
    writeFile(dir.filePath("corrupt.log.gz"), "not valid gzip bytes");

    {
        ServerLogDocument document;
        document.setFilePath(dir.filePath("big.log.gz"));
        QVERIFY(document.loading());
        QTRY_VERIFY_WITH_TIMEOUT(!document.loading(), 10000);
        QVERIFY(document.truncated());
        QVERIFY(document.errorText().isEmpty());
        QVERIFY(document.text().contains("FINAL_SENTINEL"));
        QVERIFY(!document.text().contains("line 0 "));

        //Switching files mid-load must let the newer file win
        document.setFilePath(dir.filePath("big.log.gz"));
        document.setFilePath(dir.filePath("small.log"));
        QTRY_VERIFY_WITH_TIMEOUT(!document.loading(), 5000);
        QCOMPARE(document.totalLines(), 1);
        QCOMPARE(document.text(), QString("[12:01:00] [Server thread/INFO]: SMALL_ONLY"));

        //Corrupt archive reports an error without hanging
        document.setFilePath(dir.filePath("corrupt.log.gz"));
        QTRY_VERIFY_WITH_TIMEOUT(!document.loading(), 5000);
        QVERIFY(!document.errorText().isEmpty());
    }

    //Destroying mid-load must cancel safely without crashing
    auto* p_ephemeral = new ServerLogDocument;
    p_ephemeral->setFilePath(dir.filePath("big.log.gz"));
    delete p_ephemeral;
    QTest::qWait(100);
}
