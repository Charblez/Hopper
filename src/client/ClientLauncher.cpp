//---------------------------------------------------------------------------
// Filename: ClientLauncher.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientLauncher.h"
//---------------------------------------------------------------------------

#include <QTimer>

#include "Client.h"
#include "../account/AccountManager.h"
#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define CLOSE_TIMEOUT_MS 20000

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ClientLauncher::ClientLauncher(Client& arg_client)
    : QObject(&arg_client), m_client(arg_client), m_installer(this), m_modsCopier(this)
{
    QObject::connect(&m_installer, &ClientInstaller::statusChanged, &m_client, &Client::setStatusMessage);
    QObject::connect(&m_installer, &ClientInstaller::progress, this, &ClientLauncher::mf_setProgress);
    QObject::connect(&m_installer, &ClientInstaller::finished, this, &ClientLauncher::ms_onInstalled);
    QObject::connect(&m_installer, &ClientInstaller::failed, this, &ClientLauncher::mf_fail);
    QObject::connect(&m_modsCopier, &ServerModsCopier::progress, this, &ClientLauncher::mf_setProgress);
    QObject::connect(&m_modsCopier, &ServerModsCopier::finished, this, &ClientLauncher::mf_prepare);
    QObject::connect(&m_modsCopier, &ServerModsCopier::failed, this, &ClientLauncher::mf_fail);
}

ClientLauncher::~ClientLauncher()
{
    //The client's own members are gone by now, so nothing may call back
    if(mp_process) mp_process->disconnect(this);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ClientLauncher::install(const QString& arg_serverMods)
{
    if(m_client.busy()) return;
    m_launching = false;
    m_client.setProgress(-1);
    m_client.setStatusMessage(QString());
    m_client.setStatus(Client::PREPARING);
    if(arg_serverMods.isEmpty())
    {
        mf_prepare();
        return;
    }
    m_client.setStatusMessage(tr("Copying mods"));
    m_modsCopier.start(QDir(arg_serverMods), QDir(m_client.dir().filePath(m_client.flavorInfo().contentDirName())));
}

void ClientLauncher::launch(const QString& arg_joinAddress)
{
    if(m_client.busy()) return;
    m_launching = true;
    m_joinAddress = arg_joinAddress;
    m_client.setProgress(-1);
    m_client.setStatusMessage(QString());
    m_client.setStatus(Client::PREPARING);
    mf_prepare();
}

void ClientLauncher::stop()
{
    if(m_client.status() == Client::PREPARING) mf_cancelPreparing();
    else if(m_client.status() == Client::RUNNING && !m_stopRequested)
    {
        //Closing the window saves an open world first
        m_stopRequested = true;
        mp_process->terminate();
        QTimer::singleShot(CLOSE_TIMEOUT_MS, mp_process.get(), &QProcess::kill);
    }
}

bool ClientLauncher::stopAndWait()
{
    stop();
    if(!mp_process || mp_process->state() == QProcess::NotRunning) return true;
    if(mp_process->waitForFinished(CLOSE_TIMEOUT_MS)) return true;
    mp_process->kill();
    return mp_process->waitForFinished(1000);
}

void ClientLauncher::detachOnExit()
{
    mf_cancelPreparing();
    if(!mp_process || mp_process->state() == QProcess::NotRunning) return;

    //As ServerProcessHandler does: QProcess would kill the game when destroyed
    mp_process->disconnect();
    (void)mp_process.release();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ClientLauncher::mf_prepare()
{
    m_installer.start({m_client.versionInfo().version, m_client.flavorInfo(), m_client.javaBinary()});
}

void ClientLauncher::mf_cancelPreparing()
{
    if(m_client.status() != Client::PREPARING) return;
    AccountManager::instance().disconnect(this);
    m_modsCopier.cancel();
    m_installer.cancel();
    if(mp_process)
    {
        mp_process->disconnect(this);
        mp_process.reset();
    }
    m_client.setStatusMessage(QString());
    m_client.setStatus(Client::STOPPED);
}

void ClientLauncher::mf_requestSession()
{
    //Every launcher hears the answer, so listen only while waiting for it
    AccountManager& account = AccountManager::instance();
    QObject::connect(&account, &AccountManager::sessionReady, this, [this](const PlayerSession& arg_session) {
        AccountManager::instance().disconnect(this);
        mf_start(arg_session);
    });
    QObject::connect(&account, &AccountManager::sessionFailed, this, [this](const QString& arg_reason) {
        AccountManager::instance().disconnect(this);
        mf_fail(arg_reason);
    });
    m_client.setProgress(-1);
    m_client.setStatusMessage(tr("Signing in"));
    account.requestSession();
}

void ClientLauncher::mf_start(const PlayerSession& arg_session)
{
    m_client.setStatusMessage(tr("Starting Minecraft"));
    const ClientLaunchCommand command = ClientLaunchResolver::resolve(m_client, m_installation, arg_session, m_joinAddress);
    if(!command.isValid())
    {
        mf_fail(command.error);
        return;
    }

    m_client.dir().mkpath("logs");
    m_log.setFileName(m_client.dir().filePath("logs/launcher.log"));
    if(!m_log.open(QIODevice::WriteOnly)) qCWarning(CLIENT) << "No launcher log for" << m_client.name() << m_log.errorString();
    else m_log.write(command.redacted().toUtf8() + "\n\n");

    m_command = command;
    m_output.clear();
    m_stopRequested = false;

    mp_process = std::make_unique<QProcess>();
    mp_process->setWorkingDirectory(m_client.dir().absolutePath());
    mp_process->setProgram(command.program);
    mp_process->setArguments(command.arguments);
    mp_process->setProcessChannelMode(QProcess::MergedChannels);
    mp_process->setStandardInputFile(QProcess::nullDevice());
#ifdef Q_OS_UNIX
    mp_process->setUnixProcessParameters(QProcess::UnixProcessFlag::CreateNewSession);
#endif
    QObject::connect(mp_process.get(), &QProcess::started, this, [this]() {
        qCDebug(CLIENT) << "Started" << m_client.name();
        m_client.setStatusMessage(QString());
        m_client.setStatus(Client::RUNNING);
    });
    QObject::connect(mp_process.get(), &QProcess::readyReadStandardOutput, this, [this]() { mf_writeOutput(false); });
    QObject::connect(mp_process.get(), &QProcess::finished, this, &ClientLauncher::ms_onProcessFinished);
    QObject::connect(mp_process.get(), &QProcess::errorOccurred, this, &ClientLauncher::ms_onProcessError);
    mp_process->start(QIODevice::ReadOnly);
}

void ClientLauncher::mf_fail(const QString& arg_reason)
{
    qCWarning(CLIENT) << m_client.name() << arg_reason;
    m_client.setStatusMessage(arg_reason);
    m_client.setStatus(Client::STOPPED);
    emit failed(arg_reason);
}

void ClientLauncher::mf_setProgress(qint64 arg_done, qint64 arg_total)
{
    m_client.setProgress(arg_total > 0 ? static_cast<qreal>(arg_done) / static_cast<qreal>(arg_total) : -1);
}

void ClientLauncher::mf_writeOutput(bool arg_last)
{
    m_output += mp_process->readAllStandardOutput();
    const qsizetype end = arg_last ? m_output.size() : m_output.lastIndexOf('\n') + 1;
    if(end == 0 || !m_log.isOpen()) return;

    //Some old versions print the token
    m_log.write(m_command.redacted(m_output.left(end)));
    m_output.remove(0, end);
    m_log.flush();
}

//---------------------------------------------------------------------------
// Private Slots
//---------------------------------------------------------------------------
void ClientLauncher::ms_onInstalled(const ClientInstallation& arg_installation)
{
    m_installation = arg_installation;
    if(arg_installation.flavorInfo != m_client.flavorInfo())
    {
        m_client.setFlavorInfo(arg_installation.flavorInfo);
        emit metadataChanged();
    }
    if(m_launching)
    {
        mf_requestSession();
        return;
    }
    m_client.setStatusMessage(QString());
    m_client.setStatus(Client::STOPPED);
}

void ClientLauncher::ms_onProcessFinished(int arg_exitCode, QProcess::ExitStatus arg_status)
{
    mf_writeOutput(true);
    m_log.close();
    const bool crashed = !m_stopRequested && (arg_status != QProcess::NormalExit || arg_exitCode != 0);
    qCDebug(CLIENT) << m_client.name() << "closed with code" << arg_exitCode;
    if(crashed)
    {
        const QString reason = tr("Minecraft closed with error %1. Its logs are under Files.").arg(arg_exitCode);
        m_client.setStatusMessage(reason);
        m_client.setStatus(Client::CRASHED);
        emit failed(reason);
    }
    else m_client.setStatus(Client::STOPPED);
    emit closed();
}

void ClientLauncher::ms_onProcessError(QProcess::ProcessError arg_error)
{
    //Everything else also ends the process, which ms_onProcessFinished handles
    if(arg_error != QProcess::FailedToStart) return;
    m_log.close();
    mf_fail(tr("Java couldn't be started: %1").arg(mp_process->errorString()));
}
