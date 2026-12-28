//---------------------------------------------------------------------------
// Filename: PlayerFilterProxyModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerFilterProxyModel.h"
//---------------------------------------------------------------------------

#include "src/players/PlayerListModel.h"

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    int sf_rank(const QModelIndex& arg_index)
    {
        if(arg_index.data(PlayerListModel::ONLINE_ROLE).toBool()) return 0;
        return arg_index.data(PlayerListModel::BANNED_ROLE).toBool() ? 2 : 1;
    }
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
PlayerFilterProxyModel::PlayerFilterProxyModel(QObject* argp_parent)
    : QSortFilterProxyModel(argp_parent)
{
    QObject::connect(this, &QAbstractItemModel::rowsInserted, this, &PlayerFilterProxyModel::countChanged);
    QObject::connect(this, &QAbstractItemModel::rowsRemoved, this, &PlayerFilterProxyModel::countChanged);
    QObject::connect(this, &QAbstractItemModel::modelReset, this, &PlayerFilterProxyModel::countChanged);
    sort(0);
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool PlayerFilterProxyModel::filterAcceptsRow(int arg_sourceRow, const QModelIndex& arg_sourceParent) const
{
    const QModelIndex source = sourceModel()->index(arg_sourceRow, 0, arg_sourceParent);
    if(!source.data(PlayerListModel::NAME_ROLE).toString().contains(m_searchText, Qt::CaseInsensitive)) return false;

    switch(m_filter)
    {
        case ONLINE: return source.data(PlayerListModel::ONLINE_ROLE).toBool();
        case OPS: return source.data(PlayerListModel::OP_ROLE).toBool();
        case WHITELISTED: return source.data(PlayerListModel::WHITELISTED_ROLE).toBool();
        case BANNED: return source.data(PlayerListModel::BANNED_ROLE).toBool();
        default: return true;
    }
}

bool PlayerFilterProxyModel::lessThan(const QModelIndex& arg_left, const QModelIndex& arg_right) const
{
    const int left = sf_rank(arg_left);
    const int right = sf_rank(arg_right);
    if(left != right) return left < right;
    return arg_left.data(PlayerListModel::NAME_ROLE).toString()
               .compare(arg_right.data(PlayerListModel::NAME_ROLE).toString(), Qt::CaseInsensitive) < 0;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString PlayerFilterProxyModel::searchText() const { return m_searchText; }
PlayerFilterProxyModel::eFilter PlayerFilterProxyModel::filter() const { return m_filter; }
int PlayerFilterProxyModel::count() const { return rowCount(); }

void PlayerFilterProxyModel::setSearchText(const QString& arg_text)
{
    const QString text = arg_text.trimmed();
    if(text == m_searchText) return;
    m_searchText = text;
    invalidateFilter();
    emit searchTextChanged();
}

void PlayerFilterProxyModel::setFilter(eFilter arg_filter)
{
    if(arg_filter == m_filter) return;
    m_filter = arg_filter;
    invalidateFilter();
    emit filterChanged();
}
