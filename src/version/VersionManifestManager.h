//---------------------------------------------------------------------------
// Filename: VersionManifestManager.h
// Author: Charles Bassani
// Description: Handles actions dealing with version manifests
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

#include "../flavor/FlavorInfo.h"
#include "../vanilla/VanillaManifestHandler.h"
#include "../version/VersionListModel.h"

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

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void init();

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit VersionManifestManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_fetchManifests();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    VersionListModel* versionListModel();

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    VersionListModel m_versionListModel;
    VanillaManifestHandler vanillaHandler;
    FlavorInfo::eFlavors m_activeFlavor = FlavorInfo::VANILLA;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void manifestsFetched();
    void manifestsFetchFailed(const QString& arg_reason);
};

