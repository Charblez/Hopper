//---------------------------------------------------------------------------
// Filename: UpnpHttp.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "UpnpHttp.h"
//---------------------------------------------------------------------------

#include <QEventLoop>
#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define HTTP_TIMEOUT_MS 5000
#define MAX_RESPONSE_BYTES (2 * 1024 * 1024)

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
UpnpHttpResponse UpnpHttp::send(const QUrl& arg_url, const QByteArray& arg_method,
                                const QList<QPair<QByteArray, QByteArray>>& arg_headers,
                                const QByteArray& arg_body)
{
    UpnpHttpResponse response;
    if(!arg_url.isValid() || (arg_url.scheme() != "http" && arg_url.scheme() != "https"))
    {
        response.error = QObject::tr("The router returned an invalid control address.");
        return response;
    }

    //Routers are on the LAN; a system proxy can't reach them
    QNetworkAccessManager manager;
    manager.setProxy(QNetworkProxy::NoProxy);

    QNetworkRequest request(arg_url);
    request.setRawHeader("User-Agent", "Hopper/" HOPPER_VERSION " UPnP");
    for(const auto& header : arg_headers) request.setRawHeader(header.first, header.second);

    QNetworkReply* p_reply = arg_method == "GET" ? manager.get(request)
                                                 : manager.sendCustomRequest(request, arg_method, arg_body);
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(p_reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);

    //Stop downloading as soon as the reply is too large to be a router's
    bool tooLarge = false;
    QObject::connect(p_reply, &QNetworkReply::downloadProgress, &loop, [&loop, &tooLarge](qint64 arg_received)
    {
        if(arg_received <= MAX_RESPONSE_BYTES) return;
        tooLarge = true;
        loop.quit();
    });

    timeout.start(HTTP_TIMEOUT_MS);
    loop.exec();

    if(tooLarge)
    {
        response.error = QObject::tr("The router's response was unexpectedly large.");
        p_reply->abort();
    }
    else if(!p_reply->isFinished())
    {
        response.error = QObject::tr("The router didn't respond in time.");
        p_reply->abort();
    }
    else
    {
        response.status = p_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        response.body = p_reply->readAll();

        //SOAP faults arrive as HTTP 500 with a body worth reading
        if(p_reply->error() != QNetworkReply::NoError && response.body.isEmpty())
        {
            response.error = p_reply->errorString();
        }
    }
    delete p_reply;
    return response;
}
