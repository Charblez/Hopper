//---------------------------------------------------------------------------
// Filename: ServerFilesGenerator.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerFilesGenerator.h"
//---------------------------------------------------------------------------

#include "../server/Server.h"
#include "../server/ServerLaunchResolver.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerFilesGenerator::ServerFilesGenerator(QObject* argp_parent)
    : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ServerFilesGenerator::start(const Server& arg_server)
{
    if(mp_process) return;

    const ServerLaunchCommand command = ServerLaunchResolver::resolve(arg_server);
    if(!command.isValid())
    {
        emit failed(command.error);
        return;
    }

    //Create and setup the qprocess
    m_startupCompleted = false;
    mp_process = new QProcess(this);
    mp_process->setWorkingDirectory(arg_server.serverDir().absolutePath());
    mp_process->setProgram(command.program);
    mp_process->setArguments(command.arguments);

    //Connect process signals
    QObject::connect(mp_process, &QProcess::finished,
                     this, &ServerFilesGenerator::ms_onProcessFinished,
                     Qt::SingleShotConnection);

    QObject::connect(mp_process, &QProcess::errorOccurred,
                     this, &ServerFilesGenerator::ms_onProcessError);

    QObject::connect(mp_process, &QProcess::readyReadStandardOutput,
                     this, &ServerFilesGenerator::ms_onProcessReadyReadStandardOutput);

    //Start process to generate files
    mp_process->start();
}

void ServerFilesGenerator::cancel()
{
    if(!mp_process) return;

    mp_process->disconnect(this);
    if(mp_process->state() != QProcess::NotRunning)
    {
        mp_process->kill();
        mp_process->waitForFinished(500);
    }
    mp_process->deleteLater();
    mp_process = nullptr;
}

//---------------------------------------------------------------------------
// Private Slots
//---------------------------------------------------------------------------
void ServerFilesGenerator::ms_onProcessFinished(int arg_returnCode, QProcess::ExitStatus arg_status)
{
    mp_process->deleteLater();
    mp_process = nullptr;

    if(arg_status != QProcess::NormalExit) emit failed("Server process exited unexpectedly");
    else if(m_startupCompleted) emit generated();
    else emit failed(QString("Server stopped before finishing setup (exit code %1)").arg(arg_returnCode));
}

void ServerFilesGenerator::ms_onProcessError()
{
    //Crashes are reported through finished; only launch failures end here
    if(!mp_process || mp_process->state() != QProcess::NotRunning
       || mp_process->error() != QProcess::FailedToStart) return;

    const QString reason = "Couldn't start Java: " + mp_process->errorString();
    mp_process->deleteLater();
    mp_process = nullptr;
    emit failed(reason);
}

void ServerFilesGenerator::ms_onProcessReadyReadStandardOutput()
{
    //A line can arrive split across reads, so wait for its end
    while(mp_process->canReadLine())
    {
        const QString line = QString::fromUtf8(mp_process->readLine()).trimmed();
        if(line.contains("Done (") && line.contains(")! For help, type"))
        {
            //Close the process
            m_startupCompleted = true;
            mp_process->write("stop\n");
        }
    }
}
