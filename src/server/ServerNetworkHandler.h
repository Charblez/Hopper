//---------------------------------------------------------------------------
// Filename: ServerNetworkHandler.h
// Author: Charles Bassani
// Description: Resolves the address players join with and manages the
//              UPnP rules that make it reachable
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>

#include "../network/UpnpHandler.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Server;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerNetworkHandler : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerNetworkHandler(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Port from server.properties: the default when the key is absent, 0 when
    //the file or the value is unusable
    static int port(const Server& arg_server);

    //External address once UPnP reported one, otherwise the LAN address
    QString address(const Server& arg_server) const;
    bool hasPublicAddress(const QString& arg_id) const;

    bool isMapped(const QString& arg_id) const;
    bool isBusy(const QString& arg_id) const;
    void addRule(const Server& arg_server);
    void removeRule(const QString& arg_id, const Server* argp_server);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    UpnpHandler m_upnpHandler;
    QHash<QString, QString> m_externalAddresses;
    QHash<QString, quint16> m_mappedPorts;
    QSet<QString> m_busyServers;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void networkChanged(const QString& arg_id);
    void ruleFinished(const QString& arg_id, bool arg_success, const QString& arg_message);
};
