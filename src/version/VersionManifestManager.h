//---------------------------------------------------------------------------
// Filename: VersionManifestManager.h
// Author: Charles Bassani
// Description: Handles actions dealing with version manifests
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QHash>
#include <QMap>
#include <QVariantList>

#include "../flavor/FlavorInfo.h"
#include "../version/VersionListModel.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class FlavorManifestHandler_Base;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class VersionManifestManager: public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(VersionListModel* versionListModel READ versionListModel CONSTANT)
    Q_PROPERTY(QVariantList flavors READ flavors CONSTANT)
    Q_PROPERTY(QStringList secondaries READ secondaries NOTIFY secondariesChanged)
    Q_PROPERTY(bool secondariesLoading READ secondariesLoading NOTIFY secondariesChanged)
    Q_PROPERTY(QString secondariesError READ secondariesError NOTIFY secondariesChanged)

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    VersionManifestManager(const VersionManifestManager&) = delete;
    VersionManifestManager(VersionManifestManager&&) = delete;
    VersionManifestManager& operator=(const VersionManifestManager&) = delete;
    VersionManifestManager& operator=(VersionManifestManager&&)= delete;
    static VersionManifestManager& instance();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void selectVersionList(FlavorInfo::eFlavors arg_flavor);
    Q_INVOKABLE void updateManifests();

    //Loads the builds/loaders for one flavor version into secondaries
    Q_INVOKABLE void selectSecondaries(FlavorInfo::eFlavors arg_flavor, const QString& arg_version);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void init();
    void loadCachedVersions();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    VersionListModel* versionListModel();
    QVariantList flavors() const;
    QStringList secondaries() const;
    bool secondariesLoading() const;
    QString secondariesError() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit VersionManifestManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_fetchManifests();
    void mf_onManifestSettled();
    QString mf_secondariesKey(FlavorInfo::eFlavors arg_flavor, const QString& arg_version) const;

    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr int MAX_SECONDARIES_CACHE = 20;

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    VersionListModel m_versionListModel;
    QMap<FlavorInfo::eFlavors, FlavorManifestHandler_Base*> m_handlers;
    FlavorInfo::eFlavors m_activeFlavor = FlavorInfo::VANILLA;
    int m_pendingManifests = 0;
    QStringList m_failedManifests;

    QHash<QString, QStringList> m_secondariesCache;
    QStringList m_secondariesOrder;
    QString m_secondariesKey;
    QStringList m_secondaries;
    bool m_secondariesLoading = false;
    QString m_secondariesError;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void manifestsFetched();
    void manifestsFetchFailed(const QString& arg_reason);
    void secondariesChanged();
};
