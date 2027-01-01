//---------------------------------------------------------------------------
// Filename: ServerProcessController.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerProcessController.h"
//---------------------------------------------------------------------------

#include <QEventLoop>
#include <QPointer>
#include <QTimer>
#include <algorithm>

#include "../core/SettingsManager.h"
#include "../server/Server.h"
#include "../server/ServerProcessHandler.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerProcessController::ServerProcessController(QObject* argp_parent)
    : QObject(argp_parent)
{
    m_consoleEmitTimer.setSingleShot(true);
    m_consoleEmitTimer.setInterval(CONSOLE_EMIT_INTERVAL_MS);
    QObject::connect(&m_consoleEmitTimer, &QTimer::timeout,
                     this, &ServerProcessController::mf_flushAllConsoles);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ServerProcessController::start(Server& arg_server)
{
    const QString id = arg_server.id();
    if(m_processHandlerLUT.contains(id)) return;

    //The handler ignores other states, so it would never finish or leave the LUT
    if(arg_server.modpackInstalling()
       || (arg_server.status() != Server::STOPPED && arg_server.status() != Server::CRASHED)) return;

    //Create handler and put into LUT
    ServerProcessHandler* p_sph = new ServerProcessHandler(arg_server);
    m_processHandlerLUT.insert(id, p_sph);

    //Connect signals
    QObject::connect(p_sph, &ServerProcessHandler::stdOutReady,
                     this, [this, id](const QByteArray& arg_data)
    {
        mf_appendConsole(id, arg_data, false);
        emit stdOutReady(id, arg_data);
    });

    QObject::connect(p_sph, &ServerProcessHandler::stdErrReady,
                     this, [this, id](const QByteArray& arg_data)
    {
        mf_appendConsole(id, arg_data, true);
        emit stdErrReady(id, arg_data);
    });

    QObject::connect(p_sph, &ServerProcessHandler::serverCrashed,
                     this, [this, id]() { mf_onProcessEnded(id); });
    QObject::connect(p_sph, &ServerProcessHandler::serverStopped,
                     this, [this, id]() { mf_onProcessEnded(id); });

    //Count before starting, since a launch failure can arrive immediately
    m_activeServers++;
    emit activeServersChanged();
    p_sph->start();
}

void ServerProcessController::stop(const QString& arg_id)
{
    mf_flushConsole(arg_id);
    //Cleanup happens in mf_onProcessEnded
    if(ServerProcessHandler* p_sph = m_processHandlerLUT.value(arg_id)) p_sph->stop();
}

void ServerProcessController::stopAndWait(const QString& arg_id)
{
    if(ServerProcessHandler* p_sph = m_processHandlerLUT.value(arg_id)) p_sph->stopAndWait();
    mf_flushConsole(arg_id);
}

void ServerProcessController::writeLine(const QString& arg_id, const QString& arg_line)
{
    ServerProcessHandler* p_sph = m_processHandlerLUT.value(arg_id);
    if(!p_sph) return;

    const QString trimmed = arg_line.trimmed();
    if(!trimmed.isEmpty() && p_sph->writeLine(trimmed))
    {
        mf_appendConsole(arg_id, (QStringLiteral("> ") + trimmed + '\n').toUtf8(), false);
        mf_flushConsole(arg_id);
    }
}

void ServerProcessController::shutdown(int arg_graceMs)
{
    mf_flushAllConsoles();
    const auto handlers = m_processHandlerLUT.values();
    if(handlers.isEmpty()) return;

    //Initiate detach or stop across all running servers in parallel
    const bool detach = SettingsManager::instance().appSettings()->detachServersOnClose();
    QList<QPointer<ServerProcessHandler>> stopping;
    for(ServerProcessHandler* p_sph : handlers)
    {
        if(detach) p_sph->detachOnExit();
        else
        {
            p_sph->stop();
            stopping.append(p_sph);
        }
    }
    if(stopping.isEmpty()) return;

    const auto waitAll = [this, &stopping](int arg_timeoutMs)
    {
        const auto hasRunning = [&stopping]()
        {
            return std::any_of(stopping.cbegin(), stopping.cend(),
                               [](const QPointer<ServerProcessHandler>& arg_sph)
            {
                return arg_sph && arg_sph->isProcessRunning();
            });
        };
        if(!hasRunning()) return;

        QEventLoop loop;
        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
        const QMetaObject::Connection conn = QObject::connect(
            this, &ServerProcessController::activeServersChanged, &loop,
            [&loop, &hasRunning]() { if(!hasRunning()) loop.quit(); });
        timer.start(qMax(1, arg_timeoutMs));
        //Keep UI/process events alive while blocking new user input mid-quit
        loop.exec(QEventLoop::ExcludeUserInputEvents);
        QObject::disconnect(conn);
    };

    waitAll(arg_graceMs);

    bool killedAny = false;
    for(const QPointer<ServerProcessHandler>& p_sph : std::as_const(stopping))
    {
        if(p_sph && p_sph->isProcessRunning())
        {
            p_sph->forceKill();
            killedAny = true;
        }
    }
    if(killedAny) waitAll(SHUTDOWN_KILL_WAIT_MS);
}

bool ServerProcessController::isRunning(const QString& arg_id) const
{
    return m_processHandlerLUT.contains(arg_id);
}

bool ServerProcessController::anyRunning() const
{
    return !m_processHandlerLUT.isEmpty();
}

QString ServerProcessController::consoleText(const QString& arg_id) const
{
    const auto buffer = m_consoleBuffers.value(arg_id);
    return buffer ? buffer->text() : QString();
}

ConsoleBufferHandler::Delta ServerProcessController::consoleDelta(const QString& arg_id,
                                                                  quint64 arg_generation,
                                                                  quint64 arg_sinceWritten,
                                                                  quint64 arg_sinceTrimmedLines) const
{
    const auto buffer = m_consoleBuffers.value(arg_id);
    if(!buffer)
    {
        ConsoleBufferHandler::Delta empty;
        empty.reset = (arg_generation != 0 || arg_sinceWritten != 0 || arg_sinceTrimmedLines != 0);
        return empty;
    }
    return buffer->readSince(arg_generation, arg_sinceWritten, arg_sinceTrimmedLines);
}

void ServerProcessController::clearConsole(const QString& arg_id)
{
    m_dirtyConsoles.remove(arg_id);
    if(m_dirtyConsoles.isEmpty()) m_consoleEmitTimer.stop();
    auto it = m_consoleBuffers.find(arg_id);
    if(it != m_consoleBuffers.end() && it.value())
    {
        it.value()->clear();
        emit consoleChanged(arg_id);
    }
}

void ServerProcessController::removeConsole(const QString& arg_id)
{
    m_dirtyConsoles.remove(arg_id);
    if(m_dirtyConsoles.isEmpty()) m_consoleEmitTimer.stop();
    m_consoleBuffers.remove(arg_id);
}

void ServerProcessController::removeAllConsoles()
{
    m_dirtyConsoles.clear();
    m_consoleEmitTimer.stop();
    m_consoleBuffers.clear();
}

void ServerProcessController::applyConsoleLimit()
{
    const int limit = SettingsManager::instance().appSettings()->consoleLinesBufferLimit();
    for(auto it = m_consoleBuffers.begin(); it != m_consoleBuffers.end(); ++it)
    {
        it.value()->setLimit(limit);
        m_dirtyConsoles.remove(it.key());
        emit consoleChanged(it.key());
    }
    if(m_dirtyConsoles.isEmpty()) m_consoleEmitTimer.stop();
}

void ServerProcessController::flushConsoleSignals()
{
    mf_flushAllConsoles();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
int ServerProcessController::activeServers() const { return m_activeServers; }

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ServerProcessController::mf_onProcessEnded(const QString& arg_id)
{
    mf_flushConsole(arg_id);
    ServerProcessHandler* p_sph = m_processHandlerLUT.take(arg_id);
    if(!p_sph) return;

    p_sph->deleteLater();
    if(m_activeServers > 0)
    {
        m_activeServers--;
        emit activeServersChanged();
    }
}

void ServerProcessController::mf_appendConsole(const QString& arg_id, const QByteArray& arg_data, bool arg_stderrStream)
{
    auto& buffer = m_consoleBuffers[arg_id];
    if(!buffer) buffer = std::make_shared<ConsoleBufferHandler>();
    buffer->setLimit(SettingsManager::instance().appSettings()->consoleLinesBufferLimit());
    buffer->append(arg_data, arg_stderrStream);
    m_dirtyConsoles.insert(arg_id);
    if(!m_consoleEmitTimer.isActive()) m_consoleEmitTimer.start();
}

void ServerProcessController::mf_flushConsole(const QString& arg_id)
{
    if(m_dirtyConsoles.remove(arg_id))
        emit consoleChanged(arg_id);
    if(m_dirtyConsoles.isEmpty()) m_consoleEmitTimer.stop();
}

void ServerProcessController::mf_flushAllConsoles()
{
    m_consoleEmitTimer.stop();
    if(m_dirtyConsoles.isEmpty()) return;
    const QSet<QString> dirty = std::exchange(m_dirtyConsoles, {});
    for(const QString& id : dirty) emit consoleChanged(id);
}
