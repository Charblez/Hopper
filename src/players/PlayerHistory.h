//---------------------------------------------------------------------------
// Filename: PlayerHistory.h
// Author: Charles Bassani
// Description: When Hopper saw each player and for how long, kept in the
//              server's folder
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QDir>
#include <QHash>
#include <QList>
#include <QMultiHash>
#include <QString>
#include <set>
#include <utility>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerHistory
{
public:
    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct Entry
    {
        QString uuid;       //Normalized; empty until the server names one
        QString name;
        QDateTime firstSeen;
        QDateTime lastSeen;
        qint64 playSeconds = 0;
    };

    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr const char* FILE_NAME = "hopper_players.json";
    static constexpr int MAX_ENTRIES = 5000;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Unreadable contents are moved aside and start over. False when the file
    //is still in the way, in which case it must not be saved over.
    bool load(const QDir& arg_serverDir, QString* argp_error = nullptr);

    //Keeps the most recent players once there are more than MAX_ENTRIES
    bool save(const QDir& arg_serverDir, QString* argp_error = nullptr) const;

    //Marks a player as seen, adding playtime when a session ended
    void record(const QString& arg_uuid, const QString& arg_name,
                const QDateTime& arg_when, qint64 arg_playSeconds = 0);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    const QList<Entry>& entries() const;
    const Entry* find(const QString& arg_uuid, const QString& arg_name) const;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    int mf_findIndex(const QString& arg_uuid, const QString& arg_name) const;
    void mf_indexEntry(int arg_index);
    void mf_unindexEntry(int arg_index);
    void mf_removeAt(int arg_index);
    void mf_rebuildIndexes();
    static qint64 mf_orderKey(const QDateTime& arg_when);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QList<Entry> m_entries;
    QHash<QString, int> m_uuidIndex;
    QMultiHash<QString, int> m_nameIndex;
    std::set<std::pair<qint64, int>> m_byLastSeen;
};
