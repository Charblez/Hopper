//---------------------------------------------------------------------------
// Filename: NeoForgeJarDownloader.h
// Author: Charles Bassani
// Description: Installs neoforge servers
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/MavenInstallerJarDownloader_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class NeoForgeJarDownloader : public MavenInstallerJarDownloader_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit NeoForgeJarDownloader(QObject* argp_parent = nullptr)
        : MavenInstallerJarDownloader_Base(argp_parent) {}

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    QString mf_displayName() const override { return "NeoForge"; }
    QString mf_mavenBaseUrl() const override;
    QString mf_artifactName() const override { return "neoforge"; }
    QString mf_latestArtifactFor(const QStringList& arg_artifacts,
                                 const QString& arg_minecraftVersion) const override;
};
