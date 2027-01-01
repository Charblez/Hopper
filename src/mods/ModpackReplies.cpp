//---------------------------------------------------------------------------
// Filename: ModpackReplies.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModpackReplies.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>
#include <QVariantMap>

#include "CurseForgeApi.h"
#include "ModpackFiles.h"
#include "ModpackManifest.h"
#include "ModrinthApi.h"
#include "ModSource.h"
#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
ModDownloadTask ModpackReplies::archive(const QByteArray& arg_data, const QString& arg_source, QString* argp_error)
{
    ModDownloadTask task;
    task.isPackArchive = true;
    task.source = arg_source;

    const QString noVersion = QObject::tr("No version matches this server's Minecraft version and loader");

    if(ModSource::isCurseForge(arg_source))
    {
        bool ok = false;
        const QJsonArray files = CurseForgeApi::data(arg_data, &ok).toArray();
        const QJsonObject file = ok ? CurseForgeApi::newestFile(files) : QJsonObject();
        if(file.isEmpty())
        {
            *argp_error = ok ? noVersion : QObject::tr("Couldn't read the modpack's versions");
            return {};
        }

        task.fileName = QFileInfo(file.value("fileName").toString()).fileName();
        task.url = file.value("downloadUrl").toString();
        task.sha1 = CurseForgeApi::sha1(file);
        if(task.url.isEmpty())
        {
            *argp_error = QObject::tr("The author requires downloading from CurseForge");
            return {};
        }
    }
    else
    {
        QJsonParseError jsonError;
        const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
        if(jsonError.error != QJsonParseError::NoError || !doc.isArray())
        {
            *argp_error = QObject::tr("Couldn't read the modpack's versions");
            return {};
        }

        const QJsonObject best = ModrinthApi::newestVersion(doc.array());
        if(best.value("id").toString().isEmpty())
        {
            *argp_error = noVersion;
            return {};
        }

        //The .mrpack is the primary file; fall back to any .mrpack
        const QJsonArray files = best.value("files").toArray();
        QJsonObject chosen;
        for(const QJsonValue& value : files)
        {
            const QJsonObject file = value.toObject();
            const bool mrpack = file.value("filename").toString().endsWith(".mrpack", Qt::CaseInsensitive);
            if(file.value("primary").toBool() && mrpack)
            {
                chosen = file;
                break;
            }
            if(chosen.isEmpty() && mrpack) chosen = file;
        }
        if(chosen.isEmpty())
        {
            *argp_error = QObject::tr("The modpack version has no .mrpack file");
            return {};
        }

        task.fileName = QFileInfo(chosen.value("filename").toString()).fileName();
        task.url = chosen.value("url").toString();
        task.sha512 = chosen.value("hashes").toObject().value("sha512").toString();
        task.sha1 = chosen.value("hashes").toObject().value("sha1").toString();
    }

    if(task.url.isEmpty())
    {
        *argp_error = QObject::tr("The modpack file is missing a download URL");
        return {};
    }

    const QStringList allowedHosts = ModSource::isCurseForge(arg_source)
                                         ? ModpackManifest::curseForgeAllowedHosts()
                                         : ModpackManifest::modrinthAllowedHosts();
    if(!ModpackManifest::isAllowedDownloadUrl(task.url, allowedHosts))
    {
        *argp_error = QObject::tr("The modpack download URL is not from an allowed HTTPS host");
        return {};
    }

    return task;
}

ModpackFileList ModpackReplies::curseForgeFiles(const QByteArray& arg_data, const QString& arg_serverDir, bool* argp_ok)
{
    const QJsonArray files = CurseForgeApi::data(arg_data, argp_ok).toArray();
    if(!*argp_ok) return {};

    //Server packs only need mods; resource packs and shaders are skipped
    const QDir modsDir(QDir(arg_serverDir).absoluteFilePath("mods"));
    ModpackFileList list;
    QSet<QString> seenFiles;
    for(const QJsonValue& value : files)
    {
        const QJsonObject file = value.toObject();
        const QString fileName = QFileInfo(file.value("fileName").toString()).fileName();
        const QString fileId = CurseForgeApi::idString(file.value("id"));
        const QString modId = CurseForgeApi::idString(file.value("modId"));
        if(fileName.isEmpty() || seenFiles.contains(fileId)) continue;
        seenFiles.insert(fileId);

        if(!fileName.endsWith(".jar", Qt::CaseInsensitive))
        {
            qCInfo(NETWORK) << "Skipping non-mod modpack file" << fileName;
            continue;
        }
        if(ModpackFiles::isProtectedPath(fileName))
        {
            qCWarning(NETWORK) << "Skipping unsafe modpack file name" << fileName;
            continue;
        }

        const QString url = file.value("downloadUrl").toString();
        if(url.isEmpty())
        {
            QVariantMap entry;
            entry["name"] = file.value("displayName").toString(fileName);
            entry["modId"] = modId;
            entry["url"] = CurseForgeApi::fallbackProjectUrl(modId);
            list.blocked.append(entry);
            if(!modId.isEmpty()) list.blockedModIds.append(file.value("modId"));
            continue;
        }
        if(!ModpackManifest::isAllowedDownloadUrl(url, ModpackManifest::curseForgeAllowedHosts()))
        {
            qCWarning(NETWORK) << "Skipping modpack file with disallowed download URL:" << fileName;
            continue;
        }

        ModDownloadTask task;
        task.source = QString::fromLatin1(CurseForgeApi::SOURCE_NAME);
        task.projectId = modId;
        task.versionId = fileId;
        task.fileName = fileName;
        task.name = fileName;
        task.version = file.value("displayName").toString();
        task.url = url;
        task.sha1 = CurseForgeApi::sha1(file);
        task.destPath = modsDir.absoluteFilePath(fileName);
        list.downloads.append(task);
    }

    return list;
}

bool ModpackReplies::nameBlockedFiles(const QByteArray& arg_data, QVariantList* argp_blocked)
{
    bool ok = false;
    const QJsonArray mods = CurseForgeApi::data(arg_data, &ok).toArray();
    if(!ok) return false;

    QHash<QString, QJsonObject> byId;
    for(const QJsonValue& value : mods)
    {
        const QJsonObject mod = value.toObject();
        byId.insert(CurseForgeApi::idString(mod.value("id")), mod);
    }

    for(int i = 0; i < argp_blocked->size(); ++i)
    {
        QVariantMap entry = argp_blocked->at(i).toMap();
        const QJsonObject mod = byId.value(entry.value("modId").toString());
        if(mod.isEmpty()) continue;

        entry["name"] = mod.value("name").toString(entry.value("name").toString());
        entry["url"] = CurseForgeApi::projectUrl(mod);
        (*argp_blocked)[i] = entry;
    }
    return true;
}
