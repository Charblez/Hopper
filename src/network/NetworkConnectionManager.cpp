//---------------------------------------------------------------------------
// Filename: NetworkConnectionManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetworkConnectionManager.h"
//---------------------------------------------------------------------------

#include <QNetworkInformation>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
NetworkConnectionManager &NetworkConnectionManager::instance()
{
    static NetworkConnectionManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void NetworkConnectionManager::init()
{
    if(!QNetworkInformation::loadDefaultBackend())
    {
        qCWarning(CORE) << "Network information unavailable; continuing offline.";
        m_connectionState = eNetworkConnectionState::OFFLINE;
        emit connectionStateChanged();
        return;
    }

    mf_setConnectionState();

    QObject::connect(QNetworkInformation::instance(), &QNetworkInformation::reachabilityChanged, this, [this](){
        this->mf_setConnectionState();
        emit this->connectionStateChanged();
        if(m_connectionState == NetworkConnectionManager::eNetworkConnectionState::ONLINE) emit appOnline();
        else emit appOffline();
    });
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
const NetworkConnectionManager::eNetworkConnectionState NetworkConnectionManager::connectionState() const
{
    return m_connectionState;
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
NetworkConnectionManager::NetworkConnectionManager(QObject *argp_parent)
    : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void NetworkConnectionManager::mf_setConnectionState()
{
    QNetworkInformation* p_netInfo = QNetworkInformation::instance();

    switch(p_netInfo->reachability())
    {
    case QNetworkInformation::Reachability::Online:
        if(p_netInfo->isBehindCaptivePortal())
        {
            m_connectionState = eNetworkConnectionState::AWAITING_LOGIN;
            qCDebug(NETWORK) << "Network connection changed: Awaiting Login";
        }
        else
        {
            m_connectionState = eNetworkConnectionState::ONLINE;
            qCDebug(NETWORK) << "Network connection changed: Online";
        }
        return;

    case QNetworkInformation::Reachability::Site:
    case QNetworkInformation::Reachability::Local:
        m_connectionState = eNetworkConnectionState::LOCAL;
        qCDebug(NETWORK) << "Network connection changed: Local";
        return;

    case QNetworkInformation::Reachability::Disconnected:
    case QNetworkInformation::Reachability::Unknown:
    default:
        m_connectionState = eNetworkConnectionState::OFFLINE;
        qCDebug(NETWORK) << "Network connection changed: Offline";
        return;
    }
}
