//---------------------------------------------------------------------------
// Filename: LogFilesModel.h
// Author: Charles Bassani
// Description: Log files in a server's logs folder, newest first
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QPointer>

#include "../instance/GameInstance.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class LogFilesModel : public QAbstractListModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(GameInstance* instance READ instance WRITE setInstance NOTIFY instanceChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum Roles
    {
        NAME_ROLE = Qt::UserRole + 1,
        PATH_ROLE,
        SIZE_ROLE,
        MODIFIED_ROLE,
        LATEST_ROLE
    };

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit LogFilesModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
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
    struct LogFile
    {
        QString name;
        QString path;
        qint64 size = 0;
        QDateTime modified;
    };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    QString mf_logsDir() const;
    static QString mf_sizeText(qint64 arg_bytes);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<GameInstance> mp_instance;
    QList<LogFile> m_files;
    QFileSystemWatcher m_watcher;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void instanceChanged();
    void countChanged();
};
