//---------------------------------------------------------------------------
// Filename: VersionManifestManager.h
// Author: Charles Bassani
// Description: Handles actions dealing with version manifests
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

#include "FlavorInfo.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class VersionManifestManager: public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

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
    Q_INVOKABLE void loadVersionManifest(FlavorInfo::eFlavors arg_flavor);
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
    // Functions
    //-----------------------------------------------------------------------
    QString mf_manifestFilePath(const QString& arg_fileName);
    void mf_ensureManifestsDir();
    void mf_fetchManifests();
};

