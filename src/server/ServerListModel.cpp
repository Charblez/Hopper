//---------------------------------------------------------------------------
// Filename: ServerListModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerListModel.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerListModel::ServerListModel(QObject *argp_parent)
    : QAbstractListModel(argp_parent) {}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
Server *ServerListModel::getServer(const QString &arg_id)
{
    return m_serverLUT.value(arg_id);
}

bool ServerListModel::containsName(const QString &arg_serverName)
{
    return m_serverNames.contains(arg_serverName.toLower());
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int ServerListModel::rowCount(const QModelIndex &arg_index) const
{
    return arg_index.isValid() ? 0 : mp_servers->size();
}

QVariant ServerListModel::data(const QModelIndex &arg_index, int arg_role) const
{
    if(!arg_index.isValid() || !mp_servers) return QVariant();

    int row = arg_index.row();
    if(row < 0 || row >= mp_servers->size()) return QVariant();

    Server* p_server = mp_servers->at(row);
    if(!p_server) return QVariant();

    switch(arg_role)
    {
        case MODEL_DATA_ROLE:
            return QVariant::fromValue(p_server);
        default:
            return QVariant();
    }
}

QHash<int, QByteArray> ServerListModel::roleNames() const
{
    return {{MODEL_DATA_ROLE, "modelData"}};
}

void ServerListModel::setServers(QList<Server *> *argp_servers)
{
    beginResetModel();

    if(mp_servers && mp_servers != argp_servers) delete mp_servers;

    mp_servers = argp_servers;
    m_serverLUT.clear();
    m_serverNames.clear();

    if(mp_servers)
    {
        for(Server* p_server : *mp_servers)
        {
            if(p_server)
            {
                m_serverLUT.insert(p_server->id(), p_server);
                m_serverNames.insert(p_server->name().toLower());
            }
        }
    }

    endResetModel();
}

void ServerListModel::addServer(Server *arg_server)
{
    if(!arg_server || !mp_servers) return;

    int index = mp_servers->size();

    beginInsertRows(QModelIndex(), index, index);

    mp_servers->append(arg_server);
    m_serverLUT.insert(arg_server->id(), arg_server);
    m_serverNames.insert(arg_server->name().toLower());

    endInsertRows();
}

void ServerListModel::removeServer(const QString &arg_id)
{
    if(!mp_servers || !m_serverLUT.value(arg_id)) return;

    Server* p_server = m_serverLUT.value(arg_id);
    int row = mp_servers->indexOf(p_server);

    if(row == -1) return;

    beginRemoveRows(QModelIndex(), row, row);

    mp_servers->removeAt(row);
    m_serverLUT.remove(arg_id);
    m_serverNames.remove(p_server->name());

    endRemoveRows();
}


