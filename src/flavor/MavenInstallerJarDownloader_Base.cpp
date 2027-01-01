//---------------------------------------------------------------------------
// Filename: MavenInstallerJarDownloader_Base.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "MavenInstallerJarDownloader_Base.h"
//---------------------------------------------------------------------------

#include <QFile>

#include "src/core/Logging.h"
#include "src/flavor/ChecksumUtils.h"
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
    mf_setStatus("Verifying " + mf_displayName() + " " + arg_artifactVersion + " checksum");

    //Prefer SHA-256 sidecar; fall back to SHA-1 only when the .sha256 file returns HTTP 404
    mf_fetch(url + ".sha256",
             [this, url, installerPath](const QByteArray& arg_data)
             {
                 QByteArray expectedHex;
                 if(!ChecksumUtils::parseSidecar(arg_data, QCryptographicHash::Sha256, expectedHex))
                 {
                     mf_fail(mf_displayName() + " installer has an invalid SHA-256 checksum sidecar");
                     return;
                 }
                 mf_downloadVerifiedInstaller(url, installerPath, expectedHex, QCryptographicHash::Sha256);
             },
             [this, url, installerPath](const QString& arg_reason, int arg_httpStatus)
             {
                 if(arg_httpStatus == 404)
                 {
                     mf_fetchSha1AndDownload(url, installerPath);
                     return;
                 }
                 mf_fail("Couldn't retrieve SHA-256 checksum for " + mf_displayName()
                         + " installer: " + arg_reason);
             });
}

void MavenInstallerJarDownloader_Base::mf_fetchSha1AndDownload(const QString& arg_url,
                                                               const QString& arg_installerPath)
{
    mf_fetch(arg_url + ".sha1",
             [this, arg_url, arg_installerPath](const QByteArray& arg_data)
             {
                 QByteArray expectedHex;
                 if(!ChecksumUtils::parseSidecar(arg_data, QCryptographicHash::Sha1, expectedHex))
                 {
                     mf_fail(mf_displayName() + " installer has an invalid SHA-1 checksum sidecar");
                     return;
                 }
                 mf_downloadVerifiedInstaller(arg_url, arg_installerPath, expectedHex, QCryptographicHash::Sha1);
             },
             [this](const QString& arg_reason, int)
             {
                 mf_fail("Couldn't retrieve checksum for " + mf_displayName()
                         + " installer: " + arg_reason);
             });
}

void MavenInstallerJarDownloader_Base::mf_downloadVerifiedInstaller(const QString& arg_url,
                                                                    const QString& arg_installerPath,
                                                                    const QByteArray& arg_expectedHex,
                                                                    QCryptographicHash::Algorithm arg_algorithm)
{
    mf_setStatus("Downloading " + mf_displayName() + " " + m_resolvedFlavorInfo.loader + " installer");
    mf_downloadFile(arg_url,
                    arg_installerPath,
                    [this, arg_installerPath]() { mf_runInstaller(arg_installerPath); },
                    arg_expectedHex,
                    arg_algorithm,
                    eHashPolicy::Required);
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
