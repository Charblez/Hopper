//---------------------------------------------------------------------------
// Filename: JavaRuntimeListModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JavaRuntimeListModel.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
JavaRuntimeListModel::JavaRuntimeListModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int JavaRuntimeListModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : m_runtimes.size();
}

QVariant JavaRuntimeListModel::data(const QModelIndex& arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_index.row() >= m_runtimes.size()) return {};

    const JavaRuntimeInfo& runtime = m_runtimes[arg_index.row()];
    switch(arg_role)
    {
        case PATH_ROLE: return runtime.path;
        case LABEL_ROLE: return runtime.label();
        case VERSION_ROLE: return runtime.version;
        case MAJOR_VERSION_ROLE: return runtime.majorVersion;
        default: return {};
    }
}

QHash<int, QByteArray> JavaRuntimeListModel::roleNames() const
{
    return {{PATH_ROLE, "path"},
            {LABEL_ROLE, "label"},
            {VERSION_ROLE, "version"},
            {MAJOR_VERSION_ROLE, "majorVersion"}};
}

void JavaRuntimeListModel::setRuntimes(const QList<JavaRuntimeInfo>& arg_runtimes)
{
    beginResetModel();
    m_runtimes = arg_runtimes;
    endResetModel();
    emit countChanged();
}

void JavaRuntimeListModel::addRuntime(const JavaRuntimeInfo& arg_runtime)
{
    beginInsertRows({}, m_runtimes.size(), m_runtimes.size());
    m_runtimes.append(arg_runtime);
    endInsertRows();
    emit countChanged();
}

const QList<JavaRuntimeInfo>& JavaRuntimeListModel::runtimes() const
{
    return m_runtimes;
}
