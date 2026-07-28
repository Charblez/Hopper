//---------------------------------------------------------------------------
// Filename: ServerProcessHandler.h
// Author: Charles Bassani
// Description: Handles specific server process lifetime
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QProcess>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerProcessHandler : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerProcessHandler(Server& arg_server);
    ~ServerProcessHandler();

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void start();
    bool writeLine(const QString& arg_line);
    void stop();

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QProcess m_process;
    Server& m_server;

private slots:
    //-----------------------------------------------------------------------
    // Private Slots
    //-----------------------------------------------------------------------
    void ms_onProcessFinished(int arg_returnCode, QProcess::ExitStatus arg_error);
    void ms_onProcessError();
    void ms_onProcessReadyReadStandardOutput();
    void ms_onProcessReadyReadStandardError();

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverStarting();
    void serverStarted();
    void serverStopping();
    void serverStopped();
    void serverCrashed();
    void serverPaused();
    void stdOutReady(const QByteArray& arg_data);
    void stdErrReady(const QByteArray& arg_data);
};
