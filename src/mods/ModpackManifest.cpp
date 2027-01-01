//---------------------------------------------------------------------------
// Filename: ModpackManifest.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModpackManifest.h"
//---------------------------------------------------------------------------

#include <QFileInfo>
#include <QJsonObject>
#include <QPair>
#include <QUrl>

#include "ModpackFiles.h"
#include "ModrinthApi.h"
#include "ZipArchive.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QStringList ModpackManifest::modrinthAllowedHosts()
{
    return {QStringLiteral("cdn.modrinth.com"),
            QStringLiteral("github.com"),
            QStringLiteral("raw.githubusercontent.com"),
            QStringLiteral("gitlab.com")};
}

QStringList ModpackManifest::curseForgeAllowedHosts()
{
    return {QStringLiteral("edge.forgecdn.net"),
            QStringLiteral("mediafilez.forgecdn.net"),
            QStringLiteral("media.forgecdn.net")};
}

QStringList ModpackManifest::defaultAllowedDownloadHosts()
{
    return modrinthAllowedHosts() + curseForgeAllowedHosts();
}

bool ModpackManifest::isAllowedDownloadUrl(const QString& arg_url, const QStringList& arg_allowedHosts)
{
    if(arg_url.isEmpty() || arg_url.trimmed() != arg_url) return false;

    const QUrl url(arg_url, QUrl::StrictMode);
    if(!url.isValid() || url.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) != 0) return false;
    if(!url.userInfo().isEmpty()) return false;

    const int port = url.port();
    if(port != -1 && port != 443) return false;

    const QString host = url.host(QUrl::FullyEncoded).toLower();
    if(host.isEmpty() || host.endsWith('.')) return false;

    const QStringList allowed = arg_allowedHosts.isEmpty() ? defaultAllowedDownloadHosts() : arg_allowedHosts;
    for(const QString& entry : allowed)
    {
        if(host == entry.trimmed().toLower()) return true;
    }
    return false;
}

ModpackManifest ModpackManifest::fromModrinthIndex(const QJsonObject& arg_index,
                                                   const ModpackTarget& arg_target,
                                                   const QStringList& arg_allowedHosts)
{
    ModpackManifest manifest;
    if(arg_index.isEmpty())
    {
        manifest.error = QObject::tr("The modpack manifest is unreadable");
        return manifest;
    }

    //Never change the server; only matching packs are installed
    const QJsonObject dependencies = arg_index.value("dependencies").toObject();
    const QString packVersion = dependencies.value("minecraft").toString();
    const QString serverVersion = arg_target.gameVersion;
    if(!packVersion.isEmpty() && packVersion != serverVersion)
    {
        manifest.error = QObject::tr("It's for Minecraft %1, but the server runs %2").arg(packVersion, serverVersion);
        return manifest;
    }

    static const QList<QPair<QString, QString>> loaderKeys = {{"fabric-loader", "Fabric"},
                                                              {"forge", "Forge"},
                                                              {"neoforge", "NeoForge"},
                                                              {"quilt-loader", "Quilt"}};
    QString packLoader;
    for(const auto& loader : loaderKeys)
    {
        if(dependencies.contains(loader.first))
        {
            packLoader = loader.second;
            break;
        }
    }

    if(!packLoader.isEmpty() && packLoader.toLower() != loaderName(arg_target.flavorInfo))
    {
        manifest.error = QObject::tr("It needs %1, but the server runs %2").arg(packLoader, arg_target.flavorInfo.flavorString());
        return manifest;
    }

    for(const QJsonValue& value : arg_index.value("files").toArray())
    {
        const QJsonObject file = value.toObject();

        //Client-only files are left out of a server
        if(file.value("env").toObject().value("server").toString() == "unsupported") continue;

        const QString path = file.value("path").toString();
        const QString target = ZipArchive::safeJoin(arg_target.serverDir, path);
        if(target.isEmpty())
        {
            manifest.error = QObject::tr("It contains an unsafe path: %1").arg(path);
            return manifest;
        }
        if(ModpackFiles::isPlayerListPath(path))
        {
            manifest.error = QObject::tr("It contains a disallowed player list file: %1").arg(path);
            return manifest;
        }
        if(ModpackFiles::isProtectedPath(path)) continue;

        const QStringList allowedHosts = arg_allowedHosts.isEmpty() ? modrinthAllowedHosts() : arg_allowedHosts;
        QString url;
        for(const QJsonValue& download : file.value("downloads").toArray())
        {
            const QString candidate = download.toString();
            if(isAllowedDownloadUrl(candidate, allowedHosts))
            {
                url = candidate;
                break;
            }
        }

        ModDownloadTask task;
        task.source = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
        task.fileName = QFileInfo(target).fileName();
        task.name = task.fileName;
        task.url = url;
        task.destPath = target;
        task.sha512 = file.value("hashes").toObject().value("sha512").toString();
        task.sha1 = file.value("hashes").toObject().value("sha1").toString();

        //Every pack file must use an allowed HTTPS host and be verifiable
        if(task.url.isEmpty())
        {
            manifest.skipped.append(QObject::tr("Skipped %1: no allowed HTTPS download").arg(path));
            continue;
        }
        if(task.sha512.isEmpty() && task.sha1.isEmpty())
        {
            manifest.skipped.append(QObject::tr("Skipped %1: no verifiable download").arg(path));
            continue;
        }

        manifest.downloads.append(task);
    }

    manifest.overrideDirs = {QStringLiteral("overrides"), QStringLiteral("server-overrides")};
    return manifest;
}

ModpackManifest ModpackManifest::fromCurseForgeManifest(const QJsonObject& arg_manifest, const ModpackTarget& arg_target)
{
    ModpackManifest manifest;
    if(arg_manifest.isEmpty())
    {
        manifest.error = QObject::tr("The modpack manifest is unreadable");
        return manifest;
    }

    //Never change the server; only matching packs are installed
    const QJsonObject minecraft = arg_manifest.value("minecraft").toObject();
    const QString packVersion = minecraft.value("version").toString();
    const QString serverVersion = arg_target.gameVersion;
    if(!packVersion.isEmpty() && packVersion != serverVersion)
    {
        manifest.error = QObject::tr("It's for Minecraft %1, but the server runs %2").arg(packVersion, serverVersion);
        return manifest;
    }

    //Loader ids look like "forge-47.2.0"; the primary one wins
    const QJsonArray loaders = minecraft.value("modLoaders").toArray();
    QString packLoaderId;
    for(const QJsonValue& value : loaders)
    {
        const QJsonObject loader = value.toObject();
        if(packLoaderId.isEmpty() || loader.value("primary").toBool()) packLoaderId = loader.value("id").toString();
        if(loader.value("primary").toBool()) break;
    }

    const QString packLoader = packLoaderId.section('-', 0, 0).toLower();
    if(!packLoader.isEmpty() && packLoader != loaderName(arg_target.flavorInfo))
    {
        manifest.error = QObject::tr("It needs %1, but the server runs %2").arg(packLoaderId, arg_target.flavorInfo.flavorString());
        return manifest;
    }

    const QString overrides = arg_manifest.value("overrides").toString(QStringLiteral("overrides"));
    if(!ZipArchive::isSafeRelativePath(overrides) || ModpackFiles::isProtectedPath(overrides))
    {
        manifest.error = QObject::tr("It contains an unsafe path: %1").arg(overrides);
        return manifest;
    }
    manifest.overrideDirs = {overrides};

    for(const QJsonValue& value : arg_manifest.value("files").toArray())
    {
        const QJsonObject file = value.toObject();
        if(!file.value("required").toBool(true)) continue;

        const QJsonValue fileId = file.value("fileID");
        if(fileId.isDouble()) manifest.curseForgeFileIds.append(fileId);
    }

    return manifest;
}

QString ModpackManifest::loaderName(const FlavorInfo& arg_info)
{
    switch(arg_info.flavor)
    {
        case FlavorInfo::FABRIC: return QStringLiteral("fabric");
        case FlavorInfo::FORGE: return QStringLiteral("forge");
        case FlavorInfo::NEOFORGE: return QStringLiteral("neoforge");
        default: return {};
    }
}
