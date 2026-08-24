//---------------------------------------------------------------------------
// Filename: ServerListProxyModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerListProxyModel.h"
//---------------------------------------------------------------------------

#include <QVersionNumber>
#include <algorithm>

#include "../server/ServerListModel.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerListProxyModel::ServerListProxyModel(QObject *argp_parent)
    : QAbstractProxyModel(argp_parent)
{
    mp_homePageSettings = SettingsManager::instance().homePageSettings();

    QObject::connect(mp_homePageSettings, &HomePageSettings::sortDirectionChanged,
                     this, &ServerListProxyModel::mf_rebuildSort);

    QObject::connect(mp_homePageSettings, &HomePageSettings::sortModeChanged,
                     this, &ServerListProxyModel::mf_rebuildSort);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
QModelIndex ServerListProxyModel::mapToSource(const QModelIndex &arg_proxyIndex) const
{
    if(!arg_proxyIndex.isValid()) return {};
    if(arg_proxyIndex.row() < 0 || arg_proxyIndex.row() >= m_rows.size()) return {};

    const QModelIndex& sourceBase = m_rows[arg_proxyIndex.row()];

    return sourceModel()->index(sourceBase.row(), arg_proxyIndex.column(), sourceBase.parent());
}

QModelIndex ServerListProxyModel::mapFromSource(const QModelIndex &arg_sourceIndex) const
{
    if(!arg_sourceIndex.isValid()) return {};
    const QModelIndex sourceBase = sourceModel()->index(arg_sourceIndex.row(), 0, arg_sourceIndex.parent());

    for(int i = 0; i < m_rows.size(); ++i)
    {
        if(m_rows[i] == sourceBase) return index(i, arg_sourceIndex.column());
    }

    return {};
}

QModelIndex ServerListProxyModel::index(int arg_row, int arg_column, const QModelIndex &arg_parent) const
{
    if(arg_parent.isValid()) return {};
    if(arg_row < 0 || arg_row >= m_rows.size()) return {};
    if(arg_column < 0 || arg_column >= columnCount()) return {};
    return createIndex(arg_row, arg_column);
}

QModelIndex ServerListProxyModel::parent(const QModelIndex &arg_index) const
{
    return {};
}

int ServerListProxyModel::rowCount(const QModelIndex &arg_parent) const
{
    return arg_parent.isValid() ? 0 : m_rows.size();
}

int ServerListProxyModel::columnCount(const QModelIndex &arg_parent) const
{
    if(arg_parent.isValid() || !sourceModel()) return 0;
    return sourceModel()->columnCount();
}

QVariant ServerListProxyModel::data(const QModelIndex &arg_index, int arg_role) const
{
    return sourceModel() ? sourceModel()->data(mapToSource(arg_index), arg_role) : QVariant {};
}

void ServerListProxyModel::setSourceModel(QAbstractItemModel *argp_sourceModel)
{
    if(sourceModel() == argp_sourceModel) return;

    beginResetModel();

    for(const QMetaObject::Connection& connection : m_sourceConnections) QObject::disconnect(connection);

    m_sourceConnections.clear();
    m_rows.clear();

    QAbstractProxyModel::setSourceModel(argp_sourceModel);

    if(sourceModel())
    {
        QAbstractItemModel* p_source = sourceModel();

        m_sourceConnections.append(
            QObject::connect(p_source, &QAbstractItemModel::dataChanged,
                             this, &ServerListProxyModel::mf_sourceDataChanged)

        );

        m_sourceConnections.append(
            QObject::connect(p_source, &QAbstractItemModel::rowsInserted,
                             this, [this](const QModelIndex& arg_parent, int arg_first, int arg_last)
            {
                if(arg_parent.isValid()) return;
                for(int sourceRow = arg_first; sourceRow <= arg_last; ++sourceRow)
                {
                    const QModelIndex sourceIndex = sourceModel()->index(sourceRow, 0);
                    if(!mf_filterAccepts(sourceIndex)) continue;
                    const int proxyRow = mf_findInsertionRow(sourceIndex);

                    beginInsertRows(QModelIndex(), proxyRow, proxyRow);
                    m_rows.insert(proxyRow, QPersistentModelIndex(sourceIndex));
                    endInsertRows();
                }
            })
        );

        m_sourceConnections.append(
            QObject::connect(p_source, &QAbstractItemModel::rowsAboutToBeRemoved,
                             this, [this](const QModelIndex& arg_parent, int arg_first, int arg_last)
            {
                if(arg_parent.isValid()) return;
                for(int proxyRow = m_rows.size() - 1; proxyRow >= 0; --proxyRow)
                {
                    const QPersistentModelIndex& sourceIndex = m_rows[proxyRow];
                    if(sourceIndex.row() < arg_first || sourceIndex.row() > arg_last) continue;

                    beginRemoveRows(QModelIndex(), proxyRow, proxyRow);
                    m_rows.removeAt(proxyRow);
                    endRemoveRows();
                }
            })
        );

        m_sourceConnections.append(
            QObject::connect(p_source, &QAbstractItemModel::modelAboutToBeReset,
                             this, [this]()
            {
                beginResetModel();
                m_rows.clear();
            })
        );

        m_sourceConnections.append(
            QObject::connect(p_source, &QAbstractItemModel::modelReset,
                             this, [this]()
            {
                mf_populateRows();
                endResetModel();
            })
        );

        m_sourceConnections.append(
            QObject::connect(p_source, &QObject::destroyed,
                             this, [this]()
            {
                beginResetModel();
                m_rows.clear();
                endResetModel();
            })
        );

        mf_populateRows();
    }

    endResetModel();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool ServerListProxyModel::mf_filterAccepts(const QModelIndex &arg_sourceIndex) const
{
    Server* p_info = sourceModel()->data(arg_sourceIndex, ServerListModel::MODEL_DATA_ROLE).value<Server*>();

    if(!p_info) return false;
    if(m_hideUnfavorited && !p_info->favorited()) return false;
    if(m_filterText.isEmpty()) return true;

    return p_info->name().contains(m_filterText, Qt::CaseInsensitive)
           || p_info->versionInfo().version.contains(m_filterText, Qt::CaseInsensitive)
           || p_info->flavorInfo().flavorString().contains(m_filterText, Qt::CaseInsensitive);
}

bool ServerListProxyModel::mf_lessThan(const QModelIndex &arg_left, const QModelIndex &arg_right) const
{
    Server* p_left = sourceModel()->data(arg_left, ServerListModel::MODEL_DATA_ROLE).value<Server*>();
    Server* p_right = sourceModel()->data(arg_right, ServerListModel::MODEL_DATA_ROLE).value<Server*>();

    if(!p_left || !p_right) return false;
    if(p_left->favorited() != p_right->favorited()) return p_left->favorited();

    int comparison = 0;

    switch(mp_homePageSettings->sortMode())
    {
        case HomePageSettings::ALPHABETICAL:
            comparison = QString::compare(p_left->name(), p_right->name(), Qt::CaseInsensitive);
            break;
        case HomePageSettings::VERSION:
            comparison = QVersionNumber::compare(
                QVersionNumber::fromString(p_left->versionInfo().version),
                QVersionNumber::fromString(p_right->versionInfo().version));
            break;
        case HomePageSettings::FLAVOR:
            comparison = static_cast<int>(p_left->flavorInfo().flavor) - static_cast<int>(p_right->flavorInfo().flavor);
            break;
        default: break;
    }

    if(comparison == 0) return false;

    return mp_homePageSettings->sortDirection() == HomePageSettings::ASCENDING ? comparison < 0 : comparison > 0;
}

void ServerListProxyModel::mf_populateRows()
{
    m_rows.clear();

    if(!sourceModel()) return;

    for(int sourceRow = 0; sourceRow < sourceModel()->rowCount(); ++sourceRow)
    {
        const QModelIndex sourceIndex = sourceModel()->index(sourceRow, 0);
        if(mf_filterAccepts(sourceIndex)) m_rows.append(QPersistentModelIndex(sourceIndex));
    }

    std::stable_sort(m_rows.begin(), m_rows.end(),
                     [this](const QPersistentModelIndex& arg_left, const QPersistentModelIndex& arg_right)
    {
        return mf_lessThan(arg_left, arg_right);
    });
}

void ServerListProxyModel::mf_rebuild()
{
    beginResetModel();
    mf_populateRows();
    endResetModel();
}

void ServerListProxyModel::mf_rebuildSort()
{
    if(!sourceModel() || m_rows.size() < 2) return;

    const QModelIndexList oldProxyIndexes = persistentIndexList();

    QList<QPersistentModelIndex> sourceIndexes;
    sourceIndexes.reserve(oldProxyIndexes.size());

    for(const QModelIndex& proxyIndex : oldProxyIndexes)
    {
        sourceIndexes.append(QPersistentModelIndex(mapToSource(proxyIndex)));
    }

    emit layoutAboutToBeChanged({}, QAbstractItemModel::VerticalSortHint);

    std::stable_sort(m_rows.begin(), m_rows.end(),
                     [this](const QPersistentModelIndex& arg_left, const QPersistentModelIndex& arg_right)
    {
        return mf_lessThan(arg_left, arg_right);
    });

    QModelIndexList newProxyIndexes;
    newProxyIndexes.reserve(sourceIndexes.size());

    for(const QPersistentModelIndex& sourceIndex : sourceIndexes)
    {
        newProxyIndexes.append(mapFromSource(sourceIndex));
    }

    changePersistentIndexList(oldProxyIndexes, newProxyIndexes);

    emit layoutChanged({}, QAbstractItemModel::VerticalSortHint);
}

void ServerListProxyModel::mf_refilter()
{
    if(!sourceModel()) return;

    for(int proxyRow = m_rows.size() - 1; proxyRow >= 0; --proxyRow)
    {
        if(mf_filterAccepts(m_rows[proxyRow])) continue;

        beginRemoveRows(QModelIndex(), proxyRow, proxyRow);
        m_rows.removeAt(proxyRow);
        endRemoveRows();
    }

    for(int sourceRow = 0; sourceRow < sourceModel()->rowCount(); ++sourceRow)
    {
        const QModelIndex sourceIndex = sourceModel()->index(sourceRow, 0);

        if(!mf_filterAccepts(sourceIndex)) continue;

        if(mf_findProxyRow(sourceIndex) >= 0) continue;

        const int proxyRow = mf_findInsertionRow(sourceIndex);

        beginInsertRows(QModelIndex(), proxyRow, proxyRow);
        m_rows.insert(proxyRow, QPersistentModelIndex(sourceIndex));
        endInsertRows();
    }
}

void ServerListProxyModel::mf_sourceDataChanged(const QModelIndex &arg_topLeft, const QModelIndex &arg_bottomRight, const QList<int> &arg_roles)
{
    if(!sourceModel()) return;

    if(arg_topLeft.parent() != arg_bottomRight.parent() || arg_topLeft.row() != arg_bottomRight.row())
    {
        mf_rebuild();
        return;
    }

    const QModelIndex sourceIndex = sourceModel()->index(arg_topLeft.row(), 0, arg_topLeft.parent());
    const int oldProxyRow = mf_findProxyRow(sourceIndex);
    const bool wasAccepted = oldProxyRow >= 0;
    const bool isAccepted = mf_filterAccepts(sourceIndex);

    if(wasAccepted && !isAccepted)
    {
        beginRemoveRows(QModelIndex(), oldProxyRow, oldProxyRow);
        m_rows.removeAt(oldProxyRow);
        endRemoveRows();
        return;
    }

    if(!wasAccepted && isAccepted)
    {
        const int newProxyRow = mf_findInsertionRow(sourceIndex);

        beginInsertRows(QModelIndex(), newProxyRow, newProxyRow);
        m_rows.insert(newProxyRow, QPersistentModelIndex(sourceIndex));
        endInsertRows();
        return;
    }

    if(!wasAccepted) return;

    const int newProxyRow = mf_findInsertionRow(sourceIndex, oldProxyRow);

    if(newProxyRow != oldProxyRow)
    {
        const int destinationChild = newProxyRow > oldProxyRow ? newProxyRow + 1 : newProxyRow;

        if(beginMoveRows(QModelIndex(), oldProxyRow, oldProxyRow, QModelIndex(), destinationChild))
        {
            const QPersistentModelIndex movedIndex = m_rows.takeAt(oldProxyRow);
            m_rows.insert(newProxyRow, movedIndex);
            endMoveRows();

            emit dataChanged(index(newProxyRow, arg_topLeft.column()),
                             index(newProxyRow, arg_bottomRight.column()),
                             arg_roles);

            return;
        }
    }

    emit dataChanged(index(oldProxyRow, arg_topLeft.column()),
                     index(oldProxyRow, arg_bottomRight.column()),
                     arg_roles);
}

int ServerListProxyModel::mf_findProxyRow(const QModelIndex &arg_sourceIndex) const
{
    const QModelIndex base = sourceModel()->index(arg_sourceIndex.row(), 0, arg_sourceIndex.parent());

    for(int i = 0; i < m_rows.size(); ++i)
    {
        if(m_rows[i] == base) return i;
    }

    return -1;
}

int ServerListProxyModel::mf_findInsertionRow(const QModelIndex &arg_sourceIndex, int arg_ignoreProxyRow) const
{
    int insertionRow = 0;

    for(int proxyRow = 0; proxyRow < m_rows.size(); ++proxyRow)
    {
        if(proxyRow == arg_ignoreProxyRow) continue;
        const QModelIndex other = m_rows[proxyRow];
        if(mf_lessThan(other, arg_sourceIndex))
        {
            ++insertionRow;
            continue;
        }

        const bool equivelant = !mf_lessThan(arg_sourceIndex, other) && !mf_lessThan(other, arg_sourceIndex);

        if(!equivelant) continue;

        if(arg_ignoreProxyRow < 0)
        {
            ++insertionRow;
            continue;
        }

        if(proxyRow < arg_ignoreProxyRow) ++insertionRow;
    }

    return insertionRow;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString ServerListProxyModel::filterText() const { return m_filterText; }
bool ServerListProxyModel::hideUnfavorited() const { return m_hideUnfavorited; }

void ServerListProxyModel::setFilterText(const QString &arg_filter)
{
    if(m_filterText != arg_filter)
    {
        m_filterText = arg_filter;
        emit filterTextChanged();
        mf_refilter();
    }
}

void ServerListProxyModel::setHideUnfavorited(const bool arg_hide)
{
    if(arg_hide != m_hideUnfavorited)
    {
        m_hideUnfavorited = arg_hide;
        emit hideUnfavoritedChanged();
        mf_refilter();
    }
}




