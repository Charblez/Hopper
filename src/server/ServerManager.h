//---------------------------------------------------------------------------
// Filename: ServerManager.h
// Author: Charles Bassani
// Description: Handles dispatching server logic
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QObject>
#include <QUrl>

#include "../server/Server.h"
#include "../server/ServerListModel.h"
#include "../server/ServerNetworkHandler.h"
#include "../server/ServerProcessController.h"
#include "../server/ServerProcessHandler.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class ServerCreationHandler;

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
    Q_INVOKABLE QString consoleText(const QString& arg_id) const;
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
    ConsoleBufferHandler::Delta consoleDelta(const QString& arg_id, quint64 arg_generation,
                                             quint64 arg_sinceWritten, quint64 arg_sinceTrimmedLines) const;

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
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_removeServer(const QString& arg_id);
    void mf_updateTotalServers();
    bool mf_actionFailed(const QString& arg_id, const QString& arg_action,
                         const QString& arg_reason);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    ServerListModel m_serverListModel;
    QHash<QString, Server*> m_serverLUT;
    QHash<QString, ServerCreationHandler*> m_creationHandlerLUT;
    ServerProcessController m_processController;
    ServerNetworkHandler m_networkHandler;

    int m_totalServers = 0;
    QString m_loadedServersDir;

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
