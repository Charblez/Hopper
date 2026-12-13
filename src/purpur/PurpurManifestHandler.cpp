//---------------------------------------------------------------------------
// Filename: PurpurManifestHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PurpurManifestHandler.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define PURPUR_PROJECT_API "https://api.purpurmc.org/v2/purpur"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool PurpurManifestHandler::parseManifest(const QByteArray& arg_data,
                                          QList<VersionInfo>& arg_versions,
                                          QString& arg_error) const
{
    const QJsonValue versions = QJsonDocument::fromJson(arg_data).object().value("versions");
    if(!versions.isArray())
    {
        arg_error = "Purpur manifest is missing its versions list";
        return false;
    }

    arg_versions.clear();
    for(const QJsonValue& val : versions.toArray())
    {
        //Covers both "1.21.4" and year-based "26.1" releases
        const QString version = val.toString();
        if(VersionUtils::numericParts(version).isEmpty()) continue;
        arg_versions.append({version, VersionUtils::guessReleaseType(version), {}});
    }

    return true;
}

bool PurpurManifestHandler::parseSecondaries(const QByteArray& arg_data,
                                             const QString& arg_version,
                                             QStringList& arg_secondaries,
                                             QString& arg_error) const
{
    const QJsonValue builds = QJsonDocument::fromJson(arg_data).object()
                              .value("builds").toObject().value("all");
    if(!builds.isArray())
    {
        arg_error = "Purpur has no builds for " + arg_version;
        return false;
    }

    arg_secondaries.clear();
    for(const QJsonValue& val : builds.toArray())
    {
        if(!val.toString().isEmpty()) arg_secondaries.prepend(val.toString());
    }
    return true;
}

QString PurpurManifestHandler::projectUrl()
{
    return PURPUR_PROJECT_API;
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString PurpurManifestHandler::mf_manifestUrl() const
{
    return projectUrl();
}

QString PurpurManifestHandler::mf_secondariesUrl(const QString& arg_version) const
{
    return projectUrl() + "/" + arg_version;
}
