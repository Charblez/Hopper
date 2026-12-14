//---------------------------------------------------------------------------
// Filename: ModManager.h
// Author: Charles Bassani
// Description: Modrinth and CurseForge installs with dependency resolution,
//              modpack installs, updates and conflict resolution for one
//              server's mods or plugins folder
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QMultiHash>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include "InstalledModsModel.h"
#include "ModBrowserModel.h"
#include "../network/NetworkTicket.h"
#include "../server/Server.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QJsonArray;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Server* server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(ModBrowserModel* browserModel READ browserModel CONSTANT)
    Q_PROPERTY(InstalledModsModel* installedModel READ installedModel CONSTANT)
    Q_PROPERTY(bool installActive READ installActive NOTIFY installStateChanged)
    Q_PROPERTY(bool modpackActive READ modpackActive NOTIFY installStateChanged)
    Q_PROPERTY(int installCompleted READ installCompleted NOTIFY installStateChanged)
    Q_PROPERTY(int installTotal READ installTotal NOTIFY installStateChanged)
    Q_PROPERTY(QString installCurrentName READ installCurrentName NOTIFY installStateChanged)
    Q_PROPERTY(bool checkingUpdates READ checkingUpdates NOTIFY checkingUpdatesChanged)

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModManager(QObject* argp_parent = nullptr);
    ~ModManager() override;

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    //Installs the newest compatible version plus its required dependencies;
    //an empty source means Modrinth
    Q_INVOKABLE void installProject(const QString& arg_projectId,
                                    const QString& arg_title,
                                    const QString& arg_slug,
                                    const QString& arg_iconUrl,
                                    const QString& arg_description,
                                    const QString& arg_author,
                                    const QString& arg_source = QString(),
                                    const QString& arg_websiteUrl = QString());

    //Downloads the newest compatible pack version and installs its files
    //and overrides into this server; refused while the server runs
    Q_INVOKABLE void installModpack(const QString& arg_projectId,
                                    const QString& arg_title,
                                    const QString& arg_source);

    Q_INVOKABLE void setModEnabled(const QString& arg_fileName, bool arg_enabled);
    Q_INVOKABLE void deleteMod(const QString& arg_fileName);
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void updateMod(const QString& arg_fileName);

    //Keeps one file and applies "disable" or "delete" to the others
    Q_INVOKABLE void resolveConflict(const QString& arg_keepFileName,
                                     const QStringList& arg_otherFileNames,
                                     const QString& arg_action);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    ModBrowserModel* browserModel() const;
    InstalledModsModel* installedModel() const;
    bool installActive() const;
    bool modpackActive() const;
    int installCompleted() const;
    int installTotal() const;
    QString installCurrentName() const;
    bool checkingUpdates() const;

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
    struct DownloadTask
    {
        QString source;
        QString projectId;
        QString versionId;
        QString fileName;
        QString url;
        QString sha512;           //Modrinth's integrity hash
        QString sha1;             //CurseForge's, or Modrinth's when no SHA-512
        QString name;
        QString version;
        QString slug;
        QString iconUrl;
        QString description;
        QString author;
        QString websiteUrl;
        QString replaceFileName;  //When updating, the old file removed on success
        QString destPath;         //Absolute target; empty means the content folder
        bool isPackArchive = false;
    };

    struct ResolveTask
    {
        bool isProject = true;
        QString source;
        QString id;               //Project id, or version/file id when !isProject
        QString projectId;        //CurseForge file lookups need the mod id too
        QString title;            //Best-effort display name from the browser
        QString slug;
        QString iconUrl;
        QString description;
        QString author;
        QString websiteUrl;
        QString replaceFileName;
    };

    struct UpdateTask
    {
        QString fileName;
        QString projectId;
        QString source;
    };

    struct MetadataCandidate
    {
        QString baseFileName;
        QString filePath;
        QString attemptKey;
        QString sha1;
    };

    struct ModpackState
    {
        bool active = false;
        QString source;
        QString projectId;
        QString title;
        QString tempDir;          //Under the server folder, removed when done
        QStringList overrideDirs; //Applied in order, later ones win
        QVariantList blocked;     //[{ name, url }] the author won't let us download
    };

    //-----------------------------------------------------------------------
    // Private Constants
    //-----------------------------------------------------------------------
    static constexpr int PROJECT_BATCH_SIZE = 50;

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    //Install pipeline
    void mf_enqueueResolve(const ResolveTask& arg_task);
    void mf_pump();
    void mf_beginResolveProject(const ResolveTask& arg_task);
    void mf_beginResolveVersion(const ResolveTask& arg_task);
    void mf_requestResolve(const QString& arg_url, const QString& arg_source);
    void mf_watchResolveTicket(NetworkTicket* argp_ticket);
    void mf_beginDownload(const DownloadTask& arg_task);
    void mf_onResolveReply(const QByteArray& arg_data);
    void mf_onDownloadWritten();
    void mf_onInstallError(const QString& arg_error);
    void mf_handleVersionObject(const QJsonObject& arg_version, const ResolveTask& arg_context);
    void mf_handleCurseForgeFile(const QJsonObject& arg_file, const ResolveTask& arg_context);
    void mf_finishInstallRun();
    void mf_cancelInstall();

    //Modpack pipeline
    void mf_onModpackVersionReply(const QByteArray& arg_data);
    void mf_startModpackExtract();
    void mf_onModpackExtracted();
    bool mf_queueModrinthPackFiles(const QJsonObject& arg_index);
    bool mf_queueCurseForgePackFiles(const QJsonObject& arg_manifest);
    void mf_onModpackFilesReply(const QByteArray& arg_data);
    void mf_onModpackBlockedReply(const QByteArray& arg_data);
    void mf_applyModpackOverrides();
    void mf_failModpack(const QString& arg_message);
    QString mf_serverLoaderName() const;
    bool mf_serverBusy() const;

    //Hopper's own files, which a pack must never overwrite
    static bool mf_isProtectedPath(const QString& arg_relativePath);

    //Update pipeline
    void mf_pumpUpdates();
    void mf_onUpdateReply(const QByteArray& arg_data);
    void mf_finishUpdates();

    //Imported jar metadata pipeline
    void mf_scheduleMetadataEnrichment();
    void mf_startMetadataEnrichment();
    void mf_beginMetadataFileLookup(const QList<MetadataCandidate>& arg_candidates, int arg_generation);
    void mf_pumpMetadataFileLookup();
    void mf_pumpMetadataProjectLookup();
    void mf_applyMetadata();
    void mf_resetMetadata(bool arg_allowRetry);

    //Helpers
    QString mf_contentDir() const;
    QString mf_projectVersionsUrl(const QString& arg_projectId) const;
    bool mf_alreadyInstalled(const QString& arg_projectId) const;
    void mf_writeSidecarEntry(const DownloadTask& arg_task);
    void mf_removeSidecarEntry(const QString& arg_baseFileName);
    static QString mf_pickVersionFromArray(const QJsonArray& arg_versions, QJsonObject* argp_out);
    static bool mf_isCurseForge(const QString& arg_source);

    //Moves every file under arg_sourceDir into arg_destDir, overwriting;
    //safe to run off the UI thread
    static bool mf_mergeDirectory(const QString& arg_sourceDir, const QString& arg_destDir, QString* argp_error);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    ModBrowserModel* mp_browserModel = nullptr;
    InstalledModsModel* mp_installedModel = nullptr;

    //Install state machine
    QPointer<NetworkTicket> mp_installTicket;
    ePhase m_phase = ePhase::IDLE;
    QList<ResolveTask> m_resolveQueue;
    QList<DownloadTask> m_downloadQueue;
    ResolveTask m_currentResolve;
    DownloadTask m_currentDownload;
    QSet<QString> m_seenProjects;
    bool m_installActive = false;
    int m_installCompleted = 0;
    int m_installTotal = 0;
    QString m_installCurrentName;
    int m_installGeneration = 0;
    ModpackState m_modpack;
    int m_modpackWorkers = 0;   //Extract or merge threads still running

    //Update-check state machine
    QPointer<NetworkTicket> mp_updateTicket;
    QList<UpdateTask> m_updateQueue;
    UpdateTask m_currentUpdate;
    bool m_checkingUpdates = false;

    //Imported jars are matched by SHA-1, then enriched with project metadata
    QPointer<NetworkTicket> mp_metadataTicket;
    QStringList m_metadataHashQueue;
    QMultiHash<QString, MetadataCandidate> m_metadataCandidates;
    QHash<QString, QJsonObject> m_metadataVersionsByFile;
    QStringList m_metadataProjectQueue;
    QHash<QString, QJsonObject> m_metadataProjects;
    QSet<QString> m_metadataAttemptedFiles;
    QSet<QString> m_metadataRunAttemptKeys;
    int m_metadataFailures = 0;
    int m_metadataLookups = 0;
    bool m_metadataScheduled = false;
    bool m_metadataBusy = false;
    int m_metadataGeneration = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void installStateChanged();
    void installFinished();
    void checkingUpdatesChanged();
    void modsChanged();
    void errorOccurred(const QString& arg_message);

    //arg_blockedFiles: [{ name, url }] to download by hand from CurseForge
    void modpackInstalled(const QString& arg_title, const QVariantList& arg_blockedFiles);
};
