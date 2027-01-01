//---------------------------------------------------------------------------
// Filename: AccountManager.h
// Author: Charles Bassani
// Description: The signed-in Microsoft account: signing in with a code,
//              staying signed in, and sessions for launching clients
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QString>

#include "PlayerSession.h"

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
    //Restores the saved account; call once the network is ready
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
    QString userCode() const;
    QString errorText() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit AccountManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    eState m_state = SIGNED_OUT;
    PlayerSession m_session;
    QString m_userCode;
    QString m_errorText;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void stateChanged();
    void sessionReady(const PlayerSession& arg_session);
    void sessionFailed(const QString& arg_reason);
};
