//---------------------------------------------------------------------------
// Filename: ClientManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientManager.h"
//---------------------------------------------------------------------------

#include "src/server/Server.h"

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
void ClientManager::createClient(const QString& arg_name, const VersionInfo& arg_version, FlavorInfo::eFlavors arg_flavor,
                                 const QString& arg_loader, const QUrl&, int, int, const QString&, const QString&)
{
    Client* p_client = new Client(this);
    p_client->setName(arg_name);
    p_client->setVersionInfo(arg_version);
    p_client->setFlavorInfo({.flavor = arg_flavor, .build = -1, .loader = arg_loader, .installer = {}});
    p_client->setStatus(Client::STOPPED);
    m_clientLUT.insert(p_client->id(), p_client);
    m_clientListModel.addInstance(p_client);
    emit totalClientsChanged();
}

bool ClientManager::renameClient(const QString&, const QString&) { return false; }
bool ClientManager::changeClientIcon(const QString&, const QUrl&) { return false; }
bool ClientManager::updateJavaSettings(const QString&, const QString&, int, int, const QString&) { return false; }
bool ClientManager::deleteClient(const QString&, const QString&) { return false; }
void ClientManager::updateClientMetadata(const QString&) {}
void ClientManager::launchClient(const QString& arg_id, const QString&) { emit signInRequired(arg_id); }
void ClientManager::stopClient(const QString&) {}
Client* ClientManager::clientForServer(Server*) const { return nullptr; }
void ClientManager::createClientForServer(Server*) {}
void ClientManager::playServer(Server*) {}
bool ClientManager::canChangeClientsDirectory() const { return true; }

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ClientManager::init() {}
void ClientManager::reset() {}
void ClientManager::shutdown() {}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
GameInstanceListModel* ClientManager::clientListModel() { return &m_clientListModel; }
int ClientManager::totalClients() const { return m_clientListModel.rowCount(); }
int ClientManager::activeClients() const { return 0; }

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
ClientManager::ClientManager(QObject* argp_parent) : QObject(argp_parent), m_clientListModel(this) {}
