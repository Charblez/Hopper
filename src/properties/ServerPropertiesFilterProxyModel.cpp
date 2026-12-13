//---------------------------------------------------------------------------
// Filename: ServerPropertiesFilterProxyModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerPropertiesFilterProxyModel.h"
//---------------------------------------------------------------------------

#include "../properties/ServerPropertiesModel.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ServerPropertiesFilterProxyModel::ServerPropertiesFilterProxyModel(QObject* argp_parent)
    : QSortFilterProxyModel(argp_parent)
{
    QObject::connect(this, &QAbstractItemModel::rowsInserted, this, &ServerPropertiesFilterProxyModel::countChanged);
    QObject::connect(this, &QAbstractItemModel::rowsRemoved, this, &ServerPropertiesFilterProxyModel::countChanged);
    QObject::connect(this, &QAbstractItemModel::modelReset, this, &ServerPropertiesFilterProxyModel::countChanged);
    QObject::connect(this, &QAbstractItemModel::layoutChanged, this, &ServerPropertiesFilterProxyModel::countChanged);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool ServerPropertiesFilterProxyModel::filterAcceptsRow(int arg_sourceRow,
                                                        const QModelIndex& arg_sourceParent) const
{
    const QModelIndex source = sourceModel()->index(arg_sourceRow, 0, arg_sourceParent);
    const QString key = source.data(ServerPropertiesModel::KEY_ROLE).toString();
    if(m_hiddenKeys.contains(key)) return false;
    if(!m_category.isEmpty() && source.data(ServerPropertiesModel::CATEGORY_ROLE).toString() != m_category) return false;
    if(m_filterText.isEmpty()) return true;

    return key.contains(m_filterText, Qt::CaseInsensitive)
           || source.data(ServerPropertiesModel::LABEL_ROLE).toString().contains(m_filterText, Qt::CaseInsensitive)
           || source.data(ServerPropertiesModel::DESCRIPTION_ROLE).toString().contains(m_filterText, Qt::CaseInsensitive);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString ServerPropertiesFilterProxyModel::filterText() const { return m_filterText; }
QStringList ServerPropertiesFilterProxyModel::hiddenKeys() const { return m_hiddenKeys; }
QString ServerPropertiesFilterProxyModel::category() const { return m_category; }
int ServerPropertiesFilterProxyModel::count() const { return rowCount(); }

void ServerPropertiesFilterProxyModel::setCategory(const QString& arg_category)
{
    if(arg_category == m_category) return;
    m_category = arg_category;
    invalidateFilter();
    emit categoryChanged();
    emit countChanged();
}

void ServerPropertiesFilterProxyModel::setFilterText(const QString& arg_filter)
{
    if(arg_filter == m_filterText) return;
    m_filterText = arg_filter;
    invalidateFilter();
    emit filterTextChanged();
    emit countChanged();
}

void ServerPropertiesFilterProxyModel::setHiddenKeys(const QStringList& arg_keys)
{
    if(arg_keys == m_hiddenKeys) return;
    m_hiddenKeys = arg_keys;
    invalidateFilter();
    emit hiddenKeysChanged();
    emit countChanged();
}
