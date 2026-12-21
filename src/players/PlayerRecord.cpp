//---------------------------------------------------------------------------
// Filename: PlayerRecord.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerRecord.h"
//---------------------------------------------------------------------------

#include "src/players/PlayerActivity.h"

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    //Finds or adds players while the sources are merged
    class Collector
    {
    public:
        PlayerRecord& player(const QString& arg_uuid, const QString& arg_name)
        {
            const QString name = arg_name.toLower();
            int row = arg_uuid.isEmpty() ? m_byName.value(name, -1) : m_byUuid.value(arg_uuid, -1);

            //A player known only by name gets the id once a source has it
            if(row < 0 && !arg_uuid.isEmpty())
            {
                row = m_byName.value(name, -1);
                if(row >= 0 && !players[row].uuid.isEmpty()) row = -1;
            }

            if(row < 0)
            {
                row = players.size();
                players.append(PlayerRecord());
            }

            PlayerRecord& record = players[row];
            if(record.name.isEmpty()) record.name = arg_name;
            if(record.uuid.isEmpty()) record.uuid = arg_uuid;
            if(!record.uuid.isEmpty()) m_byUuid.insert(record.uuid, row);
            if(!name.isEmpty() && !m_byName.contains(name)) m_byName.insert(name, row);
            return record;
        }

        QList<PlayerRecord> players;

    private:
        QHash<QString, int> m_byUuid;
        QHash<QString, int> m_byName;
    };
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QList<PlayerRecord> PlayerRecord::collect(const Lists& arg_lists, const QStringList& arg_online,
                                          PlayerActivity* argp_activity)
{
    Collector collector;
    for(const PlayerListFile::Entry& entry : arg_lists.cached)
        collector.player(entry.uuid, entry.name);
    for(const PlayerListFile::Entry& entry : arg_lists.ops) collector.player(entry.uuid, entry.name).op = true;
    for(const PlayerListFile::Entry& entry : arg_lists.whitelisted)
        collector.player(entry.uuid, entry.name).whitelisted = true;

    const QDateTime now = QDateTime::currentDateTime();
    for(const PlayerListFile::Entry& entry : arg_lists.banned)
    {
        PlayerRecord& player = collector.player(entry.uuid, entry.name);
        if(entry.expires.isValid() && entry.expires <= now) continue;
        player.banned = true;
        player.banReason = entry.reason;
    }

    //Covers everyone who played before Hopper kept a history
    for(PlayerRecord& player : collector.players) player.lastSeen = arg_lists.lastPlayed.value(player.uuid);

    if(argp_activity)
    {
        for(const PlayerHistory::Entry& entry : argp_activity->history().entries())
        {
            PlayerRecord& player = collector.player(entry.uuid, entry.name);
            player.firstSeen = entry.firstSeen;
            if(!player.lastSeen.isValid() || entry.lastSeen > player.lastSeen) player.lastSeen = entry.lastSeen;
            player.playSeconds = entry.playSeconds;
        }
    }

    for(const QString& name : arg_online)
    {
        PlayerRecord& player = collector.player(argp_activity ? argp_activity->uuidOf(name) : QString(), name);
        player.online = true;
        if(argp_activity) player.sessionStart = argp_activity->sessionStart(name);
    }
    return collector.players;
}

QString PlayerRecord::key() const
{
    return uuid.isEmpty() ? "name:" + name.toLower() : uuid;
}
