//---------------------------------------------------------------------------
// Filename: GameInstanceListProxyModel.h
// Author: Charles Bassani
// Description: Proxy model to sort and filter server list
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractProxyModel>
#include <QList>
#include <QPersistentModelIndex>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class HomePageSettings;
class GameInstance;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class GameInstanceListProxyModel : public QAbstractProxyModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(bool hideUnfavorited READ hideUnfavorited WRITE setHideUnfavorited NOTIFY hideUnfavoritedChanged)

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit GameInstanceListProxyModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    QModelIndex mapToSource(const QModelIndex& arg_proxyIndex) const override;
    QModelIndex mapFromSource(const QModelIndex& arg_sourceIndex) const override;
    QModelIndex index(int arg_row, int arg_column, const QModelIndex& arg_parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex& arg_index) const override;
    int rowCount(const QModelIndex& arg_parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& arg_parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role = Qt::DisplayRole) const override;
    void setSourceModel(QAbstractItemModel* argp_sourceModel) override;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString filterText() const;
    bool hideUnfavorited() const;

    void setFilterText(const QString& arg_filter);
    void setHideUnfavorited(const bool arg_hide);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    GameInstance* mf_instance(const QModelIndex& arg_sourceIndex) const;
    bool mf_filterAccepts(const QModelIndex& arg_sourceIndex) const;
    bool mf_lessThan(const QModelIndex& arg_left, const QModelIndex& arg_right) const;
    void mf_sortRows();
    void mf_insertRow(const QModelIndex& arg_sourceIndex);
    void mf_removeRow(int arg_proxyRow);
    void mf_populateRows();
    void mf_rebuild();
    void mf_rebuildSort();
    void mf_refilter();
    void mf_sourceDataChanged(const QModelIndex& arg_topLeft, const QModelIndex& arg_bottomRight, const QList<int>& arg_roles);
    int mf_findProxyRow(const QModelIndex& arg_sourceIndex) const;
    int mf_findInsertionRow(const QModelIndex& arg_sourceIndex, int arg_ignoreProxyRow = -1) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_filterText = "";
    bool m_hideUnfavorited = false;
    HomePageSettings* mp_homePageSettings = nullptr;
    QList<QPersistentModelIndex> m_rows;
    QList<QMetaObject::Connection> m_sourceConnections;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void filterTextChanged();
    void hideUnfavoritedChanged();
};
