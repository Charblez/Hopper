//---------------------------------------------------------------------------
// Filename: ServerProcessTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerProcessTests.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include "src/server/ConsoleBufferHandler.h"
#include "src/server/Server.h"
#include "src/server/ServerProcessHandler.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ServerProcessTests::consoleBuffer()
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

void ServerProcessTests::detachedProcessSurvivesParent()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QProcess probe;
    probe.start(QCoreApplication::applicationFilePath(), {"--detach-probe", directory.path()});
    QVERIFY(probe.waitForFinished(5000));
    QCOMPARE(probe.exitCode(), 0);
    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(directory.filePath("survived")), 5000);
}

void ServerProcessTests::launchArgumentsAndStop()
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

void ServerProcessTests::failedLaunchReportsDiagnostics()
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
