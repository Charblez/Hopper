//---------------------------------------------------------------------------
// Filename: ServerManager.h
// Author: Charles Bassani
// Description: Handles dispatching server logic
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QHash>

#include "../server/Server.h"
#include "../server/ServerListModel.h"
#include "../server/ServerCreationHandler.h"
#include "../server/ServerProcessHandler.h"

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
    Q_INVOKABLE void deleteServer(const QString& arg_id);
    Q_INVOKABLE void updateServerMetadata(const QString& arg_id);

    //Process actions
    Q_INVOKABLE void startServer(const QString& arg_id);
    Q_INVOKABLE void stopServer(const QString& arg_id);
    Q_INVOKABLE void writeToProcess(const QString& arg_id, const QString& arg_line);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void init();
    void reset();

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

    int m_totalServers = 0;
    int m_activeServers = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void totalServersChanged();
    void activeServersChanged();

    //Creation handler propogated signals
    void creationProgress(const QString& arg_id, const QString& arg_static, int percentage);
    void pendingEULASignage(const QString& arg_id);
    void serverCreated(const QString& arg_id);
    void serverCreationFailed(const QString& arg_id, const QString& arg_reason);

    //Process handler propogated signals
    void stdOutReady(const QString& arg_id, const QByteArray& arg_data);
    void stdErrReady(const QString& arg_id, const QByteArray& arg_data);
};