//---------------------------------------------------------------------------
// Filename: ServerListFilterProxyModel.h
// Author: Charles Bassani
// Description: Proxy model to sort and filter server list
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QSortFilterProxyModel>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerListFilterProxyModel : public QSortFilterProxyModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(eSortMode sortMode READ sortMode WRITE setSortMode NOTIFY sortModeChanged)
    Q_PROPERTY(eSortDirection sortDirection READ sortDirection WRITE setSortDirection NOTIFY sortDirectionChanged)

public:
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum eSortMode
    {
        ALPHABETICAL = 0,
        VERSION,
        FLAVOR
    };
    Q_ENUM(eSortMode)

    enum eSortDirection
    {
        ASCENDING = 0,
        DESCENDING
    };
    Q_ENUM(eSortDirection)

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerListFilterProxyModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    bool filterAcceptsRow(int arg_sourceRow, const QModelIndex& arg_sourceParent) const override;
    bool lessThan(const QModelIndex& arg_left, const QModelIndex& arg_right) const override;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString filterText() const;
    eSortMode sortMode() const;
    eSortDirection sortDirection() const;

    void setFilterText(const QString& arg_filter);
    void setSortMode(const eSortMode arg_mode);
    void setSortDirection(const eSortDirection arg_direction);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_applySort();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_filterText = "";
    eSortMode m_sortMode = VERSION;
    eSortDirection m_sortDirection = DESCENDING;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void filterTextChanged();
    void sortModeChanged();
    void sortDirectionChanged();
};

