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

    int runServerStandIn(const QStringList& arguments)
    {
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
