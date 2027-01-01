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
#include <QVariant>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define HTTP_TIMEOUT_MS 5000
#define CANCEL_POLL_MS 50

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
UpnpHttpResponse UpnpHttp::send(const QUrl& arg_url,
                                const QByteArray& arg_method,
                                const QList<QPair<QByteArray, QByteArray>>& arg_headers,
                                const QByteArray& arg_body,
                                const std::atomic_bool* argp_cancel)
{
    UpnpHttpResponse response;
    if(argp_cancel && argp_cancel->load())
    {
        response.error = QObject::tr("UPnP request was cancelled.");
        return response;
    }
    if(!arg_url.isValid() || arg_url.scheme().compare(QLatin1String("http"), Qt::CaseInsensitive) != 0)
    {
        response.error = QObject::tr("The router returned an invalid control address.");
        return response;
    }

    //Routers are on the LAN; a system proxy can't reach them. Disable
    //redirects so a device cannot bounce Hopper to an external or foreign URL.
    QNetworkAccessManager manager;
    manager.setProxy(QNetworkProxy::NoProxy);
    manager.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);

    QNetworkRequest request(arg_url);
    request.setRawHeader("User-Agent", "Hopper/" HOPPER_VERSION " UPnP");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    for(const auto& header : arg_headers) request.setRawHeader(header.first, header.second);

    QNetworkReply* p_reply = arg_method == "GET" ? manager.get(request)
                                                 : manager.sendCustomRequest(request, arg_method, arg_body);
    QEventLoop loop;
    QTimer timeout;
    QTimer cancelPoll;
    timeout.setSingleShot(true);
    cancelPoll.setInterval(CANCEL_POLL_MS);

    bool tooLarge = false;
    bool cancelled = false;
    QByteArray body;

    auto readBounded = [p_reply, &body, &tooLarge, &loop]()
    {
        if(tooLarge) return;
        const qint64 available = p_reply->bytesAvailable();
        if(available > MAX_RESPONSE_BYTES - body.size())
        {
            tooLarge = true;
            loop.quit();
            return;
        }
        const QByteArray chunk = p_reply->readAll();
        if(chunk.size() > MAX_RESPONSE_BYTES - body.size())
        {
            tooLarge = true;
            loop.quit();
            return;
        }
        body.append(chunk);
    };

    QObject::connect(p_reply, &QNetworkReply::readyRead, &loop, readBounded);
    QObject::connect(p_reply, &QNetworkReply::metaDataChanged, &loop, [p_reply, &tooLarge, &loop]()
    {
        bool ok = false;
        const qint64 contentLength = p_reply->header(QNetworkRequest::ContentLengthHeader).toLongLong(&ok);
        if(ok && contentLength > MAX_RESPONSE_BYTES)
        {
            tooLarge = true;
            loop.quit();
        }
    });
    QObject::connect(p_reply, &QNetworkReply::finished, &loop, [&readBounded, &loop]()
    {
        readBounded();
        loop.quit();
    });
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    if(argp_cancel)
    {
        QObject::connect(&cancelPoll, &QTimer::timeout, &loop, [argp_cancel, &cancelled, &loop]()
        {
            if(!argp_cancel->load()) return;
            cancelled = true;
            loop.quit();
        });
        cancelPoll.start();
    }

    timeout.start(HTTP_TIMEOUT_MS);
    loop.exec();

    if(cancelled)
    {
        response.error = QObject::tr("UPnP request was cancelled.");
        p_reply->abort();
    }
    else if(tooLarge)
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
        const QUrl redirectTarget = p_reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
        if((response.status >= 300 && response.status < 400) || redirectTarget.isValid())
        {
            response.error = QObject::tr("The router redirected the UPnP request, which isn't allowed.");
        }
        else
        {
            response.body = body;
            //SOAP faults arrive as HTTP 500 with a body worth reading
            if(p_reply->error() != QNetworkReply::NoError && response.body.isEmpty())
                response.error = p_reply->errorString();
        }
    }
    delete p_reply;
    return response;
}
