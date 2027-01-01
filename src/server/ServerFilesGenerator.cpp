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
    : QObject(argp_parent)
{
    m_timeoutTimer.setSingleShot(true);
    QObject::connect(&m_timeoutTimer, &QTimer::timeout,
                     this, &ServerFilesGenerator::ms_onTimeout);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ServerFilesGenerator::start(const Server& arg_server, int arg_timeoutMs)
{
    if(mp_process) return;

    const ServerLaunchCommand command = ServerLaunchResolver::resolve(arg_server);
    if(!command.isValid())
    {
        emit failed(command.error);
        return;
    }

    const int timeoutMs = qMax(1, arg_timeoutMs);
    m_stopTimeoutMs = qMin(timeoutMs, STOP_TIMEOUT_MS);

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

    //Start process to generate files with a bounded timeout
    m_timeoutTimer.start(timeoutMs);
    mp_process->start();
}

void ServerFilesGenerator::cancel()
{
    m_timeoutTimer.stop();
    m_startupCompleted = false;
    if(!mp_process) return;

    mp_process->disconnect(this);
    if(mp_process->state() != QProcess::NotRunning)
    {
        mp_process->kill();
        mp_process->waitForFinished(2000);
    }
    mp_process->deleteLater();
    mp_process = nullptr;
}

//---------------------------------------------------------------------------
// Private Slots
//---------------------------------------------------------------------------
void ServerFilesGenerator::ms_onProcessFinished(int arg_returnCode, QProcess::ExitStatus arg_status)
{
    m_timeoutTimer.stop();
    ms_onProcessReadyReadStandardOutput();
    if(!mp_process) return;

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

    m_timeoutTimer.stop();
    const QString reason = "Couldn't start Java: " + mp_process->errorString();
    mp_process->deleteLater();
    mp_process = nullptr;
    emit failed(reason);
}

void ServerFilesGenerator::ms_onProcessReadyReadStandardOutput()
{
    if(!mp_process) return;

    //A line can arrive split across reads, so wait for its end
    while(mp_process->canReadLine())
    {
        const QString line = QString::fromUtf8(mp_process->readLine()).trimmed();
        if(line.contains("Done (") && line.contains(")! For help, type"))
        {
            //Close the process and cap remaining wait so a stuck stop still times out
            m_startupCompleted = true;
            if(mp_process->state() != QProcess::NotRunning)
            {
                mp_process->write("stop\n");
                if(m_timeoutTimer.isActive() && m_timeoutTimer.remainingTime() > m_stopTimeoutMs)
                    m_timeoutTimer.start(m_stopTimeoutMs);
            }
        }
    }
}

void ServerFilesGenerator::ms_onTimeout()
{
    if(!mp_process) return;

    const bool completed = m_startupCompleted;
    cancel();
    emit failed(completed ? tr("Server did not stop after finishing setup (timed out).")
                          : tr("Server setup timed out before finishing."));
}
