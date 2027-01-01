//---------------------------------------------------------------------------
// Filename: UpnpSoap.h
// Author: Charles Bassani
// Description: Calls actions on a UPnP gateway's port forwarding
//              service. Blocking; run it on a worker thread.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QList>
#include <QPair>
#include <QString>
#include <atomic>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
struct UpnpService;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct UpnpSoapResponse
{
    bool ok = false;
    int errorCode = 0;
    QString errorDescription;
    QHash<QString, QString> values;     //"New..." output arguments
};

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace UpnpSoap
{
    UpnpSoapResponse call(const UpnpService& arg_service,
                          const QString& arg_action,
                          const QList<QPair<QString, QString>>& arg_arguments = {},
                          const std::atomic_bool* argp_cancel = nullptr);
}
