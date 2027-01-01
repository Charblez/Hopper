//---------------------------------------------------------------------------
// Filename: PlayerActivity.h
// Author: Charles Bassani
// Description: Follows who plays on one server: history, sessions and
//              the chat since it started
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QObject>
#include <QTimer>
#include <list>

#include "src/players/PlayerHistory.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Server;
struct PlayerLogLine;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerActivity : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct ChatLine
    {
        QDateTime time;
        QString text;

        bool operator==(const ChatLine&) const = default;
    };

    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr int MAX_CHAT_LINES = 25;      //Per player
    static constexpr int MAX_CHAT_PLAYERS = 256;   //Global LRU cap
    static constexpr int MAX_CACHED_UUIDS = 1024;  //Global LRU cap

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    //Owned by the server, which outlives every use of it here
    explicit PlayerActivity(Server& arg_server);

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void processLine(const PlayerLogLine& arg_line);

    //Counts the playtime so far and saves, for when Hopper stops watching a
    //server that keeps running
    void endSessions();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    const PlayerHistory& history();
    QString uuidOf(const QString& arg_name) const;
    QDateTime sessionStart(const QString& arg_name) const;    //Invalid when offline
    QList<ChatLine> chatOf(const QString& arg_name) const;    //Never saved to disk

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_onOnlinePlayersChanged();
    void mf_onStatusChanged();
    void mf_recordUuid(const QString& arg_key, const QString& arg_uuid);
    void mf_recordChat(const QString& arg_key, const QString& arg_text);
    void mf_endSession(const QString& arg_key);
    void mf_save();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    struct Session
    {
        QString name;
        QDateTime start;
    };

    struct UuidEntry
    {
        QString uuid;
        std::list<QString>::iterator lruIt;
    };

    struct ChatEntry
    {
        QList<ChatLine> lines;
        std::list<QString>::iterator lruIt;
    };

    //All keyed by lowercase name
    QHash<QString, Session> m_sessions;
    QHash<QString, UuidEntry> m_uuids;
    std::list<QString> m_uuidOrder;
    QHash<QString, ChatEntry> m_chat;
    std::list<QString> m_chatOrder;

    Server& m_server;
    PlayerHistory m_history;
    bool m_historyLoaded = false;
    bool m_historySavable = false;
    QTimer m_saveTimer;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void changed();
    void chatChanged(const QString& arg_playerName);
    void onlineChanged(const QStringList& arg_affectedNames);
};
