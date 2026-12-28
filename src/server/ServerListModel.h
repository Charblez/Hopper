//---------------------------------------------------------------------------
// Filename: ServerListModel.h
// Author: Charles Bassani
// Description: List model for servers
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QSet>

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
        MODEL_DATA_ROLE = Qt::UserRole + 1
    };

    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerListModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE Server* getServer(const QString& arg_id);
    Q_INVOKABLE bool containsName(const QString& arg_serverName);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setServers(QList<Server*>* argp_servers);
    void addServer(Server* argp_server);
    void removeServer(const QString& arg_id);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_connectSignals(Server* argp_server);
    void mf_serverDataChanged(Server* argp_server);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QList<Server*>* mp_servers = nullptr;
    QSet<QString> m_serverNames;
    QHash<QString, Server*> m_serverLUT;
};
