//---------------------------------------------------------------------------
// Filename: ModInstaller.h
// Author: Charles Bassani
// Description: Installs mods with their dependencies, and modpacks, into one
//              server; one request, download or disk job at a time
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <atomic>
#include <memory>

#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include "ModInstallTasks.h"
#include "../network/NetworkTicket.h"
#include "../server/Server.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class InstalledModsModel;
class ModFileDownloader;
class QJsonObject;
class QThread;
struct ModpackManifest;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModInstaller : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModInstaller(InstalledModsModel* argp_installedModel, QObject* argp_parent = nullptr);
    ~ModInstaller() override;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Joins the current run or starts one
    void enqueue(const ModResolveTask& arg_task);
    void enqueueUpdate(const ModResolveTask& arg_task);

    //Refused while anything else installs or the server runs
    void installModpack(const QString& arg_projectId, const QString& arg_title, const QString& arg_source);
    void cancel();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    bool active() const;
    bool modpackActive() const;
    int completed() const;
    int total() const;
    QString currentName() const;

    //Cancel first; a run belongs to the server it started on
    void setServer(Server* argp_server);

private:
    //-----------------------------------------------------------------------
    // Private Enumerations
    //-----------------------------------------------------------------------
    enum class ePhase
    {
        IDLE,
        RESOLVE_PROJECT,
        RESOLVE_VERSION,
        DOWNLOAD,
        MODPACK_RESOLVE,
        MODPACK_EXTRACT,
        MODPACK_RESOLVE_FILES,
        MODPACK_BLOCKED_LOOKUP,
        MODPACK_APPLY
    };

    //-----------------------------------------------------------------------
    // Private Types
    //-----------------------------------------------------------------------
    struct ModpackState
    {
        bool active = false;
        QString source;
        QString title;
        QString tempDir;          //Under the server folder, removed when done
        QStringList overrideDirs; //Applied in order, later ones win
        QVariantList blocked;     //[{ name, url }] the author won't let us download
    };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_pump();
    void mf_beginResolveProject(const ModResolveTask& arg_task);
    void mf_beginResolveVersion(const ModResolveTask& arg_task);
    void mf_watchResolveTicket(NetworkTicket* argp_ticket);
    void mf_beginDownload(const ModDownloadTask& arg_task);
    void mf_onResolveReply(const QByteArray& arg_data);
    void mf_onDownloadWritten();
    void mf_onInstallError(const QString& arg_error);
    void mf_queueRelease(const QJsonObject& arg_release, const ModResolveTask& arg_context);
    void mf_finishInstallRun();

    //False when the project is already installed or part of this run
    bool mf_claimProject(const QString& arg_projectId, const ModResolveTask& arg_context);

    //Modpack steps, in ModInstaller_Modpack.cpp
    void mf_onModpackVersionReply(const QByteArray& arg_data);
    void mf_startModpackExtract();
    void mf_onModpackExtracted();
    void mf_queueManifest(const ModpackManifest& arg_manifest);
    void mf_onModpackFilesReply(const QByteArray& arg_data);
    void mf_onModpackBlockedReply(const QByteArray& arg_data);
    void mf_applyModpackOverrides();
    void mf_failModpack(const QString& arg_message);
    void mf_discardModpackFiles();
    void mf_releaseModpackLock();
    bool mf_serverBusy() const;
    void mf_emitProjectFailure(const QString& arg_projectId);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    QPointer<Server> mp_modpackServer;
    QPointer<QThread> mp_modpackThread;
    InstalledModsModel* mp_installedModel = nullptr;
    ModFileDownloader* mp_downloader = nullptr;
    QPointer<NetworkTicket> mp_ticket;
    ePhase m_phase = ePhase::IDLE;
    QList<ModResolveTask> m_resolveQueue;
    QList<ModDownloadTask> m_downloadQueue;
    ModResolveTask m_currentResolve;
    ModDownloadTask m_currentDownload;
    QSet<QString> m_seenProjects;
    bool m_active = false;
    int m_completed = 0;
    int m_total = 0;
    QString m_currentName;
    int m_generation = 0;       //Replies and workers from a cancelled run are dropped
    ModpackState m_modpack;
    std::shared_ptr<std::atomic_bool> m_modpackCancel;
    int m_modpackWorkers = 0;   //Extract or merge threads still running

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void stateChanged();
    void finished();
    void modsChanged();
    void errorOccurred(const QString& arg_message);
    void projectInstallFailed(const QString& arg_projectId);

    //arg_blockedFiles: [{ name, url }] to download by hand from CurseForge
    void modpackInstalled(const QString& arg_title, const QVariantList& arg_blockedFiles);
};
