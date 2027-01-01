//---------------------------------------------------------------------------
// Filename: AccountManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "AccountManager.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
AccountManager& AccountManager::instance()
{
    static AccountManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void AccountManager::signIn() {}
void AccountManager::cancelSignIn() {}
void AccountManager::signOut() {}
void AccountManager::openVerificationPage() {}
void AccountManager::useDeveloperAccount(const QString& arg_name)
{
    m_session = {.name = arg_name, .uuid = QString(32, '0'), .accessToken = "0", .xuid = {}, .clientId = {}, .offline = true};
    m_state = SIGNED_IN;
    emit stateChanged();
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void AccountManager::init() {}
void AccountManager::requestSession() { emit sessionReady(m_session); }

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
AccountManager::eState AccountManager::state() const { return m_state; }
bool AccountManager::signedIn() const { return m_state == SIGNED_IN; }
bool AccountManager::available() const { return false; }
bool AccountManager::developerAccountAvailable() const { return true; }
QString AccountManager::playerName() const { return m_session.name; }
QString AccountManager::playerId() const { return m_session.uuid; }
QString AccountManager::userCode() const { return m_userCode; }
QString AccountManager::errorText() const { return m_errorText; }

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
AccountManager::AccountManager(QObject* argp_parent) : QObject(argp_parent) {}
