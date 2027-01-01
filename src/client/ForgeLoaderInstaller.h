//---------------------------------------------------------------------------
// Filename: ForgeLoaderInstaller.h
// Author: Charles Bassani
// Description: Installs Forge and NeoForge clients by doing what their
//              installer does, without its window or Mojang's launcher
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "ForgeInstallProfile.h"
#include "SteppedLoaderInstaller_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ForgeLoaderInstaller : public SteppedLoaderInstaller_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    //arg_flavor is FORGE or NEOFORGE
    ForgeLoaderInstaller(FlavorInfo::eFlavors arg_flavor, QObject* argp_parent = nullptr);

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void mf_start() override;
    QString mf_folderName(const QString& arg_loaderVersion) const override;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    QString mf_mavenUrl() const;
    QString mf_latestLoader(const QStringList& arg_artifacts) const;
    QDir mf_workDir() const;
    QString mf_installerPath() const;

    void mf_fetchInstaller();
    void mf_readInstaller();
    void mf_nextLibrary();
    void mf_nextProcessor();
    void mf_runProcessor(const ForgeInstallProfile::Processor& arg_processor);
    void mf_finishInstall();

    void mf_stepDone(int& arg_index);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    const FlavorInfo::eFlavors m_flavor;
    ForgeInstallProfile m_profile;
    int m_library = 0;
    int m_processor = 0;
};
