//---------------------------------------------------------------------------
// Filename: MinecraftAuthenticator.h
// Author: Charles Bassani
// Description: Gets a Minecraft session from a Microsoft account, by way of
//              Xbox Live. Starts from a code entered in the browser or from
//              the refresh token of an earlier sign-in.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QDeadlineTimer>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <functional>

#include "PlayerSession.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class NetworkTicket;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class MinecraftAuthenticator : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum eFailure
    {
        REFUSED = 0,        //The reason says what to do about it
        EXPIRED,            //The refresh token no longer works
        UNREACHABLE         //No connection, or the service is down
    };
    Q_ENUM(eFailure)

    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    //Tests use their own server and shorter seconds
    struct Services
    {
        QString microsoft = "https://login.microsoftonline.com/consumers/oauth2/v2.0";
        QString xboxUser = "https://user.auth.xboxlive.com";
        QString xboxSecurity = "https://xsts.auth.xboxlive.com";
        QString minecraft = "https://api.minecraftservices.com";
        int secondMs = 1000;
    };

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    MinecraftAuthenticator(const QString& arg_clientId, const Services& arg_services, QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Both replace whatever was running and end in finished or failed
    void signIn();
    void refresh(const QString& arg_refreshToken);

    //Nothing is emitted afterwards
    void cancel();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    //The newest one; Microsoft may replace it on every refresh
    QString refreshToken() const;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    using ReplyHandler = std::function<void(int arg_status, const QJsonObject& arg_body)>;
    void mf_await(NetworkTicket* argp_ticket, const ReplyHandler& arg_handler);

    void mf_schedulePoll();
    void mf_poll();
    void mf_useMicrosoftToken(const QJsonObject& arg_reply);
    void mf_authorizeXbox(const QString& arg_userToken);
    void mf_logInToMinecraft(const QString& arg_userHash, const QString& arg_xboxToken);
    void mf_checkOwnership();
    void mf_fetchProfile();

    void mf_failReply(const QString& arg_service, int arg_status);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_clientId;
    Services m_services;
    QPointer<NetworkTicket> mp_ticket;

    QTimer m_pollTimer;
    QDeadlineTimer m_codeDeadline;
    QString m_deviceCode;
    int m_pollSeconds = 0;

    QString m_refreshToken;
    PlayerSession m_session;
    QDateTime m_expiresAt;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void codeReady(const QString& arg_userCode, const QUrl& arg_page);
    void codeAccepted();
    void finished(const PlayerSession& arg_session, const QDateTime& arg_expiresAt);
    void failed(MinecraftAuthenticator::eFailure arg_failure, const QString& arg_reason);
};
