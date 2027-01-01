//---------------------------------------------------------------------------
// Filename: ModInstaller_Modpack.cpp
// Author: Charles Bassani
// Description: Modpack steps of ModInstaller, which share its queues, phase
//              and generation with ordinary installs
//---------------------------------------------------------------------------
#include "ModInstaller.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>

#include <memory>

#include "CurseForgeApi.h"
#include "InstalledModsModel.h"
#include "ModpackFiles.h"
#include "ModpackManifest.h"
#include "ModpackReplies.h"
#include "ModSource.h"
#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void ModInstaller::installModpack(const QString& arg_projectId, const QString& arg_title, const QString& arg_source)
{
    if(arg_projectId.isEmpty() || !mp_server) return;

    if(m_active || m_modpackWorkers > 0)
    {
        emit errorOccurred(tr("Wait for the current download to finish"));
        return;
    }

    if(mf_serverBusy())
    {
        emit errorOccurred(tr("Stop the server before installing a modpack"));
        return;
    }

    if(mp_server->modpackInstalling())
    {
        emit errorOccurred(tr("Wait for the current modpack install to finish"));
        return;
    }

    if(ModpackManifest::loaderName(mp_server->flavorInfo()).isEmpty())
    {
        emit errorOccurred(tr("Modpacks need a Fabric, Forge or NeoForge server"));
        return;
    }

    if(ModSource::isCurseForge(arg_source) && !CurseForgeApi::hasApiKey())
    {
        emit errorOccurred(tr("Add a CurseForge API key in Settings to download from CurseForge"));
        return;
    }

    //Leftovers from an interrupted install are discarded
    const QString tempDir = mp_server->serverDir().absoluteFilePath(ModpackFiles::TEMP_DIR_NAME);
    ModpackFiles::removeTempDir(tempDir);
    if(!QDir().mkpath(tempDir))
    {
        emit errorOccurred(tr("Couldn't create a temporary folder in the server folder"));
        return;
    }

    m_modpack = ModpackState();
    m_modpack.active = true;
    m_modpack.source = ModSource::normalized(arg_source);
    m_modpack.title = arg_title.isEmpty() ? arg_projectId : arg_title;
    m_modpack.tempDir = tempDir;
    m_modpackCancel = std::make_shared<std::atomic_bool>(false);
    mp_modpackServer = mp_server;
    mp_modpackServer->setModpackInstalling(true);

    m_resolveQueue.clear();
    m_downloadQueue.clear();
    m_seenProjects.clear();
    m_active = true;
    m_completed = 0;
    m_total = 1;
    m_currentName = m_modpack.title;
    emit stateChanged();

    m_phase = ePhase::MODPACK_RESOLVE;
    qCInfo(NETWORK) << "Resolving modpack" << arg_projectId << "from" << m_modpack.source;

    mf_watchResolveTicket(ModSource::fetchVersions(m_modpack.source, arg_projectId, mp_server));
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ModInstaller::mf_onModpackVersionReply(const QByteArray& arg_data)
{
    QString error;
    ModDownloadTask task = ModpackReplies::archive(arg_data, m_modpack.source, &error);
    if(!error.isEmpty())
    {
        mf_failModpack(error);
        return;
    }

    task.name = m_modpack.title;
    task.destPath = QDir(m_modpack.tempDir).absoluteFilePath("pack.zip");
    m_downloadQueue.append(task);
    mf_pump();
}

void ModInstaller::mf_startModpackExtract()
{
    if(mf_serverBusy())
    {
        mf_failModpack(tr("Stop the server before installing a modpack"));
        return;
    }

    m_phase = ePhase::MODPACK_EXTRACT;
    m_currentName = tr("Extracting %1").arg(m_modpack.title);
    emit stateChanged();

    const QString archivePath = m_currentDownload.destPath;
    const QString extractDir = QDir(m_modpack.tempDir).absoluteFilePath("extract");
    const QString tempDir = m_modpack.tempDir;
    const int generation = m_generation;
    const auto p_cancel = m_modpackCancel;

    //Archives can be large, so they're unpacked off the UI thread
    auto p_error = std::make_shared<QString>();
    QThread* p_worker = QThread::create([archivePath, extractDir, p_error, p_cancel]()
    {
        *p_error = ModpackFiles::extract(archivePath, extractDir, p_cancel.get());
    });

    ++m_modpackWorkers;
    mp_modpackThread = p_worker;

    //Tied to the worker rather than this, so the scratch folder still goes
    //and the server lock releases when the installer is deleted first
    const QPointer<ModInstaller> p_self(this);
    const QPointer<Server> p_modpackServer(mp_modpackServer);
    QObject::connect(p_worker, &QThread::finished, p_worker, [p_self, p_modpackServer, generation, tempDir, p_error]()
    {
        if(p_self)
        {
            --p_self->m_modpackWorkers;
            p_self->mf_releaseModpackLock();
        }
        else if(p_modpackServer) p_modpackServer->setModpackInstalling(false);

        if(!p_self || generation != p_self->m_generation)
        {
            ModpackFiles::removeTempDir(tempDir);
            return;
        }

        p_self->m_phase = ePhase::IDLE;
        if(!p_error->isEmpty())
        {
            p_self->mf_failModpack(*p_error);
            return;
        }
        p_self->mf_onModpackExtracted();
    });
    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    p_worker->start();
}

void ModInstaller::mf_onModpackExtracted()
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

    ModpackTarget target;
    target.serverDir = mp_server->serverDir().absolutePath();
    target.gameVersion = mp_server->versionInfo().version;
    target.flavorInfo = mp_server->flavorInfo();

    //The archive's manifest decides the format, whatever the source
    const QString indexPath = extractDir.absoluteFilePath("modrinth.index.json");
    const QString manifestPath = extractDir.absoluteFilePath("manifest.json");
    if(QFileInfo::exists(indexPath))
        mf_queueManifest(ModpackManifest::fromModrinthIndex(readJson(indexPath), target));
    else if(QFileInfo::exists(manifestPath))
        mf_queueManifest(ModpackManifest::fromCurseForgeManifest(readJson(manifestPath), target));
    else mf_failModpack(tr("The archive has no modpack manifest"));
}

void ModInstaller::mf_queueManifest(const ModpackManifest& arg_manifest)
{
    for(const QString& message : arg_manifest.skipped) emit errorOccurred(message);
    if(!arg_manifest.error.isEmpty())
    {
        mf_failModpack(arg_manifest.error);
        return;
    }

    m_downloadQueue.append(arg_manifest.downloads);
    m_modpack.overrideDirs = arg_manifest.overrideDirs;
    m_total += arg_manifest.downloads.size();
    emit stateChanged();

    if(arg_manifest.curseForgeFileIds.isEmpty())
    {
        mf_pump();
        return;
    }

    if(!CurseForgeApi::hasApiKey())
    {
        mf_failModpack(tr("Add a CurseForge API key in Settings"));
        return;
    }

    //One batch lookup resolves every file's download link and hash
    m_phase = ePhase::MODPACK_RESOLVE_FILES;
    QJsonObject body;
    body["fileIds"] = arg_manifest.curseForgeFileIds;
    qCInfo(NETWORK) << "Resolving" << arg_manifest.curseForgeFileIds.size() << "CurseForge modpack files";
    mf_watchResolveTicket(CurseForgeApi::postJson(CurseForgeApi::url("/v1/mods/files"), body));
}

void ModInstaller::mf_onModpackFilesReply(const QByteArray& arg_data)
{
    bool ok = false;
    ModpackFileList files;
    if(mp_server) files = ModpackReplies::curseForgeFiles(arg_data, mp_server->serverDir().absolutePath(), &ok);
    if(!ok)
    {
        mf_failModpack(tr("Couldn't read the modpack's file list"));
        return;
    }

    m_downloadQueue.append(files.downloads);
    m_modpack.blocked = files.blocked;
    m_total += files.downloads.size();
    emit stateChanged();

    //Proper names and pages for files that must be downloaded by hand
    if(!files.blockedModIds.isEmpty())
    {
        m_phase = ePhase::MODPACK_BLOCKED_LOOKUP;
        QJsonObject body;
        body["modIds"] = files.blockedModIds;
        mf_watchResolveTicket(CurseForgeApi::postJson(CurseForgeApi::url("/v1/mods"), body));
        return;
    }

    mf_pump();
}

void ModInstaller::mf_onModpackBlockedReply(const QByteArray& arg_data)
{
    if(!ModpackReplies::nameBlockedFiles(arg_data, &m_modpack.blocked))
        qCWarning(NETWORK) << "CurseForge returned malformed data for blocked modpack files";

    mf_pump();
}

void ModInstaller::mf_applyModpackOverrides()
{
    if(!mp_server)
    {
        mf_failModpack(tr("The server is no longer available"));
        return;
    }
    if(mf_serverBusy())
    {
        mf_failModpack(tr("Stop the server before installing a modpack"));
        return;
    }

    m_phase = ePhase::MODPACK_APPLY;
    m_currentName = tr("Applying %1 configs").arg(m_modpack.title);
    emit stateChanged();

    const QString extractDir = QDir(m_modpack.tempDir).absoluteFilePath("extract");
    const QString serverDir = mp_server->serverDir().absolutePath();
    const QString tempDir = m_modpack.tempDir;
    const QStringList overrideDirs = m_modpack.overrideDirs;
    const int generation = m_generation;
    const auto p_cancel = m_modpackCancel;

    //overrides/ then server-overrides/, then the scratch folder goes
    auto p_error = std::make_shared<QString>();
    QThread* p_worker = QThread::create([extractDir, serverDir, tempDir, overrideDirs, p_error, p_cancel]()
    {
        *p_error = ModpackFiles::applyOverrides(extractDir, serverDir, overrideDirs, p_cancel.get());
        ModpackFiles::removeTempDir(tempDir);
    });

    ++m_modpackWorkers;
    mp_modpackThread = p_worker;
    const QPointer<ModInstaller> p_self(this);
    const QPointer<Server> p_modpackServer(mp_modpackServer);
    QObject::connect(p_worker, &QThread::finished, p_worker, [p_self, p_modpackServer, generation, p_error]()
    {
        if(p_self)
        {
            --p_self->m_modpackWorkers;
            p_self->mf_releaseModpackLock();
        }
        else if(p_modpackServer) p_modpackServer->setModpackInstalling(false);

        if(!p_self || generation != p_self->m_generation) return;

        p_self->m_phase = ePhase::IDLE;
        if(!p_error->isEmpty()) emit p_self->errorOccurred(tr("Some modpack files couldn't be copied: %1").arg(*p_error));

        p_self->mp_installedModel->refresh();
        emit p_self->modsChanged();
        p_self->mf_finishInstallRun();
    });
    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    p_worker->start();
}

void ModInstaller::mf_failModpack(const QString& arg_message)
{
    const QString title = m_modpack.title;

    //Callers run on the UI thread with no worker holding the folder
    mf_discardModpackFiles();

    m_modpack = ModpackState();
    mf_releaseModpackLock();
    m_phase = ePhase::IDLE;
    m_resolveQueue.clear();
    m_downloadQueue.clear();

    //Zero completed keeps the progress card from showing a finished state
    m_active = false;
    m_completed = 0;
    m_currentName.clear();
    emit stateChanged();

    emit errorOccurred(tr("Couldn't install %1: %2").arg(title, arg_message));
}

void ModInstaller::mf_discardModpackFiles()
{
    //A running extract or merge removes the folder itself when it ends
    if(m_modpack.active && m_modpackWorkers == 0 && m_phase != ePhase::MODPACK_EXTRACT && m_phase != ePhase::MODPACK_APPLY)
        ModpackFiles::removeTempDir(m_modpack.tempDir);
}

void ModInstaller::mf_releaseModpackLock()
{
    if(m_modpack.active || m_modpackWorkers > 0) return;

    m_modpackCancel.reset();
    mp_modpackThread = nullptr;
    if(mp_modpackServer)
    {
        mp_modpackServer->setModpackInstalling(false);
        mp_modpackServer = nullptr;
    }
}

bool ModInstaller::mf_serverBusy() const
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
