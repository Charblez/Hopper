//---------------------------------------------------------------------------
// Filename: ModSearchQuery.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModSearchQuery.h"
//---------------------------------------------------------------------------

#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

#include "CurseForgeApi.h"
#include "ModrinthApi.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString ModSearchQuery::projectType() const
{
    return modpacks ? QStringLiteral("modpack") : ModrinthApi::projectType(flavorInfo);
}

QString ModSearchQuery::modrinthUrl() const
{
    //Results are limited to the server's loader and game version
    QUrl url(ModrinthApi::url("/search"));
    QUrlQuery query;

    //Modrinth rejects an empty query item, while an omitted one returns the
    //most relevant results for the facets
    const QString trimmedText = searchText.trimmed();
    if(!trimmedText.isEmpty())
    {
        static const QRegularExpression whitespace("\\s");
        QString apiSearchText = trimmedText;
        if(trimmedText.contains(whitespace))
        {
            apiSearchText.remove('"');
            apiSearchText = '"' + apiSearchText.simplified() + '"';
        }
        query.addQueryItem("query", apiSearchText);
    }
    query.addQueryItem("limit", QString::number(PAGE_SIZE));
    query.addQueryItem("offset", QString::number(offset));
    query.addQueryItem("index", "relevance");

    QStringList facetGroups;
    facetGroups << QString("[\"project_type:%1\"]").arg(projectType());

    const QStringList loaders = ModrinthApi::loaderNames(flavorInfo);
    if(!loaders.isEmpty())
    {
        QStringList loaderFilters;
        for(const QString& loader : loaders) loaderFilters << QString("\"categories:%1\"").arg(loader);
        facetGroups << ("[" + loaderFilters.join(",") + "]");
    }

    if(!gameVersion.isEmpty()) facetGroups << QString("[\"versions:%1\"]").arg(gameVersion);

    //Exclude client-only mods and plugins when server-side filtering is enabled;
    //modpacks skip this facet since the pack installer already filters out client-only files
    if(serverSideOnly && !modpacks)
        facetGroups << QStringLiteral("[\"server_side:required\",\"server_side:optional\"]");

    //One group per category, so results match all of them
    for(const QString& category : categories)
        facetGroups << QString("[\"categories:%1\"]").arg(category);

    query.addQueryItem("facets", "[" + facetGroups.join(",") + "]");
    url.setQuery(query);

    return url.toString(QUrl::FullyEncoded);
}

QString ModSearchQuery::curseForgeUrl() const
{
    QUrl url(CurseForgeApi::url("/v1/mods/search"));
    QUrlQuery query;
    query.addQueryItem("gameId", QString::number(CurseForgeApi::GAME_ID));
    query.addQueryItem("classId", QString::number(CurseForgeApi::classId(flavorInfo, modpacks)));

    const QString trimmedText = searchText.trimmed();
    if(!trimmedText.isEmpty()) query.addQueryItem("searchFilter", trimmedText.simplified());

    //Plugins carry loose version tags, so only mods and packs filter by them
    const int loaderType = CurseForgeApi::modLoaderType(flavorInfo);
    if(loaderType > 0)
    {
        if(!gameVersion.isEmpty()) query.addQueryItem("gameVersion", gameVersion);
        query.addQueryItem("modLoaderType", QString::number(loaderType));
    }

    if(!categories.isEmpty())
        query.addQueryItem("categoryIds", "[" + categories.join(",") + "]");

    //CurseForge API v1 /v1/mods/search has no server-side environment filter
    //parameter (its "Server Utility" category is a narrow topic tag that would
    //exclude regular gameplay mods), so serverSideOnly only applies to Modrinth.
    query.addQueryItem("sortField", "2");
    query.addQueryItem("sortOrder", "desc");
    query.addQueryItem("index", QString::number(offset));
    query.addQueryItem("pageSize", QString::number(PAGE_SIZE));
    url.setQuery(query);

    return url.toString(QUrl::FullyEncoded);
}
