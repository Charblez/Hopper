//---------------------------------------------------------------------------
// Filename: PlayerSkins.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerSkins.h"
//---------------------------------------------------------------------------

#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QSaveFile>
#include <QThread>

#include "src/core/FileSystemStager.h"
#include "src/core/Logging.h"
#include "src/network/NetworkAccessManager.h"
#include "src/players/PlayerIdentity.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define SKIN_URL "https://crafthead.net/skin/"
#define REFRESH_AFTER_MS (7LL * 24 * 60 * 60 * 1000)
#define RETRY_AFTER_MS (10 * 60 * 1000)
#define WORKER_WAIT_MS 2000

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    //Only the two sizes Minecraft uses, checked before decoding anything
    QImage sf_readSkin(QIODevice& arg_device)
    {
        QImageReader reader(&arg_device, "png");
        const QSize size = reader.size();
        if(size != QSize(64, 64) && size != QSize(64, 32)) return {};
        return reader.read();
    }

    //The slim model leaves the last columns of the right arm unused
    bool sf_isSlim(const QImage& arg_skin)
    {
        return arg_skin.height() == 64 && arg_skin.pixelColor(54, 25).alpha() == 0;
    }

    QString sf_skinPath(const QString& arg_cacheDir, const QString& arg_uuid)
    {
        return QDir(arg_cacheDir).filePath(arg_uuid + QStringLiteral(".png"));
    }

    bool sf_loadSkinFromFile(const QString& arg_path, PlayerSkins::Skin& arg_skin,
                             qint64& arg_lastModifiedMs, bool& arg_fresh)
    {
        QFile file(arg_path);
        if(!file.open(QIODevice::ReadOnly)) return false;
        const QImage image = sf_readSkin(file);
        if(image.isNull()) return false;

        arg_lastModifiedMs = QFileInfo(file).lastModified().toMSecsSinceEpoch();
        arg_fresh = (QDateTime::currentMSecsSinceEpoch() - arg_lastModifiedMs) < REFRESH_AFTER_MS;

        //The time makes a refreshed skin a new address, past the image cache
        QUrl url = QUrl::fromLocalFile(file.fileName());
        url.setQuery(QStringLiteral("v=") + QString::number(arg_lastModifiedMs));
        arg_skin = {url, sf_isSlim(image)};
        return true;
    }
}

//---------------------------------------------------------------------------
// Shared Instance
//---------------------------------------------------------------------------
PlayerSkins& PlayerSkins::shared()
{
    static PlayerSkins instance;
    return instance;
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
PlayerSkins::PlayerSkins(QObject* argp_parent)
    : PlayerSkins(SKIN_URL, FileSystemStager::directoryPath("cache") + "/player_skins", argp_parent) {}

PlayerSkins::PlayerSkins(const QString& arg_baseUrl, const QString& arg_cacheDir, QObject* argp_parent)
    : QObject(argp_parent), m_baseUrl(arg_baseUrl), m_cacheDir(arg_cacheDir) {}

PlayerSkins::~PlayerSkins()
{
    m_diskJobs.clear();
    if(m_cancel)
    {
        m_cancel->store(true, std::memory_order_relaxed);
        m_cancel.reset();
    }
    if(mp_diskThread)
    {
        if(!mp_diskThread->wait(WORKER_WAIT_MS))
            qCWarning(FS) << "PlayerSkins disk worker did not stop within" << WORKER_WAIT_MS << "ms";
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void PlayerSkins::request(const QString& arg_uuid)
{
    const QString uuid = PlayerIdentity::normalizedUuid(arg_uuid);
    if(!PlayerIdentity::isMojangAccount(uuid) || m_downloading.contains(uuid)) return;

    const auto cached = m_skins.find(uuid);
    if(cached != m_skins.end())
    {
        m_skinOrder.splice(m_skinOrder.end(), m_skinOrder, cached->lruIt);
        const bool fresh = (QDateTime::currentMSecsSinceEpoch() - cached->lastModifiedMs) < REFRESH_AFTER_MS;
        if(fresh || mf_isFailedRecently(uuid)) return;
        mf_download(uuid);
        return;
    }

    if(!m_checkingDisk.contains(uuid)) mf_enqueueDiskCheck(uuid);
}

PlayerSkins::Skin PlayerSkins::skin(const QString& arg_uuid) const
{
    const auto it = m_skins.constFind(arg_uuid);
    return it == m_skins.constEnd() ? Skin{} : it->skin;
}

int PlayerSkins::cachedCount() const { return m_skins.size(); }
int PlayerSkins::failedCount() const { return m_failed.size(); }

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void PlayerSkins::mf_cacheSkin(const QString& arg_uuid, const Skin& arg_skin, qint64 arg_lastModifiedMs)
{
    auto it = m_skins.find(arg_uuid);
    if(it != m_skins.end())
    {
        it->skin = arg_skin;
        it->lastModifiedMs = arg_lastModifiedMs;
        m_skinOrder.splice(m_skinOrder.end(), m_skinOrder, it->lruIt);
        return;
    }

    m_skinOrder.push_back(arg_uuid);
    m_skins.insert(arg_uuid, {arg_skin, arg_lastModifiedMs, std::prev(m_skinOrder.end())});

    while(m_skins.size() > MAX_SKINS)
    {
        const QString oldest = m_skinOrder.front();
        m_skinOrder.pop_front();
        m_skins.remove(oldest);
    }
}

void PlayerSkins::mf_recordFailure(const QString& arg_uuid)
{
    auto it = m_failed.find(arg_uuid);
    if(it != m_failed.end())
    {
        it->timer.restart();
        m_failedOrder.splice(m_failedOrder.end(), m_failedOrder, it->lruIt);
        return;
    }

    if(m_failed.size() >= MAX_FAILED)
    {
        for(auto orderIt = m_failedOrder.begin(); orderIt != m_failedOrder.end();)
        {
            const auto entryIt = m_failed.constFind(*orderIt);
            if(entryIt == m_failed.constEnd() || entryIt->timer.hasExpired(RETRY_AFTER_MS))
            {
                if(entryIt != m_failed.constEnd()) m_failed.erase(entryIt);
                orderIt = m_failedOrder.erase(orderIt);
            }
            else ++orderIt;
        }
        while(m_failed.size() >= MAX_FAILED)
        {
            const QString oldest = m_failedOrder.front();
            m_failedOrder.pop_front();
            m_failed.remove(oldest);
        }
    }

    QElapsedTimer timer;
    timer.start();
    m_failedOrder.push_back(arg_uuid);
    m_failed.insert(arg_uuid, {timer, std::prev(m_failedOrder.end())});
}

void PlayerSkins::mf_clearFailure(const QString& arg_uuid)
{
    const auto it = m_failed.find(arg_uuid);
    if(it == m_failed.end()) return;
    m_failedOrder.erase(it->lruIt);
    m_failed.erase(it);
}

bool PlayerSkins::mf_isFailedRecently(const QString& arg_uuid) const
{
    const auto it = m_failed.constFind(arg_uuid);
    return it != m_failed.constEnd() && !it->timer.hasExpired(RETRY_AFTER_MS);
}

void PlayerSkins::mf_enqueueDiskCheck(const QString& arg_uuid)
{
    m_checkingDisk.insert(arg_uuid);
    m_diskJobs.append({arg_uuid, {}, false});
    mf_pumpDiskJobs();
}

void PlayerSkins::mf_enqueueStore(const QString& arg_uuid, const QByteArray& arg_data)
{
    if(arg_data.size() > MAX_BYTES)
    {
        qCWarning(NETWORK) << "Skipped the skin of" << arg_uuid << "exceeds max size";
        mf_recordFailure(arg_uuid);
        return;
    }
    m_diskJobs.append({arg_uuid, arg_data, true});
    mf_pumpDiskJobs();
}

void PlayerSkins::mf_pumpDiskJobs()
{
    if(mp_diskThread || m_diskJobs.isEmpty()) return;

    const QList<DiskJob> batch = std::move(m_diskJobs);
    m_diskJobs.clear();
    const QString cacheDir = m_cacheDir;
    auto cancel = std::make_shared<std::atomic_bool>(false);
    m_cancel = cancel;
    auto results = std::make_shared<QList<DiskResult>>();
    results->reserve(batch.size());

    QThread* p_worker = QThread::create([batch, cacheDir, cancel, results]()
    {
        for(const DiskJob& job : batch)
        {
            if(cancel->load(std::memory_order_relaxed)) return;

            DiskResult result;
            result.uuid = job.uuid;
            result.stored = job.store;
            const QString path = sf_skinPath(cacheDir, job.uuid);

            if(job.store)
            {
                QBuffer buffer;
                buffer.setData(job.data);
                buffer.open(QIODevice::ReadOnly);

                QSaveFile file(path);
                const bool ok = job.data.size() <= MAX_BYTES && !sf_readSkin(buffer).isNull()
                                && QDir().mkpath(cacheDir) && file.open(QIODevice::WriteOnly)
                                && file.write(job.data) == job.data.size() && file.commit();
                if(ok) result.found = sf_loadSkinFromFile(path, result.skin, result.lastModifiedMs, result.fresh);
                else result.error = file.errorString();
            }
            else
            {
                result.found = sf_loadSkinFromFile(path, result.skin, result.lastModifiedMs, result.fresh);
            }
            results->append(result);
        }
    });

    mp_diskThread = p_worker;
    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    QObject::connect(p_worker, &QThread::finished, this, [this, p_worker, cancel, results]()
    {
        if(mp_diskThread == p_worker) mp_diskThread = nullptr;
        if(m_cancel == cancel) m_cancel.reset();
        if(cancel->load(std::memory_order_relaxed)) return;

        for(const DiskResult& result : std::as_const(*results)) mf_applyDiskResult(result);
        mf_pumpDiskJobs();
    });
    p_worker->start();
}

void PlayerSkins::mf_applyDiskResult(const DiskResult& arg_result)
{
    if(arg_result.stored)
    {
        if(!arg_result.found)
        {
            qCWarning(NETWORK) << "Skipped the skin of" << arg_result.uuid << arg_result.error;
            mf_recordFailure(arg_result.uuid);
            return;
        }
        mf_clearFailure(arg_result.uuid);
        mf_cacheSkin(arg_result.uuid, arg_result.skin, arg_result.lastModifiedMs);
        emit ready(arg_result.uuid);
        return;
    }

    m_checkingDisk.remove(arg_result.uuid);
    if(arg_result.found)
    {
        mf_cacheSkin(arg_result.uuid, arg_result.skin, arg_result.lastModifiedMs);
        emit ready(arg_result.uuid);
    }

    if(mf_isFailedRecently(arg_result.uuid) || m_downloading.contains(arg_result.uuid)) return;
    if(!arg_result.fresh) mf_download(arg_result.uuid);
}

void PlayerSkins::mf_download(const QString& arg_uuid)
{
    m_downloading.insert(arg_uuid);
    QPointer<NetworkTicket> p_ticket = NetworkAccessManager::instance().fetchData(m_baseUrl + arg_uuid, nullptr,
                                                                                 NetworkTicket::LOW);

    const auto fail = [this, arg_uuid]()
    {
        m_downloading.remove(arg_uuid);
        mf_recordFailure(arg_uuid);
    };
    QObject::connect(p_ticket, &NetworkTicket::progress, this, [p_ticket](qint64 arg_received, qint64)
    {
        if(p_ticket && arg_received > MAX_BYTES) p_ticket->cancel();
    });
    QObject::connect(p_ticket, &NetworkTicket::failed, this, fail);
    QObject::connect(p_ticket, &NetworkTicket::cancelled, this, fail);
    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, arg_uuid](const QByteArray& arg_data)
    {
        m_downloading.remove(arg_uuid);
        mf_enqueueStore(arg_uuid, arg_data);
    });
}
