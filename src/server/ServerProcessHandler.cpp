//---------------------------------------------------------------------------
// Filename: ServerProcessHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerProcessHandler.h"
//---------------------------------------------------------------------------

#include <QTimer>

#include "src/core/Logging.h"
#include "src/players/PlayerActivity.h"
#include "src/players/PlayerLogLine.h"
#include "src/server/ServerLaunchResolver.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerProcessHandler::ServerProcessHandler(Server &arg_server)
    : QObject(&arg_server), m_server(arg_server)
{
    // QObject parent ownership handles destruction.
}

ServerProcessHandler::~ServerProcessHandler()
{
    // A parent's QObject teardown happens after Server's members are gone.
    // Never access m_server or emit process callbacks from this destructor.
    if(m_process && m_process->state() != QProcess::NotRunning)
    {
        m_process->disconnect(this);
        m_process->write("stop\n");
        if(!m_process->waitForFinished(30000))
        {
            m_process->kill();
            m_process->waitForFinished(1000);
        }
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ServerProcessHandler::start()
{
    if(m_server.status() == Server::STOPPED || m_server.status() == Server::CRASHED)
    {
        m_stopRequested = false;
        m_stdoutLineBuffer.clear();
        mf_clearPlayers();
        //Announcement + handling
        qCDebug(SERVER) << "Server starting:" << m_server.name();
        m_server.setStatus(Server::STARTING);
        emit serverStarting();

        //Generate java arguments for the flavor's launch target
        const ServerLaunchCommand command = ServerLaunchResolver::resolve(m_server);
        if(!command.isValid())
        {
            qCCritical(SERVER) << m_server.name() << command.error;
            emit stdErrReady((command.error + '\n').toUtf8());
            m_server.setStatus(Server::CRASHED);
            emit serverCrashed();
            return;
        }

        //Set process options
        m_process->setWorkingDirectory(m_server.serverDir().absolutePath());
        m_process->setArguments(command.arguments);
        m_process->setProgram(command.program);
#ifdef Q_OS_UNIX
        m_process->setUnixProcessParameters(QProcess::UnixProcessFlag::CreateNewSession);
#endif

        //Connect process signals
        QObject::connect(m_process.get(), &QProcess::finished,
                         this, &ServerProcessHandler::ms_onProcessFinished,
                         Qt::SingleShotConnection);

        QObject::connect(m_process.get(), &QProcess::errorOccurred,
                         this, &ServerProcessHandler::ms_onProcessError,
                         Qt::SingleShotConnection);

        QObject::connect(m_process.get(), &QProcess::readyReadStandardOutput,
                         this, &ServerProcessHandler::ms_onProcessReadyReadStandardOutput);

        QObject::connect(m_process.get(), &QProcess::readyReadStandardError,
                         this, &ServerProcessHandler::ms_onProcessReadyReadStandardError);

        //start the process
        m_process->open();
    }
}

bool ServerProcessHandler::writeLine(const QString &arg_line)
{
    if(m_process && m_server.status() == Server::RUNNING)
    {
        //If empty do nothing
        if(arg_line.length() == 0) return true;

        return m_process->write(arg_line.toUtf8() + '\n') != -1;
    }

    return false;
}

void ServerProcessHandler::stop()
{
    if(m_process && m_process->state() != QProcess::NotRunning && !m_stopRequested)
    {
        m_stopRequested = true;
        //Announcement + handling
        qCDebug(SERVER) << "Server stopping:" << m_server.name();
        m_server.setStatus(Server::STOPPING);
        emit serverStopping();

        m_process->write("stop\n");
        // Keep the UI event loop running while Java saves its world.
        QTimer::singleShot(30000, this, [this]() {
            if(m_process && m_process->state() != QProcess::NotRunning) m_process->kill();
        });
    }
}

void ServerProcessHandler::stopAndWait()
{
    stop();
    // Used only when quitting or deleting a server, where completion is required.
    if(m_process && m_process->state() != QProcess::NotRunning
       && !m_process->waitForFinished(30000))
    {
        m_process->kill();
        m_process->waitForFinished(1000);
    }
}

void ServerProcessHandler::detachOnExit()
{
    if(!m_process || m_process->state() == QProcess::NotRunning) return;
    // Only called during application exit. QProcess has no detach-running API:
    // relinquish its wrapper so its destructor cannot kill the child. The OS
    // reclaims the wrapper's handles/pipes when Hopper exits. Java survives EOF
    // on stdin and continues writing its own logs/latest.log.
    m_process->disconnect();
    m_server.playerActivity()->endSessions();
    (void)m_process.release();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ServerProcessHandler::mf_processStdoutLine(const QString& arg_line)
{
    const QString trimmed = arg_line.trimmed();
    if(m_server.status() == Server::STARTING
       && trimmed.contains("Done (") && trimmed.contains(")! For help, type"))
    {
        //Announcement + handling
        qCDebug(SERVER) << "Server started:" << m_server.name();
        m_server.setStatus(Server::RUNNING);
        emit serverStarted();
    }

    const PlayerLogLine playerLine = PlayerLogLine::parse(trimmed);
    m_server.playerActivity()->processLine(playerLine);
    if(m_playerTracker.processLine(playerLine))
        m_server.setOnlinePlayers(m_playerTracker.onlinePlayers());
}

void ServerProcessHandler::mf_clearPlayers()
{
    m_playerTracker.clear();
    m_server.setOnlinePlayers({});
}

//---------------------------------------------------------------------------
// Private Slots
//---------------------------------------------------------------------------
void ServerProcessHandler::ms_onProcessFinished(int arg_returnCode, QProcess::ExitStatus arg_error)
{
    // Preserve final diagnostics before the manager schedules our deletion.
    ms_onProcessReadyReadStandardOutput();
    ms_onProcessReadyReadStandardError();
    mf_clearPlayers();    //A crash leaves no "left the game" behind
    if(m_server.status() == Server::CRASHED) return;
    if(arg_error != QProcess::NormalExit || arg_returnCode != 0
       || m_server.status() == Server::STARTING)
    {
        const QString message = tr("Server process exited with code %1%2.")
            .arg(arg_returnCode)
            .arg(m_server.status() == Server::STARTING ? tr(" before startup completed") : QString());
        qCCritical(SERVER) << m_server.name() << message;
        emit stdErrReady((message + '\n').toUtf8());
        m_server.setStatus(Server::CRASHED);
        emit serverCrashed();
    }
    else
    {
        //Announcement + handling
        qCDebug(SERVER) << "Server stopped:" << m_server.name();
        m_server.setStatus(Server::STOPPED);
        emit serverStopped();
    }
}

void ServerProcessHandler::ms_onProcessError()
{
    if(m_server.status() == Server::CRASHED) return;
    //Announcement + handling
    const QString message = tr("Server process error: %1").arg(m_process->errorString());
    qCCritical(SERVER) << "Server crashed:" << m_server.name() << message;
    emit stdErrReady((message + '\n').toUtf8());
    m_server.setStatus(Server::CRASHED);
    emit serverCrashed();
}

void ServerProcessHandler::ms_onProcessReadyReadStandardOutput()
{
    const QByteArray data = m_process->readAllStandardOutput();
    if(data.isEmpty()) return;

    m_stdoutLineBuffer += m_stdoutDecoder(data);
    qsizetype newline = m_stdoutLineBuffer.indexOf('\n');
    while(newline >= 0)
    {
        QString line = m_stdoutLineBuffer.left(newline);
        m_stdoutLineBuffer.remove(0, newline + 1);
        if(line.endsWith('\r')) line.chop(1);
        mf_processStdoutLine(line);
        newline = m_stdoutLineBuffer.indexOf('\n');
    }

    emit stdOutReady(data);
}

void ServerProcessHandler::ms_onProcessReadyReadStandardError()
{
    emit stdErrReady(m_process->readAllStandardError());
}
