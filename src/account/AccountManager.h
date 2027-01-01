//---------------------------------------------------------------------------
// Filename: AccountManager.h
// Author: Charles Bassani
// Description: The signed-in Microsoft account: signing in with a code,
//              staying signed in, and sessions for launching clients
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QUrl>

#include "MinecraftAuthenticator.h"
#include "PlayerSession.h"
#include "src/players/PlayerSkins.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class TokenStore_Base;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class AccountManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(eState state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY stateChanged)
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool developerAccountAvailable READ developerAccountAvailable CONSTANT)
    Q_PROPERTY(QString playerName READ playerName NOTIFY stateChanged)
    Q_PROPERTY(QString playerId READ playerId NOTIFY stateChanged)
    Q_PROPERTY(QUrl playerSkin READ playerSkin NOTIFY stateChanged)
    Q_PROPERTY(QString userCode READ userCode NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY stateChanged)

public:
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum eState
    {
        SIGNED_OUT = 0,
        REQUESTING_CODE,    //Asking Microsoft for a code
        WAITING_FOR_USER,   //userCode is shown until the browser side is done
        SIGNING_IN,         //Exchanging tokens and checking the game is owned
        SIGNED_IN
    };
    Q_ENUM(eState)

    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    AccountManager(const AccountManager&) = delete;
    AccountManager(AccountManager&&) = delete;
    AccountManager& operator=(const AccountManager&) = delete;
    AccountManager& operator=(AccountManager&&) = delete;
    static AccountManager& instance();

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    //Tests only, with their own server and store, which it takes over
    AccountManager(const QString& arg_clientId,
                   const MinecraftAuthenticator::Services& arg_services,
                   TokenStore_Base* argp_store,
                   QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void signIn();
    Q_INVOKABLE void cancelSignIn();
    Q_INVOKABLE void signOut();

    //Copies the code and opens Microsoft's page in the browser
    Q_INVOKABLE void openVerificationPage();

    //Debug builds only: a placeholder player that can't join online-mode servers
    Q_INVOKABLE void useDeveloperAccount(const QString& arg_name);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Restores who was signed in. The saved token is only read when a session
    //needs it, so this never waits for a locked credential store.
    void init();

    //Answers with sessionReady or sessionFailed, refreshing tokens as needed
    void requestSession();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    eState state() const;
    bool signedIn() const;

    //False until Hopper has a Microsoft application ID
    bool available() const;
    bool developerAccountAvailable() const;
    QString playerName() const;
    QString playerId() const;
    QUrl playerSkin() const;
    QString userCode() const;
    QString errorText() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    AccountManager();

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_onCodeReady(const QString& arg_userCode, const QUrl& arg_page);
    void mf_onAuthenticated(const PlayerSession& arg_session, const QDateTime& arg_expiresAt);
    void mf_onAuthenticationFailed(MinecraftAuthenticator::eFailure arg_failure, const QString& arg_reason);
    void mf_onTokenLoaded(const QString& arg_token);
    void mf_onTokenLoadFailed(const QString& arg_reason);

    void mf_setState(eState arg_state, const QString& arg_errorText = QString());
    void mf_keepRefreshToken();
    void mf_saveProfile();
    void mf_forgetAccount();
    void mf_failSession(const QString& arg_reason);
    PlayerSession mf_offlineSession() const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_clientId;
    MinecraftAuthenticator m_authenticator;
    TokenStore_Base* mp_store = nullptr;
    PlayerSkins m_skins;

    eState m_state = SIGNED_OUT;
    PlayerSession m_session;    //Without a token until a session was requested
    QDateTime m_expiresAt;
    QString m_refreshToken;     //Empty until read from the store
    bool m_refreshing = false;  //Everyone who asks meanwhile shares the answer
    bool m_developer = false;

    QString m_userCode;
    QUrl m_verificationPage;
    QString m_errorText;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void stateChanged();
    void sessionReady(const PlayerSession& arg_session);
    void sessionFailed(const QString& arg_reason);
};
