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
    Q_PROPERTY(QString minimumVersion READ minimumVersion WRITE setMinimumVersion NOTIFY minimumVersionChanged)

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
    QString minimumVersion() const;

    void setFilterText(const QString& arg_filter);
    void setShowSnapshots(const bool arg_show);

    //Leaves out older versions, empty to list them all
    void setMinimumVersion(const QString& arg_version);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_filterText = "";
    bool m_showSnapshots = false;
    QString m_minimumVersion;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void filterTextChanged();
    void showSnapshotsChanged();
    void minimumVersionChanged();
};
