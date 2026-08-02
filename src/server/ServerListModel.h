//---------------------------------------------------------------------------
// Filename: ServerListModel.h
// Author: Charles Bassani
// Description: List model for servers
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerListModel : public QAbstractListModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum Roles
    {
        NAME_ROLE = Qt::UserRole + 1,
        CREATED_AT_ROLE,
        VERSION_INFO_ROLE,
        FLAVOR_INFO_ROLE,
        JAVA_XMS_ROLE,
        JAVA_XMX_ROLE,
        JAVA_BINARY_ROLE,
        JAVA_ARGS_ROLE,
        SERVER_DIR_ROLE,
        STATUS_ROLE,
        HAS_ICON_ROLE,
        ID_ROLE
    };

    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerListModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setServers(QList<Server*>* argp_servers);
    void addServer(Server* arg_server);
    void removeServer(const int arg_index);
    void removeServer(Server* arg_server);
    Server* at(const int arg_index);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QList<Server*>* mp_servers;
    QHash<Server*, int> m_serverIndexLUT;
};

