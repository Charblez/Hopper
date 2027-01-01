//---------------------------------------------------------------------------
// Filename: ServerFilesGenerator.h
// Author: Charles Bassani
// Description: Runs a new server once so it writes its own files,
//              then stops it
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QProcess>
#include <QTimer>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Server;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerFilesGenerator : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr int DEFAULT_TIMEOUT_MS = 180000;
    static constexpr int STOP_TIMEOUT_MS = 30000;

    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerFilesGenerator(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void start(const Server& arg_server, int arg_timeoutMs = DEFAULT_TIMEOUT_MS);

    //Kills the server without reporting a result
    void cancel();

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QProcess* mp_process = nullptr;
    QTimer m_timeoutTimer;
    int m_stopTimeoutMs = STOP_TIMEOUT_MS;
    bool m_startupCompleted = false;

private slots:
    //-----------------------------------------------------------------------
    // Private Slots
    //-----------------------------------------------------------------------
    void ms_onProcessFinished(int arg_returnCode, QProcess::ExitStatus arg_status);
    void ms_onProcessError();
    void ms_onProcessReadyReadStandardOutput();
    void ms_onTimeout();

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void generated();
    void failed(const QString& arg_reason);
};
