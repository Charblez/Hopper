//---------------------------------------------------------------------------
// Filename: VanillaManifestHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VanillaManifestHandler.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define VANILLA_MANIFEST_API "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
VanillaManifestHandler::VanillaManifestHandler(QObject *argp_parent)
    : FlavorManifestHandler_Base(argp_parent) {};

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
FlavorInfo::eFlavors VanillaManifestHandler::flavor() const
{
    return FlavorInfo::eFlavors::VANILLA;
}

bool VanillaManifestHandler::parseManifest(const QByteArray& arg_data,
                                           QList<VersionInfo>& arg_versions,
                                           QString& arg_error) const
{
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data);
    if(!doc.isObject() || !doc.object().value("versions").isArray())
    {
        arg_error = "Vanilla manifest is missing its versions list";
        return false;
    }

    arg_versions.clear();
    for(const QJsonValue& val : doc.object().value("versions").toArray())
    {
        const QJsonObject versionObj = val.toObject();
        const QString id = versionObj.value("id").toString();
        if(id.isEmpty()) continue;

        VersionInfo info;
        const QString releaseType = versionObj.value("type").toString();
        if(releaseType == "release") info.releaseType = VersionInfo::RELEASE;
        else if(releaseType == "snapshot") info.releaseType = VersionInfo::SNAPSHOT;
        else if(releaseType == "old_beta") info.releaseType = VersionInfo::OLD_BETA;
        else if(releaseType == "old_alpha") info.releaseType = VersionInfo::OLD_ALPHA;
        else info.releaseType = VersionInfo::CUSTOM;

        info.version = id;
        info.releaseTime = QDateTime::fromString(versionObj.value("releaseTime").toString(), Qt::ISODate);
        arg_versions.append(info);
    }

    return true;
}

QString VanillaManifestHandler::manifestUrl()
{
    return VANILLA_MANIFEST_API;
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString VanillaManifestHandler::mf_manifestUrl() const
{
    return manifestUrl();
}
