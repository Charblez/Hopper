//---------------------------------------------------------------------------
// Filename: VersionListModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VersionListModel.h"
//---------------------------------------------------------------------------

#include "src/core/Logging.h"
#include "src/database/DatabaseManager.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
VersionListModel::VersionListModel(QObject *argp_parent)
    : QAbstractListModel(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int VersionListModel::rowCount(const QModelIndex &arg_index) const
{
    return arg_index.isValid() ? 0 : m_versionList.size();
}

QVariant VersionListModel::data(const QModelIndex &arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_role != VERSION_INFO_ROLE) return {};
    else return QVariant::fromValue(m_versionList[arg_index.row()]);
}

QHash<int, QByteArray> VersionListModel::roleNames() const
{
    return {{VERSION_INFO_ROLE, "versionInfo"}};
}

void VersionListModel::selectVersionList(FlavorInfo::eFlavors arg_flavor)
{
    beginResetModel();
    DatabaseManager::instance().getVersionList(m_versionList, arg_flavor);
    endResetModel();
}

