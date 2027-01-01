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
// Macros
//---------------------------------------------------------------------------
#define STOP_GRACE_MS 30000
#define DESTRUCTOR_GRACE_MS 5000
#define KILL_WAIT_MS 1000
#define MAX_STDOUT_LINE_CHARS (64 * 1024)
#define STDOUT_COMPACT_OFFSET 4096

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerProcessHandler::ServerProcessHandler(Server &arg_server)
    : QObject(&arg_server), m_server(arg_server), m_stopTimer(this)
{
    m_stopTimer.setSingleShot(true);
}

ServerProcessHandler::~ServerProcessHandler()
{
    m_stopTimer.stop();
    // A parent's QObject teardown happens after Server's members are gone.
    // Never access m_server or emit process callbacks from this destructor.
    if(m_process && m_process->state() != QProcess::NotRunning)
    {
        m_process->disconnect(this);
        if(!m_stopRequested) m_process->write("stop\n");
        const int graceMs = m_stopRequested ? 0 : DESTRUCTOR_GRACE_MS;
        if(graceMs == 0 || !m_process->waitForFinished(graceMs))
        {
            m_process->kill();
            m_process->waitForFinished(KILL_WAIT_MS);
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
        ++m_generation;
        m_stopTimer.stop();
        m_stopTimer.disconnect(this);
        m_process->disconnect(this);
        m_stopRequested = false;
        m_stdoutLineBuffer.clear();
        m_stdoutOffset = 0;
        m_stdoutLineTruncated = false;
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

        //Connect process signals (keep errorOccurred connected so transient errors cannot silence later failures)
        QObject::connect(m_process.get(), &QProcess::finished,
                         this, &ServerProcessHandler::ms_onProcessFinished,
                         Qt::SingleShotConnection);

        QObject::connect(m_process.get(), &QProcess::errorOccurred,
                         this, &ServerProcessHandler::ms_onProcessError);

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
        // Guard against a quick restart firing an older stop timeout
        const quint64 generation = m_generation;
        m_stopTimer.disconnect(this);
        QObject::connect(&m_stopTimer, &QTimer::timeout, this, [this, generation]() {
            if(generation == m_generation && m_process && m_process->state() != QProcess::NotRunning)
                m_process->kill();
        });
        m_stopTimer.start(STOP_GRACE_MS);
    }
}

void ServerProcessHandler::stopAndWait()
{
    stop();
    // Used only when deleting a single server, where completion is required.
    if(m_process && m_process->state() != QProcess::NotRunning
       && !m_process->waitForFinished(STOP_GRACE_MS))
    {
        forceKill();
        m_process->waitForFinished(KILL_WAIT_MS);
    }
}

void ServerProcessHandler::forceKill()
{
    m_stopTimer.stop();
    if(m_process && m_process->state() != QProcess::NotRunning) m_process->kill();
}

void ServerProcessHandler::detachOnExit()
{
    ++m_generation;
    m_stopTimer.stop();
    m_stopTimer.disconnect(this);
    if(!m_process || m_process->state() == QProcess::NotRunning) return;
    // Only called during application exit. QProcess has no detach-running API:
    // relinquish its wrapper so its destructor cannot kill the child. The OS
    // reclaims the wrapper's handles/pipes when Hopper exits. Java survives EOF
    // on stdin and continues writing its own logs/latest.log.
    m_process->disconnect();
    m_server.playerActivity()->endSessions();
    (void)m_process.release();
}

bool ServerProcessHandler::isProcessRunning() const
{
    return m_process && m_process->state() != QProcess::NotRunning;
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
    ++m_generation;
    m_stopTimer.stop();
    m_stopTimer.disconnect(this);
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

void ServerProcessHandler::ms_onProcessError(QProcess::ProcessError arg_error)
{
    if(m_server.status() == Server::CRASHED || m_server.status() == Server::STOPPED) return;

    const QString message = tr("Server process error: %1").arg(m_process->errorString());
    if(arg_error == QProcess::FailedToStart)
    {
        ++m_generation;
        m_stopTimer.stop();
        mf_clearPlayers();
        qCCritical(SERVER) << "Server failed to start:" << m_server.name() << message;
        emit stdErrReady((message + '\n').toUtf8());
        m_server.setStatus(Server::CRASHED);
        emit serverCrashed();
        return;
    }

    if(arg_error == QProcess::WriteError)
    {
        //Transient stdin pipe failures (or writes while stopping) must not crash a running server
        qCWarning(SERVER) << "Server write error:" << m_server.name() << message;
        if(!m_stopRequested)
            emit stdErrReady((tr("Failed to send input to server: %1").arg(m_process->errorString()) + '\n').toUtf8());
        return;
    }

    //QProcess::Crashed is followed by finished(), which drains output and marks CRASHED once.
    //ReadError, Timedout, and UnknownError are non-fatal while the process remains alive.
    qCWarning(SERVER) << "Server process warning:" << m_server.name() << arg_error << message;
}

void ServerProcessHandler::ms_onProcessReadyReadStandardOutput()
{
    const QByteArray data = m_process->readAllStandardOutput();
    if(data.isEmpty()) return;

    m_stdoutLineBuffer += m_stdoutDecoder(data);
    qsizetype newline = m_stdoutLineBuffer.indexOf('\n', m_stdoutOffset);
    while(newline >= 0)
    {
        if(!m_stdoutLineTruncated)
        {
            QString line = m_stdoutLineBuffer.mid(m_stdoutOffset, newline - m_stdoutOffset);
            if(line.endsWith('\r')) line.chop(1);
            mf_processStdoutLine(line);
        }
        m_stdoutOffset = newline + 1;
        m_stdoutLineTruncated = false;
        newline = m_stdoutLineBuffer.indexOf('\n', m_stdoutOffset);
    }

    if(m_stdoutOffset == m_stdoutLineBuffer.size())
    {
        m_stdoutLineBuffer.clear();
        m_stdoutOffset = 0;
    }
    else if(m_stdoutOffset >= STDOUT_COMPACT_OFFSET && m_stdoutOffset * 2 >= m_stdoutLineBuffer.size())
    {
        m_stdoutLineBuffer.remove(0, m_stdoutOffset);
        m_stdoutOffset = 0;
    }
    else if(m_stdoutLineBuffer.size() - m_stdoutOffset > MAX_STDOUT_LINE_CHARS)
    {
        m_stdoutLineBuffer.clear();
        m_stdoutOffset = 0;
        m_stdoutLineTruncated = true;
    }

    emit stdOutReady(data);
}

void ServerProcessHandler::ms_onProcessReadyReadStandardError()
{
    emit stdErrReady(m_process->readAllStandardError());
}
