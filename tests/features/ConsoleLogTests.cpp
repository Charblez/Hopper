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
    document.setFilePath(dir.filePath("old.log.gz"));
    QCOMPARE(document.totalLines(), 5);
    document.setLevels(ServerLogDocument::LEVEL_ERROR);
    QCOMPARE(document.text(), QString("[12:00:02] [Server thread/ERROR]: Broke\n\tat some.Trace(Trace.java:1)"));
    document.setLevels(ServerLogDocument::LEVEL_ALL);
    document.setSearchText("careful");
    QCOMPARE(document.shownLines(), 1);
}
