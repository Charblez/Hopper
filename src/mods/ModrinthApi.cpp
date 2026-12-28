//---------------------------------------------------------------------------
// Filename: ModrinthApi.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModrinthApi.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QUrl>
#include <QUrlQuery>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString ModrinthApi::url(const QString& arg_path)
{
    return QString::fromLatin1(BASE_URL) + arg_path;
}

QStringList ModrinthApi::loaderNames(const FlavorInfo& arg_info)
{
    switch(arg_info.flavor)
    {
        case FlavorInfo::PAPER: return {"paper", "spigot", "bukkit"};
        case FlavorInfo::SPIGOT: return {"spigot", "bukkit"};
        case FlavorInfo::PURPUR: return {"purpur", "paper", "spigot", "bukkit"};
        case FlavorInfo::FABRIC: return {"fabric"};
        case FlavorInfo::FORGE: return {"forge"};
        case FlavorInfo::NEOFORGE: return {"neoforge"};
        case FlavorInfo::VANILLA:
        default: return {};
    }
}

QString ModrinthApi::projectType(const FlavorInfo& arg_info)
{
    return arg_info.loaderType() == FlavorInfo::eLoaderTypes::PLUGINS ? QStringLiteral("plugin")
                                                                      : QStringLiteral("mod");
}

QString ModrinthApi::versionsUrl(const QString& arg_projectId,
                                 const FlavorInfo& arg_info,
                                 const QString& arg_gameVersion)
{
    QUrl result(url("/project/" + QString::fromUtf8(QUrl::toPercentEncoding(arg_projectId)) + "/version"));

    QUrlQuery query;
    const QStringList loaders = loaderNames(arg_info);
    if(!loaders.isEmpty())
    {
        QStringList quotedLoaders;
        for(const QString& loader : loaders) quotedLoaders << ("\"" + loader + "\"");
        query.addQueryItem("loaders", "[" + quotedLoaders.join(",") + "]");
    }

    if(!arg_gameVersion.isEmpty()) query.addQueryItem("game_versions", "[\"" + arg_gameVersion + "\"]");
    result.setQuery(query);

    return result.toString(QUrl::FullyEncoded);
}

QJsonObject ModrinthApi::newestVersion(const QJsonArray& arg_versions)
{
    //Modrinth lists newest first, but sort defensively by publish date
    QJsonObject best;
    QString bestDate;
    for(const QJsonValue& value : arg_versions)
    {
        const QJsonObject version = value.toObject();
        if(version.value("files").toArray().isEmpty()) continue;

        const QString date = version.value("date_published").toString();
        if(best.isEmpty() || date > bestDate)
        {
            best = version;
            bestDate = date;
        }
    }

    return best;
}

QString ModrinthApi::projectUrl(const QString& arg_projectType, const QString& arg_slugOrId)
{
    if(arg_slugOrId.isEmpty()) return {};

    const QString type = arg_projectType.isEmpty() ? QStringLiteral("project") : arg_projectType;
    return QStringLiteral("https://modrinth.com/") + type + '/' + QString::fromUtf8(QUrl::toPercentEncoding(arg_slugOrId));
}
