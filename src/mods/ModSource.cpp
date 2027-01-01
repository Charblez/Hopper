//---------------------------------------------------------------------------
// Filename: ModSource.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModSource.h"
//---------------------------------------------------------------------------

#include <QUrl>

#include "CurseForgeApi.h"
#include "ModrinthApi.h"
#include "../network/NetworkAccessManager.h"
#include "../instance/GameInstance.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool ModSource::isCurseForge(const QString& arg_source)
{
    return arg_source == QLatin1String(CurseForgeApi::SOURCE_NAME);
}

QString ModSource::normalized(const QString& arg_source)
{
    return isCurseForge(arg_source) ? QString::fromLatin1(CurseForgeApi::SOURCE_NAME)
                                    : QString::fromLatin1(ModrinthApi::SOURCE_NAME);
}

QString ModSource::label(const QString& arg_source)
{
    return isCurseForge(arg_source) ? QStringLiteral("CurseForge") : QStringLiteral("Modrinth");
}

NetworkTicket* ModSource::fetch(const QString& arg_source, const QString& arg_url)
{
    return isCurseForge(arg_source) ? CurseForgeApi::get(arg_url)
                                    : NetworkAccessManager::instance().fetchData(arg_url);
}

NetworkTicket* ModSource::fetchVersions(const QString& arg_source, const QString& arg_projectId, const GameInstance* argp_instance)
{
    const FlavorInfo flavorInfo = argp_instance ? argp_instance->flavorInfo() : FlavorInfo();
    const QString gameVersion = argp_instance ? argp_instance->versionInfo().version : QString();
    return fetch(arg_source, isCurseForge(arg_source)
                                 ? CurseForgeApi::filesUrl(arg_projectId, flavorInfo, gameVersion)
                                 : ModrinthApi::versionsUrl(arg_projectId, flavorInfo, gameVersion));
}

NetworkTicket* ModSource::fetchVersion(const QString& arg_source,
                                       const QString& arg_projectId,
                                       const QString& arg_versionId)
{
    const QString versionId = QString::fromUtf8(QUrl::toPercentEncoding(arg_versionId));
    if(!isCurseForge(arg_source)) return fetch(arg_source, ModrinthApi::url("/version/" + versionId));

    const QString projectId = QString::fromUtf8(QUrl::toPercentEncoding(arg_projectId));
    return fetch(arg_source, CurseForgeApi::url("/v1/mods/" + projectId + "/files/" + versionId));
}
