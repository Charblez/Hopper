//---------------------------------------------------------------------------
// Filename: PlayerFilterProxyModel.h
// Author: Charles Bassani
// Description: Searches and filters players, with online ones first and
//              banned ones last
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QSortFilterProxyModel>
#include <QString>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerFilterProxyModel : public QSortFilterProxyModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(eFilter filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum eFilter
    {
        ALL = 0,
        ONLINE,
        OPS,
        WHITELISTED,
        BANNED
    };
    Q_ENUM(eFilter)

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit PlayerFilterProxyModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    bool filterAcceptsRow(int arg_sourceRow, const QModelIndex& arg_sourceParent) const override;
    bool lessThan(const QModelIndex& arg_left, const QModelIndex& arg_right) const override;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString searchText() const;
    eFilter filter() const;
    int count() const;

    void setSearchText(const QString& arg_text);
    void setFilter(eFilter arg_filter);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_searchText;
    eFilter m_filter = ALL;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void searchTextChanged();
    void filterChanged();
    void countChanged();
};
