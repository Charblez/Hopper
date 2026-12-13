//---------------------------------------------------------------------------
// Filename: VanillaJarDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VanillaJarDownloader.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "src/vanilla/VanillaManifestHandler.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
VanillaJarDownloader::VanillaJarDownloader(QObject *argp_parent)
    : FlavorJarDownloader_Base(argp_parent) {}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
void VanillaJarDownloader::mf_start()
{
    mf_setStatus("Finding Minecraft " + m_request.version);
    mf_fetch(VanillaManifestHandler::manifestUrl(),
             [this](const QByteArray& arg_data) { mf_onManifestFetched(arg_data); });
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void VanillaJarDownloader::mf_onManifestFetched(const QByteArray& arg_manifest)
{
    const QJsonArray versions = QJsonDocument::fromJson(arg_manifest).object().value("versions").toArray();
    for(const QJsonValue& val : versions)
    {
        const QJsonObject versionObj = val.toObject();
        if(versionObj.value("id").toString() != m_request.version) continue;

        const QString url = versionObj.value("url").toString();
        if(url.isEmpty()) break;

        mf_fetch(url, [this](const QByteArray& arg_data) { mf_onVersionFetched(arg_data); });
        return;
    }

    mf_fail("Minecraft " + m_request.version + " isn't in the vanilla manifest");
}

void VanillaJarDownloader::mf_onVersionFetched(const QByteArray& arg_versionJson)
{
    const QJsonObject serverObj = QJsonDocument::fromJson(arg_versionJson).object()
                                  .value("downloads").toObject()
                                  .value("server").toObject();

    const QString url = serverObj.value("url").toString();
    if(url.isEmpty())
    {
        mf_fail("Minecraft " + m_request.version + " has no server download");
        return;
    }

    mf_setStatus("Downloading Minecraft " + m_request.version);
    mf_downloadFile(url, mf_jarPath(), [this]() { mf_finish(); },
                    serverObj.value("sha1").toString().toLatin1(),
                    QCryptographicHash::Sha1);
}
