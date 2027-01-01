//---------------------------------------------------------------------------
// Filename: ConsoleLogTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleLogTests.h"
//---------------------------------------------------------------------------

#include <QTemporaryDir>
#include <QtTest>

#include "src/console/ConsoleDocument.h"
#include "src/logs/LogFileReader.h"
#include "src/logs/ServerLogDocument.h"
#include "src/players/PlayerLogLine.h"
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
