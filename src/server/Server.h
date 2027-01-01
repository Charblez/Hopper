//---------------------------------------------------------------------------
// Filename: Server.h
// Author: Charles Bassani
// Description: Main server object
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QStringList>

#include "../instance/GameInstance.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class PlayerActivity;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class Server : public GameInstance
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QDir serverDir READ serverDir NOTIFY dirChanged)
    Q_PROPERTY(Server::eServerStatus status READ status NOTIFY statusChanged)
    Q_PROPERTY(QStringList onlinePlayers READ onlinePlayers NOTIFY onlinePlayersChanged)
    Q_PROPERTY(int onlinePlayerCount READ onlinePlayerCount NOTIFY onlinePlayersChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum eServerStatus
    {
        STOPPED = 0,
        STARTING,
        RUNNING,
        STOPPING,
        CRASHED,
        BROKEN,
        GENERATING,
        PENDING_EULA,
        NONE
    };
    Q_ENUM(eServerStatus)

    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit Server(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    bool isClient() const override;
    bool busy() const override;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QDir serverDir() const;
    eServerStatus status() const;
    QStringList onlinePlayers() const;
    int onlinePlayerCount() const;
    PlayerActivity* playerActivity() const;

    void setServerDir(const QDir& arg_dir);
    void setStatus(const eServerStatus arg_status);
    void setOnlinePlayers(const QStringList& arg_players);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    eServerStatus m_status = NONE;
    QStringList m_onlinePlayers;
    PlayerActivity* mp_playerActivity = nullptr;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void onlinePlayersChanged();
};
