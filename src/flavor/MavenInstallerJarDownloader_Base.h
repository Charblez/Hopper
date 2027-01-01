//---------------------------------------------------------------------------
// Filename: MavenInstallerJarDownloader_Base.h
// Author: Charles Bassani
// Description: Base downloader for flavors installed by running a jar
//              installer published to a maven repository
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "../flavor/FlavorJarDownloader_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class MavenInstallerJarDownloader_Base : public FlavorJarDownloader_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit MavenInstallerJarDownloader_Base(QObject* argp_parent = nullptr)
        : FlavorJarDownloader_Base(argp_parent) {}

protected:
    //-----------------------------------------------------------------------
    // Virtual Functions
    //-----------------------------------------------------------------------
    virtual QString mf_displayName() const = 0;
    virtual QString mf_mavenBaseUrl() const = 0;
    virtual QString mf_artifactName() const = 0;

    //Newest artifact version targeting the Minecraft version, empty if none
    virtual QString mf_latestArtifactFor(const QStringList& arg_artifacts,
                                         const QString& arg_minecraftVersion) const = 0;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void mf_start() override;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_downloadInstaller(const QString& arg_artifactVersion);
    void mf_fetchSha1AndDownload(const QString& arg_url, const QString& arg_installerPath);
    void mf_downloadVerifiedInstaller(const QString& arg_url,
                                      const QString& arg_installerPath,
                                      const QByteArray& arg_expectedHex,
                                      QCryptographicHash::Algorithm arg_algorithm);
    void mf_runInstaller(const QString& arg_installerPath);
};
