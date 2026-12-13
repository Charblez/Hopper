//---------------------------------------------------------------------------
// Filename: ServerListModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerListModel.h"
//---------------------------------------------------------------------------

#include <memory>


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
    if(arg_index.isValid() || !mp_servers) return 0;
    return mp_servers->size();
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
    if(mp_servers == argp_servers) return;

    beginResetModel();

    if(mp_servers)
    {
        while(mp_servers->size() > 0) delete mp_servers->takeAt(0);
        delete mp_servers;
        m_serverLUT.clear();
        m_serverNames.clear();
    }

    mp_servers = argp_servers;

    if(mp_servers)
    {
        for(Server* p_server : *mp_servers)
        {
            if(p_server)
            {
                m_serverLUT.insert(p_server->id(), p_server);
                m_serverNames.insert(p_server->name().toLower());
                mf_connectSignals(p_server);
            }
        }
    }

    endResetModel();
}

void ServerListModel::addServer(Server *argp_server)
{
    if(!argp_server || !mp_servers) return;

    int index = mp_servers->size();
    beginInsertRows(QModelIndex(), index, index);

    mp_servers->append(argp_server);
    m_serverLUT.insert(argp_server->id(), argp_server);
    m_serverNames.insert(argp_server->name().toLower());
    mf_connectSignals(argp_server);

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
    m_serverNames.remove(p_server->name().toLower());

    endRemoveRows();
}

void ServerListModel::mf_connectSignals(Server *argp_server)
{
    const auto previousName = std::make_shared<QString>(argp_server->name().toLower());
    QObject::connect(argp_server, &Server::nameChanged,
                     this, [this, argp_server, previousName]() {
        m_serverNames.remove(*previousName);
        *previousName = argp_server->name().toLower();
        m_serverNames.insert(*previousName);
        mf_serverDataChanged(argp_server);
    });
    QObject::connect(argp_server, &Server::createdAtChanged,
                     this, [this, argp_server](){ mf_serverDataChanged(argp_server); });
    QObject::connect(argp_server, &Server::versionInfoChanged,
                     this, [this, argp_server](){ mf_serverDataChanged(argp_server); });
    QObject::connect(argp_server, &Server::flavorInfoChanged,
                     this, [this, argp_server](){ mf_serverDataChanged(argp_server); });
    QObject::connect(argp_server, &Server::statusChanged,
                     this, [this, argp_server](){ mf_serverDataChanged(argp_server); });
    QObject::connect(argp_server, &Server::favoritedChanged,
                     this, [this, argp_server](){ mf_serverDataChanged(argp_server); });
    QObject::connect(argp_server, &Server::hasIconChanged,
                     this, [this, argp_server](){ mf_serverDataChanged(argp_server); });
    QObject::connect(argp_server, &Server::iconChanged,
                     this, [this, argp_server](){ mf_serverDataChanged(argp_server); });
}

void ServerListModel::mf_serverDataChanged(Server *argp_server)
{
    const int row = mp_servers->indexOf(argp_server);

    if(row < 0) return;

    const QModelIndex modelIndex = index(row, 0);

    emit dataChanged(modelIndex, modelIndex, { MODEL_DATA_ROLE });
}

