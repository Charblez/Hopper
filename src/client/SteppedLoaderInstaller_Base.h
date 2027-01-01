//---------------------------------------------------------------------------
// Filename: SteppedLoaderInstaller_Base.h
// Author: Charles Bassani
// Description: What the loader installers share: reusing a finished install,
//              saving one, and taking turns
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>

#include "LoaderInstaller_Base.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class LoaderInstallSteps;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class SteppedLoaderInstaller_Base : public LoaderInstaller_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    SteppedLoaderInstaller_Base(const QString& arg_displayName, QObject* argp_parent);
    ~SteppedLoaderInstaller_Base() override;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Installs run one at a time, since loaders share libraries
    void install(const LoaderInstallRequest& arg_request) override;
    void cancel() override;

protected:
    //-----------------------------------------------------------------------
    // Virtual Functions
    //-----------------------------------------------------------------------
    //Begins the loader's steps; nothing usable was installed before
    virtual void mf_start() = 0;

    //Folder name for a loader version, unique to this loader and game version
    virtual QString mf_folderName(const QString& arg_loaderVersion) const = 0;

    //-----------------------------------------------------------------------
    // Protected Functions
    //-----------------------------------------------------------------------
    //Settles on a loader version. True when it was already installed, which
    //ends the install.
    bool mf_useLoader(const QString& arg_loaderVersion);

    //arg_files are the libraries, relative to their folder, that only this
    //installer can provide; the loader is installed again if one goes missing
    void mf_complete(const QJsonObject& arg_profile, const QStringList& arg_files = {});

    //Holds the finished profile and any working files
    QDir mf_dir() const;

    //-----------------------------------------------------------------------
    // Protected Variables
    //-----------------------------------------------------------------------
    const QString m_displayName;
    LoaderInstallRequest m_request;
    QString m_loaderVersion;
    LoaderInstallSteps* mp_steps = nullptr;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_begin();
    void mf_leaveQueue();
    void mf_end(const QJsonObject& arg_profile);
    QJsonObject mf_installedProfile() const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    bool m_running = false;
};
