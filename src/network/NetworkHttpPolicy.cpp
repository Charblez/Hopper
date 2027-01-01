//---------------------------------------------------------------------------
// Filename: NetworkHttpPolicy.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetworkHttpPolicy.h"
//---------------------------------------------------------------------------

#include <QSet>
#include <algorithm>

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    int sf_effectivePort(const QUrl& arg_url)
    {
        const int port = arg_url.port();
        if(port != -1) return port;
        const QString scheme = arg_url.scheme().toLower();
        if(scheme == QLatin1String("https")) return 443;
        if(scheme == QLatin1String("http")) return 80;
        return -1;
    }

    bool sf_isSensitiveHeader(const QByteArray& arg_name)
    {
        static const QSet<QByteArray> sensitive = {
            QByteArrayLiteral("x-api-key"),
            QByteArrayLiteral("authorization"),
            QByteArrayLiteral("proxy-authorization"),
            QByteArrayLiteral("cookie")
        };
        return sensitive.contains(arg_name.toLower());
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool NetworkHttpPolicy::isRedirectStatus(int arg_status)
{
    return arg_status == 301 || arg_status == 302 || arg_status == 303
           || arg_status == 307 || arg_status == 308;
}

bool NetworkHttpPolicy::isSameOrigin(const QUrl& arg_from, const QUrl& arg_to)
{
    if(!arg_from.isValid() || !arg_to.isValid()) return false;
    return arg_from.scheme().compare(arg_to.scheme(), Qt::CaseInsensitive) == 0
           && arg_from.host().compare(arg_to.host(), Qt::CaseInsensitive) == 0
           && sf_effectivePort(arg_from) == sf_effectivePort(arg_to);
}

bool NetworkHttpPolicy::hasSensitiveHeaders(const QNetworkRequest& arg_request)
{
    const QList<QByteArray> headers = arg_request.rawHeaderList();
    for(const QByteArray& name : headers)
    {
        if(sf_isSensitiveHeader(name)) return true;
    }
    return false;
}

void NetworkHttpPolicy::stripSensitiveHeaders(QNetworkRequest& arg_request)
{
    const QList<QByteArray> headers = arg_request.rawHeaderList();
    for(const QByteArray& name : headers)
    {
        if(sf_isSensitiveHeader(name)) arg_request.setRawHeader(name, QByteArray());
    }
}

int NetworkHttpPolicy::parseRetryAfterMs(const QByteArray& arg_header, const QDateTime& arg_now)
{
    const QByteArray trimmed = arg_header.trimmed();
    if(trimmed.isEmpty()) return -1;

    bool ok = false;
    const qlonglong secs = trimmed.toLongLong(&ok);
    if(ok)
    {
        if(secs < 0) return -1;
        if(secs >= MAX_RETRY_AFTER_MS / 1000) return MAX_RETRY_AFTER_MS;
        return static_cast<int>(secs * 1000);
    }

    const QDateTime when = QDateTime::fromString(QString::fromLatin1(trimmed), Qt::RFC2822Date).toUTC();
    if(!when.isValid()) return -1;

    const qint64 deltaMs = arg_now.toUTC().msecsTo(when);
    if(deltaMs <= 0) return 0;
    return static_cast<int>(std::min<qint64>(deltaMs, MAX_RETRY_AFTER_MS));
}
