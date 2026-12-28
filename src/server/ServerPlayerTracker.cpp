//---------------------------------------------------------------------------
// Filename: ServerPlayerTracker.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerPlayerTracker.h"
//---------------------------------------------------------------------------

#include <QSet>
#include <algorithm>

#include "src/players/PlayerListFile.h"
#include "src/players/PlayerLogLine.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool ServerPlayerTracker::processLine(const PlayerLogLine& arg_line)
{
    switch(arg_line.type)
    {
        case PlayerLogLine::JOINED: return mf_addPlayer(arg_line.name);
        case PlayerLogLine::LEFT: return mf_removePlayer(arg_line.name);
        case PlayerLogLine::ONLINE_LIST: return mf_replacePlayers(arg_line.names);
        default: return false;
    }
}

void ServerPlayerTracker::clear()
{
    m_onlinePlayers.clear();
}

QStringList ServerPlayerTracker::onlinePlayers() const
{
    return m_onlinePlayers;
}

QStringList ServerPlayerTracker::knownPlayers(const QDir& arg_serverDir)
{
    QSet<QString> seenLower;
    QStringList names;

    for(const PlayerListFile::eKind kind : {PlayerListFile::NAME_CACHE, PlayerListFile::OPS,
                                            PlayerListFile::WHITELIST, PlayerListFile::BANS})
    {
        QList<PlayerListFile::Entry> entries;
        if(!PlayerListFile::read(arg_serverDir, kind, entries)) continue;

        for(const PlayerListFile::Entry& entry : std::as_const(entries))
        {
            const QString lower = entry.name.toLower();
            if(lower.isEmpty() || seenLower.contains(lower)) continue;
            seenLower.insert(lower);
            names.append(entry.name);
        }
    }

    std::sort(names.begin(), names.end(), [](const QString& a, const QString& b) {
        return a.compare(b, Qt::CaseInsensitive) < 0;
    });
    return names;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool ServerPlayerTracker::mf_addPlayer(const QString& arg_name)
{
    const QString trimmed = arg_name.trimmed();
    if(trimmed.isEmpty()) return false;

    for(QString& existing : m_onlinePlayers)
    {
        if(existing.compare(trimmed, Qt::CaseInsensitive) == 0)
        {
            if(existing == trimmed) return false;
            existing = trimmed;
            return true;
        }
    }

    m_onlinePlayers.append(trimmed);
    return true;
}

bool ServerPlayerTracker::mf_removePlayer(const QString& arg_name)
{
    const QString trimmed = arg_name.trimmed();
    if(trimmed.isEmpty()) return false;

    for(qsizetype i = 0; i < m_onlinePlayers.size(); ++i)
    {
        if(m_onlinePlayers[i].compare(trimmed, Qt::CaseInsensitive) == 0)
        {
            m_onlinePlayers.removeAt(i);
            return true;
        }
    }
    return false;
}

bool ServerPlayerTracker::mf_replacePlayers(const QStringList& arg_players)
{
    QStringList deduped;
    QSet<QString> seen;
    for(const QString& name : arg_players)
    {
        const QString trimmed = name.trimmed();
        const QString lower = trimmed.toLower();
        if(trimmed.isEmpty() || seen.contains(lower)) continue;
        seen.insert(lower);
        deduped.append(trimmed);
    }

    if(deduped == m_onlinePlayers) return false;
    m_onlinePlayers = deduped;
    return true;
}
