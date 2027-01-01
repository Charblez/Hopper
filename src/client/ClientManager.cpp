//---------------------------------------------------------------------------
// Filename: ClientManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientManager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QProcess>
#include <algorithm>

#include "ClientLauncher.h"
#include "LoaderInstaller_Base.h"
#include "../account/AccountManager.h"
#include "../core/Logging.h"
#include "../core/SettingsManager.h"
#include "../instance/InstanceFileActions.h"
#include "../instance/InstanceMetadata.h"
#include "../properties/ServerPropertiesFile.h"
#include "../server/Server.h"
#include "../server/ServerNetworkHandler.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    //As servers do
    QString sf_folderName(const QString& arg_name) { return QString(arg_name).replace(' ', '_'); }

    //Where a client on this computer reaches the server, empty when its
    //settings can't be read
    QString sf_localAddress(const Server& arg_server)
    {
        const int port = ServerNetworkHandler::port(arg_server);
        if(port == 0) return {};
        QString host = ServerPropertiesFile::value(arg_server.serverDir().filePath("server.properties"), "server-ip").trimmed();
        if(host.isEmpty() || host == "0.0.0.0" || host == "::") host = "127.0.0.1";
        if(host.contains(':')) host = '[' + host + ']';
        return QString("%1:%2").arg(host).arg(port);
    }

    //Players join plugin servers with the plain game
    FlavorInfo sf_clientFlavor(const FlavorInfo& arg_server)
    {
        if(arg_server.loaderType() != FlavorInfo::eLoaderTypes::MODS) return {};
        return {.flavor = arg_server.flavor, .build = -1, .loader = arg_server.loader, .installer = {}};
    }
}

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
ClientManager& ClientManager::instance()
{
    static ClientManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ClientManager::createClient(const QString& arg_name,
                                 const VersionInfo& arg_version,
                                 FlavorInfo::eFlavors arg_flavor,
                                 const QString& arg_loader,
                                 const QUrl& arg_iconPath,
                                 int arg_javaXms,
                                 int arg_javaXmx,
                                 const QString& arg_javaArgs,
                                 const QString& arg_javaBinary)
{
    const FlavorInfo flavor = {.flavor = arg_flavor, .build = -1, .loader = arg_loader, .installer = {}};
    const Client* p_client = mf_createClient(arg_name, arg_version, flavor, arg_iconPath, arg_javaXms, arg_javaXmx,
                                             QProcess::splitCommand(arg_javaArgs), arg_javaBinary, {});
    if(p_client) m_launcherLUT.value(p_client->id())->install();
}

bool ClientManager::renameClient(const QString& arg_id, const QString& arg_name)
{
    Client* p_client = m_clientLUT.value(arg_id);
    const QString name = arg_name.trimmed();
    if(!p_client) return mf_actionFailed(arg_id, "rename", tr("Client not found."));
    if(name.isEmpty()) return mf_actionFailed(arg_id, "rename", tr("Client name cannot be empty."));
    if(name.compare(p_client->name(), Qt::CaseInsensitive) != 0 && m_clientListModel.containsName(name))
        return mf_actionFailed(arg_id, "rename", tr("A client with that name already exists."));

    QString error;
    if(!InstanceFileActions::rename(*p_client, name, error)) return mf_actionFailed(arg_id, "rename", error);
    emit clientActionFinished(arg_id, "rename", true, tr("Client renamed."));
    return true;
}

bool ClientManager::changeClientIcon(const QString& arg_id, const QUrl& arg_iconPath)
{
    Client* p_client = m_clientLUT.value(arg_id);
    if(!p_client) return mf_actionFailed(arg_id, "icon", tr("Client not found."));

    QString error;
    if(!InstanceFileActions::writeIcons(*p_client, arg_iconPath, error)) return mf_actionFailed(arg_id, "icon", error);
    p_client->setHasIcon(true);
    p_client->refreshIcon();
    emit clientActionFinished(arg_id, "icon", true, tr("Client icon updated."));
    return true;
}

bool ClientManager::updateJavaSettings(const QString& arg_id,
                                       const QString& arg_javaBinary,
                                       int arg_javaXms,
                                       int arg_javaXmx,
                                       const QString& arg_javaArgs)
{
    Client* p_client = m_clientLUT.value(arg_id);
    if(!p_client) return mf_actionFailed(arg_id, "java", tr("Client not found."));
    if(arg_javaXms < 1 || arg_javaXmx < arg_javaXms)
        return mf_actionFailed(arg_id, "java", tr("Maximum RAM must be at least the minimum RAM."));

    QString error;
    if(!InstanceFileActions::changeJavaSettings(*p_client, arg_javaBinary.trimmed(), arg_javaXms, arg_javaXmx,
                                                QProcess::splitCommand(arg_javaArgs), error))
        return mf_actionFailed(arg_id, "java", error);
    emit clientActionFinished(arg_id, "java", true, tr("Java settings saved."));
    return true;
}

bool ClientManager::deleteClient(const QString& arg_id, const QString& arg_confirmation)
{
    Client* p_client = m_clientLUT.value(arg_id);
    if(!p_client) return mf_actionFailed(arg_id, "delete", tr("Client not found."));
    if(arg_confirmation != p_client->name())
        return mf_actionFailed(arg_id, "delete", tr("The confirmation name does not match."));
    if(!m_launcherLUT.value(arg_id)->stopAndWait())
        return mf_actionFailed(arg_id, "delete", tr("The client could not be stopped."));
    if(!p_client->dir().removeRecursively())
        return mf_actionFailed(arg_id, "delete", tr("The client folder could not be removed."));

    m_clientLUT.remove(arg_id);
    m_launcherLUT.remove(arg_id);
    m_clientListModel.removeInstance(arg_id);
    p_client->deleteLater();
    emit totalClientsChanged();
    emit serverClientsChanged();
    emit clientActionFinished(arg_id, "delete", true, tr("Client deleted."));
    return true;
}

void ClientManager::updateClientMetadata(const QString& arg_id)
{
    const Client* p_client = m_clientLUT.value(arg_id);
    if(p_client) InstanceMetadata::save(*p_client);
    else qCWarning(CLIENT) << "Couldn't save metadata, client not found:" << arg_id;
}

void ClientManager::launchClient(const QString& arg_id, const QString& arg_joinAddress)
{
    ClientLauncher* p_launcher = m_launcherLUT.value(arg_id);
    if(!p_launcher) mf_actionFailed(arg_id, "launch", tr("Client not found."));
    else if(!AccountManager::instance().signedIn()) emit signInRequired(arg_id);
    else p_launcher->launch(arg_joinAddress);
}

void ClientManager::stopClient(const QString& arg_id)
{
    if(ClientLauncher* p_launcher = m_launcherLUT.value(arg_id)) p_launcher->stop();
}

Client* ClientManager::clientForServer(Server* argp_server) const
{
    if(!argp_server) return nullptr;
    const QString folder = argp_server->serverDir().dirName();
    for(Client* p_client : m_clientLUT)
        if(p_client->linkedServer() == folder) return p_client;
    return nullptr;
}

void ClientManager::createClientForServer(Server* argp_server)
{
    if(!argp_server || clientForServer(argp_server)) return;
    const FlavorInfo flavor = sf_clientFlavor(argp_server->flavorInfo());
    const QString reason = LoaderInstaller_Base::unsupportedReason(flavor.flavor, argp_server->versionInfo().version);
    if(!reason.isEmpty())
    {
        mf_actionFailed({}, "create", reason);
        return;
    }

    const QDir clientsDir(SettingsManager::instance().appSettings()->clientsDir());
    const QString folder = argp_server->serverDir().dirName();
    QString name = argp_server->name();
    for(int number = 2; m_clientListModel.containsName(name) || clientsDir.exists(sf_folderName(name)); ++number)
        name = QString("%1 %2").arg(argp_server->name()).arg(number);

    const QUrl icon = argp_server->hasIcon() ? QUrl::fromLocalFile(argp_server->serverDir().filePath("icon.png")) : QUrl();
    const Client* p_client = mf_createClient(name, argp_server->versionInfo(), flavor, icon, -1, -1, {}, {}, folder);
    if(!p_client) return;

    const bool modded = flavor.loaderType() == FlavorInfo::eLoaderTypes::MODS;
    m_launcherLUT.value(p_client->id())->install(
        modded ? argp_server->serverDir().filePath(argp_server->flavorInfo().contentDirName()) : QString());
}

void ClientManager::playServer(Server* argp_server)
{
    const Client* p_client = clientForServer(argp_server);
    if(!p_client) return;
    const QString address = sf_localAddress(*argp_server);
    if(address.isEmpty()) mf_actionFailed(p_client->id(), "launch", tr("A valid server port was not found."));
    else launchClient(p_client->id(), address);
}

bool ClientManager::canChangeClientsDirectory() const
{
    return std::none_of(m_clientLUT.cbegin(), m_clientLUT.cend(), [](const Client* argp_client) { return argp_client->busy(); });
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ClientManager::init()
{
    QObject::connect(&SettingsManager::instance(), &SettingsManager::appSettingsSaved, this, [this]() {
        if(m_loadedClientsDir != SettingsManager::instance().appSettings()->clientsDir() && canChangeClientsDirectory())
            reset();
    });
    reset();
}

void ClientManager::reset()
{
    m_loadedClientsDir = SettingsManager::instance().appSettings()->clientsDir();
    m_clientListModel.setInstances({});
    m_clientLUT.clear();
    m_launcherLUT.clear();

    QList<GameInstance*> clients;
    const QDir clientsDir(m_loadedClientsDir);
    for(const QString& folder : clientsDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
    {
        Client* p_client = new Client(this);
        if(!InstanceMetadata::load(QDir(clientsDir.filePath(folder)), *p_client))
        {
            delete p_client;
            continue;
        }
        p_client->setHasIcon(p_client->dir().exists("icon.png"));
        p_client->setStatus(Client::STOPPED);
        mf_addClient(p_client);
        clients.append(p_client);
    }
    m_clientListModel.setInstances(clients);
    emit totalClientsChanged();
    emit serverClientsChanged();
}

void ClientManager::shutdown()
{
    for(ClientLauncher* p_launcher : std::as_const(m_launcherLUT)) p_launcher->detachOnExit();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
GameInstanceListModel* ClientManager::clientListModel() { return &m_clientListModel; }
int ClientManager::totalClients() const { return m_clientListModel.rowCount(); }

int ClientManager::activeClients() const
{
    return static_cast<int>(std::count_if(m_clientLUT.cbegin(), m_clientLUT.cend(),
        [](const Client* argp_client) { return argp_client->status() == Client::RUNNING; }));
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
ClientManager::ClientManager(QObject* argp_parent) : QObject(argp_parent), m_clientListModel(this) {}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
Client* ClientManager::mf_createClient(const QString& arg_name, const VersionInfo& arg_version, const FlavorInfo& arg_flavor,
                                       const QUrl& arg_iconPath, int arg_javaXms, int arg_javaXmx,
                                       const QStringList& arg_javaArgs, const QString& arg_javaBinary,
                                       const QString& arg_linkedServer)
{
    const QDir clientsDir(SettingsManager::instance().appSettings()->clientsDir());
    const DefaultsSettings* p_defaults = SettingsManager::instance().defaultsSettings();
    const QString name = arg_name.trimmed();
    const QString folder = sf_folderName(name);
    QString error;
    if(m_clientListModel.containsName(name)) error = tr("A client with that name already exists.");
    if(!error.isEmpty() || !InstanceFileActions::createFolder(clientsDir, folder, error))
    {
        mf_actionFailed({}, "create", error);
        return nullptr;
    }

    Client* p_client = new Client(this);
    p_client->setName(name);
    p_client->setDir(QDir(clientsDir.filePath(folder)));
    p_client->setVersionInfo(arg_version);
    p_client->setFlavorInfo(arg_flavor);
    p_client->setCreatedAt(QDateTime::currentDateTime());
    p_client->setJavaXms(arg_javaXms > 0 ? arg_javaXms : p_defaults->javaXms());
    p_client->setJavaXmx(arg_javaXmx > 0 ? arg_javaXmx : p_defaults->javaXmx());
    p_client->setJavaArgs(arg_javaArgs);
    p_client->setJavaBinary(arg_javaBinary);
    p_client->setLinkedServer(arg_linkedServer);
    p_client->setStatus(Client::STOPPED);
    if(!InstanceMetadata::save(*p_client))
    {
        p_client->dir().removeRecursively();
        delete p_client;
        mf_actionFailed({}, "create", tr("The client's folder can't be written to."));
        return nullptr;
    }

    if(!arg_iconPath.isEmpty())
    {
        if(InstanceFileActions::writeIcons(*p_client, arg_iconPath, error)) p_client->setHasIcon(true);
        else mf_actionFailed(p_client->id(), "icon", error);
    }
    mf_addClient(p_client);
    m_clientListModel.addInstance(p_client);
    emit totalClientsChanged();
    emit serverClientsChanged();
    return p_client;
}

void ClientManager::mf_addClient(Client* argp_client)
{
    const QString id = argp_client->id();
    ClientLauncher* p_launcher = new ClientLauncher(*argp_client);
    m_clientLUT.insert(id, argp_client);
    m_launcherLUT.insert(id, p_launcher);
    QObject::connect(argp_client, &Client::statusChanged, this, &ClientManager::activeClientsChanged);
    QObject::connect(p_launcher, &ClientLauncher::metadataChanged, this, [this, id]() { updateClientMetadata(id); });
    QObject::connect(p_launcher, &ClientLauncher::failed, this, [this, id](const QString& arg_reason) {
        mf_actionFailed(id, "launch", arg_reason);
    });
}

bool ClientManager::mf_actionFailed(const QString& arg_id, const QString& arg_action, const QString& arg_reason)
{
    emit clientActionFinished(arg_id, arg_action, false, arg_reason);
    return false;
}
