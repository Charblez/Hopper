//---------------------------------------------------------------------------
// Filename: VersionListFilterProxyModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VersionListFilterProxyModel.h"
//---------------------------------------------------------------------------

#include "../version/VersionListModel.h"
#include "../version/VersionUtils.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
VersionListFilterProxyModel::VersionListFilterProxyModel(QObject *argp_parent)
    : QSortFilterProxyModel(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool VersionListFilterProxyModel::filterAcceptsRow(int arg_sourceRow,
                                                   const QModelIndex &arg_sourceParent) const
{
    QModelIndex sourceIndex = sourceModel()->index(arg_sourceRow, 0, arg_sourceParent);

    QVariant dataVar = sourceModel()->data(sourceIndex, VersionListModel::VERSION_INFO_ROLE);
    if(!dataVar.canConvert<VersionInfo>()) return false;

    VersionInfo info = dataVar.value<VersionInfo>();

    if(info.releaseType == VersionInfo::OLD_BETA || info.releaseType == VersionInfo::OLD_ALPHA) return false;
    if(!m_showSnapshots && info.releaseType == VersionInfo::SNAPSHOT) return false;
    if(!m_minimumVersion.isEmpty() && !VersionUtils::isAtLeast(info.version, m_minimumVersion)) return false;
    if(!m_filterText.isEmpty() && !info.version.contains(m_filterText, Qt::CaseInsensitive)) return false;

    return true;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString VersionListFilterProxyModel::filterText() const { return m_filterText; }
bool VersionListFilterProxyModel::showSnapshots() const { return m_showSnapshots; }
QString VersionListFilterProxyModel::minimumVersion() const { return m_minimumVersion; }

void VersionListFilterProxyModel::setFilterText(const QString &arg_filter)
{
    if(arg_filter != m_filterText)
    {
        m_filterText = arg_filter;
        invalidateFilter();
        emit filterTextChanged();
    }
}

void VersionListFilterProxyModel::setShowSnapshots(const bool arg_show)
{
    if(arg_show != m_showSnapshots)
    {
        m_showSnapshots = arg_show;
        invalidateFilter();
        emit showSnapshotsChanged();
    }
}

void VersionListFilterProxyModel::setMinimumVersion(const QString& arg_version)
{
    if(arg_version != m_minimumVersion)
    {
        m_minimumVersion = arg_version;
        invalidateFilter();
        emit minimumVersionChanged();
    }
}
