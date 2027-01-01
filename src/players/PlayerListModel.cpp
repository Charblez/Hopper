//---------------------------------------------------------------------------
// Filename: PlayerListModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerListModel.h"
//---------------------------------------------------------------------------

#include <QHash>
#include <QSet>
#include <algorithm>

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
PlayerListModel::PlayerListModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent) {}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
int PlayerListModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : m_players.size();
}

QVariant PlayerListModel::data(const QModelIndex& arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_index.row() >= m_players.size()) return {};

    const PlayerRecord& player = m_players[arg_index.row()];
    switch(arg_role)
    {
        case KEY_ROLE: return player.key();
        case UUID_ROLE: return player.uuid;
        case NAME_ROLE: return player.name;
        case ONLINE_ROLE: return player.online;
        case OP_ROLE: return player.op;
        case WHITELISTED_ROLE: return player.whitelisted;
        case BANNED_ROLE: return player.banned;
        case LAST_SEEN_ROLE: return player.lastSeen;
        case SKIN_ROLE: return player.skin;
        default: return {};
    }
}

QHash<int, QByteArray> PlayerListModel::roleNames() const
{
    return {{KEY_ROLE, "playerKey"},
            {UUID_ROLE, "uuid"},
            {NAME_ROLE, "playerName"},
            {ONLINE_ROLE, "online"},
            {OP_ROLE, "op"},
            {WHITELISTED_ROLE, "whitelisted"},
            {BANNED_ROLE, "banned"},
            {LAST_SEEN_ROLE, "lastSeen"},
            {SKIN_ROLE, "skin"}};
}

void PlayerListModel::setPlayers(const QList<PlayerRecord>& arg_players)
{
    QHash<QString, int> incoming;
    incoming.reserve(arg_players.size());
    for(int i = 0; i < arg_players.size(); ++i) incoming.insert(arg_players[i].key(), i);

    //Rows keep their place here; the proxy does the sorting
    QSet<QString> present;
    present.reserve(arg_players.size());
    bool rowsChanged = false;
    for(int row = m_players.size() - 1; row >= 0; --row)
    {
        const QString key = m_players[row].key();
        const int source = incoming.value(key, -1);
        if(source < 0)
        {
            beginRemoveRows({}, row, row);
            m_players.removeAt(row);
            endRemoveRows();
            rowsChanged = true;
            continue;
        }

        present.insert(key);
        if(m_players[row] == arg_players[source]) continue;
        const bool nameChanged = m_players[row].name.compare(arg_players[source].name, Qt::CaseInsensitive) != 0;
        m_players[row] = arg_players[source];
        if(nameChanged) rowsChanged = true;
        emit dataChanged(index(row), index(row));
    }

    QList<PlayerRecord> added;
    std::copy_if(arg_players.begin(), arg_players.end(), std::back_inserter(added),
                 [&present](const PlayerRecord& arg_player) { return !present.contains(arg_player.key()); });
    if(!added.isEmpty())
    {
        beginInsertRows({}, m_players.size(), m_players.size() + added.size() - 1);
        m_players.append(added);
        endInsertRows();
        rowsChanged = true;
    }

    if(rowsChanged || m_rowByKey.size() != m_players.size()) mf_reindex();
}

void PlayerListModel::updatePlayers(const QList<PlayerRecord>& arg_records)
{
    QList<PlayerRecord> added;
    for(const PlayerRecord& record : arg_records)
    {
        const QString key = record.key();
        const QString lowerName = record.name.toLower();
        int row = m_rowByKey.value(key, -1);

        //Upgrade a name-only placeholder row once the server provides a uuid
        if(row < 0 && !record.uuid.isEmpty())
        {
            const int candidate = m_rowByName.value(lowerName, -1);
            if(candidate >= 0 && m_players[candidate].uuid.isEmpty()) row = candidate;
        }

        if(row < 0)
        {
            added.append(record);
            continue;
        }

        if(m_players[row] == record) continue;
        const QString oldKey = m_players[row].key();
        const QString oldName = m_players[row].name.toLower();
        m_players[row] = record;
        if(oldKey != key)
        {
            m_rowByKey.remove(oldKey);
            m_rowByKey.insert(key, row);
        }
        if(oldName != lowerName)
        {
            if(m_rowByName.value(oldName, -1) == row) m_rowByName.remove(oldName);
            if(!lowerName.isEmpty()) m_rowByName.insert(lowerName, row);
        }
        emit dataChanged(index(row), index(row));
    }

    if(added.isEmpty()) return;
    const int first = m_players.size();
    beginInsertRows({}, first, first + added.size() - 1);
    for(int i = 0; i < added.size(); ++i)
    {
        const int row = first + i;
        m_players.append(added[i]);
        m_rowByKey.insert(added[i].key(), row);
        const QString lowerName = added[i].name.toLower();
        if(!lowerName.isEmpty() && !m_rowByName.contains(lowerName)) m_rowByName.insert(lowerName, row);
    }
    endInsertRows();
}

bool PlayerListModel::updateSkin(const QString& arg_uuid, const QUrl& arg_skin, bool arg_slim)
{
    const int row = m_rowByKey.value(arg_uuid, -1);
    if(row < 0) return false;
    PlayerRecord& player = m_players[row];
    if(player.skin == arg_skin && player.slimSkin == arg_slim) return true;
    player.skin = arg_skin;
    player.slimSkin = arg_slim;
    emit dataChanged(index(row), index(row), {SKIN_ROLE});
    return true;
}

const PlayerRecord* PlayerListModel::find(const QString& arg_key) const
{
    const int row = m_rowByKey.value(arg_key, -1);
    return row < 0 ? nullptr : &m_players[row];
}

const PlayerRecord* PlayerListModel::findByName(const QString& arg_name) const
{
    const int row = m_rowByName.value(arg_name.toLower(), -1);
    return row < 0 ? nullptr : &m_players[row];
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void PlayerListModel::mf_reindex()
{
    m_rowByKey.clear();
    m_rowByName.clear();
    m_rowByKey.reserve(m_players.size());
    m_rowByName.reserve(m_players.size());
    for(int row = 0; row < m_players.size(); ++row)
    {
        m_rowByKey.insert(m_players[row].key(), row);
        const QString lowerName = m_players[row].name.toLower();
        if(!lowerName.isEmpty() && !m_rowByName.contains(lowerName)) m_rowByName.insert(lowerName, row);
    }
}
