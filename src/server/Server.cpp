//---------------------------------------------------------------------------
// Filename: Server.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "Server.h"
//---------------------------------------------------------------------------

#include "src/players/PlayerActivity.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
Server::Server(QObject *argp_parent)
    : GameInstance(argp_parent)
{
    mp_playerActivity = new PlayerActivity(*this);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool Server::isClient() const { return false; }

bool Server::busy() const
{
    return m_status == STARTING || m_status == RUNNING || m_status == STOPPING || m_status == GENERATING;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QDir Server::serverDir() const { return dir(); }
Server::eServerStatus Server::status() const { return m_status; }
QStringList Server::onlinePlayers() const { return m_onlinePlayers; }
int Server::onlinePlayerCount() const { return m_onlinePlayers.size(); }
PlayerActivity* Server::playerActivity() const { return mp_playerActivity; }

void Server::setServerDir(const QDir& arg_dir) { setDir(arg_dir); }

void Server::setStatus(const eServerStatus arg_status)
{
    if(arg_status != m_status)
    {
        m_status = arg_status;
        emit statusChanged();
        if(m_status != RUNNING && m_status != STOPPING) setOnlinePlayers({});
    }
}

void Server::setOnlinePlayers(const QStringList& arg_players)
{
    if(arg_players != m_onlinePlayers)
    {
        m_onlinePlayers = arg_players;
        emit onlinePlayersChanged();
    }
}
