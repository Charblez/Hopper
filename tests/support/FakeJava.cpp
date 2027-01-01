//---------------------------------------------------------------------------
// Filename: FakeJava.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FakeJava.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTextStream>
#include <QThread>
#include <cstdio>

#include "src/server/Server.h"
#include "src/server/ServerProcessHandler.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    bool writeInWorkingDirectory(const QString& name, const QByteArray& contents = {})
    {
        QFile file(name);
        return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
    }

    //Says and writes what a real server would for one player
    int runPlayerServer()
    {
        const QString prefix = "[12:00:00] [Server thread/INFO]: ";
        QTextStream output(stdout);
        output << "Done (0.1s)! For help, type \"help\"\n"
               << prefix << "UUID of player Steve is 069a79f4-44e9-4726-a5be-fca90e38aaf5\n"
               << prefix << "Steve joined the game\n" << prefix << "<Steve> hello\n" << Qt::flush;
        QTextStream input(stdin);
        while(!input.atEnd())
        {
            const QString line = input.readLine();
            if(line == "stop") return 0;
            if(line == "join") output << prefix << "Steve joined the game\n" << Qt::flush;
            if(line.startsWith("kick Steve")) output << prefix << "Steve left the game\n" << Qt::flush;
            if(line == "op Steve"
               && !writeInWorkingDirectory("ops.json", "[{\"uuid\":\"069a79f4-44e9-4726-a5be-fca90e38aaf5\","
                                                       "\"name\":\"Steve\",\"level\":4}]")) return 1;
        }
        return 1;
    }

    int runServerStandIn(const QStringList& arguments)
    {
        if(arguments.contains("--player-server")) return runPlayerServer();

        if(arguments.contains("--wait-for-stop"))
        {
            QTextStream output(stdout);
            output << "Done (0.1s)! For help, type \"help\"\n" << Qt::flush;
            QTextStream input(stdin);
            while(!input.atEnd())
            {
                if(input.readLine() == "stop")
                {
                    QThread::msleep(750);
                    return 0;
                }
            }
            return 1;
        }

        if(arguments.contains("--hang"))
        {
            QTextStream(stdout) << "Starting server...\n" << Qt::flush;
            QThread::msleep(60000);
            return 1;
        }

        if(arguments.contains("--ignore-stop"))
        {
            QTextStream(stdout) << "Done (0.1s)! For help, type \"help\"\n" << Qt::flush;
            QThread::msleep(60000);
            return 1;
        }

        if(arguments.contains("--close-stdin"))
        {
            QTextStream(stdout) << "Done (0.1s)! For help, type \"help\"\n" << Qt::flush;
            std::fclose(stdin);
            writeInWorkingDirectory("stdin-closed");
            QThread::msleep(10000);
            return 0;
        }

        if(arguments.contains("--fail-startup"))
        {
            QTextStream(stderr) << "Test startup failure\n" << Qt::flush;
            return 7;
        }

        if(!writeInWorkingDirectory("arguments.json", QJsonDocument(QJsonArray::fromStringList(arguments.mid(1))).toJson())
           || !writeInWorkingDirectory("ready")) return 1;
        QThread::msleep(1000);
        return writeInWorkingDirectory("survived") ? 0 : 1;
    }

    //Starts the stand-in, then exits without waiting for it
    int runDetachProbe(const QString& directory)
    {
        Server server;
        server.setStatus(Server::STOPPED);
        server.setServerDir(QDir(directory));
        QFile launchTarget(server.serverDir().filePath("server.jar"));
        if(!launchTarget.open(QIODevice::WriteOnly)) return 1;
        launchTarget.close();
        server.setJavaBinary(QCoreApplication::applicationFilePath());

        ServerProcessHandler handler(server);
        handler.start();
        QElapsedTimer timer;
        timer.start();
        while(!QFileInfo::exists(server.serverDir().filePath("ready")) && timer.elapsed() < 3000)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        handler.detachOnExit();
        return QFileInfo::exists(server.serverDir().filePath("ready")) ? 0 : 1;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
std::optional<int> runFakeJava(int argc, char** argv)
{
    if(argc > 1 && QByteArray(argv[1]).startsWith("-Xms"))
    {
        QCoreApplication app(argc, argv);
        return runServerStandIn(app.arguments());
    }
    if(argc > 2 && QByteArray(argv[1]) == "--detach-probe")
    {
        QCoreApplication app(argc, argv);
        return runDetachProbe(QString::fromLocal8Bit(argv[2]));
    }
    return std::nullopt;
}
