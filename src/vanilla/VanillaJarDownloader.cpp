//---------------------------------------------------------------------------
// Filename: VanillaJarDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VanillaJarDownloader.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

#include "src/core/Logging.h"
#include "src/network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define VANILLA_MANIFEST_API "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
VanillaJarDownloader::VanillaJarDownloader(QObject *argp_parent)
    : FlavorJarDownloader_Base(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void VanillaJarDownloader::download(const QString &arg_version,
                                    const QString &arg_destination,
                                    const FlavorInfo &arg_flavorInfo)
{
    if(m_downloading)
    {
        qCWarning(CORE) << "Downloader already in use";
        return;
    }

    m_downloading = true;
    mp_ticket = NetworkAccessManager::instance().fetchData(VANILLA_MANIFEST_API);

    QObject::connect(mp_ticket, &NetworkTicket::done,
                     this, [this, arg_destination, arg_version](const QByteArray& arg_manifest)
                     { mf_onVanillaManifestFetched(arg_manifest, arg_destination, arg_version); });
    QObject::connect(mp_ticket, &NetworkTicket::failed,
                     this, &VanillaJarDownloader::ms_onFetchFailed);
}

void VanillaJarDownloader::cancel()
{
    if(mp_ticket)
    {
        mp_ticket->disconnect();
        mp_ticket->cancel();
        mp_ticket->deleteLater();
    }
    m_downloading = false;
    emit jarDownloadCancelled();
}

bool VanillaJarDownloader::isDownloading()
{
    return m_downloading;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void VanillaJarDownloader::mf_onVanillaManifestFetched(const QByteArray &arg_manifest,
                                                       const QString& arg_destination,
                                                       const QString& arg_version)
{
    QJsonDocument doc = QJsonDocument::fromJson(arg_manifest);

    if(doc.isEmpty())
    {
        qCWarning(CORE) << "Vanilla manifest contained an empty document";
        m_downloading = false;
        emit jarDownloadFailed("Vanilla manifest contained an empty document");
        return;
    }

    if(!doc.isObject())
    {
        qCWarning(CORE) << "Vanilla manifest is not an object";
        m_downloading = false;
        emit jarDownloadFailed("Vanilla manifest is not an object");
        return;
    }

    QJsonObject root = doc.object();

    if(!root.contains("versions"))
    {
        qCWarning(CORE) << "Vanilla manifest invalid: Missing key -> messages";
        m_downloading = false;
        emit jarDownloadFailed("Vanilla manifest invalid: Missing key -> messages");
        return;
    }

    if(!root.value("versions").isArray())
    {
        qCWarning(CORE) << "Vanilla manifest versions value is not an array";
        m_downloading = false;
        emit jarDownloadFailed("Vanilla manifest versions value is not an array");
        return;
    }

    QJsonArray versionsArr = root.value("versions").toArray();

    QStringList requiredKeys = {
        "id", "url"
    };

    for(const QJsonValue& val : versionsArr)
    {
        if(!val.isObject())
        {
            qCWarning(CORE) << "Vanilla manifest version value is not an object";
            m_downloading = false;
            emit jarDownloadFailed("Vanilla manifest version value is not an object");
            return;
        }

        QJsonObject versionObj = val.toObject();
        for(const QString& key : requiredKeys)
        {
            if(!versionObj.contains(key) || versionObj.value(key).isNull())
            {
                qCWarning(CORE) << "Vanilla manifest version value invalid: Missing key -> " + key;
                m_downloading = false;
                emit jarDownloadFailed("Vanilla manifest version value invalid: Missing key -> " + key);
                return;
            }
        }

        QString version = versionObj.value("id").toString();
        if(version != arg_version) continue;
        else
        {
            QString url = versionObj.value("url").toString();
            mp_ticket = NetworkAccessManager::instance().fetchData(url);

            QObject::connect(mp_ticket, &NetworkTicket::done,
                             this, [this, arg_destination](const QByteArray& arg_manifest)
                             { mf_onVersionManifestFetched(arg_manifest, arg_destination); });
            QObject::connect(mp_ticket, &NetworkTicket::failed,
                             this, &VanillaJarDownloader::ms_onFetchFailed);

            return;
        }
    }

    qCWarning(CORE) << "Couldn't find matching vanilla version jar to download";
    emit jarDownloadFailed("Couldn't find matching vanilla version jar to download");
}

void VanillaJarDownloader::mf_onVersionManifestFetched(const QByteArray &arg_manifest, const QString &arg_destination)
{
    QJsonDocument doc = QJsonDocument::fromJson(arg_manifest);

    if(doc.isEmpty())
    {
        qCWarning(CORE) << "Vanilla version manifest contained an empty document";
        m_downloading = false;
        emit jarDownloadFailed("Vanilla version manifest contained an empty document");
        return;
    }

    if(!doc.isObject())
    {
        qCWarning(CORE) << "Vanilla version manifest is not an object";
        m_downloading = false;
        emit jarDownloadFailed("Vanilla version manifest is not an object");
        return;
    }

    QJsonObject root = doc.object();

    if(!root.contains("downloads"))
    {
        qCWarning(CORE) << "Vanilla version manifest invalid: Missing key -> downloads";
        m_downloading = false;
        emit jarDownloadFailed("Vanilla version manifest invalid: Missing key -> downloads");
        return;
    }

    QJsonObject downloadsObj = root.value("downloads").toObject();

    if(!downloadsObj.contains("server"))
    {
        qCWarning(CORE) << "Vanilla version downloads object invalid: Missing key -> server";
        m_downloading = false;
        emit jarDownloadFailed("Vanilla version downloads object invalid: Missing key -> server");
        return;
    }

    QJsonObject serverObj = downloadsObj.value("server").toObject();

    if(!serverObj.contains("url"))
    {
        qCWarning(CORE) << "Vanilla version server object invalid: Missing key -> url";
        m_downloading = false;
        emit jarDownloadFailed("Vanilla version server object invalid: Missing key -> url");
        return;
    }

    QString url = serverObj.value("url").toString();

    QFile* p_file = new QFile(arg_destination);
    mp_ticket = NetworkAccessManager::instance().fetchData(url, p_file);
    p_file->setParent(mp_ticket);

    QObject::connect(mp_ticket, &NetworkTicket::written,
                     this, &VanillaJarDownloader::ms_onJarDownloaded);
    QObject::connect(mp_ticket, &NetworkTicket::failed,
                     this, &VanillaJarDownloader::ms_onFetchFailed);
    QObject::connect(mp_ticket, &NetworkTicket::progress,
                     this, &VanillaJarDownloader::ms_onProgressChanged);
}

//-----------------------------------------------------------------------
// Private Slots
//-----------------------------------------------------------------------
void VanillaJarDownloader::ms_onProgressChanged(qint64 arg_received, qint64 arg_total)
{
    emit progress(arg_received, arg_total);
}

void VanillaJarDownloader::ms_onJarDownloaded()
{
    m_downloading = false;
    emit jarDownloaded();
}

void VanillaJarDownloader::ms_onFetchFailed(const QString &arg_reason)
{
    m_downloading = false;
    emit jarDownloadFailed(arg_reason);
}
