//---------------------------------------------------------------------------
// Filename: FileLocationsModel.h
// Author: Charles Bassani
// Description: The folders of a server or client worth opening, such as its world,
//              logs and mods
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QPointer>

#include "../instance/GameInstance.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FileLocationsModel : public QAbstractListModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(GameInstance* instance READ instance WRITE setInstance NOTIFY instanceChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum Roles
    {
        KEY_ROLE = Qt::UserRole + 1,
        LABEL_ROLE,
        DESCRIPTION_ROLE,
        PATH_ROLE,
        EXISTS_ROLE,
        CREATABLE_ROLE
    };

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit FileLocationsModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    //Opens the folder in the system file manager, creating it if allowed
    Q_INVOKABLE bool open(const QString& arg_key);
    Q_INVOKABLE bool copyPath(const QString& arg_key) const;
    Q_INVOKABLE void refresh();

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    GameInstance* instance() const;
    void setInstance(GameInstance* argp_instance);

private:
    //-----------------------------------------------------------------------
    // Private Types
    //-----------------------------------------------------------------------
    struct Location
    {
        QString key;
        QString label;
        QString description;
        QString path;
        bool creatable = false;
    };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_addServerLocations();
    void mf_addClientLocations();
    const Location* mf_find(const QString& arg_key) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<GameInstance> mp_instance;
    QList<Location> m_locations;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void instanceChanged();
    void openFailed(const QString& arg_reason);
};
