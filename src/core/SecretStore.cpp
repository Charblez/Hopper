//---------------------------------------------------------------------------
// Filename: SecretStore.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "SecretStore.h"
//---------------------------------------------------------------------------

#include <QMutex>
#include <QMutexLocker>

//---------------------------------------------------------------------------
// Platform Backend Declarations (implemented in SecretStore_Platform.cpp)
//---------------------------------------------------------------------------
namespace SecretStorePlatform
{
    bool read(const QString& arg_key, QString& arg_value, QString* argp_error);
    bool write(const QString& arg_key, const QString& arg_value, QString* argp_error);
    bool remove(const QString& arg_key, QString* argp_error);
    bool isAvailable();
}

//---------------------------------------------------------------------------
// Internal State
//---------------------------------------------------------------------------
namespace
{
    QMutex g_backendMutex;
    SecretStore::Backend g_testBackend;

    void sf_setError(QString* argp_error, const QString& arg_message)
    {
        if(argp_error) *argp_error = arg_message;
    }

    SecretStore::Backend sf_currentBackend()
    {
        QMutexLocker lock(&g_backendMutex);
        return g_testBackend;
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool SecretStore::readSecret(const QString& arg_key, QString& arg_value, QString* argp_error)
{
    arg_value.clear();
    if(arg_key.trimmed().isEmpty())
    {
        sf_setError(argp_error, QStringLiteral("Secret key cannot be empty."));
        return false;
    }

    const Backend backend = sf_currentBackend();
    if(backend.read) return backend.read(arg_key, arg_value, argp_error);
    return SecretStorePlatform::read(arg_key, arg_value, argp_error);
}

bool SecretStore::writeSecret(const QString& arg_key, const QString& arg_value, QString* argp_error)
{
    if(arg_key.trimmed().isEmpty())
    {
        sf_setError(argp_error, QStringLiteral("Secret key cannot be empty."));
        return false;
    }
    if(arg_value.isEmpty()) return removeSecret(arg_key, argp_error);

    const Backend backend = sf_currentBackend();
    if(backend.write) return backend.write(arg_key, arg_value, argp_error);
    return SecretStorePlatform::write(arg_key, arg_value, argp_error);
}

bool SecretStore::removeSecret(const QString& arg_key, QString* argp_error)
{
    if(arg_key.trimmed().isEmpty())
    {
        sf_setError(argp_error, QStringLiteral("Secret key cannot be empty."));
        return false;
    }

    const Backend backend = sf_currentBackend();
    if(backend.remove) return backend.remove(arg_key, argp_error);
    return SecretStorePlatform::remove(arg_key, argp_error);
}

bool SecretStore::isAvailable()
{
    const Backend backend = sf_currentBackend();
    if(backend.isAvailable) return backend.isAvailable();
    return SecretStorePlatform::isAvailable();
}

void SecretStore::setBackendForTesting(Backend arg_backend)
{
    QMutexLocker lock(&g_backendMutex);
    g_testBackend = std::move(arg_backend);
}

void SecretStore::resetBackendForTesting()
{
    QMutexLocker lock(&g_backendMutex);
    g_testBackend = {};
}
