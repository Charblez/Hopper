//---------------------------------------------------------------------------
// Filename: FabricJarDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FabricJarDownloader.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "src/fabric/FabricManifestHandler.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace
{
    //First stable entry's version from a fabric meta list
    QString sf_latestStable(const QJsonArray& arg_entries, const QString& arg_objectKey = {})
    {
        for(const QJsonValue& val : arg_entries)
        {
            const QJsonObject obj = arg_objectKey.isEmpty() ? val.toObject()
                                                            : val.toObject().value(arg_objectKey).toObject();
            if(obj.value("stable").toBool()) return obj.value("version").toString();
        }
        return {};
    }
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
void FabricJarDownloader::mf_start()
{
    if(!m_request.flavorInfo.loader.isEmpty())
    {
        mf_resolveInstaller();
        return;
    }

    mf_setStatus("Finding Fabric loader");
    mf_fetch(FabricManifestHandler::metaUrl() + "/loader/" + m_request.version,
             [this](const QByteArray& arg_data)
    {
        m_resolvedFlavorInfo.loader = sf_latestStable(QJsonDocument::fromJson(arg_data).array(), "loader");
        if(m_resolvedFlavorInfo.loader.isEmpty())
        {
            mf_fail("Fabric has no stable loader for Minecraft " + m_request.version);
            return;
        }
        mf_resolveInstaller();
    });
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void FabricJarDownloader::mf_resolveInstaller()
{
    mf_fetch(FabricManifestHandler::metaUrl() + "/installer", [this](const QByteArray& arg_data)
    {
        m_resolvedFlavorInfo.installer = sf_latestStable(QJsonDocument::fromJson(arg_data).array());
        if(m_resolvedFlavorInfo.installer.isEmpty())
        {
            mf_fail("Fabric has no stable installer");
            return;
        }
        mf_downloadLauncher();
    });
}

void FabricJarDownloader::mf_downloadLauncher()
{
    if(!mf_ensureContentDir()) return;

    //The launcher fetches vanilla and its libraries on first start
    const QString url = FabricManifestHandler::metaUrl() + "/loader/" + m_request.version + "/"
                        + m_resolvedFlavorInfo.loader + "/" + m_resolvedFlavorInfo.installer + "/server/jar";

    mf_setStatus("Downloading Fabric loader " + m_resolvedFlavorInfo.loader);
    //Fabric Meta's /server/jar endpoint generates the launcher jar dynamically
    //and publishes no checksum; transport relies on HTTPS.
    mf_downloadServerJar(url, {}, QCryptographicHash::Sha256, eHashPolicy::AllowUnverified);
}
