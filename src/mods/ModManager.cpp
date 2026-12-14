//---------------------------------------------------------------------------
// Filename: ModManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModManager.h"
//---------------------------------------------------------------------------

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QPair>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

#include <memory>
#include <utility>

#include "CurseForgeApi.h"
#include "ModrinthApi.h"
#include "ZipArchive.h"
#include "../core/Logging.h"
#include "../network/HashingFile.h"
#include "../network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
//Scratch space for modpack archives, inside the server folder
#define MODPACK_TEMP_DIR ".hopper_modpack"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModManager::ModManager(QObject* argp_parent)
    : QObject(argp_parent)
{
    mp_browserModel = new ModBrowserModel(this);
    mp_installedModel = new InstalledModsModel(this);

    //One QML hookup covers browser errors too
    QObject::connect(mp_browserModel, &ModBrowserModel::errorOccurred, this, &ModManager::errorOccurred);
    QObject::connect(mp_installedModel, &InstalledModsModel::refreshed,
                     this, &ModManager::mf_scheduleMetadataEnrichment);
}

ModManager::~ModManager()
{
    ++m_installGeneration;
    ++m_metadataGeneration;
    if(mp_installTicket) mp_installTicket->cancel();
    if(mp_updateTicket) mp_updateTicket->cancel();
    if(mp_metadataTicket) mp_metadataTicket->cancel();

    //A running extract or merge removes the folder itself when it ends
    if(m_modpack.active && m_phase != ePhase::MODPACK_EXTRACT && m_phase != ePhase::MODPACK_APPLY)
        QDir(m_modpack.tempDir).removeRecursively();
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ModManager::installProject(const QString& arg_projectId,
                                const QString& arg_title,
                                const QString& arg_slug,
                                const QString& arg_iconUrl,
                                const QString& arg_description,
                                const QString& arg_author,
                                const QString& arg_source,
                                const QString& arg_websiteUrl)
{
    if(arg_projectId.isEmpty()) return;

    if(m_modpack.active)
    {
        emit errorOccurred(tr("Wait for the modpack install to finish"));
        return;
    }

    const bool curseForge = mf_isCurseForge(arg_source);
    if(curseForge && !CurseForgeApi::hasApiKey())
    {
        emit errorOccurred(tr("Add a CurseForge API key in Settings to download from CurseForge"));
        return;
    }

    ResolveTask task;
    task.isProject = true;
    task.source = curseForge ? QString::fromLatin1(CurseForgeApi::SOURCE_NAME)
                             : QString::fromLatin1(ModrinthApi::SOURCE_NAME);
    task.id = arg_projectId;
    task.projectId = arg_projectId;
    task.title = arg_title;
    task.slug = arg_slug;
    task.iconUrl = arg_iconUrl;
    task.description = arg_description;
    task.author = arg_author;
    task.websiteUrl = arg_websiteUrl;
    mf_enqueueResolve(task);
}

void ModManager::installModpack(const QString& arg_projectId, const QString& arg_title, const QString& arg_source)
{
    if(arg_projectId.isEmpty() || !mp_server) return;

    if(m_installActive || m_modpackWorkers > 0)
    {
        emit errorOccurred(tr("Wait for the current download to finish"));
        return;
    }

    if(mf_serverBusy())
    {
        emit errorOccurred(tr("Stop the server before installing a modpack"));
        return;
    }

    if(mf_serverLoaderName().isEmpty())
    {
        emit errorOccurred(tr("Modpacks need a Fabric, Forge or NeoForge server"));
        return;
    }

    const bool curseForge = mf_isCurseForge(arg_source);
    if(curseForge && !CurseForgeApi::hasApiKey())
    {
        emit errorOccurred(tr("Add a CurseForge API key in Settings to download from CurseForge"));
        return;
    }

    //Leftovers from an interrupted install are discarded
    const QString tempDir = mp_server->serverDir().absoluteFilePath(MODPACK_TEMP_DIR);
    QDir(tempDir).removeRecursively();
    if(!QDir().mkpath(tempDir))
    {
        emit errorOccurred(tr("Couldn't create a temporary folder in the server folder"));
        return;
    }

    m_modpack = ModpackState();
    m_modpack.active = true;
    m_modpack.source = curseForge ? QString::fromLatin1(CurseForgeApi::SOURCE_NAME)
                                  : QString::fromLatin1(ModrinthApi::SOURCE_NAME);
    m_modpack.projectId = arg_projectId;
    m_modpack.title = arg_title.isEmpty() ? arg_projectId : arg_title;
    m_modpack.tempDir = tempDir;

    m_resolveQueue.clear();
    m_downloadQueue.clear();
    m_seenProjects.clear();
    m_installActive = true;
    m_installCompleted = 0;
    m_installTotal = 1;
    m_installCurrentName = m_modpack.title;
    emit installStateChanged();

    m_phase = ePhase::MODPACK_RESOLVE;
    qCInfo(NETWORK) << "Resolving modpack" << arg_projectId << "from" << m_modpack.source;

    const FlavorInfo flavorInfo = mp_server->flavorInfo();
    const QString gameVersion = mp_server->versionInfo().version;
    mf_requestResolve(curseForge ? CurseForgeApi::filesUrl(arg_projectId, flavorInfo, gameVersion)
                                 : mf_projectVersionsUrl(arg_projectId),
                      m_modpack.source);
}

void ModManager::setModEnabled(const QString& arg_fileName, bool arg_enabled)
{
    const QString dir = mf_contentDir();
    if(dir.isEmpty() || arg_fileName.isEmpty()) return;

    const QString baseName = ModrinthApi::baseFileName(arg_fileName);
    const bool currentlyEnabled = baseName == arg_fileName;
    if(currentlyEnabled == arg_enabled) return;

    const QDir contentDir(dir);
    const QString newName = arg_enabled ? baseName : arg_fileName + ModrinthApi::DISABLED_SUFFIX;
    if(!QFile::rename(contentDir.absoluteFilePath(arg_fileName), contentDir.absoluteFilePath(newName)))
    {
        emit errorOccurred(arg_enabled ? tr("Couldn't enable %1").arg(baseName)
                                       : tr("Couldn't disable %1").arg(baseName));
        return;
    }

    mp_installedModel->refresh();
    emit modsChanged();
}

void ModManager::deleteMod(const QString& arg_fileName)
{
    const QString dir = mf_contentDir();
    if(dir.isEmpty() || arg_fileName.isEmpty()) return;

    if(!QFile::remove(QDir(dir).absoluteFilePath(arg_fileName)))
    {
        emit errorOccurred(tr("Couldn't delete %1").arg(arg_fileName));
        return;
    }

    mf_removeSidecarEntry(ModrinthApi::baseFileName(arg_fileName));
    mp_installedModel->refresh();
    emit modsChanged();
}

void ModManager::checkForUpdates()
{
    if(m_checkingUpdates) return;

    m_updateQueue.clear();
    const bool curseForgeKey = CurseForgeApi::hasApiKey();
    const int rows = mp_installedModel->totalCount();
    for(int i = 0; i < rows; ++i)
    {
        const QVariantMap mod = mp_installedModel->allModAt(i);
        const QString projectId = mod.value("projectId").toString();

        //Only jars matched to a source can be checked
        if(projectId.isEmpty()) continue;

        UpdateTask task;
        task.fileName = mod.value("fileName").toString();
        task.projectId = projectId;
        task.source = mod.value("source").toString();
        if(mf_isCurseForge(task.source) && !curseForgeKey) continue;

        m_updateQueue.append(task);
    }

    if(m_updateQueue.isEmpty()) return;

    m_checkingUpdates = true;
    emit checkingUpdatesChanged();
    mf_pumpUpdates();
}

void ModManager::updateMod(const QString& arg_fileName)
{
    QVariantMap mod;
    const int rows = mp_installedModel->totalCount();
    for(int i = 0; i < rows; ++i)
    {
        const QVariantMap candidate = mp_installedModel->allModAt(i);
        if(candidate.value("fileName").toString() == arg_fileName)
        {
            mod = candidate;
            break;
        }
    }
    if(mod.isEmpty()) return;

    const QString latestVersionId = mod.value("latestVersionId").toString();
    if(latestVersionId.isEmpty())
    {
        emit errorOccurred(tr("No update available for %1").arg(mod.value("displayName").toString()));
        return;
    }

    if(m_modpack.active)
    {
        emit errorOccurred(tr("Wait for the modpack install to finish"));
        return;
    }

    //Installs the newer version and removes the old file once it lands
    ResolveTask task;
    task.isProject = false;
    task.source = mf_isCurseForge(mod.value("source").toString()) ? QString::fromLatin1(CurseForgeApi::SOURCE_NAME)
                                                                   : QString::fromLatin1(ModrinthApi::SOURCE_NAME);
    task.id = latestVersionId;
    task.projectId = mod.value("projectId").toString();
    task.title = mod.value("displayName").toString();
    task.slug = mod.value("slug").toString();
    task.iconUrl = mod.value("iconUrl").toString();
    task.description = mod.value("description").toString();
    task.author = mod.value("author").toString();
    task.websiteUrl = mod.value("websiteUrl").toString();
    task.replaceFileName = mod.value("fileName").toString();

    //Allows re-resolving a project that is already installed
    m_seenProjects.remove(task.projectId);
    mf_enqueueResolve(task);
}

void ModManager::resolveConflict(const QString& arg_keepFileName,
                                 const QStringList& arg_otherFileNames,
                                 const QString& arg_action)
{
    Q_UNUSED(arg_keepFileName)

    const QString dir = mf_contentDir();
    if(dir.isEmpty()) return;

    const QDir contentDir(dir);
    for(const QString& other : arg_otherFileNames)
    {
        if(arg_action == "delete")
        {
            QFile::remove(contentDir.absoluteFilePath(other));
            mf_removeSidecarEntry(ModrinthApi::baseFileName(other));
        }
        else if(ModrinthApi::baseFileName(other) == other)
        {
            QFile::rename(contentDir.absoluteFilePath(other),
                          contentDir.absoluteFilePath(other + ModrinthApi::DISABLED_SUFFIX));
        }
    }

    mp_installedModel->refresh();
    emit modsChanged();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ModManager::server() const { return mp_server; }
ModBrowserModel* ModManager::browserModel() const { return mp_browserModel; }
InstalledModsModel* ModManager::installedModel() const { return mp_installedModel; }
bool ModManager::installActive() const { return m_installActive; }
bool ModManager::modpackActive() const { return m_modpack.active; }
int ModManager::installCompleted() const { return m_installCompleted; }
int ModManager::installTotal() const { return m_installTotal; }
QString ModManager::installCurrentName() const { return m_installCurrentName; }
bool ModManager::checkingUpdates() const { return m_checkingUpdates; }

void ModManager::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;

    mf_cancelInstall();

    if(mp_updateTicket) mp_updateTicket->cancel();
    m_updateQueue.clear();
    if(m_checkingUpdates)
    {
        m_checkingUpdates = false;
        emit checkingUpdatesChanged();
    }

    ++m_metadataGeneration;
    if(mp_metadataTicket) mp_metadataTicket->cancel();
    mf_resetMetadata(false);
    m_metadataAttemptedFiles.clear();

    mp_server = argp_server;
    m_seenProjects.clear();
    mp_browserModel->setServer(argp_server);
    mp_installedModel->setServer(argp_server);
    emit serverChanged();
}

//---------------------------------------------------------------------------
// Private Functions - Install Pipeline
//---------------------------------------------------------------------------
void ModManager::mf_enqueueResolve(const ResolveTask& arg_task)
{
    //Counters persist for display until the next run starts
    if(!m_installActive)
    {
        m_installActive = true;
        m_installCompleted = 0;
        m_installTotal = 0;
        m_seenProjects.clear();
        emit installStateChanged();
    }

    m_resolveQueue.append(arg_task);
    mf_pump();
}

void ModManager::mf_pump()
{
    //A request or a modpack step is in flight
    if(m_phase != ePhase::IDLE) return;

    if(!m_resolveQueue.isEmpty())
    {
        const ResolveTask task = m_resolveQueue.takeFirst();
        if(task.isProject) mf_beginResolveProject(task);
        else mf_beginResolveVersion(task);
        return;
    }

    if(!m_downloadQueue.isEmpty())
    {
        mf_beginDownload(m_downloadQueue.takeFirst());
        return;
    }

    //Overrides go on top once every pack file has landed
    if(m_modpack.active)
    {
        mf_applyModpackOverrides();
        return;
    }

    mf_finishInstallRun();
}

void ModManager::mf_beginResolveProject(const ResolveTask& arg_task)
{
    const bool replacingExisting = !arg_task.replaceFileName.isEmpty();
    if(m_seenProjects.contains(arg_task.id) || (!replacingExisting && mf_alreadyInstalled(arg_task.id)))
    {
        mf_pump();
        return;
    }

    m_phase = ePhase::RESOLVE_PROJECT;
    m_currentResolve = arg_task;

    if(mf_isCurseForge(arg_task.source))
    {
        qCInfo(NETWORK) << "Resolving CurseForge project" << arg_task.id;
        const FlavorInfo flavorInfo = mp_server ? mp_server->flavorInfo() : FlavorInfo();
        const QString gameVersion = mp_server ? mp_server->versionInfo().version : QString();
        mf_requestResolve(CurseForgeApi::filesUrl(arg_task.id, flavorInfo, gameVersion), arg_task.source);
        return;
    }

    qCInfo(NETWORK) << "Resolving Modrinth project" << arg_task.id;
    mf_requestResolve(mf_projectVersionsUrl(arg_task.id), arg_task.source);
}

void ModManager::mf_beginResolveVersion(const ResolveTask& arg_task)
{
    m_phase = ePhase::RESOLVE_VERSION;
    m_currentResolve = arg_task;

    if(mf_isCurseForge(arg_task.source))
    {
        qCInfo(NETWORK) << "Resolving CurseForge file" << arg_task.id << "of" << arg_task.projectId;
        mf_requestResolve(CurseForgeApi::url("/v1/mods/" + QString::fromUtf8(QUrl::toPercentEncoding(arg_task.projectId))
                                             + "/files/" + QString::fromUtf8(QUrl::toPercentEncoding(arg_task.id))),
                          arg_task.source);
        return;
    }

    qCInfo(NETWORK) << "Resolving Modrinth version" << arg_task.id;
    mf_requestResolve(ModrinthApi::url("/version/" + QString::fromUtf8(QUrl::toPercentEncoding(arg_task.id))),
                      arg_task.source);
}

void ModManager::mf_requestResolve(const QString& arg_url, const QString& arg_source)
{
    mf_watchResolveTicket(mf_isCurseForge(arg_source) ? CurseForgeApi::get(arg_url)
                                                      : NetworkAccessManager::instance().fetchData(arg_url));
}

void ModManager::mf_watchResolveTicket(NetworkTicket* argp_ticket)
{
    const int generation = m_installGeneration;
    mp_installTicket = argp_ticket;

    QObject::connect(argp_ticket, &NetworkTicket::done, this, [this, generation](const QByteArray& arg_data)
    {
        if(generation == m_installGeneration) mf_onResolveReply(arg_data);
    });

    QObject::connect(argp_ticket, &NetworkTicket::failed, this, [this, generation](const QString& arg_error)
    {
        if(generation == m_installGeneration) mf_onInstallError(arg_error);
    });
}

void ModManager::mf_beginDownload(const DownloadTask& arg_task)
{
    //Pack files carry their own target; everything else lands in mods/plugins
    QString savePath = arg_task.destPath;
    if(savePath.isEmpty())
    {
        const QString dir = mf_contentDir();
        if(dir.isEmpty() || !QDir().mkpath(dir))
        {
            emit errorOccurred(tr("No content folder available for this server"));
            mf_pump();
            return;
        }
        savePath = QDir(dir).absoluteFilePath(arg_task.fileName);
    }
    else if(!QDir().mkpath(QFileInfo(savePath).absolutePath()))
    {
        m_phase = ePhase::DOWNLOAD;
        m_currentDownload = arg_task;
        mf_onInstallError(tr("Couldn't create the folder for %1").arg(arg_task.fileName));
        return;
    }

    m_phase = ePhase::DOWNLOAD;
    m_currentDownload = arg_task;
    m_installCurrentName = arg_task.name.isEmpty() ? arg_task.fileName : arg_task.name;
    emit installStateChanged();

    //Downloads land beside the final name and are only moved in once verified
    const QString partialPath = savePath + ".part";
    qCInfo(NETWORK) << "Downloading" << arg_task.fileName << "to" << savePath;

    //Modrinth publishes SHA-512, CurseForge SHA-1
    const bool useSha1 = arg_task.sha512.isEmpty() && !arg_task.sha1.isEmpty();
    const QByteArray expected = (useSha1 ? arg_task.sha1 : arg_task.sha512).toLatin1();

    const int generation = m_installGeneration;
    HashingFile* p_file = new HashingFile(partialPath, useSha1 ? QCryptographicHash::Sha1 : QCryptographicHash::Sha512);
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(arg_task.url, p_file);
    p_file->setParent(p_ticket);
    mp_installTicket = p_ticket;

    //Partial files are cleaned up even if this manager is gone
    QObject::connect(p_ticket, &NetworkTicket::failed, p_ticket, [partialPath]()
    {
        QFile::remove(partialPath);
    });
    QObject::connect(p_ticket, &NetworkTicket::cancelled, p_ticket, [partialPath]()
    {
        QFile::remove(partialPath);
    });

    QObject::connect(p_ticket, &NetworkTicket::written, this,
                     [this, generation, p_file, partialPath, savePath, expected]()
    {
        if(generation != m_installGeneration)
        {
            QFile::remove(partialPath);
            return;
        }

        //Hashes are compared case-insensitively since APIs differ
        if(!expected.isEmpty() && p_file->hexDigest().compare(expected, Qt::CaseInsensitive) != 0)
        {
            QFile::remove(partialPath);
            mf_onInstallError(tr("%1 failed its integrity check").arg(m_currentDownload.fileName));
            return;
        }

        QFile::remove(savePath);
        if(!QFile::rename(partialPath, savePath))
        {
            QFile::remove(partialPath);
            mf_onInstallError(tr("Couldn't move %1 into place").arg(m_currentDownload.fileName));
            return;
        }

        mf_onDownloadWritten();
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, generation](const QString& arg_error)
    {
        if(generation == m_installGeneration) mf_onInstallError(arg_error);
    });
}

void ModManager::mf_onResolveReply(const QByteArray& arg_data)
{
    const ePhase phase = m_phase;
    m_phase = ePhase::IDLE;

    //Modpack steps continue their own pipeline
    if(phase == ePhase::MODPACK_RESOLVE)
    {
        mf_onModpackVersionReply(arg_data);
        return;
    }
    if(phase == ePhase::MODPACK_RESOLVE_FILES)
    {
        mf_onModpackFilesReply(arg_data);
        return;
    }
    if(phase == ePhase::MODPACK_BLOCKED_LOOKUP)
    {
        mf_onModpackBlockedReply(arg_data);
        return;
    }

    const QString displayName = m_currentResolve.title.isEmpty() ? m_currentResolve.id : m_currentResolve.title;

    if(mf_isCurseForge(m_currentResolve.source))
    {
        bool ok = false;
        const QJsonValue data = CurseForgeApi::data(arg_data, &ok);
        if(!ok)
        {
            emit errorOccurred(tr("Couldn't read files for %1").arg(displayName));
            mf_pump();
            return;
        }

        const QJsonObject file = phase == ePhase::RESOLVE_PROJECT ? CurseForgeApi::newestFile(data.toArray())
                                                                  : data.toObject();
        if(file.isEmpty())
        {
            emit errorOccurred(tr("No compatible version of %1").arg(displayName));
            mf_pump();
            return;
        }

        mf_handleCurseForgeFile(file, m_currentResolve);
        mf_pump();
        return;
    }

    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);

    if(phase == ePhase::RESOLVE_PROJECT)
    {
        if(jsonError.error != QJsonParseError::NoError || !doc.isArray())
        {
            emit errorOccurred(tr("Couldn't read versions for %1").arg(m_currentResolve.id));
            mf_pump();
            return;
        }

        QJsonObject best;
        if(mf_pickVersionFromArray(doc.array(), &best).isEmpty())
        {
            emit errorOccurred(tr("No compatible version of %1").arg(displayName));
            mf_pump();
            return;
        }

        mf_handleVersionObject(best, m_currentResolve);
    }
    else if(phase == ePhase::RESOLVE_VERSION)
    {
        if(jsonError.error != QJsonParseError::NoError || !doc.isObject())
        {
            emit errorOccurred(tr("Couldn't read version %1").arg(m_currentResolve.id));
            mf_pump();
            return;
        }

        mf_handleVersionObject(doc.object(), m_currentResolve);
    }

    mf_pump();
}

void ModManager::mf_onDownloadWritten()
{
    m_phase = ePhase::IDLE;

    if(m_currentDownload.isPackArchive)
    {
        m_installCompleted += 1;
        emit installStateChanged();
        mf_startModpackExtract();
        return;
    }

    //Only files in the content folder are tracked, and only with a project
    const QString contentDir = mf_contentDir();
    const bool inContentDir = m_currentDownload.destPath.isEmpty()
                              || (!contentDir.isEmpty()
                                  && QDir::cleanPath(QFileInfo(m_currentDownload.destPath).absolutePath())
                                         == QDir::cleanPath(contentDir));
    if(inContentDir && !m_currentDownload.projectId.isEmpty()) mf_writeSidecarEntry(m_currentDownload);

    const QString replaceFileName = m_currentDownload.replaceFileName;
    if(!replaceFileName.isEmpty() && replaceFileName != m_currentDownload.fileName)
    {
        const QString replaceBase = ModrinthApi::baseFileName(replaceFileName);
        QFile::remove(QDir(contentDir).absoluteFilePath(replaceFileName));
        if(replaceBase != m_currentDownload.fileName) mf_removeSidecarEntry(replaceBase);
    }

    m_installCompleted += 1;
    mp_installedModel->refresh();
    emit modsChanged();
    emit installStateChanged();
    mf_pump();
}

void ModManager::mf_onInstallError(const QString& arg_error)
{
    const ePhase phase = m_phase;
    m_phase = ePhase::IDLE;

    //Without the pack itself nothing else can follow
    if(phase == ePhase::MODPACK_RESOLVE || phase == ePhase::MODPACK_RESOLVE_FILES
       || (phase == ePhase::DOWNLOAD && m_currentDownload.isPackArchive))
    {
        mf_failModpack(arg_error);
        return;
    }

    //Names for blocked files are a nicety; keep going without them
    if(phase == ePhase::MODPACK_BLOCKED_LOOKUP)
    {
        qCWarning(NETWORK) << "Couldn't look up blocked CurseForge mods:" << arg_error;
        mf_pump();
        return;
    }

    //A failed download still counts as done so the queue doesn't stall
    if(phase == ePhase::DOWNLOAD)
    {
        m_installCompleted += 1;
        emit installStateChanged();
    }

    emit errorOccurred(tr("Install failed: %1").arg(arg_error));
    mf_pump();
}

void ModManager::mf_handleVersionObject(const QJsonObject& arg_version, const ResolveTask& arg_context)
{
    const QString projectId = arg_version.value("project_id").toString();
    if(projectId.isEmpty()) return;

    const bool replacingExisting = !arg_context.replaceFileName.isEmpty();
    if(m_seenProjects.contains(projectId) || (!replacingExisting && mf_alreadyInstalled(projectId))) return;
    m_seenProjects.insert(projectId);

    //Prefer the primary file, otherwise the first one
    const QJsonArray files = arg_version.value("files").toArray();
    if(files.isEmpty())
    {
        emit errorOccurred(tr("Version has no downloadable files"));
        return;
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

    DownloadTask task;
    task.source = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
    task.projectId = projectId;
    task.versionId = arg_version.value("id").toString();

    //Path components are stripped so a crafted response can't write outside
    //the content folder
    task.fileName = QFileInfo(chosen.value("filename").toString()).fileName();
    task.url = chosen.value("url").toString();
    task.sha512 = chosen.value("hashes").toObject().value("sha512").toString();
    task.sha1 = chosen.value("hashes").toObject().value("sha1").toString();
    task.version = arg_version.value("version_number").toString();
    task.name = arg_context.title;
    task.slug = arg_context.slug;
    task.iconUrl = arg_context.iconUrl;
    task.description = arg_context.description;
    task.author = arg_context.author;
    task.websiteUrl = arg_context.websiteUrl;
    task.replaceFileName = arg_context.replaceFileName;

    if(task.fileName.isEmpty() || task.url.isEmpty())
    {
        emit errorOccurred(tr("Version file is missing a download URL"));
        return;
    }

    m_downloadQueue.append(task);
    m_installTotal += 1;
    emit installStateChanged();

    //Required dependencies dedupe through m_seenProjects once resolved
    const QJsonArray dependencies = arg_version.value("dependencies").toArray();
    for(const QJsonValue& value : dependencies)
    {
        const QJsonObject dependency = value.toObject();
        if(dependency.value("dependency_type").toString() != "required") continue;

        const QString dependencyVersionId = dependency.value("version_id").toString();
        const QString dependencyProjectId = dependency.value("project_id").toString();

        ResolveTask dependencyTask;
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
        m_resolveQueue.append(dependencyTask);
    }
}

void ModManager::mf_handleCurseForgeFile(const QJsonObject& arg_file, const ResolveTask& arg_context)
{
    QString projectId = CurseForgeApi::idString(arg_file.value("modId"));
    if(projectId.isEmpty()) projectId = arg_context.projectId.isEmpty() ? arg_context.id : arg_context.projectId;
    if(projectId.isEmpty()) return;

    const bool replacingExisting = !arg_context.replaceFileName.isEmpty();
    if(m_seenProjects.contains(projectId) || (!replacingExisting && mf_alreadyInstalled(projectId))) return;
    m_seenProjects.insert(projectId);

    DownloadTask task;
    task.source = QString::fromLatin1(CurseForgeApi::SOURCE_NAME);
    task.projectId = projectId;
    task.versionId = CurseForgeApi::idString(arg_file.value("id"));

    //Path components are stripped so a crafted response can't write outside
    //the content folder
    task.fileName = QFileInfo(arg_file.value("fileName").toString()).fileName();
    task.url = arg_file.value("downloadUrl").toString();
    task.sha1 = CurseForgeApi::sha1(arg_file);
    task.version = arg_file.value("displayName").toString();
    task.name = arg_context.title;
    task.slug = arg_context.slug;
    task.iconUrl = arg_context.iconUrl;
    task.description = arg_context.description;
    task.author = arg_context.author;
    task.websiteUrl = arg_context.websiteUrl;
    task.replaceFileName = arg_context.replaceFileName;

    const QString displayName = !task.name.isEmpty() ? task.name
                              : !task.fileName.isEmpty() ? task.fileName
                              : projectId;

    //Authors can forbid third-party downloads, leaving no URL
    if(task.url.isEmpty())
    {
        emit errorOccurred(tr("%1 must be downloaded from CurseForge").arg(displayName));
        return;
    }

    if(task.fileName.isEmpty())
    {
        emit errorOccurred(tr("Version file is missing a name"));
        return;
    }

    m_downloadQueue.append(task);
    m_installTotal += 1;
    emit installStateChanged();

    //Required dependencies dedupe through m_seenProjects once resolved
    for(const QJsonValue& value : arg_file.value("dependencies").toArray())
    {
        const QJsonObject dependency = value.toObject();
        if(dependency.value("relationType").toInt() != CurseForgeApi::RELATION_REQUIRED) continue;

        const QString dependencyId = CurseForgeApi::idString(dependency.value("modId"));
        if(dependencyId.isEmpty()) continue;

        ResolveTask dependencyTask;
        dependencyTask.isProject = true;
        dependencyTask.source = QString::fromLatin1(CurseForgeApi::SOURCE_NAME);
        dependencyTask.id = dependencyId;
        dependencyTask.projectId = dependencyId;
        m_resolveQueue.append(dependencyTask);
    }
}

void ModManager::mf_finishInstallRun()
{
    if(!m_installActive) return;

    const bool wasModpack = m_modpack.active;
    const QString title = m_modpack.title;
    const QVariantList blocked = m_modpack.blocked;
    m_modpack = ModpackState();

    m_installActive = false;
    m_installCurrentName.clear();
    emit installStateChanged();

    if(wasModpack) emit modpackInstalled(title, blocked);
    else emit installFinished();
}

void ModManager::mf_cancelInstall()
{
    ++m_installGeneration;
    if(mp_installTicket) mp_installTicket->cancel();

    //A running extract or merge removes the folder itself when it ends
    if(m_modpack.active && m_phase != ePhase::MODPACK_EXTRACT && m_phase != ePhase::MODPACK_APPLY)
        QDir(m_modpack.tempDir).removeRecursively();
    m_modpack = ModpackState();

    m_phase = ePhase::IDLE;
    m_resolveQueue.clear();
    m_downloadQueue.clear();

    if(m_installActive)
    {
        m_installActive = false;
        m_installCurrentName.clear();
        emit installStateChanged();
    }
}

//---------------------------------------------------------------------------
// Private Functions - Modpack Pipeline
//---------------------------------------------------------------------------
void ModManager::mf_onModpackVersionReply(const QByteArray& arg_data)
{
    DownloadTask task;
    task.isPackArchive = true;
    task.source = m_modpack.source;
    task.name = m_modpack.title;
    task.destPath = QDir(m_modpack.tempDir).absoluteFilePath("pack.zip");

    const QString noVersion = tr("No version matches this server's Minecraft version and loader");

    if(mf_isCurseForge(m_modpack.source))
    {
        bool ok = false;
        const QJsonArray files = CurseForgeApi::data(arg_data, &ok).toArray();
        const QJsonObject file = ok ? CurseForgeApi::newestFile(files) : QJsonObject();
        if(file.isEmpty())
        {
            mf_failModpack(ok ? noVersion : tr("Couldn't read the modpack's versions"));
            return;
        }

        task.fileName = QFileInfo(file.value("fileName").toString()).fileName();
        task.url = file.value("downloadUrl").toString();
        task.sha1 = CurseForgeApi::sha1(file);
        if(task.url.isEmpty())
        {
            mf_failModpack(tr("The author requires downloading from CurseForge"));
            return;
        }
    }
    else
    {
        QJsonParseError jsonError;
        const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
        if(jsonError.error != QJsonParseError::NoError || !doc.isArray())
        {
            mf_failModpack(tr("Couldn't read the modpack's versions"));
            return;
        }

        QJsonObject best;
        if(mf_pickVersionFromArray(doc.array(), &best).isEmpty())
        {
            mf_failModpack(noVersion);
            return;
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
            mf_failModpack(tr("The modpack version has no .mrpack file"));
            return;
        }

        task.fileName = QFileInfo(chosen.value("filename").toString()).fileName();
        task.url = chosen.value("url").toString();
        task.sha512 = chosen.value("hashes").toObject().value("sha512").toString();
        task.sha1 = chosen.value("hashes").toObject().value("sha1").toString();
    }

    if(task.url.isEmpty())
    {
        mf_failModpack(tr("The modpack file is missing a download URL"));
        return;
    }

    m_downloadQueue.append(task);
    mf_pump();
}

void ModManager::mf_startModpackExtract()
{
    m_phase = ePhase::MODPACK_EXTRACT;
    m_installCurrentName = tr("Extracting %1").arg(m_modpack.title);
    emit installStateChanged();

    const QString archivePath = m_currentDownload.destPath;
    const QString extractDir = QDir(m_modpack.tempDir).absoluteFilePath("extract");
    const QString tempDir = m_modpack.tempDir;
    const int generation = m_installGeneration;

    //Archives can be large, so they're unpacked off the UI thread
    auto p_error = std::make_shared<QString>();
    QThread* p_worker = QThread::create([archivePath, extractDir, p_error]()
    {
        ZipArchive archive(archivePath);
        QString error;
        if(!archive.open(&error) || !archive.extractAll(extractDir, &error))
            *p_error = error.isEmpty() ? QObject::tr("Couldn't read the modpack archive") : error;
    });

    ++m_modpackWorkers;
    QObject::connect(p_worker, &QThread::finished, this, [this, generation, tempDir, p_error]()
    {
        --m_modpackWorkers;
        if(generation != m_installGeneration)
        {
            QDir(tempDir).removeRecursively();
            return;
        }

        m_phase = ePhase::IDLE;
        if(!p_error->isEmpty())
        {
            mf_failModpack(*p_error);
            return;
        }
        mf_onModpackExtracted();
    });
    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    p_worker->start();
}

void ModManager::mf_onModpackExtracted()
{
    if(!mp_server)
    {
        mf_failModpack(tr("The server is no longer available"));
        return;
    }

    const QDir extractDir(QDir(m_modpack.tempDir).absoluteFilePath("extract"));
    const auto readJson = [](const QString& arg_path) -> QJsonObject
    {
        QFile file(arg_path);
        if(!file.open(QIODevice::ReadOnly)) return {};
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        return doc.isObject() ? doc.object() : QJsonObject();
    };

    //The archive's manifest decides the format, whatever the source
    const QString indexPath = extractDir.absoluteFilePath("modrinth.index.json");
    const QString manifestPath = extractDir.absoluteFilePath("manifest.json");
    bool queued = false;
    if(QFileInfo::exists(indexPath)) queued = mf_queueModrinthPackFiles(readJson(indexPath));
    else if(QFileInfo::exists(manifestPath)) queued = mf_queueCurseForgePackFiles(readJson(manifestPath));
    else
    {
        mf_failModpack(tr("The archive has no modpack manifest"));
        return;
    }

    //Failures were reported; a pending file lookup resumes the pump itself
    if(queued && m_phase == ePhase::IDLE) mf_pump();
}

bool ModManager::mf_queueModrinthPackFiles(const QJsonObject& arg_index)
{
    if(arg_index.isEmpty())
    {
        mf_failModpack(tr("The modpack manifest is unreadable"));
        return false;
    }

    //Never change the server; only matching packs are installed
    const QJsonObject dependencies = arg_index.value("dependencies").toObject();
    const QString packVersion = dependencies.value("minecraft").toString();
    const QString serverVersion = mp_server->versionInfo().version;
    if(!packVersion.isEmpty() && packVersion != serverVersion)
    {
        mf_failModpack(tr("It's for Minecraft %1, but the server runs %2").arg(packVersion, serverVersion));
        return false;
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

    const QString serverFlavor = mp_server->flavorInfo().flavorString();
    if(!packLoader.isEmpty() && packLoader.toLower() != mf_serverLoaderName())
    {
        mf_failModpack(tr("It needs %1, but the server runs %2").arg(packLoader, serverFlavor));
        return false;
    }

    const QString serverDir = mp_server->serverDir().absolutePath();
    QList<DownloadTask> tasks;
    for(const QJsonValue& value : arg_index.value("files").toArray())
    {
        const QJsonObject file = value.toObject();

        //Client-only files are left out of a server
        if(file.value("env").toObject().value("server").toString() == "unsupported") continue;

        const QString path = file.value("path").toString();
        const QString target = ZipArchive::safeJoin(serverDir, path);
        if(target.isEmpty())
        {
            mf_failModpack(tr("It contains an unsafe path: %1").arg(path));
            return false;
        }
        if(mf_isProtectedPath(path)) continue;

        QString url;
        for(const QJsonValue& download : file.value("downloads").toArray())
        {
            const QString candidate = download.toString();
            if(candidate.startsWith("https://") || candidate.startsWith("http://"))
            {
                url = candidate;
                break;
            }
        }

        DownloadTask task;
        task.source = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
        task.fileName = QFileInfo(target).fileName();
        task.name = task.fileName;
        task.url = url;
        task.destPath = target;
        task.sha512 = file.value("hashes").toObject().value("sha512").toString();
        task.sha1 = file.value("hashes").toObject().value("sha1").toString();

        //Every pack file must be verifiable
        if(task.url.isEmpty() || (task.sha512.isEmpty() && task.sha1.isEmpty()))
        {
            emit errorOccurred(tr("Skipped %1: no verifiable download").arg(path));
            continue;
        }

        tasks.append(task);
    }

    m_downloadQueue.append(tasks);
    m_modpack.overrideDirs = {QStringLiteral("overrides"), QStringLiteral("server-overrides")};
    m_installTotal += tasks.size();
    emit installStateChanged();
    return true;
}

bool ModManager::mf_queueCurseForgePackFiles(const QJsonObject& arg_manifest)
{
    if(arg_manifest.isEmpty())
    {
        mf_failModpack(tr("The modpack manifest is unreadable"));
        return false;
    }

    //Never change the server; only matching packs are installed
    const QJsonObject minecraft = arg_manifest.value("minecraft").toObject();
    const QString packVersion = minecraft.value("version").toString();
    const QString serverVersion = mp_server->versionInfo().version;
    if(!packVersion.isEmpty() && packVersion != serverVersion)
    {
        mf_failModpack(tr("It's for Minecraft %1, but the server runs %2").arg(packVersion, serverVersion));
        return false;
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
    if(!packLoader.isEmpty() && packLoader != mf_serverLoaderName())
    {
        mf_failModpack(tr("It needs %1, but the server runs %2").arg(packLoaderId, mp_server->flavorInfo().flavorString()));
        return false;
    }

    const QString overrides = arg_manifest.value("overrides").toString(QStringLiteral("overrides"));
    if(!ZipArchive::isSafeRelativePath(overrides))
    {
        mf_failModpack(tr("It contains an unsafe path: %1").arg(overrides));
        return false;
    }
    m_modpack.overrideDirs = {overrides};

    QJsonArray fileIds;
    for(const QJsonValue& value : arg_manifest.value("files").toArray())
    {
        const QJsonObject file = value.toObject();
        if(!file.value("required").toBool(true)) continue;

        const QJsonValue fileId = file.value("fileID");
        if(fileId.isDouble()) fileIds.append(fileId);
    }

    if(fileIds.isEmpty()) return true;

    if(!CurseForgeApi::hasApiKey())
    {
        mf_failModpack(tr("Add a CurseForge API key in Settings"));
        return false;
    }

    //One batch lookup resolves every file's download link and hash
    m_phase = ePhase::MODPACK_RESOLVE_FILES;
    QJsonObject body;
    body["fileIds"] = fileIds;
    qCInfo(NETWORK) << "Resolving" << fileIds.size() << "CurseForge modpack files";
    mf_watchResolveTicket(CurseForgeApi::postJson(CurseForgeApi::url("/v1/mods/files"), body));
    return true;
}

void ModManager::mf_onModpackFilesReply(const QByteArray& arg_data)
{
    bool ok = false;
    const QJsonArray files = CurseForgeApi::data(arg_data, &ok).toArray();
    if(!ok || !mp_server)
    {
        mf_failModpack(tr("Couldn't read the modpack's file list"));
        return;
    }

    //Server packs only need mods; resource packs and shaders are skipped
    const QDir modsDir(mp_server->serverDir().absoluteFilePath("mods"));
    QJsonArray blockedIds;
    QSet<QString> seenFiles;
    int queued = 0;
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

        const QString url = file.value("downloadUrl").toString();
        if(url.isEmpty())
        {
            QVariantMap entry;
            entry["name"] = file.value("displayName").toString(fileName);
            entry["modId"] = modId;
            entry["url"] = CurseForgeApi::fallbackProjectUrl(modId);
            m_modpack.blocked.append(entry);
            if(!modId.isEmpty()) blockedIds.append(file.value("modId"));
            continue;
        }

        DownloadTask task;
        task.source = QString::fromLatin1(CurseForgeApi::SOURCE_NAME);
        task.projectId = modId;
        task.versionId = fileId;
        task.fileName = fileName;
        task.name = fileName;
        task.version = file.value("displayName").toString();
        task.url = url;
        task.sha1 = CurseForgeApi::sha1(file);
        task.destPath = modsDir.absoluteFilePath(fileName);
        m_downloadQueue.append(task);
        ++queued;
    }

    m_installTotal += queued;
    emit installStateChanged();

    //Proper names and pages for files that must be downloaded by hand
    if(!blockedIds.isEmpty())
    {
        m_phase = ePhase::MODPACK_BLOCKED_LOOKUP;
        QJsonObject body;
        body["modIds"] = blockedIds;
        mf_watchResolveTicket(CurseForgeApi::postJson(CurseForgeApi::url("/v1/mods"), body));
        return;
    }

    mf_pump();
}

void ModManager::mf_onModpackBlockedReply(const QByteArray& arg_data)
{
    bool ok = false;
    const QJsonArray mods = CurseForgeApi::data(arg_data, &ok).toArray();
    if(ok)
    {
        QHash<QString, QJsonObject> byId;
        for(const QJsonValue& value : mods)
        {
            const QJsonObject mod = value.toObject();
            byId.insert(CurseForgeApi::idString(mod.value("id")), mod);
        }

        for(int i = 0; i < m_modpack.blocked.size(); ++i)
        {
            QVariantMap entry = m_modpack.blocked.at(i).toMap();
            const QJsonObject mod = byId.value(entry.value("modId").toString());
            if(mod.isEmpty()) continue;

            entry["name"] = mod.value("name").toString(entry.value("name").toString());
            entry["url"] = CurseForgeApi::projectUrl(mod);
            m_modpack.blocked[i] = entry;
        }
    }

    mf_pump();
}

void ModManager::mf_applyModpackOverrides()
{
    if(!mp_server)
    {
        mf_failModpack(tr("The server is no longer available"));
        return;
    }

    m_phase = ePhase::MODPACK_APPLY;
    m_installCurrentName = tr("Applying %1 configs").arg(m_modpack.title);
    emit installStateChanged();

    const QString extractDir = QDir(m_modpack.tempDir).absoluteFilePath("extract");
    const QString serverDir = mp_server->serverDir().absolutePath();
    const QString tempDir = m_modpack.tempDir;
    const QStringList overrideDirs = m_modpack.overrideDirs;
    const int generation = m_installGeneration;

    //overrides/ then server-overrides/, then the scratch folder goes
    auto p_error = std::make_shared<QString>();
    QThread* p_worker = QThread::create([extractDir, serverDir, tempDir, overrideDirs, p_error]()
    {
        for(const QString& dirName : overrideDirs)
        {
            const QString sourceDir = ZipArchive::safeJoin(extractDir, dirName);
            if(sourceDir.isEmpty() || !QFileInfo(sourceDir).isDir()) continue;

            QString error;
            if(!mf_mergeDirectory(sourceDir, serverDir, &error) && p_error->isEmpty()) *p_error = error;
        }
        QDir(tempDir).removeRecursively();
    });

    ++m_modpackWorkers;
    QObject::connect(p_worker, &QThread::finished, this, [this, generation, p_error]()
    {
        --m_modpackWorkers;
        if(generation != m_installGeneration) return;

        m_phase = ePhase::IDLE;
        if(!p_error->isEmpty()) emit errorOccurred(tr("Some modpack files couldn't be copied: %1").arg(*p_error));

        mp_installedModel->refresh();
        emit modsChanged();
        mf_finishInstallRun();
    });
    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    p_worker->start();
}

void ModManager::mf_failModpack(const QString& arg_message)
{
    const QString title = m_modpack.title;

    //Callers run on the UI thread with no worker holding the folder
    if(m_modpack.active && m_phase != ePhase::MODPACK_EXTRACT && m_phase != ePhase::MODPACK_APPLY)
        QDir(m_modpack.tempDir).removeRecursively();

    m_modpack = ModpackState();
    m_phase = ePhase::IDLE;
    m_resolveQueue.clear();
    m_downloadQueue.clear();

    //Zero completed keeps the progress card from showing a finished state
    m_installActive = false;
    m_installCompleted = 0;
    m_installCurrentName.clear();
    emit installStateChanged();

    emit errorOccurred(tr("Couldn't install %1: %2").arg(title, arg_message));
}

QString ModManager::mf_serverLoaderName() const
{
    if(!mp_server) return {};

    switch(mp_server->flavorInfo().flavor)
    {
        case FlavorInfo::FABRIC: return QStringLiteral("fabric");
        case FlavorInfo::FORGE: return QStringLiteral("forge");
        case FlavorInfo::NEOFORGE: return QStringLiteral("neoforge");
        default: return {};
    }
}

bool ModManager::mf_serverBusy() const
{
    if(!mp_server) return false;

    switch(mp_server->status())
    {
        case Server::STARTING:
        case Server::RUNNING:
        case Server::STOPPING:
        case Server::GENERATING:
            return true;
        default:
            return false;
    }
}

bool ModManager::mf_isProtectedPath(const QString& arg_relativePath)
{
    QString path = QDir::cleanPath(arg_relativePath);
    path.replace('\\', '/');
    while(path.startsWith("./")) path.remove(0, 2);

    return path.compare("metadata.json", Qt::CaseInsensitive) == 0
           || path.startsWith(QStringLiteral(MODPACK_TEMP_DIR) + '/', Qt::CaseInsensitive)
           || QFileInfo(path).fileName().compare(QString::fromLatin1(ModrinthApi::SIDECAR_NAME), Qt::CaseInsensitive) == 0;
}

//---------------------------------------------------------------------------
// Private Functions - Update Pipeline
//---------------------------------------------------------------------------
void ModManager::mf_pumpUpdates()
{
    if(m_updateQueue.isEmpty())
    {
        mf_finishUpdates();
        return;
    }

    m_currentUpdate = m_updateQueue.takeFirst();

    //CurseForge's newest file for the server's game version and loader
    NetworkTicket* p_ticket = nullptr;
    if(mf_isCurseForge(m_currentUpdate.source))
    {
        const FlavorInfo flavorInfo = mp_server ? mp_server->flavorInfo() : FlavorInfo();
        const QString gameVersion = mp_server ? mp_server->versionInfo().version : QString();
        p_ticket = CurseForgeApi::get(CurseForgeApi::filesUrl(m_currentUpdate.projectId, flavorInfo, gameVersion));
    }
    else p_ticket = NetworkAccessManager::instance().fetchData(mf_projectVersionsUrl(m_currentUpdate.projectId));
    mp_updateTicket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, &ModManager::mf_onUpdateReply);
    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this](const QString& arg_error)
    {
        qCWarning(NETWORK) << "Update check failed for" << m_currentUpdate.projectId << ":" << arg_error;
        mf_pumpUpdates();
    });
}

void ModManager::mf_onUpdateReply(const QByteArray& arg_data)
{
    //Compared against the version recorded for the file on disk
    const QString baseName = ModrinthApi::baseFileName(m_currentUpdate.fileName);
    const QString installedVersionId = ModrinthApi::readSidecar(mf_contentDir()).value(baseName).toObject()
                                                                                .value("versionId").toString();

    if(mf_isCurseForge(m_currentUpdate.source))
    {
        bool ok = false;
        const QJsonObject newest = CurseForgeApi::newestFile(CurseForgeApi::data(arg_data, &ok).toArray());
        const QString latestId = CurseForgeApi::idString(newest.value("id"));
        if(ok && !latestId.isEmpty())
        {
            const bool hasUpdate = !installedVersionId.isEmpty() && installedVersionId != latestId;
            mp_installedModel->setUpdateInfo(m_currentUpdate.fileName, latestId,
                                             newest.value("displayName").toString(), hasUpdate);
        }

        mf_pumpUpdates();
        return;
    }

    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
    if(jsonError.error == QJsonParseError::NoError && doc.isArray())
    {
        QJsonObject best;
        const QString latestId = mf_pickVersionFromArray(doc.array(), &best);
        if(!latestId.isEmpty())
        {
            const bool hasUpdate = !installedVersionId.isEmpty() && installedVersionId != latestId;
            mp_installedModel->setUpdateInfo(m_currentUpdate.fileName, latestId,
                                             best.value("version_number").toString(), hasUpdate);
        }
    }

    mf_pumpUpdates();
}

void ModManager::mf_finishUpdates()
{
    if(!m_checkingUpdates) return;

    m_checkingUpdates = false;
    emit checkingUpdatesChanged();
}

//---------------------------------------------------------------------------
// Private Functions - Metadata Pipeline
//---------------------------------------------------------------------------
void ModManager::mf_scheduleMetadataEnrichment()
{
    if(m_metadataBusy || m_metadataScheduled || !mp_server) return;

    m_metadataScheduled = true;
    QTimer::singleShot(0, this, [this]()
    {
        m_metadataScheduled = false;
        mf_startMetadataEnrichment();
    });
}

void ModManager::mf_startMetadataEnrichment()
{
    if(m_metadataBusy || !mp_server) return;

    QList<MetadataCandidate> candidates;
    const int rows = mp_installedModel->totalCount();
    for(int i = 0; i < rows; ++i)
    {
        const QVariantMap mod = mp_installedModel->allModAt(i);

        //CurseForge installs keep their own metadata
        if(mf_isCurseForge(mod.value("source").toString())) continue;

        const bool incomplete = mod.value("projectId").toString().isEmpty()
                                || mod.value("slug").toString().isEmpty()
                                || mod.value("iconUrl").toString().isEmpty()
                                || mod.value("description").toString().isEmpty();
        if(!incomplete) continue;

        const QString baseName = mod.value("baseFileName").toString();
        const QFileInfo info(mod.value("filePath").toString());
        if(baseName.isEmpty() || !info.isFile()) continue;

        //Each file version is only looked up once per session
        const QString attemptKey = QStringLiteral("%1|%2|%3|%4")
                                       .arg(info.absoluteFilePath(),
                                            QString::number(info.size()),
                                            QString::number(info.lastModified().toMSecsSinceEpoch()),
                                            baseName);
        if(m_metadataAttemptedFiles.contains(attemptKey)) continue;

        MetadataCandidate candidate;
        candidate.baseFileName = baseName;
        candidate.filePath = info.absoluteFilePath();
        candidate.attemptKey = attemptKey;
        candidates.append(candidate);
        m_metadataAttemptedFiles.insert(attemptKey);
        m_metadataRunAttemptKeys.insert(attemptKey);
    }

    if(candidates.isEmpty()) return;

    m_metadataBusy = true;
    const int generation = ++m_metadataGeneration;

    //Jars are hashed off the UI thread; finished is delivered back to this
    //thread and dropped if the manager is gone
    auto p_hashed = std::make_shared<QList<MetadataCandidate>>();
    QThread* p_worker = QThread::create([candidates, p_hashed]()
    {
        for(MetadataCandidate candidate : candidates)
        {
            QFile file(candidate.filePath);
            if(!file.open(QIODevice::ReadOnly)) continue;

            QCryptographicHash hasher(QCryptographicHash::Sha1);
            if(!hasher.addData(&file)) continue;

            candidate.sha1 = QString::fromLatin1(hasher.result().toHex());
            if(!candidate.sha1.isEmpty()) p_hashed->append(candidate);
        }
    });

    QObject::connect(p_worker, &QThread::finished, this, [this, p_hashed, generation]()
    {
        mf_beginMetadataFileLookup(*p_hashed, generation);
    });
    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    p_worker->start();
}

void ModManager::mf_beginMetadataFileLookup(const QList<MetadataCandidate>& arg_candidates, int arg_generation)
{
    if(arg_generation != m_metadataGeneration) return;

    if(arg_candidates.isEmpty())
    {
        mf_resetMetadata(false);
        return;
    }

    m_metadataCandidates.clear();
    m_metadataHashQueue.clear();
    m_metadataVersionsByFile.clear();
    m_metadataProjects.clear();
    m_metadataProjectQueue.clear();
    m_metadataFailures = 0;
    m_metadataLookups = 0;

    for(const MetadataCandidate& candidate : arg_candidates)
    {
        if(!m_metadataCandidates.contains(candidate.sha1)) m_metadataHashQueue.append(candidate.sha1);
        m_metadataCandidates.insert(candidate.sha1, candidate);
    }

    mf_pumpMetadataFileLookup();
}

void ModManager::mf_pumpMetadataFileLookup()
{
    if(m_metadataHashQueue.isEmpty())
    {
        QSet<QString> ids;
        for(auto it = m_metadataVersionsByFile.constBegin(); it != m_metadataVersionsByFile.constEnd(); ++it)
        {
            const QString projectId = it.value().value("project_id").toString();
            if(!projectId.isEmpty()) ids.insert(projectId);
        }
        m_metadataProjectQueue = ids.values();
        mf_pumpMetadataProjectLookup();
        return;
    }

    //One lookup per unique hash; unknown files answer 404
    const QString hash = m_metadataHashQueue.takeFirst();
    QUrl url(ModrinthApi::url("/version_file/" + hash));
    QUrlQuery query;
    query.addQueryItem("algorithm", "sha1");
    url.setQuery(query);

    ++m_metadataLookups;
    const int generation = m_metadataGeneration;
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(url.toString(QUrl::FullyEncoded),
                                                                         nullptr, NetworkTicket::ePriority::LOW);
    mp_metadataTicket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, generation, hash](const QByteArray& arg_data)
    {
        if(generation != m_metadataGeneration) return;

        const QJsonDocument doc = QJsonDocument::fromJson(arg_data);
        if(doc.isObject())
        {
            const QList<MetadataCandidate> matches = m_metadataCandidates.values(hash);
            for(const MetadataCandidate& candidate : matches)
                m_metadataVersionsByFile.insert(candidate.baseFileName, doc.object());
        }
        mf_pumpMetadataFileLookup();
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, generation]()
    {
        if(generation != m_metadataGeneration) return;

        ++m_metadataFailures;
        mf_pumpMetadataFileLookup();
    });
}

void ModManager::mf_pumpMetadataProjectLookup()
{
    if(m_metadataProjectQueue.isEmpty())
    {
        mf_applyMetadata();
        return;
    }

    QJsonArray ids;
    while(!m_metadataProjectQueue.isEmpty() && ids.size() < PROJECT_BATCH_SIZE)
        ids.append(m_metadataProjectQueue.takeFirst());

    QUrl url(ModrinthApi::url("/projects"));
    QUrlQuery query;
    query.addQueryItem("ids", QString::fromUtf8(QJsonDocument(ids).toJson(QJsonDocument::Compact)));
    url.setQuery(query);

    const int generation = m_metadataGeneration;
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(url.toString(QUrl::FullyEncoded),
                                                                         nullptr, NetworkTicket::ePriority::LOW);
    mp_metadataTicket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, generation](const QByteArray& arg_data)
    {
        if(generation != m_metadataGeneration) return;

        const QJsonDocument doc = QJsonDocument::fromJson(arg_data);
        if(!doc.isArray())
        {
            qCWarning(NETWORK) << "Modrinth projects were not an array";
            mf_resetMetadata(true);
            return;
        }

        for(const QJsonValue& value : doc.array())
        {
            const QJsonObject project = value.toObject();
            const QString id = project.value("id").toString();
            if(!id.isEmpty()) m_metadataProjects.insert(id, project);
        }
        mf_pumpMetadataProjectLookup();
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, generation](const QString& arg_error)
    {
        if(generation != m_metadataGeneration) return;

        qCWarning(NETWORK) << "Couldn't enrich installed content from Modrinth:" << arg_error;
        mf_resetMetadata(true);
    });
}

void ModManager::mf_applyMetadata()
{
    //Every lookup failing usually means no connection, so allow a retry
    const QString dir = mf_contentDir();
    if(dir.isEmpty() || (m_metadataLookups > 0 && m_metadataFailures == m_metadataLookups))
    {
        mf_resetMetadata(true);
        return;
    }

    QJsonObject files = ModrinthApi::readSidecar(dir);
    int enriched = 0;
    for(auto it = m_metadataVersionsByFile.constBegin(); it != m_metadataVersionsByFile.constEnd(); ++it)
    {
        const QJsonObject version = it.value();
        const QString projectId = version.value("project_id").toString();
        if(projectId.isEmpty()) continue;

        QJsonObject entry = files.value(it.key()).toObject();
        if(mf_isCurseForge(entry.value("source").toString())) continue;

        entry["source"] = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
        entry["projectId"] = projectId;
        entry["versionId"] = version.value("id").toString();
        entry["version"] = version.value("version_number").toString();

        const QJsonObject project = m_metadataProjects.value(projectId);
        if(!project.isEmpty())
        {
            entry["name"] = project.value("title").toString();
            entry["slug"] = project.value("slug").toString();
            entry["iconUrl"] = project.value("icon_url").toString();
            entry["description"] = project.value("description").toString();
        }

        files[it.key()] = entry;
        ++enriched;
    }

    if(enriched > 0 && !ModrinthApi::writeSidecar(dir, files))
    {
        qCWarning(FS) << "Couldn't save matched Modrinth metadata to" << dir;
        mf_resetMetadata(true);
        return;
    }

    qCInfo(NETWORK) << "Enriched" << enriched << "installed content files from Modrinth";
    mf_resetMetadata(false);

    if(enriched > 0)
    {
        mp_installedModel->refresh();
        emit modsChanged();
    }
}

void ModManager::mf_resetMetadata(bool arg_allowRetry)
{
    if(arg_allowRetry)
    {
        for(const QString& key : std::as_const(m_metadataRunAttemptKeys)) m_metadataAttemptedFiles.remove(key);
    }

    m_metadataBusy = false;
    m_metadataHashQueue.clear();
    m_metadataCandidates.clear();
    m_metadataVersionsByFile.clear();
    m_metadataProjectQueue.clear();
    m_metadataProjects.clear();
    m_metadataRunAttemptKeys.clear();
    m_metadataFailures = 0;
    m_metadataLookups = 0;
}

//---------------------------------------------------------------------------
// Private Functions - Helpers
//---------------------------------------------------------------------------
QString ModManager::mf_contentDir() const
{
    return mp_installedModel->contentDirPath();
}

QString ModManager::mf_projectVersionsUrl(const QString& arg_projectId) const
{
    QUrl url(ModrinthApi::url("/project/" + QString::fromUtf8(QUrl::toPercentEncoding(arg_projectId)) + "/version"));
    const FlavorInfo flavorInfo = mp_server ? mp_server->flavorInfo() : FlavorInfo();

    QUrlQuery query;
    const QStringList loaders = ModrinthApi::loaderNames(flavorInfo);
    if(!loaders.isEmpty())
    {
        QStringList quotedLoaders;
        for(const QString& loader : loaders) quotedLoaders << ("\"" + loader + "\"");
        query.addQueryItem("loaders", "[" + quotedLoaders.join(",") + "]");
    }

    const QString gameVersion = mp_server ? mp_server->versionInfo().version : QString();
    if(!gameVersion.isEmpty()) query.addQueryItem("game_versions", "[\"" + gameVersion + "\"]");
    url.setQuery(query);

    return url.toString(QUrl::FullyEncoded);
}

bool ModManager::mf_alreadyInstalled(const QString& arg_projectId) const
{
    return mp_installedModel->isProjectInstalled(arg_projectId);
}

void ModManager::mf_writeSidecarEntry(const DownloadTask& arg_task)
{
    const QString dir = mf_contentDir();
    if(dir.isEmpty()) return;

    QJsonObject files = ModrinthApi::readSidecar(dir);

    QJsonObject entry;
    entry["source"] = arg_task.source.isEmpty() ? QString::fromLatin1(ModrinthApi::SOURCE_NAME) : arg_task.source;
    entry["projectId"] = arg_task.projectId;
    entry["versionId"] = arg_task.versionId;
    entry["name"] = arg_task.name;
    entry["version"] = arg_task.version;
    entry["author"] = arg_task.author;
    entry["description"] = arg_task.description;
    entry["slug"] = arg_task.slug;
    entry["iconUrl"] = arg_task.iconUrl;
    if(!arg_task.websiteUrl.isEmpty()) entry["websiteUrl"] = arg_task.websiteUrl;

    files[arg_task.fileName] = entry;
    if(!ModrinthApi::writeSidecar(dir, files)) qCWarning(FS) << "Couldn't update" << ModrinthApi::sidecarPath(dir);
}

void ModManager::mf_removeSidecarEntry(const QString& arg_baseFileName)
{
    const QString dir = mf_contentDir();
    if(dir.isEmpty()) return;

    QJsonObject files = ModrinthApi::readSidecar(dir);
    if(!files.contains(arg_baseFileName)) return;

    files.remove(arg_baseFileName);
    if(!ModrinthApi::writeSidecar(dir, files)) qCWarning(FS) << "Couldn't update" << ModrinthApi::sidecarPath(dir);
}

QString ModManager::mf_pickVersionFromArray(const QJsonArray& arg_versions, QJsonObject* argp_out)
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

    if(argp_out) *argp_out = best;
    return best.value("id").toString();
}

bool ModManager::mf_isCurseForge(const QString& arg_source)
{
    return arg_source == QLatin1String(CurseForgeApi::SOURCE_NAME);
}

bool ModManager::mf_mergeDirectory(const QString& arg_sourceDir, const QString& arg_destDir, QString* argp_error)
{
    bool ok = true;
    const QDir sourceDir(arg_sourceDir);
    QDirIterator it(arg_sourceDir, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while(it.hasNext())
    {
        const QString filePath = it.next();
        const QString relative = sourceDir.relativeFilePath(filePath);
        const QString target = ZipArchive::safeJoin(arg_destDir, relative);
        if(target.isEmpty() || mf_isProtectedPath(relative)) continue;

        //Rename is instant on the same drive; copy covers the rest
        QDir().mkpath(QFileInfo(target).absolutePath());
        QFile::remove(target);
        if(!QFile::rename(filePath, target) && !QFile::copy(filePath, target))
        {
            if(ok && argp_error) *argp_error = relative;
            ok = false;
        }
    }
    return ok;
}
