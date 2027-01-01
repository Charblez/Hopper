//---------------------------------------------------------------------------
// Filename: NetworkHttpPolicy.h
// Author: Charles Bassani
// Description: HTTP redirect, header-stripping and Retry-After policy
//              helpers shared by NetworkTicket and tests
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QDateTime>
#include <QNetworkRequest>
#include <QUrl>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace NetworkHttpPolicy
{
    static constexpr int MAX_RETRY_AFTER_MS = 60 * 1000;
    static constexpr int MAX_REDIRECTS = 5;

    bool isRedirectStatus(int arg_status);

    //True only when scheme, host (case-insensitive) and effective port match
    bool isSameOrigin(const QUrl& arg_from, const QUrl& arg_to);

    //True if the request carries any sensitive authentication/session header
    bool hasSensitiveHeaders(const QNetworkRequest& arg_request);

    //Removes sensitive authentication/session headers on cross-origin redirects
    void stripSensitiveHeaders(QNetworkRequest& arg_request);

    //Parses integer seconds or RFC 2822 HTTP-date Retry-After, clamped to
    //[0, MAX_RETRY_AFTER_MS]; returns -1 when missing or invalid.
    int parseRetryAfterMs(const QByteArray& arg_header,
                          const QDateTime& arg_now = QDateTime::currentDateTimeUtc());
}
