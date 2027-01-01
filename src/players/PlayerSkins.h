//---------------------------------------------------------------------------
// Filename: PlayerSkins.h
// Author: Charles Bassani
// Description: Downloads and caches the skins of the players on screen
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <atomic>
#include <list>
#include <memory>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QThread;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerSkins : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct Skin
    {
        QUrl url;
        bool slim = false;    //Three pixel wide arms
    };

    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr int MAX_BYTES = 256 * 1024;
    static constexpr int MAX_SKINS = 256;
    static constexpr int MAX_FAILED = 512;

    //-----------------------------------------------------------------------
    // Shared Instance
    //-----------------------------------------------------------------------
    static PlayerSkins& shared();

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit PlayerSkins(QObject* argp_parent = nullptr);
    PlayerSkins(const QString& arg_baseUrl, const QString& arg_cacheDir, QObject* argp_parent = nullptr);
    ~PlayerSkins() override;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Uses the cached copy and downloads when it is missing or old. Ids that
    //aren't Mojang accounts have no skin to download.
    void request(const QString& arg_uuid);

    //Empty until ready() named the player
    Skin skin(const QString& arg_uuid) const;

    //Cached entry counts (for tests and diagnostics)
    int cachedCount() const;
    int failedCount() const;

private:
    //-----------------------------------------------------------------------
    // Private Types
    //-----------------------------------------------------------------------
    struct CacheEntry
    {
        Skin skin;
        qint64 lastModifiedMs = 0;
        std::list<QString>::iterator lruIt;
    };

    struct FailedEntry
    {
        QElapsedTimer timer;
        std::list<QString>::iterator lruIt;
    };

    struct DiskJob
    {
        QString uuid;
        QByteArray data;
        bool store = false;
    };

    struct DiskResult
    {
        QString uuid;
        bool stored = false;
        bool found = false;
        bool fresh = false;
        Skin skin;
        qint64 lastModifiedMs = 0;
        QString error;
    };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_cacheSkin(const QString& arg_uuid, const Skin& arg_skin, qint64 arg_lastModifiedMs);
    void mf_recordFailure(const QString& arg_uuid);
    void mf_clearFailure(const QString& arg_uuid);
    bool mf_isFailedRecently(const QString& arg_uuid) const;
    void mf_enqueueDiskCheck(const QString& arg_uuid);
    void mf_enqueueStore(const QString& arg_uuid, const QByteArray& arg_data);
    void mf_pumpDiskJobs();
    void mf_applyDiskResult(const DiskResult& arg_result);
    void mf_download(const QString& arg_uuid);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_baseUrl;
    QString m_cacheDir;
    QHash<QString, CacheEntry> m_skins;
    std::list<QString> m_skinOrder;
    QSet<QString> m_downloading;
    QSet<QString> m_checkingDisk;
    QHash<QString, FailedEntry> m_failed;
    std::list<QString> m_failedOrder;
    QList<DiskJob> m_diskJobs;
    QPointer<QThread> mp_diskThread;
    std::shared_ptr<std::atomic_bool> m_cancel;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void ready(const QString& arg_uuid);
};
