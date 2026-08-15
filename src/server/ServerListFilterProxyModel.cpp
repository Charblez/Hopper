//---------------------------------------------------------------------------
// Filename: ServerListFilterProxyModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerListFilterProxyModel.h"
//---------------------------------------------------------------------------

#include <QVersionNumber>

#include "../server/ServerListModel.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerListFilterProxyModel::ServerListFilterProxyModel(QObject *argp_parent)
    : QSortFilterProxyModel(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool ServerListFilterProxyModel::filterAcceptsRow(int arg_sourceRow, const QModelIndex &arg_sourceParent) const
{
    QModelIndex sourceIndex = sourceModel()->index(arg_sourceRow, 0, arg_sourceParent);

    QVariant dataVar = sourceModel()->data(sourceIndex, ServerListModel::MODEL_DATA_ROLE);
    if(!dataVar.canConvert<Server*>()) return false;

    Server* p_info = dataVar.value<Server*>();
    if(!p_info) return false;
    if(m_filterText.isEmpty()) return true;
    if(!(p_info->name().contains(m_filterText, Qt::CaseInsensitive)
         || p_info->versionInfo().version.contains(m_filterText, Qt::CaseInsensitive)
         || p_info->flavorInfo().flavorString().contains(m_filterText, Qt::CaseInsensitive))) return false;

    return true;
}

bool ServerListFilterProxyModel::lessThan(const QModelIndex &arg_left, const QModelIndex &arg_right) const
{
    Server* p_left = sourceModel()->data(arg_left, ServerListModel::MODEL_DATA_ROLE).value<Server*>();
    Server* p_right = sourceModel()->data(arg_right, ServerListModel::MODEL_DATA_ROLE).value<Server*>();

    if(!p_left || !p_right) return false;

    switch(m_sortMode)
    {
        case ALPHABETICAL: return p_left->name() < p_right->name();
        case VERSION: return QVersionNumber::fromString(p_left->versionInfo().version)
                   < QVersionNumber::fromString(p_right->versionInfo().version);
        case FLAVOR: return p_left->flavorInfo().flavor < p_right->flavorInfo().flavor;
        default: return false;
    }
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString ServerListFilterProxyModel::filterText() const { return m_filterText; }
ServerListFilterProxyModel::eSortMode ServerListFilterProxyModel::sortMode() const { return m_sortMode; }
ServerListFilterProxyModel::eSortDirection ServerListFilterProxyModel::sortDirection() const { return m_sortDirection; }

void ServerListFilterProxyModel::setFilterText(const QString &arg_filter)
{
    if(m_filterText != arg_filter)
    {
        m_filterText = arg_filter;
        emit filterTextChanged();
        invalidateFilter();
    }
}

void ServerListFilterProxyModel::setSortMode(const eSortMode arg_mode)
{
    if(m_sortMode != arg_mode)
    {
        m_sortMode = arg_mode;
        emit sortModeChanged();
        mf_applySort();
    }
}

void ServerListFilterProxyModel::setSortDirection(const eSortDirection arg_direction)
{
    if(m_sortDirection != arg_direction)
    {
        m_sortDirection = arg_direction;
        emit sortDirectionChanged();
        mf_applySort();
    }
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ServerListFilterProxyModel::mf_applySort()
{
    invalidate();
    this->sort(0, m_sortDirection == ServerListFilterProxyModel::ASCENDING ? Qt::AscendingOrder : Qt::DescendingOrder);
}
