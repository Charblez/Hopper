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
#include <QPointer>
#include <QSaveFile>

#include "src/core/FileSystemStager.h"
#include "src/core/Logging.h"
#include "src/network/NetworkAccessManager.h"
#include "src/players/PlayerIdentity.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define SKIN_URL "https://crafthead.net/skin/"
#define REFRESH_AFTER_DAYS 7
#define RETRY_AFTER_MS (10 * 60 * 1000)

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
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
PlayerSkins::PlayerSkins(QObject* argp_parent)
    : PlayerSkins(SKIN_URL, FileSystemStager::directoryPath("cache") + "/player_skins", argp_parent) {}

PlayerSkins::PlayerSkins(const QString& arg_baseUrl, const QString& arg_cacheDir, QObject* argp_parent)
    : QObject(argp_parent), m_baseUrl(arg_baseUrl), m_cacheDir(arg_cacheDir) {}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void PlayerSkins::request(const QString& arg_uuid)
{
    const QString uuid = PlayerIdentity::normalizedUuid(arg_uuid);
    if(!PlayerIdentity::isMojangAccount(uuid) || m_downloading.contains(uuid)) return;

    if(!m_skins.contains(uuid) && mf_loadCached(uuid)) emit ready(uuid);

    //A failed download isn't repeated every time a row scrolls into view
    const auto failed = m_failed.constFind(uuid);
    if(failed != m_failed.constEnd() && !failed->hasExpired(RETRY_AFTER_MS)) return;

    const QFileInfo cached(mf_path(uuid));
    const bool fresh = m_skins.contains(uuid)
                       && cached.lastModified().daysTo(QDateTime::currentDateTime()) < REFRESH_AFTER_DAYS;
    if(!fresh) mf_download(uuid);
}

PlayerSkins::Skin PlayerSkins::skin(const QString& arg_uuid) const
{
    return m_skins.value(arg_uuid);
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QString PlayerSkins::mf_path(const QString& arg_uuid) const
{
    return QDir(m_cacheDir).filePath(arg_uuid + ".png");
}

bool PlayerSkins::mf_loadCached(const QString& arg_uuid)
{
    QFile file(mf_path(arg_uuid));
    if(!file.open(QIODevice::ReadOnly)) return false;
    const QImage image = sf_readSkin(file);
    if(image.isNull()) return false;

    //The time makes a refreshed skin a new address, past the image cache
    QUrl url = QUrl::fromLocalFile(file.fileName());
    url.setQuery("v=" + QString::number(QFileInfo(file).lastModified().toMSecsSinceEpoch()));
    m_skins.insert(arg_uuid, {url, sf_isSlim(image)});
    return true;
}

void PlayerSkins::mf_download(const QString& arg_uuid)
{
    m_downloading.insert(arg_uuid);
    QPointer<NetworkTicket> p_ticket = NetworkAccessManager::instance().fetchData(m_baseUrl + arg_uuid, nullptr,
                                                                                 NetworkTicket::LOW);

    const auto fail = [this, arg_uuid]()
    {
        m_downloading.remove(arg_uuid);
        m_failed[arg_uuid].start();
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
        mf_store(arg_uuid, arg_data);
    });
}

void PlayerSkins::mf_store(const QString& arg_uuid, const QByteArray& arg_data)
{
    QBuffer buffer;
    buffer.setData(arg_data);
    buffer.open(QIODevice::ReadOnly);

    QSaveFile file(mf_path(arg_uuid));
    const bool stored = arg_data.size() <= MAX_BYTES && !sf_readSkin(buffer).isNull()
                        && QDir().mkpath(m_cacheDir) && file.open(QIODevice::WriteOnly)
                        && file.write(arg_data) == arg_data.size() && file.commit();
    if(!stored || !mf_loadCached(arg_uuid))
    {
        qCWarning(NETWORK) << "Skipped the skin of" << arg_uuid << file.errorString();
        m_failed[arg_uuid].start();
        return;
    }
    m_failed.remove(arg_uuid);
    emit ready(arg_uuid);
}
