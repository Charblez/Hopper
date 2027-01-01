//---------------------------------------------------------------------------
// Filename: KeychainTokenStore.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "KeychainTokenStore.h"
//---------------------------------------------------------------------------

#include <qtkeychain/keychain.h>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define KEYCHAIN_SERVICE QStringLiteral("Hopper")
#define KEYCHAIN_KEY QStringLiteral("microsoft-refresh-token")

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
KeychainTokenStore::KeychainTokenStore(QObject* argp_parent)
    : TokenStore_Base(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
//Jobs delete themselves, and refuse to fall back to a plain file by default
void KeychainTokenStore::load()
{
    auto* p_job = new QKeychain::ReadPasswordJob(KEYCHAIN_SERVICE, this);
    p_job->setKey(KEYCHAIN_KEY);
    QObject::connect(p_job, &QKeychain::Job::finished, this, [this, p_job]()
    {
        if(p_job->error() == QKeychain::NoError) emit loaded(p_job->textData());
        else if(p_job->error() == QKeychain::EntryNotFound) emit loaded(QString());
        else
        {
            qCWarning(CORE) << "Couldn't read the saved sign-in:" << p_job->errorString();
            emit loadFailed(p_job->errorString());
        }
    });
    p_job->start();
}

void KeychainTokenStore::save(const QString& arg_token)
{
    auto* p_job = new QKeychain::WritePasswordJob(KEYCHAIN_SERVICE, this);
    p_job->setKey(KEYCHAIN_KEY);
    p_job->setTextData(arg_token);
    QObject::connect(p_job, &QKeychain::Job::finished, this, [this, p_job]()
    {
        if(p_job->error() == QKeychain::NoError) return;
        qCWarning(CORE) << "Couldn't save the sign-in:" << p_job->errorString();
        emit saveFailed(p_job->errorString());
    });
    p_job->start();
}

void KeychainTokenStore::clear()
{
    auto* p_job = new QKeychain::DeletePasswordJob(KEYCHAIN_SERVICE, this);
    p_job->setKey(KEYCHAIN_KEY);
    QObject::connect(p_job, &QKeychain::Job::finished, this, [this, p_job]()
    {
        if(p_job->error() == QKeychain::NoError || p_job->error() == QKeychain::EntryNotFound) return;
        qCWarning(CORE) << "Couldn't remove the saved sign-in:" << p_job->errorString();
        emit clearFailed(p_job->errorString());
    });
    p_job->start();
}
