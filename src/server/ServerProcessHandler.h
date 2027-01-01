//---------------------------------------------------------------------------
// Filename: ServerProcessHandler.h
// Author: Charles Bassani
// Description: Handles specific server process lifetime
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QProcess>
#include <QStringDecoder>
#include <QTimer>
#include <memory>

#include "../server/Server.h"
#include "../server/ServerPlayerTracker.h"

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
    void stopAndWait();
    void forceKill();
    void detachOnExit();
    bool isProcessRunning() const;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_processStdoutLine(const QString& arg_line);
    void mf_clearPlayers();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    std::unique_ptr<QProcess> m_process = std::make_unique<QProcess>();
    Server& m_server;
    QTimer m_stopTimer;
    quint64 m_generation = 0;
    bool m_stopRequested = false;
    QStringDecoder m_stdoutDecoder{QStringDecoder::Utf8};
    QString m_stdoutLineBuffer;
    qsizetype m_stdoutOffset = 0;
    bool m_stdoutLineTruncated = false;
    ServerPlayerTracker m_playerTracker;

private slots:
    //-----------------------------------------------------------------------
    // Private Slots
    //-----------------------------------------------------------------------
    void ms_onProcessFinished(int arg_returnCode, QProcess::ExitStatus arg_error);
    void ms_onProcessError(QProcess::ProcessError arg_error);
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
    void stdOutReady(const QByteArray& arg_data);
    void stdErrReady(const QByteArray& arg_data);
};
