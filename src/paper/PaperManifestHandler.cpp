//---------------------------------------------------------------------------
// Filename: PaperManifestHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PaperManifestHandler.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <functional>

#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define PAPER_PROJECT_API "https://fill.papermc.io/v3/projects/paper"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool PaperManifestHandler::parseManifest(const QByteArray& arg_data,
                                         QList<VersionInfo>& arg_versions,
                                         QString& arg_error) const
{
    //Versions are grouped by minor release: { "1.21": ["1.21.4", ...], ... }
    const QJsonValue groups = QJsonDocument::fromJson(arg_data).object().value("versions");
    if(!groups.isObject())
    {
        arg_error = "Paper manifest is missing its versions list";
        return false;
    }

    arg_versions.clear();
    const QJsonObject groupsObj = groups.toObject();
    for(auto it = groupsObj.constBegin(); it != groupsObj.constEnd(); ++it)
    {
        for(const QJsonValue& val : it.value().toArray())
        {
            const QString version = val.toString();
            if(version.isEmpty()) continue;
            arg_versions.append({version, VersionUtils::guessReleaseType(version), {}});
        }
    }

    return true;
}

bool PaperManifestHandler::parseSecondaries(const QByteArray& arg_data,
                                            const QString& arg_version,
                                            QStringList& arg_secondaries,
                                            QString& arg_error) const
{
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data);
    if(!doc.isArray())
    {
        arg_error = "Paper has no builds for " + arg_version;
        return false;
    }

    QList<int> builds;
    for(const QJsonValue& val : doc.array())
    {
        const int id = val.toObject().value("id").toInt();
        if(id > 0) builds.append(id);
    }
    std::sort(builds.begin(), builds.end(), std::greater<int>());

    arg_secondaries.clear();
    for(int build : builds) arg_secondaries.append(QString::number(build));
    return true;
}

QString PaperManifestHandler::projectUrl()
{
    return PAPER_PROJECT_API;
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString PaperManifestHandler::mf_manifestUrl() const
{
    return projectUrl();
}

QString PaperManifestHandler::mf_secondariesUrl(const QString& arg_version) const
{
    return projectUrl() + "/versions/" + arg_version + "/builds";
}
