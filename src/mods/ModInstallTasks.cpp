//---------------------------------------------------------------------------
// Filename: ModInstallTasks.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModInstallTasks.h"
//---------------------------------------------------------------------------

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

#include "CurseForgeApi.h"
#include "ModpackFiles.h"
#include "ModpackManifest.h"
#include "ModrinthApi.h"
#include "ModSource.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    //The browser's description of a project, which version replies don't repeat
    ModDownloadTask mf_describedBy(const ModResolveTask& arg_context)
    {
        ModDownloadTask task;
        task.name = arg_context.title;
        task.slug = arg_context.slug;
        task.iconUrl = arg_context.iconUrl;
        task.description = arg_context.description;
        task.author = arg_context.author;
        task.websiteUrl = arg_context.websiteUrl;
        task.replaceFileName = arg_context.replaceFileName;
        return task;
    }

    ModDownloadTask mf_modrinthDownload(const QJsonObject& arg_version, const ModResolveTask& arg_context, QString* argp_error)
    {
        //Prefer the primary file, otherwise the first one
        const QJsonArray files = arg_version.value("files").toArray();
        if(files.isEmpty())
        {
            *argp_error = QObject::tr("Version has no downloadable files");
            return {};
        }

        QJsonObject chosen = files.first().toObject();
        for(const QJsonValue& file : files)
        {
            const QJsonObject fileObject = file.toObject();
            if(fileObject.value("primary").toBool())
            {
                chosen = fileObject;
                break;
            }
        }

        ModDownloadTask task = mf_describedBy(arg_context);
        task.source = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
        task.projectId = arg_version.value("project_id").toString();
        task.versionId = arg_version.value("id").toString();

        //Path components are stripped so a crafted response can't write outside
        //the content folder
        task.fileName = QFileInfo(chosen.value("filename").toString()).fileName();
        task.url = chosen.value("url").toString();
        task.sha512 = chosen.value("hashes").toObject().value("sha512").toString();
        task.sha1 = chosen.value("hashes").toObject().value("sha1").toString();
        task.version = arg_version.value("version_number").toString();

        if(task.fileName.isEmpty() || task.url.isEmpty())
        {
            *argp_error = QObject::tr("Version file is missing a download URL");
            return {};
        }
        if(ModpackFiles::isProtectedPath(task.fileName))
        {
            *argp_error = QObject::tr("Version file has an unsafe name");
            return {};
        }
        if(!ModpackManifest::isAllowedDownloadUrl(task.url, ModpackManifest::modrinthAllowedHosts()))
        {
            *argp_error = QObject::tr("Version file download URL is not from an allowed HTTPS host");
            return {};
        }
        return task;
    }

    ModDownloadTask mf_curseForgeDownload(const QJsonObject& arg_file, const ModResolveTask& arg_context, QString* argp_error)
    {
        ModDownloadTask task = mf_describedBy(arg_context);
        task.source = QString::fromLatin1(CurseForgeApi::SOURCE_NAME);
        task.projectId = ModInstallTasks::projectId(arg_file, arg_context);
        task.versionId = CurseForgeApi::idString(arg_file.value("id"));

        //Path components are stripped so a crafted response can't write outside
        //the content folder
        task.fileName = QFileInfo(arg_file.value("fileName").toString()).fileName();
        task.url = arg_file.value("downloadUrl").toString();
        task.sha1 = CurseForgeApi::sha1(arg_file);
        task.version = arg_file.value("displayName").toString();

        const QString displayName = !task.name.isEmpty() ? task.name
                                  : !task.fileName.isEmpty() ? task.fileName
                                  : task.projectId;

        //Authors can forbid third-party downloads, leaving no URL
        if(task.url.isEmpty())
        {
            *argp_error = QObject::tr("%1 must be downloaded from CurseForge").arg(displayName);
            return {};
        }

        if(task.fileName.isEmpty())
        {
            *argp_error = QObject::tr("Version file is missing a name");
            return {};
        }
        if(ModpackFiles::isProtectedPath(task.fileName))
        {
            *argp_error = QObject::tr("Version file has an unsafe name");
            return {};
        }
        if(!ModpackManifest::isAllowedDownloadUrl(task.url, ModpackManifest::curseForgeAllowedHosts()))
        {
            *argp_error = QObject::tr("Version file download URL is not from an allowed HTTPS host");
            return {};
        }

        return task;
    }

    QList<ModResolveTask> mf_modrinthDependencies(const QJsonObject& arg_version)
    {
        QList<ModResolveTask> tasks;
        const QJsonArray dependencies = arg_version.value("dependencies").toArray();
        for(const QJsonValue& value : dependencies)
        {
            const QJsonObject dependency = value.toObject();
            if(dependency.value("dependency_type").toString() != "required") continue;

            const QString dependencyVersionId = dependency.value("version_id").toString();
            const QString dependencyProjectId = dependency.value("project_id").toString();

            ModResolveTask dependencyTask;
            dependencyTask.source = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
            if(!dependencyVersionId.isEmpty())
            {
                dependencyTask.isProject = false;
                dependencyTask.id = dependencyVersionId;
            }
            else if(!dependencyProjectId.isEmpty())
            {
                dependencyTask.isProject = true;
                dependencyTask.id = dependencyProjectId;
            }
            else continue;

            dependencyTask.projectId = dependencyProjectId;
            tasks.append(dependencyTask);
        }

        return tasks;
    }

    QList<ModResolveTask> mf_curseForgeDependencies(const QJsonObject& arg_file)
    {
        QList<ModResolveTask> tasks;
        for(const QJsonValue& value : arg_file.value("dependencies").toArray())
        {
            const QJsonObject dependency = value.toObject();
            if(dependency.value("relationType").toInt() != CurseForgeApi::RELATION_REQUIRED) continue;

            const QString dependencyId = CurseForgeApi::idString(dependency.value("modId"));
            if(dependencyId.isEmpty()) continue;

            ModResolveTask dependencyTask;
            dependencyTask.isProject = true;
            dependencyTask.source = QString::fromLatin1(CurseForgeApi::SOURCE_NAME);
            dependencyTask.id = dependencyId;
            dependencyTask.projectId = dependencyId;
            tasks.append(dependencyTask);
        }

        return tasks;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QJsonObject ModDownloadTask::sidecarEntry() const
{
    QJsonObject entry;
    entry["source"] = source.isEmpty() ? QString::fromLatin1(ModrinthApi::SOURCE_NAME) : source;
    entry["projectId"] = projectId;
    entry["versionId"] = versionId;
    entry["name"] = name;
    entry["version"] = version;
    entry["author"] = author;
    entry["description"] = description;
    entry["slug"] = slug;
    entry["iconUrl"] = iconUrl;
    if(!websiteUrl.isEmpty()) entry["websiteUrl"] = websiteUrl;
    return entry;
}

QJsonObject ModInstallTasks::release(const QByteArray& arg_reply, const ModResolveTask& arg_task, QString* argp_error)
{
    const QString displayName = arg_task.title.isEmpty() ? arg_task.id : arg_task.title;

    if(ModSource::isCurseForge(arg_task.source))
    {
        bool ok = false;
        const QJsonValue data = CurseForgeApi::data(arg_reply, &ok);
        if(!ok)
        {
            *argp_error = QObject::tr("Couldn't read files for %1").arg(displayName);
            return {};
        }

        const QJsonObject file = arg_task.isProject ? CurseForgeApi::newestFile(data.toArray())
                                                    : data.toObject();
        if(file.isEmpty())
        {
            *argp_error = QObject::tr("No compatible version of %1").arg(displayName);
            return {};
        }

        return file;
    }

    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_reply, &jsonError);

    if(arg_task.isProject)
    {
        if(jsonError.error != QJsonParseError::NoError || !doc.isArray())
        {
            *argp_error = QObject::tr("Couldn't read versions for %1").arg(arg_task.id);
            return {};
        }

        const QJsonObject best = ModrinthApi::newestVersion(doc.array());
        if(best.value("id").toString().isEmpty())
        {
            *argp_error = QObject::tr("No compatible version of %1").arg(displayName);
            return {};
        }

        return best;
    }

    if(jsonError.error != QJsonParseError::NoError || !doc.isObject())
    {
        *argp_error = QObject::tr("Couldn't read version %1").arg(arg_task.id);
        return {};
    }

    return doc.object();
}

QString ModInstallTasks::projectId(const QJsonObject& arg_release, const ModResolveTask& arg_context)
{
    if(!ModSource::isCurseForge(arg_context.source)) return arg_release.value("project_id").toString();

    const QString modId = CurseForgeApi::idString(arg_release.value("modId"));
    if(!modId.isEmpty()) return modId;
    return arg_context.projectId.isEmpty() ? arg_context.id : arg_context.projectId;
}

ModDownloadTask ModInstallTasks::download(const QJsonObject& arg_release,
                                          const ModResolveTask& arg_context,
                                          QString* argp_error)
{
    return ModSource::isCurseForge(arg_context.source) ? mf_curseForgeDownload(arg_release, arg_context, argp_error)
                                                       : mf_modrinthDownload(arg_release, arg_context, argp_error);
}

QList<ModResolveTask> ModInstallTasks::dependencies(const QJsonObject& arg_release, const QString& arg_source)
{
    return ModSource::isCurseForge(arg_source) ? mf_curseForgeDependencies(arg_release)
                                               : mf_modrinthDependencies(arg_release);
}
