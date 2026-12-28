//---------------------------------------------------------------------------
// Filename: ServerPlayerTracker.h
// Author: Charles Bassani
// Description: Tracks connected players from server stdout and reads known
//              offline players from Minecraft's server JSON files
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
struct PlayerLogLine;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerPlayerTracker
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Returns true when the online list changed
    bool processLine(const PlayerLogLine& arg_line);
    void clear();

    QStringList onlinePlayers() const;

    //Reads unique player names from usercache.json, ops.json, whitelist.json,
    //and banned-players.json in a server directory
    static QStringList knownPlayers(const QDir& arg_serverDir);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    bool mf_addPlayer(const QString& arg_name);
    bool mf_removePlayer(const QString& arg_name);
    bool mf_replacePlayers(const QStringList& arg_players);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QStringList m_onlinePlayers;
};
