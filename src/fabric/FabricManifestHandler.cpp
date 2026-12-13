//---------------------------------------------------------------------------
// Filename: FabricManifestHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FabricManifestHandler.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define FABRIC_META_API "https://meta.fabricmc.net/v2/versions"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool FabricManifestHandler::parseManifest(const QByteArray& arg_data,
                                          QList<VersionInfo>& arg_versions,
                                          QString& arg_error) const
{
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data);
    if(!doc.isArray())
    {
        arg_error = "Fabric manifest is missing its versions list";
        return false;
    }

    arg_versions.clear();
    for(const QJsonValue& val : doc.array())
    {
        const QJsonObject obj = val.toObject();
        const QString version = obj.value("version").toString();
        if(version.isEmpty()) continue;

        const auto releaseType = obj.value("stable").toBool() ? VersionInfo::RELEASE : VersionInfo::SNAPSHOT;
        arg_versions.append({version, releaseType, {}});
    }

    return true;
}

bool FabricManifestHandler::parseSecondaries(const QByteArray& arg_data,
                                             const QString& arg_version,
                                             QStringList& arg_secondaries,
                                             QString& arg_error) const
{
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data);
    if(!doc.isArray())
    {
        arg_error = "Fabric has no loaders for " + arg_version;
        return false;
    }

    //Already newest first; unstable loaders are left out of the choices
    arg_secondaries.clear();
    for(const QJsonValue& val : doc.array())
    {
        const QJsonObject loader = val.toObject().value("loader").toObject();
        const QString version = loader.value("version").toString();
        if(!version.isEmpty() && loader.value("stable").toBool()) arg_secondaries.append(version);
    }
    return true;
}

QString FabricManifestHandler::metaUrl()
{
    return FABRIC_META_API;
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString FabricManifestHandler::mf_manifestUrl() const
{
    return metaUrl() + "/game";
}

QString FabricManifestHandler::mf_secondariesUrl(const QString& arg_version) const
{
    return metaUrl() + "/loader/" + arg_version;
}
