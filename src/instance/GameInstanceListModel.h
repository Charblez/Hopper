//---------------------------------------------------------------------------
// Filename: GameInstanceListModel.h
// Author: Charles Bassani
// Description: List model for instances
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QSet>

#include "../instance/GameInstance.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class GameInstanceListModel : public QAbstractListModel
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
    explicit GameInstanceListModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE GameInstance* getInstance(const QString& arg_id);
    Q_INVOKABLE bool containsName(const QString& arg_name);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

    //Takes ownership, deleting the instances it held before
    void setInstances(const QList<GameInstance*>& arg_instances);
    void addInstance(GameInstance* argp_instance);
    void removeInstance(const QString& arg_id);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_connectSignals(GameInstance* argp_instance);
    void mf_dataChanged(GameInstance* argp_instance);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QList<GameInstance*> m_instances;
    QSet<QString> m_names;
    QHash<QString, GameInstance*> m_instanceLUT;
};
