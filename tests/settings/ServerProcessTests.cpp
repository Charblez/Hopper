//---------------------------------------------------------------------------
// Filename: ServerProcessTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerProcessTests.h"
//---------------------------------------------------------------------------

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "src/core/SettingsManager.h"
#include "src/server/ConsoleBufferHandler.h"
#include "src/server/Server.h"
#include "src/server/ServerProcessController.h"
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

void ServerProcessTests::shutdownStopsServersInParallelAndBounded()
{
    QVERIFY(SettingsManager::instance().init());
    const bool oldDetach = SettingsManager::instance().appSettings()->detachServersOnClose();
    SettingsManager::instance().appSettings()->setDetachServersOnClose(false);

    QTemporaryDir dir1, dir2, dir3, dirHung;
    QVERIFY(dir1.isValid() && dir2.isValid() && dir3.isValid() && dirHung.isValid());
    const auto setupServer = [](Server& arg_server, const QTemporaryDir& arg_dir, const QString& arg_flag)
    {
        arg_server.setStatus(Server::STOPPED);
        arg_server.setServerDir(QDir(arg_dir.path()));
        QFile jar(arg_dir.filePath("server.jar"));
        QVERIFY(jar.open(QIODevice::WriteOnly));
        arg_server.setJavaBinary(QCoreApplication::applicationFilePath());
        arg_server.setJavaXms(512);
        arg_server.setJavaXmx(512);
        arg_server.setJavaArgs({arg_flag});
    };

    Server s1, s2, s3, hung;
    setupServer(s1, dir1, "--wait-for-stop");
    setupServer(s2, dir2, "--wait-for-stop");
    setupServer(s3, dir3, "--wait-for-stop");
    setupServer(hung, dirHung, "--ignore-stop");

    ServerProcessController controller;
    controller.start(s1);
    controller.start(s2);
    controller.start(s3);
    QTRY_VERIFY(s1.status() == Server::RUNNING && s2.status() == Server::RUNNING && s3.status() == Server::RUNNING);

    int ticks = 0;
    QTimer heartbeat;
    heartbeat.setInterval(50);
    QObject::connect(&heartbeat, &QTimer::timeout, &heartbeat, [&ticks]() { ++ticks; });
    heartbeat.start();

    QElapsedTimer timer;
    timer.start();
    controller.shutdown(5000);
    const qint64 parallelMs = timer.elapsed();
    heartbeat.stop();

    QCOMPARE(s1.status(), Server::STOPPED);
    QCOMPARE(s2.status(), Server::STOPPED);
    QCOMPARE(s3.status(), Server::STOPPED);
    QVERIFY(!controller.anyRunning());
    QVERIFY2(parallelMs < 2000, qPrintable(QString("Expected parallel stop, took %1 ms").arg(parallelMs)));
    QVERIFY2(ticks > 0, "Event loop must keep ticking during shutdown()");

    controller.start(hung);
    QTRY_COMPARE(hung.status(), Server::RUNNING);
    timer.restart();
    controller.shutdown(400);
    const qint64 hungMs = timer.elapsed();
    QVERIFY(!controller.anyRunning());
    QVERIFY2(hungMs < 2500, qPrintable(QString("Expected bounded kill on hung server, took %1 ms").arg(hungMs)));

    SettingsManager::instance().appSettings()->setDetachServersOnClose(oldDetach);
}

void ServerProcessTests::transientWriteErrorDoesNotCrashRunningServer()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    Server server;
    server.setStatus(Server::STOPPED);
    server.setServerDir(QDir(directory.path()));
    QVERIFY(QFile(directory.filePath("server.jar")).open(QIODevice::WriteOnly));
    server.setJavaBinary(QCoreApplication::applicationFilePath());
    server.setJavaXms(512);
    server.setJavaXmx(512);
    server.setJavaArgs({"--close-stdin"});

    ServerProcessHandler handler(server);
    QSignalSpy crashed(&handler, &ServerProcessHandler::serverCrashed);
    handler.start();
    QTRY_COMPARE(server.status(), Server::RUNNING);
    QTRY_VERIFY(QFileInfo::exists(directory.filePath("stdin-closed")));

    //Repeated writes to a broken stdin pipe must not mark a running server as crashed
    handler.writeLine("say hello");
    handler.writeLine("list");
    QTest::qWait(300);
    QCOMPARE(crashed.count(), 0);
    QCOMPARE(server.status(), Server::RUNNING);

    handler.forceKill();
    QTRY_VERIFY(!handler.isProcessRunning());
}
