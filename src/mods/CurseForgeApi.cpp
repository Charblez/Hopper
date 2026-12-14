//---------------------------------------------------------------------------
// Filename: CurseForgeApi.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "CurseForgeApi.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QJsonParseError>
#include <QUrl>
#include <QUrlQuery>

#include "../core/SettingsManager.h"
#include "../network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace
{
    NetworkAccessManager::HeaderList mf_headers()
    {
        const QString key = SettingsManager::instance().appSettings()->curseForgeApiKey().trimmed();
        NetworkAccessManager::HeaderList headers;
        headers.append(qMakePair(QByteArrayLiteral("Accept"), QByteArrayLiteral("application/json")));
        if(!key.isEmpty()) headers.append(qMakePair(QByteArrayLiteral("x-api-key"), key.toUtf8()));
        return headers;
    }
}

QString CurseForgeApi::url(const QString& arg_path)
{
    return QString::fromLatin1(BASE_URL) + arg_path;
}

bool CurseForgeApi::hasApiKey()
{
    return !SettingsManager::instance().appSettings()->curseForgeApiKey().trimmed().isEmpty();
}

NetworkTicket* CurseForgeApi::get(const QString& arg_url, int arg_priority)
{
    return NetworkAccessManager::instance().fetchDataWithHeaders(arg_url, mf_headers(), nullptr, arg_priority);
}

NetworkTicket* CurseForgeApi::postJson(const QString& arg_url, const QJsonObject& arg_body, int arg_priority)
{
    return NetworkAccessManager::instance().sendJson(arg_url,
                                                     QJsonDocument(arg_body).toJson(QJsonDocument::Compact),
                                                     mf_headers(),
                                                     arg_priority);
}

int CurseForgeApi::modLoaderType(const FlavorInfo& arg_info)
{
    switch(arg_info.flavor)
    {
        case FlavorInfo::FORGE: return 1;
        case FlavorInfo::FABRIC: return 4;
        case FlavorInfo::NEOFORGE: return 6;
        default: return 0;
    }
}

int CurseForgeApi::classId(const FlavorInfo& arg_info, bool arg_modpacks)
{
    if(arg_modpacks) return CLASS_MODPACKS;
    return arg_info.loaderType() == FlavorInfo::eLoaderTypes::PLUGINS ? CLASS_PLUGINS : CLASS_MODS;
}

QString CurseForgeApi::filesUrl(const QString& arg_modId, const FlavorInfo& arg_info, const QString& arg_gameVersion)
{
    QUrl result(url("/v1/mods/" + QString::fromUtf8(QUrl::toPercentEncoding(arg_modId)) + "/files"));
    QUrlQuery query;

    const int loaderType = modLoaderType(arg_info);
    if(loaderType > 0)
    {
        if(!arg_gameVersion.isEmpty()) query.addQueryItem("gameVersion", arg_gameVersion);
        query.addQueryItem("modLoaderType", QString::number(loaderType));
    }
    query.addQueryItem("pageSize", "50");
    result.setQuery(query);

    return result.toString(QUrl::FullyEncoded);
}

QJsonValue CurseForgeApi::data(const QByteArray& arg_reply, bool* argp_ok)
{
    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_reply, &jsonError);
    const bool ok = jsonError.error == QJsonParseError::NoError && doc.isObject() && doc.object().contains("data");
    if(argp_ok) *argp_ok = ok;
    return ok ? doc.object().value("data") : QJsonValue();
}

QJsonObject CurseForgeApi::newestFile(const QJsonArray& arg_files)
{
    QJsonObject best;
    int bestRelease = 0;
    QString bestDate;
    for(const QJsonValue& value : arg_files)
    {
        const QJsonObject file = value.toObject();
        if(file.value("isServerPack").toBool()) continue;
        if(file.contains("isAvailable") && !file.value("isAvailable").toBool(true)) continue;

        //releaseType: 1 release, 2 beta, 3 alpha; lower wins, then newer
        const int release = qMax(1, file.value("releaseType").toInt(1));
        const QString date = file.value("fileDate").toString();
        if(best.isEmpty() || release < bestRelease || (release == bestRelease && date > bestDate))
        {
            best = file;
            bestRelease = release;
            bestDate = date;
        }
    }
    return best;
}

QString CurseForgeApi::sha1(const QJsonObject& arg_file)
{
    for(const QJsonValue& value : arg_file.value("hashes").toArray())
    {
        const QJsonObject hash = value.toObject();
        if(hash.value("algo").toInt() == HASH_SHA1) return hash.value("value").toString();
    }
    return {};
}

QString CurseForgeApi::projectUrl(const QJsonObject& arg_mod)
{
    const QString website = arg_mod.value("links").toObject().value("websiteUrl").toString();
    return !website.isEmpty() ? website : fallbackProjectUrl(idString(arg_mod.value("id")));
}

QString CurseForgeApi::fallbackProjectUrl(const QString& arg_modId)
{
    return arg_modId.isEmpty() ? QString() : QStringLiteral("https://www.curseforge.com/projects/") + arg_modId;
}

QString CurseForgeApi::idString(const QJsonValue& arg_value)
{
    if(arg_value.isString()) return arg_value.toString();
    if(!arg_value.isDouble()) return {};
    return QString::number(static_cast<qint64>(arg_value.toDouble()));
}
