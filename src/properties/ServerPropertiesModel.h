//---------------------------------------------------------------------------
// Filename: ServerPropertiesModel.h
// Author: Charles Bassani
// Description: Editable view of a server's server.properties. Edits are
//              staged until saved; outside changes reload it.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QMap>
#include <QPointer>

#include "../properties/ServerPropertySchema.h"
#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerPropertiesModel : public QAbstractListModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Server* server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(bool exists READ exists NOTIFY loaded)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(QStringList editedLabels READ editedLabels NOTIFY editsChanged)
    Q_PROPERTY(bool changedOnDisk READ changedOnDisk NOTIFY changedOnDiskChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY loaded)
    Q_PROPERTY(QStringList categories READ categories CONSTANT)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum Roles
    {
        KEY_ROLE = Qt::UserRole + 1,
        LABEL_ROLE,
        DESCRIPTION_ROLE,
        CATEGORY_ROLE,
        CATEGORY_INDEX_ROLE,
        TYPE_ROLE,
        OPTIONS_ROLE,
        MINIMUM_ROLE,
        MAXIMUM_ROLE,
        VALUE_ROLE,
        MODIFIED_ROLE
    };

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerPropertiesModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE QString value(const QString& arg_key) const;
    Q_INVOKABLE void setValue(const QString& arg_key, const QString& arg_value);
    Q_INVOKABLE bool save();
    Q_INVOKABLE void revert();
    Q_INVOKABLE void revertKey(const QString& arg_key);
    Q_INVOKABLE void reload();

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    bool exists() const;
    bool dirty() const;
    QStringList editedLabels() const;
    bool changedOnDisk() const;
    QString errorText() const;
    QStringList categories() const;

    void setServer(Server* argp_server);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    QString mf_path() const;
    void mf_watch();
    void mf_recordStamp();
    void mf_onDirectoryChanged();
    void mf_onDiskChanged();
    void mf_setError(const QString& arg_error);
    int mf_row(const QString& arg_key) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    struct Row
    {
        ServerPropertySchema schema;
        QString savedValue;
    };

    QPointer<Server> mp_server;
    QList<Row> m_rows;
    QMap<QString, QString> m_edits;
    QFileSystemWatcher m_watcher;
    bool m_exists = false;
    bool m_stampValid = false;
    qint64 m_lastModifiedMs = 0;
    qint64 m_fileSize = -1;
    bool m_changedOnDisk = false;
    QString m_errorText;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void loaded();
    void dirtyChanged();
    void editsChanged();
    void changedOnDiskChanged();
    void errorTextChanged();
};
