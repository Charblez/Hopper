//---------------------------------------------------------------------------
// Filename: ServerManager.h
// Author: Charles Bassani
// Description: Handles dispatching server logic
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QHash>
#include <QSet>
#include "ConsoleBufferHandler.h"
#include <memory>

#include "../server/Server.h"
#include "../server/ServerListModel.h"
#include "../server/ServerCreationHandler.h"
#include "../server/ServerProcessHandler.h"
#include "../network/UpnpHandler.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(ServerListModel* serverListModel READ serverListModel CONSTANT)
    Q_PROPERTY(int totalServers READ totalServers NOTIFY totalServersChanged)
    Q_PROPERTY(int activeServers READ activeServers NOTIFY activeServersChanged)

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    ServerManager(const ServerManager&) = delete;
    ServerManager(ServerManager&&) = delete;
    ServerManager& operator=(const ServerManager&) = delete;
    ServerManager& operator=(ServerManager&&) = delete;
    static ServerManager& instance();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------

    //Filesystem actions
    Q_INVOKABLE void createServer(const QString& arg_serverName,
                                  const VersionInfo& arg_version,
                                  const FlavorInfo::eFlavors arg_flavor,
                                  const int arg_build = -1,
                                  const QString& arg_loader = "",
                                  const QString& arg_installer = "",
                                  const QUrl arg_iconPath = QUrl(),
                                  const int arg_javaXms = -1,
                                  const int arg_javaXmx = -1,
                                  const QString& arg_javaArgs = "",
                                  const QString& arg_javaBinary = "");
    Q_INVOKABLE void cancelServerCreation(const QString& arg_id);
    Q_INVOKABLE void signServerEULA(const QString& arg_id);
    Q_INVOKABLE bool renameServer(const QString& arg_id, const QString& arg_name);
    Q_INVOKABLE bool changeServerIcon(const QString& arg_id, const QUrl& arg_iconPath);
    Q_INVOKABLE bool resetWorld(const QString& arg_id, const QString& arg_confirmation);
    Q_INVOKABLE bool deleteServer(const QString& arg_id, const QString& arg_confirmation);
    Q_INVOKABLE void updateServerMetadata(const QString& arg_id);
    Q_INVOKABLE bool updateJavaSettings(const QString& arg_id,
                                        const QString& arg_javaBinary,
                                        int arg_javaXms,
                                        int arg_javaXmx,
                                        const QString& arg_javaArgs);

    //Process actions
    Q_INVOKABLE void startServer(const QString& arg_id);
    Q_INVOKABLE void stopServer(const QString& arg_id);
    Q_INVOKABLE void writeToProcess(const QString& arg_id, const QString& arg_line);
    Q_INVOKABLE QString consoleText(const QString& id) const;
    Q_INVOKABLE void clearConsole(const QString& arg_id);
    Q_INVOKABLE bool canChangeServersDirectory() const;
    Q_INVOKABLE int serverPort(const QString& arg_id) const;
    Q_INVOKABLE QString serverAddress(const QString& arg_id) const;
    Q_INVOKABLE bool serverAddressIsPublic(const QString& arg_id) const;
    Q_INVOKABLE bool copyServerAddress(const QString& arg_id) const;
    Q_INVOKABLE bool isUpnpMapped(const QString& arg_id) const;
    Q_INVOKABLE bool isUpnpBusy(const QString& arg_id) const;
    Q_INVOKABLE void addUpnpRule(const QString& arg_id);
    Q_INVOKABLE void removeUpnpRule(const QString& arg_id);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void init();
    void reset();
    void shutdown();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    ServerListModel* serverListModel();
    int totalServers() const;
    int activeServers() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    ServerListModel m_serverListModel;
    QHash<QString, Server*> m_serverLUT;
    QHash<QString, ServerCreationHandler*> m_creationHandlerLUT;
    QHash<QString, ServerProcessHandler*> m_processHandlerLUT;
    UpnpHandler m_upnpHandler;
    QHash<QString, QString> m_externalAddresses;
    QHash<QString, quint16> m_upnpPorts;
    QSet<QString> m_upnpBusyServers;

    int m_totalServers = 0;
    int m_activeServers = 0;
    QString m_loadedServersDir;
    QHash<QString, std::shared_ptr<ConsoleBufferHandler>> m_consoleBuffers;
    void appendConsole(const QString& id, const QByteArray& data, bool stderrStream);
    QString mf_levelName(const Server& arg_server) const;
    QString mf_lanAddress() const;
    bool mf_actionFailed(const QString& arg_id, const QString& arg_action,
                         const QString& arg_reason);

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void totalServersChanged();
    void activeServersChanged();
    void consoleChanged(const QString& id);
    void serverNetworkChanged(const QString& arg_id);
    void serverActionFinished(const QString& arg_id, const QString& arg_action,
                              bool arg_success, const QString& arg_message);

    //Creation handler propogated signals
    void creationProgress(const QString& arg_id, const QString& arg_static, int percentage);
    void pendingEULASignage(const QString& arg_id);
    void serverCreated(const QString& arg_id);
    void serverCreationFailed(const QString& arg_id, const QString& arg_reason);

    //Process handler propogated signals
    void stdOutReady(const QString& arg_id, const QByteArray& arg_data);
    void stdErrReady(const QString& arg_id, const QByteArray& arg_data);
};
