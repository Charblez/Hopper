//---------------------------------------------------------------------------
// Filename: ClientLauncher.h
// Author: Charles Bassani
// Description: Prepares one client, starts the game and watches it until it
//              closes
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QFile>
#include <QObject>
#include <QProcess>
#include <memory>

#include "ClientInstaller.h"
#include "ClientLaunchResolver.h"
#include "ServerModsCopier.h"
#include "../account/PlayerSession.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Client;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientLauncher : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    //Lives as long as the client it belongs to
    explicit ClientLauncher(Client& arg_client);
    ~ClientLauncher() override;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Downloads the files without starting the game, after copying the mods
    //from arg_serverMods when given
    void install(const QString& arg_serverMods = QString());

    //Downloads what is missing, then starts the game
    void launch(const QString& arg_joinAddress = QString());

    //Stops preparing, or asks the game to close
    void stop();

    //Also waits for the game to be gone; false when it survived
    bool stopAndWait();

    //Leaves a running game open when Hopper quits
    void detachOnExit();

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_prepare();
    void mf_cancelPreparing();
    void mf_requestSession();
    void mf_start(const PlayerSession& arg_session);
    void mf_fail(const QString& arg_reason);
    void mf_setProgress(qint64 arg_done, qint64 arg_total);

    //Writes whole lines to logs/launcher.log, without the player's token
    void mf_writeOutput(bool arg_last);

    //-----------------------------------------------------------------------
    // Private Slots
    //-----------------------------------------------------------------------
private slots:
    void ms_onInstalled(const ClientInstallation& arg_installation);
    void ms_onProcessFinished(int arg_exitCode, QProcess::ExitStatus arg_status);
    void ms_onProcessError(QProcess::ProcessError arg_error);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    Client& m_client;
    ClientInstaller m_installer;
    ServerModsCopier m_modsCopier;
    ClientInstallation m_installation;
    ClientLaunchCommand m_command;
    std::unique_ptr<QProcess> mp_process;
    QFile m_log;
    QByteArray m_output;
    QString m_joinAddress;
    bool m_launching = false;
    bool m_stopRequested = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    //What to save changed, such as the loader version that was installed
    void metadataChanged();

    //The game isn't running any more
    void closed();

    //Couldn't prepare or start, or the game crashed
    void failed(const QString& arg_reason);
};
