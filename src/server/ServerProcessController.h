//---------------------------------------------------------------------------
// Filename: ServerProcessController.h
// Author: Charles Bassani
// Description: Owns the running server processes and their console
//              output
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QObject>
#include <QString>
#include <memory>

#include "../server/ConsoleBufferHandler.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Server;
class ServerProcessHandler;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerProcessController : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr int DEFAULT_SHUTDOWN_GRACE_MS = 5000;
    static constexpr int SHUTDOWN_KILL_WAIT_MS = 1000;

    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerProcessController(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Processes, keyed by server id
    void start(Server& arg_server);
    void stop(const QString& arg_id);
    void stopAndWait(const QString& arg_id);
    void writeLine(const QString& arg_id, const QString& arg_line);
    void shutdown(int arg_graceMs = DEFAULT_SHUTDOWN_GRACE_MS);

    bool isRunning(const QString& arg_id) const;
    bool anyRunning() const;

    //Console output, which outlives the process that wrote it
    QString consoleText(const QString& arg_id) const;
    void clearConsole(const QString& arg_id);
    void removeConsole(const QString& arg_id);
    void removeAllConsoles();
    void applyConsoleLimit();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    int activeServers() const;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_onProcessEnded(const QString& arg_id);
    void mf_appendConsole(const QString& arg_id, const QByteArray& arg_data, bool arg_stderrStream);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QHash<QString, ServerProcessHandler*> m_processHandlerLUT;
    QHash<QString, std::shared_ptr<ConsoleBufferHandler>> m_consoleBuffers;
    int m_activeServers = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void activeServersChanged();
    void consoleChanged(const QString& arg_id);
    void stdOutReady(const QString& arg_id, const QByteArray& arg_data);
    void stdErrReady(const QString& arg_id, const QByteArray& arg_data);
};
