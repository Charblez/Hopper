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
// Public Functions
//---------------------------------------------------------------------------
int ServerListModel::rowCount(const QModelIndex &arg_index) const
{
    return arg_index.isValid() ? 0 : mp_servers->size();
}

QVariant ServerListModel::data(const QModelIndex &arg_index, int arg_role) const
{
    if(!arg_index.isValid()) return {};

    Server* p_key = (*mp_servers)[arg_index.row()];

    switch(arg_role)
    {
        case NAME_ROLE:
            return p_key->name();
        case CREATED_AT_ROLE:
            return p_key->createdAt();
        case VERSION_INFO_ROLE:
            return QVariant::fromValue(p_key->versionInfo());
        case FLAVOR_INFO_ROLE:
            return QVariant::fromValue(p_key->flavorInfo());
        case JAVA_XMS_ROLE:
            return p_key->javaXms();
        case JAVA_XMX_ROLE:
            return p_key->javaXms();
        case JAVA_BINARY_ROLE:
            return p_key->javaBinary();
        case JAVA_ARGS_ROLE:
            return p_key->javaArgs();
        case SERVER_DIR_ROLE:
            return p_key->serverDir().absolutePath();
        case STATUS_ROLE:
            return p_key->status();
        case HAS_ICON_ROLE:
            return p_key->hasIcon();
        case ID_ROLE:
            return p_key->id();
        default:
            return {};
    }
}

QHash<int, QByteArray> ServerListModel::roleNames() const
{
    return {{NAME_ROLE, "name"},
            {CREATED_AT_ROLE, "createdAt"},
            {VERSION_INFO_ROLE, "versionInfo"},
            {FLAVOR_INFO_ROLE, "flavorInfo"},
            {JAVA_XMS_ROLE, "javaXms"},
            {JAVA_XMX_ROLE, "javaXms"},
            {JAVA_BINARY_ROLE, "javaBinary"},
            {JAVA_ARGS_ROLE, "javaArgs"},
            {SERVER_DIR_ROLE, "serverDir"},
            {STATUS_ROLE, "status"},
            {HAS_ICON_ROLE, "hasIcon"},
            {ID_ROLE, "id"}};
}

void ServerListModel::setServers(QList<Server *> *argp_servers)
{
    beginResetModel();
    mp_servers = argp_servers;
    int size = mp_servers->size();
    for(int i = 0; i < size; ++i) m_serverIndexLUT.insert((*mp_servers)[i], i);
    endResetModel();
}

void ServerListModel::addServer(Server *arg_server)
{
    int index = mp_servers->size();

    beginInsertRows(QModelIndex(), index, index);
    mp_servers->append(arg_server);
    m_serverIndexLUT.insert(arg_server, mp_servers->size() - 1);
    endInsertRows();
}

void ServerListModel::removeServer(const int arg_index)
{
    if(arg_index >= mp_servers->size()) return;

    beginRemoveRows(QModelIndex(), arg_index, arg_index);
    mp_servers->remove(arg_index);
    endRemoveRows();
}

void ServerListModel::removeServer(Server *arg_server)
{
    if(!m_serverIndexLUT.contains(arg_server)) return;
    int index = m_serverIndexLUT[arg_server];

    beginRemoveRows(QModelIndex(), index, index);
    mp_servers->remove(index);
    m_serverIndexLUT.remove(arg_server);
    endRemoveRows();
}

Server *ServerListModel::at(const int arg_index)
{
    if(arg_index >= mp_servers->size()) return nullptr;
    else return (*mp_servers)[arg_index];
}
