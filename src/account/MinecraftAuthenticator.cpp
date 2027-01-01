//---------------------------------------------------------------------------
// Filename: MinecraftAuthenticator.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "MinecraftAuthenticator.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <algorithm>

#include "src/network/NetworkAccessManager.h"
#include "src/players/PlayerIdentity.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define MICROSOFT_SCOPE QStringLiteral("XboxLive.signin offline_access")
#define DEFAULT_POLL_SECONDS 5
#define SLOW_DOWN_SECONDS 5     //Set by RFC 8628

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    QByteArray sf_json(const QJsonObject& arg_object)
    {
        return QJsonDocument(arg_object).toJson(QJsonDocument::Compact);
    }

    bool sf_isUnreachable(int arg_status)
    {
        return arg_status == 0 || arg_status >= 500;
    }

    //The user id sits in the unencrypted middle part of Minecraft's token
    QString sf_xuid(const QString& arg_accessToken)
    {
        const QByteArray claims = QByteArray::fromBase64(arg_accessToken.section('.', 1, 1).toLatin1(),
                                                         QByteArray::Base64UrlEncoding);
        return QJsonDocument::fromJson(claims).object().value("xuid").toString();
    }

    QString sf_microsoftError(const QString& arg_error)
    {
        if(arg_error == "authorization_declined")
            return MinecraftAuthenticator::tr("The sign-in was declined in the browser. Sign in again to retry.");
        if(arg_error == "expired_token")
            return MinecraftAuthenticator::tr("The code expired before it was used. Sign in again to get a new one.");
        if(arg_error == "bad_verification_code")
            return MinecraftAuthenticator::tr("Microsoft didn't recognize the code. Sign in again to get a new one.");
        return MinecraftAuthenticator::tr("Microsoft refused the sign-in (%1). Try again later.").arg(arg_error);
    }

    QString sf_xboxError(qint64 arg_code)
    {
        switch(arg_code)
        {
            case 2148916227:
                return MinecraftAuthenticator::tr("This account is banned from Xbox Live, so it can't play Minecraft.");
            case 2148916233:
                return MinecraftAuthenticator::tr("This Microsoft account has no Xbox account yet. Create one at xbox.com, then sign in again.");
            case 2148916235:
                return MinecraftAuthenticator::tr("Xbox Live isn't available in this account's country.");
            case 2148916236:
            case 2148916237:
                return MinecraftAuthenticator::tr("This account needs adult verification. Complete it at xbox.com, then sign in again.");
            case 2148916238:
                return MinecraftAuthenticator::tr("This is a child account. An adult has to add it to a Family at account.microsoft.com/family before it can sign in.");
            case 2148916262:
                return MinecraftAuthenticator::tr("Xbox Live didn't accept the sign-in. Sign in at xbox.com once, then try again.");
            default:
                return MinecraftAuthenticator::tr("Xbox Live refused this account (%1). Sign in at xbox.com to see why.").arg(arg_code);
        }
    }

    //Bedrock edition is listed here too, and doesn't include this game
    bool sf_ownsGame(const QJsonArray& arg_items)
    {
        return std::any_of(arg_items.begin(), arg_items.end(), [](const QJsonValue& arg_item)
        {
            const QString name = arg_item["name"].toString();
            return name == "product_minecraft" || name == "game_minecraft" || name.startsWith("product_game_pass");
        });
    }
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
MinecraftAuthenticator::MinecraftAuthenticator(const QString& arg_clientId, const Services& arg_services, QObject* argp_parent)
    : QObject(argp_parent), m_clientId(arg_clientId), m_services(arg_services)
{
    m_pollTimer.setSingleShot(true);
    QObject::connect(&m_pollTimer, &QTimer::timeout, this, &MinecraftAuthenticator::mf_poll);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void MinecraftAuthenticator::signIn()
{
    cancel();
    mf_await(NetworkAccessManager::instance().sendForm(m_services.microsoft + "/devicecode",
                                                       {{"client_id", m_clientId}, {"scope", MICROSOFT_SCOPE}}),
             [this](int arg_status, const QJsonObject& arg_body)
    {
        const QString error = arg_body.value("error").toString();
        if(!error.isEmpty() && !sf_isUnreachable(arg_status)) return emit failed(REFUSED, sf_microsoftError(error));

        m_deviceCode = arg_body.value("device_code").toString();
        const QString userCode = arg_body.value("user_code").toString();
        const QUrl page(arg_body.value("verification_uri").toString());
        if(arg_status != 200 || m_deviceCode.isEmpty() || userCode.isEmpty() || page.scheme() != "https")
            return mf_failReply(tr("Microsoft"), arg_status);

        m_pollSeconds = arg_body.value("interval").toInt(DEFAULT_POLL_SECONDS);
        m_codeDeadline.setRemainingTime(qint64(arg_body.value("expires_in").toInt()) * m_services.secondMs);
        mf_schedulePoll();
        emit codeReady(userCode, page);
    });
}

void MinecraftAuthenticator::refresh(const QString& arg_refreshToken)
{
    cancel();
    m_refreshToken = arg_refreshToken;
    mf_await(NetworkAccessManager::instance().sendForm(m_services.microsoft + "/token",
                                                       {{"grant_type", "refresh_token"},
                                                        {"client_id", m_clientId},
                                                        {"scope", MICROSOFT_SCOPE},
                                                        {"refresh_token", arg_refreshToken}}),
             [this](int arg_status, const QJsonObject& arg_body)
    {
        const QString error = arg_body.value("error").toString();
        if(arg_status == 200) mf_useMicrosoftToken(arg_body);
        else if(error == "invalid_grant") emit failed(EXPIRED, tr("Your sign-in has expired. Sign in again."));
        else if(error.isEmpty() || sf_isUnreachable(arg_status)) mf_failReply(tr("Microsoft"), arg_status);
        else emit failed(REFUSED, sf_microsoftError(error));
    });
}

void MinecraftAuthenticator::cancel()
{
    m_pollTimer.stop();
    m_deviceCode.clear();
    m_refreshToken.clear();
    m_session = {};
    if(!mp_ticket) return;

    QObject::disconnect(mp_ticket, nullptr, this, nullptr);
    mp_ticket->cancel();
    mp_ticket = nullptr;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString MinecraftAuthenticator::refreshToken() const { return m_refreshToken; }

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void MinecraftAuthenticator::mf_await(NetworkTicket* argp_ticket, const ReplyHandler& arg_handler)
{
    mp_ticket = argp_ticket;
    const auto answer = [this, argp_ticket, arg_handler](const QByteArray& arg_data)
    {
        mp_ticket = nullptr;
        arg_handler(argp_ticket->httpStatus(), QJsonDocument::fromJson(arg_data).object());
    };
    QObject::connect(argp_ticket, &NetworkTicket::done, this, answer);
    QObject::connect(argp_ticket, &NetworkTicket::failed, this, [argp_ticket, answer]() { answer(argp_ticket->errorBody()); });
}

void MinecraftAuthenticator::mf_schedulePoll()
{
    m_pollTimer.start(m_pollSeconds * m_services.secondMs);
}

void MinecraftAuthenticator::mf_poll()
{
    if(m_codeDeadline.hasExpired()) return emit failed(REFUSED, sf_microsoftError("expired_token"));

    mf_await(NetworkAccessManager::instance().sendForm(m_services.microsoft + "/token",
                                                       {{"grant_type", "urn:ietf:params:oauth:grant-type:device_code"},
                                                        {"client_id", m_clientId},
                                                        {"device_code", m_deviceCode}}),
             [this](int arg_status, const QJsonObject& arg_body)
    {
        const QString error = arg_body.value("error").toString();
        if(arg_status == 200)
        {
            emit codeAccepted();
            mf_useMicrosoftToken(arg_body);
        }
        //The code stays valid through a short loss of connection
        else if(error == "authorization_pending" || sf_isUnreachable(arg_status)) mf_schedulePoll();
        else if(error == "slow_down")
        {
            m_pollSeconds += SLOW_DOWN_SECONDS;
            mf_schedulePoll();
        }
        else if(error.isEmpty()) mf_failReply(tr("Microsoft"), arg_status);
        else emit failed(REFUSED, sf_microsoftError(error));
    });
}

void MinecraftAuthenticator::mf_useMicrosoftToken(const QJsonObject& arg_reply)
{
    m_refreshToken = arg_reply.value("refresh_token").toString(m_refreshToken);
    const QString accessToken = arg_reply.value("access_token").toString();
    if(accessToken.isEmpty() || m_refreshToken.isEmpty()) return mf_failReply(tr("Microsoft"), 200);

    const QJsonObject body{
        {"Properties", QJsonObject{{"AuthMethod", "RPS"},
                                   {"SiteName", "user.auth.xboxlive.com"},
                                   {"RpsTicket", "d=" + accessToken}}},
        {"RelyingParty", "http://auth.xboxlive.com"},
        {"TokenType", "JWT"}};
    mf_await(NetworkAccessManager::instance().sendJson(m_services.xboxUser + "/user/authenticate",
                                                       sf_json(body), {{"Accept", "application/json"}}),
             [this](int arg_status, const QJsonObject& arg_body)
    {
        const QString userToken = arg_body.value("Token").toString();
        if(arg_status != 200 || userToken.isEmpty()) mf_failReply(tr("Xbox Live"), arg_status);
        else mf_authorizeXbox(userToken);
    });
}

void MinecraftAuthenticator::mf_authorizeXbox(const QString& arg_userToken)
{
    const QJsonObject body{
        {"Properties", QJsonObject{{"SandboxId", "RETAIL"}, {"UserTokens", QJsonArray{arg_userToken}}}},
        {"RelyingParty", "rp://api.minecraftservices.com/"},
        {"TokenType", "JWT"}};
    mf_await(NetworkAccessManager::instance().sendJson(m_services.xboxSecurity + "/xsts/authorize",
                                                       sf_json(body), {{"Accept", "application/json"}}),
             [this](int arg_status, const QJsonObject& arg_body)
    {
        if(arg_body.contains("XErr")) return emit failed(REFUSED, sf_xboxError(arg_body.value("XErr").toInteger()));

        const QString xboxToken = arg_body.value("Token").toString();
        const QString userHash = arg_body["DisplayClaims"]["xui"][0]["uhs"].toString();
        if(arg_status != 200 || xboxToken.isEmpty() || userHash.isEmpty()) mf_failReply(tr("Xbox Live"), arg_status);
        else mf_logInToMinecraft(userHash, xboxToken);
    });
}

void MinecraftAuthenticator::mf_logInToMinecraft(const QString& arg_userHash, const QString& arg_xboxToken)
{
    const QJsonObject body{{"identityToken", QString("XBL3.0 x=%1;%2").arg(arg_userHash, arg_xboxToken)}};
    mf_await(NetworkAccessManager::instance().sendJson(m_services.minecraft + "/authentication/login_with_xbox",
                                                       sf_json(body), {{"Accept", "application/json"}}),
             [this](int arg_status, const QJsonObject& arg_body)
    {
        if(arg_status == 403 && arg_body.value("errorMessage").toString().contains("Invalid app registration"))
            return emit failed(REFUSED, tr("Mojang hasn't approved Hopper yet, so it can't sign in to Minecraft."));

        m_session.accessToken = arg_body.value("access_token").toString();
        if(arg_status != 200 || m_session.accessToken.isEmpty()) return mf_failReply(tr("Minecraft"), arg_status);

        m_session.xuid = sf_xuid(m_session.accessToken);
        m_session.clientId = m_clientId;
        m_expiresAt = QDateTime::currentDateTimeUtc().addSecs(arg_body.value("expires_in").toInt());
        mf_checkOwnership();
    });
}

void MinecraftAuthenticator::mf_checkOwnership()
{
    mf_await(NetworkAccessManager::instance().fetchDataWithHeaders(
                 m_services.minecraft + "/entitlements/mcstore",
                 {{"Authorization", "Bearer " + m_session.accessToken.toUtf8()}}),
             [this](int arg_status, const QJsonObject& arg_body)
    {
        if(arg_status != 200) mf_failReply(tr("Minecraft"), arg_status);
        else if(sf_ownsGame(arg_body.value("items").toArray())) mf_fetchProfile();
        else emit failed(REFUSED, tr("This account doesn't own Minecraft: Java Edition. Sign in with the account that bought it."));
    });
}

void MinecraftAuthenticator::mf_fetchProfile()
{
    mf_await(NetworkAccessManager::instance().fetchDataWithHeaders(
                 m_services.minecraft + "/minecraft/profile",
                 {{"Authorization", "Bearer " + m_session.accessToken.toUtf8()}}),
             [this](int arg_status, const QJsonObject& arg_body)
    {
        if(arg_status == 404)
            return emit failed(REFUSED, tr("This account has no player name yet. Create one at minecraft.net, then sign in again."));

        m_session.name = arg_body.value("name").toString();
        m_session.uuid = PlayerIdentity::normalizedUuid(arg_body.value("id").toString());
        if(arg_status != 200 || m_session.name.isEmpty() || m_session.uuid.isEmpty())
            mf_failReply(tr("Minecraft"), arg_status);
        else emit finished(m_session, m_expiresAt);
    });
}

void MinecraftAuthenticator::mf_failReply(const QString& arg_service, int arg_status)
{
    if(arg_status == 0)
        emit failed(UNREACHABLE, tr("Couldn't reach %1. Check your connection and try again.").arg(arg_service));
    else if(arg_status == 200)
        emit failed(REFUSED, tr("%1 sent a reply Hopper doesn't understand. Try again later.").arg(arg_service));
    else
        emit failed(sf_isUnreachable(arg_status) ? UNREACHABLE : REFUSED,
                    tr("%1 answered with an error (%2). Try again in a few minutes.").arg(arg_service).arg(arg_status));
}
