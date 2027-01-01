//---------------------------------------------------------------------------
// Filename: FabricLoaderInstaller.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FabricLoaderInstaller.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QUrl>
#include <algorithm>

#include "LoaderInstallSteps.h"
#include "src/fabric/FabricManifestHandler.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
FabricLoaderInstaller::FabricLoaderInstaller(QObject* argp_parent)
    : SteppedLoaderInstaller_Base("Fabric", argp_parent) {}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
void FabricLoaderInstaller::mf_start()
{
    emit statusChanged(tr("Finding Fabric for Minecraft %1").arg(m_request.gameVersion));

    //Asking for the loaders of an unsupported version is an error like any
    //other, so the supported versions are what tells the two apart
    mp_steps->fetch(mf_baseUrl(FabricManifestHandler::metaUrl()) + "/game", [this](const QByteArray& arg_data)
    {
        QList<VersionInfo> versions;
        QString error;
        if(!FabricManifestHandler().parseManifest(arg_data, versions, error))
        {
            mp_steps->fail(tr("%1. Try again later.").arg(error));
            return;
        }

        const bool supported = std::any_of(versions.cbegin(), versions.cend(), [this](const VersionInfo& arg_version)
        {
            return arg_version.version == m_request.gameVersion;
        });
        if(!supported)
        {
            mp_steps->fail(tr("There is no Fabric for Minecraft %1. Choose another Minecraft version.")
                               .arg(m_request.gameVersion));
            return;
        }

        if(m_loaderVersion.isEmpty()) mf_findLoader();
        else mf_fetchProfile();
    });
}

QString FabricLoaderInstaller::mf_folderName(const QString& arg_loaderVersion) const
{
    return "fabric-loader-" + arg_loaderVersion + "-" + m_request.gameVersion;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void FabricLoaderInstaller::mf_findLoader()
{
    mp_steps->fetch(mf_loaderUrl(), [this](const QByteArray& arg_data)
    {
        QStringList loaders;
        QString error;
        if(!FabricManifestHandler().parseSecondaries(arg_data, m_request.gameVersion, loaders, error) || loaders.isEmpty())
        {
            mp_steps->fail(tr("Fabric has no stable loader for Minecraft %1. Choose a loader version yourself.")
                               .arg(m_request.gameVersion));
            return;
        }
        if(!mf_useLoader(loaders.first())) mf_fetchProfile();
    });
}

void FabricLoaderInstaller::mf_fetchProfile()
{
    emit statusChanged(tr("Getting Fabric loader %1").arg(m_loaderVersion));
    const QString url = mf_loaderUrl() + "/" + QUrl::toPercentEncoding(m_loaderVersion) + "/profile/json";
    mp_steps->fetch(url, [this](const QByteArray& arg_data)
    {
        const QJsonObject profile = QJsonDocument::fromJson(arg_data).object();
        if(profile.value("mainClass").toString().isEmpty()
           || profile.value("inheritsFrom").toString() != m_request.gameVersion)
        {
            mp_steps->fail(tr("Fabric sent an unusable profile for loader %1. Choose another loader version.")
                               .arg(m_loaderVersion));
            return;
        }
        mf_complete(profile);
    });
}

QString FabricLoaderInstaller::mf_loaderUrl() const
{
    return mf_baseUrl(FabricManifestHandler::metaUrl()) + "/loader/" + QUrl::toPercentEncoding(m_request.gameVersion);
}
