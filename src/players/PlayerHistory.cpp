//---------------------------------------------------------------------------
// Filename: PlayerHistory.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerHistory.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <limits>

#include "src/core/JsonUtils.h"
#include "src/core/Logging.h"
#include "src/players/PlayerIdentity.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool PlayerHistory::load(const QDir& arg_serverDir, QString* argp_error)
{
    m_entries.clear();
    mf_rebuildIndexes();
    QFile file(arg_serverDir.filePath(FILE_NAME));
    if(!file.exists()) return true;

    if(!file.open(QIODevice::ReadOnly))
    {
        if(argp_error) *argp_error = file.errorString();
        return false;
    }

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    file.close();
    if(!document.isObject() || !document.object().value("players").isArray())
    {
        const QString aside = file.fileName() + ".broken";
        QFile::remove(aside);
        qCWarning(FS) << "Player history can't be read, moving it to" << aside;
        if(QFile::rename(file.fileName(), aside)) return true;
        if(argp_error) *argp_error = QStringLiteral("The unreadable history file couldn't be moved.");
        return false;
    }

    const QJsonArray players = document.object().value("players").toArray();
    for(const QJsonValue& value : players)
    {
        const QJsonObject object = value.toObject();
        Entry entry;
        entry.uuid = PlayerIdentity::normalizedUuid(object.value("uuid").toString());
        entry.name = object.value("name").toString();
        entry.firstSeen = QDateTime::fromString(object.value("first_seen").toString(), Qt::ISODate);
        entry.lastSeen = QDateTime::fromString(object.value("last_seen").toString(), Qt::ISODate);
        entry.playSeconds = qMax<qint64>(0, object.value("play_seconds").toInteger());
        if(!entry.name.isEmpty()) m_entries.append(entry);
    }

    if(m_entries.size() > MAX_ENTRIES)
    {
        std::sort(m_entries.begin(), m_entries.end(), [](const Entry& arg_left, const Entry& arg_right)
        {
            return arg_left.lastSeen > arg_right.lastSeen;
        });
        m_entries.resize(MAX_ENTRIES);
    }
    mf_rebuildIndexes();
    return true;
}

bool PlayerHistory::save(const QDir& arg_serverDir, QString* argp_error) const
{
    QJsonArray players;
    for(const Entry& entry : std::as_const(m_entries))
    {
        players.append(QJsonObject{{"uuid", PlayerIdentity::dashedUuid(entry.uuid)},
                                   {"name", entry.name},
                                   {"first_seen", entry.firstSeen.toUTC().toString(Qt::ISODate)},
                                   {"last_seen", entry.lastSeen.toUTC().toString(Qt::ISODate)},
                                   {"play_seconds", entry.playSeconds}});
    }
    return JsonUtils::writeObject(arg_serverDir.filePath(FILE_NAME), {{"players", players}}, argp_error);
}

void PlayerHistory::record(const QString& arg_uuid, const QString& arg_name,
                           const QDateTime& arg_when, qint64 arg_playSeconds)
{
    const QString uuid = PlayerIdentity::normalizedUuid(arg_uuid);
    int idx = mf_findIndex(uuid, arg_name);
    if(idx >= 0)
    {
        mf_unindexEntry(idx);
        Entry& entry = m_entries[idx];
        if(entry.uuid.isEmpty()) entry.uuid = uuid;
        entry.name = arg_name;
        if(!entry.firstSeen.isValid()) entry.firstSeen = arg_when;
        entry.lastSeen = arg_when;
        entry.playSeconds += qMax<qint64>(0, arg_playSeconds);
        mf_indexEntry(idx);
        return;
    }

    if(m_entries.size() >= MAX_ENTRIES)
    {
        const qint64 newKey = mf_orderKey(arg_when);
        if(!m_byLastSeen.empty() && newKey < m_byLastSeen.begin()->first) return;
        while(m_entries.size() >= MAX_ENTRIES)
            mf_removeAt(m_byLastSeen.empty() ? 0 : m_byLastSeen.begin()->second);
    }

    idx = m_entries.size();
    m_entries.append({uuid, arg_name, arg_when, arg_when, qMax<qint64>(0, arg_playSeconds)});
    mf_indexEntry(idx);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
const QList<PlayerHistory::Entry>& PlayerHistory::entries() const { return m_entries; }

const PlayerHistory::Entry* PlayerHistory::find(const QString& arg_uuid, const QString& arg_name) const
{
    const int idx = mf_findIndex(PlayerIdentity::normalizedUuid(arg_uuid), arg_name);
    return idx >= 0 ? &m_entries[idx] : nullptr;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
int PlayerHistory::mf_findIndex(const QString& arg_uuid, const QString& arg_name) const
{
    if(!arg_uuid.isEmpty())
    {
        const auto it = m_uuidIndex.constFind(arg_uuid);
        if(it != m_uuidIndex.constEnd()) return it.value();
    }

    //Without an id only the name is left. An entry with another id is someone
    //else who used the name before.
    const QString lower = arg_name.toLower();
    int best = -1;
    for(auto it = m_nameIndex.constFind(lower); it != m_nameIndex.constEnd() && it.key() == lower; ++it)
    {
        const int idx = it.value();
        if(!arg_uuid.isEmpty() && !m_entries[idx].uuid.isEmpty()) continue;
        if(best < 0 || idx < best) best = idx;
    }
    return best;
}

void PlayerHistory::mf_indexEntry(int arg_index)
{
    const Entry& entry = m_entries[arg_index];
    if(!entry.uuid.isEmpty()) m_uuidIndex.insert(entry.uuid, arg_index);
    if(!entry.name.isEmpty()) m_nameIndex.insert(entry.name.toLower(), arg_index);
    m_byLastSeen.insert({mf_orderKey(entry.lastSeen), arg_index});
}

void PlayerHistory::mf_unindexEntry(int arg_index)
{
    const Entry& entry = m_entries[arg_index];
    if(!entry.uuid.isEmpty())
    {
        const auto it = m_uuidIndex.find(entry.uuid);
        if(it != m_uuidIndex.end() && it.value() == arg_index) m_uuidIndex.erase(it);
    }
    if(!entry.name.isEmpty()) m_nameIndex.remove(entry.name.toLower(), arg_index);
    m_byLastSeen.erase({mf_orderKey(entry.lastSeen), arg_index});
}

void PlayerHistory::mf_removeAt(int arg_index)
{
    mf_unindexEntry(arg_index);
    const int lastIndex = m_entries.size() - 1;
    if(arg_index != lastIndex)
    {
        mf_unindexEntry(lastIndex);
        m_entries[arg_index] = std::move(m_entries[lastIndex]);
        m_entries.removeLast();
        mf_indexEntry(arg_index);
    }
    else
    {
        m_entries.removeLast();
    }
}

void PlayerHistory::mf_rebuildIndexes()
{
    m_uuidIndex.clear();
    m_nameIndex.clear();
    m_byLastSeen.clear();
    m_uuidIndex.reserve(m_entries.size());
    m_nameIndex.reserve(m_entries.size());
    for(int i = 0; i < m_entries.size(); ++i) mf_indexEntry(i);
}

qint64 PlayerHistory::mf_orderKey(const QDateTime& arg_when)
{
    return arg_when.isValid() ? arg_when.toMSecsSinceEpoch() : std::numeric_limits<qint64>::min();
}
