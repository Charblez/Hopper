//---------------------------------------------------------------------------
// Filename: MavenInstallerJarDownloader_Base.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "MavenInstallerJarDownloader_Base.h"
//---------------------------------------------------------------------------

#include <QFile>

#include "src/core/Logging.h"
#include "src/flavor/MavenMetadata.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void MavenInstallerJarDownloader_Base::mf_start()
{
    //A specific version was requested, so the metadata isn't needed
    if(!m_request.flavorInfo.loader.isEmpty())
    {
        mf_downloadInstaller(m_request.flavorInfo.loader);
        return;
    }

    mf_setStatus("Finding " + mf_displayName() + " version");
    mf_fetch(mf_mavenBaseUrl() + "maven-metadata.xml", [this](const QByteArray& arg_data)
    {
        QStringList artifacts;
        QString error;
        if(!MavenMetadata::versions(arg_data, artifacts, error))
        {
            mf_fail(error);
            return;
        }

        const QString artifact = mf_latestArtifactFor(artifacts, m_request.version);
        if(artifact.isEmpty())
        {
            mf_fail(mf_displayName() + " has no installer for Minecraft " + m_request.version);
            return;
        }

        mf_downloadInstaller(artifact);
    });
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void MavenInstallerJarDownloader_Base::mf_downloadInstaller(const QString& arg_artifactVersion)
{
    m_resolvedFlavorInfo.loader = arg_artifactVersion;

    const QString fileName = mf_artifactName() + "-" + arg_artifactVersion + "-installer.jar";
    const QString url = mf_mavenBaseUrl() + arg_artifactVersion + "/" + fileName;

    //Installers are throwaway; keep them out of the server's top level
    if(!m_request.serverDir.mkpath(".hopper/installers"))
    {
        mf_fail("Couldn't create installer folder");
        return;
    }

    const QString installerPath = m_request.serverDir.filePath(".hopper/installers/" + fileName);
    mf_setStatus("Downloading " + mf_displayName() + " " + arg_artifactVersion + " installer");
    mf_downloadFile(url, installerPath, [this, installerPath]()
    {
        mf_runInstaller(installerPath);
    });
}

void MavenInstallerJarDownloader_Base::mf_runInstaller(const QString& arg_installerPath)
{
    mf_setStatus("Installing " + mf_displayName() + " server");
    emit progress(1, 2);

    mf_runJava({"-jar", arg_installerPath, "--installServer"},
               m_request.serverDir.absolutePath(),
               [this, arg_installerPath](int arg_exitCode)
    {
        if(arg_exitCode != 0)
        {
            mf_fail(mf_displayName() + " installer exited with code "
                    + QString::number(arg_exitCode) + mf_processOutputTail());
            return;
        }

        //Installer leftovers aren't needed to run the server
        QFile::remove(arg_installerPath);
        QFile::remove(arg_installerPath + ".log");
        QFile::remove(m_request.serverDir.filePath("installer.log"));

        if(!mf_ensureContentDir()) return;

        qCDebug(SERVER) << mf_displayName() << m_resolvedFlavorInfo.loader << "installed in"
                        << m_request.serverDir.absolutePath();
        emit progress(2, 2);
        mf_finish();
    });
}
