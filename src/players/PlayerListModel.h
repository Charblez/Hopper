//---------------------------------------------------------------------------
// Filename: PlayerListModel.h
// Author: Charles Bassani
// Description: Every player of a server, updated in place so the list
//              keeps its scroll position
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QList>

#include "src/players/PlayerRecord.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerListModel : public QAbstractListModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum Roles
    {
        KEY_ROLE = Qt::UserRole + 1,
        UUID_ROLE,
        NAME_ROLE,
        ONLINE_ROLE,
        OP_ROLE,
        WHITELISTED_ROLE,
        BANNED_ROLE,
        LAST_SEEN_ROLE,
        SKIN_ROLE
    };

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit PlayerListModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setPlayers(const QList<PlayerRecord>& arg_players);
    const PlayerRecord* find(const QString& arg_key) const;
    const PlayerRecord* findByName(const QString& arg_name) const;

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QList<PlayerRecord> m_players;
};
