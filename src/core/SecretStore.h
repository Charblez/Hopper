//---------------------------------------------------------------------------
// Filename: SecretStore.h
// Author: Charles Bassani
// Description: Stores sensitive secrets (such as API keys) in the OS
//              keychain instead of plain-text settings files
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <functional>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class SecretStore
{
public:
    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct Backend
    {
        std::function<bool(const QString& arg_key, QString& arg_value, QString* argp_error)> read;
        std::function<bool(const QString& arg_key, const QString& arg_value, QString* argp_error)> write;
        std::function<bool(const QString& arg_key, QString* argp_error)> remove;
        std::function<bool()> isAvailable;
    };

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    SecretStore() = delete;

    //Reads a secret. Missing entries return true with an empty arg_value;
    //unavailable or locked keychains return false with argp_error populated.
    static bool readSecret(const QString& arg_key, QString& arg_value, QString* argp_error = nullptr);

    //Writes a secret (or removes it when arg_value is empty). Never falls
    //back to plain text.
    static bool writeSecret(const QString& arg_key, const QString& arg_value, QString* argp_error = nullptr);

    //Removes a secret. Missing entries return true.
    static bool removeSecret(const QString& arg_key, QString* argp_error = nullptr);

    static bool isAvailable();

    //Test seam so automated tests do not mutate the user's real keychain
    static void setBackendForTesting(Backend arg_backend);
    static void resetBackendForTesting();
};
