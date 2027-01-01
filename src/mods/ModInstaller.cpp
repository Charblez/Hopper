//---------------------------------------------------------------------------
// Filename: ModInstaller.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModInstaller.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonObject>
#include <QThread>

#include "InstalledModsModel.h"
#include "ModFileDownloader.h"
#include "ModSidecar.h"
#include "ModSource.h"
#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModInstaller::ModInstaller(InstalledModsModel* argp_installedModel, QObject* argp_parent)
    : QObject(argp_parent), mp_installedModel(argp_installedModel)
{
    mp_downloader = new ModFileDownloader(this);
    QObject::connect(mp_downloader, &ModFileDownloader::finished, this, &ModInstaller::mf_onDownloadWritten);
    QObject::connect(mp_downloader, &ModFileDownloader::failed, this, &ModInstaller::mf_onInstallError);
}

ModInstaller::~ModInstaller()
{
    ++m_generation;
    if(m_modpackCancel) m_modpackCancel->store(true, std::memory_order_relaxed);
    if(mp_ticket) mp_ticket->cancel();
    mp_downloader->cancel();
    mf_discardModpackFiles();
    if(mp_modpackThread && mp_modpackThread->isRunning() && !mp_modpackThread->wait(3000)) return;
    if(mp_modpackServer) mp_modpackServer->setModpackInstalling(false);
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void ModInstaller::enqueue(const ModResolveTask& arg_task)
{
    if(m_modpack.active || m_modpackWorkers > 0)
    {
        mf_emitProjectFailure(arg_task.projectId.isEmpty() ? arg_task.id : arg_task.projectId);
        emit errorOccurred(tr("Wait for the modpack install to finish"));
        return;
    }
    if(mf_serverBusy())
    {
        mf_emitProjectFailure(arg_task.projectId.isEmpty() ? arg_task.id : arg_task.projectId);
        emit errorOccurred(tr("Stop the server before changing mods"));
        return;
    }

    //Counters persist for display until the next run starts
    if(!m_active)
    {
        m_active = true;
        m_completed = 0;
        m_total = 0;
        m_seenProjects.clear();
        emit stateChanged();
    }

    m_resolveQueue.append(arg_task);
    mf_pump();
}

void ModInstaller::enqueueUpdate(const ModResolveTask& arg_task)
{
    //Allows re-resolving a project that is already installed
    m_seenProjects.remove(arg_task.projectId);
    enqueue(arg_task);
}

void ModInstaller::cancel()
{
    ++m_generation;
    if(m_modpackCancel) m_modpackCancel->store(true, std::memory_order_relaxed);
    if(mp_ticket) mp_ticket->cancel();
    mp_downloader->cancel();

    mf_discardModpackFiles();
    m_modpack = ModpackState();
    mf_releaseModpackLock();

    m_phase = ePhase::IDLE;
    m_resolveQueue.clear();
    m_downloadQueue.clear();

    if(m_active)
    {
        m_active = false;
        m_currentName.clear();
        emit stateChanged();
    }
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
bool ModInstaller::active() const { return m_active; }
bool ModInstaller::modpackActive() const { return m_modpack.active; }
int ModInstaller::completed() const { return m_completed; }
int ModInstaller::total() const { return m_total; }
QString ModInstaller::currentName() const { return m_currentName; }

void ModInstaller::setServer(Server* argp_server)
{
    mp_server = argp_server;
    m_seenProjects.clear();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ModInstaller::mf_pump()
{
    //A request or a modpack step is in flight
    if(m_phase != ePhase::IDLE) return;

    if(!m_resolveQueue.isEmpty())
    {
        const ModResolveTask task = m_resolveQueue.takeFirst();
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

void ModInstaller::mf_beginResolveProject(const ModResolveTask& arg_task)
{
    const bool replacingExisting = !arg_task.replaceFileName.isEmpty();
    if(m_seenProjects.contains(arg_task.id) || (!replacingExisting && mp_installedModel->isProjectInstalled(arg_task.id)))
    {
        mf_pump();
        return;
    }

    m_phase = ePhase::RESOLVE_PROJECT;
    m_currentResolve = arg_task;

    qCInfo(NETWORK) << "Resolving" << ModSource::label(arg_task.source) << "project" << arg_task.id;
    mf_watchResolveTicket(ModSource::fetchVersions(arg_task.source, arg_task.id, mp_server));
}

void ModInstaller::mf_beginResolveVersion(const ModResolveTask& arg_task)
{
    m_phase = ePhase::RESOLVE_VERSION;
    m_currentResolve = arg_task;

    qCInfo(NETWORK) << "Resolving" << ModSource::label(arg_task.source) << "version" << arg_task.id
                    << "of" << arg_task.projectId;
    mf_watchResolveTicket(ModSource::fetchVersion(arg_task.source, arg_task.projectId, arg_task.id));
}

void ModInstaller::mf_watchResolveTicket(NetworkTicket* argp_ticket)
{
    const int generation = m_generation;
    mp_ticket = argp_ticket;

    QObject::connect(argp_ticket, &NetworkTicket::done, this, [this, generation](const QByteArray& arg_data)
    {
        if(generation == m_generation) mf_onResolveReply(arg_data);
    });

    QObject::connect(argp_ticket, &NetworkTicket::failed, this, [this, generation](const QString& arg_error)
    {
        if(generation == m_generation) mf_onInstallError(arg_error);
    });
}

void ModInstaller::mf_beginDownload(const ModDownloadTask& arg_task)
{
    if(mf_serverBusy())
    {
        m_phase = ePhase::DOWNLOAD;
        m_currentDownload = arg_task;
        mf_onInstallError(tr("Stop the server before changing files"));
        return;
    }

    //Pack files carry their own target; everything else lands in mods/plugins
    QString savePath = arg_task.destPath;
    if(savePath.isEmpty())
    {
        const QString dir = mp_installedModel->contentDirPath();
        if(dir.isEmpty() || !QDir().mkpath(dir))
        {
            mf_emitProjectFailure(arg_task.projectId);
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
    m_currentName = arg_task.name.isEmpty() ? arg_task.fileName : arg_task.name;
    emit stateChanged();

    mp_downloader->start(arg_task, savePath);
}

void ModInstaller::mf_onResolveReply(const QByteArray& arg_data)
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

    QString error;
    const QJsonObject release = ModInstallTasks::release(arg_data, m_currentResolve, &error);
    if(!error.isEmpty())
    {
        mf_emitProjectFailure(m_currentResolve.projectId.isEmpty() ? m_currentResolve.id : m_currentResolve.projectId);
        emit errorOccurred(error);
    }
    else mf_queueRelease(release, m_currentResolve);

    mf_pump();
}

void ModInstaller::mf_onDownloadWritten()
{
    m_phase = ePhase::IDLE;

    if(m_currentDownload.isPackArchive)
    {
        m_completed += 1;
        emit stateChanged();
        mf_startModpackExtract();
        return;
    }

    //Only files in the content folder are tracked, and only with a project
    const QString contentDir = mp_installedModel->contentDirPath();
    const bool inContentDir = m_currentDownload.destPath.isEmpty()
                              || (!contentDir.isEmpty()
                                  && QDir::cleanPath(QFileInfo(m_currentDownload.destPath).absolutePath())
                                         == QDir::cleanPath(contentDir));
    if(inContentDir && !m_currentDownload.projectId.isEmpty())
    {
        QString sidecarError;
        if(!ModSidecar::setEntry(contentDir, m_currentDownload.fileName, m_currentDownload.sidecarEntry(), &sidecarError))
            emit errorOccurred(sidecarError);
    }
    const QString replaceFileName = m_currentDownload.replaceFileName;
    if(!replaceFileName.isEmpty() && replaceFileName != m_currentDownload.fileName)
    {
        const QString replaceBase = ModSidecar::baseFileName(replaceFileName);
        QFile replaced(QDir(contentDir).absoluteFilePath(replaceFileName));
        if(replaced.exists() && !replaced.remove())
            qCWarning(FS) << "Couldn't remove" << replaced.fileName() << "after updating it:" << replaced.errorString();
        QString sidecarError;
        if(replaceBase != m_currentDownload.fileName && !ModSidecar::removeEntry(contentDir, replaceBase, &sidecarError))
            emit errorOccurred(sidecarError);
    }
    m_completed += 1;
    mp_installedModel->refresh();
    emit modsChanged();
    emit stateChanged();
    mf_pump();
}

void ModInstaller::mf_onInstallError(const QString& arg_error)
{
    const ePhase phase = m_phase;
    m_phase = ePhase::IDLE;
    if(phase == ePhase::MODPACK_RESOLVE || phase == ePhase::MODPACK_RESOLVE_FILES
       || (phase == ePhase::DOWNLOAD && m_currentDownload.isPackArchive))
    {
        mf_failModpack(arg_error);
        return;
    }
    if(phase == ePhase::MODPACK_BLOCKED_LOOKUP)
    {
        qCWarning(NETWORK) << "Couldn't look up blocked CurseForge mods:" << arg_error;
        mf_pump();
        return;
    }
    if(phase == ePhase::RESOLVE_PROJECT || phase == ePhase::RESOLVE_VERSION)
        mf_emitProjectFailure(m_currentResolve.projectId.isEmpty() ? m_currentResolve.id : m_currentResolve.projectId);
    else if(phase == ePhase::DOWNLOAD)
    {
        mf_emitProjectFailure(m_currentDownload.projectId);
        m_completed += 1;
        emit stateChanged();
    }
    emit errorOccurred(tr("Install failed: %1").arg(arg_error));
    mf_pump();
}

void ModInstaller::mf_queueRelease(const QJsonObject& arg_release, const ModResolveTask& arg_context)
{
    const QString projectId = ModInstallTasks::projectId(arg_release, arg_context);
    if(!mf_claimProject(projectId, arg_context)) return;

    QString error;
    const ModDownloadTask task = ModInstallTasks::download(arg_release, arg_context, &error);
    if(!error.isEmpty())
    {
        mf_emitProjectFailure(projectId);
        emit errorOccurred(error);
        return;
    }

    m_downloadQueue.append(task);
    m_total += 1;
    emit stateChanged();

    //Required dependencies dedupe through m_seenProjects once resolved
    m_resolveQueue.append(ModInstallTasks::dependencies(arg_release, arg_context.source));
}

bool ModInstaller::mf_claimProject(const QString& arg_projectId, const ModResolveTask& arg_context)
{
    if(arg_projectId.isEmpty()) return false;

    const bool replacingExisting = !arg_context.replaceFileName.isEmpty();
    const bool installed = !replacingExisting && mp_installedModel->isProjectInstalled(arg_projectId);
    if(installed || m_seenProjects.contains(arg_projectId)) return false;

    m_seenProjects.insert(arg_projectId);
    return true;
}

void ModInstaller::mf_finishInstallRun()
{
    if(!m_active) return;

    const bool wasModpack = m_modpack.active;
    const QString title = m_modpack.title;
    const QVariantList blocked = m_modpack.blocked;
    m_modpack = ModpackState();
    mf_releaseModpackLock();

    m_active = false;
    m_currentName.clear();
    emit stateChanged();

    if(wasModpack) emit modpackInstalled(title, blocked);
    else emit finished();
}

void ModInstaller::mf_emitProjectFailure(const QString& arg_projectId)
{
    if(!arg_projectId.isEmpty()) emit projectInstallFailed(arg_projectId);
}
