//---------------------------------------------------------------------------
// Filename: AccountManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "AccountManager.h"
//---------------------------------------------------------------------------

#include <QClipboard>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include "KeychainTokenStore.h"
#include "src/core/FileSystemStager.h"
#include "src/core/JsonSettingsHandler.h"
#include "src/core/JsonUtils.h"
#include "src/core/Logging.h"
#include "src/players/PlayerIdentity.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
//Servers check the token on every join, so a launch should start with one that
//outlasts a long evening. Minecraft's last a day.
#define MIN_TOKEN_LIFE_SECS (8 * 60 * 60)
#define OFFLINE_TOKEN QStringLiteral("0")

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    QString sf_clientId()
    {
#ifdef QT_DEBUG
        const QString override = qEnvironmentVariable("HOPPER_MICROSOFT_CLIENT_ID");
        if(!override.isEmpty()) return override;
#endif
        return QStringLiteral(HOPPER_MICROSOFT_CLIENT_ID);
    }

    QString sf_profilePath()
    {
        return JsonSettingsHandler::settingsFilePath("account");
    }

#ifdef QT_DEBUG
    //The id a server in offline mode gives this name: Java's nameUUIDFromBytes
    QString sf_offlineUuid(const QString& arg_name)
    {
        QByteArray hash = QCryptographicHash::hash("OfflinePlayer:" + arg_name.toUtf8(), QCryptographicHash::Md5);
        hash[6] = char((hash[6] & 0x0f) | 0x30);
        hash[8] = char((hash[8] & 0x3f) | 0x80);
        return QString::fromLatin1(hash.toHex());
    }
#endif
}

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
AccountManager& AccountManager::instance()
{
    static AccountManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
AccountManager::AccountManager(const QString& arg_clientId,
                               const MinecraftAuthenticator::Services& arg_services,
                               TokenStore_Base* argp_store,
                               QObject* argp_parent)
    : QObject(argp_parent), m_clientId(arg_clientId), m_authenticator(arg_clientId, arg_services), mp_store(argp_store)
{
    mp_store->setParent(this);

    QObject::connect(&m_authenticator, &MinecraftAuthenticator::codeReady, this, &AccountManager::mf_onCodeReady);
    QObject::connect(&m_authenticator, &MinecraftAuthenticator::codeAccepted, this, [this]() { mf_setState(SIGNING_IN); });
    QObject::connect(&m_authenticator, &MinecraftAuthenticator::finished, this, &AccountManager::mf_onAuthenticated);
    QObject::connect(&m_authenticator, &MinecraftAuthenticator::failed, this, &AccountManager::mf_onAuthenticationFailed);

    QObject::connect(mp_store, &TokenStore_Base::loaded, this, &AccountManager::mf_onTokenLoaded);
    QObject::connect(mp_store, &TokenStore_Base::loadFailed, this, &AccountManager::mf_onTokenLoadFailed);
    QObject::connect(mp_store, &TokenStore_Base::saveFailed, this, [this]()
    {
        if(!signedIn()) return;
        QFile::remove(sf_profilePath());
        mf_setState(SIGNED_IN, tr("Hopper couldn't use this computer's credential store, so you stay signed in only until it closes."));
    });
    QObject::connect(mp_store, &TokenStore_Base::clearFailed, this, [this](const QString& arg_reason)
    {
        mf_setState(m_state, tr("Your sign-in is still in this computer's credential store (%1). Remove the Hopper entry there.").arg(arg_reason));
    });

    QObject::connect(&m_skins, &PlayerSkins::ready, this, &AccountManager::stateChanged);
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void AccountManager::signIn()
{
    if(m_state != SIGNED_OUT) return;
    if(!available()) return mf_setState(SIGNED_OUT, tr("Sign-in isn't set up in this build of Hopper."));

    mf_setState(REQUESTING_CODE);
    m_authenticator.signIn();
}

void AccountManager::cancelSignIn()
{
    if(m_state == SIGNED_OUT || signedIn()) return;
    m_authenticator.cancel();
    mf_setState(SIGNED_OUT);
}

void AccountManager::signOut()
{
    if(!signedIn()) return;

    //The test player never replaced what is saved
    if(!m_developer) mp_store->clear();
    mf_forgetAccount();
    mf_failSession(tr("You signed out. Sign in with Microsoft to play."));
}

void AccountManager::openVerificationPage()
{
    if(m_state != WAITING_FOR_USER) return;

    QGuiApplication::clipboard()->setText(m_userCode);
    if(!QDesktopServices::openUrl(m_verificationPage))
        mf_setState(m_state, tr("Couldn't open your browser. Go to %1 and enter the code.").arg(m_verificationPage.toString()));
}

void AccountManager::useDeveloperAccount([[maybe_unused]] const QString& arg_name)
{
#ifdef QT_DEBUG
    static const QRegularExpression k_nameRegex(QStringLiteral(R"(\A[A-Za-z0-9_]{3,16}\z)"));
    if(signedIn()) return;
    if(!k_nameRegex.match(arg_name).hasMatch())
        return mf_setState(m_state, tr("Player names have 3 to 16 letters, digits or underscores."));

    m_authenticator.cancel();
    m_developer = true;
    m_session = {.name = arg_name, .uuid = sf_offlineUuid(arg_name), .accessToken = OFFLINE_TOKEN,
                 .xuid = {}, .clientId = {}, .offline = true};
    mf_setState(SIGNED_IN);
#endif
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void AccountManager::init()
{
    QFile file(sf_profilePath());
    if(m_state != SIGNED_OUT || !file.exists()) return;
    if(!file.open(QIODevice::ReadOnly))
    {
        qCWarning(CORE) << "Couldn't read account.json:" << file.errorString();
        return;
    }

    const QJsonObject profile = QJsonDocument::fromJson(file.readAll()).object();
    const QString uuid = PlayerIdentity::normalizedUuid(profile.value("uuid").toString());
    const QString name = profile.value("name").toString();
    if(uuid.isEmpty() || name.isEmpty())
    {
        qCWarning(CORE) << "account.json doesn't name a player, so nobody is signed in";
        return;
    }

    m_session.name = name;
    m_session.uuid = uuid;
    mf_setState(SIGNED_IN);
    m_skins.request(uuid);
}

void AccountManager::requestSession()
{
    if(!signedIn())
    {
        emit sessionFailed(tr("Sign in with Microsoft to play."));
        return;
    }

    const bool lasts = QDateTime::currentDateTimeUtc().secsTo(m_expiresAt) >= MIN_TOKEN_LIFE_SECS;
    if(m_developer || (!m_session.accessToken.isEmpty() && lasts))
    {
        emit sessionReady(m_session);
        return;
    }

    if(m_refreshing) return;
    if(!available())
    {
        emit sessionFailed(tr("Sign-in isn't set up in this build of Hopper."));
        return;
    }

    m_refreshing = true;
    if(m_refreshToken.isEmpty()) mp_store->load();
    else m_authenticator.refresh(m_refreshToken);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
AccountManager::eState AccountManager::state() const { return m_state; }
bool AccountManager::signedIn() const { return m_state == SIGNED_IN; }
bool AccountManager::available() const { return !m_clientId.isEmpty(); }
QString AccountManager::playerName() const { return m_session.name; }
QString AccountManager::playerId() const { return m_session.uuid; }
QUrl AccountManager::playerSkin() const { return m_skins.skin(m_session.uuid).url; }
QString AccountManager::userCode() const { return m_userCode; }
QString AccountManager::errorText() const { return m_errorText; }

bool AccountManager::developerAccountAvailable() const
{
#ifdef QT_DEBUG
    return true;
#else
    return false;
#endif
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
AccountManager::AccountManager()
    : AccountManager(sf_clientId(), MinecraftAuthenticator::Services(), new KeychainTokenStore()) {}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void AccountManager::mf_onCodeReady(const QString& arg_userCode, const QUrl& arg_page)
{
    m_userCode = arg_userCode;
    m_verificationPage = arg_page;
    mf_setState(WAITING_FOR_USER);
}

void AccountManager::mf_onAuthenticated(const PlayerSession& arg_session, const QDateTime& arg_expiresAt)
{
    const bool renamed = m_session.name != arg_session.name || m_session.uuid != arg_session.uuid;
    m_session = arg_session;
    m_expiresAt = arg_expiresAt;

    //State first: a store that refuses right away reports it over this
    if(!signedIn() || renamed)
    {
        mf_setState(SIGNED_IN);
        mf_saveProfile();
    }
    mf_keepRefreshToken();
    m_skins.request(m_session.uuid);

    if(!m_refreshing) return;
    m_refreshing = false;
    emit sessionReady(m_session);
}

void AccountManager::mf_onAuthenticationFailed(MinecraftAuthenticator::eFailure arg_failure, const QString& arg_reason)
{
    if(!m_refreshing) return mf_setState(SIGNED_OUT, arg_reason);

    if(arg_failure == MinecraftAuthenticator::EXPIRED)
    {
        mp_store->clear();
        mf_forgetAccount();
        mf_setState(SIGNED_OUT, arg_reason);
        mf_failSession(arg_reason);
        return;
    }

    //Microsoft may have replaced the token before a later step failed
    mf_keepRefreshToken();
    if(arg_failure != MinecraftAuthenticator::UNREACHABLE) return mf_failSession(arg_reason);

    m_refreshing = false;
    const bool stillValid = !m_session.accessToken.isEmpty() && m_expiresAt > QDateTime::currentDateTimeUtc();
    emit sessionReady(stillValid ? m_session : mf_offlineSession());
}

void AccountManager::mf_onTokenLoaded(const QString& arg_token)
{
    if(!m_refreshing) return;
    if(arg_token.isEmpty())
    {
        const QString reason = tr("Your saved sign-in is gone from this computer's credential store. Sign in again.");
        mf_forgetAccount();
        mf_setState(SIGNED_OUT, reason);
        mf_failSession(reason);
        return;
    }
    m_refreshToken = arg_token;
    m_authenticator.refresh(arg_token);
}

void AccountManager::mf_onTokenLoadFailed(const QString& arg_reason)
{
    mf_failSession(tr("Couldn't read your sign-in from this computer's credential store (%1). Unlock it and try again, or sign out and in again.").arg(arg_reason));
}

void AccountManager::mf_setState(eState arg_state, const QString& arg_errorText)
{
    m_state = arg_state;
    m_errorText = arg_errorText;
    if(arg_state != WAITING_FOR_USER) m_userCode.clear();
    emit stateChanged();
}

void AccountManager::mf_keepRefreshToken()
{
    if(m_authenticator.refreshToken() == m_refreshToken) return;
    m_refreshToken = m_authenticator.refreshToken();
    mp_store->save(m_refreshToken);
}

void AccountManager::mf_saveProfile()
{
    FileSystemStager::ensureDirectory("settings");
    QString error;
    if(JsonUtils::writeObject(sf_profilePath(), {{"name", m_session.name}, {"uuid", m_session.uuid}}, &error)) return;

    qCWarning(CORE) << "Couldn't write account.json:" << error;
    mf_setState(m_state, tr("Couldn't save who is signed in (%1), so you will have to sign in again next time.").arg(error));
}

void AccountManager::mf_forgetAccount()
{
    m_authenticator.cancel();
    if(!m_developer && !QFile::remove(sf_profilePath()) && QFile::exists(sf_profilePath()))
        qCWarning(CORE) << "Couldn't remove account.json";

    m_session = {};
    m_expiresAt = {};
    m_refreshToken.clear();
    m_developer = false;
    mf_setState(SIGNED_OUT);
}

void AccountManager::mf_failSession(const QString& arg_reason)
{
    if(!m_refreshing) return;
    m_refreshing = false;
    emit sessionFailed(arg_reason);
}

PlayerSession AccountManager::mf_offlineSession() const
{
    return {.name = m_session.name, .uuid = m_session.uuid, .accessToken = OFFLINE_TOKEN,
            .xuid = {}, .clientId = {}, .offline = true};
}
