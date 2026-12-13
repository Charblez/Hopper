//---------------------------------------------------------------------------
// Filename: ServerPropertiesFilterProxyModel.h
// Author: Charles Bassani
// Description: Proxy model to search properties and hide ones edited
//              elsewhere
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QSortFilterProxyModel>
#include <QStringList>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerPropertiesFilterProxyModel : public QSortFilterProxyModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(QStringList hiddenKeys READ hiddenKeys WRITE setHiddenKeys NOTIFY hiddenKeysChanged)
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY categoryChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerPropertiesFilterProxyModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    bool filterAcceptsRow(int arg_sourceRow, const QModelIndex& arg_sourceParent) const override;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString filterText() const;
    QStringList hiddenKeys() const;
    QString category() const;
    int count() const;

    void setFilterText(const QString& arg_filter);
    void setHiddenKeys(const QStringList& arg_keys);
    void setCategory(const QString& arg_category);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_filterText;
    QStringList m_hiddenKeys;
    QString m_category;     //Empty shows every category

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void filterTextChanged();
    void hiddenKeysChanged();
    void categoryChanged();
    void countChanged();
};
