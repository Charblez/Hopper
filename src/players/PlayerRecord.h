//---------------------------------------------------------------------------
// Filename: PlayerRecord.h
// Author: Charles Bassani
// Description: One player of a server, put together from its files, its
//              console and Hopper's history
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include "src/players/PlayerListFile.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class PlayerActivity;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct PlayerRecord
{
    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct Lists
    {
        QList<PlayerListFile::Entry> cached;
        QList<PlayerListFile::Entry> ops;
        QList<PlayerListFile::Entry> whitelisted;
        QList<PlayerListFile::Entry> banned;
        QHash<QString, QDateTime> lastPlayed;    //By normalized id
    };

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Everyone a server knows, each player once. The activity may be null.
    static QList<PlayerRecord> collect(const Lists& arg_lists, const QStringList& arg_online,
                                       PlayerActivity* argp_activity);

    //The id, or the name while no id is known
    QString key() const;

    bool operator==(const PlayerRecord&) const = default;

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    QString uuid;                 //Normalized
    QString name;
    bool online = false;
    bool op = false;
    bool whitelisted = false;
    bool banned = false;
    QString banReason;
    QDateTime firstSeen;
    QDateTime lastSeen;
    QDateTime sessionStart;       //Invalid when offline
    qint64 playSeconds = 0;       //Without the running session
    QUrl skin;                    //Empty until downloaded
    bool slimSkin = false;
};
