//---------------------------------------------------------------------------
// Filename: ClientManager.h
// Author: Charles Bassani
// Description: Creates, launches and deletes clients
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QObject>
#include <QUrl>

#include "Client.h"
#include "../instance/GameInstanceListModel.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class ClientLauncher;
class Server;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(GameInstanceListModel* clientListModel READ clientListModel CONSTANT)
    Q_PROPERTY(int totalClients READ totalClients NOTIFY totalClientsChanged)
    Q_PROPERTY(int activeClients READ activeClients NOTIFY activeClientsChanged)

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    ClientManager(const ClientManager&) = delete;
    ClientManager(ClientManager&&) = delete;
    ClientManager& operator=(const ClientManager&) = delete;
    ClientManager& operator=(ClientManager&&) = delete;
    static ClientManager& instance();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    //Lists the client right away and downloads its files; -1 and empty values
    //mean the defaults. Needs no account.
    Q_INVOKABLE void createClient(const QString& arg_name,
                                  const VersionInfo& arg_version,
                                  FlavorInfo::eFlavors arg_flavor,
                                  const QString& arg_loader = QString(),
                                  const QUrl& arg_iconPath = QUrl(),
                                  int arg_javaXms = -1,
                                  int arg_javaXmx = -1,
                                  const QString& arg_javaArgs = QString(),
                                  const QString& arg_javaBinary = QString());

    //Each answers through clientActionFinished with its own name as action:
    //"create", "rename", "icon", "java", "delete" or "launch"
    Q_INVOKABLE bool renameClient(const QString& arg_id, const QString& arg_name);
    Q_INVOKABLE bool changeClientIcon(const QString& arg_id, const QUrl& arg_iconPath);
    Q_INVOKABLE bool updateJavaSettings(const QString& arg_id,
                                        const QString& arg_javaBinary,
                                        int arg_javaXms,
                                        int arg_javaXmx,
                                        const QString& arg_javaArgs);
    Q_INVOKABLE bool deleteClient(const QString& arg_id, const QString& arg_confirmation);

    //Saves what QML changed directly, such as favorited
    Q_INVOKABLE void updateClientMetadata(const QString& arg_id);

    //Emits signInRequired instead when nobody is signed in
    Q_INVOKABLE void launchClient(const QString& arg_id, const QString& arg_joinAddress = QString());

    //Closes the game, or stops preparing it
    Q_INVOKABLE void stopClient(const QString& arg_id);

    //The client a server's Play button launches, null before there is one
    Q_INVOKABLE Client* clientForServer(Server* argp_server) const;

    //Creates a client with the server's version, loader and mods and links it
    Q_INVOKABLE void createClientForServer(Server* argp_server);

    //Launches the linked client into the running server
    Q_INVOKABLE void playServer(Server* argp_server);

    Q_INVOKABLE bool canChangeClientsDirectory() const;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void init();
    void reset();
    void shutdown();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    GameInstanceListModel* clientListModel();
    int totalClients() const;
    int activeClients() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ClientManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    //Null after reporting why it failed
    Client* mf_createClient(const QString& arg_name, const VersionInfo& arg_version, const FlavorInfo& arg_flavor,
                            const QUrl& arg_iconPath, int arg_javaXms, int arg_javaXmx,
                            const QStringList& arg_javaArgs, const QString& arg_javaBinary,
                            const QString& arg_linkedServer);
    void mf_addClient(Client* argp_client);
    bool mf_actionFailed(const QString& arg_id, const QString& arg_action, const QString& arg_reason);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    GameInstanceListModel m_clientListModel;
    QHash<QString, Client*> m_clientLUT;
    QHash<QString, ClientLauncher*> m_launcherLUT;
    QString m_loadedClientsDir;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void totalClientsChanged();
    void activeClientsChanged();
    void signInRequired(const QString& arg_id);
    void clientActionFinished(const QString& arg_id, const QString& arg_action,
                              bool arg_success, const QString& arg_message);

    //A server's client appeared, went away or changed
    void serverClientsChanged();
};
