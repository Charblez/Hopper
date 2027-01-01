//---------------------------------------------------------------------------
// Filename: UpnpHttp.h
// Author: Charles Bassani
// Description: Blocking HTTP requests to UPnP devices on the local
//              network. Run them on a worker thread.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>
#include <QUrl>
#include <atomic>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct UpnpHttpResponse
{
    int status = 0;
    QByteArray body;
    QString error;
};

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace UpnpHttp
{
    static constexpr qint64 MAX_RESPONSE_BYTES = 512 * 1024;

    UpnpHttpResponse send(const QUrl& arg_url,
                          const QByteArray& arg_method,
                          const QList<QPair<QByteArray, QByteArray>>& arg_headers = {},
                          const QByteArray& arg_body = {},
                          const std::atomic_bool* argp_cancel = nullptr);
}
