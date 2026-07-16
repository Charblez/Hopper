//---------------------------------------------------------------------------
// Filename: VanillaManifestHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VanillaManifestHandler.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QStandardPaths>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "src/core/Logging.h"
#include "src/network/NetworkAccessManager.h"
#include "src/database/DatabaseManager.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define VANILLA_MANIFEST_API "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
VanillaManifestHandler::VanillaManifestHandler(QObject *argp_parent)
    : FlavorManifestHandler_Base(argp_parent) {};

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------

FlavorInfo::eFlavors VanillaManifestHandler::flavor() const
{
    return FlavorInfo::eFlavors::VANILLA;
}

void VanillaManifestHandler::updateManifest()
{
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(VANILLA_MANIFEST_API);

    QObject::connect(p_ticket, &NetworkTicket::done, this,
                     &VanillaManifestHandler::ms_onManifestFetched,
                     Qt::SingleShotConnection);
    QObject::connect(p_ticket, &NetworkTicket::failed, this,
                     &VanillaManifestHandler::ms_onManifestFetchFailed,
                     Qt::SingleShotConnection);
}

QStringList VanillaManifestHandler::fetchSecondaries(const QString &arg_version)
{
    return {};
}

//---------------------------------------------------------------------------
// Private Slots
//---------------------------------------------------------------------------
void VanillaManifestHandler::ms_onManifestFetched(const QByteArray &arg_data)
{
    QJsonDocument doc = QJsonDocument::fromJson(arg_data);

    if(doc.isEmpty())
    {
        qCWarning(CORE) << "Vanilla manifest contained an empty document";
        emit manifestUpdateFailed("Vanilla manifest contained an empty document");
        return;
    }

    if(!doc.isObject())
    {
        qCWarning(CORE) << "Vanilla manifest is not an object";
        emit manifestUpdateFailed("Vanilla manifest is not an object");
        return;
    }

    QJsonObject root = doc.object();

    if(!root.contains("versions"))
    {
        qCWarning(CORE) << "Vanilla manifest invalid: Missing key -> messages";
        emit manifestUpdateFailed("Vanilla manifest invalid: Missing key -> messages");
        return;
    }

    if(!root.value("versions").isArray())
    {
        qCWarning(CORE) << "Vanilla manifest versions value is not an array";
        emit manifestUpdateFailed("Vanilla manifest versions value is not an array");
        return;
    }

    QJsonArray versionsArr = root.value("versions").toArray();
    QList<VersionInfo> versionList;

    QStringList requiredKeys = {
        "id", "type", "releaseTime"
    };

    for(const QJsonValue& val : versionsArr)
    {
        if(!val.isObject())
        {
            qCWarning(CORE) << "Vanilla manifest version value is not an object";
            emit manifestUpdateFailed("Vanilla manifest version value is not an object");
            return;
        }

        QJsonObject versionObj = val.toObject();
        for(const QString& key : requiredKeys)
        {
            if(!versionObj.contains(key) || versionObj.value(key).isNull())
            {
                qCWarning(CORE) << "Vanilla manifest version value invalid: Missing key -> " + key;
                emit manifestUpdateFailed("Vanilla manifest version value invalid: Missing key -> " + key);
                return;
            }
        }

        VersionInfo info;

        QString releaseType = versionObj.value("type").toString();
        if(releaseType == "release") info.releaseType = VersionInfo::RELEASE;
        else if(releaseType == "snapshot") info.releaseType = VersionInfo::SNAPSHOT;
        else if(releaseType == "old_beta") info.releaseType = VersionInfo::OLD_BETA;
        else if(releaseType == "old_alpha") info.releaseType = VersionInfo::OLD_ALPHA;
        else info.releaseType = VersionInfo::CUSTOM;

        info.version = versionObj.value("id").toString();
        info.build = 0;
        info.releaseTime = QDateTime::fromString(versionObj.value("releaseTime").toString(), Qt::ISODate);

        versionList.append(info);
    }

    if(!DatabaseManager::instance().insertVersionList(FlavorInfo::VANILLA, versionList))
    {
        qCWarning(CORE) << "Couldn't store vanilla manifest to database";
        emit manifestUpdateFailed("Couldn't store vanilla manifest to database");
        return;
    }

    qCDebug(CORE) << "Vanilla manifest stored";
    emit manifestUpdated();
}

void VanillaManifestHandler::ms_onManifestFetchFailed(const QString& arg_reason)
{
    qCCritical(NETWORK) << arg_reason;
    emit manifestUpdateFailed(arg_reason);
}

