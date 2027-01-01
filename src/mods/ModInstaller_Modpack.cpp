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
    if(arg_projectId.isEmpty() || !mp_instance) return;

    if(m_active || m_modpackWorkers > 0)
    {
        emit errorOccurred(tr("Wait for the current download to finish"));
        return;
    }

    if(mf_instanceBusy())
    {
        emit errorOccurred(mp_instance->isClient() ? tr("Close the game before installing a modpack")
                                                 : tr("Stop the server before installing a modpack"));
        return;
    }

    if(ModpackManifest::loaderName(mp_instance->flavorInfo()).isEmpty())
    {
        emit errorOccurred(tr("Modpacks need Fabric, Forge or NeoForge"));
        return;
    }

    if(ModSource::isCurseForge(arg_source) && !CurseForgeApi::hasApiKey())
    {
        emit errorOccurred(tr("Add a CurseForge API key in Settings to download from CurseForge"));
        return;
    }

    //Leftovers from an interrupted install are discarded
    const QString tempDir = mp_instance->dir().absoluteFilePath(ModpackFiles::TEMP_DIR_NAME);
    ModpackFiles::removeTempDir(tempDir);
    if(!QDir().mkpath(tempDir))
    {
        emit errorOccurred(tr("Couldn't create a temporary folder for the modpack"));
        return;
    }

    m_modpack = ModpackState();
    m_modpack.active = true;
    m_modpack.source = ModSource::normalized(arg_source);
    m_modpack.title = arg_title.isEmpty() ? arg_projectId : arg_title;
    m_modpack.tempDir = tempDir;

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

    mf_watchResolveTicket(ModSource::fetchVersions(m_modpack.source, arg_projectId, mp_instance));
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
    m_phase = ePhase::MODPACK_EXTRACT;
    m_currentName = tr("Extracting %1").arg(m_modpack.title);
    emit stateChanged();

    const QString archivePath = m_currentDownload.destPath;
    const QString extractDir = QDir(m_modpack.tempDir).absoluteFilePath("extract");
    const QString tempDir = m_modpack.tempDir;
    const int generation = m_generation;

    //Archives can be large, so they're unpacked off the UI thread
    auto p_error = std::make_shared<QString>();
    QThread* p_worker = QThread::create([archivePath, extractDir, p_error]()
    {
        *p_error = ModpackFiles::extract(archivePath, extractDir);
    });

    ++m_modpackWorkers;

    //Tied to the worker rather than this, so the scratch folder still goes
    //when the installer is deleted first
    const QPointer<ModInstaller> p_self(this);
    QObject::connect(p_worker, &QThread::finished, p_worker, [this, p_self, generation, tempDir, p_error]()
    {
        if(p_self) --m_modpackWorkers;
        if(!p_self || generation != m_generation)
        {
            ModpackFiles::removeTempDir(tempDir);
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

void ModInstaller::mf_onModpackExtracted()
{
    if(!mp_instance)
    {
        mf_failModpack(tr("It was removed before the install finished"));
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
    target.instanceDir = mp_instance->dir().absolutePath();
    target.gameVersion = mp_instance->versionInfo().version;
    target.flavorInfo = mp_instance->flavorInfo();
    target.client = mp_instance->isClient();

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
    if(mp_instance) files = ModpackReplies::curseForgeFiles(arg_data, mp_instance->dir().absolutePath(),
                                                                   mp_instance->isClient(), &ok);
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
    if(!mp_instance)
    {
        mf_failModpack(tr("It was removed before the install finished"));
        return;
    }

    m_phase = ePhase::MODPACK_APPLY;
    m_currentName = tr("Applying %1 configs").arg(m_modpack.title);
    emit stateChanged();

    const QString extractDir = QDir(m_modpack.tempDir).absoluteFilePath("extract");
    const QString instanceDir = mp_instance->dir().absolutePath();
    const QString tempDir = m_modpack.tempDir;
    const QStringList overrideDirs = m_modpack.overrideDirs;
    const int generation = m_generation;

    //overrides/ then the side's own, then the scratch folder goes
    auto p_error = std::make_shared<QString>();
    QThread* p_worker = QThread::create([extractDir, instanceDir, tempDir, overrideDirs, p_error]()
    {
        *p_error = ModpackFiles::applyOverrides(extractDir, instanceDir, overrideDirs);
        ModpackFiles::removeTempDir(tempDir);
    });

    ++m_modpackWorkers;
    QObject::connect(p_worker, &QThread::finished, this, [this, generation, p_error]()
    {
        --m_modpackWorkers;
        if(generation != m_generation) return;

        m_phase = ePhase::IDLE;
        if(!p_error->isEmpty()) emit errorOccurred(tr("Some modpack files couldn't be copied: %1").arg(*p_error));

        mp_installedModel->refresh();
        emit modsChanged();
        mf_finishInstallRun();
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
    if(m_modpack.active && m_phase != ePhase::MODPACK_EXTRACT && m_phase != ePhase::MODPACK_APPLY)
        ModpackFiles::removeTempDir(m_modpack.tempDir);
}

bool ModInstaller::mf_instanceBusy() const
{
    return mp_instance && mp_instance->busy();
}
