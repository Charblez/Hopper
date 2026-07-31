//---------------------------------------------------------------------------
// Filename: .h
// Author: Charles Bassani
// Description: Handles dispatching server logic
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QHash>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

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
    Q_INVOKABLE void createServer(const QString& arg_serverName,
                                  const VersionInfo& arg_version,
                                  const FlavorInfo& arg_flavor,
                                  const QUrl arg_iconPath = QUrl(),
                                  const int arg_javaXms = -1,
                                  const int arg_javaXmx = -1,
                                  const QStringList& arg_javaArgs = {},
                                  const QString& arg_javaBinary = "");
    Q_INVOKABLE void cancelServerCreation(Server& arg_server);
    Q_INVOKABLE void startServer(Server& arg_server);
    Q_INVOKABLE void stopServer(Server& arg_server);
    Q_INVOKABLE void deleteServer(Server& arg_server);
    Q_INVOKABLE void signServerEULA(Server& arg_server);
    Q_INVOKABLE void refreshServerList();

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void init();

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerManager(QObject* argp_parent = nullptr);

signals:
    void serverCreated(Server& arg_server);
};