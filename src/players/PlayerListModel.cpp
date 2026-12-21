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
    for(int i = 0; i < arg_players.size(); ++i) incoming.insert(arg_players[i].key(), i);

    //Rows keep their place here; the proxy does the sorting
    QSet<QString> present;
    for(int row = m_players.size() - 1; row >= 0; --row)
    {
        const QString key = m_players[row].key();
        const int source = incoming.value(key, -1);
        if(source < 0)
        {
            beginRemoveRows({}, row, row);
            m_players.removeAt(row);
            endRemoveRows();
            continue;
        }

        present.insert(key);
        if(m_players[row] == arg_players[source]) continue;
        m_players[row] = arg_players[source];
        emit dataChanged(index(row), index(row));
    }

    QList<PlayerRecord> added;
    std::copy_if(arg_players.begin(), arg_players.end(), std::back_inserter(added),
                 [&present](const PlayerRecord& arg_player) { return !present.contains(arg_player.key()); });
    if(added.isEmpty()) return;

    beginInsertRows({}, m_players.size(), m_players.size() + added.size() - 1);
    m_players.append(added);
    endInsertRows();
}

const PlayerRecord* PlayerListModel::find(const QString& arg_key) const
{
    const auto it = std::find_if(m_players.begin(), m_players.end(),
                                 [&arg_key](const PlayerRecord& arg_player) { return arg_player.key() == arg_key; });
    return it == m_players.end() ? nullptr : &*it;
}

const PlayerRecord* PlayerListModel::findByName(const QString& arg_name) const
{
    const auto it = std::find_if(m_players.begin(), m_players.end(), [&arg_name](const PlayerRecord& arg_player)
    {
        return arg_player.name.compare(arg_name, Qt::CaseInsensitive) == 0;
    });
    return it == m_players.end() ? nullptr : &*it;
}
