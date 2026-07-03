//---------------------------------------------------------------------------
// Filename: NetworkConnectionManager.h
// Author: Charles Bassani
// Description: Watches internet connection state
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class NetworkConnectionManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(eNetworkConnectionState connectionState READ connectionState NOTIFY connectionStateChanged)

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    NetworkConnectionManager(const NetworkConnectionManager&) = delete;
    NetworkConnectionManager(NetworkConnectionManager&&) = delete;
    NetworkConnectionManager& operator=(const NetworkConnectionManager&) = delete;
    NetworkConnectionManager& operator=(NetworkConnectionManager&&) = delete;
    static NetworkConnectionManager& instance();

    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum class eNetworkConnectionState
    {
        ONLINE = 0,
        AWAITING_LOGIN,
        LOCAL,
        OFFLINE
    };
    Q_ENUM(eNetworkConnectionState)

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void init();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    const eNetworkConnectionState connectionState() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit NetworkConnectionManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_setConnectionState();

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    eNetworkConnectionState m_connectionState = NetworkConnectionManager::eNetworkConnectionState::OFFLINE;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void connectionStateChanged();
    void appOnline();
    void appOffline();
};