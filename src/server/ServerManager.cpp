//---------------------------------------------------------------------------
// Filename: ServerManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerManager.h"
//---------------------------------------------------------------------------

#include <QClipboard>
#include <QGuiApplication>
#include <QProcess>
#include <utility>

#include "../core/Logging.h"
#include "../core/SettingsManager.h"
#include "../server/JsonServerMetadataHandler.h"
#include "../server/ServerCreationHandler.h"
#include "../server/ServerFetcher.h"
#include "../server/ServerFileActions.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
ServerManager &ServerManager::instance()
{
    static ServerManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ServerManager::createServer(const QString& arg_serverName,
                                 const VersionInfo& arg_version,
                                 const FlavorInfo::eFlavors arg_flavor,
                                 const int arg_build,
                                 const QString& arg_loader,
                                 const QString& arg_installer,
                                 const QUrl arg_iconPath,
                                 const int arg_javaXms,
                                 const int arg_javaXmx,
                                 const QString& arg_javaArgs,
                                 const QString& arg_javaBinary)
{
    FlavorInfo info = {.flavor = arg_flavor, .build = arg_build, .loader = arg_loader, .installer = arg_installer};

    ServerCreationHandler* p_sch = new ServerCreationHandler(this);
    Server* p_server = p_sch->create(arg_serverName, arg_version, info, arg_iconPath,
                                     arg_javaXms, arg_javaXmx, QProcess::splitCommand(arg_javaArgs), arg_javaBinary);

    if(!p_server)
    {
        p_sch->deleteLater();
        return;
    }

    QString id = p_server->id();

    //Connect signals
    QObject::connect(p_sch, &ServerCreationHandler::creationProgress,
                     this, [this,id](const QString& arg_status, int arg_percentage){
        emit creationProgress(id, arg_status, arg_percentage);
    });

    QObject::connect(p_sch, &ServerCreationHandler::pendingEulaSignage,
                     this, [this, id](){
        emit pendingEULASignage(id);
    });

    QObject::connect(p_sch, &ServerCreationHandler::serverCreated,
                     this, [this, id, p_sch](){
        emit serverCreated(id);
        m_creationHandlerLUT.remove(id);
        p_sch->deleteLater();
    });

    QObject::connect(p_sch, &ServerCreationHandler::serverCreationFailed,
                     this, [this, id, p_sch](const QString& arg_reason){
        emit serverCreationFailed(id, arg_reason);
        m_creationHandlerLUT.remove(id);
        p_sch->deleteLater();
    });

    //Put into LUTs and model
    m_creationHandlerLUT.insert(id, p_sch);
    m_serverLUT.insert(id, p_server);
    m_serverListModel.addServer(p_server);
    mf_updateTotalServers();
}

void ServerManager::cancelServerCreation(const QString &arg_id)
{
    if(m_creationHandlerLUT.contains(arg_id))
    {
        //Cancel creation and remove from LUT
        ServerCreationHandler* p_sch = m_creationHandlerLUT.take(arg_id);
        p_sch->cancel();
        p_sch->deleteLater();

        mf_removeServer(arg_id);
    }
}

void ServerManager::signServerEULA(const QString &arg_id)
{
    if(ServerCreationHandler* p_sch = m_creationHandlerLUT.value(arg_id))
    {
        if(p_sch->pendingEULA()) p_sch->signEULA();
    }
    else if(const Server* p_server = m_serverLUT.value(arg_id))
    {
        QString error;
        if(!ServerFileActions::signEula(p_server->serverDir(), error))
            qCCritical(SERVER) << error << ":" << p_server->name();
    }
}

bool ServerManager::renameServer(const QString& arg_id, const QString& arg_name)
{
    Server* server = m_serverLUT.value(arg_id);
    const QString name = arg_name.trimmed();
    if(!server) return mf_actionFailed(arg_id, "rename", tr("Server not found."));
    if(name.isEmpty()) return mf_actionFailed(arg_id, "rename", tr("Server name cannot be empty."));
    if(name.compare(server->name(), Qt::CaseInsensitive) != 0
       && m_serverListModel.containsName(name))
        return mf_actionFailed(arg_id, "rename", tr("A server with that name already exists."));

    QString error;
    if(!ServerFileActions::rename(*server, name, error)) return mf_actionFailed(arg_id, "rename", error);

    emit serverActionFinished(arg_id, "rename", true, tr("Server renamed."));
    return true;
}

bool ServerManager::changeServerIcon(const QString& arg_id, const QUrl& arg_iconPath)
{
    Server* server = m_serverLUT.value(arg_id);
    if(!server) return mf_actionFailed(arg_id, "icon", tr("Server not found."));

    QString error;
    if(!ServerFileActions::writeIcons(server->serverDir(), arg_iconPath, error))
        return mf_actionFailed(arg_id, "icon", error);

    server->setHasIcon(true);
    server->refreshIcon();
    emit serverActionFinished(arg_id, "icon", true, tr("Server icon updated."));
    return true;
}

bool ServerManager::resetWorld(const QString& arg_id, const QString& arg_confirmation)
{
    Server* server = m_serverLUT.value(arg_id);
    if(!server) return mf_actionFailed(arg_id, "resetWorld", tr("Server not found."));
    if(arg_confirmation != server->name())
        return mf_actionFailed(arg_id, "resetWorld", tr("The confirmation name does not match."));
    if(m_processController.isRunning(arg_id) || m_creationHandlerLUT.contains(arg_id))
        return mf_actionFailed(arg_id, "resetWorld", tr("Stop the server before resetting its world."));
    if(server->modpackInstalling())
        return mf_actionFailed(arg_id, "resetWorld", tr("Wait for the modpack install to finish."));

    QString error;
    if(!ServerFileActions::resetWorld(server->serverDir(), error))
        return mf_actionFailed(arg_id, "resetWorld", error);

    emit serverActionFinished(arg_id, "resetWorld", true,
                              tr("World reset. A fresh world will be generated on the next start."));
    return true;
}

bool ServerManager::deleteServer(const QString &arg_id, const QString& arg_confirmation)
{
    Server* p_server = m_serverLUT.value(arg_id);
    if(!p_server) return mf_actionFailed(arg_id, "delete", tr("Server not found."));
    if(arg_confirmation != p_server->name())
        return mf_actionFailed(arg_id, "delete", tr("The confirmation name does not match."));

    if(p_server->modpackInstalling())
        return mf_actionFailed(arg_id, "delete", tr("Wait for the modpack install to finish."));

    //The creation handler still writes to the server and its folder
    if(m_creationHandlerLUT.contains(arg_id))
    {
        cancelServerCreation(arg_id);
        emit serverActionFinished(arg_id, "delete", true, tr("Server deleted."));
        return true;
    }

    //Never remove the folder of a process that survived being killed
    m_processController.stopAndWait(arg_id);
    if(m_processController.isRunning(arg_id))
        return mf_actionFailed(arg_id, "delete", tr("The server could not be stopped."));

    if(m_serverLUT.contains(arg_id))
    {
        //Remove folder recursively
        if(!p_server->serverDir().removeRecursively())
            return mf_actionFailed(arg_id, "delete", tr("The server folder could not be removed."));
        mf_removeServer(arg_id);
        emit serverActionFinished(arg_id, "delete", true, tr("Server deleted."));
        return true;
    }
    return false;
}

void ServerManager::updateServerMetadata(const QString &arg_id)
{
    const Server* p_server = m_serverLUT.value(arg_id);
    if(!p_server)
    {
        qCWarning(SERVER) << "Couldn't save metadata, server not found:" << arg_id;
        return;
    }

    JsonServerMetadataHandler::saveMetadata(*p_server);
}

bool ServerManager::updateJavaSettings(const QString& arg_id,
                                       const QString& arg_javaBinary,
                                       int arg_javaXms,
                                       int arg_javaXmx,
                                       const QString& arg_javaArgs)
{
    Server* server = m_serverLUT.value(arg_id);
    if(!server) return mf_actionFailed(arg_id, "java", tr("Server not found."));
    if(arg_javaXms < 1 || arg_javaXmx < arg_javaXms)
        return mf_actionFailed(arg_id, "java", tr("Maximum RAM must be at least the minimum RAM."));

    QString error;
    if(!ServerFileActions::changeJavaSettings(*server, arg_javaBinary.trimmed(), arg_javaXms, arg_javaXmx,
                                              QProcess::splitCommand(arg_javaArgs), error))
        return mf_actionFailed(arg_id, "java", error);

    emit serverActionFinished(arg_id, "java", true,
                              m_processController.isRunning(arg_id)
                                  ? tr("Java settings saved. They apply the next time the server starts.")
                                  : tr("Java settings saved."));
    return true;
}

void ServerManager::startServer(const QString &arg_id)
{
    Server* p_server = m_serverLUT.value(arg_id);
    if(!p_server) return;
    if(p_server->modpackInstalling())
    {
        mf_actionFailed(arg_id, "start", tr("Wait for the modpack install to finish."));
        return;
    }
    m_processController.start(*p_server);
}

void ServerManager::stopServer(const QString &arg_id) { m_processController.stop(arg_id); }

void ServerManager::writeToProcess(const QString &arg_id, const QString &arg_line)
{
    m_processController.writeLine(arg_id, arg_line);
}

bool ServerManager::canChangeServersDirectory() const
{
    if(m_processController.anyRunning() || !m_creationHandlerLUT.isEmpty()) return false;
    for(const Server* p_server : m_serverLUT)
        if(p_server && p_server->modpackInstalling()) return false;
    return true;
}

int ServerManager::serverPort(const QString& arg_id) const
{
    const Server* p_server = m_serverLUT.value(arg_id);
    return p_server ? ServerNetworkHandler::port(*p_server) : 0;
}

QString ServerManager::serverAddress(const QString& arg_id) const
{
    const Server* p_server = m_serverLUT.value(arg_id);
    return p_server ? m_networkHandler.address(*p_server) : QString();
}

bool ServerManager::serverAddressIsPublic(const QString& arg_id) const { return m_networkHandler.hasPublicAddress(arg_id); }

bool ServerManager::copyServerAddress(const QString& arg_id) const
{
    const QString address = serverAddress(arg_id);
    if(address.isEmpty() || !QGuiApplication::clipboard()) return false;
    QGuiApplication::clipboard()->setText(address);
    return true;
}

bool ServerManager::isUpnpMapped(const QString& arg_id) const { return m_networkHandler.isMapped(arg_id); }
bool ServerManager::isUpnpBusy(const QString& arg_id) const { return m_networkHandler.isBusy(arg_id); }

void ServerManager::addUpnpRule(const QString& arg_id) { if(const Server* p_s = m_serverLUT.value(arg_id)) m_networkHandler.addRule(*p_s); }

void ServerManager::removeUpnpRule(const QString& arg_id) { m_networkHandler.removeRule(arg_id, m_serverLUT.value(arg_id)); }
QString ServerManager::consoleText(const QString& arg_id) const { return m_processController.consoleText(arg_id); }
ConsoleBufferHandler::Delta ServerManager::consoleDelta(const QString& arg_id, quint64 arg_g, quint64 arg_w, quint64 arg_t) const { return m_processController.consoleDelta(arg_id, arg_g, arg_w, arg_t); }
void ServerManager::clearConsole(const QString& arg_id) { m_processController.clearConsole(arg_id); }

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ServerManager::init()
{
    QObject::connect(&SettingsManager::instance(), &SettingsManager::appSettingsSaved,
                     this, [this]() {
        if(m_loadedServersDir != SettingsManager::instance().appSettings()->serversDir()
           && canChangeServersDirectory()) reset();
    });
    QObject::connect(&SettingsManager::instance(), &SettingsManager::appSettingsSaved,
                     &m_processController, &ServerProcessController::applyConsoleLimit);
    reset();
}

void ServerManager::reset()
{
    m_loadedServersDir = SettingsManager::instance().appSettings()->serversDir();
    m_processController.removeAllConsoles();
    m_serverLUT.clear();

    QList<Server*>* p_servers = ServerFetcher::fetchServers();
    for(Server* p_server : *p_servers)
    {
        p_server->setParent(this);
        m_serverLUT.insert(p_server->id(), p_server);
    }
    m_serverListModel.setServers(p_servers);

    mf_updateTotalServers();
}

void ServerManager::shutdown()
{
    const auto handlers = std::exchange(m_creationHandlerLUT, {});
    for(ServerCreationHandler* p_sch : handlers)
    {
        p_sch->disconnect(this);
        p_sch->cancel();
        p_sch->deleteLater();
    }
    m_processController.shutdown();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
ServerListModel *ServerManager::serverListModel() { return &m_serverListModel; }
int ServerManager::totalServers() const { return m_totalServers; }
int ServerManager::activeServers() const { return m_processController.activeServers(); }

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
ServerManager::ServerManager(QObject *argp_parent)
    : QObject(argp_parent), m_serverListModel(this), m_processController(this), m_networkHandler(this)
{
    QObject::connect(&m_processController, &ServerProcessController::activeServersChanged,
                     this, &ServerManager::activeServersChanged);
    QObject::connect(&m_processController, &ServerProcessController::consoleChanged,
                     this, &ServerManager::consoleChanged);
    QObject::connect(&m_processController, &ServerProcessController::stdOutReady,
                     this, &ServerManager::stdOutReady);
    QObject::connect(&m_processController, &ServerProcessController::stdErrReady,
                     this, &ServerManager::stdErrReady);

    QObject::connect(&m_networkHandler, &ServerNetworkHandler::networkChanged,
                     this, &ServerManager::serverNetworkChanged);
    QObject::connect(&m_networkHandler, &ServerNetworkHandler::ruleFinished,
                     this, [this](const QString& arg_id, bool arg_success, const QString& arg_message)
    {
        if(arg_success) if(Server* p_s = m_serverLUT.value(arg_id))
        { p_s->setPortForwarded(m_networkHandler.isMapped(arg_id)); JsonServerMetadataHandler::saveMetadata(*p_s); }
        emit serverActionFinished(arg_id, "upnp", arg_success, arg_message);
    });
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ServerManager::mf_removeServer(const QString& arg_id)
{
    Server* p_server = m_serverLUT.take(arg_id);
    m_processController.removeConsole(arg_id);
    m_serverListModel.removeServer(arg_id);
    p_server->deleteLater();
    mf_updateTotalServers();
}

void ServerManager::mf_updateTotalServers()
{
    m_totalServers = m_serverListModel.rowCount();
    emit totalServersChanged();
}

bool ServerManager::mf_actionFailed(const QString& arg_id, const QString& arg_action,
                                    const QString& arg_reason)
{
    emit serverActionFinished(arg_id, arg_action, false, arg_reason);
    return false;
}
