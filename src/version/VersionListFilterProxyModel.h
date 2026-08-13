//---------------------------------------------------------------------------
// Filename: VersionListFilterProxyModel.h
// Author: Charles Bassani
// Description: Proxy model to filter version list
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QSortFilterProxyModel>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class VersionListFilterProxyModel : public QSortFilterProxyModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(bool showSnapshots READ showSnapshots WRITE setShowSnapshots NOTIFY showSnapshotsChanged)

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit VersionListFilterProxyModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    bool filterAcceptsRow(int arg_sourceRow, const QModelIndex& arg_sourceParent) const override;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString filterText() const;
    bool showSnapshots() const;

    void setFilterText(const QString& arg_filter);
    void setShowSnapshots(const bool arg_show);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_filterText = "";
    bool m_showSnapshots = false;
    bool m_showOldBetas = false;
    bool m_showOldAlphas = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void filterTextChanged();
    void showSnapshotsChanged();
};

