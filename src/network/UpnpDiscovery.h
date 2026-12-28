//---------------------------------------------------------------------------
// Filename: UpnpDiscovery.h
// Author: Charles Bassani
// Description: Finds UPnP gateways that can forward ports. Blocking;
//              run it on a worker thread.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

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
    //Port forwarding services, most capable first per gateway. When empty,
    //arg_error says why.
    QList<UpnpService> services(QStringList& arg_details, QString& arg_error);
}
