//---------------------------------------------------------------------------
// Filename: FlavorManifestHandler_Base.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FlavorManifestHandler_Base.h"
//---------------------------------------------------------------------------

#include "src/core/Logging.h"
#include "src/database/DatabaseManager.h"
#include "src/network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void FlavorManifestHandler_Base::updateManifest()
{
    if(m_updating) return;
    m_updating = true;

    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(mf_manifestUrl());

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this](const QByteArray& arg_data)
    {
        QList<VersionInfo> versions;
        QString error;
        if(!parseManifest(arg_data, versions, error))
        {
            mf_failUpdate(error);
            return;
        }

        if(versions.isEmpty())
        {
            mf_failUpdate(flavorName() + " manifest listed no versions");
            return;
        }

        if(!DatabaseManager::instance().replaceVersionList(flavor(), versions))
        {
            mf_failUpdate("Couldn't store " + flavorName() + " manifest to database");
            return;
        }

        m_updating = false;
        qCDebug(CORE) << flavorName() << "manifest stored:" << versions.size() << "versions";
        emit manifestUpdated();
    }, Qt::SingleShotConnection);

    QObject::connect(p_ticket, &NetworkTicket::failed,
                     this, &FlavorManifestHandler_Base::mf_failUpdate,
                     Qt::SingleShotConnection);
}

void FlavorManifestHandler_Base::fetchSecondaries(const QString& arg_version)
{
    const QString url = mf_secondariesUrl(arg_version);
    if(url.isEmpty())
    {
        emit secondariesFetched(arg_version, {});
        return;
    }

    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(url, nullptr, NetworkTicket::HIGH);

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, arg_version](const QByteArray& arg_data)
    {
        QStringList secondaries;
        QString error;
        if(parseSecondaries(arg_data, arg_version, secondaries, error))
            emit secondariesFetched(arg_version, secondaries);
        else
            emit secondariesFetchFailed(arg_version, error);
    }, Qt::SingleShotConnection);

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, arg_version](const QString& arg_reason)
    {
        emit secondariesFetchFailed(arg_version, arg_reason);
    }, Qt::SingleShotConnection);
}

bool FlavorManifestHandler_Base::parseSecondaries(const QByteArray& arg_data,
                                                  const QString& arg_version,
                                                  QStringList& arg_secondaries,
                                                  QString& arg_error) const
{
    Q_UNUSED(arg_data)
    Q_UNUSED(arg_version)
    Q_UNUSED(arg_error)
    arg_secondaries.clear();
    return true;
}

QString FlavorManifestHandler_Base::mf_secondariesUrl(const QString& arg_version) const
{
    Q_UNUSED(arg_version)
    return {};
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void FlavorManifestHandler_Base::mf_failUpdate(const QString& arg_reason)
{
    m_updating = false;
    qCWarning(NETWORK) << flavorName() << "manifest update failed:" << arg_reason;
    emit manifestUpdateFailed(arg_reason);
}
