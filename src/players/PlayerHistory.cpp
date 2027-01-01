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

#include "src/core/JsonUtils.h"
#include "src/core/Logging.h"
#include "src/players/PlayerIdentity.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool PlayerHistory::load(const QDir& arg_serverDir, QString* argp_error)
{
    m_entries.clear();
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
    return true;
}

bool PlayerHistory::save(const QDir& arg_serverDir, QString* argp_error) const
{
    QList<Entry> kept = m_entries;
    if(kept.size() > MAX_ENTRIES)
    {
        std::sort(kept.begin(), kept.end(), [](const Entry& arg_left, const Entry& arg_right)
        {
            return arg_left.lastSeen > arg_right.lastSeen;
        });
        kept.resize(MAX_ENTRIES);
    }

    QJsonArray players;
    for(const Entry& entry : std::as_const(kept))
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
    Entry& entry = mf_entry(PlayerIdentity::normalizedUuid(arg_uuid), arg_name);
    entry.name = arg_name;
    if(!entry.firstSeen.isValid()) entry.firstSeen = arg_when;
    entry.lastSeen = arg_when;
    entry.playSeconds += qMax<qint64>(0, arg_playSeconds);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
const QList<PlayerHistory::Entry>& PlayerHistory::entries() const { return m_entries; }

const PlayerHistory::Entry* PlayerHistory::find(const QString& arg_uuid, const QString& arg_name) const
{
    const QString uuid = PlayerIdentity::normalizedUuid(arg_uuid);
    if(!uuid.isEmpty())
    {
        for(const Entry& entry : m_entries)
            if(entry.uuid == uuid) return &entry;
    }

    for(const Entry& entry : m_entries)
    {
        if(entry.name.compare(arg_name, Qt::CaseInsensitive) != 0) continue;
        if(!uuid.isEmpty() && !entry.uuid.isEmpty()) continue;
        return &entry;
    }
    return nullptr;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
PlayerHistory::Entry& PlayerHistory::mf_entry(const QString& arg_uuid, const QString& arg_name)
{
    if(!arg_uuid.isEmpty())
    {
        for(Entry& entry : m_entries)
            if(entry.uuid == arg_uuid) return entry;
    }

    //Without an id only the name is left. An entry with another id is someone
    //else who used the name before.
    for(Entry& entry : m_entries)
    {
        if(entry.name.compare(arg_name, Qt::CaseInsensitive) != 0) continue;
        if(!arg_uuid.isEmpty() && !entry.uuid.isEmpty()) continue;
        if(entry.uuid.isEmpty()) entry.uuid = arg_uuid;
        return entry;
    }

    m_entries.append({arg_uuid, arg_name, {}, {}, 0});
    return m_entries.last();
}
