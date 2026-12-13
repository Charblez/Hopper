//---------------------------------------------------------------------------
// Filename: JavaRuntimeListModel.h
// Author: Charles Bassani
// Description: Model to display installed java runtimes
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>

#include "../java/JavaRuntimeInfo.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JavaRuntimeListModel : public QAbstractListModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum Roles
    {
        PATH_ROLE = Qt::UserRole + 1,
        LABEL_ROLE,
        VERSION_ROLE,
        MAJOR_VERSION_ROLE
    };

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit JavaRuntimeListModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setRuntimes(const QList<JavaRuntimeInfo>& arg_runtimes);
    void addRuntime(const JavaRuntimeInfo& arg_runtime);
    const QList<JavaRuntimeInfo>& runtimes() const;

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QList<JavaRuntimeInfo> m_runtimes;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void countChanged();
};
