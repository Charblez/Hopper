//---------------------------------------------------------------------------
// Filename: UpnpDiscovery.h
// Author: Charles Bassani
// Description: Finds UPnP gateways that can forward ports. Blocking;
//              run it on a worker thread.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHostAddress>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <atomic>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct UpnpService
{
    QUrl controlUrl;
    QString type;
    QString localIp;            //This computer, as seen from the gateway's network
    QString gateway;
};

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace UpnpDiscovery
{
    //True for RFC1918 private or non-metadata IPv4 link-local addresses
    bool isPrivateLanAddress(const QHostAddress& arg_address);

    //Validates a discovered description/control URL: http scheme, no userinfo,
    //literal IP matching arg_responder, and private LAN address (or loopback
    //only when explicitly enabled for local unit tests).
    bool isValidUrl(const QUrl& arg_url,
                    const QHostAddress& arg_responder,
                    bool arg_allowLoopback = false);

    //Parses UPnP device XML, keeping only WANIP/WANPPP services whose resolved
    //URLBase and controlURL pass isValidUrl against arg_responder.
    QList<UpnpService> parseServices(const QByteArray& arg_description,
                                     const QUrl& arg_locationUrl,
                                     const QHostAddress& arg_responder,
                                     const QString& arg_localIp,
                                     bool arg_allowLoopback = false);

    //Port forwarding services, most capable first per gateway. When empty,
    //arg_error says why.
    QList<UpnpService> services(QStringList& arg_details,
                                QString& arg_error,
                                const std::atomic_bool* argp_cancel = nullptr);
}
